#include "TerminalBackend.h"

#ifdef Q_OS_WIN
#include "WinTerminalBackend.h"
#else
#include "PtyBackend.h"
#endif

std::unique_ptr<TerminalBackend> TerminalBackend::create(QObject *parent)
{
#ifdef Q_OS_WIN
    return std::make_unique<WinTerminalBackend>(parent);
#else
    return std::make_unique<PtyBackend>(parent);
#endif
}
