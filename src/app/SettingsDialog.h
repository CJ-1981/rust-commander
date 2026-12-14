#pragma once

#include <QDialog>
#include <QKeySequence>
#include <QString>
#include <QStringList>
#include <QVector>

#include <functional>

class Dialogs;
class MainWindow;
class QAction;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

class SettingsDialog : public QDialog {
    Q_OBJECT

public:
    enum Page {
        Appearance = 0,
        Files,
        Updates,
        Terminal,
        Shortcuts,
    };

    struct Row {
        QString label;
        QStringList words;
        Page page;
        std::function<QWidget *()> make;
    };

    explicit SettingsDialog(MainWindow &window, Dialogs *dialogs = nullptr, QWidget *parent = nullptr);

    void openAndRaise();

    static QVector<const Row *> matches(const QVector<Row> &rows, const QString &typed);
    const QVector<Row> &rows() const { return m_rows; }

    // Public seam for tests to apply a captured shortcut directly.
    bool applyShortcutOverride(QAction *action, const QKeySequence &seq);
    void resetShortcut(QAction *action);
    void resetAllShortcuts();

    QLineEdit *searchField() const { return m_search; }
    QStackedWidget *pageStack() const { return m_stack; }
    QLabel *nothingMatchesLabel() const { return m_nothingMatches; }

protected:
    void keyPressEvent(QKeyEvent *event) override;

private:
    class CaptureStrip;

    void buildRows();
    void rebuildPages();
    void applyFilter(const QString &text);
    void rebuildShortcutsPage();
    bool isFixedKey(const QKeySequence &seq, QString *reason) const;
    void tellUser(const QString &title, const QString &body);

    MainWindow &m_window;
    Dialogs *m_dialogs = nullptr;
    QVector<Row> m_rows;

    QLineEdit *m_search = nullptr;
    QListWidget *m_nav = nullptr;
    QStackedWidget *m_stack = nullptr;
    QLabel *m_nothingMatches = nullptr;

    QWidget *m_shortcutPage = nullptr;
    QVBoxLayout *m_shortcutRowsLayout = nullptr;
    CaptureStrip *m_captureStrip = nullptr;
    QPushButton *m_resetAllBtn = nullptr;
    QAction *m_capturingAction = nullptr;
};
