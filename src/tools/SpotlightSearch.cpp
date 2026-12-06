#include "SpotlightSearch.h"

#ifdef Q_OS_MACOS

#include <QFileInfo>
#include <QMimeDatabase>

#include <algorithm>

namespace {
QMimeDatabase &mimeDb()
{
    static QMimeDatabase db;
    return db;
}
} // namespace

SpotlightSearch::SpotlightSearch(QObject *parent)
    : QObject(parent)
{
}

SpotlightSearch::~SpotlightSearch()
{
    stop();
}

void SpotlightSearch::searchByName(const QString &query, int maxResults)
{
    const QString trimmed = query.trimmed();
    if (trimmed.isEmpty()) {
        stop();
        m_capped = false;
        m_stopped = false;
        m_count = 0;
        emit finished(0, false, false);
        return;
    }
    startMdfind({QStringLiteral("-0"), QStringLiteral("-name"), trimmed},
                maxResults > 0 ? maxResults : kDefaultMaxResults, false);
}

void SpotlightSearch::searchRecents(int maxResults)
{
    const int cap = maxResults > 0 ? maxResults : kDefaultRecentsMaxResults;
    startMdfind({QStringLiteral("-0"), QStringLiteral("kMDItemLastUsedDate >= $time.today(-30)")},
                cap, true);
}

void SpotlightSearch::stop()
{
    if (!m_process) {
        return;
    }
    m_stopped = true;
    if (m_process->state() != QProcess::NotRunning) {
        m_process->disconnect(this);
        m_process->kill();
        m_process->waitForFinished(500);
    }
    m_process->deleteLater();
    m_process = nullptr;
    m_buffer.clear();
    m_recentsBuffer.clear();
}

bool SpotlightSearch::isRunning() const
{
    return m_process && m_process->state() != QProcess::NotRunning;
}

void SpotlightSearch::startMdfind(const QStringList &args, int maxResults, bool recentsMode)
{
    stop();
    m_buffer.clear();
    m_recentsBuffer.clear();
    m_maxResults = maxResults;
    m_count = 0;
    m_recentsMode = recentsMode;
    m_capped = false;
    m_stopped = false;

    m_process = new QProcess(this);
    connect(m_process, &QProcess::readyReadStandardOutput,
            this, &SpotlightSearch::onReadyRead);
    connect(m_process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, &SpotlightSearch::onProcessFinished);
    connect(m_process, &QProcess::errorOccurred,
            this, &SpotlightSearch::onProcessError);

    m_process->start(QStringLiteral("/usr/bin/mdfind"), args);
}

void SpotlightSearch::onReadyRead()
{
    if (!m_process) {
        return;
    }
    m_buffer.append(m_process->readAllStandardOutput());
    processBuffer();
}

void SpotlightSearch::processBuffer()
{
    QList<FileEntry> batch;
    int start = 0;
    while (true) {
        const int nul = m_buffer.indexOf('\0', start);
        if (nul < 0) {
            break;
        }
        const QByteArray rawPath = m_buffer.mid(start, nul - start);
        start = nul + 1;
        if (rawPath.isEmpty()) {
            continue;
        }
        const QString path = QString::fromUtf8(rawPath);
        FileEntry entry = entryFromPath(path);
        if (m_recentsMode) {
            if (entry.isDir) {
                continue;
            }
            m_recentsBuffer.append(std::move(entry));
            ++m_count;
            // Collect up to 5x cap for recents before sorting, or cap if huge
            if (m_count >= m_maxResults * 5) {
                m_capped = true;
                break;
            }
        } else {
            batch.append(std::move(entry));
            ++m_count;
            if (m_count >= m_maxResults) {
                m_capped = true;
                break;
            }
        }
    }
    if (start > 0) {
        m_buffer.remove(0, start);
    }
    if (!batch.isEmpty()) {
        emit entriesFound(batch);
    }
    if (m_capped && m_process && m_process->state() != QProcess::NotRunning) {
        m_process->disconnect(this);
        m_process->kill();
        m_process->waitForFinished(500);
        m_process->deleteLater();
        m_process = nullptr;
        m_buffer.clear();
        if (m_recentsMode) {
            std::sort(m_recentsBuffer.begin(), m_recentsBuffer.end(),
                      [](const FileEntry &a, const FileEntry &b) {
                          return a.modified > b.modified;
                      });
            if (m_recentsBuffer.size() > m_maxResults) {
                m_recentsBuffer.resize(m_maxResults);
            }
            m_count = m_recentsBuffer.size();
            if (!m_recentsBuffer.isEmpty()) {
                emit entriesFound(m_recentsBuffer);
            }
            m_recentsBuffer.clear();
        }
        emit finished(m_count, true, false);
    }
}

void SpotlightSearch::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    if (m_process) {
        m_buffer.append(m_process->readAllStandardOutput());
        processBuffer();
        if (m_capped) {
            return;
        }
        const QString err = QString::fromUtf8(m_process->readAllStandardError()).trimmed();
        m_process->deleteLater();
        m_process = nullptr;

        if (exitStatus == QProcess::CrashExit || exitCode != 0) {
            m_recentsBuffer.clear();
            emit failed(err.isEmpty() ? tr("Spotlight search failed (exit %1)").arg(exitCode) : err);
            return;
        }
    }

    if (m_recentsMode) {
        std::sort(m_recentsBuffer.begin(), m_recentsBuffer.end(),
                  [](const FileEntry &a, const FileEntry &b) {
                      return a.modified > b.modified;
                  });
        if (m_recentsBuffer.size() > m_maxResults) {
            m_recentsBuffer.resize(m_maxResults);
            m_capped = true;
        }
        m_count = m_recentsBuffer.size();
        if (!m_recentsBuffer.isEmpty()) {
            emit entriesFound(m_recentsBuffer);
        }
        m_recentsBuffer.clear();
    }

    emit finished(m_count, m_capped, m_stopped);
}

void SpotlightSearch::onProcessError(QProcess::ProcessError error)
{
    Q_UNUSED(error);
    const QString err = m_process ? m_process->errorString() : tr("Spotlight process error");
    if (m_process) {
        m_process->deleteLater();
        m_process = nullptr;
    }
    m_buffer.clear();
    m_recentsBuffer.clear();
    emit failed(err);
}

FileEntry SpotlightSearch::entryFromPath(const QString &path)
{
    const QFileInfo info(path);
    FileEntry entry;
    entry.name = info.fileName();
    entry.path = info.absoluteFilePath();
    entry.location = info.absolutePath();
    entry.isDir = info.isDir();
    entry.isSymLink = info.isSymLink();
    entry.isHidden = info.isHidden();
    entry.modified = info.lastModified();
    entry.created = info.birthTime();
    if (!entry.isDir) {
        entry.size = info.size();
        entry.suffix = fileExtension(entry.name).toLower();
        entry.type = mimeDb().mimeTypeForFile(info, QMimeDatabase::MatchExtension).comment();
    } else {
        entry.type = QStringLiteral("Folder");
    }
    return entry;
}

#endif // Q_OS_MACOS
