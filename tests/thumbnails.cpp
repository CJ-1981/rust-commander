#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QImageReader>
#include <QTest>

#include "helpers.h"
#include "ops/Thumbnails.h"

// SPEC-THUMB-001, the thumbnail engine. M1: what makes a file an image, the
// cache key, the decode of a broken file, and the store's memory bound, disk
// copy and eviction (AC-001..AC-006). The provider and the decode of §E are
// M2's. Everything runs on a redirected cache root: no test touches the
// user's own cache.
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
    const QString key = Thumbnails::keyFor(requestFor(path));
    store.insert(key, red);

    QFileInfoList files = QDir(root).entryInfoList(QDir::Files);
    QCOMPARE(files.size(), 1);
    QCOMPARE(files.first().completeBaseName(), key);
    QImage whole = QImage::fromData(fileBytes(files.first().absoluteFilePath()));
    QVERIFY2(!whole.isNull(), "the file under the key is a whole PNG");
    QCOMPARE(store.diskBytes(), files.first().size());

    // A second store on the same folder answers the same image from the disk
    // file alone — the source picture is removed first.
    ThumbnailStore second(root);
    QVERIFY(QFile::remove(path));
    QCOMPARE(second.readDisk(key), red);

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

QTEST_MAIN(TestThumbnails)
#include "thumbnails.moc"
