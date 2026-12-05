#pragma once

#include <QWidget>

#include <QList>
#include <QString>

#include <chrono>

#include "ops/OperationRunner.h"

class QLabel;
class QProgressBar;
class QPushButton;
class QVBoxLayout;
class QKeyEvent;

// One window for the whole operation queue: the running job in a row on top,
// the jobs waiting behind it under it, oldest first. Closing it (the close
// button, Esc) hides it and leaves the work going; only Stop stops. The
// runner feeds the window and answers its buttons; the window knows of a job
// only what it is told.
class OperationsWindow : public QWidget {
    Q_OBJECT

public:
    explicit OperationsWindow(QWidget *parent = nullptr);

    // A job has started running: its row replaces whatever ran before it.
    // `held` and `holdAll` set the pause buttons' texts.
    void jobStarted(const QString &title, bool held, bool holdAll);
    // A report from the running job. `done` and `total` are the mixed unit
    // count that the bar and the hold use; `file` is the name to show
    // ("Paused: …" while the job is held).
    void jobUpdate(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                   const QString &file, bool held, bool holdAll);
    // The running job is over; the row is emptied. The next job's jobStarted
    // fills it again.
    void jobEnded();

    // The jobs waiting behind the running one, oldest first.
    void setWaiting(const QList<OperationRunner::WaitingJob> &jobs);

    // The two pause buttons' texts. Public because the hold flags change on
    // the runner's side too, and while a job is held no report may come to
    // carry them.
    void setHoldState(bool held, bool holdAll);

signals:
    void stopClicked();
    void pauseClicked();
    void pauseAllClicked();
    void cancelClicked(quint64 id);

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    // @MX:NOTE: [AUTO] the estimate's samples restart after a resume, and while the job is held the line is out (REQ-OPS2-010): no estimate ever straddles a pause.
    // @MX:REASON: a ring that kept a pause's idle time would read the speed from dead time and invent a time left that is wrong.
    struct Sample {
        std::chrono::steady_clock::time_point when;
        qint64 bytes;
    };

    // One estimate step: a sample in, the old ones out, the line recomputed
    // if the gate allows and the samples say enough.
    void refreshEstimate(bool held, qint64 bytesDone, qint64 bytesTotal);

    QLabel *m_title = nullptr;
    QLabel *m_file = nullptr;
    QProgressBar *m_bar = nullptr;
    QLabel *m_estimate = nullptr;  // the speed and the time left, or nothing
    QPushButton *m_stop = nullptr;
    QPushButton *m_pause = nullptr;
    QPushButton *m_pauseAll = nullptr;
    QVBoxLayout *m_waitingLayout = nullptr;

    QList<Sample> m_samples;
    qint64 m_bytesTotal = 0;
    std::chrono::steady_clock::time_point m_lastEstimate{};
    bool m_gateOpen = true;  // the next possible estimate is computed at once
};
