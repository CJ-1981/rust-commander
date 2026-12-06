#include <QtTest>

#ifdef Q_OS_MACOS
#include "tools/SpotlightSearch.h"

#include <QDir>
#include <QSignalSpy>

class TestSpotlightSearch : public QObject {
    Q_OBJECT

private slots:
    void wholeMachineNameSearchFindsIndexedFile()
    {
        SpotlightSearch search;
        QList<FileEntry> collected;
        connect(&search, &SpotlightSearch::entriesFound, this, [&](const QList<FileEntry> &entries) {
            collected.append(entries);
        });
        QSignalSpy finishedSpy(&search, &SpotlightSearch::finished);
        QSignalSpy failedSpy(&search, &SpotlightSearch::failed);

        // Search for a well-known system/Xcode/Qt file that is Spotlight-indexed on macOS
        search.searchByName(QStringLiteral("Finder.app"), 50);
        if (!finishedSpy.wait(15000)) {
            search.stop();
            QSKIP("Spotlight index unavailable or slow on this host");
        }
        QVERIFY(failedSpy.isEmpty());
        if (collected.isEmpty()) {
            QSKIP("Spotlight index unavailable on this host");
        }

        bool foundAbsolute = false;
        for (const FileEntry &entry : collected) {
            if (QDir::isAbsolutePath(entry.path) && entry.name.contains(QStringLiteral("Finder"), Qt::CaseInsensitive)) {
                foundAbsolute = true;
                break;
            }
        }
        QVERIFY(foundAbsolute);
    }

    void searchCanBeStoppedAndRespectsLimit()
    {
        SpotlightSearch search;
        QList<FileEntry> collected;
        connect(&search, &SpotlightSearch::entriesFound, this, [&](const QList<FileEntry> &entries) {
            collected.append(entries);
        });
        QSignalSpy finishedSpy(&search, &SpotlightSearch::finished);

        // Broad query with small cap
        search.searchByName(QStringLiteral("a"), 5);
        if (!finishedSpy.wait(15000)) {
            search.stop();
            QSKIP("Spotlight index unavailable or slow on this host");
        }
        QVERIFY(collected.size() <= 5);

        // Second search cancelled mid-flight
        SpotlightSearch search2;
        search2.searchByName(QStringLiteral("a"), 5000);
        search2.stop();
        QVERIFY(!search2.isRunning());
        QVERIFY(search2.wasStopped());
    }

    void recentsListsRecentlyUsedFilesNewestFirst()
    {
        SpotlightSearch search;
        QList<FileEntry> collected;
        connect(&search, &SpotlightSearch::entriesFound, this, [&](const QList<FileEntry> &entries) {
            collected.append(entries);
        });
        QSignalSpy finishedSpy(&search, &SpotlightSearch::finished);
        QSignalSpy failedSpy(&search, &SpotlightSearch::failed);

        search.searchRecents(20);
        if (!finishedSpy.wait(15000)) {
            search.stop();
            QSKIP("Spotlight index unavailable or slow on this host");
        }
        QVERIFY(failedSpy.isEmpty());
        QVERIFY(collected.size() <= 20);

        for (int i = 0; i < collected.size(); ++i) {
            QVERIFY(!collected[i].isDir);
            QVERIFY(QDir::isAbsolutePath(collected[i].path));
            if (i > 0) {
                QVERIFY(collected[i - 1].modified >= collected[i].modified);
            }
        }
    }
};

QTEST_MAIN(TestSpotlightSearch)
#include "spotlightsearch.moc"
#endif
