#pragma once

#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>

#include "ops/FileOps.h"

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

    OperationRunner(Dialogs &dialogs, QWidget *parent);
    ~OperationRunner() override;

    bool isBusy() const { return m_watcher != nullptr; }

    void copy(const QStringList &sources, const QString &targetFolder, Done done = {});
    void move(const QStringList &sources, const QString &targetFolder, Done done = {});
    void remove(const QStringList &paths, Done done = {});
    void trash(const QStringList &paths, Done done = {});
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
        std::function<bool(FileOps::Progress &progress, FileOps::OverwritePrompt &prompt,
                           QString *error)>
                work;
        Done done;
        quint64 id = 0;  // assigned by enqueue; it never repeats
    };

    // The worker thread's report and question.
    class Bridge;
    friend class Bridge;

    void enqueue(Job job);
    void run(Job job);
    // Called on the worker thread; waits for the GUI thread to answer.
    FileOps::Existing askOnGuiThread(const QString &target);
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
    // What the worker asked and whether it was answered. When the runner
    // goes away, the question is abandoned and the worker gets on with stopping.
    std::mutex m_mutex;
    std::condition_variable m_answerGiven;
    bool m_answered = false;
    bool m_abandoned = false;
    FileOps::Existing m_answer = FileOps::Existing::Cancel;
    // What Pause and Pause all ask for. The GUI thread writes the flags under
    // m_holdMutex; the worker reads them at its next report and waits on
    // m_released until the job is released, stopped, or the runner goes away.
    mutable std::mutex m_holdMutex;
    std::condition_variable m_released;
    bool m_held = false;     // the running operation is held
    bool m_holdAll = false;  // every operation that starts is held, until the queue ends
};
