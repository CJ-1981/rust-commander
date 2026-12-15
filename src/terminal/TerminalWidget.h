#pragma once

#include "TerminalBackend.h"

#include <QPlainTextEdit>
#include <QTextCharFormat>
#include <QWidget>
#include <memory>

class QLabel;
class QToolButton;

// Embedded terminal pane widget with header toolbar, ANSI/VT100 viewport, and backend lifecycle.
class TerminalWidget : public QWidget
{
    Q_OBJECT

public:
    explicit TerminalWidget(QWidget *parent = nullptr);
    ~TerminalWidget() override;

    void ensureStarted(const QString &initialDir);
    void cdTo(const QString &dir);
    void stop();
    bool isRunning() const;

    void setSyncEnabled(bool enabled);
    bool isSyncEnabled() const;
    void setDockPositionLabel(bool isRight);
    void applyTheme();

    TerminalBackend *backend() const { return m_backend.get(); }
    QPlainTextEdit *view() const { return m_view; }

    // Exposed for testing key/clipboard forwarding
    void sendKeyEvent(QKeyEvent *event);
    void copySelection();
    void pasteClipboard();

signals:
    void closeRequested();
    void dockPositionToggleRequested();
    void syncToggled(bool enabled);

protected:
    bool eventFilter(QObject *obj, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void setupUi();
    void appendOutput(const QByteArray &data);
    void processCsiSequence(const QByteArray &params, char finalByte);
    void processSgr(const QByteArray &params);
    void updateTerminalSize();
    void focusTerminal();

    std::unique_ptr<TerminalBackend> m_backend;
    QLabel *m_titleLabel = nullptr;
    QToolButton *m_syncBtn = nullptr;
    QToolButton *m_dockBtn = nullptr;
    QToolButton *m_clearBtn = nullptr;
    QToolButton *m_closeBtn = nullptr;
    QPlainTextEdit *m_view = nullptr;

    QString m_lastSyncedDir;
    QTextCharFormat m_currentFormat;

    enum class ParseState {
        Normal,
        Escape,
        Csi,
        Osc,
        OscEscape
    };
    ParseState m_parseState = ParseState::Normal;
    QByteArray m_escBuffer;
};
