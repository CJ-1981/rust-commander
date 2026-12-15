#include "WinTerminalBackend.h"

#include <QFileInfo>
#include <QProcessEnvironment>

WinTerminalBackend::WinTerminalBackend(QObject *parent)
    : TerminalBackend(parent)
{
}

WinTerminalBackend::~WinTerminalBackend()
{
    stop();
}

bool WinTerminalBackend::start(const QString &workingDir, int cols, int rows)
{
    Q_UNUSED(cols);
    Q_UNUSED(rows);

    if (isRunning())
        stop();

    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    QString shell = env.value(QStringLiteral("COMSPEC"), QStringLiteral("cmd.exe"));
    m_shellName = QFileInfo(shell).fileName();

    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::MergedChannels);
    if (!workingDir.isEmpty())
        m_process->setWorkingDirectory(workingDir);

    connect(m_process, &QProcess::readyReadStandardOutput, this, [this]() {
        if (m_process) {
            const QByteArray data = m_process->readAllStandardOutput();
            if (!data.isEmpty())
                emit outputReceived(data);
        }
    });

    connect(m_process, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus) {
        emit processExited(exitCode);
    });

    m_process->start(shell, {});
    if (!m_process->waitForStarted(3000)) {
        delete m_process;
        m_process = nullptr;
        return false;
    }

    return true;
}

void WinTerminalBackend::write(const QByteArray &data)
{
    if (m_process && m_process->state() == QProcess::Running && !data.isEmpty())
        m_process->write(data);
}

void WinTerminalBackend::resize(int cols, int rows)
{
    Q_UNUSED(cols);
    Q_UNUSED(rows);
}

void WinTerminalBackend::stop()
{
    if (!m_process)
        return;

    if (m_process->state() != QProcess::NotRunning) {
        m_process->terminate();
        if (!m_process->waitForFinished(500)) {
            m_process->kill();
            m_process->waitForFinished(500);
        }
    }
    delete m_process;
    m_process = nullptr;
}

bool WinTerminalBackend::isRunning() const
{
    return m_process && m_process->state() == QProcess::Running;
}

QString WinTerminalBackend::shellName() const
{
    return m_shellName;
}
