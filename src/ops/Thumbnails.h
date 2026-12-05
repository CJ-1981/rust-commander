#pragma once

#include <QCache>
#include <QDateTime>
#include <QHash>
#include <QImage>
#include <QObject>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QThreadPool>

#include <atomic>

// The thumbnail engine of a pane (SPEC-THUMB-001): what makes a file an
// image, how a thumbnail is keyed and decoded, and where the session keeps
// the finished pictures. No widgets here; the GUI thread and the provider's
// worker threads meet in the store, whose memory cache stays on the GUI
// thread alone.
namespace Thumbnails {

// One ask for a thumbnail: the file, what it was like when the row was
// drawn, and the picture that is wanted. The key is built from all of it, so
// a file that has changed is never answered from its stored thumbnail.
struct Request {
    QString path;
    qint64 size = 0;
    QDateTime modified;
    int edge = 0;
    qreal ratio = 1.0;
};

// The suffixes this process's image readers report as readable, lower-case,
// with "svg" added (rendered by Qt Svg, not by a suffix the readers list).
QStringList readableSuffixes();

// Whether `path` names a picture this process can read: the suffix, case
// forgotten, against the readers' list; a folder is never an image. The
// two-argument form asks against a list the caller hands in — what a machine
// with fewer plugins would report.
bool isImagePath(const QString &path);
bool isImagePath(const QString &path, const QStringList &suffixes);

// The cache key of a request: SHA-256 over the path, the size, the
// modification time, the edge and the pixel ratio.
QString keyFor(const Request &request);

// Decodes `request.path` into a picture square-fitted into `edge * ratio`
// pixels on a transparent canvas. False, with `out` left null, when the file
// cannot be read or decoded: no thumbnail is made of a broken picture, and
// nothing is reported.
bool render(const Request &request, QImage *out);

}  // namespace Thumbnails

// The thumbnails of the session: a bounded memory cache, and the same
// pictures on disk under one folder — written atomically, capped, the oldest
// files shed first. One store is shared by every pane of the process, built
// on the user's cache location; tests redirect it with setSharedRoot.
class ThumbnailStore {
public:
    explicit ThumbnailStore(const QString &root = QString(),
                            qint64 maxDiskBytes = 200 * 1024 * 1024,
                            int maxMemoryCost = 64 * 1024 * 1024);

    // The process-wide store. Its folder is not chosen until the first
    // write: a session that never switches thumbnails on never touches the
    // user's cache.
    static ThumbnailStore &shared();
    // Puts the shared store on `folder` and empties it. Tests do this in
    // their fixture, as Settings::storeIn does for the settings.
    static void setSharedRoot(const QString &folder);

    // The picture under `key` from the memory cache only; a null image when
    // it is not there.
    QImage find(const QString &key) const;
    // The picture under `key` from the disk file; any thread. A null image
    // when there is no file or a corrupt one — which is then removed, the
    // byte total corrected, and the caller decodes the source instead.
    QImage readDisk(const QString &key) const;
    // Keeps `image` in memory and writes it to disk as one PNG named by the
    // key. The disk folder is made here, at the first write.
    void insert(const QString &key, const QImage &image);

    // The bytes the disk folder holds now.
    qint64 diskBytes() const;
    // How often the folder has been scanned for a byte total — the first
    // total, and one scan per eviction batch. A test's view of the lazy
    // total.
    int scanCount() const { return m_scans.load(std::memory_order_relaxed); }
    // The cost the memory cache carries now; every entry costs
    // QImage::sizeInBytes(). A test's view of the bound.
    int memoryCost() const { return m_memory.totalCost(); }

private:
    QString effectiveRoot() const;
    qint64 scanFolder() const;
    void ensureTotal() const;
    void evictToCap();

    QString m_root;   // an explicit root; empty: the shared root, or the
                      // user's cache location, decided at the first need
    qint64 m_maxDiskBytes;
    int m_maxMemoryCost;
    mutable QCache<QString, QImage> m_memory;
    // The byte total is read by one scan, the first time it is needed, and
    // kept up to date from then on; readDisk corrects it from any thread.
    mutable std::atomic<qint64> m_totalBytes{0};
    mutable std::atomic<bool> m_totalKnown{false};
    mutable std::atomic<int> m_scans{0};
    // Set by a failed write: the rest of the session writes nothing (and
    // reports nothing). GUI thread only.
    bool m_diskBroken = false;

    static QString m_sharedRoot;
};

// The maker of thumbnails for one pane. The work runs on the provider's own
// two worker threads — a disk hit is read and decoded there, never on the
// GUI thread, and never on the threads that list a folder or measure one —
// and every finished picture is handed to the GUI thread, inserted into the
// store, and announced. The provider keeps nothing large: the pictures live
// in the store, and the paths in flight are let go on a new showing.
class ThumbnailProvider : public QObject {
    Q_OBJECT

public:
    explicit ThumbnailProvider(ThumbnailStore &store, QObject *parent = nullptr);
    // Stops its pool: no worker of it outlives the provider, and no result
    // of it arrives after the provider is gone.
    ~ThumbnailProvider() override;

    // Asks for the picture of `request`. A key already in memory is
    // answered with nothing (it is there); a key whose making is in flight
    // is not asked twice; a change of the edge drops every ask of the old
    // edge before it can be delivered.
    void request(const Thumbnails::Request &request);
    // The picture of `path` from the store's memory only; a null image when
    // it is not there. The pane paints from this and nothing else.
    QImage cached(const QString &path) const;
    // A new showing: everything still in flight is stale.
    void clear();

    // The test seam (plan §E): while paused, a worker waits before it reads
    // or decodes, so that a test can interpose — and no result slips past a
    // closed gate. Nothing outside the tests sets it.
    void setPaused(bool paused);
    // The provider's own pool, never the global one. A test's view of
    // REQ-006.
    const QThreadPool *threadPool() const { return &m_pool; }
    // Whether no ask is in flight: the `--tiles` render waits for the
    // moment every picture of the screen is in the store.
    bool idle() const { return m_inFlight.isEmpty(); }

signals:
    // The picture is in the store; the pane repaints the row. Delivered on
    // the GUI thread. Nothing is announced for a picture that cannot be
    // decoded, and nothing for an ask that went stale.
    void ready(const QString &path, int edge, const QImage &image);

private:
    struct Result {
        QString path;
        QString key;
        int edge = 0;
        quint64 generation = 0;
        QImage image;
    };

    void deliver(const Result &result);

    ThumbnailStore &m_store;
    QThreadPool m_pool;
    QSet<QString> m_inFlight;             // the keys being made; per provider
    QHash<QString, QString> m_keyOfPath;  // path -> the key of its last ask
    quint64 m_generation = 0;
    int m_lastEdge = -1;
    // The gate is read by the workers; the two below by them alone.
    std::atomic<bool> m_paused{false};
    std::atomic<bool> m_closing{false};
};
