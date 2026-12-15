#include "terminal/TerminalWidget.h"
#include "app/MainWindow.h"
#include "app/Settings.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QSplitter>
#include <QTemporaryDir>
#include <QTest>
#include <QTextCursor>

class TerminalWidgetTest : public QObject
{
    Q_OBJECT

private slots:
    void keyForwardingAndClipboard()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        TerminalWidget term;
        term.resize(640, 240);
        term.show();
        term.ensureStarted(dir.path());
        QVERIFY(term.isRunning());

        // Ctrl+C should not crash and should keep shell running
        QKeyEvent ctrlC(QEvent::KeyPress, Qt::Key_C, Qt::ControlModifier);
        term.sendKeyEvent(&ctrlC);
        QVERIFY(term.isRunning());

        // Copy selection to clipboard
        term.view()->setPlainText(QStringLiteral("sample terminal output"));
        QTextCursor c = term.view()->textCursor();
        c.select(QTextCursor::Document);
        term.view()->setTextCursor(c);
        term.copySelection();
        QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("sample terminal output"));

        term.stop();
        QVERIFY(!term.isRunning());
    }

    void mainWindowToggleAndDockSwitch()
    {
        QTemporaryDir tmp;
        QVERIFY(tmp.isValid());
        Settings::storeIn(tmp.path() + QStringLiteral("/settings.ini"));
        Settings::setTerminalPaneVisible(false);
        Settings::setTerminalPanePosition(QStringLiteral("Bottom"));

        MainWindow win;
        win.resize(1000, 700);
        win.show();
        QVERIFY(win.terminalPane() != nullptr);
        QVERIFY(!win.terminalPane()->isVisible());
        QVERIFY(!win.terminalPane()->isRunning());

        // Toggle on -> lazy spawn
        win.actions().toggleTerminalPane->trigger();
        QVERIFY(win.terminalPane()->isVisible());
        QVERIFY(win.terminalPane()->isRunning());
        QVERIFY(Settings::terminalPaneVisible());

        // Toggle off -> hidden, shell stays alive
        win.actions().toggleTerminalPane->trigger();
        QVERIFY(!win.terminalPane()->isVisible());
        QVERIFY(win.terminalPane()->isRunning());
        QVERIFY(!Settings::terminalPaneVisible());

        win.close();
        QVERIFY(!win.terminalPane()->isRunning());
    }
};

QTEST_MAIN(TerminalWidgetTest)
#include "terminal_widget.moc"
