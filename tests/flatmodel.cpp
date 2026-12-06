#include "helpers.h"
#include "panels/FlatModel.h"

#include <QDir>
#include <QSet>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

namespace {
bool waitListed(const FlatModel &model, int timeoutMs = 15000)
{
    return QTest::qWaitFor([&model]() { return !model.isLoading(); }, timeoutMs);
}
}  // namespace

class TestFlatModel : public QObject {
    Q_OBJECT

private slots:
    void theFlatListHoldsEveryFileUnderTheFolder();
    void bundlesAreNotLookedInto();
    void resultsArriveWhileTheWalkGoes();
    void theInFolderColumnSaysWhereEachFileIs();
    void theWalkCanBeStoppedAndRestarted();
    void aRewalkReplacesTheList();
};

void TestFlatModel::theFlatListHoldsEveryFileUnderTheFolder()
{
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString root = temp.path();

    writeFile(root + "/top.txt", "top");
    makeFolder(root + "/empty");
    makeFolder(root + "/a/b/c");
    writeFile(root + "/a/one.txt", "1");
    writeFile(root + "/a/b/two.txt", "2");
    writeFile(root + "/a/b/c/three.txt", "3");

    FlatModel model;
    model.setPath(root);
    QVERIFY(waitListed(model));

    QCOMPARE(model.rowCount(), 4);
    QSet<QString> paths;
    for (int r = 0; r < model.rowCount(); ++r) {
        const QModelIndex idx = model.index(r, 0);
        QCOMPARE(idx.data(FileModel::IsDirRole).toBool(), false);
        paths.insert(idx.data(FileModel::PathRole).toString());
    }
    QCOMPARE(paths.size(), 4);
    QVERIFY(paths.contains(QFileInfo(root + "/top.txt").absoluteFilePath()));
    QVERIFY(paths.contains(QFileInfo(root + "/a/one.txt").absoluteFilePath()));
    QVERIFY(paths.contains(QFileInfo(root + "/a/b/two.txt").absoluteFilePath()));
    QVERIFY(paths.contains(QFileInfo(root + "/a/b/c/three.txt").absoluteFilePath()));
}

void TestFlatModel::bundlesAreNotLookedInto()
{
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString root = temp.path();

    writeFile(root + "/top.txt", "top");
    makeFolder(root + "/Player.app/Contents/MacOS");
    writeFile(root + "/Player.app/Contents/MacOS/player", "bin");

    FlatModel model;
    model.setPath(root);
    QVERIFY(waitListed(model));

#ifdef Q_OS_MAC
    QCOMPARE(model.rowCount(), 1);
    QCOMPARE(model.index(0, 0).data(FileModel::PathRole).toString(),
             QFileInfo(root + "/top.txt").absoluteFilePath());
#else
    QCOMPARE(model.rowCount(), 2);
#endif
}

void TestFlatModel::resultsArriveWhileTheWalkGoes()
{
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString root = temp.path();

    for (int d = 0; d < 25; ++d) {
        const QString dir = QStringLiteral("%1/d%2").arg(root).arg(d);
        makeFolder(dir);
        for (int f = 0; f < 20; ++f) {
            writeFile(QStringLiteral("%1/f%2.txt").arg(dir).arg(f), "x");
        }
    }

    FlatModel model;
    QSignalSpy insertedSpy(&model, &QAbstractItemModel::rowsInserted);
    model.setPath(root);

    bool guiTimerFired = false;
    QTimer::singleShot(10, [&guiTimerFired]() { guiTimerFired = true; });
    QVERIFY(waitListed(model));
    QVERIFY(guiTimerFired);
    QCOMPARE(model.rowCount(), 500);
}

void TestFlatModel::theInFolderColumnSaysWhereEachFileIs()
{
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString root = temp.path();

    writeFile(root + "/top.txt", "top");
    makeFolder(root + "/b/c");
    writeFile(root + "/b/mid.txt", "mid");
    writeFile(root + "/b/c/deep.txt", "deep");

    FlatModel model;
    QCOMPARE(model.headerData(FileModel::LocationColumn, Qt::Horizontal).toString(),
             QStringLiteral("In folder"));

    model.setPath(root);
    QVERIFY(waitListed(model));
    QCOMPARE(model.rowCount(), 3);

    auto rowFor = [&model](const QString &name) -> int {
        for (int r = 0; r < model.rowCount(); ++r) {
            if (model.index(r, FileModel::NameColumn).data().toString() == name)
                return r;
        }
        return -1;
    };

    const int rTop = rowFor(QStringLiteral("top.txt"));
    const int rMid = rowFor(QStringLiteral("mid.txt"));
    const int rDeep = rowFor(QStringLiteral("deep.txt"));
    QVERIFY(rTop >= 0 && rMid >= 0 && rDeep >= 0);

    QCOMPARE(model.index(rTop, FileModel::LocationColumn).data(Qt::DisplayRole).toString(),
             QString());
    QCOMPARE(model.index(rMid, FileModel::LocationColumn).data(Qt::DisplayRole).toString(),
             QStringLiteral("b"));
    QCOMPARE(model.index(rDeep, FileModel::LocationColumn).data(Qt::DisplayRole).toString(),
             QStringLiteral("b/c"));
    QCOMPARE(model.index(rMid, FileModel::LocationColumn).data(Qt::ToolTipRole).toString(),
             QFileInfo(root + "/b").absoluteFilePath());
}

void TestFlatModel::theWalkCanBeStoppedAndRestarted()
{
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString root = temp.path();
    for (int d = 0; d < 20; ++d) {
        makeFolder(QStringLiteral("%1/d%2").arg(root).arg(d));
        for (int f = 0; f < 10; ++f) {
            writeFile(QStringLiteral("%1/d%2/f%3.txt").arg(root).arg(d).arg(f), "x");
        }
    }

    FlatModel model;
    model.setPath(root);
    model.stop();
    QVERIFY(waitListed(model));

    model.setPath(root);
    QVERIFY(waitListed(model));
    QCOMPARE(model.rowCount(), 200);
}

void TestFlatModel::aRewalkReplacesTheList()
{
    QTemporaryDir temp;
    QVERIFY(temp.isValid());
    const QString root = temp.path();
    writeFile(root + "/one.txt", "1");

    FlatModel model;
    model.setPath(root);
    QVERIFY(waitListed(model));
    QCOMPARE(model.rowCount(), 1);

    writeFile(root + "/two.txt", "2");
    model.reload();
    QVERIFY(waitListed(model));
    QCOMPARE(model.rowCount(), 2);
}

QTEST_MAIN(TestFlatModel)
#include "flatmodel.moc"
