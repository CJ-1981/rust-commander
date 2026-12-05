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
class QProgressDialog;
class QFutureWatcherBase;
template <typename T> class QFutureWatcher;
class QWidget;

// Runs file operations on a worker thread, with a progress window that can
// stop the work, and asks about existing targets on the GUI thread. One
// operation runs at a time; what comes in while one runs waits its turn.
class OperationRunner : public QObject {
    Q_OBJECT

public:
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

signals:
    // An operation is over, whether it was stopped, failed or done: what it
    // touched may have changed.
    void finished();

private:
    struct Job {
        QString title;
        std::function<bool(FileOps::Progress &progress, FileOps::OverwritePrompt &prompt,
                           QString *error)>
                work;
        Done done;
    };

    // The worker thread's report and question.
    class Bridge;
    friend class Bridge;

    void enqueue(Job job);
    void run(Job job);
    // Called on the worker thread; waits for the GUI thread to answer.
    // @MX:WARN: [AUTO] askOnGuiThread — the question and its answer cross m_mutex and m_answerGiven between the worker and the GUI thread
    // @MX:REASON: the mutex guards only the two short store and wait sections and is never held while a dialog is up; a change here must keep it that way and keep the destructor's abandon path yielding Cancel
    FileOps::Answer askOnGuiThread(const QString &target);
    // The folder question, over the same hand-off: Merge, Overwrite
    // (Replace), Skip or Cancel.
    FileOps::Existing askMergeOnGuiThread(const QString &folder);
    void showProgress(qint64 done, qint64 total, const QString &current);
    void updateProgress(qint64 done, qint64 total, const QString &current);

    Dialogs &m_dialogs;
    QWidget *m_parentWidget;
    QList<Job> m_queue;
    QString m_title;
    QProgressDialog *m_progress = nullptr;
    QFutureWatcher<QString> *m_watcher = nullptr;

    std::atomic<bool> m_cancelled{false};  // set by Stop and by the destructor
    std::atomic<bool> m_closing{false};
    // What the worker asked and whether it was answered. When the runner
    // goes away, the question is abandoned and the worker gets on with stopping.
    std::mutex m_mutex;
    std::condition_variable m_answerGiven;
    bool m_answered = false;
    bool m_abandoned = false;
    // @MX:NOTE: [AUTO] m_answer widened in place (Existing to Answer, so a Rename carries its name); new members stay out of this five-member group, so a parallel SPEC's second group merges cleanly beside it
    FileOps::Answer m_answer = FileOps::Existing::Cancel;

    // Both questions cross this one hand-off; which question it is decides
    // which dialog the GUI thread puts up. Declared after the group above so
    // that a parallel SPEC's second group merges cleanly beside it.
    FileOps::Answer askGuiThreadQuestion(bool merge, const QString &path);
};
