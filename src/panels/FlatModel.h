#pragma once

#include "FileModel.h"
#include "tools/FileSearch.h"

#include <QFutureWatcher>
#include <QMutex>
#include <QThreadPool>
#include <QTimer>

#include <atomic>
#include <memory>
#include <optional>

// The files of a folder and of everything under it, as one list.
// A FileModel whose listing is a walk, not one folder: the records are the
// same, the columns and roles are the same, and LocationColumn says where
// each file is.
class FlatModel : public FileModel {
    Q_OBJECT

public:
    static constexpr int kMaxResults = 20000;

    explicit FlatModel(QObject *parent = nullptr);
    ~FlatModel() override;

    // The smallest size a Find-big-files listing keeps; -1: no floor
    // (the flat view). Survives a reload().
    void setMinSize(qint64 bytes);
    qint64 minSize() const { return m_minSize; }

    // Optional explicit root folders for Branch View on Selected Folders.
    // Empty means walk the path passed to load().
    void setRoots(const QStringList &roots);
    QStringList roots() const { return m_roots; }

    bool isCapped() const { return m_capped; }
    bool wasStopped() const { return m_summary && m_summary->stopped; }
    void stop();

    // External non-folder listing (e.g. SpotlightSearch / Recents).
    void beginExternalListing();
    void appendExternalEntries(const QList<FileEntry> &entries);
    void finishExternalListing(bool capped, bool stopped);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

protected:
    void load(const QString &path) override;

private:
    void takePending();
    void onWalkFinished();

    struct Shared {
        QMutex mutex;
        QList<FileEntry> pending;
    };

    QThreadPool m_walkPool;
    QTimer m_take;
    std::shared_ptr<Shared> m_shared;
    std::shared_ptr<std::atomic<bool>> m_walkCancel;
    QFutureWatcher<FileSearch::Summary> *m_watcher = nullptr;
    std::optional<FileSearch::Summary> m_summary;
    QStringList m_roots;
    qint64 m_minSize = -1;
    bool m_capped = false;
    bool m_firstBatch = true;
    quint64 m_walkGen = 0;
};
