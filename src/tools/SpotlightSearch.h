#pragma once

#include "panels/FileModel.h"

#include <QByteArray>
#include <QObject>
#include <QProcess>
#include <QString>

#ifdef Q_OS_MACOS

// Whole-machine Spotlight search and Recents on macOS, backed by `mdfind -0`.
// Streams FileEntry batches from NUL-delimited stdout and supports cancellation
// and a configurable result cap.
class SpotlightSearch : public QObject {
    Q_OBJECT

public:
    static constexpr int kDefaultMaxResults = 10000;
    static constexpr int kDefaultRecentsMaxResults = 200;

    explicit SpotlightSearch(QObject *parent = nullptr);
    ~SpotlightSearch() override;

    // Search the macOS Spotlight index by filename.
    void searchByName(const QString &query, int maxResults = kDefaultMaxResults);

    // Query Spotlight for recently used files, ordered newest-first.
    void searchRecents(int maxResults = kDefaultRecentsMaxResults);

    // Cancel any running search.
    void stop();

    bool isRunning() const;
    bool isCapped() const { return m_capped; }
    bool wasStopped() const { return m_stopped; }

signals:
    void entriesFound(const QList<FileEntry> &entries);
    void finished(int totalCount, bool capped, bool stopped);
    void failed(const QString &error);

private:
    void startMdfind(const QStringList &args, int maxResults, bool recentsMode);
    void onReadyRead();
    void onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus);
    void onProcessError(QProcess::ProcessError error);
    void processBuffer();
    static FileEntry entryFromPath(const QString &path);

    QProcess *m_process = nullptr;
    QByteArray m_buffer;
    QList<FileEntry> m_recentsBuffer;
    int m_maxResults = kDefaultMaxResults;
    int m_count = 0;
    bool m_recentsMode = false;
    bool m_capped = false;
    bool m_stopped = false;
};

#endif // Q_OS_MACOS
