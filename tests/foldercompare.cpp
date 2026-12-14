#include <QtTest>

#include "app/Dialogs.h"
#include "helpers.h"
#include "tools/FolderCompare.h"
#include "tools/FolderCompareWindow.h"

#include <QCheckBox>
#include <QDateTime>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalSpy>
#include <QTableView>
#include <QTemporaryDir>

#include <atomic>
#include <memory>

namespace {

class StubDialogs final : public Dialogs
{
public:
    std::optional<QString> askText(const QString &, const QString &, const QString &) override { return {}; }
    Answer ask(const QString &, const QString &) override { return Answer::No; }
    void tell(const QString &, const QString &) override {}
    FileOps::Answer askOverwrite(const QString &) override { return {FileOps::Existing::Cancel}; }
    FileOps::Existing askMerge(const QString &) override { return FileOps::Existing::Cancel; }
};

const FolderCompare::Entry *findEntry(const FolderCompare::Result &res, const QString &name,
                                      FolderCompare::Verdict verdict)
{
    for (const FolderCompare::Entry &e : res.entries) {
        if (e.name == name && e.verdict == verdict) {
            return &e;
        }
    }
    return nullptr;
}

} // namespace

class TestFolderCompare final : public QObject
{
    Q_OBJECT

private slots:
    void pairsEntriesByNameAndKind();
    void entriesOnOneSideAreReportedSo();
    void verdictsFollowSizeAndDate();
    void theDateToleranceIsTwoSeconds();
    void contentCompareMakesEqualBytesIdentical();
    void contentCompareFindsDifferentBytesWithoutReadingOtherSizes();
    void aStoppedCompareKeepsWhatItFound();
    void theSummaryCountsTheVerdicts();
    void theWindowComparesTheFoldersInItsTwoFields();
};

void TestFolderCompare::pairsEntriesByNameAndKind()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    const QDateTime now = QDateTime::currentDateTimeUtc();
    writeFile(left + QStringLiteral("/same.txt"), "abc");
    writeFile(right + QStringLiteral("/same.txt"), "abc");
    setModified(left + QStringLiteral("/same.txt"), now);
    setModified(right + QStringLiteral("/same.txt"), now);

    makeFolder(left + QStringLiteral("/sub"));
    makeFolder(right + QStringLiteral("/sub"));
    writeFile(left + QStringLiteral("/sub/inside.txt"), "one");
    writeFile(right + QStringLiteral("/sub/inside.txt"), "two-different");

    writeFile(left + QStringLiteral("/left.txt"), "l");
    writeFile(right + QStringLiteral("/right.txt"), "r");

    writeFile(left + QStringLiteral("/kinds.txt"), "file");
    makeFolder(right + QStringLiteral("/kinds.txt"));

    QVERIFY(QFile::link(left + QStringLiteral("/sub"), left + QStringLiteral("/to-sub")));

    FolderCompare::Options opts;
    opts.leftFolder = left;
    opts.rightFolder = right;
    const std::atomic<bool> stop{false};
    const FolderCompare::Result res = FolderCompare::compare(opts, stop);

    QVERIFY(findEntry(res, QStringLiteral("same.txt"), FolderCompare::Verdict::Identical) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("sub"), FolderCompare::Verdict::BothFolders) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("left.txt"), FolderCompare::Verdict::OnlyLeft) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("right.txt"), FolderCompare::Verdict::OnlyRight) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("kinds.txt"), FolderCompare::Verdict::OnlyLeft) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("kinds.txt"), FolderCompare::Verdict::OnlyRight) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("to-sub"), FolderCompare::Verdict::OnlyLeft) != nullptr);

    for (const FolderCompare::Entry &e : res.entries) {
        QVERIFY(e.name != QStringLiteral("inside.txt"));
    }
}

void TestFolderCompare::entriesOnOneSideAreReportedSo()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    writeFile(left + QStringLiteral("/only_l.txt"), "x");
    makeFolder(left + QStringLiteral("/only_l_dir"));
    writeFile(right + QStringLiteral("/only_r.txt"), "y");

    FolderCompare::Options opts;
    opts.leftFolder = left;
    opts.rightFolder = right;
    const std::atomic<bool> stop{false};
    const FolderCompare::Result res = FolderCompare::compare(opts, stop);

    QCOMPARE(res.counts.onlyLeft, 2);
    QCOMPARE(res.counts.onlyRight, 1);
    QVERIFY(findEntry(res, QStringLiteral("only_l.txt"), FolderCompare::Verdict::OnlyLeft) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("only_l_dir"), FolderCompare::Verdict::OnlyLeft) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("only_r.txt"), FolderCompare::Verdict::OnlyRight) != nullptr);
}

void TestFolderCompare::verdictsFollowSizeAndDate()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    const QDateTime base = QDateTime::currentDateTimeUtc();

    writeFile(left + QStringLiteral("/within.txt"), "abcd");
    writeFile(right + QStringLiteral("/within.txt"), "wxyz");
    setModified(left + QStringLiteral("/within.txt"), base);
    setModified(right + QStringLiteral("/within.txt"), base.addMSecs(1000));

    writeFile(left + QStringLiteral("/newer_l.txt"), "abcd");
    writeFile(right + QStringLiteral("/newer_l.txt"), "abcd");
    setModified(left + QStringLiteral("/newer_l.txt"), base.addMSecs(2500));
    setModified(right + QStringLiteral("/newer_l.txt"), base);

    writeFile(left + QStringLiteral("/newer_r.txt"), "abcd");
    writeFile(right + QStringLiteral("/newer_r.txt"), "abcd");
    setModified(left + QStringLiteral("/newer_r.txt"), base);
    setModified(right + QStringLiteral("/newer_r.txt"), base.addMSecs(2500));

    writeFile(left + QStringLiteral("/diffsize.txt"), "abcde");
    writeFile(right + QStringLiteral("/diffsize.txt"), "abcd");

    FolderCompare::Options opts;
    opts.leftFolder = left;
    opts.rightFolder = right;
    const std::atomic<bool> stop{false};
    const FolderCompare::Result res = FolderCompare::compare(opts, stop);

    QVERIFY(findEntry(res, QStringLiteral("within.txt"), FolderCompare::Verdict::Identical) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("newer_l.txt"), FolderCompare::Verdict::NewerLeft) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("newer_r.txt"), FolderCompare::Verdict::NewerRight) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("diffsize.txt"), FolderCompare::Verdict::SizeDiffers) != nullptr);
}

void TestFolderCompare::theDateToleranceIsTwoSeconds()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    const QDateTime base = QDateTime::currentDateTimeUtc();

    writeFile(left + QStringLiteral("/edge_in.txt"), "1234");
    writeFile(right + QStringLiteral("/edge_in.txt"), "1234");
    setModified(left + QStringLiteral("/edge_in.txt"), base);
    setModified(right + QStringLiteral("/edge_in.txt"), base.addMSecs(2000));

    writeFile(left + QStringLiteral("/edge_out.txt"), "1234");
    writeFile(right + QStringLiteral("/edge_out.txt"), "1234");
    setModified(left + QStringLiteral("/edge_out.txt"), base);
    setModified(right + QStringLiteral("/edge_out.txt"), base.addMSecs(2001));

    writeFile(left + QStringLiteral("/exact.txt"), "1234");
    writeFile(right + QStringLiteral("/exact.txt"), "1234");
    setModified(left + QStringLiteral("/exact.txt"), base);
    setModified(right + QStringLiteral("/exact.txt"), base);

    FolderCompare::Options opts;
    opts.leftFolder = left;
    opts.rightFolder = right;
    const std::atomic<bool> stop{false};
    const FolderCompare::Result res = FolderCompare::compare(opts, stop);

    QVERIFY(findEntry(res, QStringLiteral("edge_in.txt"), FolderCompare::Verdict::Identical) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("edge_out.txt"), FolderCompare::Verdict::NewerRight) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("exact.txt"), FolderCompare::Verdict::Identical) != nullptr);
}

void TestFolderCompare::contentCompareMakesEqualBytesIdentical()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    const QDateTime base = QDateTime::currentDateTimeUtc();
    writeFile(left + QStringLiteral("/hour_apart.txt"), "same-bytes");
    writeFile(right + QStringLiteral("/hour_apart.txt"), "same-bytes");
    setModified(left + QStringLiteral("/hour_apart.txt"), base);
    setModified(right + QStringLiteral("/hour_apart.txt"), base.addSecs(3600));

    writeFile(left + QStringLiteral("/same_date.txt"), "same-bytes");
    writeFile(right + QStringLiteral("/same_date.txt"), "same-bytes");
    setModified(left + QStringLiteral("/same_date.txt"), base);
    setModified(right + QStringLiteral("/same_date.txt"), base);

    FolderCompare::Options opts;
    opts.leftFolder = left;
    opts.rightFolder = right;
    opts.compareContent = true;
    const std::atomic<bool> stop{false};
    const FolderCompare::Result res = FolderCompare::compare(opts, stop);

    QVERIFY(findEntry(res, QStringLiteral("hour_apart.txt"), FolderCompare::Verdict::Identical) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("same_date.txt"), FolderCompare::Verdict::Identical) != nullptr);
}

void TestFolderCompare::contentCompareFindsDifferentBytesWithoutReadingOtherSizes()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    const QDateTime base = QDateTime::currentDateTimeUtc();
    writeFile(left + QStringLiteral("/diff3.txt"), "abXdef");
    writeFile(right + QStringLiteral("/diff3.txt"), "abYdef");
    setModified(left + QStringLiteral("/diff3.txt"), base);
    setModified(right + QStringLiteral("/diff3.txt"), base);

    writeFile(left + QStringLiteral("/diffsize.txt"), "1234567890");
    writeFile(right + QStringLiteral("/diffsize.txt"), "12345");
    setModified(left + QStringLiteral("/diffsize.txt"), base);
    setModified(right + QStringLiteral("/diffsize.txt"), base.addSecs(3600));

    FolderCompare::Options opts;
    opts.leftFolder = left;
    opts.rightFolder = right;
    opts.compareContent = true;
    const std::atomic<bool> stop{false};

    qint64 bytesReported = 0;
    const FolderCompare::Result res = FolderCompare::compare(opts, stop, [&](const FolderCompare::Progress &p) {
        if (p.comparingBytes) {
            bytesReported += p.bytesRead;
        }
    });

    QVERIFY(findEntry(res, QStringLiteral("diff3.txt"), FolderCompare::Verdict::ContentDiffers) != nullptr);
    QVERIFY(findEntry(res, QStringLiteral("diffsize.txt"), FolderCompare::Verdict::SizeDiffers) != nullptr);
    QCOMPARE(bytesReported, qint64(0));

    opts.compareContent = false;
    qint64 bytesOff = 0;
    const FolderCompare::Result resOff = FolderCompare::compare(opts, stop, [&](const FolderCompare::Progress &p) {
        if (p.comparingBytes) {
            bytesOff += p.bytesRead;
        }
    });
    QCOMPARE(bytesOff, qint64(0));
    QVERIFY(findEntry(resOff, QStringLiteral("diff3.txt"), FolderCompare::Verdict::Identical) != nullptr);
}

void TestFolderCompare::aStoppedCompareKeepsWhatItFound()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    for (int i = 0; i < 150; ++i) {
        writeFile(left + QStringLiteral("/f%1.txt").arg(i, 3, 10, QLatin1Char('0')), "a");
    }

    std::atomic<bool> stop{false};
    int reports = 0;
    FolderCompare::Options opts;
    opts.leftFolder = left;
    opts.rightFolder = right;
    const FolderCompare::Result res = FolderCompare::compare(opts, stop, [&](const FolderCompare::Progress &) {
        ++reports;
        stop.store(true, std::memory_order_relaxed);
    });

    QVERIFY(res.stopped);
    QVERIFY(reports >= 1);
    QVERIFY(res.entries.size() > 0);
    QVERIFY(res.entries.size() < 150);
}

void TestFolderCompare::theSummaryCountsTheVerdicts()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    const QDateTime base = QDateTime::currentDateTimeUtc();
    writeFile(left + QStringLiteral("/a_same.txt"), "1");
    writeFile(right + QStringLiteral("/a_same.txt"), "1");
    setModified(left + QStringLiteral("/a_same.txt"), base);
    setModified(right + QStringLiteral("/a_same.txt"), base);

    writeFile(left + QStringLiteral("/b_only_l.txt"), "1");
    writeFile(right + QStringLiteral("/c_only_r.txt"), "1");

    writeFile(left + QStringLiteral("/d_newer_l.txt"), "1");
    writeFile(right + QStringLiteral("/d_newer_l.txt"), "1");
    setModified(left + QStringLiteral("/d_newer_l.txt"), base.addSecs(10));
    setModified(right + QStringLiteral("/d_newer_l.txt"), base);

    makeFolder(left + QStringLiteral("/e_dir"));
    makeFolder(right + QStringLiteral("/e_dir"));

    FolderCompare::Options opts;
    opts.leftFolder = left;
    opts.rightFolder = right;
    const std::atomic<bool> stop{false};
    const FolderCompare::Result res = FolderCompare::compare(opts, stop);

    const QString summary = FolderCompare::summaryText(res);
    QVERIFY(summary.contains(QStringLiteral("1 only on the left")));
    QVERIFY(summary.contains(QStringLiteral("1 only on the right")));
    QVERIFY(summary.contains(QStringLiteral("1 newer on the left")));
    QVERIFY(summary.contains(QStringLiteral("1 identical")));
    QVERIFY(summary.contains(QStringLiteral("1 folders on both sides")));

    // Differences come before identical/both-folders.
    QCOMPARE(res.entries.first().name, QStringLiteral("b_only_l.txt"));
    QCOMPARE(res.entries.last().name, QStringLiteral("e_dir"));

    // Matching pair summary.
    const QString mLeft = dir.filePath(QStringLiteral("mleft"));
    const QString mRight = dir.filePath(QStringLiteral("mright"));
    makeFolder(mLeft);
    makeFolder(mRight);
    writeFile(mLeft + QStringLiteral("/x.txt"), "1");
    writeFile(mRight + QStringLiteral("/x.txt"), "1");
    setModified(mLeft + QStringLiteral("/x.txt"), base);
    setModified(mRight + QStringLiteral("/x.txt"), base);
    opts.leftFolder = mLeft;
    opts.rightFolder = mRight;
    const FolderCompare::Result matchRes = FolderCompare::compare(opts, stop);
    QVERIFY(FolderCompare::summaryText(matchRes).contains(QStringLiteral("The folders match")));
}

void TestFolderCompare::theWindowComparesTheFoldersInItsTwoFields()
{
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    const QString left = dir.filePath(QStringLiteral("left"));
    const QString right = dir.filePath(QStringLiteral("right"));
    makeFolder(left);
    makeFolder(right);

    const QDateTime base = QDateTime::currentDateTimeUtc();
    writeFile(left + QStringLiteral("/shared.txt"), "abc");
    writeFile(right + QStringLiteral("/shared.txt"), "abc");
    setModified(left + QStringLiteral("/shared.txt"), base);
    setModified(right + QStringLiteral("/shared.txt"), base);
    makeFolder(left + QStringLiteral("/only_dir"));
    writeFile(left + QStringLiteral("/extra.txt"), "x");
    writeFile(right + QStringLiteral("/other.txt"), "y");

    StubDialogs dialogs;
    auto win = std::make_unique<FolderCompareWindow>(left, right, dialogs);
    win->show();

    QSignalSpy finishedSpy(win.get(), &FolderCompareWindow::compareFinished);
    win->compareButton()->click();
    QVERIFY(finishedSpy.wait(5000));

    QCOMPARE(win->table()->model()->rowCount(), 4);
    QVERIFY(!win->statusLabel()->text().isEmpty());
    QVERIFY(win->markButton()->isEnabled());
}

QTEST_MAIN(TestFolderCompare)
#include "foldercompare.moc"
