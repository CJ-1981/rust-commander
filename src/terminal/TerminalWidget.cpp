#include "TerminalWidget.h"
#include "../app/Theme.h"

#include <QClipboard>
#include <QFontDatabase>
#include <QFontMetricsF>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QResizeEvent>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

QColor ansiColor(int code, bool bright)
{
    static const QColor normal[8] = {
        QColor(0x00, 0x00, 0x00), // black
        QColor(0xcd, 0x31, 0x31), // red
        QColor(0x0d, 0xbc, 0x79), // green
        QColor(0xe5, 0xe5, 0x10), // yellow
        QColor(0x24, 0x72, 0xc8), // blue
        QColor(0xbc, 0x3f, 0xbc), // magenta
        QColor(0x11, 0xa8, 0xcd), // cyan
        QColor(0xe5, 0xe5, 0xe5), // white
    };
    static const QColor brightColors[8] = {
        QColor(0x66, 0x66, 0x66),
        QColor(0xf1, 0x4c, 0x4c),
        QColor(0x23, 0xd1, 0x8b),
        QColor(0xf5, 0xf5, 0x43),
        QColor(0x3b, 0x8e, 0xea),
        QColor(0xd6, 0x70, 0xd6),
        QColor(0x29, 0xb8, 0xdb),
        QColor(0xff, 0xff, 0xff),
    };
    if (code < 0 || code > 7)
        return QColor();
    return bright ? brightColors[code] : normal[code];
}

QString quotePosixPath(const QString &dir)
{
    QString escaped = dir;
    escaped.replace(QLatin1Char('\''), QStringLiteral("'\\''"));
    return QStringLiteral("'") + escaped + QStringLiteral("'");
}

} // namespace

TerminalWidget::TerminalWidget(QWidget *parent)
    : QWidget(parent)
    , m_backend(TerminalBackend::create(this))
{
    setupUi();
    applyTheme();

    connect(m_backend.get(), &TerminalBackend::outputReceived, this, &TerminalWidget::appendOutput);
    connect(m_backend.get(), &TerminalBackend::processExited, this, [this](int exitCode) {
        appendOutput(QStringLiteral("\r\n[Process exited with code %1]\r\n").arg(exitCode).toUtf8());
        if (m_titleLabel)
            m_titleLabel->setText(tr("Terminal (exited)"));
    });
}

TerminalWidget::~TerminalWidget()
{
    stop();
}

void TerminalWidget::setupUi()
{
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    auto *header = new QWidget(this);
    header->setObjectName(QStringLiteral("terminalHeader"));
    auto *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(8, 2, 4, 2);
    headerLayout->setSpacing(4);

    m_titleLabel = new QLabel(tr("Terminal"), header);
    headerLayout->addWidget(m_titleLabel);
    headerLayout->addStretch(1);

    m_syncBtn = new QToolButton(header);
    m_syncBtn->setText(tr("Sync"));
    m_syncBtn->setToolTip(tr("Sync directory with active pane"));
    m_syncBtn->setCheckable(true);
    m_syncBtn->setChecked(true);
    m_syncBtn->setAutoRaise(true);
    connect(m_syncBtn, &QToolButton::toggled, this, &TerminalWidget::syncToggled);
    headerLayout->addWidget(m_syncBtn);

    m_dockBtn = new QToolButton(header);
    m_dockBtn->setText(tr("Right"));
    m_dockBtn->setToolTip(tr("Switch terminal dock position (Bottom / Right)"));
    m_dockBtn->setAutoRaise(true);
    connect(m_dockBtn, &QToolButton::clicked, this, &TerminalWidget::dockPositionToggleRequested);
    headerLayout->addWidget(m_dockBtn);

    m_clearBtn = new QToolButton(header);
    m_clearBtn->setText(tr("Clear"));
    m_clearBtn->setToolTip(tr("Clear terminal output"));
    m_clearBtn->setAutoRaise(true);
    connect(m_clearBtn, &QToolButton::clicked, this, [this]() {
        m_view->clear();
    });
    headerLayout->addWidget(m_clearBtn);

    m_closeBtn = new QToolButton(header);
    m_closeBtn->setText(QStringLiteral("×"));
    m_closeBtn->setToolTip(tr("Hide terminal pane"));
    m_closeBtn->setAutoRaise(true);
    connect(m_closeBtn, &QToolButton::clicked, this, &TerminalWidget::closeRequested);
    headerLayout->addWidget(m_closeBtn);

    root->addWidget(header);

    m_view = new QPlainTextEdit(this);
    m_view->setReadOnly(true);
    m_view->setMaximumBlockCount(5000);
    m_view->setUndoRedoEnabled(false);
    m_view->setLineWrapMode(QPlainTextEdit::NoWrap);
    m_view->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    m_view->installEventFilter(this);

    QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    mono.setPointSize(12);
    m_view->setFont(mono);

    root->addWidget(m_view, 1);
    setFocusProxy(m_view);
}

void TerminalWidget::applyTheme()
{
    QPalette p = QGuiApplication::palette();
    p.setColor(QPalette::Highlight, Theme::accent());
    m_view->setPalette(p);
}

void TerminalWidget::ensureStarted(const QString &initialDir)
{
    if (isRunning())
        return;

    m_lastSyncedDir = initialDir;
    const QFontMetricsF fm(m_view->font());
    const int cols = qMax(20, static_cast<int>(m_view->viewport()->width() / qMax(1.0, fm.horizontalAdvance(QLatin1Char('M')))));
    const int rows = qMax(5, static_cast<int>(m_view->viewport()->height() / qMax(1.0, fm.height())));

    if (m_backend->start(initialDir, cols, rows)) {
        const QString shell = m_backend->shellName();
        m_titleLabel->setText(shell.isEmpty() ? tr("Terminal") : tr("Terminal — %1").arg(shell));
    }
    focusTerminal();
}

void TerminalWidget::cdTo(const QString &dir)
{
    if (!isRunning() || dir.isEmpty() || dir == m_lastSyncedDir)
        return;

    m_lastSyncedDir = dir;
#ifdef Q_OS_WIN
    QString quoted = dir;
    quoted.replace(QLatin1Char('"'), QStringLiteral("\"\""));
    const QByteArray cmd = QStringLiteral("cd /d \"%1\"\r\n").arg(quoted).toUtf8();
#else
    const QByteArray cmd = QStringLiteral("cd %1\n").arg(quotePosixPath(dir)).toUtf8();
#endif
    m_backend->write(cmd);
}

void TerminalWidget::stop()
{
    if (m_backend)
        m_backend->stop();
}

bool TerminalWidget::isRunning() const
{
    return m_backend && m_backend->isRunning();
}

void TerminalWidget::setSyncEnabled(bool enabled)
{
    if (m_syncBtn && m_syncBtn->isChecked() != enabled)
        m_syncBtn->setChecked(enabled);
}

bool TerminalWidget::isSyncEnabled() const
{
    return m_syncBtn && m_syncBtn->isChecked();
}

void TerminalWidget::setDockPositionLabel(bool isRight)
{
    if (m_dockBtn)
        m_dockBtn->setText(isRight ? tr("Bottom") : tr("Right"));
}

void TerminalWidget::focusTerminal()
{
    if (m_view)
        m_view->setFocus(Qt::OtherFocusReason);
}

void TerminalWidget::copySelection()
{
    if (!m_view)
        return;
    const QString selected = m_view->textCursor().selectedText();
    if (!selected.isEmpty()) {
        QString normalized = selected;
        normalized.replace(QChar(0x2029), QLatin1Char('\n'));
        QGuiApplication::clipboard()->setText(normalized);
    }
}

void TerminalWidget::pasteClipboard()
{
    if (!isRunning())
        return;
    const QString text = QGuiApplication::clipboard()->text();
    if (!text.isEmpty())
        m_backend->write(text.toUtf8());
}

void TerminalWidget::sendKeyEvent(QKeyEvent *event)
{
    if (!event)
        return;

    const Qt::KeyboardModifiers mods = event->modifiers();
    const int key = event->key();

#ifdef Q_OS_MAC
    // On macOS, Qt::ControlModifier is Cmd, Qt::MetaModifier is physical Ctrl.
    const bool isCtrl = mods.testFlag(Qt::MetaModifier) || mods.testFlag(Qt::ControlModifier);
    const bool isCopy = (mods.testFlag(Qt::ControlModifier) && key == Qt::Key_C && m_view->textCursor().hasSelection());
    const bool isPaste = (mods.testFlag(Qt::ControlModifier) && key == Qt::Key_V);
#else
    const bool isCtrl = mods.testFlag(Qt::ControlModifier);
    const bool isCopy = (mods.testFlag(Qt::ControlModifier) && mods.testFlag(Qt::ShiftModifier) && key == Qt::Key_C);
    const bool isPaste = (mods.testFlag(Qt::ControlModifier) && mods.testFlag(Qt::ShiftModifier) && key == Qt::Key_V);
#endif

    if (isCopy) {
        copySelection();
        return;
    }
    if (isPaste) {
        pasteClipboard();
        return;
    }

    if (!isRunning())
        return;

    if (isCtrl && key >= Qt::Key_A && key <= Qt::Key_Z) {
        const char ctrlChar = static_cast<char>(key - Qt::Key_A + 1);
        m_backend->write(QByteArray(1, ctrlChar));
        return;
    }

    switch (key) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        m_backend->write(QByteArrayLiteral("\r"));
        return;
    case Qt::Key_Backspace:
        m_backend->write(QByteArrayLiteral("\x7f"));
        return;
    case Qt::Key_Tab:
        m_backend->write(QByteArrayLiteral("\t"));
        return;
    case Qt::Key_Escape:
        m_backend->write(QByteArrayLiteral("\x1b"));
        return;
    case Qt::Key_Up:
        m_backend->write(QByteArrayLiteral("\x1b[A"));
        return;
    case Qt::Key_Down:
        m_backend->write(QByteArrayLiteral("\x1b[B"));
        return;
    case Qt::Key_Right:
        m_backend->write(QByteArrayLiteral("\x1b[C"));
        return;
    case Qt::Key_Left:
        m_backend->write(QByteArrayLiteral("\x1b[D"));
        return;
    case Qt::Key_Home:
        m_backend->write(QByteArrayLiteral("\x1b[H"));
        return;
    case Qt::Key_End:
        m_backend->write(QByteArrayLiteral("\x1b[F"));
        return;
    case Qt::Key_Delete:
        m_backend->write(QByteArrayLiteral("\x1b[3~"));
        return;
    default:
        break;
    }

    const QString text = event->text();
    if (!text.isEmpty())
        m_backend->write(text.toUtf8());
}

bool TerminalWidget::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == m_view && event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        sendKeyEvent(ke);
        return true;
    }
    return QWidget::eventFilter(obj, event);
}

void TerminalWidget::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    updateTerminalSize();
}

void TerminalWidget::updateTerminalSize()
{
    if (!isRunning() || !m_view)
        return;

    const QFontMetricsF fm(m_view->font());
    const qreal charW = qMax(1.0, fm.horizontalAdvance(QLatin1Char('M')));
    const qreal charH = qMax(1.0, fm.height());
    const int cols = qMax(20, static_cast<int>(m_view->viewport()->width() / charW));
    const int rows = qMax(5, static_cast<int>(m_view->viewport()->height() / charH));
    m_backend->resize(cols, rows);
}

void TerminalWidget::appendOutput(const QByteArray &data)
{
    QTextCursor cursor = m_view->textCursor();
    cursor.movePosition(QTextCursor::End);

    QByteArray textBuf;
    auto flushText = [&]() {
        if (!textBuf.isEmpty()) {
            cursor.insertText(QString::fromUtf8(textBuf), m_currentFormat);
            textBuf.clear();
        }
    };

    for (char ch : data) {
        switch (m_parseState) {
        case ParseState::Normal:
            if (ch == '\x1b') {
                flushText();
                m_parseState = ParseState::Escape;
                m_escBuffer.clear();
            } else if (ch == '\r') {
                flushText();
                cursor.movePosition(QTextCursor::StartOfBlock);
            } else if (ch == '\n') {
                flushText();
                cursor.movePosition(QTextCursor::EndOfBlock);
                cursor.insertBlock();
            } else if (ch == '\b') {
                flushText();
                if (!cursor.atBlockStart())
                    cursor.deletePreviousChar();
            } else if (ch == '\x07') {
                // Bell: ignore
            } else {
                textBuf.append(ch);
            }
            break;

        case ParseState::Escape:
            if (ch == '[') {
                m_parseState = ParseState::Csi;
                m_escBuffer.clear();
            } else if (ch == ']') {
                m_parseState = ParseState::Osc;
                m_escBuffer.clear();
            } else {
                m_parseState = ParseState::Normal;
            }
            break;

        case ParseState::Csi:
            if (ch >= 0x40 && ch <= 0x7E) {
                processCsiSequence(m_escBuffer, ch);
                m_parseState = ParseState::Normal;
                m_escBuffer.clear();
            } else {
                m_escBuffer.append(ch);
            }
            break;

        case ParseState::Osc:
            if (ch == '\x07') {
                m_parseState = ParseState::Normal;
                m_escBuffer.clear();
            } else if (ch == '\x1b') {
                m_parseState = ParseState::OscEscape;
            } else {
                m_escBuffer.append(ch);
            }
            break;

        case ParseState::OscEscape:
            m_parseState = ParseState::Normal;
            m_escBuffer.clear();
            break;
        }
    }

    flushText();
    m_view->setTextCursor(cursor);
    m_view->ensureCursorVisible();
}

void TerminalWidget::processCsiSequence(const QByteArray &params, char finalByte)
{
    if (finalByte == 'm') {
        processSgr(params);
    } else if (finalByte == 'K') {
        QTextCursor cursor = m_view->textCursor();
        cursor.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        cursor.removeSelectedText();
        m_view->setTextCursor(cursor);
    } else if (finalByte == 'J') {
        if (params == "2" || params == "3")
            m_view->clear();
    }
}

void TerminalWidget::processSgr(const QByteArray &params)
{
    if (params.isEmpty() || params == "0") {
        m_currentFormat = QTextCharFormat();
        return;
    }

    const QList<QByteArray> parts = params.split(';');
    for (const QByteArray &part : parts) {
        bool ok = false;
        const int code = part.toInt(&ok);
        if (!ok)
            continue;

        if (code == 0) {
            m_currentFormat = QTextCharFormat();
        } else if (code == 1) {
            m_currentFormat.setFontWeight(QFont::Bold);
        } else if (code == 22) {
            m_currentFormat.setFontWeight(QFont::Normal);
        } else if (code >= 30 && code <= 37) {
            m_currentFormat.setForeground(ansiColor(code - 30, false));
        } else if (code == 39) {
            m_currentFormat.clearForeground();
        } else if (code >= 40 && code <= 47) {
            m_currentFormat.setBackground(ansiColor(code - 40, false));
        } else if (code == 49) {
            m_currentFormat.clearBackground();
        } else if (code >= 90 && code <= 97) {
            m_currentFormat.setForeground(ansiColor(code - 90, true));
        } else if (code >= 100 && code <= 107) {
            m_currentFormat.setBackground(ansiColor(code - 100, true));
        }
    }
}
