#include "OperationsWindow.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLocale>
#include <QProgressBar>
#include <QPushButton>
#include <QVBoxLayout>

#include <QCoreApplication>
#include <QKeySequence>

#include <chrono>

namespace {

using namespace std::chrono_literals;

constexpr auto kEstimateSpread = 1000ms;  // samples this far apart make an estimate
constexpr auto kEstimateEvery = 500ms;    // the line is recomputed at most twice a second
constexpr auto kSampleKeep = 6000ms;      // samples older than this drop off the ring

QString tr(const char *text)
{
    return QCoreApplication::translate("OperationsWindow", text);
}

// Bytes per second, said the way the file lists say sizes.
QString speedText(qint64 bytesPerSecond)
{
    return QLocale::system().formattedDataSize(bytesPerSecond, 1,
                                               QLocale::DataSizeTraditionalFormat);
}

// About how long is left, coarse on purpose: it is a guess already.
QString timeLeftText(qint64 seconds)
{
    if (seconds >= 3600) {
        return tr("%1 h %2 min").arg(seconds / 3600).arg((seconds % 3600) / 60);
    }
    if (seconds >= 60) {
        return tr("%1 min %2 s").arg(seconds / 60).arg(seconds % 60);
    }
    return tr("%1 s").arg(qMax(1, static_cast<int>(seconds)));
}

}  // namespace

OperationsWindow::OperationsWindow(QWidget *parent)
    : QWidget(parent)
{
    // A window of its own, not a pane inside its parent: it can be shown,
    // closed and shown again on its own, whatever the parent's state is.
    setWindowFlags(Qt::Window);
    setWindowTitle(tr("Operations"));
    setMinimumWidth(360);

    auto *layout = new QVBoxLayout(this);

    // The running job's row.
    auto *running = new QWidget(this);
    running->setObjectName("runningRow");
    auto *runningLayout = new QVBoxLayout(running);
    runningLayout->setContentsMargins(0, 0, 0, 0);
    m_title = new QLabel(running);
    m_title->setObjectName("titleLabel");
    m_file = new QLabel(running);
    m_file->setObjectName("fileLabel");
    m_bar = new QProgressBar(running);
    m_bar->setRange(0, 1000);
    // Hidden until a report with work arrives: a job that reports nothing
    // (a move to the Trash) is listed without a bar, and none is invented.
    m_bar->hide();
    m_estimate = new QLabel(running);
    m_estimate->setObjectName("estimateLabel");
    auto *buttons = new QWidget(running);
    auto *buttonsLayout = new QHBoxLayout(buttons);
    buttonsLayout->setContentsMargins(0, 0, 0, 0);
    m_stop = new QPushButton(tr("Stop"), buttons);
    m_pause = new QPushButton(tr("Pause"), buttons);
    m_pauseAll = new QPushButton(tr("Pause all"), buttons);
    buttonsLayout->addWidget(m_stop);
    buttonsLayout->addWidget(m_pause);
    buttonsLayout->addWidget(m_pauseAll);
    buttonsLayout->addStretch();
    runningLayout->addWidget(m_title);
    runningLayout->addWidget(m_file);
    runningLayout->addWidget(m_bar);
    runningLayout->addWidget(m_estimate);
    runningLayout->addWidget(buttons);
    layout->addWidget(running);

    // The waiting jobs, oldest first, one Cancel per row.
    m_waitingLayout = new QVBoxLayout;
    layout->addLayout(m_waitingLayout);
    layout->addStretch();

    connect(m_stop, &QPushButton::clicked, this, &OperationsWindow::stopClicked);
    connect(m_pause, &QPushButton::clicked, this, &OperationsWindow::pauseClicked);
    connect(m_pauseAll, &QPushButton::clicked, this, &OperationsWindow::pauseAllClicked);
}

void OperationsWindow::jobStarted(const QString &title, bool held, bool holdAll)
{
    m_title->setText(title);
    m_file->setText(title);  // no file is at work yet
    m_bar->hide();
    m_bar->setValue(0);
    m_samples.clear();
    m_bytesTotal = 0;
    m_gateOpen = true;
    m_estimate->clear();
    setHoldState(held, holdAll);
}

void OperationsWindow::jobUpdate(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                                 const QString &file, bool held, bool holdAll)
{
    m_file->setText(file);
    if (total > 0) {
        m_bar->show();
        m_bar->setValue(int(qMin<qint64>(done * 1000 / total, 1000)));
    }
    setHoldState(held, holdAll);
    m_bytesTotal = bytesTotal;
    refreshEstimate(held, bytesDone, bytesTotal);
}

void OperationsWindow::jobEnded()
{
    m_title->clear();
    m_file->clear();
    m_bar->hide();
    m_bar->setValue(0);
    m_samples.clear();
    m_gateOpen = true;
    m_estimate->clear();
}

void OperationsWindow::setWaiting(const QList<OperationRunner::WaitingJob> &jobs)
{
    // Taken out of the window's children at once (a dropped row must not be
    // listed a moment longer), but deleteLater, never delete: this can run
    // inside a Cancel button's own clicked signal, and deleting a widget
    // while it emits is undefined.
    while (QLayoutItem *item = m_waitingLayout->takeAt(0)) {
        if (QWidget *row = item->widget()) {
            row->hide();
            row->setParent(nullptr);
            row->deleteLater();
        }
        delete item;
    }
    for (const OperationRunner::WaitingJob &job : jobs) {
        auto *row = new QWidget(this);
        row->setObjectName("waitingRow");
        auto *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        auto *title = new QLabel(job.title, row);
        auto *cancel = new QPushButton(tr("Cancel"), row);
        rowLayout->addWidget(title, 1);
        rowLayout->addWidget(cancel);
        connect(cancel, &QPushButton::clicked, this,
                [this, id = job.id] { emit cancelClicked(id); });
        m_waitingLayout->addWidget(row);
    }
}

// The texts follow the hold flags at once: while a job is held no report may
// come, so nothing else would carry the change to the buttons.
void OperationsWindow::setHoldState(bool held, bool holdAll)
{
    m_pause->setText(held ? tr("Resume") : tr("Pause"));
    m_pauseAll->setText(holdAll ? tr("Resume all") : tr("Pause all"));
}

// Esc closes the window as the close button does: hidden, the work goes on.
void OperationsWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->matches(QKeySequence::Cancel)) {
        close();
        return;
    }
    QWidget::keyPressEvent(event);
}

// The speed comes from a few seconds of samples, the time left from what is
// still to do over that speed. No timer: every report is one step, and the
// gate in it keeps the line from being recomputed more than twice a second.
void OperationsWindow::refreshEstimate(bool held, qint64 bytesDone, qint64 bytesTotal)
{
    // A held job reports nothing new; its idle time must not read as speed.
    if (held) {
        m_samples.clear();
        m_estimate->clear();
        m_gateOpen = true;
        return;
    }
    // Without a bytes total there is nothing to estimate with, and none is
    // invented (a job to the Trash, a folder counted in units alone).
    if (bytesTotal <= 0) {
        m_estimate->clear();
        m_gateOpen = true;
        return;
    }
    const auto now = std::chrono::steady_clock::now();
    m_samples.append({now, bytesDone});
    while (m_samples.size() > 2 && now - m_samples.first().when > kSampleKeep) {
        m_samples.removeFirst();
    }
    // At least two samples spread over about a second say enough to guess.
    const bool enough = m_samples.size() >= 2 && now - m_samples.first().when >= kEstimateSpread;
    if (!enough) {
        m_estimate->clear();
        m_gateOpen = true;
        return;
    }
    if (!m_gateOpen && now - m_lastEstimate < kEstimateEvery) {
        return;  // the line keeps its last figure, which is never stale by much
    }
    const qint64 span = std::chrono::duration_cast<std::chrono::milliseconds>(
                                m_samples.constLast().when - m_samples.constFirst().when)
                                .count();
    const qint64 bytes = m_samples.constLast().bytes - m_samples.constFirst().bytes;
    if (span <= 0 || bytes <= 0) {
        m_estimate->clear();
        return;
    }
    const qint64 speed = bytes * 1000 / span;
    const qint64 left = qMax<qint64>(0, (bytesTotal - bytesDone)) * 1000 / speed;
    m_estimate->setText(tr("%1/s, about %2 left").arg(speedText(speed), timeLeftText(left / 1000)));
    m_lastEstimate = now;
    m_gateOpen = false;
}
