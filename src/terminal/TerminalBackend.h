#pragma once

#include <QByteArray>
#include <QObject>
#include <QString>
#include <memory>

// Abstract interface for an interactive terminal shell backend (POSIX PTY or Windows ConPTY/QProcess).
class TerminalBackend : public QObject
{
    Q_OBJECT

public:
    explicit TerminalBackend(QObject *parent = nullptr)
        : QObject(parent)
    {
    }
    ~TerminalBackend() override = default;

    virtual bool start(const QString &workingDir, int cols, int rows) = 0;
    virtual void write(const QByteArray &data) = 0;
    virtual void resize(int cols, int rows) = 0;
    virtual void stop() = 0;
    virtual bool isRunning() const = 0;
    virtual QString shellName() const = 0;

    static std::unique_ptr<TerminalBackend> create(QObject *parent = nullptr);

signals:
    void outputReceived(const QByteArray &data);
    void processExited(int exitCode);
    void currentDirectoryChanged(const QString &path);
};
