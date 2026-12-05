#include "Thumbnails.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QImageReader>
#include <QPainter>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>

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
    const QImage decoded = reader.read();
    if (decoded.isNull()) {
        return false;
    }
    const int edgePx = qMax(1, qRound(request.edge * request.ratio));
    QImage canvas(edgePx, edgePx, QImage::Format_ARGB32_Premultiplied);
    canvas.fill(Qt::transparent);
    const QImage fitted = decoded.scaled(edgePx, edgePx, Qt::KeepAspectRatio,
                                         Qt::SmoothTransformation);
    QPainter painter(&canvas);
    painter.drawImage((edgePx - fitted.width()) / 2, (edgePx - fitted.height()) / 2, fitted);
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
