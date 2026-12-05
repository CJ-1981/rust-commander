#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QRegularExpression>
#include <QSet>
#include <QSignalSpy>
#include <QTest>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <optional>

#include "app/Dialogs.h"
#include "helpers.h"
#include "ops/OperationRunner.h"
#include "ops/OperationsWindow.h"

namespace {

// Answers from a script, and remembers what it was asked. As the fixture of
// tests/operationrunner.cpp: nothing here is answered unless a test says so.
class ScriptedDialogs : public Dialogs {
public:
    std::optional<QString> askText(const QString &, const QString &, const QString &) override
    {
        return std::nullopt;
    }
    Answer ask(const QString &, const QString &) override { return Answer::Cancel; }
    void tell(const QString &title, const QString &text) override
    {
        told.append(title + ": " + text);
    }
    FileOps::Answer askOverwrite(const QString &target) override
    {
        targets.append(target);
        return script.isEmpty() ? FileOps::Existing::Cancel : script.takeFirst();
    }
    FileOps::Existing askMerge(const QString &) override
    {
        return merge.isEmpty() ? FileOps::Existing::Cancel : merge.takeFirst();
    }

    QList<FileOps::Existing> script;  // a plain Existing converts: no name
    QList<FileOps::Existing> merge;
    QStringList targets;
    QStringList told;
};

// A window for the runner, a source and a destination folder.
struct Fixture {
    QTemporaryDir root;
    QWidget window;
    ScriptedDialogs dialogs;
    OperationRunner runner{dialogs, &window};

    QString source() const { return root.path() + "/src"; }
    QString target() const { return root.path() + "/dst"; }
    Fixture()
    {
        makeFolder(source());
        makeFolder(target());
    }
    // `count` files in the source folder, and in the destination if `there`.
    void files(int count, bool there)
    {
        for (int i = 0; i < count; ++i) {
            writeFile(source() + QString("/f%1.txt").arg(i, 3, 10, QLatin1Char('0')), "new");
            if (there) {
                writeFile(target() + QString("/f%1.txt").arg(i, 3, 10, QLatin1Char('0')), "old");
            }
        }
    }
    // The paths of the first `count` files in the source folder.
    QStringList paths(int count) const
    {
        QStringList result;
        for (int i = 0; i < count; ++i) {
            result.append(source() + QString("/f%1.txt").arg(i, 3, 10, QLatin1Char('0')));
        }
        return result;
    }
};

// A sparse file, so that copying it takes real work without taking real
// space. It goes away with the fixture's temporary folder. How fast a sparse
// copy runs varies several-fold between runs on this machine (measured from
// 150 ms for 256 MiB to over 15 s for 3 GiB), so the slots that press the
// window's buttons under an open job open the window through the hold of
// SPEC-OPS-001 (which shows it at once) instead of waiting out the show
// delay, and only the one slot that tests the delay itself asks for a big
// file.
void bigFile(const QString &folder, const QString &name, qint64 mib = 256)
{
    QFile file(folder + "/" + name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.resize(mib * 1024 * 1024));
}

// Holds the running job so that the window comes up at once (a held job is
// shown its window without the show delay), then lets the job go on. What
// comes back is a window open over a copy that still has all of its work
// ahead of it, whatever the machine's speed. Null if the window never came.
OperationsWindow *runUnderTheWindow(Fixture &f)
{
    f.runner.pause();
    OperationsWindow *window = nullptr;
    const bool opened = QTest::qWaitFor(
            [&]() -> bool {
                window = f.window.findChild<OperationsWindow *>();
                return window != nullptr;
            },
            5000);
    f.runner.resume();
    return opened ? window : nullptr;
}

// The first button under `parent` whose text is exactly `text`.
QPushButton *buttonWithText(const QWidget &parent, const char *text)
{
    const auto buttons = parent.findChildren<QPushButton *>();
    for (QPushButton *button : buttons) {
        if (button->text() == QLatin1String(text)) {
            return button;
        }
    }
    return nullptr;
}

// The rows of the waiting jobs, oldest first.
QList<QWidget *> waitingRows(const OperationsWindow &window)
{
    return window.findChildren<QWidget *>(QStringLiteral("waitingRow"));
}

// Whether a text carries a digit (an estimate or a number shown as such).
bool hasDigits(const QString &text)
{
    return text.contains(QRegularExpression("[0-9]"));
}

}  // namespace

class TestOperationsWindow : public QObject {
    Q_OBJECT

private slots:
    // ---- SPEC-OPS-002: the operations window ----
    void theWindowOpensItselfForALongJob();
    void theWindowDoesNotShowForSmallWorkAndNothingIsLeftOpen();
    void closingTheWindowKeepsTheWorkGoing();
    void theWindowClosesWhenTheLastJobEnds();
    void thePauseControlsOfOps001LiveInTheWindow();
    void cancellingAQueuedJobEndsWithoutRunning();
    void theEstimateLineRefreshesAtMostTwiceASecond();
    void theEstimateStaysOutWhenItCannotBeMade();
    void aTrashJobIsListedWithoutABar();
};

// A long job opens the window by itself once the show delay has passed: one
// non-modal window, the running row on top with the job's title, the file's
// name and a bar that moves, while the rest of the interface keeps answering.
void TestOperationsWindow::theWindowOpensItselfForALongJob()
{
    Fixture f;
    // The one slot that waits for the show delay itself: the copy has to run
    // past 400 ms and keep running while the bar is read twice.
    bigFile(f.source(), "big.bin", 2048);
    int done = 0;
    QString error = QStringLiteral("not done");
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &why) {
        ++done;
        error = why;
    });

    // The window comes up on its own, and the GUI thread stays free.
    int beats = 0;
    QTimer heartbeat;
    connect(&heartbeat, &QTimer::timeout, [&] { ++beats; });
    heartbeat.start(5);
    OperationsWindow *window = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT((window = f.window.findChild<OperationsWindow *>()) != nullptr, 5000);
    heartbeat.stop();
    QVERIFY2(beats > 10, "the fixture window did not answer while the window was open");

    // Exactly one window, and it blocks nobody: the panes stay usable.
    QCOMPARE(f.window.findChildren<OperationsWindow *>().size(), 1);
    QCOMPARE(window->windowModality(), Qt::NonModal);

    // The running row: the job's title and the file's name.
    QCOMPARE(window->findChild<QLabel *>("titleLabel")->text(), QLatin1String("Copying"));
    QTRY_VERIFY_WITH_TIMEOUT(
            window->findChild<QLabel *>("fileLabel")->text() == QLatin1String("big.bin"), 2000);

    // The bar is there and moves while the job runs.
    QProgressBar *bar = window->findChild<QProgressBar *>();
    QVERIFY(bar);
    QTRY_VERIFY_WITH_TIMEOUT(bar->isVisible(), 2000);
    const int valueWas = bar->value();
    QTRY_VERIFY_WITH_TIMEOUT(bar->value() > valueWas, 5000);

    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 30000);
    QCOMPARE(error, QString());
}

// Small work never opens the window, and nothing is left open after it.
void TestOperationsWindow::theWindowDoesNotShowForSmallWorkAndNothingIsLeftOpen()
{
    Fixture f;
    f.files(3, false);
    QSignalSpy finished(&f.runner, &OperationRunner::finished);
    int done = 0;
    f.runner.copy(f.paths(3), f.target(), [&](const QString &) { ++done; });

    // Longer than the 400 ms show delay plus slack: no window ever comes.
    QTest::qWait(600);
    QVERIFY(f.window.findChild<OperationsWindow *>() == nullptr);

    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QCOMPARE(finished.count(), 1);
    QVERIFY(f.dialogs.told.isEmpty());
    QVERIFY(f.window.findChild<OperationsWindow *>() == nullptr);
}

// Closing the window (as the close button and Esc do) leaves the work going:
// the bar grows while it is hidden, the menu item's call shows it again, and
// the job ends as it would have with the window open.
void TestOperationsWindow::closingTheWindowKeepsTheWorkGoing()
{
    Fixture f;
    // The reads after the close wait 200 ms of real copying; the job has to
    // outlast them even on a fast disk (a 2 GiB copy once finished inside
    // the wait, and the read raced the job's own teardown).
    bigFile(f.source(), "big.bin", 3072);
    int done = 0;
    QString error = QStringLiteral("not done");
    QSignalSpy finished(&f.runner, &OperationRunner::finished);
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &why) {
        ++done;
        error = why;
    });

    OperationsWindow *window = runUnderTheWindow(f);
    QVERIFY(window);
    QProgressBar *bar = window->findChild<QProgressBar *>();
    QVERIFY(bar);
    QTRY_VERIFY_WITH_TIMEOUT(bar->isVisible(), 2000);

    const int valueBefore = bar->value();
    window->close();
    QVERIFY(!window->isVisible());
    QTest::qWait(200);
    // The job is over only after all of it is copied; if the window is gone
    // here, the job ended early and this test says so instead of reading a
    // widget that was deleted.
    OperationsWindow *again = f.window.findChild<OperationsWindow *>();
    QVERIFY2(again == window, "the window was destroyed while the job should still run");
    QVERIFY(again->findChild<QProgressBar *>()->value() > valueBefore);  // the work went on while hidden

    // Shown again: the same window, with the running row in it.
    f.runner.showOperationsWindow();
    QVERIFY(window->isVisible());
    QCOMPARE(f.window.findChildren<OperationsWindow *>().size(), 1);
    QVERIFY(window->findChild<QWidget *>("runningRow"));
    QVERIFY(!window->findChild<QLabel *>("fileLabel")->text().isEmpty());

    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 30000);
    QCOMPARE(error, QString());
    QCOMPARE(finished.count(), 1);
    QVERIFY(!f.runner.isBusy());
}

// When the last job of the queue ends, the window closes by itself: nobody's
// hand is on it, and the end is reported as it is with the window open.
void TestOperationsWindow::theWindowClosesWhenTheLastJobEnds()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    int done = 0;
    QString error = QStringLiteral("not done");
    QSignalSpy finished(&f.runner, &OperationRunner::finished);
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &why) {
        ++done;
        error = why;
    });

    OperationsWindow *window = runUnderTheWindow(f);
    QVERIFY(window);
    QVERIFY(window->isVisible());

    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 30000);
    QCOMPARE(error, QString());
    QCOMPARE(finished.count(), 1);
    // Gone by itself, with nothing left over.
    QTRY_VERIFY_WITH_TIMEOUT(f.window.findChild<OperationsWindow *>() == nullptr, 15000);
    QVERIFY(!f.runner.isBusy());
}

// The pause controls of SPEC-OPS-001 live in the window and act as that SPEC
// says: Pause and Pause all hold, the texts follow, the bar freezes and the
// estimate line is out while held, the rows have their own buttons, Resume
// lets the running job end while the next starts held, and Resume all frees
// the queue.
void TestOperationsWindow::thePauseControlsOfOps001LiveInTheWindow()
{
    Fixture f;
    // The presses and the freeze reads take about half a second of running
    // job; the first copy has to outlast them.
    bigFile(f.source(), "one.bin", 3072);
    bigFile(f.source(), "two.bin");
    bigFile(f.source(), "three.bin");
    int done = 0;
    f.runner.copy({f.source() + "/one.bin"}, f.target(), [&](const QString &) { ++done; });
    f.runner.copy({f.source() + "/two.bin"}, f.target(), [&](const QString &) { ++done; });
    f.runner.copy({f.source() + "/three.bin"}, f.target(), [&](const QString &) { ++done; });

    OperationsWindow *window = runUnderTheWindow(f);
    QVERIFY(window);
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*window, "Pause") != nullptr, 5000);

    buttonWithText(*window, "Pause")->click();
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    QPushButton *pauseAll = buttonWithText(*window, "Pause all");
    QVERIFY(pauseAll);
    pauseAll->click();
    QVERIFY(f.runner.isHoldAll());
    // The texts follow the presses, though no report may come while held.
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*window, "Resume") != nullptr, 2000);
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*window, "Resume all") != nullptr, 2000);

    // Held: the bar freezes and the estimate line is out.
    QProgressBar *bar = window->findChild<QProgressBar *>();
    QVERIFY(bar);
    // The updates posted before the pause may still be in the queue; they
    // settle before the freeze is judged.
    QTest::qWait(250);
    const int barWas = bar->value();
    QTest::qWait(200);
    QCOMPARE(bar->value(), barWas);
    QVERIFY(!hasDigits(window->findChild<QLabel *>("estimateLabel")->text()));

    // The running row has Stop and no Cancel; each waiting row has Cancel and
    // neither Stop nor Pause.
    QWidget *runningRow = window->findChild<QWidget *>("runningRow");
    QVERIFY(runningRow);
    QVERIFY(buttonWithText(*runningRow, "Stop"));
    QVERIFY(!buttonWithText(*runningRow, "Cancel"));
    const QList<QWidget *> rows = waitingRows(*window);
    QCOMPARE(rows.size(), 2);
    for (QWidget *row : rows) {
        QVERIFY(buttonWithText(*row, "Cancel"));
        QVERIFY(!buttonWithText(*row, "Stop"));
        QVERIFY(!buttonWithText(*row, "Pause"));
        QVERIFY(!buttonWithText(*row, "Pause all"));
    }

    // Resume: this job ends, and the next one starts held.
    buttonWithText(*window, "Resume")->click();
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 30000);
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    QVERIFY(f.runner.isHoldAll());
    QTest::qWait(300);
    QCOMPARE(done, 1);

    // Resume all: every job runs to its end, and both flags are off.
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*window, "Resume all") != nullptr, 2000);
    buttonWithText(*window, "Resume all")->click();
    QVERIFY(!f.runner.isHoldAll());
    QVERIFY(!f.runner.isPaused());
    QTRY_COMPARE_WITH_TIMEOUT(done, 3, 30000);
    QVERIFY(!f.runner.isHoldAll());
    QVERIFY(!f.runner.isPaused());
    QVERIFY(!f.runner.isBusy());
}

// A queued job whose Cancel is chosen never runs: its end is reported like a
// stopped job's (empty error, one finished), nothing of it is done, and the
// running job and the other waiting jobs go on as they were.
void TestOperationsWindow::cancellingAQueuedJobEndsWithoutRunning()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    writeFile(f.source() + "/a.txt", "a");
    writeFile(f.source() + "/b.txt", "b");
    QSignalSpy finished(&f.runner, &OperationRunner::finished);
    int doneBig = 0;
    int doneA = 0;
    int doneB = 0;
    QString errorBig = QStringLiteral("not done");
    QString errorA = QStringLiteral("not done");
    f.runner.copy({f.source() + "/big.bin"}, f.target(),
                  [&](const QString &why) {
                      ++doneBig;
                      errorBig = why;
                  });
    f.runner.copy({f.source() + "/a.txt"}, f.target(), [&](const QString &why) {
        ++doneA;
        errorA = why;
    });
    f.runner.copy({f.source() + "/b.txt"}, f.target(), [&](const QString &) { ++doneB; });

    OperationsWindow *window = runUnderTheWindow(f);
    QVERIFY(window);
    QTRY_COMPARE_WITH_TIMEOUT(waitingRows(*window).size(), 2, 15000);

    // The Cancel of the first waiting row is pressed.
    const QList<OperationRunner::WaitingJob> waiting = f.runner.waitingJobs();
    QCOMPARE(waiting.size(), 2);
    QPushButton *cancel = buttonWithText(*waitingRows(*window).constFirst(), "Cancel");
    QVERIFY(cancel);
    cancel->click();

    // Dropped, not failed and not run: its end is told, nothing of it is done.
    QTRY_COMPARE_WITH_TIMEOUT(doneA, 1, 15000);
    QCOMPARE(errorA, QString());
    QCOMPARE(doneBig, 0);  // the running job still runs
    QCOMPARE(finished.count(), 1);
    QVERIFY(!QFileInfo::exists(f.target() + "/a.txt"));

    // The other waiting row is still listed, and everything runs to its end.
    QCOMPARE(waitingRows(*window).size(), 1);
    QCOMPARE(f.runner.waitingJobs().size(), 1);
    QTRY_COMPARE_WITH_TIMEOUT(doneBig, 1, 30000);
    QTRY_COMPARE_WITH_TIMEOUT(doneB, 1, 30000);
    QCOMPARE(errorBig, QString());

    // Every job ended exactly once, the dropped one included.
    QCOMPARE(finished.count(), 3);
    QVERIFY(!f.runner.isBusy());
}

// While the running job reports bytes, the estimate line carries a speed and
// a time left, and the line is recomputed at most twice a second. The
// window's update entry is driven directly, so no test waits on a real copy.
void TestOperationsWindow::theEstimateLineRefreshesAtMostTwiceASecond()
{
    OperationsWindow window;
    window.jobStarted(QStringLiteral("Copying"), false, false);
    QLabel *estimate = window.findChild<QLabel *>(QStringLiteral("estimateLabel"));
    QVERIFY(estimate);
    QVERIFY(!hasDigits(estimate->text()));  // nothing before the job has run

    // Reports with rising bytes every 50 ms for 1.1 s, the pace of the 1 MiB
    // chunks a big file reports in.
    const qint64 total = qint64(256) * 1024 * 1024;
    const qint64 step = total / 22;
    QStringList texts;
    for (int i = 1; i <= 22; ++i) {
        QTest::qWait(50);
        window.jobUpdate(i * step, total + 1, i * step, total, QStringLiteral("big.bin"), false,
                         false);
        texts.append(estimate->text());
    }

    QVERIFY2(hasDigits(texts.last()), "no speed and time left after a second of reports");
    QVERIFY2(!hasDigits(texts.first()), "an estimate before the reports gathered");
    // The first text, then at most two recomputes, one per 500 ms gate.
    const QSet<QString> distinct(texts.cbegin(), texts.cend());
    QVERIFY2(distinct.size() <= 3,
             QString::fromUtf8("%1 distinct texts over the burst: (%2)")
                     .arg(distinct.size())
                     .arg(QStringList(distinct.cbegin(), distinct.cend()).join(QStringLiteral(" | ")))
                     .toUtf8().constData());
}

// The estimate stays out when it cannot be made: reports closer together than
// a second, a held job, and a job with no bytes all leave the line empty
// rather than show a number; fresh reports spread over a second bring it back.
void TestOperationsWindow::theEstimateStaysOutWhenItCannotBeMade()
{
    OperationsWindow window;
    QLabel *estimate = window.findChild<QLabel *>(QStringLiteral("estimateLabel"));
    QVERIFY(estimate);
    const qint64 total = qint64(64) * 1024 * 1024;
    const qint64 step = total / 22;

    // (a) Two updates closer together than a second: nothing to estimate from.
    window.jobStarted(QStringLiteral("Copying"), false, false);
    window.jobUpdate(0, total + 1, 0, total, QStringLiteral("big.bin"), false, false);
    QTest::qWait(100);
    window.jobUpdate(step, total + 1, step, total, QStringLiteral("big.bin"), false, false);
    QVERIFY(!hasDigits(estimate->text()));

    // (b) A held job's report says so: the line drops out. It had something to
    // say before, so the drop is real; fresh reports spread over a second
    // bring it back.
    window.jobStarted(QStringLiteral("Copying"), false, false);
    for (int i = 1; i <= 22; ++i) {
        QTest::qWait(50);
        window.jobUpdate(i * step, total + 1, i * step, total, QStringLiteral("big.bin"), false,
                         false);
    }
    QVERIFY2(hasDigits(estimate->text()), "no estimate after a second of reports");
    window.jobUpdate(step, total + 1, step, total, QStringLiteral("big.bin"), true, false);
    QVERIFY(!hasDigits(estimate->text()));
    for (int i = 1; i <= 22; ++i) {
        QTest::qWait(50);
        window.jobUpdate(i * step, total + 1, i * step, total, QStringLiteral("big.bin"), false,
                         false);
    }
    QVERIFY2(hasDigits(estimate->text()), "the estimate did not come back after the hold");

    // (c) A job with no bytes at all: however long it reports, no estimate.
    window.jobStarted(QStringLiteral("Copying"), false, false);
    for (int i = 1; i <= 6; ++i) {
        QTest::qWait(200);
        window.jobUpdate(i, 7, 0, 0, QStringLiteral("f1.txt"), false, false);
    }
    QVERIFY(!hasDigits(estimate->text()));
}

// A job that reports no progress (a move to the Trash) is listed as a row
// without a bar, and no estimate is invented for it. Puts test files into the
// real Trash, so it only runs where that is welcome.
void TestOperationsWindow::aTrashJobIsListedWithoutABar()
{
    if (qEnvironmentVariableIntValue("RC_TEST_TRASH") != 1) {
        QSKIP("set RC_TEST_TRASH=1 to put test files into the real Trash");
    }
    Fixture f;
    bigFile(f.source(), "big.bin");
    f.files(2, false);
    int doneCopy = 0;
    int doneTrash = 0;
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &) { ++doneCopy; });
    f.runner.trash(f.paths(2), [&](const QString &) { ++doneTrash; });

    OperationsWindow *window = runUnderTheWindow(f);
    QVERIFY(window);

    // While the copy runs, the trash job waits as a row of its own.
    QTRY_COMPARE_WITH_TIMEOUT(waitingRows(*window).size(), 1, 15000);
    const quint64 trashId = f.runner.waitingJobs().constFirst().id;

    // When the trash job starts, its row carries the title, no bar and no
    // estimate. jobStarted is emitted from the same call that feeds the row,
    // so what the slot captures is what is listed, not a race.
    bool seen = false;
    QString title;
    bool barShown = true;
    bool estimateShown = true;
    QObject::connect(&f.runner, &OperationRunner::jobStarted, &f.runner, [&](quint64 id) {
        if (id != trashId) {
            return;
        }
        seen = true;
        title = window->findChild<QLabel *>(QStringLiteral("titleLabel"))->text();
        barShown = window->findChild<QProgressBar *>()->isVisible();
        estimateShown = hasDigits(
                window->findChild<QLabel *>(QStringLiteral("estimateLabel"))->text());
    });

    QTRY_COMPARE_WITH_TIMEOUT(doneCopy, 1, 30000);
    QTRY_VERIFY_WITH_TIMEOUT(seen, 30000);
    QCOMPARE(title, QLatin1String("Moving to the Trash"));
    QVERIFY2(!barShown, "the trash job's row was given a bar");
    QVERIFY2(!estimateShown, "the trash job's row was given an estimate");

    // The row is gone when the job ends; with the last job, so is the window.
    QTRY_COMPARE_WITH_TIMEOUT(doneTrash, 1, 30000);
    QTRY_VERIFY_WITH_TIMEOUT(f.window.findChild<OperationsWindow *>() == nullptr, 15000);
    // The files are in the Trash: gone from the source folder, no error told.
    QVERIFY(f.dialogs.told.isEmpty());
    QVERIFY(!QFileInfo::exists(f.source() + "/f000.txt"));
    QVERIFY(!QFileInfo::exists(f.source() + "/f001.txt"));
}

QTEST_MAIN(TestOperationsWindow)
#include "operationswindow.moc"
