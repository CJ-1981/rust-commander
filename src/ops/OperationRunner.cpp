#include "OperationRunner.h"

#include "app/Dialogs.h"
#include "ops/OperationsWindow.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QtConcurrent/QtConcurrentRun>

#include <chrono>

namespace {

using namespace std::chrono_literals;

constexpr auto kShowProgressAfter = 400ms;   // small jobs never show a window
constexpr auto kUpdateProgressEvery = 80ms;  // not more often than the eye can follow

QString tr(const char *text)
{
    return QCoreApplication::translate("OperationRunner", text);
}

}  // namespace

// The worker thread's report and question while an operation runs.
class OperationRunner::Bridge : public FileOps::Progress, public FileOps::OverwritePrompt {
public:
    explicit Bridge(OperationRunner *runner)
        : m_runner(runner)
        , m_started(std::chrono::steady_clock::now())
    {
    }

    bool tick(qint64 done, qint64 total, const QString &current) override
    {
        return tick(done, total, 0, 0, current);
    }

    bool tick(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
              const QString &current) override
    {
        if (!m_runner->holdIfHeld(done, total, bytesDone, bytesTotal, current, m_holdTold,
                                  m_shown)) {
            return false;
        }
        if (m_runner->m_cancelled.load()) {
            return false;
        }
        // A window only once the work has taken a moment, so that small jobs
        // don't flash one.
        const auto now = std::chrono::steady_clock::now();
        if (!m_shown) {
            if (now - m_started < kShowProgressAfter) {
                return true;
            }
            m_shown = true;
            QMetaObject::invokeMethod(
                    m_runner,
                    [runner = m_runner, done, total, bytesDone, bytesTotal, current] {
                        runner->showProgress(done, total, bytesDone, bytesTotal, current);
                    },
                    Qt::QueuedConnection);
        } else if (now - m_lastUpdate >= kUpdateProgressEvery) {
            m_lastUpdate = now;
            QMetaObject::invokeMethod(
                    m_runner,
                    [runner = m_runner, done, total, bytesDone, bytesTotal, current] {
                        runner->updateProgress(done, total, bytesDone, bytesTotal, current);
                    },
                    Qt::QueuedConnection);
        }
        return !m_runner->m_cancelled.load();
    }

    FileOps::Answer ask(const QString &target) override
    {
        return m_runner->askOnGuiThread(target);
    }
    FileOps::Answer ask(const QString &target, bool canAskAgain) override
    {
        return m_runner->askOnGuiThread(target, canAskAgain);
    }

    FileOps::Existing askMerge(const QString &folder) override
    {
        return m_runner->askMergeOnGuiThread(folder);
    }

private:
    OperationRunner *m_runner;
    std::chrono::steady_clock::time_point m_started;
    std::chrono::steady_clock::time_point m_lastUpdate;
    bool m_shown = false;
    bool m_holdTold = false;  // the window has been told that the job is held
};

OperationRunner::OperationRunner(Dialogs &dialogs, QWidget *parent)
    : QObject(parent)
    , m_dialogs(dialogs)
    , m_parentWidget(parent)
{
}

OperationRunner::~OperationRunner()
{
    // The worker stops at its next report, and a question it is waiting to
    // have answered is abandoned, so that it can get on with stopping.
    m_closing = true;
    m_cancelled = true;
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        m_abandoned = true;
    }
    m_answerGiven.notify_all();
    {
        // A held job waits on m_released: it must hear that the runner goes
        // away, or the destructor would wait for a Resume nobody will press.
        const std::lock_guard<std::mutex> lock(m_holdMutex);
        m_released.notify_all();
    }
    // Nothing of the runner is left open over the parent, not even a window
    // for a job that is being stopped right now.
    delete m_window;
    m_window = nullptr;
    if (m_watcher) {
        m_watcher->waitForFinished();
    }
}

void OperationRunner::copy(const QStringList &sources, const QString &targetFolder, Done done)
{
    enqueue(Job{tr("Copying"),
                [sources, targetFolder](FileOps::Progress &progress, FileOps::OverwritePrompt &prompt,
                                        QString *error) {
                    return FileOps::copy(sources, targetFolder, prompt, progress, error);
                },
                std::move(done)});
}

void OperationRunner::move(const QStringList &sources, const QString &targetFolder, Done done)
{
    enqueue(Job{tr("Moving"),
                [sources, targetFolder](FileOps::Progress &progress, FileOps::OverwritePrompt &prompt,
                                        QString *error) {
                    return FileOps::move(sources, targetFolder, prompt, progress, error);
                },
                std::move(done)});
}

void OperationRunner::remove(const QStringList &paths, Done done)
{
    enqueue(Job{tr("Deleting"),
                [paths](FileOps::Progress &progress, FileOps::OverwritePrompt &, QString *error) {
                    return FileOps::remove(paths, progress, error);
                },
                std::move(done)});
}

void OperationRunner::trash(const QStringList &paths, Done done)
{
    enqueue(Job{tr("Moving to the Trash"),
                [paths](FileOps::Progress &, FileOps::OverwritePrompt &, QString *error) {
                    return FileOps::trash(paths, error);
                },
                std::move(done)});
}

// The composed job's door: the enqueue path, callable for work the window
// puts together itself. What such a job records is its own business; the
// runner knows no step kind for it.
void OperationRunner::run(const QString &title, Work work, Done done)
{
    enqueue(Job{title, std::move(work), std::move(done)});
}

void OperationRunner::cancel()
{
    m_cancelled = true;
    {
        // A held job waits on m_released: taking the hold mutex once makes
        // sure the wake-up cannot be missed by a worker that is just
        // deciding to wait.
        const std::lock_guard<std::mutex> lock(m_holdMutex);
        m_released.notify_all();
    }
}

void OperationRunner::pause()
{
    bool holdAll = false;
    {
        const std::lock_guard<std::mutex> lock(m_holdMutex);
        m_held = true;
        holdAll = m_holdAll;
    }
    // The texts follow at once: while the job is held no report may come to
    // carry them.
    if (m_window) {
        m_window->setHoldState(true, holdAll);
    }
}

// @MX:NOTE: [AUTO] Pause all is two flags: m_held holds the running job, m_holdAll also starts every queued job held; Resume clears m_held only, Resume all clears both, and the queue's end clears m_holdAll.
void OperationRunner::pauseAll()
{
    {
        const std::lock_guard<std::mutex> lock(m_holdMutex);
        m_held = true;
        m_holdAll = true;
    }
    if (m_window) {
        m_window->setHoldState(true, true);
    }
}

void OperationRunner::resume()
{
    releaseHeld(false);
}

void OperationRunner::resumeAll()
{
    releaseHeld(true);
}

bool OperationRunner::isPaused() const
{
    const std::lock_guard<std::mutex> lock(m_holdMutex);
    return m_held;
}

bool OperationRunner::isHoldAll() const
{
    const std::lock_guard<std::mutex> lock(m_holdMutex);
    return m_holdAll;
}

// Sets the flags Release asks for and wakes the worker if it is waiting.
void OperationRunner::releaseHeld(bool all)
{
    bool held = false;
    bool holdAll = false;
    {
        const std::lock_guard<std::mutex> lock(m_holdMutex);
        m_held = false;
        if (all) {
            m_holdAll = false;
        }
        held = m_held;
        holdAll = m_holdAll;
    }
    m_released.notify_all();
    if (m_window) {
        // The texts follow at once: while the job is held no report may come.
        m_window->setHoldState(held, holdAll);
    }
}

// @MX:WARN: [AUTO] the hold wait must wake on cancelled and closing, and must release m_holdMutex while it waits; never take m_mutex (the overwrite answer) here — a hold and a question can meet.
// @MX:REASON: a wait that only Resume wakes hangs Stop, Esc and the destructor.
bool OperationRunner::holdIfHeld(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                                 const QString &current, bool &told, bool &shown)
{
    bool held = false;
    bool tell = false;
    {
        const std::lock_guard<std::mutex> lock(m_holdMutex);
        if (!m_held) {
            told = false;  // a hold asked for later tells the window again
        } else {
            held = true;
            tell = !told;
            told = true;
        }
    }
    if (!held) {
        return true;
    }
    if (tell) {
        // One update right away: the window comes up or says "Paused"
        // without the show delay and the update throttle.
        shown = true;  // the posted update carries the window itself
        QMetaObject::invokeMethod(
                this,
                [this, done, total, bytesDone, bytesTotal, current] {
                    // The job may be over by the time this runs: its window
                    // is gone, and a stale report must not open a new one.
                    if (m_closing || !m_watcher) {
                        return;
                    }
                    if (m_window) {
                        updateProgress(done, total, bytesDone, bytesTotal, current);
                    } else {
                        showProgress(done, total, bytesDone, bytesTotal, current);
                    }
                },
                Qt::QueuedConnection);
    }
    // Released, stopped, or the runner goes away — anything ends the wait.
    {
        std::unique_lock<std::mutex> lock(m_holdMutex);
        m_released.wait(lock, [this] { return !m_held || m_cancelled.load() || m_closing.load(); });
        // The window has been told. A hold asked for before the next unheld
        // report must tell it again, or the window would say nothing while
        // the job silently waits.
        told = false;
    }
    return !m_cancelled.load() && !m_closing.load();
}

void OperationRunner::enqueue(Job job)
{
    job.id = m_nextJobId++;
    if (isBusy()) {
        m_queue.append(job);
        if (m_window) {
            m_window->setWaiting(waitingJobs());
        }
        return;
    }
    run(job);
}

// @MX:WARN: [AUTO] m_queue is touched only on the GUI thread: enqueue and the watcher's finished handler both run there, and so does this (the operations window's Cancel is a GUI-thread click).
// @MX:REASON: the worker never sees the queue; a drop from another thread would race the takeFirst in the finished handler.
void OperationRunner::cancelQueued(quint64 id)
{
    for (int i = 0; i < m_queue.size(); ++i) {
        if (m_queue.at(i).id != id) {
            continue;
        }
        const Job job = m_queue.takeAt(i);
        // Reported like a stopped job: nothing failed, nothing is left to do.
        if (job.done) {
            job.done(QString());
        }
        emit finished();
        // The list shrank; the window is told after Done, so that a callback
        // that queued something else is in it too.
        if (m_window) {
            m_window->setWaiting(waitingJobs());
        }
        return;
    }
}

QList<OperationRunner::WaitingJob> OperationRunner::waitingJobs() const
{
    QList<WaitingJob> jobs;
    jobs.reserve(m_queue.size());
    for (const Job &job : m_queue) {
        jobs.append({job.id, job.title});
    }
    return jobs;
}

void OperationRunner::run(Job job)
{
    m_cancelled = false;
    // @MX:NOTE: [AUTO] held starts as holdAll: this is what makes the next job of a held queue start held, and the queue's end clears m_holdAll.
    {
        const std::lock_guard<std::mutex> lock(m_holdMutex);
        m_held = m_holdAll;
    }
    m_title = job.title;

    auto *watcher = new QFutureWatcher<QString>(this);
    m_watcher = watcher;
    connect(watcher, &QFutureWatcher<QString>::finished, this, [this, watcher, job] {
        const QString error = watcher->result();
        watcher->deleteLater();
        m_watcher = nullptr;
        if (!error.isEmpty() && !m_closing) {
            m_dialogs.tell(job.title, error);
        }
        // The job's window is retired before anyone is told of the end, the
        // way the per-job dialog was: a Done callback that queues more work
        // must not find the row it is handed already wiped, or its new job's
        // window deleted under it.
        if (m_window) {
            m_window->jobEnded();
            // @MX:NOTE: [AUTO] the window is deleted, not kept hidden, when the last job ends: nothing is left open over finished work, and the next queue makes a new one.
            // @MX:REASON: AC-003, AC-005 and AC-012 require no operations window left under the parent after the last job (or after the runner is gone); a kept window would be found there.
            if (m_queue.isEmpty()) {
                m_window->deleteLater();
                m_window = nullptr;
            }
        }
        if (job.done) {
            job.done(error);
        }
        emit finished();
        {
            // The job's hold ends with it; Pause all ends with the queue.
            const std::lock_guard<std::mutex> lock(m_holdMutex);
            m_held = false;
            if (m_queue.isEmpty()) {
                m_holdAll = false;
            }
        }
        if (!m_queue.isEmpty()) {
            run(m_queue.takeFirst());
        }
    });

    watcher->setFuture(QtConcurrent::run([this, job]() -> QString {
        Bridge bridge(this);
        QString error;
        if (job.work(bridge, bridge, &error)) {
            error.clear();
        }
        return error;
    }));

    // The window's row is fed before the signal: what hears of the start is
    // to see the row already carrying the new job.
    if (m_window) {
        m_window->jobStarted(job.title, isPaused(), isHoldAll());
        m_window->setWaiting(waitingJobs());
    }
    emit jobStarted(job.id);
}

// Called on the worker thread. The question is asked on the GUI thread;
// this thread waits for the answer.
FileOps::Answer OperationRunner::askOnGuiThread(const QString &target, bool canAskAgain)
{
    return askGuiThreadQuestion(false, target, canAskAgain);
}

FileOps::Existing OperationRunner::askMergeOnGuiThread(const QString &folder)
{
    return askGuiThreadQuestion(true, folder, true).choice;
}

// The one hand-off for both questions: the question is queued to the GUI
// thread, which puts up the dialog its kind asks for and stores the answer
// under the mutex. The mutex guards only the two short sections here and is
// never held while a dialog is up; a question abandoned by the destructor
// is a Cancel for the worker.
FileOps::Answer OperationRunner::askGuiThreadQuestion(bool merge, const QString &path,
                                                      bool canAskAgain)
{
    {
        const std::lock_guard<std::mutex> lock(m_mutex);
        if (m_abandoned) {
            return {FileOps::Existing::Cancel};
        }
        m_answered = false;
    }

    QMetaObject::invokeMethod(
            this,
            [this, merge, path, canAskAgain] {
                const FileOps::Answer answer = m_closing
                        ? FileOps::Answer(FileOps::Existing::Cancel)
                        : (merge ? FileOps::Answer(m_dialogs.askMerge(path))
                                 : m_dialogs.askOverwrite(path, canAskAgain));
                {
                    const std::lock_guard<std::mutex> lock(m_mutex);
                    m_answer = answer;
                    m_answered = true;
                }
                m_answerGiven.notify_all();
            },
            Qt::QueuedConnection);

    std::unique_lock<std::mutex> lock(m_mutex);
    m_answerGiven.wait(lock, [this] { return m_answered || m_abandoned; });
    return m_abandoned ? FileOps::Answer(FileOps::Existing::Cancel) : m_answer;
}

// @MX:WARN: [AUTO] the dialog's canceled->cancel connection is not carried over: Esc and the close button now only hide the operations window, and the work goes on. Do not "restore" the old stop-on-close — Stop is the only stop.
// @MX:REASON: the owner decided it at the plan review gate (interview.md); plan H-5.
void OperationRunner::createWindow()
{
    m_window = new OperationsWindow(m_parentWidget);
    connect(m_window, &OperationsWindow::stopClicked, this, &OperationRunner::cancel);
    connect(m_window, &OperationsWindow::pauseClicked, this, [this] {
        isPaused() ? resume() : pause();
    });
    connect(m_window, &OperationsWindow::pauseAllClicked, this, [this] {
        isHoldAll() ? resumeAll() : pauseAll();
    });
    connect(m_window, &OperationsWindow::cancelClicked, this, &OperationRunner::cancelQueued);
    m_window->jobStarted(m_title, isPaused(), isHoldAll());
    m_window->setWaiting(waitingJobs());
    m_window->show();
    m_window->raise();
}

// The running row's report: the file's name is what the user recognises; the
// folder is the one they chose.
void OperationRunner::feedRunning(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                                  const QString &current)
{
    if (!m_window) {
        return;
    }
    QString name = current.isEmpty() ? m_title : QFileInfo(current).fileName();
    const bool held = isPaused();
    if (held) {
        name = tr("Paused: %1").arg(name);
    }
    m_window->jobUpdate(done, total, bytesDone, bytesTotal, name, held, isHoldAll());
}

void OperationRunner::showOperationsWindow()
{
    if (m_closing || !m_watcher) {
        return;  // no job, nothing to show; the menu item is disabled then
    }
    if (!m_window) {
        createWindow();
        return;
    }
    m_window->show();
    m_window->raise();
}

void OperationRunner::showProgress(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                                   const QString &current)
{
    // A stale report must not open a window over finished work.
    if (m_closing || !m_watcher) {
        return;
    }
    // A window the user closed stays closed; only the menu item reopens it.
    // A fresh window is for a fresh queue: it opens itself here.
    if (!m_window) {
        createWindow();
    }
    feedRunning(done, total, bytesDone, bytesTotal, current);
}

void OperationRunner::updateProgress(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                                     const QString &current)
{
    // A hidden window is fed all the same, so that showing it again shows
    // where the work is now.
    feedRunning(done, total, bytesDone, bytesTotal, current);
}
