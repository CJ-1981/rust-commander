#include "Thumbnails.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QImageReader>
#include <QPainter>
#include <QRegularExpression>
#include <QSaveFile>
#include <QStandardPaths>
#include <QSvgRenderer>
#include <QThread>
#include <QtConcurrent/QtConcurrent>

#include <algorithm>

namespace {

// The bound of REQ-008: no picture is decoded that would cost more than
// this. The reader's size() answers from the header, so the refusal happens
// before a pixel is asked for.
constexpr qint64 kMaxDecodedBytes = 256 * 1024 * 1024;

// The square fit: `size` scaled down to the largest it can be inside an
// `edgePx` square. Rounded and clamped, never larger than the square.
QSize scaledToFit(const QSize &size, int edgePx)
{
    const qreal scale = qMin(qreal(edgePx) / size.width(), qreal(edgePx) / size.height());
    QSize scaled(qRound(size.width() * scale), qRound(size.height() * scale));
    scaled.setWidth(qBound(1, scaled.width(), edgePx));
    scaled.setHeight(qBound(1, scaled.height(), edgePx));
    return scaled;
}

// A `<image href>` (or `<use href>`) may name something outside the SVG.
// The renderer is handed the bytes, so a relative name has no base and
// resolves to nothing; a reference with a scheme or a leading slash could
// reach the disk or the network — M0 measured that an absolute-path href IS
// followed — and refuses the file.
bool svgNamesOutsideResource(const QByteArray &text)
{
    static const QRegularExpression pattern("href\\s*=\\s*(\"[^\"]*\"|'[^']*')");
    QRegularExpressionMatchIterator it = pattern.globalMatch(QString::fromUtf8(text));
    while (it.hasNext()) {
        const QString value = it.next().captured(1);
        const QString reference = value.mid(1, value.size() - 2);
        if (reference.startsWith(u'/') || reference.startsWith(u'\\')
            || reference.contains("://")) {
            return true;
        }
    }
    return false;
}

}  // namespace

namespace Thumbnails {

// The list is read once; it is what this process's plugins report, so HEIC
// and friends are not promised on a machine that cannot read them.
QStringList readableSuffixes()
{
    static const QStringList suffixes = [] {
        QStringList list;
        for (const QByteArray &format : QImageReader::supportedImageFormats()) {
            list.append(QString::fromLatin1(format).toLower());
        }
        // An SVG is read through Qt Svg; the image-format plugin that also
        // answers to the suffix is not everywhere, and the engine does not
        // depend on it (render() decides from the bytes).
        if (!list.contains("svg")) {
            list.append("svg");
        }
        return list;
    }();
    return suffixes;
}

bool isImagePath(const QString &path, const QStringList &suffixes)
{
    const QFileInfo info(path);
    if (info.isDir()) {
        return false;
    }
    return suffixes.contains(info.suffix().toLower());
}

bool isImagePath(const QString &path)
{
    return isImagePath(path, readableSuffixes());
}

// SHA-256 over the five parts of a request, separated, so that no two
// requests can be confused: a file that changed its size or its modification
// time (or an ask at another edge or ratio) gets its own key.
QString keyFor(const Request &request)
{
    QByteArray material;
    material.append(request.path.toUtf8());
    material.append(char(0));
    material.append(QByteArray::number(request.size));
    material.append(char(0));
    material.append(QByteArray::number(request.modified.toMSecsSinceEpoch()));
    material.append(char(0));
    material.append(QByteArray::number(request.edge));
    material.append(char(0));
    // 17 significant digits round-trip a double exactly.
    material.append(QByteArray::number(request.ratio, 'g', 17));
    return QCryptographicHash::hash(material, QCryptographicHash::Sha256).toHex();
}

bool render(const Request &request, QImage *out)
{
    QFile file(request.path);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    QImageReader reader(&file);
    reader.setDecideFormatFromContent(true);  // the bytes, not the suffix
    reader.setAutoTransform(true);            // the stored camera orientation
    // The size comes from the header. A reader that cannot tell without
    // decoding — or a file that is no image at all — is undecodable: no
    // thumbnail and no second attempt (REQ-008).
    const QSize size = reader.size();
    if (!size.isValid() || size.isEmpty()) {
        return false;
    }
    if (qint64(size.width()) * size.height() * 4 > kMaxDecodedBytes) {
        return false;
    }
    const int edgePx = qMax(1, qRound(request.edge * request.ratio));
    // The square fit is computed on the size the header reports — the
    // pre-rotation size; the stored orientation is applied after the scale,
    // so an upright picture comes out upright at every edge (M0 measured
    // this sequence).
    reader.setScaledSize(scaledToFit(size, edgePx));

    QImage canvas(edgePx, edgePx, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);
    QPainter painter(&canvas);
    const QString suffix = QFileInfo(request.path).suffix().toLower();
    if (reader.format() == "svg" || suffix == "svg") {
        // An SVG does not get to name anything outside itself; rendered at
        // the requested size, its own defaultSize only deciding the aspect.
        // The reader probed the device on the way; the bytes are read from
        // the front.
        file.reset();
        const QByteArray bytes = file.readAll();
        if (svgNamesOutsideResource(bytes)) {
            return false;
        }
        QSvgRenderer renderer(bytes);
        if (!renderer.isValid()) {
            return false;
        }
        const QSizeF base = renderer.defaultSize();
        if (base.isEmpty()) {
            return false;
        }
        const qreal scale = qMin(qreal(edgePx) / base.width(), qreal(edgePx) / base.height());
        const QRectF fitted((edgePx - base.width() * scale) / 2.0,
                            (edgePx - base.height() * scale) / 2.0,
                            base.width() * scale, base.height() * scale);
        renderer.render(&painter, fitted);
    } else {
        const QImage decoded = reader.read();
        if (decoded.isNull()) {
            return false;
        }
        painter.drawImage((edgePx - decoded.width()) / 2, (edgePx - decoded.height()) / 2,
                          decoded);
    }
    painter.end();
    *out = canvas;
    return true;
}

}  // namespace Thumbnails

QString ThumbnailStore::m_sharedRoot;

ThumbnailStore::ThumbnailStore(const QString &root, qint64 maxDiskBytes, int maxMemoryCost)
    : m_root(root)
    , m_maxDiskBytes(maxDiskBytes)
    , m_maxMemoryCost(maxMemoryCost)
{
    m_memory.setMaxCost(maxMemoryCost);
}

ThumbnailStore &ThumbnailStore::shared()
{
    static ThumbnailStore store;
    return store;
}

void ThumbnailStore::setSharedRoot(const QString &folder)
{
    m_sharedRoot = folder;
    ThumbnailStore &store = shared();
    store.m_root.clear();
    store.m_memory.clear();
    store.m_totalBytes.store(0, std::memory_order_relaxed);
    store.m_totalKnown.store(false, std::memory_order_relaxed);
    store.m_diskBroken = false;
}

// The folder of this store: an explicit root, else the shared root a test
// set, else the user's cache location — which is only ever asked for when
// the first picture is written or looked up.
QString ThumbnailStore::effectiveRoot() const
{
    if (!m_root.isEmpty()) {
        return m_root;
    }
    if (!m_sharedRoot.isEmpty()) {
        return m_sharedRoot;
    }
    return QStandardPaths::writableLocation(QStandardPaths::CacheLocation) + "/thumbnails";
}

QImage ThumbnailStore::find(const QString &key) const
{
    // Taken and put back: the entry becomes the most recently used, at the
    // cost it had. QCache's own lookups do not promise that.
    QImage *image = m_memory.take(key);
    if (!image) {
        return {};
    }
    m_memory.insert(key, image, int(image->sizeInBytes()));
    return *image;
}

QImage ThumbnailStore::readDisk(const QString &key) const
{
    const QFileInfo info(effectiveRoot() + "/" + key + ".png");
    if (!info.isFile()) {
        return {};
    }
    QImageReader reader(info.absoluteFilePath());
    const QImage image = reader.read();
    if (!image.isNull()) {
        return image;
    }
    // A corrupt cache file is a miss: it is removed, the byte total is
    // corrected, and the caller decodes the source instead.
    const qint64 bytes = info.size();
    if (QFile::remove(info.absoluteFilePath())
        && m_totalKnown.load(std::memory_order_acquire)) {
        m_totalBytes.fetch_sub(bytes, std::memory_order_relaxed);
    }
    return {};
}

// @MX:WARN: [AUTO] ThumbnailStore::insert — QCache is not thread-safe: this is the GUI thread's path (the workers answer through readDisk only); a failed write sets m_diskBroken, and the rest of the session writes nothing and reports nothing
// @MX:REASON: two threads inserting would race inside QCache's list; a retry loop on an unwritable folder would try at every thumbnail for nothing
// @MX:NOTE: [AUTO] ThumbnailStore::insert — the disk folder is made here, at the first write, on purpose: a window that never switches thumbnails on must not touch the user's cache
void ThumbnailStore::insert(const QString &key, const QImage &image)
{
    if (image.isNull()) {
        return;
    }
    m_memory.insert(key, new QImage(image), int(image.sizeInBytes()));
    if (m_diskBroken) {
        return;
    }
    ensureTotal();  // the first total, taken before the new file joins
    const QString root = effectiveRoot();
    if (!QDir().mkpath(root)) {
        m_diskBroken = true;
        return;
    }
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    // Never half-written: the picture arrives under its name by one atomic
    // rename, or not at all.
    QSaveFile file(root + "/" + key + ".png");
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()
        || !file.commit()) {
        m_diskBroken = true;
        return;
    }
    m_totalBytes.fetch_add(bytes.size(), std::memory_order_relaxed);
    if (m_totalBytes.load(std::memory_order_relaxed) > m_maxDiskBytes) {
        evictToCap();
    }
}

qint64 ThumbnailStore::diskBytes() const
{
    ensureTotal();
    return m_totalBytes.load(std::memory_order_relaxed);
}

// One scan of the disk folder; counts towards scanCount, which a test reads
// to see the laziness of the total.
qint64 ThumbnailStore::scanFolder() const
{
    m_scans.fetch_add(1, std::memory_order_relaxed);
    const QFileInfoList files = QDir(effectiveRoot()).entryInfoList(QDir::Files);
    qint64 total = 0;
    for (const QFileInfo &file : files) {
        total += file.size();
    }
    return total;
}

void ThumbnailStore::ensureTotal() const
{
    if (m_totalKnown.load(std::memory_order_acquire)) {
        return;
    }
    m_totalBytes.store(scanFolder(), std::memory_order_relaxed);
    m_totalKnown.store(true, std::memory_order_release);
}

// @MX:NOTE: [AUTO] ThumbnailStore::evictToCap — one batch scan per cap breach, oldest first, down to 90 % of the cap: a folder at the cap does not rescan after every insert
void ThumbnailStore::evictToCap()
{
    m_scans.fetch_add(1, std::memory_order_relaxed);
    QFileInfoList files = QDir(effectiveRoot()).entryInfoList(QDir::Files);
    // The oldest first; a coarse clock's ties fall to the name, which keeps
    // the order stable.
    std::sort(files.begin(), files.end(), [](const QFileInfo &a, const QFileInfo &b) {
        const QDateTime aTime = a.lastModified();
        const QDateTime bTime = b.lastModified();
        if (aTime != bTime) {
            return aTime < bTime;
        }
        return a.fileName() < b.fileName();
    });
    const qint64 line = m_maxDiskBytes / 10 * 9;
    qint64 total = 0;
    for (const QFileInfo &file : files) {
        total += file.size();
    }
    for (const QFileInfo &file : files) {
        if (total <= line) {
            break;
        }
        if (QFile::remove(file.absoluteFilePath())) {
            total -= file.size();
        }
    }
    m_totalBytes.store(total, std::memory_order_relaxed);
}

ThumbnailProvider::ThumbnailProvider(ThumbnailStore &store, QObject *parent)
    : QObject(parent)
    , m_store(store)
{
    // Two threads at most (REQ-006), and never the pools of FileModel: a
    // listing and a folder size must not wait behind a decode.
    m_pool.setMaxThreadCount(2);
}

ThumbnailProvider::~ThumbnailProvider()
{
    // A worker may sit in the test gate or in the pool's queue: every one of
    // them finishes without reading or decoding anything more. The watchers
    // are children of this object; their undelivered results die here with
    // it, and the pending events for them are purged with the object.
    m_closing.store(true, std::memory_order_relaxed);
    m_paused.store(false, std::memory_order_relaxed);
    m_pool.waitForDone();
}

// @MX:WARN: [AUTO] ThumbnailProvider::request — the pool here is the provider's own, never FileModel's (its threads belong to listings and folder sizes); a thumbnail must never arrive as a dataChanged, which would re-sort or re-filter the pane and move the cursor
// @MX:REASON: FileModel.cpp:264-265 — a broad dataChanged moves the rows under the cursor; and a listing that waited for thumbnails would hold the pane
void ThumbnailProvider::request(const Thumbnails::Request &request)
{
    if (request.edge != m_lastEdge) {
        // A tile edge that changed makes every ask of the old edge stale.
        m_lastEdge = request.edge;
        ++m_generation;
        m_inFlight.clear();
        m_keyOfPath.clear();
    }
    const QString key = Thumbnails::keyFor(request);
    m_keyOfPath.insert(request.path, key);
    if (!m_store.find(key).isNull()) {
        return;  // in memory: nothing to make, nothing to announce
    }
    if (m_inFlight.contains(key)) {
        return;  // one provider never makes the same key twice
    }
    m_inFlight.insert(key);
    const quint64 generation = m_generation;
    auto *watcher = new QFutureWatcher<Result>(this);
    connect(watcher, &QFutureWatcher<Result>::finished, this, [this, watcher]() {
        const Result result = watcher->result();
        watcher->deleteLater();
        deliver(result);
    });
    watcher->setFuture(QtConcurrent::run(&m_pool, [this, request, key, generation]() -> Result {
        // The test gate, held before anything is read or decoded, so that
        // no result can slip past a closed gate.
        while (m_paused.load(std::memory_order_relaxed)
               && !m_closing.load(std::memory_order_relaxed)) {
            QThread::msleep(5);
        }
        Result result;
        result.path = request.path;
        result.key = key;
        result.edge = request.edge;
        result.generation = generation;
        if (!m_closing.load(std::memory_order_relaxed)) {
            // The disk copy is tried here, on the pool; only when there is
            // none is the picture decoded, on the pool as well.
            result.image = m_store.readDisk(key);
            if (result.image.isNull()) {
                Thumbnails::render(request, &result.image);
            }
        }
        return result;
    }));
}

void ThumbnailProvider::deliver(const Result &result)
{
    if (result.generation != m_generation) {
        return;  // stale: dropped here, so nothing reaches the GUI thread
    }
    m_inFlight.remove(result.key);
    if (result.image.isNull()) {
        return;  // undecodable: no thumbnail and no error
    }
    m_store.insert(result.key, result.image);
    emit ready(result.path, result.edge, result.image);
}

QImage ThumbnailProvider::cached(const QString &path) const
{
    const QString key = m_keyOfPath.value(path);
    return key.isEmpty() ? QImage() : m_store.find(key);
}

void ThumbnailProvider::clear()
{
    ++m_generation;
    m_inFlight.clear();
    m_keyOfPath.clear();
}

void ThumbnailProvider::setPaused(bool paused)
{
    m_paused.store(paused, std::memory_order_relaxed);
}
