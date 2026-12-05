#include <QAbstractButton>
#include <QApplication>
#include <QBuffer>
#include <QColor>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImageReader>
#include <QLabel>
#include <QPalette>
#include <QPointer>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QTest>
#include <QToolButton>

#include "app/Dialogs.h"
#include "app/Theme.h"
#include "helpers.h"
#include "ops/Thumbnails.h"
#include "viewer/ImageViewerWindow.h"
#include "viewer/ViewerWindow.h"

// SPEC-THUMB-001, the image viewer (M3). Fitted on open, zoomed by the keys,
// panned by dragging (AC-018); N and P walk the pictures the window was given
// (AC-019), by name when the path was typed and no pane listed it (AC-018a);
// an animated GIF plays at every zoom (AC-020); Esc closes, the status line
// says what is shown, a picture that cannot be shown says so with a button
// and the window keeps working, the load never runs on the GUI thread, the
// colours follow the scheme and the window starts at 760 x 560 (AC-021).
namespace {

constexpr qint64 kMiB = 1024 * 1024;
constexpr qint64 kMaxBytes = 256 * kMiB;

// An opaque picture.
QImage solid(int width, int height, const QColor &colour)
{
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(colour);
    return image;
}

bool writePng(const QString &path, const QImage &image)
{
    return image.save(path, "PNG");
}

// GIF LZW: every pixel is emitted as its own colour code, an entry added for
// each (that is what grows the code width). The code size grows one step
// after the decoder would — it adds entries one behind the encoder — which
// is the +1 in the growth rule.
QByteArray lzwData(const QVector<int> &pixels, int minCodeSize)
{
    const int clearCode = 1 << minCodeSize;
    const int endCode = clearCode + 1;
    int codeSize = minCodeSize + 1;
    int next = endCode + 1;

    QByteArray bits;
    unsigned char current = 0;
    int bitPos = 0;
    const auto emitCode = [&](int code) {
        for (int b = 0; b < codeSize; ++b) {
            if ((code >> b) & 1) {
                current |= char(1 << bitPos);
            }
            if (++bitPos == 8) {
                bits.append(char(current));
                current = 0;
                bitPos = 0;
            }
        }
    };

    emitCode(clearCode);
    for (const int pixel : pixels) {
        emitCode(pixel);
        ++next;
        if (next == (1 << codeSize) + 1) {
            ++codeSize;
        }
    }
    emitCode(endCode);
    if (bitPos > 0) {
        bits.append(char(current));
    }
    return bits;
}

// A GIF of `pixels.width() x pixels.height()` frames of 100 ms each, one
// solid colour per frame named by `colours`.
QByteArray animatedGif(const QSize &size, const QList<QColor> &colours)
{
    QByteArray gif;
    gif.append("GIF89a");
    gif.append(char(size.width() & 0xFF)).append(char((size.width() >> 8) & 0xFF));
    gif.append(char(size.height() & 0xFF)).append(char((size.height() >> 8) & 0xFF));
    int tableBits = 1;
    while ((1 << (tableBits + 1)) < colours.size()) {
        ++tableBits;
    }
    const int tableSize = 1 << (tableBits + 1);
    gif.append(char(0x80 | tableBits));       // a global table of 2^(bits+1) colours
    gif.append(char(0)).append(char(0));      // background, aspect
    for (int i = 0; i < tableSize; ++i) {
        const QColor c = i < colours.size() ? colours.at(i) : QColor(Qt::black);
        gif.append(char(c.red())).append(char(c.green())).append(char(c.blue()));
    }
    gif.append(char(0x21)).append(char(0xFF)).append(char(0x0B));  // Netscape loop
    gif.append("NETSCAPE2.0");
    gif.append(char(0x03)).append(char(0x01)).append(char(0x00)).append(char(0x00)).append(char(0x00));

    const int pixelCount = size.width() * size.height();
    for (int f = 0; f < colours.size(); ++f) {
        gif.append(char(0x21)).append(char(0xF9)).append(char(0x04));
        gif.append(char(0x04));                          // disposal to background
        gif.append(char(10)).append(char(0));            // 10 hundredths of a second: 100 ms
        gif.append(char(0)).append(char(0));             // no transparency; terminator
        gif.append(char(0x2C));
        gif.append(char(0)).append(char(0)).append(char(0)).append(char(0));
        gif.append(char(size.width() & 0xFF)).append(char((size.width() >> 8) & 0xFF));
        gif.append(char(size.height() & 0xFF)).append(char((size.height() >> 8) & 0xFF));
        gif.append(char(0x00));                          // no local table
        gif.append(char(0x02));                          // LZW minimum code size
        const QVector<int> pixels(pixelCount, f);
        const QByteArray data = lzwData(pixels, 2);
        int at = 0;
        while (at < data.size()) {                       // sub-blocks of at most 255
            const int chunk = qMin(255, data.size() - at);
            gif.append(char(chunk)).append(data.mid(at, chunk));
            at += chunk;
        }
        gif.append(char(0x00));                          // block terminator
    }
    gif.append(char(0x3B));  // trailer
    return gif;
}

// The button of `window` whose text is `text`.

QAbstractButton *buttonWith(const QWidget *window, const QString &text)
{
    for (QAbstractButton *button : window->findChildren<QAbstractButton *>()) {
        if (button->text() == text) {
            return button;
        }
    }
    return nullptr;
}

// A folder of pictures under a temp root; every store these tests touch is
// built inside it. (The root is declared first: `folder` reads its path in
// its own initializer.)
struct Fixture {
    QTemporaryDir root;
    QString folder = root.path() + "/pics";

    Fixture()
    {
        makeFolder(folder);
    }

    QString path(const QString &name) const { return folder + "/" + name; }
};

}  // namespace

class TestImageViewer : public QObject {
    Q_OBJECT

private slots:
    void fitsZoomsAndPans();
    void nextAndPreviousWalkTheFoldersImages();
    void aTypedPathWalksTheFolderByName();
    void anAnimatedGifPlays();
    void escClosesAndTheStatusTellsThePicture();
};

// AC-018. A 1000 x 500 picture in a 400 x 300 window opens fitted (400 x 200,
// zoom 0.4); + makes it larger, - twice smaller than that, 0 is 100 %, Enter
// fits again; at 100 % a drag by (50, 30) moves both scroll bars by 50 and 30.
void TestImageViewer::fitsZoomsAndPans()
{
    Fixture f;
    const QImage picture = solid(1000, 500, QColor(Qt::red));
    QVERIFY(writePng(f.path("big.png"), picture));

    ImageViewerWindow w(f.path("big.png"), {}, nullptr);
    w.resize(400, 300);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QTRY_COMPARE_WITH_TIMEOUT(w.shownPixmap().size(), QSize(400, 200), 5000);
    QVERIFY(w.isFit());
    QCOMPARE(w.zoom(), 0.4);

    QTest::keyClick(&w, Qt::Key_Plus);
    QTRY_COMPARE_WITH_TIMEOUT(w.shownPixmap().size(), QSize(500, 250), 5000);
    QVERIFY(!w.isFit());
    QVERIFY(w.zoom() > 0.4);

    QTest::keyClick(&w, Qt::Key_Minus);
    QTest::keyClick(&w, Qt::Key_Minus);
    QTRY_COMPARE_WITH_TIMEOUT(w.shownPixmap().size(), QSize(320, 160), 5000);
    QVERIFY2(w.shownPixmap().width() < 500 && w.shownPixmap().height() < 250,
             "two steps out are smaller than one step in was");

    QTest::keyClick(&w, Qt::Key_0);
    QTRY_COMPARE_WITH_TIMEOUT(w.shownPixmap().size(), QSize(1000, 500), 5000);
    QCOMPARE(w.zoom(), 1.0);

    QTest::keyClick(&w, Qt::Key_Return);
    QTRY_COMPARE_WITH_TIMEOUT(w.shownPixmap().size(), QSize(400, 200), 5000);
    QVERIFY(w.isFit());
    QCOMPARE(w.zoom(), 0.4);

    // At 100 %, a drag moves the view: both bars grow by the drag's extent,
    // so the content moves up and left under the cursor.
    QTest::keyClick(&w, Qt::Key_0);
    QTRY_COMPARE_WITH_TIMEOUT(w.zoom(), 1.0, 5000);
    QScrollBar *horizontal = w.findChild<QScrollBar *>();
    QVERIFY(horizontal);
    QScrollBar *vertical = nullptr;
    for (QScrollBar *bar : w.findChildren<QScrollBar *>()) {
        if (bar->orientation() == Qt::Horizontal) {
            horizontal = bar;
        } else {
            vertical = bar;
        }
    }
    QVERIFY(horizontal && vertical);
    QCOMPARE(horizontal->value(), 0);
    QCOMPARE(vertical->value(), 0);

    const QPoint from = w.findChild<QScrollArea *>()->viewport()->rect().center();
    QTest::mousePress(w.findChild<QScrollArea *>()->viewport(), Qt::LeftButton, Qt::NoModifier, from);
    QTest::mouseMove(w.findChild<QScrollArea *>()->viewport(), from + QPoint(20, 12));
    QTest::mouseMove(w.findChild<QScrollArea *>()->viewport(), from + QPoint(35, 21));
    QTest::mouseMove(w.findChild<QScrollArea *>()->viewport(), from + QPoint(50, 30));
    QTest::mouseRelease(w.findChild<QScrollArea *>()->viewport(), Qt::LeftButton, Qt::NoModifier,
                        from + QPoint(50, 30));
    QCOMPARE(horizontal->value(), 50);
    QCOMPARE(vertical->value(), 30);
}

// AC-019. The siblings were a.png, b.txt, c.jpg, d.png, e.png in that order;
// the window opened on c.jpg: N goes to d, PgDn to e, N at the end stays,
// P walks back to a and stays there; b.txt is never shown.
void TestImageViewer::nextAndPreviousWalkTheFoldersImages()
{
    Fixture f;
    QVERIFY(writePng(f.path("a.png"), solid(30, 20, QColor(Qt::red))));
    writeFile(f.path("b.txt"), "text");
    QVERIFY(QImage(solid(30, 20, QColor(Qt::green))).save(f.path("c.jpg"), "JPEG"));
    QVERIFY(writePng(f.path("d.png"), solid(30, 20, QColor(Qt::blue))));
    QVERIFY(writePng(f.path("e.png"), solid(30, 20, QColor(Qt::cyan))));
    const QStringList siblings = {f.path("a.png"), f.path("b.txt"), f.path("c.jpg"),
                                  f.path("d.png"), f.path("e.png")};

    ImageViewerWindow w(f.path("c.jpg"), siblings, nullptr);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QCOMPARE(w.filePath(), f.path("c.jpg"));
    // The index is the position among the pictures the window walks (b.txt
    // was in the list and is filtered out): a.png, c.jpg, d.png, e.png.
    QCOMPARE(w.index(), 1);
    QTRY_VERIFY_WITH_TIMEOUT(!w.shownPixmap().isNull(), 5000);
    QVERIFY(!w.shownPixmap().isNull());

    QTest::keyClick(&w, Qt::Key_N);
    QTRY_COMPARE_WITH_TIMEOUT(w.filePath(), f.path("d.png"), 5000);
    QTRY_VERIFY_WITH_TIMEOUT(!w.shownPixmap().isNull(), 5000);
    QCOMPARE(w.index(), 2);

    QTest::keyClick(&w, Qt::Key_PageDown);
    QTRY_COMPARE_WITH_TIMEOUT(w.filePath(), f.path("e.png"), 5000);
    QCOMPARE(w.index(), 3);

    QTest::keyClick(&w, Qt::Key_N);
    QCOMPARE(w.filePath(), f.path("e.png"));  // the end stays
    QCOMPARE(w.index(), 3);

    QTest::keyClick(&w, Qt::Key_P);
    QTRY_COMPARE_WITH_TIMEOUT(w.filePath(), f.path("d.png"), 5000);
    QTest::keyClick(&w, Qt::Key_PageUp);
    QTRY_COMPARE_WITH_TIMEOUT(w.filePath(), f.path("c.jpg"), 5000);
    QTest::keyClick(&w, Qt::Key_P);
    QTRY_COMPARE_WITH_TIMEOUT(w.filePath(), f.path("a.png"), 5000);
    QCOMPARE(w.index(), 0);
    QTest::keyClick(&w, Qt::Key_P);
    QCOMPARE(w.filePath(), f.path("a.png"));  // the other end stays
    QCOMPARE(w.index(), 0);
}

// AC-018a. The path was typed (the command line), not taken from a pane: the
// pictures are the folder's own, by name, and N walks that order.
void TestImageViewer::aTypedPathWalksTheFolderByName()
{
    Fixture f;
    QVERIFY(writePng(f.path("a.png"), solid(20, 20, QColor(Qt::red))));
    writeFile(f.path("b.txt"), "text");
    QVERIFY(QImage(solid(20, 20, QColor(Qt::green))).save(f.path("c.jpg"), "JPEG"));
    QVERIFY(writePng(f.path("d.png"), solid(20, 20, QColor(Qt::blue))));

    // What MainWindow::showViewer builds for a path no pane listed: the
    // folder on disk, by name, pictures only.
    QStringList siblings;
    const QFileInfoList entries =
            QDir(f.folder).entryInfoList(QDir::Files, QDir::Name);
    for (const QFileInfo &entry : entries) {
        if (Thumbnails::isImagePath(entry.absoluteFilePath())) {
            siblings.append(entry.absoluteFilePath());
        }
    }
    QCOMPARE(siblings, QStringList({f.path("a.png"), f.path("c.jpg"), f.path("d.png")}));

    ImageViewerWindow w(f.path("c.jpg"), siblings, nullptr);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QTRY_VERIFY_WITH_TIMEOUT(!w.shownPixmap().isNull(), 5000);
    QTest::keyClick(&w, Qt::Key_N);
    QTRY_COMPARE_WITH_TIMEOUT(w.filePath(), f.path("d.png"), 5000);
}

// AC-020. A three-frame GIF of solid colours plays at fit and at zoom 2.0.
void TestImageViewer::anAnimatedGifPlays()
{
    Fixture f;
    const QList<QColor> colours = {QColor(255, 0, 0), QColor(0, 255, 0), QColor(0, 0, 255)};
    writeFile(f.path("anim.gif"), animatedGif(QSize(20, 20), colours));
    QImageReader probe(f.path("anim.gif"));
    QVERIFY(probe.canRead());
    QCOMPARE(probe.imageCount(), 3);

    ImageViewerWindow w(f.path("anim.gif"), {}, nullptr);
    w.resize(400, 300);
    w.show();
    QVERIFY(QTest::qWaitForWindowExposed(&w));
    QTRY_VERIFY_WITH_TIMEOUT(!w.shownPixmap().isNull(), 5000);

    // The shown colour changes: at least two of the three within 700 ms.
    QSet<QRgb> seen;
    const auto centre = [&w] {
        return QColor(w.shownPixmap().toImage().pixel(w.shownPixmap().width() / 2,
                                                      w.shownPixmap().height() / 2)).rgb();
    };
    seen.insert(centre());
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 700 && seen.size() < 3) {
        QTest::qWait(30);
        seen.insert(centre());
    }
    QVERIFY2(seen.size() >= 2, qPrintable(QStringLiteral("colours seen: %1").arg(seen.size())));

    // A window whose picture area is exactly 40 x 40 fits the 20 x 20 gif at
    // zoom 2.0, and the frames follow.
    w.resize(40, 80);
    QTest::keyClick(&w, Qt::Key_Return);
    QTRY_COMPARE_WITH_TIMEOUT(w.zoom(), 2.0, 5000);
    QVERIFY(w.isFit());
    QTRY_COMPARE_WITH_TIMEOUT(w.shownPixmap().size(), QSize(40, 40), 5000);
    QCOMPARE(w.shownPixmap().size(), QSize(40, 40));
}

// AC-021 (and REQ-021). Esc closes; the status line says the path, the pixel
// size and the zoom; a refused or too-big picture says so with the message
// and the ViewerWindow placeholder's button, and the window keeps working;
// a window deleted mid-load is safe; the colours follow the scheme and the
// window starts at 760 x 560.
void TestImageViewer::escClosesAndTheStatusTellsThePicture()
{
    Fixture f;
    QVERIFY(writePng(f.path("pic.png"), solid(640, 480, QColor(Qt::red))));
    writeFile(f.path("broken.png"), QByteArray(200, 'x'));
    // A header of a picture too big to decode: 20000 x 20000 as a one-bit PNG.
    QImage huge(20000, 20000, QImage::Format_Mono);
    huge.fill(0);
    QVERIFY2(huge.save(f.path("huge.png"), "PNG"), "the 20000 x 20000 fixture is written");

    // The window starts at the size the text viewer starts at, before shown.
    {
        ImageViewerWindow sized(f.path("pic.png"), {}, nullptr);
        QCOMPARE(sized.width(), 760);
        QCOMPARE(sized.height(), 560);
    }

    // The load of a window that is deleted mid-flight never touches the dead
    // window: the watcher goes with it, the result is dropped.
    {
        QPointer<ImageViewerWindow> mid = ImageViewerWindow::open(f.path("pic.png"), {}, nullptr);
        delete mid.data();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QTest::qWait(100);
        QVERIFY(mid.isNull());
    }

    // The good picture: the status line holds the file name, the pixel size
    // and the zoom; Esc closes.
    QPointer<ImageViewerWindow> good =
            ImageViewerWindow::open(f.path("pic.png"), {}, nullptr);
    good->show();
    QVERIFY(QTest::qWaitForWindowExposed(good));
    QTRY_VERIFY_WITH_TIMEOUT(!good->shownPixmap().isNull(), 5000);
    QVERIFY(good->status()->text().contains(QStringLiteral("pic.png")));
    QVERIFY(good->status()->text().contains(QStringLiteral("640")));
    QVERIFY(good->status()->text().contains(QStringLiteral("480")));
    QVERIFY(good->status()->text().contains(QStringLiteral("Fit")));
    QTest::keyClick(good, Qt::Key_Escape);
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QVERIFY(good.isNull());

    // The broken picture: the message and the button the ViewerWindow shows
    // for a non-text file, no picture, and N walks on. (Heap-made: Esc
    // deletes the window.)
    {
        writeFile(f.root.path() + "/not-text.bin", QByteArray("text\x00binary", 11));
        ScriptedDialogs dialogs;
        ViewerWindow textPlaceholder(f.root.path() + "/not-text.bin", ViewerWindow::Mode::View,
                                     dialogs);
        QAbstractButton *placeholder = buttonWith(&textPlaceholder,
                                                  QStringLiteral("Open it with its application"));
        QVERIFY(placeholder);

        QPointer<ImageViewerWindow> broken =
                ImageViewerWindow::open(f.path("broken.png"),
                                        {f.path("broken.png"), f.path("pic.png")}, nullptr);
        broken->show();
        QVERIFY(QTest::qWaitForWindowExposed(broken));
        QTRY_VERIFY_WITH_TIMEOUT(buttonWith(broken, QStringLiteral("Open it with its application")),
                                 5000);
        QVERIFY(broken->shownPixmap().isNull());
        QVERIFY(!broken->status()->text().isEmpty());
        QVERIFY(buttonWith(broken, QStringLiteral("Open it with its application"))->text()
                == placeholder->text());
        bool messageSeen = false;
        for (QLabel *label : broken->findChildren<QLabel *>()) {
            if (label->text().contains(QStringLiteral("could not be shown"))) {
                messageSeen = true;
            }
        }
        QVERIFY(messageSeen);
        QTest::keyClick(broken, Qt::Key_N);
        QTRY_COMPARE_WITH_TIMEOUT(broken->filePath(), f.path("pic.png"), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(!broken->shownPixmap().isNull(), 5000);
        QTest::keyClick(broken, Qt::Key_Escape);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(broken.isNull());
    }

    // The too-big-to-decode picture: the same fallback.
    {
        QPointer<ImageViewerWindow> huge =
                ImageViewerWindow::open(f.path("huge.png"), {}, nullptr);
        huge->show();
        QVERIFY(QTest::qWaitForWindowExposed(huge));
        QTRY_VERIFY_WITH_TIMEOUT(buttonWith(huge, QStringLiteral("Open it with its application")),
                                 5000);
        QVERIFY(huge->shownPixmap().isNull());
        QTest::keyClick(huge, Qt::Key_Escape);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(huge.isNull());
    }

    // A file above the read bound is refused without being read.
    {
        const QString bigPath = f.path("big.jpg");
        {
            QFile file(bigPath);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(QByteArrayLiteral("not really a jpeg"));
            QVERIFY(file.seek(kMaxBytes + kMiB));  // a hole: sparse where the platform allows
            QVERIFY(file.write(QByteArrayLiteral("tail")) == 4);
        }
        QCOMPARE(QFileInfo(bigPath).size(), kMaxBytes + kMiB + 4);
        QPointer<ImageViewerWindow> big = ImageViewerWindow::open(bigPath, {}, nullptr);
        big->show();
        QVERIFY(QTest::qWaitForWindowExposed(big));
        QTRY_VERIFY_WITH_TIMEOUT(buttonWith(big, QStringLiteral("Open it with its application")),
                                 5000);
        QVERIFY(big->shownPixmap().isNull());
        QTest::keyClick(big, Qt::Key_Escape);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(big.isNull());
    }

    // The colours are the scheme's: light under the light theme, dark under
    // the dark one.
    {
        Theme::apply(Theme::Mode::Light);
        QPointer<ImageViewerWindow> light =
                ImageViewerWindow::open(f.path("pic.png"), {}, nullptr);
        light->show();
        QVERIFY(QTest::qWaitForWindowExposed(light));
        QVERIFY2(light->palette().window().color().lightness() > 128,
                 qPrintable(QStringLiteral("light theme window: %1")
                                .arg(light->palette().window().color().name())));
        QVERIFY(light->palette().window().color()
                == QGuiApplication::palette().window().color());
        QTest::keyClick(light, Qt::Key_Escape);
    }
    {
        // The app's dark: the default-dark scheme. (Mode::Dark alone with
        // the "default" scheme leaves the palette light — a pre-existing
        // choice of Theme, not this window's.)
        Theme::apply(Theme::Mode::Dark, QStringLiteral("default-dark"));
        QPointer<ImageViewerWindow> dark =
                ImageViewerWindow::open(f.path("pic.png"), {}, nullptr);
        dark->show();
        QVERIFY(QTest::qWaitForWindowExposed(dark));
        QVERIFY2(dark->palette().window().color().lightness() < 128,
                 qPrintable(QStringLiteral("dark theme window: %1")
                                .arg(dark->palette().window().color().name())));
        QVERIFY(dark->palette().window().color()
                == QGuiApplication::palette().window().color());
        QTest::keyClick(dark, Qt::Key_Escape);
        Theme::apply(Theme::Mode::Light, QStringLiteral("default"));
    }
}

QTEST_MAIN(TestImageViewer)
#include "imageviewer.moc"
