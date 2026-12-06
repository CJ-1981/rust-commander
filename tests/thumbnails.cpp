#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QImageReader>
#include <QImageWriter>
#include <QPainter>
#include <QSet>
#include <QSignalSpy>
#include <QTest>
#include <QThreadPool>

#include "helpers.h"
#include "ops/Thumbnails.h"
#include "panels/FileModel.h"

// SPEC-THUMB-001, the thumbnail engine. M1: what makes a file an image, the
// cache key, the decode of a broken file, and the store's memory bound, disk
// copy and eviction (AC-001..AC-006). M2: the provider — its own two worker
// threads, the visible rows only, stale asks dropped, a listing never held
// up — and the decode of §E: scaled and upright, bounded, an SVG at the
// requested size that names nothing outside itself (AC-007..AC-009). All of
// it on a redirected cache root: no test touches the user's own cache.
namespace {

constexpr qint64 kMiB = 1024 * 1024;

// An opaque picture: what the tests insert and compare across the disk round
// trip, where a PNG keeps every bit of it.
QImage solid(int side, const QColor &colour)
{
    QImage image(side, side, QImage::Format_RGB32);
    image.fill(colour);
    return image;
}

// The bytes of a picture saved as PNG.
QByteArray pngBytes(const QImage &image)
{
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "PNG");
    return bytes;
}

bool writePng(const QString &path, const QImage &image)
{
    return writeFile(path, pngBytes(image));
}

// The bytes of any file.
QByteArray fileBytes(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// The request of a file as it is on disk now.
Thumbnails::Request requestFor(const QString &path, int edge = 48, qreal ratio = 1.0)
{
    const QFileInfo info(path);
    Thumbnails::Request request;
    request.path = path;
    request.size = info.size();
    request.modified = info.lastModified();
    request.edge = edge;
    request.ratio = ratio;
    return request;
}

QStringList baseNames(const QFileInfoList &files)
{
    QStringList names;
    for (const QFileInfo &file : files) {
        names.append(file.completeBaseName());
    }
    return names;
}

// A JPEG with an EXIF orientation tag, built from a QImage-saved JPEG by
// inserting an APP1 segment after its APP0 (QImage cannot write EXIF; the
// bytes are hand-built, as M0's probe first did). Orientation 6: to display,
// rotate 90 degrees clockwise, so the file's right edge becomes the top.
QByteArray jpegWithOrientation(const QImage &image, int orientation)
{
    QByteArray jpg;
    QBuffer buffer(&jpg);
    buffer.open(QIODevice::WriteOnly);
    image.save(&buffer, "JPEG");
    // TIFF, little endian, with one IFD0 entry: Orientation (0x0112), SHORT.
    QByteArray tiff;
    tiff.append("II");
    tiff.append(char(0x2A)).append(char(0x00));
    tiff.append(char(0x08)).append(char(0x00)).append(char(0x00)).append(char(0x00));
    tiff.append(char(0x01)).append(char(0x00));  // one entry
    tiff.append(char(0x12)).append(char(0x01));  // tag 0x0112
    tiff.append(char(0x03)).append(char(0x00));  // SHORT
    tiff.append(char(0x01)).append(char(0x00)).append(char(0x00)).append(char(0x00));
    tiff.append(char(orientation)).append(char(0x00)).append(char(0x00)).append(char(0x00));
    tiff.append(char(0x00)).append(char(0x00)).append(char(0x00)).append(char(0x00));
    QByteArray app1;
    app1.append("Exif");
    app1.append(char(0));
    app1.append(char(0));
    app1.append(tiff);
    QByteArray segment;
    segment.append(char(0xFF)).append(char(0xE1));
    const int length = app1.size() + 2;
    segment.append(char((length >> 8) & 0xFF)).append(char(length & 0xFF));
    segment.append(app1);
    int after = 2;
    if (quint8(jpg.at(2)) == 0xFF && quint8(jpg.at(3)) == 0xE0) {
        const int app0 = (quint8(jpg.at(4)) << 8) | quint8(jpg.at(5));
        after = 4 + app0;
    }
    return jpg.left(after) + segment + jpg.mid(after);
}

// A temporary folder for the pictures, with every store built under it. The
// shared store is redirected too, so that even an accidental shared() never
// reaches the user's cache.
struct Fixture {
    QString cache() const { return root.path() + "/cache"; }

    QTemporaryDir root;
};

}  // namespace

class TestThumbnails : public QObject {
    Q_OBJECT

private slots:
    void imagesAreFoundByTheReadersFormats();
    void aBrokenImageGivesNoThumbnail();
    void memoryStaysWithinItsBound();
    void thumbnailsAreKeptOnDisk();
    void aChangedFileGetsANewThumbnail();
    void theDiskCacheShedsItsOldestFiles();
    void onlyVisibleRowsAreMadeAndStaleOnesDropped();
    void aListingDoesNotWaitForThumbnails();
    void picturesAreDecodedSmallUprightAndBounded();
    void webpAndTiffAreDecodedLikeTheOtherFormats();
};

// AC-001. Detection is what the image readers of this process report — not a
// fixed list — and a folder is never an image, whatever its name says.
void TestThumbnails::imagesAreFoundByTheReadersFormats()
{
    Fixture f;
    // Detection is by suffix, so the bytes do not matter; every path exists.
    writeFile(f.root.path() + "/a.PNG", "png");
    writeFile(f.root.path() + "/b.jpeg", "jpeg");
    writeFile(f.root.path() + "/c.webp", "webp");
    writeFile(f.root.path() + "/d.SVG", "svg");
    writeFile(f.root.path() + "/e.tiff", "tiff");
    makeFolder(f.root.path() + "/folder.png");
    writeFile(f.root.path() + "/g.txt", "text");
    writeFile(f.root.path() + "/h", "no suffix");

    QStringList reader;
    for (const QByteArray &format : QImageReader::supportedImageFormats()) {
        reader.append(QString::fromLatin1(format).toLower());
    }

    const QStringList suffixes = Thumbnails::readableSuffixes();
    // Every suffix the readers report is in the list, lower-case.
    for (const QString &suffix : reader) {
        QVERIFY2(suffixes.contains(suffix),
                 qPrintable(QStringLiteral("%1 reported by the reader is missing").arg(suffix)));
    }
    QVERIFY(suffixes.contains("png"));
    QVERIFY(suffixes.contains("jpeg"));
    QVERIFY(suffixes.contains("gif"));
    QVERIFY(suffixes.contains("bmp"));
    QVERIFY(suffixes.contains("svg"));
    // A suffix no file here carries is still in the list: it is not a list of
    // what happens to be in the folder.
    QString unrelated;
    for (const QString &suffix : reader) {
        if (suffix == "png" || suffix == "jpeg" || suffix == "webp" || suffix == "svg"
            || suffix == "tiff" || suffix == "txt") {
            continue;
        }
        unrelated = suffix;
        break;
    }
    QVERIFY2(suffixes.contains(unrelated),
             qPrintable(QStringLiteral("a reader suffix (%1) no file has is missing").arg(unrelated)));

    // An image iff its suffix is among the reader's.
    QCOMPARE(Thumbnails::isImagePath(f.root.path() + "/a.PNG"), reader.contains("png"));
    QCOMPARE(Thumbnails::isImagePath(f.root.path() + "/b.jpeg"), reader.contains("jpeg"));
    QCOMPARE(Thumbnails::isImagePath(f.root.path() + "/c.webp"), reader.contains("webp"));
    QCOMPARE(Thumbnails::isImagePath(f.root.path() + "/d.SVG"), reader.contains("svg"));
    QCOMPARE(Thumbnails::isImagePath(f.root.path() + "/e.tiff"), reader.contains("tiff"));
    QVERIFY(!Thumbnails::isImagePath(f.root.path() + "/folder.png"));
    QVERIFY(!Thumbnails::isImagePath(f.root.path() + "/g.txt"));
    QVERIFY(!Thumbnails::isImagePath(f.root.path() + "/h"));
}

// AC-002 (and its edges AC-002a, AC-002b). A file that cannot be decoded
// gives no thumbnail and no error; a good file in the same batch still does.
void TestThumbnails::aBrokenImageGivesNoThumbnail()
{
    Fixture f;
    const QImage picture = solid(64, Qt::red);
    const QByteArray jpeg = pngBytes(picture);  // the same bytes, as JPEG below

    // A real JPEG cut to its first 200 bytes.
    {
        QByteArray asJpeg;
        QBuffer buffer(&asJpeg);
        buffer.open(QIODevice::WriteOnly);
        picture.save(&buffer, "JPEG");
        writeFile(f.root.path() + "/trunc.jpg", asJpeg.left(200));
    }
    writeFile(f.root.path() + "/empty.png", QByteArray());
    writeFile(f.root.path() + "/text.png", "not an image");
    writeFile(f.root.path() + "/trunc.png", jpeg.left(30));
    writePng(f.root.path() + "/ok.png", picture);

    Thumbnails::Request request;
    request.edge = 48;
    request.ratio = 1.0;
    const QStringList broken = {"trunc.jpg", "empty.png", "text.png", "trunc.png"};
    for (const QString &name : broken) {
        request.path = f.root.path() + "/" + name;
        QImage image;
        QCOMPARE(Thumbnails::render(request, &image), false);
        QVERIFY2(image.isNull(), qPrintable(QStringLiteral("%1 left an image").arg(name)));
    }
    // The control: a whole picture in the same batch decodes.
    request.path = f.root.path() + "/ok.png";
    QImage good;
    QCOMPARE(Thumbnails::render(request, &good), true);
    QVERIFY(!good.isNull());

    // AC-002a: the detection asked with a suffix list the test hands in —
    // what the process would report with the WebP plugin missing. The file's
    // bytes are not an image either, so the render refuses on every machine.
    const QStringList limited = {"png", "jpeg"};
    writeFile(f.root.path() + "/a.webp", "not an image either");
    QCOMPARE(Thumbnails::isImagePath(f.root.path() + "/a.webp", limited), false);
    request.path = f.root.path() + "/a.webp";
    QImage webp;
    QCOMPARE(Thumbnails::render(request, &webp), false);
    QVERIFY(webp.isNull());

    // AC-002b: a file that cannot be read at all. Last, so that everything
    // above has run on platforms where the skip is taken.
#ifndef Q_OS_WIN
    writePng(f.root.path() + "/lock.png", picture);
    QFile lock(f.root.path() + "/lock.png");
    lock.setPermissions({});
    request.path = f.root.path() + "/lock.png";
    QImage locked;
    QCOMPARE(Thumbnails::render(request, &locked), false);
    QVERIFY(locked.isNull());
#else
    QSKIP("a removed read permission does not make a file unreadable on Windows");
#endif
}

// AC-003. The memory cache holds at most its bound, drops the least recently
// used first, and costs what QImage::sizeInBytes() says. What left the
// memory is still had from its disk copy.
void TestThumbnails::memoryStaysWithinItsBound()
{
    Fixture f;
    const QImage red = solid(64, Qt::red);
    const int cost = red.sizeInBytes();
    ThumbnailStore store(f.cache(), 200 * kMiB, 3 * cost);

    QStringList keys;
    for (int i = 0; i < 4; ++i) {
        const QString path = f.root.path() + QString("/f%1.png").arg(i);
        writePng(path, red);
        keys.append(Thumbnails::keyFor(requestFor(path)));
    }
    store.insert(keys[0], red);
    store.insert(keys[1], red);
    store.insert(keys[2], red);
    // A is asked for, then B — C becomes the least recently used.
    QVERIFY(!store.find(keys[0]).isNull());
    QVERIFY(!store.find(keys[1]).isNull());
    store.insert(keys[3], red);

    QVERIFY(store.memoryCost() <= 3 * cost);
    QVERIFY(store.find(keys[2]).isNull());   // C is gone from memory
    QVERIFY(!store.find(keys[0]).isNull());  // A is still in memory
    QVERIFY(!store.find(keys[1]).isNull());  // B is still in memory
    QCOMPARE(store.memoryCost(), 3 * cost);  // every entry costs sizeInBytes
    // What left the memory is still had from the disk copy.
    QVERIFY(!store.readDisk(keys[2]).isNull());

    // Through a provider, the eviction is told apart from a loss: C's disk
    // file is removed first, so that no answer can come from it; find stays
    // null (it is not in memory) and the ask still succeeds — the picture
    // is decoded from the source again and kept once more.
    ThumbnailProvider provider(store);
    QSignalSpy spy(&provider, &ThumbnailProvider::ready);
    const QString cPath = f.root.path() + "/f2.png";
    QVERIFY(QFile::remove(f.cache() + "/" + keys[2] + ".png"));
    QVERIFY(store.find(keys[2]).isNull());
    provider.request(requestFor(cPath));
    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).toString(), cPath);
    QVERIFY(!provider.cached(cPath).isNull());
}

// AC-004 (and its edges AC-004a, AC-004b). The disk folder is made at the
// first write, holds one whole PNG per key, and is where a second store
// finds the picture; a root that cannot be written costs nothing and
// reports nothing. (The provider step of the second store — the same image
// through `ready` — arrives with M2.)
void TestThumbnails::thumbnailsAreKeptOnDisk()
{
    Fixture f;
    const QString root = f.cache();
    QVERIFY(!QFileInfo(root).exists());  // not made before the first write

    ThumbnailStore store(root);
    const QImage red = solid(64, Qt::red);
    const QString path = f.root.path() + "/pic.png";
    writePng(path, red);
    const Thumbnails::Request original = requestFor(path);  // before the file goes
    const QString key = Thumbnails::keyFor(original);
    store.insert(key, red);

    QFileInfoList files = QDir(root).entryInfoList(QDir::Files);
    QCOMPARE(files.size(), 1);
    QCOMPARE(files.first().completeBaseName(), key);
    QImage whole = QImage::fromData(fileBytes(files.first().absoluteFilePath()));
    QVERIFY2(!whole.isNull(), "the file under the key is a whole PNG");
    QCOMPARE(store.diskBytes(), files.first().size());

    // A second store on the same folder answers the same image from the disk
    // file alone — the source picture is removed first. The store level:
    ThumbnailStore second(root);
    QVERIFY(QFile::remove(path));
    QCOMPARE(second.readDisk(key), red);
    // And through a provider, which reads the disk copy on its own pool and
    // hands the same picture to the GUI thread. The ask is the one taken
    // while the file was still there — its key is the stored key.
    ThumbnailProvider provider(second);
    QSignalSpy spy(&provider, &ThumbnailProvider::ready);
    provider.request(original);
    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).toString(), path);
    QCOMPARE(spy.first().at(2).value<QImage>(), red);

    // AC-004b: the root under a regular file cannot be made. Memory works,
    // nothing is written, nothing is reported, and no second attempt is made.
    const QString afile = f.root.path() + "/afile";
    writeFile(afile, "a regular file");
    const qint64 afileSize = QFileInfo(afile).size();
    const QDateTime afileTime = QFileInfo(afile).lastModified();
    ThumbnailStore blocked(afile + "/thumbnails");
    const QImage blue = solid(64, Qt::blue);
    const QString blueKey = "key-of-the-blue-picture";
    blocked.insert(blueKey, blue);
    QVERIFY(!blocked.find(blueKey).isNull());
    QVERIFY(!QFileInfo(afile + "/thumbnails").exists());
    QCOMPARE(QFileInfo(afile).size(), afileSize);
    const QImage green = solid(64, Qt::green);
    blocked.insert("key-of-the-green-picture", green);  // does not try again
    QVERIFY(!blocked.find("key-of-the-green-picture").isNull());
    QCOMPARE(QFileInfo(afile).size(), afileSize);
    QCOMPARE(QFileInfo(afile).lastModified(), afileTime);
}

// AC-005. The key is built from the path, the size, the modification time,
// the edge and the ratio; a changed file is never answered from its stored
// thumbnail.
void TestThumbnails::aChangedFileGetsANewThumbnail()
{
    Fixture f;
    const QString path = f.root.path() + "/pic.png";
    writePng(path, solid(64, Qt::red));
    ThumbnailStore store(f.cache());

    const Thumbnails::Request first = requestFor(path);
    const QString firstKey = Thumbnails::keyFor(first);
    QImage out;
    QVERIFY(Thumbnails::render(first, &out));
    store.insert(firstKey, out);
    QVERIFY(!store.find(firstKey).isNull());

    // The same file, new bytes, its modification time a second later.
    writePng(path, solid(64, Qt::blue));
    setModified(path, QFileInfo(path).lastModified().addSecs(1));
    const Thumbnails::Request second = requestFor(path);
    const QString secondKey = Thumbnails::keyFor(second);
    QVERIFY(firstKey != secondKey);
    QVERIFY(store.find(secondKey).isNull());  // no answer for the new key yet
    QVERIFY(Thumbnails::render(second, &out));
    store.insert(secondKey, out);
    QCOMPARE(store.find(secondKey).pixelColor(0, 0), QColor(Qt::blue));
    // The red picture is still had under the old key; nothing was deleted.
    QCOMPARE(store.find(firstKey).pixelColor(0, 0), QColor(Qt::red));
}

// AC-006. Above the cap, one batch scan sheds the oldest files down to the
// 90 % line; far below it, nothing is shed and the folder is not scanned.
void TestThumbnails::theDiskCacheShedsItsOldestFiles()
{
    Fixture f;
    const QImage image = solid(64, Qt::red);
    const QString probe = f.root.path() + "/probe.png";
    writePng(probe, image);
    const qint64 size = QFileInfo(probe).size();
    // The cap is 3.5 file-sizes; the line is 3.15 of them.
    ThumbnailStore store(f.cache(), (7 * size) / 2, 64 * int(kMiB));

    const QDateTime base = QDateTime::currentDateTime().addSecs(-600);
    QStringList keys;
    for (int i = 0; i < 5; ++i) {
        const QString path = f.root.path() + QString("/f%1.png").arg(i);
        writePng(path, image);
        setModified(path, base.addSecs(i + 1));  // each later than the last
        keys.append(Thumbnails::keyFor(requestFor(path)));
        store.insert(keys.last(), image);
        // The disk cache's own files get their mtimes by hand — the AC's
        // "each with a later mtime than the last (QFile::setFileTime)" — so
        // that the eviction's oldest-first is exact: QDateTime keeps whole
        // milliseconds, and four writes can land inside one of them.
        setModified(f.cache() + "/" + keys.last() + ".png", base.addSecs(i + 1));
        const QFileInfoList files = QDir(f.cache()).entryInfoList(QDir::Files);
        if (i < 3) {
            // A, B, C: below the line, nothing is shed.
            QCOMPARE(files.size(), i + 1);
            QCOMPARE(store.diskBytes(), (i + 1) * size);
        } else if (i == 3) {
            // D came in above the cap: one scan sheds A, the oldest, and
            // stops at the line.
            QCOMPARE(files.size(), 3);
            QCOMPARE(store.diskBytes(), 3 * size);
            const QStringList names = baseNames(files);
            QVERIFY(!names.contains(keys[0]));
            QVERIFY(names.contains(keys[1]));
            QVERIFY(names.contains(keys[2]));
            QVERIFY(names.contains(keys[3]));
            QCOMPARE(store.scanCount(), 2);  // the first total, and the one eviction scan
        } else {
            // E above the cap again: one more scan, B shed this time.
            QCOMPARE(files.size(), 3);
            QCOMPARE(store.diskBytes(), 3 * size);
            const QStringList names = baseNames(files);
            QVERIFY(!names.contains(keys[1]));
            QVERIFY(names.contains(keys[2]));
            QVERIFY(names.contains(keys[3]));
            QVERIFY(names.contains(keys[4]));
        }
    }
    // No half-written file is left behind: every entry is one of the keys.
    for (const QFileInfo &entry : QDir(f.cache()).entryInfoList(QDir::Files)) {
        QVERIFY2(keys.contains(entry.completeBaseName()),
                 qPrintable(QStringLiteral("stray file %1").arg(entry.fileName())));
    }

    // Far below the line: nothing is shed and the folder is not scanned
    // again — the scan counter keeps its first entry.
    const QString calmRoot = f.root.path() + "/cache-calm";
    ThumbnailStore calm(calmRoot, 100 * size, 64 * int(kMiB));
    for (int i = 0; i < 4; ++i) {
        const QString path = f.root.path() + QString("/c%1.png").arg(i);
        writePng(path, image);
        setModified(path, base.addSecs(i + 1));
        calm.insert(Thumbnails::keyFor(requestFor(path)), image);
    }
    QCOMPARE(QDir(calmRoot).entryInfoList(QDir::Files).size(), 4);
    QCOMPARE(calm.diskBytes(), 4 * size);
    QCOMPARE(calm.scanCount(), 1);
}

// AC-007. Only the rows that are asked for are made; the asks of a showing
// that is gone are dropped before they are delivered, whatever the machine's
// speed; and a cached path is not read or decoded again.
void TestThumbnails::onlyVisibleRowsAreMadeAndStaleOnesDropped()
{
    Fixture f;
    const QImage red = solid(64, Qt::red);
    QStringList paths;
    for (int i = 0; i < 60; ++i) {
        const QString path = f.root.path() + QString("/p%1.png").arg(i, 2, 10, QLatin1Char('0'));
        writePng(path, red);
        paths.append(path);
    }
    ThumbnailStore store(f.cache(), 200 * kMiB, 64 * int(kMiB));
    ThumbnailProvider provider(store);
    provider.setPaused(true);  // the gate holds every worker before it reads
    QSignalSpy spy(&provider, &ThumbnailProvider::ready);

    QList<Thumbnails::Request> requests;
    for (const QString &path : paths) {
        requests.append(requestFor(path));
    }
    // The visible rows of the first showing.
    for (int i = 0; i < 10; ++i) {
        provider.request(requests[i]);
    }
    QVERIFY(spy.isEmpty());  // none started, none delivered

    // A new showing: the ten asks of before are no longer current.
    provider.clear();
    for (int i = 30; i < 35; ++i) {
        provider.request(requests[i]);
    }
    QVERIFY(spy.isEmpty());

    provider.setPaused(false);  // the gate opens and the queue drains
    QTRY_COMPARE(spy.count(), 5);
    QTest::qWait(300);          // and nothing more arrives
    QCOMPARE(spy.count(), 5);
    QSet<QString> delivered;
    for (const QList<QVariant> &args : spy) {
        delivered.insert(args.at(0).toString());
        QCOMPARE(args.at(1).toInt(), 48);
    }
    QCOMPARE(delivered.size(), 5);
    for (int i = 30; i < 35; ++i) {
        QVERIFY2(delivered.contains(paths[i]), qPrintable(paths[i]));
        QVERIFY(!provider.cached(paths[i]).isNull());
    }
    for (int i = 0; i < 10; ++i) {
        QVERIFY2(provider.cached(paths[i]).isNull(), qPrintable(paths[i]));
    }
    int withPicture = 0;
    for (const QString &path : paths) {
        if (!provider.cached(path).isNull()) {
            ++withPicture;
        }
    }
    QCOMPARE(withPicture, 5);

    // A path already cached: no signal and no read — the file is removed
    // before the second ask, which stays silent and keeps its picture.
    QVERIFY(QFile::remove(paths[30]));
    spy.clear();
    provider.request(requests[30]);
    QTest::qWait(200);
    QCOMPARE(spy.count(), 0);
    QVERIFY(!provider.cached(paths[30]).isNull());

    // A change of edge raises the generation too: the ask made before it is
    // dropped, the one made after it arrives.
    provider.setPaused(true);
    provider.request(requestFor(paths[31], 96));
    provider.clear();
    provider.request(requestFor(paths[32], 96));
    provider.setPaused(false);
    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.first().at(0).toString(), paths[32]);
    QCOMPARE(spy.first().at(1).toInt(), 96);
    QVERIFY(provider.cached(paths[31]).isNull());
    QVERIFY(!provider.cached(paths[32]).isNull());
}

// AC-008. A listing runs on FileModel's own pools and is never held up by
// thumbnail work, which runs on the provider's own two threads.
void TestThumbnails::aListingDoesNotWaitForThumbnails()
{
    Fixture f;
    const QImage red = solid(64, Qt::red);
    makeFolder(f.root.path() + "/pics");
    makeFolder(f.root.path() + "/many");
    for (int i = 0; i < 60; ++i) {
        writePng(f.root.path() + QString("/pics/p%1.png").arg(i, 2, 10, QLatin1Char('0')), red);
    }
    for (int i = 0; i < 300; ++i) {
        writeFile(f.root.path() + QString("/many/t%1.txt").arg(i, 3, 10, QLatin1Char('0')), "x");
    }

    ThumbnailStore store(f.cache(), 200 * kMiB, 64 * int(kMiB));
    ThumbnailProvider provider(store);
    // Its own pool, not the global one, two threads at most (REQ-006).
    QVERIFY(provider.threadPool() != QThreadPool::globalInstance());
    QCOMPARE(provider.threadPool()->maxThreadCount(), 2);

    provider.setPaused(true);  // all sixty asks sit unserved, no thread decodes
    QSignalSpy spy(&provider, &ThumbnailProvider::ready);
    for (int i = 0; i < 60; ++i) {
        provider.request(requestFor(f.root.path() + QString("/pics/p%1.png").arg(i, 2, 10, QLatin1Char('0'))));
    }

    // The listing of three hundred files arrives while every thumbnail is
    // still pending.
    FileModel model;
    model.setPath(f.root.path() + "/many");
    QVERIFY(waitListed(model));
    QVERIFY(!model.isLoading());
    QCOMPARE(model.rowCount(), 300);
    QCOMPARE(spy.count(), 0);

    provider.setPaused(false);
    QTRY_COMPARE(spy.count(), 60);
}

// AC-009 (with its edges AC-009a, AC-009c, AC-009d): decoded at the
// requested size, upright, and bounded — a picture too big to decode is
// refused before a pixel is asked for, a file the reader cannot size is not
// decoded at all, and an SVG that names something outside itself is not
// followed.
void TestThumbnails::picturesAreDecodedSmallUprightAndBounded()
{
    Fixture f;
    // AC-009a is documented, not asserted: whatever the readers say about a
    // camera format is the answer, and nothing else is promised (spec §G).
    writeFile(f.root.path() + "/heic.heic", "camera bytes");
    writeFile(f.root.path() + "/img.nef", "raw bytes");
    qInfo() << "AC-009a (documented): heic.heic detected ="
            << Thumbnails::isImagePath(f.root.path() + "/heic.heic")
            << "| img.nef detected =" << Thumbnails::isImagePath(f.root.path() + "/img.nef");

    QImage wide(400, 100, QImage::Format_RGB32);
    wide.fill(Qt::red);
    const QString widePath = f.root.path() + "/wide.png";
    writePng(widePath, wide);
    QImage tall(100, 400, QImage::Format_RGB32);
    tall.fill(Qt::blue);
    const QString tallPath = f.root.path() + "/tall.png";
    writePng(tallPath, tall);
    // The orientation-6 JPEG: its left half red, its right half blue. The
    // stored rotation (90 degrees clockwise to display) brings the file's
    // left edge to the top — measured twice: M0's probe and today's, both
    // of which read `transformation() == Rotate90` for these bytes.
    QImage ori(400, 100, QImage::Format_ARGB32);
    ori.fill(Qt::blue);
    {
        QPainter painter(&ori);
        painter.fillRect(0, 0, 200, 100, Qt::red);
    }
    const QString oriPath = f.root.path() + "/ori.jpg";
    writeFile(oriPath, jpegWithOrientation(ori, 6));
    const QString svgPath = f.root.path() + "/tiny.svg";
    writeFile(svgPath,
              "<svg xmlns='http://www.w3.org/2000/svg' viewBox='0 0 1 1'>"
              "<rect width='1' height='1' fill='#00ff00'/></svg>");
    // A real header of a picture too big to decode: 9000 x 8000 as a
    // one-bit PNG — cheap to write, and its header alone answers the guard.
    QImage huge(9000, 8000, QImage::Format_Mono);
    huge.fill(0);
    const QString hugePath = f.root.path() + "/huge.png";
    QVERIFY2(huge.save(hugePath, "PNG"), "the 9000 x 8000 fixture is written");

    // The wide picture: square-fitted, painted 48 x 12, transparent elsewhere.
    QImage out;
    QVERIFY(Thumbnails::render(requestFor(widePath), &out));
    QCOMPARE(out.size(), QSize(48, 48));
    const QColor webpPixel = out.pixelColor(24, 24);
    QVERIFY2(webpPixel.red() >= 250 && webpPixel.green() <= 5 && webpPixel.blue() <= 5,
             qPrintable(webpPixel.name()));
    QCOMPARE(out.pixelColor(0, 24), QColor(Qt::red));
    QCOMPARE(out.pixelColor(24, 24).alpha(), 255);
    QCOMPARE(out.pixelColor(24, 2).alpha(), 0);
    QCOMPARE(out.pixelColor(24, 45).alpha(), 0);

    // The tall picture: painted 12 x 48.
    QVERIFY(Thumbnails::render(requestFor(tallPath), &out));
    QCOMPARE(out.size(), QSize(48, 48));
    QCOMPARE(out.pixelColor(24, 24), QColor(Qt::blue));
    QCOMPARE(out.pixelColor(2, 24).alpha(), 0);
    QCOMPARE(out.pixelColor(45, 24).alpha(), 0);

    // The camera picture comes out upright: the file's left-edge colour on
    // top, its right-edge colour at the bottom — the 90-degrees-clockwise
    // display rotation of EXIF orientation 6 (the AC's parenthetical names
    // the opposite edge; the measured direction is recorded in progress.md).
    QVERIFY(Thumbnails::render(requestFor(oriPath), &out));
    QCOMPARE(out.size(), QSize(48, 48));
    const QColor top = out.pixelColor(24, 2);
    const QColor bottom = out.pixelColor(24, 45);
    QVERIFY2(top.red() > 200 && top.green() < 60 && top.blue() < 60,
             qPrintable(QStringLiteral("top is %1, want the file's left edge (red)").arg(top.name())));
    QVERIFY2(bottom.red() < 60 && bottom.green() < 60 && bottom.blue() > 200,
             qPrintable(QStringLiteral("bottom is %1, want the file's right edge (blue)").arg(bottom.name())));
    QCOMPARE(top.alpha(), 255);

    // The SVG without a size of its own is rendered at the requested size.
    QVERIFY(Thumbnails::render(requestFor(svgPath), &out));
    QCOMPARE(out.size(), QSize(48, 48));
    QCOMPARE(out.pixelColor(24, 24), QColor(0, 255, 0));
    QCOMPARE(out.pixelColor(24, 24).alpha(), 255);

    // The big picture is refused, and refused before it decodes.
    QElapsedTimer timer;
    timer.start();
    QImage none;
    QCOMPARE(Thumbnails::render(requestFor(hugePath), &none), false);
    QVERIFY(none.isNull());
    QVERIFY2(timer.elapsed() < 1000,
             qPrintable(QStringLiteral("the refusal took %1 ms").arg(timer.elapsed())));

    // AC-009c: a file the reader opens but cannot size — the signature of a
    // PNG, cut short of its header. Not decoded, nothing read beyond it.
    const QString noSizePath = f.root.path() + "/nosize.png";
    writeFile(noSizePath, pngBytes(wide).left(12));
    {
        QImageReader probe(noSizePath);
        QVERIFY(probe.canRead());
        QVERIFY2(!probe.size().isValid(), "the cut header leaves the reader without a size");
    }
    timer.restart();
    QCOMPARE(Thumbnails::render(requestFor(noSizePath), &none), false);
    QVERIFY(none.isNull());
    QVERIFY2(timer.elapsed() < 250,
             qPrintable(QStringLiteral("the sizeless file took %1 ms").arg(timer.elapsed())));

    // AC-009d: an SVG naming a file outside itself — by absolute path, and
    // one by a scheme — is not followed, and gives no picture.
    writePng(f.root.path() + "/outside.png", solid(20, QColor(0, 255, 0)));
    const QString refPath = f.root.path() + "/ref.svg";
    writeFile(refPath, QStringLiteral(
                           "<svg xmlns='http://www.w3.org/2000/svg' "
                           "xmlns:xlink='http://www.w3.org/1999/xlink' viewBox='0 0 10 10'>"
                           "<rect width='10' height='10' fill='#ff0000'/>"
                           "<image x='2' y='2' width='6' height='6' xlink:href='%1'/>"
                           "<image x='2' y='2' width='6' height='6' "
                           "xlink:href='http://127.0.0.1:9/outside.png'/></svg>")
                           .arg(f.root.path() + "/outside.png")
                           .toUtf8());
    QImage refused;
    QCOMPARE(Thumbnails::render(requestFor(refPath), &refused), false);
    QVERIFY(refused.isNull());
}

// AC-009b: a WebP and a TIFF decode like the PNG cases do. Where the
// machine's Qt cannot read one of them, the case is skipped with the
// reason — the test is honest on every install (R-8).
void TestThumbnails::webpAndTiffAreDecodedLikeTheOtherFormats()
{
    Fixture f;
    const QStringList suffixes = Thumbnails::readableSuffixes();
    QStringList missing;
    if (!suffixes.contains("webp")) {
        missing.append("WebP");
    }
    if (!suffixes.contains("tiff")) {
        missing.append("TIFF");
    }
    if (!missing.isEmpty()) {
        QSKIP(qPrintable(QStringLiteral("the %1 image format plugin is not installed on this machine")
                             .arg(missing.join(QStringLiteral(" and ")))));
    }

    QImage wide(400, 100, QImage::Format_RGB32);
    wide.fill(Qt::red);
    QImage tall(100, 400, QImage::Format_RGB32);
    tall.fill(Qt::blue);
    const QString webpPath = f.root.path() + "/wide.webp";
    const QString tiffPath = f.root.path() + "/tall.tiff";
    QImageWriter webp(webpPath, "webp");
    QImageWriter tiff(tiffPath, "tiff");
    QVERIFY2(webp.canWrite(), qPrintable(webp.errorString()));
    QVERIFY2(tiff.canWrite(), qPrintable(tiff.errorString()));
    QVERIFY(webp.write(wide));
    QVERIFY(tiff.write(tall));

    QImage out;
    QVERIFY(Thumbnails::render(requestFor(webpPath), &out));
    QCOMPARE(out.size(), QSize(48, 48));
    const QColor webpPixel = out.pixelColor(24, 24);
    QVERIFY2(webpPixel.red() >= 250 && webpPixel.green() <= 5 && webpPixel.blue() <= 5,
             qPrintable(webpPixel.name()));
    QCOMPARE(out.pixelColor(24, 2).alpha(), 0);
    QVERIFY(Thumbnails::render(requestFor(tiffPath), &out));
    QCOMPARE(out.size(), QSize(48, 48));
    QCOMPARE(out.pixelColor(24, 24), QColor(Qt::blue));
    QCOMPARE(out.pixelColor(2, 24).alpha(), 0);
}

QTEST_MAIN(TestThumbnails)
#include "thumbnails.moc"
