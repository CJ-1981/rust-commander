#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QSignalSpy>
#include <QTest>
#include <QThread>
#include <QTimer>
#include <QWidget>

#include <functional>
#include <optional>

#include "app/Dialogs.h"
#include "helpers.h"
#include "ops/OperationRunner.h"
#include "ops/Archives.h"
#include "ops/OperationsWindow.h"
#include "ops/UndoJournal.h"

namespace {

// Answers from a script, and remembers what it was asked.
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
        ++asked;
        askedOn = QThread::currentThread();
        targets.append(target);
        if (whenAsked) {
            whenAsked();
        }
        return script.isEmpty() ? FileOps::Existing::Cancel : script.takeFirst();
    }
    FileOps::Existing askMerge(const QString &folder) override
    {
        mergeAskedOn = QThread::currentThread();
        mergeTargets.append(folder);
        return merge.isEmpty() ? FileOps::Existing::Cancel : merge.takeFirst();
    }

    QList<FileOps::Answer> script;  // a plain Existing converts: no name
    QList<FileOps::Existing> merge;
    QStringList targets;
    QStringList mergeTargets;
    QStringList told;
    std::function<void()> whenAsked;
    QThread *askedOn = nullptr;
    QThread *mergeAskedOn = nullptr;
    int asked = 0;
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
    QString read(const QString &name) const
    {
        QFile file(target() + "/" + name);
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString("<none>");
    }
};

// A sparse file of 256 MiB, so that copying it lasts a moment and can be
// paused in the middle. It goes away with the fixture's temporary folder.
// How fast a sparse copy runs varies several-fold between runs on this
// machine, so the slot adapted for the operations window asks for 512 MiB:
// the checks it makes after a Resume need the copy to still be running.
void bigFile(const QString &folder, const QString &name, qint64 mib = 256)
{
    QFile file(folder + "/" + name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.resize(mib * 1024 * 1024));
}

// Waits until the worker has arrived in the hold: the operations window is up
// and its file line says "Paused". Null if it never got there.
OperationsWindow *waitPaused(QWidget *parent)
{
    OperationsWindow *window = nullptr;
    const bool arrived = QTest::qWaitFor(
            [&]() -> bool {
                window = parent->findChild<OperationsWindow *>();
                QLabel *file = window ? window->findChild<QLabel *>(QStringLiteral("fileLabel"))
                                      : nullptr;
                return file && file->text().startsWith("Paused");
            },
            5000);
    return arrived ? window : nullptr;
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

}  // namespace

class TestOperationRunner : public QObject {
    Q_OBJECT

private slots:
    void runsTheWorkElsewhere();
    void asksAboutExistingTargetsOnTheGuiThread();
    void stoppingKeepsWhatIsDone();
    void cancellingInTheQuestionStopsTheRest();
    void queuesWhatComesInWhileBusy();
    void reportsFailuresAndGoesOn();

    // ---- added by the reviewer ----
    void reviewAMoveAskedForTwiceDestroysAFile();
    void reviewGoesAwayWhileAQuestionIsWaiting();
    void reviewGoesAwayWhileBusy();

    // ---- SPEC-CLASH-001 ----
    void aRenameAnswerCarriesTheNameAcrossTheThread();
    void theFolderQuestionIsAskedOnTheGuiThread();

    // ---- SPEC-OPS-001: pause and resume ----
    void pauseHoldsAJobUntilItIsResumed();
    void theWindowShowsAtOnceAndTheButtonsFollow();
    void stopWhileHeldEndsTheJobAsBefore();
    void resumeUnderPauseAllReleasesTheRunningJobOnly();
    void aJobWithoutProgressIsNotHeld();
    void pauseAllEndsWithTheQueue();
    void theGuiStaysFreeWhileAJobIsHeld();
    void goingAwayWhileHeldDoesNotHang();
    void aPauseAskedDuringTheOverwriteQuestionTakesEffectAfterIt();

    // ---- SPEC-OPS-002: the operations window ----
    void goingAwayWithTheWindowOpenDoesNotHang();
    void enqueueingFromDoneHandsTheRowOverFirst();

    // ---- SPEC-UNDO-001: the step a composed job pushes ----
    void aStepStopsWhereAComposedJobStops();

    // ---- SPEC-ARCH-001: compress and extract jobs ----
    void aCompressJobRunsThroughTheQueueAndCanBeStopped();
    void anExtractJobStopsAndLeavesNothingBehind();
};

// The user presses F6 (or the Move button) twice before the pane shows that
// the files are gone: the second job finds nothing to move, but targets.
void TestOperationRunner::reviewAMoveAskedForTwiceDestroysAFile()
{
    Fixture f;
    f.files(3, false);
    int done = 0;
    // The first job needs no answer; the second is asked about every file.
    f.dialogs.script = {FileOps::Existing::OverwriteAll};
    f.runner.move(f.paths(3), f.target(), [&](const QString &) { ++done; });
    f.runner.move(f.paths(3), f.target(), [&](const QString &) { ++done; });
    QTRY_COMPARE_WITH_TIMEOUT(done, 2, 15000);
    qInfo() << "asked:" << f.dialogs.asked << "told:" << f.dialogs.told << "| f000.txt in target:"
            << QFileInfo::exists(f.target() + "/f000.txt") << "| in source:"
            << QFileInfo::exists(f.source() + "/f000.txt");
    QVERIFY2(QFileInfo::exists(f.target() + "/f000.txt"), "the file is gone for good");
    QVERIFY2(f.dialogs.asked == 0, "asked about replacing a file whose source is gone");
}

// The window closes while the worker waits for an answer to its question.
void TestOperationRunner::reviewGoesAwayWhileAQuestionIsWaiting()
{
    Fixture f;
    f.files(2, true);
    auto *runner = new OperationRunner(f.dialogs, &f.window);
    int done = 0;
    runner->copy(f.paths(2), f.target(), [&](const QString &) { ++done; });
    // No events are processed: the question stays in the GUI thread's queue.
    QTest::qSleep(300);
    const qint64 started = QDateTime::currentMSecsSinceEpoch();
    delete runner;
    const qint64 taken = QDateTime::currentMSecsSinceEpoch() - started;
    qInfo() << "destructor took" << taken << "ms | asked:" << f.dialogs.asked;
    QVERIFY2(taken < 1000, "the destructor waited on a question nobody will answer");
    QCOMPARE(f.dialogs.asked, 0);  // the question was never put
    // Nothing is left that still refers to the runner.
    QTest::qWait(200);
    QCOMPARE(done, 0);
}

// The window closes in the middle of a long copy.
void TestOperationRunner::reviewGoesAwayWhileBusy()
{
    Fixture f;
    f.files(3000, false);
    auto *runner = new OperationRunner(f.dialogs, &f.window);
    runner->copy(f.paths(3000), f.target());
    QTest::qWait(50);
    const qint64 started = QDateTime::currentMSecsSinceEpoch();
    delete runner;
    const qint64 taken = QDateTime::currentMSecsSinceEpoch() - started;
    int copied = 0;
    const QStringList all = QDir(f.target()).entryList(QDir::Files);
    copied = all.size();
    qInfo() << "destructor took" << taken << "ms | files copied before it stopped:" << copied;
    QVERIFY2(taken < 2000, "the destructor waited for the whole copy");
    QVERIFY(copied < 3000);
    QTest::qWait(200);
}

void TestOperationRunner::runsTheWorkElsewhere()
{
    Fixture f;
    f.files(400, false);
    QSignalSpy finished(&f.runner, &OperationRunner::finished);
    int done = 0;
    QString error = QStringLiteral("not done");
    f.runner.copy(f.paths(400), f.target(),
                  [&](const QString &why) {
                      ++done;
                      error = why;
                  });
    QVERIFY(f.runner.isBusy());

    // The GUI thread stays free while the work is done.
    int beats = 0;
    QTimer heartbeat;
    connect(&heartbeat, &QTimer::timeout, [&] { ++beats; });
    heartbeat.start(5);
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    heartbeat.stop();

    QCOMPARE(error, QString());
    QCOMPARE(finished.count(), 1);
    QVERIFY(!f.runner.isBusy());
    QVERIFY(f.dialogs.told.isEmpty());
    QVERIFY(beats > 0);
    QCOMPARE(f.read("f000.txt"), QString("new"));
    QCOMPARE(f.read("f399.txt"), QString("new"));
}

void TestOperationRunner::asksAboutExistingTargetsOnTheGuiThread()
{
    Fixture f;
    f.files(3, true);
    f.dialogs.script = {FileOps::Existing::Overwrite, FileOps::Existing::SkipAll};
    int done = 0;
    f.runner.copy(f.paths(3), f.target(),
                  [&](const QString &) { ++done; });
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);

    // Asked on the GUI thread, which is this one.
    QCOMPARE(f.dialogs.askedOn, QThread::currentThread());
    // The third is not asked about any more, after "Skip all". The question
    // names the files as the system writes paths there.
    QCOMPARE(f.dialogs.asked, 2);
    QCOMPARE(f.dialogs.asked, 2);
    const QStringList asked = f.dialogs.targets;
    QCOMPARE(asked.size(), 2);
    // The question names the files as the system writes paths there.
    QCOMPARE(QDir::fromNativeSeparators(asked.value(0)), f.target() + "/f000.txt");
    QCOMPARE(QDir::fromNativeSeparators(asked.value(1)), f.target() + "/f001.txt");
    QCOMPARE(f.read("f000.txt"), QString("new"));
    QCOMPARE(f.read("f001.txt"), QString("old"));
    QCOMPARE(f.read("f002.txt"), QString("old"));
}

void TestOperationRunner::stoppingKeepsWhatIsDone()
{
    Fixture f;
    writeFile(f.source() + "/f0.txt", "new");
    writeFile(f.source() + "/f1.txt", "new");
    writeFile(f.source() + "/f2.txt", "new");
    writeFile(f.source() + "/f3.txt", "new");
    writeFile(f.target() + "/f1.txt", "old");

    // Stop is pressed while the question about f1 is being answered, with "replace".
    f.dialogs.whenAsked = [&] { f.runner.cancel(); };
    f.dialogs.script = {FileOps::Existing::Overwrite};
    int done = 0;
    QString error = QStringLiteral("not done");
    QSignalSpy finished(&f.runner, &OperationRunner::finished);
    f.runner.copy({f.source() + "/f0.txt", f.source() + "/f1.txt", f.source() + "/f2.txt",
                   f.source() + "/f3.txt"},
                  f.target(), [&](const QString &why) {
                      ++done;
                      error = why;
                  });
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);

    QCOMPARE(error, QString());  // stopping is not a failure
    QCOMPARE(finished.count(), 1);
    QVERIFY(!f.runner.isBusy());
    QVERIFY(f.dialogs.told.isEmpty());
    // What was done stays done; the rest was left alone.
    QCOMPARE(f.read("f0.txt"), QString("new"));
    QCOMPARE(f.read("f1.txt"), QString("new"));
    QCOMPARE(f.read("f2.txt"), QString("<none>"));
    QCOMPARE(f.read("f3.txt"), QString("<none>"));
    QVERIFY(QFileInfo::exists(f.source() + "/f2.txt"));
}

void TestOperationRunner::cancellingInTheQuestionStopsTheRest()
{
    Fixture f;
    writeFile(f.source() + "/f0.txt", "new");
    writeFile(f.source() + "/f1.txt", "new");
    writeFile(f.source() + "/f2.txt", "new");
    writeFile(f.target() + "/f1.txt", "old");

    // No answer in the script means Cancel.
    int done = 0;
    QString error = QStringLiteral("not done");
    f.runner.copy({f.source() + "/f0.txt", f.source() + "/f1.txt", f.source() + "/f2.txt"},
                  f.target(), [&](const QString &why) {
                      ++done;
                      error = why;
                  });
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);

    QCOMPARE(error, QString());
    QCOMPARE(f.dialogs.asked, 1);
    QCOMPARE(f.read("f0.txt"), QString("new"));
    QCOMPARE(f.read("f1.txt"), QString("old"));
    QCOMPARE(f.read("f2.txt"), QString("<none>"));
    QVERIFY(!f.runner.isBusy());
}

void TestOperationRunner::queuesWhatComesInWhileBusy()
{
    Fixture f;
    writeFile(f.source() + "/a.txt", "a");
    writeFile(f.source() + "/b.txt", "b");
    QStringList order;
    // Three at once: they take turns, in the order they came in.
    f.runner.copy({f.source() + "/a.txt"}, f.target(), [&](const QString &) { order.append("copy a"); });
    f.runner.copy({f.source() + "/b.txt"}, f.target(), [&](const QString &) { order.append("copy b"); });
    f.runner.remove({f.target() + "/b.txt"}, [&](const QString &) { order.append("remove b"); });

    QTRY_COMPARE_WITH_TIMEOUT(order.size(), 3, 15000);
    QCOMPARE(order, QStringList({"copy a", "copy b", "remove b"}));
    QVERIFY(!f.runner.isBusy());
    QVERIFY(QFileInfo::exists(f.target() + "/a.txt"));
    QVERIFY(!QFileInfo::exists(f.target() + "/b.txt"));
    // The removal only started once the copies were over.
    QVERIFY(QFileInfo::exists(f.source() + "/b.txt"));
}

void TestOperationRunner::reportsFailuresAndGoesOn()
{
    Fixture f;
    writeFile(f.source() + "/real.txt", "r");
    QStringList results;
    f.runner.copy({f.source() + "/no-such-file.txt"}, f.target(),
                  [&](const QString &error) { results.append(error); });
    QTRY_COMPARE_WITH_TIMEOUT(results.size(), 1, 15000);
    QVERIFY(!results.first().isEmpty());
    QCOMPARE(f.dialogs.told.size(), 1);
    QVERIFY(f.dialogs.told.first().startsWith("Copying: "));
    QVERIFY(!f.runner.isBusy());

    // The runner is free again.
    f.runner.copy({f.source() + "/real.txt"}, f.target(),
                  [&](const QString &error) { results.append(error); });
    QTRY_COMPARE_WITH_TIMEOUT(results.size(), 2, 15000);
    QCOMPARE(results.last(), QString());
    QCOMPARE(f.read("real.txt"), QString("r"));
    QCOMPARE(f.dialogs.told.size(), 1);
}

// A Rename answer carries its name across the hand-off with its choice: the
// worker gets both, and the question was asked on the GUI thread.
void TestOperationRunner::aRenameAnswerCarriesTheNameAcrossTheThread()
{
    Fixture f;
    writeFile(f.source() + "/report.txt", "new");
    writeFile(f.target() + "/report.txt", "old");
    f.dialogs.script = {FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("kept.txt")}};
    int done = 0;
    QString error = QStringLiteral("not done");
    f.runner.copy({f.source() + "/report.txt"}, f.target(), [&](const QString &why) {
        ++done;
        error = why;
    });
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);

    QCOMPARE(error, QString());
    QCOMPARE(f.dialogs.askedOn, QThread::currentThread());
    QCOMPARE(f.read("report.txt"), QString("old"));
    QCOMPARE(f.read("kept.txt"), QString("new"));
}

// The folder question crosses the same hand-off: asked on the GUI thread,
// and its answer drives the job.
void TestOperationRunner::theFolderQuestionIsAskedOnTheGuiThread()
{
    Fixture f;
    makeFolder(f.source() + "/one");
    makeFolder(f.target() + "/one");
    writeFile(f.source() + "/one/a.txt", "a");
    writeFile(f.target() + "/one/b.txt", "b");
    f.dialogs.merge = {FileOps::Existing::Merge};
    int done = 0;
    QString error = QStringLiteral("not done");
    f.runner.copy({f.source() + "/one"}, f.target(), [&](const QString &why) {
        ++done;
        error = why;
    });
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);

    QCOMPARE(error, QString());
    QCOMPARE(f.dialogs.mergeAskedOn, QThread::currentThread());
    QCOMPARE(f.dialogs.mergeTargets.size(), 1);
    QCOMPARE(f.read("one/a.txt"), QString("a"));  // Merge drove the job
    QCOMPARE(f.read("one/b.txt"), QString("b"));  // nothing was in the way inside
}

// ---- SPEC-OPS-001: pause and resume ----

// Pause is pressed while a long copy runs: the job holds with what is done
// kept, and goes on where it was held when Resume is pressed.
void TestOperationRunner::pauseHoldsAJobUntilItIsResumed()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    int done = 0;
    QString error = QStringLiteral("not done");
    f.runner.copy({f.source() + "/big.bin"}, f.target(),
                  [&](const QString &why) {
                      ++done;
                      error = why;
                  });
    f.runner.pause();
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    // Held: nothing more is done.
    QTest::qWait(300);
    QCOMPARE(done, 0);

    f.runner.resume();
    QVERIFY(!f.runner.isPaused());
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QCOMPARE(error, QString());  // a hold is not a failure
    QCOMPARE(QFileInfo(f.target() + "/big.bin").size(),
             QFileInfo(f.source() + "/big.bin").size());
    QVERIFY(!f.runner.isBusy());
}

// While held the window shows at once, says "Paused", and the buttons read
// Resume and Pause all; released, they read Pause and Pause all again.
// Adapted for SPEC-OPS-002 (plan H-2): the per-job progress dialog became the
// operations window, and the same claims are read from its file line, bar and
// buttons.
void TestOperationRunner::theWindowShowsAtOnceAndTheButtonsFollow()
{
    Fixture f;
    bigFile(f.source(), "big.bin", 512);  // outlasts the checks after the Resume
    int done = 0;
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &) { ++done; });
    f.runner.pause();
    // No 400 ms delay: the window is up while the job is being held.
    OperationsWindow *window = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT((window = f.window.findChild<OperationsWindow *>()) != nullptr, 400);
    QLabel *file = window->findChild<QLabel *>(QStringLiteral("fileLabel"));
    QVERIFY(file);
    QTRY_VERIFY_WITH_TIMEOUT(file->text().startsWith("Paused"), 2000);
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*window, "Resume") != nullptr, 2000);
    QVERIFY(buttonWithText(*window, "Pause all"));

    // Held: the bar keeps its value.
    QProgressBar *bar = window->findChild<QProgressBar *>();
    QVERIFY(bar);
    const int barWas = bar->value();
    QTest::qWait(200);
    QCOMPARE(bar->value(), barWas);
    QVERIFY(file->text().startsWith("Paused"));

    f.runner.resume();
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*window, "Pause") != nullptr, 2000);
    QVERIFY(buttonWithText(*window, "Pause all"));
    QVERIFY(window->isVisible());  // the window stayed open

    f.runner.pauseAll();
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*window, "Resume all") != nullptr, 2000);
    QVERIFY(buttonWithText(*window, "Resume"));

    f.runner.resumeAll();
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QVERIFY(!f.runner.isBusy());
}

// Stop pressed while held (Esc and the close button now only hide the
// operations window; only Stop stops): the job stops as always, and what was
// copied so far of the current file is removed.
void TestOperationRunner::stopWhileHeldEndsTheJobAsBefore()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    int done = 0;
    QString error = QStringLiteral("not done");
    QSignalSpy finished(&f.runner, &OperationRunner::finished);
    f.runner.copy({f.source() + "/big.bin"}, f.target(),
                  [&](const QString &why) {
                      ++done;
                      error = why;
                  });
    f.runner.pause();
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    QVERIFY(waitPaused(&f.window));  // the worker is in the hold

    f.runner.cancel();  // what the window's Stop button does
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QCOMPARE(error, QString());  // stopping is not a failure
    QCOMPARE(finished.count(), 1);
    QVERIFY(!f.runner.isBusy());
    QVERIFY(!QFileInfo::exists(f.target() + "/big.bin"));
}

// Pause all holds the running job and starts every job that follows held;
// Resume lets only the running one finish, Resume all releases the queue.
void TestOperationRunner::resumeUnderPauseAllReleasesTheRunningJobOnly()
{
    Fixture f;
    bigFile(f.source(), "one.bin");
    bigFile(f.source(), "two.bin");
    int done = 0;
    f.runner.copy({f.source() + "/one.bin"}, f.target(), [&](const QString &) { ++done; });
    f.runner.copy({f.source() + "/two.bin"}, f.target(), [&](const QString &) { ++done; });
    f.runner.pauseAll();
    QVERIFY(f.runner.isHoldAll());
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    QVERIFY(waitPaused(&f.window));  // the first job is in the hold

    f.runner.resume();  // the running job only
    QVERIFY(!f.runner.isPaused());
    QVERIFY(f.runner.isHoldAll());
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);

    // The second job started held.
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    QVERIFY(f.runner.isHoldAll());
    QTest::qWait(300);
    QCOMPARE(done, 1);

    f.runner.resumeAll();
    QVERIFY(!f.runner.isHoldAll());
    QVERIFY(!f.runner.isPaused());
    QTRY_COMPARE_WITH_TIMEOUT(done, 2, 15000);
    QVERIFY(!f.runner.isBusy());
}

// A job that reports nothing (files to the Trash) cannot be held: it ends as
// usual, and a Pause all that is on stays on for the jobs that follow. This
// puts test files into the real Trash, so it only runs where that is welcome.
void TestOperationRunner::aJobWithoutProgressIsNotHeld()
{
    if (qEnvironmentVariableIntValue("RC_TEST_TRASH") != 1) {
        QSKIP("set RC_TEST_TRASH=1 to put test files into the real Trash");
    }
    Fixture f;
    f.files(2, false);
    bigFile(f.source(), "big.bin");
    int done = 0;
    f.runner.trash(f.paths(2), [&](const QString &) { ++done; });
    f.runner.pauseAll();  // while the trash job runs
    QVERIFY(f.runner.isHoldAll());
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &) { ++done; });

    // The trash job cannot report, so it is never held: it ends as usual.
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    // The copy that follows started held.
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    QVERIFY(f.runner.isHoldAll());
    QTest::qWait(300);
    QCOMPARE(done, 1);

    f.runner.resumeAll();
    QTRY_COMPARE_WITH_TIMEOUT(done, 2, 15000);
    QVERIFY(!f.runner.isHoldAll());
    QVERIFY(!f.runner.isPaused());
}

// Pause all ends with the queue: the last job of the queue is stopped while
// held, and a job queued afterwards runs unheld.
void TestOperationRunner::pauseAllEndsWithTheQueue()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    int done = 0;
    QString error = QStringLiteral("not done");
    f.runner.copy({f.source() + "/big.bin"}, f.target(),
                  [&](const QString &why) {
                      ++done;
                      error = why;
                  });
    f.runner.pauseAll();
    QVERIFY(f.runner.isHoldAll());
    QVERIFY(waitPaused(&f.window));  // the job is in the hold

    f.runner.cancel();  // the one job is stopped while held
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QCOMPARE(error, QString());
    // The queue is over: Pause all is cleared with it.
    QVERIFY(!f.runner.isHoldAll());
    QVERIFY(!f.runner.isPaused());

    // A job queued now runs unheld.
    int done2 = 0;
    writeFile(f.source() + "/small.txt", "small");
    f.runner.copy({f.source() + "/small.txt"}, f.target(), [&](const QString &) { ++done2; });
    QVERIFY(!f.runner.isPaused());
    QTRY_COMPARE_WITH_TIMEOUT(done2, 1, 15000);
    QCOMPARE(f.read("small.txt"), QString("small"));
}

// While the worker waits in the hold, the GUI thread keeps running.
void TestOperationRunner::theGuiStaysFreeWhileAJobIsHeld()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    int done = 0;
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &) { ++done; });
    f.runner.pause();
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    QVERIFY(waitPaused(&f.window));  // the worker is in the hold

    int beats = 0;
    QTimer heartbeat;
    connect(&heartbeat, &QTimer::timeout, [&] { ++beats; });
    heartbeat.start(5);
    QTest::qWait(300);
    heartbeat.stop();
    QVERIFY2(beats > 10, "the GUI thread did not keep running while the job was held");

    f.runner.resume();
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QVERIFY(!f.runner.isPaused());
}

// The runner goes away while a job is held: the destructor ends the job
// instead of waiting for a Resume nobody will press.
void TestOperationRunner::goingAwayWhileHeldDoesNotHang()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    auto *runner = new OperationRunner(f.dialogs, &f.window);
    int done = 0;
    runner->copy({f.source() + "/big.bin"}, f.target(), [&](const QString &) { ++done; });
    runner->pause();
    QTRY_COMPARE_WITH_TIMEOUT(runner->isPaused(), true, 2000);
    QVERIFY(waitPaused(&f.window));  // the worker is in the hold

    const qint64 started = QDateTime::currentMSecsSinceEpoch();
    delete runner;
    const qint64 taken = QDateTime::currentMSecsSinceEpoch() - started;
    qInfo() << "destructor took" << taken << "ms while the job was held";
    QVERIFY2(taken < 5000, "the destructor waited on a held job");
    QTest::qWait(200);
    QCOMPARE(done, 0);  // the runner is gone: the Done callback never came
}

// Pause asked while the overwrite question is up takes effect after the
// answer: the job then holds at its next report.
void TestOperationRunner::aPauseAskedDuringTheOverwriteQuestionTakesEffectAfterIt()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    writeFile(f.target() + "/big.bin", "old");
    f.dialogs.whenAsked = [&] { f.runner.pause(); };
    f.dialogs.script = {FileOps::Existing::Overwrite};
    int done = 0;
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &) { ++done; });

    // The question is up, and the hook has asked for a pause.
    QTRY_COMPARE_WITH_TIMEOUT(f.dialogs.asked, 1, 15000);
    QTRY_COMPARE_WITH_TIMEOUT(f.runner.isPaused(), true, 2000);
    // Held after the answer: nothing is copied yet.
    QTest::qWait(300);
    QCOMPARE(done, 0);

    f.runner.resume();
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QCOMPARE(f.dialogs.asked, 1);
}

// ---- SPEC-OPS-002: the operations window ----

// The runner goes away while its window is open: deleting it must not hang,
// and nothing of the window is left over the parent.
void TestOperationRunner::goingAwayWithTheWindowOpenDoesNotHang()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    auto *runner = new OperationRunner(f.dialogs, &f.window);
    int done = 0;
    runner->copy({f.source() + "/big.bin"}, f.target(), [&](const QString &) { ++done; });
    // The window comes up at once over the held job, which then goes on.
    runner->pause();
    QTRY_VERIFY_WITH_TIMEOUT(f.window.findChild<OperationsWindow *>() != nullptr, 5000);
    runner->resume();

    const qint64 started = QDateTime::currentMSecsSinceEpoch();
    delete runner;
    const qint64 taken = QDateTime::currentMSecsSinceEpoch() - started;
    qInfo() << "destructor took" << taken << "ms with the window open";
    QVERIFY2(taken < 5000, "the destructor waited on the window or the worker");
    // Once events are pumped, no window is left under the parent.
    QTest::qWait(200);
    QVERIFY2(f.window.findChild<OperationsWindow *>() == nullptr,
             "the operations window outlived the runner");
    QTest::qWait(200);
    QCOMPARE(done, 0);  // the runner is gone: the Done callback never came
}

// A Done callback that queues more work: the finished job's row and window
// are handed over (cleared, then retired) before the callback runs, the way
// the per-job dialog was torn down before its callbacks. What the callback
// enqueues runs to its end, and the window is gone only when the whole
// queue is over.
void TestOperationRunner::enqueueingFromDoneHandsTheRowOverFirst()
{
    Fixture f;
    writeFile(f.source() + "/gone.txt", "gone");  // job 1: a removal, titled "Deleting"
    writeFile(f.source() + "/next.txt", "next");  // job 2: a copy, enqueued by job 1's Done
    const QString rowUnread = QStringLiteral("<unread>");
    QString rowAtDone = rowUnread;
    bool hadWindowAtDone = false;
    int doneRemove = 0;
    int doneCopy = 0;
    QString errorCopy = QStringLiteral("not done");
    f.runner.remove({f.source() + "/gone.txt"}, [&](const QString &) {
        ++doneRemove;
        // The window still exists here (its deletion is queued), but its row
        // must already be handed over: retired before anyone is told.
        OperationsWindow *window = f.window.findChild<OperationsWindow *>();
        hadWindowAtDone = window != nullptr;
        rowAtDone = window ? window->findChild<QLabel *>(QStringLiteral("titleLabel"))->text()
                           : rowUnread;
    });
    f.runner.copy({f.source() + "/next.txt"}, f.target(), [&](const QString &why) {
        ++doneCopy;
        errorCopy = why;
    });
    // The window comes up at once over the held removal, which then goes on.
    f.runner.pause();
    QTRY_VERIFY_WITH_TIMEOUT(f.window.findChild<OperationsWindow *>() != nullptr, 5000);
    f.runner.resume();

    QTRY_COMPARE_WITH_TIMEOUT(doneRemove, 1, 15000);
    QVERIFY2(hadWindowAtDone, "the job's window was gone before its own Done callback");
    QVERIFY2(rowAtDone.isEmpty(), qPrintable(QStringLiteral(
            "the row still said '%1' when Done ran; it must be handed over first").arg(rowAtDone)));

    // What the callback enqueued runs to its end, and nothing is left over.
    QTRY_COMPARE_WITH_TIMEOUT(doneCopy, 1, 15000);
    QCOMPARE(errorCopy, QString());
    QVERIFY(QFileInfo::exists(f.target() + "/next.txt"));
    QVERIFY(!QFileInfo::exists(f.source() + "/gone.txt"));
    QTRY_VERIFY_WITH_TIMEOUT(f.window.findChild<OperationsWindow *>() == nullptr, 15000);
    QVERIFY(!f.runner.isBusy());
}

// ---- SPEC-UNDO-001: the step a composed job pushes ----

// A composed job through run(title, work, done) — its work wraps the
// Bridge's progress in a counting stopper (the shape of tests/fileops.cpp's
// Recorder) and copies many files into an empty target. The job runs to its
// stop, and the pushed step holds exactly the records of the finished items:
// one Copied record per file written, and nothing for the rest. A composed
// job carries no step kind of its own (an undo and a redo push nothing only
// because their work never calls the recorder).
void TestOperationRunner::aStepStopsWhereAComposedJobStops()
{
    Fixture f;
    f.files(20, false);

    // The composed job's stop, counting reports like the fileops Recorder.
    class Stopper : public FileOps::Progress {
    public:
        explicit Stopper(FileOps::Progress &inner)
            : m_inner(inner)
        {
        }
        bool tick(qint64 done, qint64 total, const QString &current) override
        {
            ++ticks;
            return m_inner.tick(done, total, current) && ticks < stopAfter;
        }
        FileOps::Progress &m_inner;
        int ticks = 0;
        int stopAfter = 5;
    };

    QString pushedTitle;
    UndoJournal::Step::Kind pushedKind = UndoJournal::Step::Kind::Other;
    QList<UndoJournal::Record> pushed;
    f.runner.setStepSink([&](const QString &title, UndoJournal::Step::Kind kind,
                             QList<UndoJournal::Record> items) {
        pushedTitle = title;
        pushedKind = kind;
        pushed = std::move(items);
    });

    int done = 0;
    QString error = QStringLiteral("not done");
    const QStringList paths = f.paths(20);
    const QString target = f.target();
    f.runner.run(QStringLiteral("Copying"),
                 [paths, target](FileOps::Progress &progress, FileOps::OverwritePrompt &prompt,
                                 QString *workError, FileOps::Recorder *recorder) {
                     Stopper stopper(progress);
                     stopper.stopAfter = 5;
                     return FileOps::copy(paths, target, prompt, stopper, workError, nullptr,
                                          recorder);
                 },
                 [&](const QString &why) {
                     ++done;
                     error = why;
                 });
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);

    QCOMPARE(error, QString());  // stopping is not a failure
    // Stop landed on the fifth report: the first report and four files. Four
    // files were written, the rest was never touched.
    QCOMPARE(QDir(f.target()).entryList(QDir::Files).size(), 4);
    QVERIFY(!QFileInfo::exists(f.target() + "/f004.txt"));
    QCOMPARE(pushedTitle, QStringLiteral("Copying"));
    // A composed job supplies no kind of its own.
    QCOMPARE(pushedKind, UndoJournal::Step::Kind::Other);
    QCOMPARE(pushed.size(), 4);
    for (int i = 0; i < pushed.size(); ++i) {
        QCOMPARE(pushed.at(i).kind, UndoJournal::Record::Kind::Copied);
        QCOMPARE(QDir::fromNativeSeparators(pushed.at(i).b),
                 f.target() + QString("/f%1.txt").arg(i, 3, 10, QLatin1Char('0')));
        QVERIFY(QFileInfo::exists(pushed.at(i).b));
    }
}

void TestOperationRunner::aCompressJobRunsThroughTheQueueAndCanBeStopped()
{
    Fixture f;
    // Create a 4 MiB file so compress takes multiple chunks and can be cancelled.
    const QString bigFile = f.source() + QStringLiteral("/big.bin");
    {
        QFile file(bigFile);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QByteArray chunk(1024 * 1024, 'x');
        for (int i = 0; i < 4; ++i)
            file.write(chunk);
    }

    const QString zipPath = f.source() + QStringLiteral("/big.zip");
    int done = 0;
    QString error;
    f.runner.compress({bigFile}, zipPath, [&](const QString &why) {
        ++done;
        error = why;
    });
    f.runner.cancel();
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QCOMPARE(error, QString());
    QVERIFY(!QFileInfo::exists(zipPath));
    QVERIFY(!QFileInfo::exists(zipPath + QStringLiteral(".rcpart")));
}

void TestOperationRunner::anExtractJobStopsAndLeavesNothingBehind()
{
    Fixture f;
    QStringList files;
    for (int i = 0; i < 20; ++i) {
        const QString p = f.source() + QStringLiteral("/f%1.bin").arg(i);
        QFile file(p);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QByteArray data(64 * 1024, '\0');
        for (int j = 0; j < data.size(); ++j)
            data[j] = static_cast<char>((j * 31 + i * 17) & 0xFF);
        file.write(data);
        files << p;
    }

    const QString zipPath = f.source() + QStringLiteral("/pack.zip");
    int prepDone = 0;
    f.runner.compress(files, zipPath, [&](const QString &) { ++prepDone; });
    QTRY_COMPARE_WITH_TIMEOUT(prepDone, 1, 15000);
    QVERIFY(QFileInfo::exists(zipPath));

    int done = 0;
    QString error;
    f.runner.extract(zipPath, f.target(), true, [&](const QString &why) {
        ++done;
        error = why;
    });
    f.runner.cancel();
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QCOMPARE(error, QString());
    QVERIFY(!QFileInfo::exists(f.target() + QStringLiteral("/pack")));
    QVERIFY(!QFileInfo::exists(f.target() + QStringLiteral("/pack.rcpart")));
}

QTEST_MAIN(TestOperationRunner)
#include "operationrunner.moc"
