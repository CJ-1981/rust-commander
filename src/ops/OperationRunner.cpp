#include "OperationRunner.h"

#include "app/Dialogs.h"

#include <QCoreApplication>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QProgressDialog>
#include <QPushButton>
#include <QResizeEvent>
#include <QStyle>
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

// The runner's progress window: a stock QProgressDialog with the two pause
// buttons in a row between the bar and the Stop button. The stock dialog
// positions its children by hand — on Qt 6.10 there is no layout object to
// insert into, and it stretches the label over whatever height the window
// has, so no resize makes room for the row — so after the stock layout has
// run, the geometry is taken back and set from the children's own size hints.
// @MX:WARN: [AUTO] the children's place is computed from style metrics and size hints, and the stock children are found as children of the dialog (the accessors are gone in Qt 6.10); the stock layout is re-applied on every resize and is corrected right after it.
// @MX:REASON: the stock QProgressDialog has no layout on Qt 6.10 (plan H-2); the placement must be checked on a real window on macOS and Windows.
class PauseProgressDialog : public QProgressDialog {
public:
    PauseProgressDialog(const QString &labelText, const QString &cancelText, int minimum,
                        int maximum, QWidget *parent)
        : QProgressDialog(labelText, cancelText, minimum, maximum, parent)
        , m_label(findChild<QLabel *>())
        , m_stop(findChild<QPushButton *>())
        , m_bar(findChild<QProgressBar *>())
    {
        m_row = new QWidget(this);
        auto *rowLayout = new QHBoxLayout(m_row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        m_pauseButton = new QPushButton(m_row);
        m_pauseAllButton = new QPushButton(m_row);
        rowLayout->addWidget(m_pauseButton);
        rowLayout->addWidget(m_pauseAllButton);
        m_row->show();
    }

    QPushButton *pauseButton() const { return m_pauseButton; }
    QPushButton *pauseAllButton() const { return m_pauseAllButton; }

    // Places the label, the bar, the pause row and the Stop button.
    void placeRow()
    {
        if (!m_label || !m_stop || !m_bar) {
            return;
        }
        QStyle *dialogStyle = style();
        const int sp = dialogStyle->pixelMetric(QStyle::PM_LayoutVerticalSpacing, nullptr, this);
        const int ml = dialogStyle->pixelMetric(QStyle::PM_LayoutLeftMargin, nullptr, this);
        const int mr = dialogStyle->pixelMetric(QStyle::PM_LayoutRightMargin, nullptr, this);
        const int mb = dialogStyle->pixelMetric(QStyle::PM_LayoutBottomMargin, nullptr, this);
        const int mt = dialogStyle->pixelMetric(QStyle::PM_LayoutTopMargin, nullptr, this);
        const int dialogWidth = width();

        const QSize labelSize = m_label->sizeHint();
        const QSize barSize = m_bar->sizeHint();
        const QSize rowSize = m_row->sizeHint();
        const QSize stopSize = m_stop->sizeHint();

        const int barY = mt + labelSize.height() + sp;
        const int rowY = barY + barSize.height() + sp;
        const int stopY = rowY + rowSize.height() + sp;
        // The stock size hint does not know about the row: one growth makes
        // it fit. The stock layout that comes back with the resize is
        // overridden right below, so nothing shifts again.
        const int neededHeight = stopY + stopSize.height() + mb;
        if (height() < neededHeight) {
            resize(dialogWidth, neededHeight);
        }
        const bool centered =
                dialogStyle->styleHint(QStyle::SH_ProgressDialog_CenterCancelButton, nullptr, this);
        m_label->setGeometry(ml, mt, dialogWidth - ml - mr, labelSize.height());
        m_bar->setGeometry(ml, barY, dialogWidth - ml - mr, barSize.height());
        const int rowX = centered ? (dialogWidth - rowSize.width()) / 2
                                  : dialogWidth - mr - rowSize.width();
        m_row->setGeometry(rowX, rowY, rowSize.width(), rowSize.height());
        const int stopX = centered ? dialogWidth / 2 - stopSize.width() / 2
                                   : dialogWidth - mr - stopSize.width();
        m_stop->setGeometry(stopX, stopY, stopSize.width(), stopSize.height());
    }

protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QProgressDialog::resizeEvent(event);  // the stock children are placed
        placeRow();
    }

    void changeEvent(QEvent *event) override
    {
        QProgressDialog::changeEvent(event);
        if (event->type() == QEvent::StyleChange) {
            placeRow();
        }
    }

private:
    QLabel *m_label = nullptr;
    QPushButton *m_stop = nullptr;
    QProgressBar *m_bar = nullptr;
    QWidget *m_row = nullptr;
    QPushButton *m_pauseButton = nullptr;
    QPushButton *m_pauseAllButton = nullptr;
};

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
        if (!m_runner->holdIfHeld(done, total, current, m_holdTold, m_shown)) {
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
                    [runner = m_runner, done, total, current] {
                        runner->showProgress(done, total, current);
                    },
                    Qt::QueuedConnection);
        } else if (now - m_lastUpdate >= kUpdateProgressEvery) {
            m_lastUpdate = now;
            QMetaObject::invokeMethod(
                    m_runner,
                    [runner = m_runner, done, total, current] {
                        runner->updateProgress(done, total, current);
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
    const std::lock_guard<std::mutex> lock(m_holdMutex);
    m_held = true;
}

// @MX:NOTE: [AUTO] Pause all is two flags: m_held holds the running job, m_holdAll also starts every queued job held; Resume clears m_held only, Resume all clears both, and the queue's end clears m_holdAll.
void OperationRunner::pauseAll()
{
    const std::lock_guard<std::mutex> lock(m_holdMutex);
    m_held = true;
    m_holdAll = true;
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
    {
        const std::lock_guard<std::mutex> lock(m_holdMutex);
        m_held = false;
        if (all) {
            m_holdAll = false;
        }
    }
    m_released.notify_all();
}

// @MX:WARN: [AUTO] the hold wait must wake on cancelled and closing, and must release m_holdMutex while it waits; never take m_mutex (the overwrite answer) here — a hold and a question can meet.
// @MX:REASON: a wait that only Resume wakes hangs Stop, Esc and the destructor.
bool OperationRunner::holdIfHeld(qint64 done, qint64 total, const QString &current, bool &told,
                                 bool &shown)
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
                [this, done, total, current] {
                    // The job may be over by the time this runs: its window
                    // is gone, and a stale report must not open a new one.
                    if (m_closing || !m_watcher) {
                        return;
                    }
                    if (m_progress) {
                        updateProgress(done, total, current);
                    } else {
                        showProgress(done, total, current);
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
    if (isBusy()) {
        m_queue.append(job);
        return;
    }
    run(job);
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
        if (m_progress) {
            m_progress->deleteLater();
            m_progress = nullptr;
            m_pauseButton = nullptr;
            m_pauseAllButton = nullptr;
        }
        if (!error.isEmpty() && !m_closing) {
            m_dialogs.tell(job.title, error);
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

void OperationRunner::showProgress(qint64 done, qint64 total, const QString &current)
{
    if (m_closing) {
        return;
    }
    auto *dialog = new PauseProgressDialog(m_title, tr("Stop"), 0, 1000, m_parentWidget);
    m_progress = dialog;
    dialog->setWindowTitle(m_title);
    dialog->setWindowModality(Qt::WindowModal);
    // Kept open until the work is really over, including its last question.
    dialog->setAutoClose(false);
    dialog->setAutoReset(false);
    dialog->setMinimumDuration(0);
    connect(dialog, &QProgressDialog::canceled, this, &OperationRunner::cancel);

    // The texts follow the state; what a click does depends on it as well.
    m_pauseButton = dialog->pauseButton();
    m_pauseAllButton = dialog->pauseAllButton();
    connect(m_pauseButton, &QPushButton::clicked, this, [this] {
        isPaused() ? resume() : pause();
    });
    connect(m_pauseAllButton, &QPushButton::clicked, this, [this] {
        isHoldAll() ? resumeAll() : pauseAll();
    });
    updateProgress(done, total, current);
    m_progress->show();
    dialog->placeRow();
}

void OperationRunner::updateProgress(qint64 done, qint64 total, const QString &current)
{
    QProgressDialog *dialog = m_progress;
    if (!dialog) {
        return;
    }
    // setValue pumps the event loop while the window is modal (Qt does this
    // for a modal progress dialog), so the job may end "inside" the call and
    // take the window with it. Everything below works on the window only
    // while it is still the one this report belongs to.
    dialog->setValue(total > 0 ? int(qMin<qint64>(done * 1000 / total, 1000)) : 1000);
    if (dialog != m_progress) {
        return;
    }
    // The file's name is what the user recognises; the folder is the one they chose.
    QString name = current.isEmpty() ? m_title : QFileInfo(current).fileName();
    const bool held = isPaused();
    if (held) {
        name = tr("Paused: %1").arg(name);
    }
    dialog->setLabelText(name);
    if (m_pauseButton) {
        m_pauseButton->setText(held ? tr("Resume") : tr("Pause"));
    }
    if (m_pauseAllButton) {
        m_pauseAllButton->setText(isHoldAll() ? tr("Resume all") : tr("Pause all"));
    }
}
