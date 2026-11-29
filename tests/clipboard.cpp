#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

#include "ops/Clipboard.h"

namespace {

// The local-file URLs on the system clipboard, as another program would see them.
QList<QUrl> systemUrls()
{
    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    return mime ? mime->urls() : QList<QUrl>();
}

// What another program copied, on the system clipboard.
void setSystemUrls(const QList<QUrl> &urls)
{
    auto *mime = new QMimeData;
    mime->setUrls(urls);
    QGuiApplication::clipboard()->setMimeData(mime);
}

// The test process is its own clipboard: nothing of the test before is to remain.
void clearClipboard()
{
    QGuiApplication::clipboard()->clear();
}

}  // namespace

class TestClipboard : public QObject {
    Q_OBJECT

private slots:
    void aCopyIsPutOnTheSystemClipboardAndACutIsNot();
    void aCopyReplacedByAnotherProgramIsDroppedButACutStays();
};

// AC-015: a copy is shared with other programs, a cut is the app's own; a cut
// replaces what the clipboard held.
void TestClipboard::aCopyIsPutOnTheSystemClipboardAndACutIsNot()
{
    QTemporaryDir root;
    const QString p = root.path() + "/p";
    const QString q = root.path() + "/q";
    clearClipboard();

    FileClipboard clip;
    QSignalSpy changed(&clip, &FileClipboard::changed);
    clip.copy({p});
    QCOMPARE(systemUrls(), QList<QUrl>({QUrl::fromLocalFile(p)}));
    QCOMPARE(clip.paths(), QStringList({p}));
    QVERIFY(!clip.isCut());
    QCOMPARE(changed.count(), 1);

    clearClipboard();
    const int beforeCut = changed.count();
    clip.cut({q});
    QVERIFY(systemUrls().isEmpty());
    QCOMPARE(clip.paths(), QStringList({q}));
    QVERIFY(clip.isCut());
    QCOMPARE(changed.count(), beforeCut + 1);

    clearClipboard();
    clip.copy({p});
    QCOMPARE(systemUrls(), QList<QUrl>({QUrl::fromLocalFile(p)}));
    QCOMPARE(clip.paths(), QStringList({p}));
    QVERIFY(!clip.isCut());

    clearClipboard();
}

// AC-016: when another program takes the system clipboard, the app's copy goes
// with it; a cut was never on the system clipboard and stays. A signal that
// finds the published URLs still there drops nothing.
void TestClipboard::aCopyReplacedByAnotherProgramIsDroppedButACutStays()
{
    QTemporaryDir root;
    const QString p = root.path() + "/p";
    const QString q = root.path() + "/q";
    const QList<QUrl> foreign = {QUrl::fromLocalFile(root.path() + "/foreign")};
    clearClipboard();

    FileClipboard clip;
    QSignalSpy changed(&clip, &FileClipboard::changed);
    clip.copy({p});
    int before = changed.count();
    setSystemUrls(foreign);
    QVERIFY(clip.isEmpty());
    QCOMPARE(changed.count(), before + 1);

    clip.cut({q});
    setSystemUrls(foreign);
    QCOMPARE(clip.paths(), QStringList({q}));
    QVERIFY(clip.isCut());

    clip.copy({p});
    before = changed.count();
    emit QGuiApplication::clipboard()->dataChanged();
    QCOMPARE(clip.paths(), QStringList({p}));
    QVERIFY(!clip.isCut());
    QVERIFY(changed.count() > before);

    clearClipboard();
}

QTEST_MAIN(TestClipboard)
#include "clipboard.moc"
