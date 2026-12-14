#include "app/Dialogs.h"
#include "ops/OperationRunner.h"
#include "ops/Sftp.h"
#include "panels/FileModel.h"
#include "panels/PaneWidget.h"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest/QtTest>

class SftpTest : public QObject {
    Q_OBJECT

private slots:
    // AC-001: SftpPath::parse, toString, join, parentOf round-trip
    void pathParsingAndParent() {
        QVERIFY(Sftp::SftpPath::isSftpPath(QStringLiteral("sftp://example.com/var/log")));
        QVERIFY(Sftp::SftpPath::isSftpPath(QStringLiteral("SFTP://user@host:2222/data")));
        QVERIFY(!Sftp::SftpPath::isSftpPath(QStringLiteral("/local/path")));

        const auto p1 = Sftp::SftpPath::parse(QStringLiteral("sftp://alice@server.local:2222/home/alice/docs/"));
        QVERIFY(p1.isValid());
        QCOMPARE(p1.user, QStringLiteral("alice"));
        QCOMPARE(p1.host, QStringLiteral("server.local"));
        QCOMPARE(p1.port, 2222);
        QCOMPARE(p1.remotePath, QStringLiteral("/home/alice/docs"));
        QCOMPARE(p1.toString(), QStringLiteral("sftp://alice@server.local:2222/home/alice/docs"));

        const auto p2 = Sftp::SftpPath::parse(QStringLiteral("sftp://server.local"));
        QVERIFY(p2.isValid());
        QCOMPARE(p2.port, 22);
        QCOMPARE(p2.remotePath, QStringLiteral("/"));
        QCOMPARE(p2.toString(), QStringLiteral("sftp://server.local/"));

        QCOMPARE(Sftp::SftpPath::join(QStringLiteral("sftp://alice@server.local/home"), QStringLiteral("notes.txt")),
                 QStringLiteral("sftp://alice@server.local/home/notes.txt"));
        QCOMPARE(Sftp::SftpPath::parentOf(QStringLiteral("sftp://alice@server.local/home/notes.txt")),
                 QStringLiteral("sftp://alice@server.local/home"));
        QCOMPARE(Sftp::SftpPath::parentOf(QStringLiteral("sftp://alice@server.local/home")),
                 QStringLiteral("sftp://alice@server.local/"));
        QVERIFY(Sftp::SftpPath::parentOf(QStringLiteral("sftp://alice@server.local/")).isEmpty());
    }

    // AC-002: ~/.ssh/config parsing (host aliases, user, port, identity files, wildcards)
    void sshConfigParsing() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString cfgPath = dir.filePath(QStringLiteral("config"));
        QFile f(cfgPath);
        QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Text));
        f.write(
            "# comment\n"
            "Host prod-*\n"
            "    HostName 10.0.0.42\n"
            "    User deploy\n"
            "    Port 2200\n"
            "    IdentityFile ~/.ssh/id_prod\n"
            "\n"
            "Host *\n"
            "    User fallback\n"
            "    Port 2222\n");
        f.close();

        const auto prod = Sftp::SshHostConfig::parseConfigFile(cfgPath, QStringLiteral("prod-web"));
        QCOMPARE(prod.hostName, QStringLiteral("10.0.0.42"));
        QCOMPARE(prod.user, QStringLiteral("deploy"));
        QCOMPARE(prod.port, 2200);
        QVERIFY(prod.identityFiles.contains(QDir::homePath() + QStringLiteral("/.ssh/id_prod")));

        const auto other = Sftp::SshHostConfig::parseConfigFile(cfgPath, QStringLiteral("other"));
        QCOMPARE(other.user, QStringLiteral("fallback"));
        QCOMPARE(other.port, 2222);
    }

    // AC-003 / AC-009: FileModel::setPath("sftp://...") runs off GUI thread and emits listingFailed on unreachable host
    void fileModelSftpErrorDoesNotFreeze() {
        FileModel model;
        QSignalSpy failedSpy(&model, &FileModel::listingFailed);
        // Port 1 on loopback refuses immediately
        model.setPath(QStringLiteral("sftp://127.0.0.1:1/"));
        QVERIFY(failedSpy.wait(10000));
        QCOMPARE(failedSpy.count(), 1);
        QVERIFY(!model.error().isEmpty());
    }

    // AC-001 / AC-004: PaneWidget enters SFTP mode without touching QFileSystemWatcher
    void paneWidgetEntersSftpMode() {
        GuiDialogs dialogs(nullptr);
        OperationRunner runner(dialogs, nullptr);
        PaneWidget pane(dialogs, runner, nullptr);
        pane.navigateTo(QStringLiteral("sftp://127.0.0.1:1/var/log"));
        QCOMPARE(pane.directory(), QStringLiteral("sftp://127.0.0.1:1/var/log"));
        pane.goUp();
        QCOMPARE(pane.directory(), QStringLiteral("sftp://127.0.0.1:1/var"));
    }

    // AC-002: PromptCallbacks registration
    void promptCallbacksRegistration() {
        bool called = false;
        Sftp::PromptCallbacks cbs;
        cbs.confirmHostKey = [&called](const QString &, int, const QString &, const QString &, bool) {
            called = true;
            return false;
        };
        Sftp::setPromptCallbacks(cbs);
        const auto got = Sftp::promptCallbacks();
        QVERIFY(got.confirmHostKey != nullptr);
        QVERIFY(!got.confirmHostKey(QStringLiteral("h"), 22, QStringLiteral("ssh-ed25519"), QStringLiteral("SHA256:x"), false));
        QVERIFY(called);
        Sftp::setPromptCallbacks({});
    }
};

QTEST_MAIN(SftpTest)
#include "sftp.moc"
