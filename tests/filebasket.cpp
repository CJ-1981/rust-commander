#include <QtTest>

#include "ops/FileBasket.h"

class FileBasketTest : public QObject
{
    Q_OBJECT
private slots:
    void addDeduplicatesAndPreservesOrder();
    void removeAndClear();
    void noSignalOnNoOp();
};

void FileBasketTest::addDeduplicatesAndPreservesOrder()
{
    FileBasket basket;
    QSignalSpy spy(&basket, &FileBasket::changed);

    QVERIFY(basket.isEmpty());
    QCOMPARE(basket.count(), 0);

    basket.addPaths({QStringLiteral("/a/1.txt"), QStringLiteral("/a/2.txt")});
    QCOMPARE(spy.count(), 1);
    QCOMPARE(basket.count(), 2);
    QCOMPARE(basket.paths(), (QStringList{QStringLiteral("/a/1.txt"), QStringLiteral("/a/2.txt")}));

    // Adding a duplicate and a new path preserves order and deduplicates.
    basket.addPaths({QStringLiteral("/a/2.txt"), QStringLiteral("/b/3.txt"), QString()});
    QCOMPARE(spy.count(), 2);
    QCOMPARE(basket.count(), 3);
    QCOMPARE(basket.paths(), (QStringList{QStringLiteral("/a/1.txt"), QStringLiteral("/a/2.txt"),
                                          QStringLiteral("/b/3.txt")}));
    QVERIFY(basket.contains(QStringLiteral("/b/3.txt")));
    QVERIFY(!basket.contains(QStringLiteral("/b/missing.txt")));
}

void FileBasketTest::removeAndClear()
{
    FileBasket basket;
    basket.addPaths({QStringLiteral("/a.txt"), QStringLiteral("/b.txt"), QStringLiteral("/c.txt")});

    QSignalSpy spy(&basket, &FileBasket::changed);
    basket.removePaths({QStringLiteral("/b.txt"), QStringLiteral("/nonexistent.txt")});
    QCOMPARE(spy.count(), 1);
    QCOMPARE(basket.paths(), (QStringList{QStringLiteral("/a.txt"), QStringLiteral("/c.txt")}));

    basket.clear();
    QCOMPARE(spy.count(), 2);
    QVERIFY(basket.isEmpty());
    QCOMPARE(basket.count(), 0);
}

void FileBasketTest::noSignalOnNoOp()
{
    FileBasket basket;
    QSignalSpy spy(&basket, &FileBasket::changed);

    basket.clear();
    basket.removePaths({QStringLiteral("/a.txt")});
    basket.addPaths({});
    basket.addPaths({QString()});
    QCOMPARE(spy.count(), 0);

    basket.addPaths({QStringLiteral("/a.txt")});
    QCOMPARE(spy.count(), 1);

    basket.addPaths({QStringLiteral("/a.txt")});
    basket.removePaths({QStringLiteral("/other.txt")});
    QCOMPARE(spy.count(), 1);
}

QTEST_MAIN(FileBasketTest)
#include "filebasket.moc"
