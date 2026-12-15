#include "PtyBackend.h"

#include <QFileInfo>
#include <QThread>

#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/wait.h>
#include <unistd.h>

#if defined(__APPLE__)
#include <util.h>
#else
#include <pty.h>
#endif

namespace {

QString resolveDefaultShell()
{
    const char *envShell = std::getenv("SHELL");
    if (envShell && envShell[0] != '\0')
        return QString::fromLocal8Bit(envShell);
    return QStringLiteral("/bin/sh");
}

} // namespace

PtyBackend::PtyBackend(QObject *parent)
    : TerminalBackend(parent)
{
}

PtyBackend::~PtyBackend()
{
    stop();
}

bool PtyBackend::start(const QString &workingDir, int cols, int rows)
{
    if (isRunning())
        stop();

    struct winsize ws {};
    ws.ws_col = static_cast<unsigned short>(qMax(1, cols));
    ws.ws_row = static_cast<unsigned short>(qMax(1, rows));

    int masterFd = -1;
    int slaveFd = -1;
    if (::openpty(&masterFd, &slaveFd, nullptr, nullptr, &ws) != 0)
        return false;

    const QString shellPath = resolveDefaultShell();
    m_shellName = QFileInfo(shellPath).fileName();
    const QByteArray shellBytes = shellPath.toLocal8Bit();
    const QByteArray dirBytes = workingDir.toLocal8Bit();

    pid_t pid = ::fork();
    if (pid < 0) {
        ::close(masterFd);
        ::close(slaveFd);
        return false;
    }

    if (pid == 0) {
        ::close(masterFd);
        ::setsid();
#ifdef TIOCSCTTY
        ::ioctl(slaveFd, TIOCSCTTY, 0);
#endif
        ::dup2(slaveFd, STDIN_FILENO);
        ::dup2(slaveFd, STDOUT_FILENO);
        ::dup2(slaveFd, STDERR_FILENO);
        if (slaveFd > STDERR_FILENO)
            ::close(slaveFd);

        if (!dirBytes.isEmpty())
            ::chdir(dirBytes.constData());

        ::setenv("TERM", "xterm-256color", 1);

        char *argv[] = {const_cast<char *>(shellBytes.constData()), nullptr};
        ::execvp(shellBytes.constData(), argv);
        ::_exit(127);
    }

    // Parent process
    ::close(slaveFd);

    int flags = ::fcntl(masterFd, F_GETFL, 0);
    if (flags >= 0)
        ::fcntl(masterFd, F_SETFL, flags | O_NONBLOCK);
    ::fcntl(masterFd, F_SETFD, FD_CLOEXEC);

    m_masterFd = masterFd;
    m_childPid = pid;
    m_notifier = new QSocketNotifier(m_masterFd, QSocketNotifier::Read, this);
    connect(m_notifier, &QSocketNotifier::activated, this, &PtyBackend::onReadyRead);

    return true;
}

void PtyBackend::write(const QByteArray &data)
{
    if (m_masterFd < 0 || data.isEmpty())
        return;

    const char *ptr = data.constData();
    qsizetype remaining = data.size();
    while (remaining > 0) {
        ssize_t written = ::write(m_masterFd, ptr, static_cast<size_t>(remaining));
        if (written > 0) {
            ptr += written;
            remaining -= written;
        } else if (written < 0 && errno == EINTR) {
            continue;
        } else {
            break;
        }
    }
}

void PtyBackend::resize(int cols, int rows)
{
    if (m_masterFd < 0)
        return;

    struct winsize ws {};
    ws.ws_col = static_cast<unsigned short>(qMax(1, cols));
    ws.ws_row = static_cast<unsigned short>(qMax(1, rows));
    ::ioctl(m_masterFd, TIOCSWINSZ, &ws);
}

void PtyBackend::stop()
{
    if (m_notifier) {
        m_notifier->setEnabled(false);
        delete m_notifier;
        m_notifier = nullptr;
    }

    if (m_masterFd >= 0) {
        ::close(m_masterFd);
        m_masterFd = -1;
    }

    if (m_childPid > 0) {
        const pid_t pid = m_childPid;
        m_childPid = -1;

        ::kill(pid, SIGHUP);
        int status = 0;
        bool reaped = false;
        for (int i = 0; i < 30; ++i) {
            pid_t r = ::waitpid(pid, &status, WNOHANG);
            if (r == pid || r < 0) {
                reaped = true;
                break;
            }
            QThread::msleep(10);
        }
        if (!reaped) {
            ::kill(pid, SIGTERM);
            for (int i = 0; i < 20; ++i) {
                pid_t r = ::waitpid(pid, &status, WNOHANG);
                if (r == pid || r < 0) {
                    reaped = true;
                    break;
                }
                QThread::msleep(10);
            }
        }
        if (!reaped) {
            ::kill(pid, SIGKILL);
            ::waitpid(pid, &status, 0);
        }
    }
}

bool PtyBackend::isRunning() const
{
    return m_childPid > 0 && m_masterFd >= 0;
}

QString PtyBackend::shellName() const
{
    return m_shellName;
}

void PtyBackend::onReadyRead()
{
    if (m_masterFd < 0)
        return;

    char buf[4096];
    QByteArray collected;
    for (;;) {
        ssize_t n = ::read(m_masterFd, buf, sizeof(buf));
        if (n > 0) {
            collected.append(buf, static_cast<qsizetype>(n));
        } else if (n == 0) {
            if (!collected.isEmpty())
                emit outputReceived(collected);
            cleanupProcess(true, 0);
            return;
        } else {
            if (errno == EAGAIN || errno == EWOULDBLOCK)
                break;
            if (errno == EINTR)
                continue;
            if (!collected.isEmpty())
                emit outputReceived(collected);
            cleanupProcess(true, 0);
            return;
        }
    }

    if (!collected.isEmpty())
        emit outputReceived(collected);
}

void PtyBackend::cleanupProcess(bool emitExit, int fallbackCode)
{
    if (m_notifier) {
        m_notifier->setEnabled(false);
        delete m_notifier;
        m_notifier = nullptr;
    }
    if (m_masterFd >= 0) {
        ::close(m_masterFd);
        m_masterFd = -1;
    }

    int exitCode = fallbackCode;
    if (m_childPid > 0) {
        int status = 0;
        pid_t r = ::waitpid(m_childPid, &status, WNOHANG);
        if (r == m_childPid && WIFEXITED(status))
            exitCode = WEXITSTATUS(status);
        m_childPid = -1;
    }

    if (emitExit)
        emit processExited(exitCode);
}
