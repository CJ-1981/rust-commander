#pragma once

#include "ops/FileOps.h"

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

// SFTP virtual folder support using libssh2 (BSD-3-Clause).
// Maintains separate pooled sessions for directory listing vs. OperationRunner
// transfers so a long transfer never blocks browsing.
namespace Sftp {

struct SftpPath {
    QString user;
    QString host;
    int port = 22;
    QString remotePath;  // normalized: starts with '/', no trailing '/' except "/"

    bool isValid() const { return !host.isEmpty(); }
    QString toString() const;
    QString sessionKey() const;

    static bool isSftpPath(const QString &path);
    static SftpPath parse(const QString &path);
    static QString join(const QString &baseSftpPath, const QString &childName);
    static QString parentOf(const QString &sftpPath);
};

struct SftpEntry {
    QString name;
    QString path;  // full sftp://... virtual path
    qint64 size = 0;
    QDateTime modified;
    bool isDir = false;
    bool isSymLink = false;
    bool isHidden = false;
};

struct SshHostConfig {
    QString hostName;
    QString user;
    int port = 22;
    QStringList identityFiles;

    static SshHostConfig parseConfigFile(const QString &configPath, const QString &hostAlias);
    static SshHostConfig resolve(const QString &hostAlias);
};

enum class SessionPurpose {
    Listing,
    Transfer,
};

struct PromptCallbacks {
    // Returns true if user trusts the host key (TOFU).
    std::function<bool(const QString &host, int port, const QString &keyType,
                       const QString &fingerprintSha256, bool isMismatch)>
        confirmHostKey;
    // Returns true if user provided a passphrase.
    std::function<bool(const QString &keyPath, QString *passphrase)> askPassphrase;
    // Returns true if user provided a password.
    std::function<bool(const QString &user, const QString &host, QString *password)> askPassword;
};

// Registers UI prompt callbacks (typically wired to Dialogs on the GUI thread).
void setPromptCallbacks(PromptCallbacks callbacks);
PromptCallbacks promptCallbacks();

// Lists immediate children at `sftpPath` using the Listing session pool.
bool listEntries(const QString &sftpPath, QList<SftpEntry> *out, QString *error);

// Stats a single remote path.
bool stat(const QString &sftpPath, SftpEntry *out, QString *error,
          SessionPurpose purpose = SessionPurpose::Transfer);

// Streams a remote file to a local file with byte-level progress and cancellation.
bool downloadFile(const QString &sftpSrc, const QString &localDst,
                  FileOps::Progress &progress, QString *error);

// Uploads a local file atomically to `sftpDst` via a temporary `.name.part.<rand>`
// file in the destination directory, renaming to `sftpDst` only after all bytes
// are written and flushed. Cleans up the temp file on error or cancellation.
bool uploadFileAtomic(const QString &localSrc, const QString &sftpDst,
                      FileOps::Progress &progress, QString *error);

// Creates a remote directory.
bool mkdir(const QString &sftpPath, QString *error,
           SessionPurpose purpose = SessionPurpose::Transfer);

// Renames/moves a remote path within the same SFTP session.
bool rename(const QString &sftpSrc, const QString &sftpDst, bool overwrite, QString *error,
            SessionPurpose purpose = SessionPurpose::Transfer);

// Recursively removes a remote file or directory.
bool removeRecursive(const QString &sftpPath, FileOps::Progress &progress, QString *error,
                     SessionPurpose purpose = SessionPurpose::Transfer);

// Drops cached session(s) for `sftpPath` so the next call reconnects.
void invalidateSession(const QString &sftpPath);

}  // namespace Sftp
