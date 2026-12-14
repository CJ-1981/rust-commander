#include <QDir>
#include <QFileInfo>
#include <QStorageInfo>
#include <QTemporaryDir>
#include <QTest>

#include "app/Settings.h"
#include "helpers.h"
#include "ops/Shell.h"

class TestShell : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void listsVolumes();
    void knowsFreeSpace();
    void findsATerminal();
    void theKnownTerminalsAreOfferedAndTheChoiceIsStored();
    void theStoredChoiceIsUsedAndAnAbsentOneFallsBack();

private:
    QTemporaryDir m_settings;
};

void TestShell::initTestCase()
{
    QVERIFY(m_settings.isValid());
    Settings::storeIn(m_settings.path());
}

void TestShell::init()
{
    Settings::values().clear();
}

void TestShell::listsVolumes()
{
    const QList<Shell::Volume> volumes = Shell::volumes();
    QVERIFY(!volumes.isEmpty());
    for (const Shell::Volume &volume : volumes) {
        QVERIFY(!volume.root.isEmpty());
        QVERIFY(!volume.name.isEmpty());
        QVERIFY(volume.bytesTotal > 0);
        QVERIFY(volume.bytesFree >= 0);
    }

    // The volume the temporary folder is on is among them.
    QTemporaryDir temp;
    const QString root = QDir::cleanPath(QStorageInfo(temp.path()).rootPath());
    bool found = false;
    for (const Shell::Volume &volume : volumes) {
        if (QDir::cleanPath(QDir::fromNativeSeparators(volume.root)) == root) {
            found = true;
        }
    }
    QVERIFY2(found, qPrintable(root));
}

void TestShell::knowsFreeSpace()
{
    QTemporaryDir temp;
    QVERIFY(Shell::freeBytes(temp.path()) > 0);
    QCOMPARE(Shell::freeBytes(QString()), qint64(-1));
}

void TestShell::findsATerminal()
{
    // Only the command is asked for: starting one would open a window.
    QTemporaryDir temp;
    QString program;
    QStringList arguments;
    QVERIFY(Shell::terminalCommand(temp.path(), &program, &arguments));
    QVERIFY(!program.isEmpty());
    QVERIFY(!Shell::terminalCommand(temp.path() + "/no-such-folder", &program, &arguments));
    // A file is not a folder to start in.
    QVERIFY(writeFile(temp.path() + "/file.txt", "x"));
    QVERIFY(!Shell::terminalCommand(temp.path() + "/file.txt", &program, &arguments));
}

void TestShell::theKnownTerminalsAreOfferedAndTheChoiceIsStored()
{
    const QList<Shell::TerminalChoice> choices = Shell::terminalChoices();
#if defined(Q_OS_MACOS)
    QVERIFY(!choices.isEmpty());
    QCOMPARE(choices.first().id, QStringLiteral("com.apple.Terminal"));
    QCOMPARE(choices.first().name, QStringLiteral("Terminal"));
#elif defined(Q_OS_WIN)
    QVERIFY(!choices.isEmpty());
    bool hasCmd = false;
    for (const auto &c : choices) {
        if (c.id == QStringLiteral("cmd"))
            hasCmd = true;
    }
    QVERIFY(hasCmd);
#endif
    Settings::setTerminalApp(QStringLiteral("com.googlecode.iterm2"));
    QCOMPARE(Settings::terminalApp(), QStringLiteral("com.googlecode.iterm2"));
    Settings::setTerminalApp(QString());
    QVERIFY(Settings::terminalApp().isEmpty());
}

void TestShell::theStoredChoiceIsUsedAndAnAbsentOneFallsBack()
{
    QTemporaryDir temp;
    QString program;
    QStringList arguments;

    // Nothing stored -> platform default.
    QVERIFY(Shell::terminalCommand(temp.path(), &program, &arguments));
#if defined(Q_OS_MACOS)
    QCOMPARE(program, QStringLiteral("open"));
    QCOMPARE(arguments, (QStringList{QStringLiteral("-a"), QStringLiteral("Terminal"), temp.path()}));

    // Stored absent id -> falls back to platform default.
    Settings::setTerminalApp(QStringLiteral("com.example.NoSuchTerminal"));
    QVERIFY(Shell::terminalCommand(temp.path(), &program, &arguments));
    QCOMPARE(program, QStringLiteral("open"));
    QCOMPARE(arguments, (QStringList{QStringLiteral("-a"), QStringLiteral("Terminal"), temp.path()}));

    // If a known third-party terminal is installed on this machine, verify open -b <id>.
    const auto choices = Shell::terminalChoices();
    for (const auto &c : choices) {
        if (c.id != QStringLiteral("com.apple.Terminal")) {
            Settings::setTerminalApp(c.id);
            QVERIFY(Shell::terminalCommand(temp.path(), &program, &arguments));
            QCOMPARE(program, QStringLiteral("open"));
            QCOMPARE(arguments, (QStringList{QStringLiteral("-b"), c.id, temp.path()}));
            break;
        }
    }
#elif defined(Q_OS_WIN)
    Settings::setTerminalApp(QStringLiteral("cmd"));
    QVERIFY(Shell::terminalCommand(temp.path(), &program, &arguments));
    QCOMPARE(program, QStringLiteral("cmd.exe"));

    Settings::setTerminalApp(QStringLiteral("no-such-terminal"));
    QVERIFY(Shell::terminalCommand(temp.path(), &program, &arguments));
    QVERIFY(!program.isEmpty());
#endif
}

QTEST_MAIN(TestShell)
#include "shell.moc"
