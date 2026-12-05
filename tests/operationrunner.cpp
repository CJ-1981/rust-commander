#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProgressDialog>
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
void bigFile(const QString &folder, const QString &name)
{
    QFile file(folder + "/" + name);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QVERIFY(file.resize(256 * 1024 * 1024));
}

// Waits until the worker has arrived in the hold: the runner's window is up
// and its label says "Paused". Null if it never got there.
QProgressDialog *waitPaused(QWidget *parent)
{
    QProgressDialog *dialog = nullptr;
    const bool arrived = QTest::qWaitFor(
            [&]() -> bool {
                dialog = parent->findChild<QProgressDialog *>();
                return dialog && dialog->labelText().startsWith("Paused");
            },
            5000);
    return arrived ? dialog : nullptr;
}

// The first button under `dialog` whose text is exactly `text`.
QPushButton *buttonWithText(const QProgressDialog &dialog, const char *text)
{
    const auto buttons = dialog.findChildren<QPushButton *>();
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
void TestOperationRunner::theWindowShowsAtOnceAndTheButtonsFollow()
{
    Fixture f;
    bigFile(f.source(), "big.bin");
    int done = 0;
    f.runner.copy({f.source() + "/big.bin"}, f.target(), [&](const QString &) { ++done; });
    f.runner.pause();
    // No 400 ms delay: the window is up while the job is being held.
    QProgressDialog *dialog = nullptr;
    QTRY_VERIFY_WITH_TIMEOUT((dialog = f.window.findChild<QProgressDialog *>()) != nullptr, 400);
    QTRY_VERIFY_WITH_TIMEOUT(dialog->labelText().startsWith("Paused"), 2000);
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*dialog, "Resume") != nullptr, 2000);
    QVERIFY(buttonWithText(*dialog, "Pause all"));

    // Held: the bar keeps its value.
    const int barWas = dialog->value();
    QTest::qWait(200);
    QCOMPARE(dialog->value(), barWas);
    QVERIFY(dialog->labelText().startsWith("Paused"));

    f.runner.resume();
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*dialog, "Pause") != nullptr, 2000);
    QVERIFY(buttonWithText(*dialog, "Pause all"));
    QVERIFY(dialog->isVisible());  // the window stayed open

    f.runner.pauseAll();
    QTRY_VERIFY_WITH_TIMEOUT(buttonWithText(*dialog, "Resume all") != nullptr, 2000);
    QVERIFY(buttonWithText(*dialog, "Resume"));

    f.runner.resumeAll();
    QTRY_COMPARE_WITH_TIMEOUT(done, 1, 15000);
    QVERIFY(!f.runner.isBusy());
}

// Stop (Esc, or closing the window) pressed while held: the job stops as
// always, and what was copied so far of the current file is removed.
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

    f.runner.cancel();  // what Stop, Esc and the close button do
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

QTEST_MAIN(TestOperationRunner)
#include "operationrunner.moc"
