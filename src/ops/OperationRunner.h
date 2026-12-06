#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <condition_variable>
#include <functional>
#include <memory>
#include <mutex>

#include "ops/FileOps.h"
#include "ops/UndoJournal.h"

class Dialogs;
class OperationsWindow;
class QFutureWatcherBase;
template <typename T> class QFutureWatcher;
class QWidget;

// Runs file operations on a worker thread, with a progress window that can
// stop the work, and asks about existing targets on the GUI thread. One
// operation runs at a time; what comes in while one runs waits its turn.
class OperationRunner : public QObject {
    Q_OBJECT

public:
    // A job waiting in the queue, as the operations window lists it.
    struct WaitingJob {
        quint64 id;
        QString title;
    };

    // Called on the GUI thread when the work is over. `error` is empty when
    // all is done, and when the user stopped it.
    using Done = std::function<void(const QString &error)>;
    // The work itself, as the built-in operations build it. The recorder is
    // the job's own, never null: the work hands it to the FileOps call it
    // makes, and what the work writes is reported there.
    using Work = std::function<bool(FileOps::Progress &progress, FileOps::OverwritePrompt &prompt,
                                    QString *error, FileOps::Recorder *recorder)>;

    OperationRunner(Dialogs &dialogs, QWidget *parent);
    ~OperationRunner() override;

    bool isBusy() const { return m_watcher != nullptr; }

    void copy(const QStringList &sources, const QString &targetFolder, Done done = {});
    void move(const QStringList &sources, const QString &targetFolder, Done done = {});
    void compress(const QStringList &sources, const QString &archivePath, Done done = {});
    void extract(const QString &archivePath, const QString &targetFolder, bool freshFolder,
                 Done done = {});
    void remove(const QStringList &paths, Done done = {});
    void trash(const QStringList &paths, Done done = {});
    // Runs a job the window composes itself — an undo, a redo: the same
    // queue, the same progress window and Stop as the built-in operations.
    // Unlike them it pushes no step of its own kind; its work records what
    // it records.
    void run(const QString &title, Work work, Done done = {});
    // Stops the running operation at its next progress report.
    void cancel();
    // Drops a queued operation that has not started: it never runs, nothing
    // of it is done, and its end is reported like a stopped job's (an empty
    // error, `finished` once). Unknown ids are ignored.
    void cancelQueued(quint64 id);
    // The operations waiting behind the running one, oldest first.
    QList<WaitingJob> waitingJobs() const;
    // Shows the operations window, whether or not the running job has passed
    // the show delay; this is what the Window menu item calls. Nothing to
    // show when no job exists.
    void showOperationsWindow();
    // Where finished jobs hand what they recorded, as one step: the window
    // sets this once, wired to its journal's pushStep. A job whose recorder
    // holds nothing — a delete for good, an undo, a redo — pushes nothing.
    void setStepSink(std::function<void(const QString &title, UndoJournal::Step::Kind kind,
                                        QList<UndoJournal::Record> items)> sink);
    // Holds the running operation at its next progress report, and lets it go
    // on from there when it is released; `pauseAll` also starts every queued
    // operation held, and `resumeAll` releases the job and the queue.
    void pause();
    void pauseAll();
    void resume();
    void resumeAll();
    bool isPaused() const;
    bool isHoldAll() const;

signals:
    // An operation is over, whether it was stopped, failed or done: what it
    // touched may have changed.
    void finished();
    // An operation has started running. The id is the one `waitingJobs` and
    // `cancelQueued` speak of.
    void jobStarted(quint64 id);

private:
    struct Job {
        QString title;
        Work work;
        Done done;
        // The step kind this job would push, and where its records gather
        // while the work runs: the four built-in operations know their kind,
        // a composed job answers with Other. The recorder is built by
        // enqueue and is never null.
        UndoJournal::Step::Kind kind = UndoJournal::Step::Kind::Other;
        std::shared_ptr<FileOps::Recorder> recorder;
        quint64 id = 0;  // assigned by enqueue; it never repeats
    };

    // The worker thread's report and question.
    class Bridge;
    friend class Bridge;

    void enqueue(Job job);
    void run(Job job);
    // Called on the worker thread; waits for the GUI thread to answer.
    // @MX:WARN: [AUTO] askOnGuiThread — the question and its answer cross m_mutex and m_answerGiven between the worker and the GUI thread
    // @MX:REASON: the mutex guards only the two short store and wait sections and is never held while a dialog is up; a change here must keep it that way and keep the destructor's abandon path yielding Cancel
    FileOps::Answer askOnGuiThread(const QString &target, bool canAskAgain = true);
    // The folder question, over the same hand-off: Merge, Overwrite
    // (Replace), Skip or Cancel.
    FileOps::Existing askMergeOnGuiThread(const QString &folder);
    // Called on the worker thread at each report, before the cancel check:
    // waits there while the job is held. False when the hold ended in a stop.
    // `told` and `shown` are the calling Bridge's window flags.
    bool holdIfHeld(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                    const QString &current, bool &told, bool &shown);
    // Releases the job (`all` also the queue) and wakes the worker. Called on
    // the GUI thread.
    void releaseHeld(bool all);
    // Makes the operations window the first time a queue needs one: parented
    // to this runner's parent, shown, its buttons wired, its rows filled.
    void createWindow();
    // The running row's report, with the file name resolved for display.
    void feedRunning(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                     const QString &current);
    void showProgress(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                      const QString &current);
    void updateProgress(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                        const QString &current);

    Dialogs &m_dialogs;
    QWidget *m_parentWidget;
    QList<Job> m_queue;
    quint64 m_nextJobId = 1;
    QString m_title;
    OperationsWindow *m_window = nullptr;
    QFutureWatcher<QString> *m_watcher = nullptr;

    std::atomic<bool> m_cancelled{false};  // set by Stop and by the destructor
    std::atomic<bool> m_closing{false};
    // @MX:NOTE: [AUTO] m_answer, at the end of this group, widened in place (Existing to Answer, so a Rename carries its name); new members stay out of this five-member group, so a parallel SPEC's second group merges cleanly beside it
    // What the worker asked and whether it was answered. When the runner
    // goes away, the question is abandoned and the worker gets on with stopping.
    std::mutex m_mutex;
    std::condition_variable m_answerGiven;
    bool m_answered = false;
    bool m_abandoned = false;
    FileOps::Answer m_answer = FileOps::Existing::Cancel;

    // What Pause and Pause all ask for. The GUI thread writes the flags under
    // m_holdMutex; the worker reads them at its next report and waits on
    // m_released until the job is released, stopped, or the runner goes away.
    mutable std::mutex m_holdMutex;
    std::condition_variable m_released;
    bool m_held = false;     // the running operation is held
    bool m_holdAll = false;  // every operation that starts is held, until the queue ends

    // Where finished jobs hand their records, as one step. Set once by the
    // window; not part of either mutex group above — journal code takes
    // neither m_mutex nor m_holdMutex, it only reads the job's own recorder.
    std::function<void(const QString &title, UndoJournal::Step::Kind kind,
                       QList<UndoJournal::Record> items)>
            m_stepSink;

    // Both questions cross this one hand-off; which question it is decides
    // which dialog the GUI thread puts up. Declared after the group above so
    // that a parallel SPEC's second group merges cleanly beside it.
    FileOps::Answer askGuiThreadQuestion(bool merge, const QString &path, bool canAskAgain);
};
