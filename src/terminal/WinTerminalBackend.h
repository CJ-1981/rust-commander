#pragma once

#include "TerminalBackend.h"

#include <QProcess>

// Windows terminal backend using QProcess (cmd.exe / powershell.exe).
class WinTerminalBackend : public TerminalBackend
{
    Q_OBJECT

public:
    explicit WinTerminalBackend(QObject *parent = nullptr);
    ~WinTerminalBackend() override;

    bool start(const QString &workingDir, int cols, int rows) override;
    void write(const QByteArray &data) override;
    void resize(int cols, int rows) override;
    void stop() override;
    bool isRunning() const override;
    QString shellName() const override;

private:
    QProcess *m_process = nullptr;
    QString m_shellName;
};
