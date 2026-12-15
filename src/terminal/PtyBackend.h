#pragma once

#include "TerminalBackend.h"

#include <QSocketNotifier>
#include <sys/types.h>

// POSIX pseudo-terminal backend using openpty() and QSocketNotifier.
class PtyBackend : public TerminalBackend
{
    Q_OBJECT

public:
    explicit PtyBackend(QObject *parent = nullptr);
    ~PtyBackend() override;

    bool start(const QString &workingDir, int cols, int rows) override;
    void write(const QByteArray &data) override;
    void resize(int cols, int rows) override;
    void stop() override;
    bool isRunning() const override;
    QString shellName() const override;

private slots:
    void onReadyRead();

private:
    void cleanupProcess(bool emitExit, int exitCode);

    int m_masterFd = -1;
    pid_t m_childPid = -1;
    QSocketNotifier *m_notifier = nullptr;
    QString m_shellName;
};
