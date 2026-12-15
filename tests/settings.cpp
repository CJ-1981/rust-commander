#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QtTest>

#include "app/Settings.h"

class SettingsTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_tempDir.isValid());
        Settings::storeIn(m_tempDir.path());
    }

    void roundTripAllTypes()
    {
        Settings::values().clear();

        Settings::setThemeMode(Theme::Mode::Dark);
        Settings::setScheme(QStringLiteral("nord"));
        Settings::setNaturalOrder(false);
        Settings::setFoldersFirst(false);
        Settings::setTextScale(1.25);
        Settings::setBigFilesMinBytes(512LL * 1024 * 1024);
        Settings::setShortcutOverride(QStringLiteral("copyTo"), QKeySequence(QStringLiteral("Ctrl+Shift+C")));
        Settings::setToolBarButtons({QStringLiteral("copyTo"), QStringLiteral("moveTo")});
        Settings::setContextMenuItems({QStringLiteral("rename"), QStringLiteral("trash")});
        Settings::setBookmarks({{QStringLiteral("Home"), QStringLiteral("/tmp/home")}});

        Settings::Workspace ws;
        ws.name = QStringLiteral("Dev");
        ws.left.append({QStringLiteral("/tmp/left"), QStringLiteral("Left")});
        ws.right.append({QStringLiteral("/tmp/right"), QString()});
        Settings::setWorkspaces({ws});

        const QByteArray binaryBlob("\x00\x01\x02\xff\xfe\x80", 6);
        Settings::values().setValue(QStringLiteral("window/geometry"), binaryBlob);
        Settings::values().sync();

        const QString jsonPath = m_tempDir.filePath(QStringLiteral("settings.json"));
        QString error;
        QVERIFY2(Settings::exportToJson(jsonPath, &error), qPrintable(error));

        // Clear all settings and verify they are gone before importing.
        Settings::values().clear();
        Settings::values().sync();
        QCOMPARE(Settings::themeMode(), Theme::Mode::System);
        QCOMPARE(Settings::scheme(), QStringLiteral("default"));

        QVERIFY2(Settings::importFromJson(jsonPath, &error), qPrintable(error));

        QCOMPARE(Settings::themeMode(), Theme::Mode::Dark);
        QCOMPARE(Settings::scheme(), QStringLiteral("nord"));
        QCOMPARE(Settings::naturalOrder(), false);
        QCOMPARE(Settings::foldersFirst(), false);
        QCOMPARE(Settings::textScale(), 1.25);
        QCOMPARE(Settings::bigFilesMinBytes(), 512LL * 1024 * 1024);
        QCOMPARE(Settings::shortcutOverride(QStringLiteral("copyTo")),
                 QKeySequence(QStringLiteral("Ctrl+Shift+C")));
        QCOMPARE(Settings::toolBarButtons(),
                 QStringList({QStringLiteral("copyTo"), QStringLiteral("moveTo")}));
        QCOMPARE(Settings::contextMenuItems(),
                 QStringList({QStringLiteral("rename"), QStringLiteral("trash")}));
        QCOMPARE(Settings::bookmarks().size(), 1);
        QCOMPARE(Settings::bookmarks().at(0).name, QStringLiteral("Home"));
        QCOMPARE(Settings::bookmarks().at(0).path, QStringLiteral("/tmp/home"));
        QCOMPARE(Settings::workspaces().size(), 1);
        QCOMPARE(Settings::workspaces().at(0).name, QStringLiteral("Dev"));
        QCOMPARE(Settings::workspaces().at(0).left.size(), 1);
        QCOMPARE(Settings::workspaces().at(0).left.at(0).path, QStringLiteral("/tmp/left"));
        QCOMPARE(Settings::workspaces().at(0).right.size(), 1);
        QCOMPARE(Settings::values().value(QStringLiteral("window/geometry")).toByteArray(), binaryBlob);
    }

    void rejectInvalidInputs()
    {
        Settings::values().clear();
        Settings::setShowHidden(true);
        Settings::values().sync();

        const QString badJsonPath = m_tempDir.filePath(QStringLiteral("bad.json"));
        {
            QFile f(badJsonPath);
            QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
            f.write("{ not valid json");
        }

        QString error;
        QVERIFY(!Settings::importFromJson(badJsonPath, &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(Settings::showHidden(), true);

        error.clear();
        QVERIFY(!Settings::fromJsonDocument(QJsonDocument::fromJson("[1, 2, 3]"), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(Settings::showHidden(), true);

        error.clear();
        QVERIFY(!Settings::fromJsonDocument(
            QJsonDocument::fromJson(R"({"version": 99, "settings": {}})"), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(Settings::showHidden(), true);

        error.clear();
        QVERIFY(!Settings::fromJsonDocument(
            QJsonDocument::fromJson(R"({"version": 1})"), &error));
        QVERIFY(!error.isEmpty());
        QCOMPARE(Settings::showHidden(), true);
    }

private:
    QTemporaryDir m_tempDir;
};

QTEST_MAIN(SettingsTest)
#include "settings.moc"
