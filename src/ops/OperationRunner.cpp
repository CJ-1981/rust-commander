#include "OperationRunner.h"

#include "app/Dialogs.h"
#include "ops/Archives.h"
#include "ops/Sftp.h"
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

// Gathers the records of one job, in the order its work did them; the
// finished handler hands them to the step sink as one step.
class StepRecorder : public FileOps::Recorder {
public:
    bool isEmpty() const { return m_items.isEmpty(); }
    QList<UndoJournal::Record> records() const { return m_items; }

    void trashed(const QString &original, const QString &inTrash) override
    {
        m_items.append(UndoJournal::Record::trashed(original, inTrash));
    }
    void copied(const QString &from, const QString &to) override
    {
        m_items.append(UndoJournal::Record::copied(from, to));
    }
    void moved(const QString &from, const QString &to) override
    {
        m_items.append(UndoJournal::Record::moved(from, to));
    }
    void renamed(const QString &path, const QString &oldName, const QString &newName) override
    {
        m_items.append(UndoJournal::Record::renamed(path, oldName, newName));
    }
    void created(const QString &path) override
    {
        m_items.append(UndoJournal::Record::created(path));
    }
    void notUndoable(const QString &why) override
    {
        m_items.append(UndoJournal::Record::notUndoable(why));
    }

private:
    QList<UndoJournal::Record> m_items;
};

}  // namespace

// The worker thread's report and question while an operation runs.
class OperationRunner::Bridge : public FileOps::Progress,
                                public FileOps::OverwritePrompt,
                                public FileOps::Recorder {
public:
    Bridge(OperationRunner *runner, FileOps::Recorder *recorder)
        : m_runner(runner)
        , m_recorder(recorder)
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

    // The recorder seam, forwarded to the job's own recorder (null-safe): a
    // composed work may hand the Bridge itself as all three seams at once.
    void trashed(const QString &original, const QString &inTrash) override
    {
        if (m_recorder) {
            m_recorder->trashed(original, inTrash);
        }
    }
    void copied(const QString &from, const QString &to) override
    {
        if (m_recorder) {
            m_recorder->copied(from, to);
        }
    }
    void moved(const QString &from, const QString &to) override
    {
        if (m_recorder) {
            m_recorder->moved(from, to);
        }
    }
    void renamed(const QString &path, const QString &oldName, const QString &newName) override
    {
        if (m_recorder) {
            m_recorder->renamed(path, oldName, newName);
        }
    }
    void created(const QString &path) override
    {
        if (m_recorder) {
            m_recorder->created(path);
        }
    }
    void notUndoable(const QString &why) override
    {
        if (m_recorder) {
            m_recorder->notUndoable(why);
        }
    }

private:
    OperationRunner *m_runner;
    FileOps::Recorder *m_recorder;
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

namespace {

bool transferLocalToSftp(const QString &localSrc, const QString &sftpDstDir, bool isMove,
                         FileOps::OverwritePrompt &prompt, FileOps::Progress &progress,
                         QString *error) {
    if (!progress.tick(0, 0, localSrc)) return false;
    const QFileInfo info(localSrc);
    const QString dstPath = Sftp::SftpPath::join(sftpDstDir, info.fileName());

    if (info.isDir()) {
        Sftp::SftpEntry existing;
        QString statErr;
        if (!Sftp::stat(dstPath, &existing, &statErr)) {
            if (!Sftp::mkdir(dstPath, error)) return false;
        }
        QDir dir(localSrc);
        for (const QFileInfo &child : dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden)) {
            if (!transferLocalToSftp(child.absoluteFilePath(), dstPath, isMove, prompt, progress, error)) {
                return false;
            }
        }
        if (isMove) {
            QDir().rmdir(localSrc);
        }
        return true;
    }

    Sftp::SftpEntry existing;
    QString statErr;
    if (Sftp::stat(dstPath, &existing, &statErr)) {
        const FileOps::Answer ans = prompt.ask(dstPath, false);
        if (ans.choice == FileOps::Existing::Skip || ans.choice == FileOps::Existing::SkipAll) return true;
        if (ans.choice == FileOps::Existing::Cancel) return false;
    }

    if (!Sftp::uploadFileAtomic(localSrc, dstPath, progress, error)) return false;
    if (isMove) {
        QFile::remove(localSrc);
    }
    return true;
}

bool transferSftpToLocal(const QString &sftpSrc, const QString &localDstDir, bool isMove,
                         FileOps::OverwritePrompt &prompt, FileOps::Progress &progress,
                         QString *error) {
    if (!progress.tick(0, 0, sftpSrc)) return false;
    Sftp::SftpEntry srcEntry;
    if (!Sftp::stat(sftpSrc, &srcEntry, error)) return false;

    const QString dstPath = QDir(localDstDir).filePath(srcEntry.name);
    if (srcEntry.isDir) {
        QDir().mkpath(dstPath);
        QList<Sftp::SftpEntry> children;
        if (!Sftp::listEntries(sftpSrc, &children, error)) return false;
        for (const auto &child : children) {
            if (!transferSftpToLocal(child.path, dstPath, isMove, prompt, progress, error)) {
                return false;
            }
        }
        if (isMove) {
            if (!Sftp::removeRecursive(sftpSrc, progress, error)) return false;
        }
        return true;
    }

    if (QFileInfo::exists(dstPath)) {
        const FileOps::Answer ans = prompt.ask(dstPath, false);
        if (ans.choice == FileOps::Existing::Skip || ans.choice == FileOps::Existing::SkipAll) return true;
        if (ans.choice == FileOps::Existing::Cancel) return false;
    }

    if (!Sftp::downloadFile(sftpSrc, dstPath, progress, error)) return false;
    if (isMove) {
        if (!Sftp::removeRecursive(sftpSrc, progress, error)) return false;
    }
    return true;
}

bool sftpCopyOrMove(const QStringList &sources, const QString &targetFolder, bool isMove,
                    FileOps::OverwritePrompt &prompt, FileOps::Progress &progress,
                    QString *error) {
    const bool dstIsSftp = Sftp::SftpPath::isSftpPath(targetFolder);
    for (const QString &src : sources) {
        if (!progress.tick(0, 0, src)) return false;
        const bool srcIsSftp = Sftp::SftpPath::isSftpPath(src);
        if (srcIsSftp && dstIsSftp) {
            const auto s = Sftp::SftpPath::parse(src);
            const auto d = Sftp::SftpPath::parse(targetFolder);
            const QString dstPath = Sftp::SftpPath::join(targetFolder, QFileInfo(s.remotePath).fileName());
            if (isMove && s.sessionKey() == d.sessionKey()) {
                if (!Sftp::rename(src, dstPath, true, error)) return false;
            } else {
                if (error) *error = QStringLiteral("Cross-host SFTP copy/move is not supported yet.");
                return false;
            }
        } else if (!srcIsSftp && dstIsSftp) {
            if (!transferLocalToSftp(src, targetFolder, isMove, prompt, progress, error)) return false;
        } else if (srcIsSftp && !dstIsSftp) {
            if (!transferSftpToLocal(src, targetFolder, isMove, prompt, progress, error)) return false;
        }
    }
    return true;
}

}  // namespace

void OperationRunner::copy(const QStringList &sources, const QString &targetFolder, Done done)
{
    enqueue(Job{tr("Copying"),
                [sources, targetFolder](FileOps::Progress &progress, FileOps::OverwritePrompt &prompt,
                                        QString *error, FileOps::Recorder *recorder) {
                    const bool anySftp = Sftp::SftpPath::isSftpPath(targetFolder)
                                         || std::any_of(sources.cbegin(), sources.cend(), Sftp::SftpPath::isSftpPath);
                    if (anySftp) {
                        return sftpCopyOrMove(sources, targetFolder, false, prompt, progress, error);
                    }
                    return FileOps::copy(sources, targetFolder, prompt, progress, error, nullptr,
                                         recorder);
                },
                std::move(done), UndoJournal::Step::Kind::Copy});
}

void OperationRunner::move(const QStringList &sources, const QString &targetFolder, Done done)
{
    enqueue(Job{tr("Moving"),
                [sources, targetFolder](FileOps::Progress &progress, FileOps::OverwritePrompt &prompt,
                                        QString *error, FileOps::Recorder *recorder) {
                    const bool anySftp = Sftp::SftpPath::isSftpPath(targetFolder)
                                         || std::any_of(sources.cbegin(), sources.cend(), Sftp::SftpPath::isSftpPath);
                    if (anySftp) {
                        return sftpCopyOrMove(sources, targetFolder, true, prompt, progress, error);
                    }
                    return FileOps::move(sources, targetFolder, prompt, progress, error, nullptr,
                                         FileOps::MoveOptions(), recorder);
                },
                std::move(done), UndoJournal::Step::Kind::Move});
}

void OperationRunner::compress(const QStringList &sources, const QString &archivePath, Done done)
{
    enqueue(Job{tr("Compressing"),
                [sources, archivePath](FileOps::Progress &progress, FileOps::OverwritePrompt &,
                                       QString *error, FileOps::Recorder *) {
                    return Archives::compress(sources, archivePath, progress, error);
                },
                std::move(done)});
}

void OperationRunner::extract(const QString &archivePath, const QString &targetFolder,
                              bool freshFolder, Done done)
{
    enqueue(Job{tr("Extracting"),
                [archivePath, targetFolder, freshFolder](FileOps::Progress &progress,
                                                          FileOps::OverwritePrompt &prompt,
                                                          QString *error, FileOps::Recorder *) {
                    return Archives::extract(archivePath, targetFolder, freshFolder, &prompt,
                                             progress, error);
                },
                std::move(done)});
}

void OperationRunner::remove(const QStringList &paths, Done done)
{
    enqueue(Job{tr("Deleting"),
                [paths](FileOps::Progress &progress, FileOps::OverwritePrompt &, QString *error,
                        FileOps::Recorder *) {
                    QStringList localPaths;
                    for (const QString &p : paths) {
                        if (Sftp::SftpPath::isSftpPath(p)) {
                            if (!Sftp::removeRecursive(p, progress, error)) return false;
                        } else {
                            localPaths.append(p);
                        }
                    }
                    if (!localPaths.isEmpty()) {
                        return FileOps::remove(localPaths, progress, error);
                    }
                    return true;
                },
                std::move(done), UndoJournal::Step::Kind::Other});
}

void OperationRunner::trash(const QStringList &paths, Done done)
{
    enqueue(Job{tr("Moving to the Trash"),
                [paths](FileOps::Progress &, FileOps::OverwritePrompt &, QString *error,
                        FileOps::Recorder *recorder) {
                    return FileOps::trash(paths, error, nullptr, QDir::homePath(), recorder);
                },
                std::move(done), UndoJournal::Step::Kind::Trash});
}

// The composed job's door: the enqueue path, callable for work the window
// puts together itself. It carries a recorder like any job; what such a job
// records is its own business, and the runner knows no step kind for it.
// @MX:NOTE: [SPEC-UNDO-001] run(title, work, done) — it carries a recorder like any job; an undo or a redo pushes no step only because its work never calls the recorder (the executor's copy-back through FileOps::copy omits it)
void OperationRunner::run(const QString &title, Work work, Done done)
{
    enqueue(Job{title, std::move(work), std::move(done)});
}

void OperationRunner::setStepSink(
        std::function<void(const QString &, UndoJournal::Step::Kind, QList<UndoJournal::Record>)>
                sink)
{
    m_stepSink = std::move(sink);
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
    if (!job.recorder) {
        // Every job can record, so the work never checks: the four built-in
        // operations pass it on, and a composed job's records are its own.
        job.recorder = std::make_shared<StepRecorder>();
    }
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
        // The step the job recorded is in the history before anything hears
        // of the end: the panes must refresh after the step exists. A job
        // whose recorder holds nothing — a delete for good, an undo, a redo
        // — pushes nothing.
        auto *recorded = static_cast<StepRecorder *>(job.recorder.get());
        if (m_stepSink && !m_closing && recorded && !recorded->isEmpty()) {
            m_stepSink(job.title, job.kind, recorded->records());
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
        Bridge bridge(this, job.recorder.get());
        QString error;
        if (job.work(bridge, bridge, &error, job.recorder.get())) {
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
