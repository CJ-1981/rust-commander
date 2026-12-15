#include "ops/Sftp.h"

#include <libssh2.h>
#include <libssh2_sftp.h>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMutex>
#include <QMutexLocker>
#include <QUuid>
#include <QRegularExpression>
#include <QTextStream>
#include <QUrl>

#ifdef Q_OS_WIN
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

#include <cstring>
#include <memory>
#include <mutex>

namespace Sftp {

namespace {

std::once_flag g_libssh2InitOnce;
void ensureLibssh2Init() {
    std::call_once(g_libssh2InitOnce, []() { libssh2_init(0); });
}

QMutex g_promptMutex;
PromptCallbacks g_prompts;

void closeSocket(libssh2_socket_t sock) {
#ifdef Q_OS_WIN
    if (sock != INVALID_SOCKET) closesocket(sock);
#else
    if (sock >= 0) ::close(sock);
#endif
}

QString normalizeRemotePath(QString path) {
    if (path.isEmpty()) return QStringLiteral("/");
    path.replace(QLatin1Char('\\'), QLatin1Char('/'));
    if (!path.startsWith(QLatin1Char('/'))) {
        path.prepend(QLatin1Char('/'));
    }
    while (path.contains(QLatin1StringView("//"))) {
        path.replace(QLatin1StringView("//"), QLatin1StringView("/"));
    }
    if (path.size() > 1 && path.endsWith(QLatin1Char('/'))) {
        path.chop(1);
    }
    return path;
}

QString expandTilde(const QString &path) {
    if (path == QLatin1StringView("~")) return QDir::homePath();
    if (path.startsWith(QLatin1StringView("~/"))) {
        return QDir::homePath() + path.mid(1);
    }
    return path;
}

bool wildcardMatch(const QString &pattern, const QString &text) {
    const QRegularExpression rx(
        QRegularExpression::wildcardToRegularExpression(pattern),
        QRegularExpression::CaseInsensitiveOption);
    return rx.match(text).hasMatch();
}

QString formatSha256Fingerprint(const char *key, size_t len) {
    const QByteArray digest = QCryptographicHash::hash(
        QByteArrayView(key, static_cast<qsizetype>(len)), QCryptographicHash::Sha256);
    return QStringLiteral("SHA256:") + QString::fromLatin1(digest.toBase64(QByteArray::OmitTrailingEquals));
}

QString keyTypeName(int type) {
    switch (type) {
        case LIBSSH2_HOSTKEY_TYPE_RSA: return QStringLiteral("ssh-rsa");
        case LIBSSH2_HOSTKEY_TYPE_DSS: return QStringLiteral("ssh-dss");
        case LIBSSH2_HOSTKEY_TYPE_ECDSA_256: return QStringLiteral("ecdsa-sha2-nistp256");
        case LIBSSH2_HOSTKEY_TYPE_ECDSA_384: return QStringLiteral("ecdsa-sha2-nistp384");
        case LIBSSH2_HOSTKEY_TYPE_ECDSA_521: return QStringLiteral("ecdsa-sha2-nistp521");
        case LIBSSH2_HOSTKEY_TYPE_ED25519: return QStringLiteral("ssh-ed25519");
        default: return QStringLiteral("unknown");
    }
}

int knownHostKeyBit(int type) {
    switch (type) {
        case LIBSSH2_HOSTKEY_TYPE_RSA: return LIBSSH2_KNOWNHOST_KEY_SSHRSA;
        case LIBSSH2_HOSTKEY_TYPE_DSS: return LIBSSH2_KNOWNHOST_KEY_SSHDSS;
        case LIBSSH2_HOSTKEY_TYPE_ECDSA_256: return LIBSSH2_KNOWNHOST_KEY_ECDSA_256;
        case LIBSSH2_HOSTKEY_TYPE_ECDSA_384: return LIBSSH2_KNOWNHOST_KEY_ECDSA_384;
        case LIBSSH2_HOSTKEY_TYPE_ECDSA_521: return LIBSSH2_KNOWNHOST_KEY_ECDSA_521;
        case LIBSSH2_HOSTKEY_TYPE_ED25519: return LIBSSH2_KNOWNHOST_KEY_ED25519;
        default: return 0;
    }
}

QString lastSessionError(LIBSSH2_SESSION *session, const QString &fallback) {
    if (!session) return fallback;
    char *msg = nullptr;
    int len = 0;
    libssh2_session_last_error(session, &msg, &len, 0);
    if (msg && len > 0) {
        return QString::fromUtf8(msg, len);
    }
    return fallback;
}

class SftpSession {
public:
    ~SftpSession() { disconnect(); }

    bool isConnected() const { return m_session != nullptr && m_sftp != nullptr; }

    bool connectTo(const SftpPath &target, QString *error) {
        disconnect();
        ensureLibssh2Init();

        const SshHostConfig cfg = SshHostConfig::resolve(target.host);
        const QString connectHost = cfg.hostName.isEmpty() ? target.host : cfg.hostName;
        const int connectPort = (target.port != 22) ? target.port : cfg.port;
        QString connectUser = target.user;
        if (connectUser.isEmpty()) connectUser = cfg.user;
        if (connectUser.isEmpty()) connectUser = qEnvironmentVariable("USER");
        if (connectUser.isEmpty()) connectUser = qEnvironmentVariable("USERNAME");

        // TCP connect
        struct addrinfo hints {};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        struct addrinfo *res = nullptr;
        const QByteArray hostBytes = connectHost.toUtf8();
        const QByteArray portBytes = QByteArray::number(connectPort);
        const int gai = getaddrinfo(hostBytes.constData(), portBytes.constData(), &hints, &res);
        if (gai != 0 || !res) {
#ifdef Q_OS_WIN
            const QString gaiErr = QString::fromWCharArray(gai_strerror(gai));
#else
            const QString gaiErr = QString::fromUtf8(gai_strerror(gai));
#endif
            if (error) *error = QStringLiteral("Cannot resolve host %1: %2").arg(connectHost, gaiErr);
            return false;
        }

        libssh2_socket_t sock = LIBSSH2_INVALID_SOCKET;
        for (struct addrinfo *p = res; p != nullptr; p = p->ai_next) {
            sock = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
            if (sock == LIBSSH2_INVALID_SOCKET) continue;
#ifndef Q_OS_WIN
            struct timeval tv {15, 0};
            setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
            setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
#endif
            if (::connect(sock, p->ai_addr, p->ai_addrlen) == 0) {
                break;
            }
            closeSocket(sock);
            sock = LIBSSH2_INVALID_SOCKET;
        }
        freeaddrinfo(res);

        if (sock == LIBSSH2_INVALID_SOCKET) {
            if (error) *error = QStringLiteral("Failed to connect to %1:%2").arg(connectHost).arg(connectPort);
            return false;
        }
        m_sock = sock;

        m_session = libssh2_session_init();
        if (!m_session) {
            if (error) *error = QStringLiteral("Failed to initialize libssh2 session.");
            disconnect();
            return false;
        }
        libssh2_session_set_blocking(m_session, 1);
        libssh2_session_set_timeout(m_session, 30000);

        if (libssh2_session_handshake(m_session, m_sock) != 0) {
            if (error) *error = lastSessionError(m_session, QStringLiteral("SSH handshake failed."));
            disconnect();
            return false;
        }

        if (!verifyHostKey(connectHost, connectPort, error)) {
            disconnect();
            return false;
        }

        if (!authenticate(connectUser, connectHost, cfg, error)) {
            disconnect();
            return false;
        }

        m_sftp = libssh2_sftp_init(m_session);
        if (!m_sftp) {
            if (error) *error = lastSessionError(m_session, QStringLiteral("Failed to initialize SFTP subsystem."));
            disconnect();
            return false;
        }
        return true;
    }

    void disconnect() {
        if (m_sftp) {
            libssh2_sftp_shutdown(m_sftp);
            m_sftp = nullptr;
        }
        if (m_session) {
            libssh2_session_disconnect(m_session, "Normal Shutdown");
            libssh2_session_free(m_session);
            m_session = nullptr;
        }
        if (m_sock != LIBSSH2_INVALID_SOCKET) {
            closeSocket(m_sock);
            m_sock = LIBSSH2_INVALID_SOCKET;
        }
    }

    LIBSSH2_SESSION *session() const { return m_session; }
    LIBSSH2_SFTP *sftp() const { return m_sftp; }

private:
    bool verifyHostKey(const QString &host, int port, QString *error) {
        size_t len = 0;
        int type = 0;
        const char *fingerprint = libssh2_session_hostkey(m_session, &len, &type);
        if (!fingerprint || len == 0) {
            if (error) *error = QStringLiteral("Could not retrieve remote host key.");
            return false;
        }

        LIBSSH2_KNOWNHOSTS *kh = libssh2_knownhost_init(m_session);
        if (!kh) {
            if (error) *error = QStringLiteral("Failed to initialize known_hosts.");
            return false;
        }

        const QString khPath = QDir::homePath() + QStringLiteral("/.ssh/known_hosts");
        const QByteArray khBytes = QFile::encodeName(khPath);
        if (QFileInfo::exists(khPath)) {
            libssh2_knownhost_readfile(kh, khBytes.constData(), LIBSSH2_KNOWNHOST_FILE_OPENSSH);
        }

        struct libssh2_knownhost *found = nullptr;
        const QByteArray hostBytes = host.toUtf8();
        const int check = libssh2_knownhost_checkp(
            kh, hostBytes.constData(), port, fingerprint, len,
            LIBSSH2_KNOWNHOST_TYPE_PLAIN | LIBSSH2_KNOWNHOST_KEYENC_RAW, &found);

        if (check == LIBSSH2_KNOWNHOST_CHECK_MATCH) {
            libssh2_knownhost_free(kh);
            return true;
        }

        const bool isMismatch = (check == LIBSSH2_KNOWNHOST_CHECK_MISMATCH);
        const PromptCallbacks prompts = promptCallbacks();
        if (!prompts.confirmHostKey) {
            libssh2_knownhost_free(kh);
            if (error) {
                *error = isMismatch
                             ? QStringLiteral("Host key mismatch for %1:%2.").arg(host).arg(port)
                             : QStringLiteral("Unknown host key for %1:%2.").arg(host).arg(port);
            }
            return false;
        }

        const QString fpSha256 = formatSha256Fingerprint(fingerprint, len);
        const bool accepted = prompts.confirmHostKey(host, port, keyTypeName(type), fpSha256, isMismatch);
        if (!accepted) {
            libssh2_knownhost_free(kh);
            if (error) *error = QStringLiteral("Host key verification declined by user.");
            return false;
        }

        if (isMismatch && found) {
            libssh2_knownhost_del(kh, found);
        }
        const int keyBit = knownHostKeyBit(type);
        if (keyBit != 0) {
            const QByteArray hostPort = (port == 22)
                                            ? hostBytes
                                            : QStringLiteral("[%1]:%2").arg(host).arg(port).toUtf8();
            libssh2_knownhost_addc(kh, hostPort.constData(), nullptr, fingerprint, len, nullptr, 0,
                                   LIBSSH2_KNOWNHOST_TYPE_PLAIN | LIBSSH2_KNOWNHOST_KEYENC_RAW | keyBit,
                                   nullptr);
            QDir().mkpath(QFileInfo(khPath).absolutePath());
            libssh2_knownhost_writefile(kh, khBytes.constData(), LIBSSH2_KNOWNHOST_FILE_OPENSSH);
        }

        libssh2_knownhost_free(kh);
        return true;
    }

    bool authenticate(const QString &user, const QString &host, const SshHostConfig &cfg, QString *error) {
        const QByteArray userBytes = user.toUtf8();
        const char *authList = libssh2_userauth_list(m_session, userBytes.constData(),
                                                     static_cast<unsigned int>(userBytes.size()));
        if (!authList && libssh2_userauth_authenticated(m_session)) {
            return true;
        }

        // 1. Try ssh-agent
        LIBSSH2_AGENT *agent = libssh2_agent_init(m_session);
        if (agent) {
            if (libssh2_agent_connect(agent) == 0) {
                if (libssh2_agent_list_identities(agent) == 0) {
                    struct libssh2_agent_publickey *identity = nullptr;
                    struct libssh2_agent_publickey *prev = nullptr;
                    while (libssh2_agent_get_identity(agent, &identity, prev) == 0) {
                        if (libssh2_agent_userauth(agent, userBytes.constData(), identity) == 0) {
                            libssh2_agent_disconnect(agent);
                            libssh2_agent_free(agent);
                            return true;
                        }
                        prev = identity;
                    }
                }
                libssh2_agent_disconnect(agent);
            }
            libssh2_agent_free(agent);
        }

        // 2. Try IdentityFiles from ~/.ssh/config + standard keys
        QStringList keys = cfg.identityFiles;
        const QString sshDir = QDir::homePath() + QStringLiteral("/.ssh/");
        for (const QString &def : {QStringLiteral("id_ed25519"), QStringLiteral("id_ecdsa"),
                                   QStringLiteral("id_rsa")}) {
            const QString p = sshDir + def;
            if (!keys.contains(p)) keys.append(p);
        }

        const PromptCallbacks prompts = promptCallbacks();
        for (const QString &privPath : keys) {
            if (!QFileInfo::exists(privPath)) continue;
            const QString pubPath = privPath + QStringLiteral(".pub");
            const QByteArray privBytes = QFile::encodeName(privPath);
            const QByteArray pubBytes = QFile::encodeName(pubPath);
            const char *pubPtr = QFileInfo::exists(pubPath) ? pubBytes.constData() : nullptr;

            int rc = libssh2_userauth_publickey_fromfile_ex(
                m_session, userBytes.constData(), static_cast<unsigned int>(userBytes.size()),
                pubPtr, privBytes.constData(), nullptr);
            if (rc == 0) return true;

            if (prompts.askPassphrase) {
                QString passphrase;
                if (prompts.askPassphrase(privPath, &passphrase)) {
                    const QByteArray passBytes = passphrase.toUtf8();
                    rc = libssh2_userauth_publickey_fromfile_ex(
                        m_session, userBytes.constData(), static_cast<unsigned int>(userBytes.size()),
                        pubPtr, privBytes.constData(), passBytes.constData());
                    if (rc == 0) return true;
                }
            }
        }

        // 3. Password fallback
        if (prompts.askPassword) {
            QString password;
            if (prompts.askPassword(user, host, &password)) {
                const QByteArray passBytes = password.toUtf8();
                if (libssh2_userauth_password_ex(m_session, userBytes.constData(),
                                                 static_cast<unsigned int>(userBytes.size()),
                                                 passBytes.constData(),
                                                 static_cast<unsigned int>(passBytes.size()),
                                                 nullptr) == 0) {
                    return true;
                }
            }
        }

        if (error) *error = lastSessionError(m_session, QStringLiteral("SSH authentication failed for %1@%2.").arg(user, host));
        return false;
    }

    libssh2_socket_t m_sock = LIBSSH2_INVALID_SOCKET;
    LIBSSH2_SESSION *m_session = nullptr;
    LIBSSH2_SFTP *m_sftp = nullptr;
};

struct PooledSession {
    QMutex mutex;
    SftpSession session;
};

QMutex g_poolMutex;
QHash<QString, std::shared_ptr<PooledSession>> g_pool;

std::shared_ptr<PooledSession> acquirePoolSlot(const SftpPath &path, SessionPurpose purpose) {
    const QString key = QStringLiteral("%1|%2")
                            .arg(purpose == SessionPurpose::Listing ? QStringLiteral("L") : QStringLiteral("T"),
                                 path.sessionKey());
    QMutexLocker locker(&g_poolMutex);
    auto it = g_pool.find(key);
    if (it != g_pool.end()) return it.value();
    auto slot = std::make_shared<PooledSession>();
    g_pool.insert(key, slot);
    return slot;
}

bool ensureConnected(PooledSession &slot, const SftpPath &path, QString *error) {
    if (slot.session.isConnected()) return true;
    return slot.session.connectTo(path, error);
}

SftpEntry entryFromAttrs(const QString &name, const QString &fullPath, const LIBSSH2_SFTP_ATTRIBUTES &attrs) {
    SftpEntry e;
    e.name = name;
    e.path = fullPath;
    e.isDir = (attrs.flags & LIBSSH2_SFTP_ATTR_PERMISSIONS) && LIBSSH2_SFTP_S_ISDIR(attrs.permissions);
    e.isSymLink = (attrs.flags & LIBSSH2_SFTP_ATTR_PERMISSIONS) && LIBSSH2_SFTP_S_ISLNK(attrs.permissions);
    e.isHidden = name.startsWith(QLatin1Char('.'));
    if (attrs.flags & LIBSSH2_SFTP_ATTR_SIZE) {
        e.size = e.isDir ? 0 : static_cast<qint64>(attrs.filesize);
    }
    if (attrs.flags & LIBSSH2_SFTP_ATTR_ACMODTIME) {
        e.modified = QDateTime::fromSecsSinceEpoch(static_cast<qint64>(attrs.mtime));
    }
    return e;
}

}  // namespace

// --- SftpPath ---

bool SftpPath::isSftpPath(const QString &path) {
    return path.startsWith(QLatin1StringView("sftp://"), Qt::CaseInsensitive);
}

SftpPath SftpPath::parse(const QString &path) {
    SftpPath out;
    if (!isSftpPath(path)) return out;

    const QUrl url(path);
    if (!url.isValid() || url.host().isEmpty()) return out;

    out.user = url.userName();
    out.host = url.host();
    out.port = url.port(22);
    out.remotePath = normalizeRemotePath(url.path());
    return out;
}

QString SftpPath::toString() const {
    if (!isValid()) return {};
    QString s = QStringLiteral("sftp://");
    if (!user.isEmpty()) {
        s += user + QLatin1Char('@');
    }
    s += host;
    if (port != 22 && port > 0) {
        s += QLatin1Char(':') + QString::number(port);
    }
    s += normalizeRemotePath(remotePath);
    return s;
}

QString SftpPath::sessionKey() const {
    return QStringLiteral("%1@%2:%3").arg(user, host).arg(port);
}

QString SftpPath::join(const QString &baseSftpPath, const QString &childName) {
    SftpPath p = parse(baseSftpPath);
    if (!p.isValid()) return {};
    QString cleanChild = childName;
    while (cleanChild.startsWith(QLatin1Char('/'))) cleanChild.remove(0, 1);
    while (cleanChild.endsWith(QLatin1Char('/'))) cleanChild.chop(1);
    if (cleanChild.isEmpty()) return p.toString();

    if (p.remotePath == QLatin1StringView("/")) {
        p.remotePath = QLatin1Char('/') + cleanChild;
    } else {
        p.remotePath = p.remotePath + QLatin1Char('/') + cleanChild;
    }
    return p.toString();
}

QString SftpPath::parentOf(const QString &sftpPath) {
    SftpPath p = parse(sftpPath);
    if (!p.isValid()) return {};
    const QString norm = normalizeRemotePath(p.remotePath);
    if (norm == QLatin1StringView("/")) return {};
    const int slash = norm.lastIndexOf(QLatin1Char('/'));
    p.remotePath = (slash <= 0) ? QStringLiteral("/") : norm.left(slash);
    return p.toString();
}

// --- SshHostConfig ---

SshHostConfig SshHostConfig::parseConfigFile(const QString &configPath, const QString &hostAlias) {
    SshHostConfig result;
    QFile file(configPath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return result;

    bool activeMatch = true;
    bool hasHostName = false;
    bool hasUser = false;
    bool hasPort = false;

    QTextStream in(&file);
    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) continue;

        const int eqIdx = line.indexOf(QLatin1Char('='));
        QString key;
        QString val;
        if (eqIdx > 0 && !line.left(eqIdx).contains(QLatin1Char(' '))) {
            key = line.left(eqIdx).trimmed().toLower();
            val = line.mid(eqIdx + 1).trimmed();
        } else {
            const int spIdx = line.indexOf(QRegularExpression(QStringLiteral("\\s+")));
            if (spIdx <= 0) continue;
            key = line.left(spIdx).trimmed().toLower();
            val = line.mid(spIdx).trimmed();
        }

        if (key == QLatin1StringView("host")) {
            const QStringList patterns = val.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
            bool matched = false;
            bool negated = false;
            for (const QString &pat : patterns) {
                if (pat.startsWith(QLatin1Char('!'))) {
                    if (wildcardMatch(pat.mid(1), hostAlias)) {
                        negated = true;
                        break;
                    }
                } else if (wildcardMatch(pat, hostAlias)) {
                    matched = true;
                }
            }
            activeMatch = matched && !negated;
            continue;
        }

        if (!activeMatch) continue;

        if (key == QLatin1StringView("hostname") && !hasHostName) {
            result.hostName = val;
            hasHostName = true;
        } else if (key == QLatin1StringView("user") && !hasUser) {
            result.user = val;
            hasUser = true;
        } else if (key == QLatin1StringView("port") && !hasPort) {
            bool ok = false;
            const int p = val.toInt(&ok);
            if (ok && p > 0 && p <= 65535) {
                result.port = p;
                hasPort = true;
            }
        } else if (key == QLatin1StringView("identityfile")) {
            const QString expanded = expandTilde(val);
            if (!result.identityFiles.contains(expanded)) {
                result.identityFiles.append(expanded);
            }
        }
    }
    return result;
}

SshHostConfig SshHostConfig::resolve(const QString &hostAlias) {
    return parseConfigFile(QDir::homePath() + QStringLiteral("/.ssh/config"), hostAlias);
}

// --- Prompt Callbacks ---

void setPromptCallbacks(PromptCallbacks callbacks) {
    QMutexLocker locker(&g_promptMutex);
    g_prompts = std::move(callbacks);
}

PromptCallbacks promptCallbacks() {
    QMutexLocker locker(&g_promptMutex);
    return g_prompts;
}

// --- Operations ---

bool listEntries(const QString &sftpPath, QList<SftpEntry> *out, QString *error) {
    if (out) out->clear();
    const SftpPath parsed = SftpPath::parse(sftpPath);
    if (!parsed.isValid()) {
        if (error) *error = QStringLiteral("Invalid SFTP path: %1").arg(sftpPath);
        return false;
    }

    auto slot = acquirePoolSlot(parsed, SessionPurpose::Listing);
    QMutexLocker locker(&slot->mutex);
    if (!ensureConnected(*slot, parsed, error)) return false;

    const QByteArray dirBytes = parsed.remotePath.toUtf8();
    LIBSSH2_SFTP_HANDLE *handle = libssh2_sftp_opendir(slot->session.sftp(), dirBytes.constData());
    if (!handle) {
        const QString err = lastSessionError(slot->session.session(), QStringLiteral("Cannot open remote folder."));
        // Reconnect once if transport dropped
        slot->session.disconnect();
        if (!ensureConnected(*slot, parsed, error)) return false;
        handle = libssh2_sftp_opendir(slot->session.sftp(), dirBytes.constData());
        if (!handle) {
            if (error) *error = lastSessionError(slot->session.session(), err);
            return false;
        }
    }

    char buffer[1024];
    char longentry[2048];
    LIBSSH2_SFTP_ATTRIBUTES attrs;
    while (true) {
        std::memset(&attrs, 0, sizeof(attrs));
        const int rc = libssh2_sftp_readdir_ex(handle, buffer, sizeof(buffer) - 1,
                                               longentry, sizeof(longentry), &attrs);
        if (rc <= 0) break;
        buffer[rc] = '\0';
        const QString name = QString::fromUtf8(buffer, rc);
        if (name == QLatin1StringView(".") || name == QLatin1StringView("..")) continue;
        if (out) {
            out->append(entryFromAttrs(name, SftpPath::join(sftpPath, name), attrs));
        }
    }

    libssh2_sftp_closedir(handle);
    return true;
}

bool stat(const QString &sftpPath, SftpEntry *out, QString *error, SessionPurpose purpose) {
    const SftpPath parsed = SftpPath::parse(sftpPath);
    if (!parsed.isValid()) {
        if (error) *error = QStringLiteral("Invalid SFTP path: %1").arg(sftpPath);
        return false;
    }

    auto slot = acquirePoolSlot(parsed, purpose);
    QMutexLocker locker(&slot->mutex);
    if (!ensureConnected(*slot, parsed, error)) return false;

    LIBSSH2_SFTP_ATTRIBUTES attrs {};
    const QByteArray pathBytes = parsed.remotePath.toUtf8();
    if (libssh2_sftp_stat(slot->session.sftp(), pathBytes.constData(), &attrs) != 0) {
        if (error) *error = lastSessionError(slot->session.session(), QStringLiteral("Remote stat failed."));
        return false;
    }

    if (out) {
        const QString name = QFileInfo(parsed.remotePath).fileName();
        *out = entryFromAttrs(name, parsed.toString(), attrs);
    }
    return true;
}

bool downloadFile(const QString &sftpSrc, const QString &localDst,
                  FileOps::Progress &progress, QString *error) {
    const SftpPath parsed = SftpPath::parse(sftpSrc);
    if (!parsed.isValid()) {
        if (error) *error = QStringLiteral("Invalid SFTP path: %1").arg(sftpSrc);
        return false;
    }

    auto slot = acquirePoolSlot(parsed, SessionPurpose::Transfer);
    QMutexLocker locker(&slot->mutex);
    if (!ensureConnected(*slot, parsed, error)) return false;

    const QByteArray srcBytes = parsed.remotePath.toUtf8();
    LIBSSH2_SFTP_HANDLE *handle = libssh2_sftp_open(slot->session.sftp(), srcBytes.constData(),
                                                    LIBSSH2_FXF_READ, 0);
    if (!handle) {
        if (error) *error = lastSessionError(slot->session.session(), QStringLiteral("Cannot open remote file for reading."));
        return false;
    }

    LIBSSH2_SFTP_ATTRIBUTES attrs {};
    qint64 totalBytes = 0;
    if (libssh2_sftp_fstat(handle, &attrs) == 0 && (attrs.flags & LIBSSH2_SFTP_ATTR_SIZE)) {
        totalBytes = static_cast<qint64>(attrs.filesize);
    }

    QFile outFile(localDst);
    if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        libssh2_sftp_close(handle);
        if (error) *error = QStringLiteral("Cannot open local file for writing: %1").arg(outFile.errorString());
        return false;
    }

    char buf[65536];
    qint64 copied = 0;
    bool ok = true;
    while (true) {
        if (!progress.tick(copied, totalBytes, copied, totalBytes, sftpSrc)) {
            ok = false;
            break;
        }
        const ssize_t n = libssh2_sftp_read(handle, buf, sizeof(buf));
        if (n == 0) break;
        if (n < 0) {
            if (error) *error = lastSessionError(slot->session.session(), QStringLiteral("SFTP read error."));
            ok = false;
            break;
        }
        if (outFile.write(buf, n) != n) {
            if (error) *error = QStringLiteral("Local write error: %1").arg(outFile.errorString());
            ok = false;
            break;
        }
        copied += n;
        if (!progress.tick(copied, totalBytes, copied, totalBytes, sftpSrc)) {
            ok = false;
            break;
        }
    }

    outFile.close();
    libssh2_sftp_close(handle);
    if (!ok) {
        QFile::remove(localDst);
    }
    return ok;
}

bool uploadFileAtomic(const QString &localSrc, const QString &sftpDst,
                      FileOps::Progress &progress, QString *error) {
    const SftpPath parsed = SftpPath::parse(sftpDst);
    if (!parsed.isValid()) {
        if (error) *error = QStringLiteral("Invalid SFTP path: %1").arg(sftpDst);
        return false;
    }

    QFile inFile(localSrc);
    if (!inFile.open(QIODevice::ReadOnly)) {
        if (error) *error = QStringLiteral("Cannot open local file: %1").arg(inFile.errorString());
        return false;
    }
    const qint64 totalBytes = inFile.size();

    auto slot = acquirePoolSlot(parsed, SessionPurpose::Transfer);
    QMutexLocker locker(&slot->mutex);
    if (!ensureConnected(*slot, parsed, error)) return false;

    const QFileInfo dstInfo(parsed.remotePath);
    const QString dir = dstInfo.path();
    const QString randTag = QUuid::createUuid().toString(QUuid::Id128).left(8);
    const QString tempRemote = (dir == QLatin1StringView("/") ? QStringLiteral("/") : dir + QLatin1Char('/'))
                               + QLatin1Char('.') + dstInfo.fileName() + QStringLiteral(".part.") + randTag;

    const QByteArray tempBytes = tempRemote.toUtf8();
    const QByteArray finalBytes = parsed.remotePath.toUtf8();

    LIBSSH2_SFTP_HANDLE *handle = libssh2_sftp_open(
        slot->session.sftp(), tempBytes.constData(),
        LIBSSH2_FXF_WRITE | LIBSSH2_FXF_CREAT | LIBSSH2_FXF_TRUNC,
        LIBSSH2_SFTP_S_IRUSR | LIBSSH2_SFTP_S_IWUSR | LIBSSH2_SFTP_S_IRGRP | LIBSSH2_SFTP_S_IROTH);
    if (!handle) {
        if (error) *error = lastSessionError(slot->session.session(), QStringLiteral("Cannot create remote temp file."));
        return false;
    }

    char buf[65536];
    qint64 sent = 0;
    bool ok = true;
    while (!inFile.atEnd()) {
        if (!progress.tick(sent, totalBytes, sent, totalBytes, sftpDst)) {
            ok = false;
            break;
        }
        const qint64 n = inFile.read(buf, sizeof(buf));
        if (n < 0) {
            if (error) *error = QStringLiteral("Local read error: %1").arg(inFile.errorString());
            ok = false;
            break;
        }
        qint64 offset = 0;
        while (offset < n) {
            const ssize_t w = libssh2_sftp_write(handle, buf + offset, static_cast<size_t>(n - offset));
            if (w < 0) {
                if (error) *error = lastSessionError(slot->session.session(), QStringLiteral("SFTP write error."));
                ok = false;
                break;
            }
            offset += w;
        }
        if (!ok) break;
        sent += n;
        if (!progress.tick(sent, totalBytes, sent, totalBytes, sftpDst)) {
            ok = false;
            break;
        }
    }

    libssh2_sftp_close(handle);

    if (!ok) {
        libssh2_sftp_unlink(slot->session.sftp(), tempBytes.constData());
        return false;
    }

    const int rc = libssh2_sftp_rename_ex(
        slot->session.sftp(),
        tempBytes.constData(), static_cast<unsigned int>(tempBytes.size()),
        finalBytes.constData(), static_cast<unsigned int>(finalBytes.size()),
        LIBSSH2_SFTP_RENAME_OVERWRITE | LIBSSH2_SFTP_RENAME_ATOMIC | LIBSSH2_SFTP_RENAME_NATIVE);
    if (rc != 0) {
        libssh2_sftp_unlink(slot->session.sftp(), tempBytes.constData());
        if (error) *error = lastSessionError(slot->session.session(), QStringLiteral("Failed to rename temp file to target."));
        return false;
    }
    return true;
}

bool mkdir(const QString &sftpPath, QString *error, SessionPurpose purpose) {
    const SftpPath parsed = SftpPath::parse(sftpPath);
    if (!parsed.isValid()) {
        if (error) *error = QStringLiteral("Invalid SFTP path: %1").arg(sftpPath);
        return false;
    }
    auto slot = acquirePoolSlot(parsed, purpose);
    QMutexLocker locker(&slot->mutex);
    if (!ensureConnected(*slot, parsed, error)) return false;

    const QByteArray pathBytes = parsed.remotePath.toUtf8();
    if (libssh2_sftp_mkdir(slot->session.sftp(), pathBytes.constData(), 0755) != 0) {
        if (error) *error = lastSessionError(slot->session.session(), QStringLiteral("Failed to create remote directory."));
        return false;
    }
    return true;
}

bool rename(const QString &sftpSrc, const QString &sftpDst, bool overwrite, QString *error, SessionPurpose purpose) {
    const SftpPath src = SftpPath::parse(sftpSrc);
    const SftpPath dst = SftpPath::parse(sftpDst);
    if (!src.isValid() || !dst.isValid() || src.sessionKey() != dst.sessionKey()) {
        if (error) *error = QStringLiteral("Remote rename requires paths on the same SFTP session.");
        return false;
    }

    auto slot = acquirePoolSlot(src, purpose);
    QMutexLocker locker(&slot->mutex);
    if (!ensureConnected(*slot, src, error)) return false;

    const QByteArray srcBytes = src.remotePath.toUtf8();
    const QByteArray dstBytes = dst.remotePath.toUtf8();
    long flags = LIBSSH2_SFTP_RENAME_ATOMIC | LIBSSH2_SFTP_RENAME_NATIVE;
    if (overwrite) flags |= LIBSSH2_SFTP_RENAME_OVERWRITE;

    if (libssh2_sftp_rename_ex(slot->session.sftp(),
                               srcBytes.constData(), static_cast<unsigned int>(srcBytes.size()),
                               dstBytes.constData(), static_cast<unsigned int>(dstBytes.size()),
                               flags) != 0) {
        if (error) *error = lastSessionError(slot->session.session(), QStringLiteral("Failed to rename remote item."));
        return false;
    }
    return true;
}

namespace {
bool removeRecursiveLocked(LIBSSH2_SFTP *sftp, LIBSSH2_SESSION *session, const QString &remotePath,
                           FileOps::Progress &progress, QString *error) {
    if (!progress.tick(0, 0, remotePath)) return false;

    const QByteArray pathBytes = remotePath.toUtf8();
    LIBSSH2_SFTP_ATTRIBUTES attrs {};
    if (libssh2_sftp_lstat(sftp, pathBytes.constData(), &attrs) != 0) {
        if (error) *error = lastSessionError(session, QStringLiteral("Cannot stat remote path."));
        return false;
    }

    const bool isDir = (attrs.flags & LIBSSH2_SFTP_ATTR_PERMISSIONS) && LIBSSH2_SFTP_S_ISDIR(attrs.permissions);
    if (!isDir) {
        if (libssh2_sftp_unlink(sftp, pathBytes.constData()) != 0) {
            if (error) *error = lastSessionError(session, QStringLiteral("Cannot delete remote file."));
            return false;
        }
        return true;
    }

    LIBSSH2_SFTP_HANDLE *handle = libssh2_sftp_opendir(sftp, pathBytes.constData());
    if (!handle) {
        if (error) *error = lastSessionError(session, QStringLiteral("Cannot open remote directory."));
        return false;
    }

    QStringList children;
    char buffer[1024];
    LIBSSH2_SFTP_ATTRIBUTES childAttrs {};
    while (true) {
        const int rc = libssh2_sftp_readdir(handle, buffer, sizeof(buffer) - 1, &childAttrs);
        if (rc <= 0) break;
        buffer[rc] = '\0';
        const QString name = QString::fromUtf8(buffer, rc);
        if (name == QLatin1StringView(".") || name == QLatin1StringView("..")) continue;
        children.append(name);
    }
    libssh2_sftp_closedir(handle);

    for (const QString &child : children) {
        const QString childPath = (remotePath == QLatin1StringView("/") ? QStringLiteral("/") : remotePath + QLatin1Char('/')) + child;
        if (!removeRecursiveLocked(sftp, session, childPath, progress, error)) return false;
    }

    if (libssh2_sftp_rmdir(sftp, pathBytes.constData()) != 0) {
        if (error) *error = lastSessionError(session, QStringLiteral("Cannot remove remote directory."));
        return false;
    }
    return true;
}
}  // namespace

bool removeRecursive(const QString &sftpPath, FileOps::Progress &progress, QString *error, SessionPurpose purpose) {
    const SftpPath parsed = SftpPath::parse(sftpPath);
    if (!parsed.isValid()) {
        if (error) *error = QStringLiteral("Invalid SFTP path: %1").arg(sftpPath);
        return false;
    }

    auto slot = acquirePoolSlot(parsed, purpose);
    QMutexLocker locker(&slot->mutex);
    if (!ensureConnected(*slot, parsed, error)) return false;

    return removeRecursiveLocked(slot->session.sftp(), slot->session.session(), parsed.remotePath, progress, error);
}

void invalidateSession(const QString &sftpPath) {
    const SftpPath parsed = SftpPath::parse(sftpPath);
    if (!parsed.isValid()) return;
    const QString sk = parsed.sessionKey();
    QMutexLocker locker(&g_poolMutex);
    g_pool.remove(QStringLiteral("L|") + sk);
    g_pool.remove(QStringLiteral("T|") + sk);
}

}  // namespace Sftp
