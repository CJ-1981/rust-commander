#include <QtTest/QtTest>

#include "viewer/PreviewPane.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QPlainTextEdit>
#include <QTemporaryDir>

class PreviewPaneTest : public QObject {
    Q_OBJECT

private slots:
    void previewsImageAsynchronously();
    void previewsTextWithCapAndHighlight();
    void handlesDirectoriesAndBinaryGracefully();
};

void PreviewPaneTest::previewsImageAsynchronously() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString pngPath = dir.filePath("sample.png");
    QImage img(64, 48, QImage::Format_ARGB32);
    img.fill(Qt::red);
    QVERIFY(img.save(pngPath, "PNG"));

    PreviewPane pane;
    pane.resize(320, 240);
    pane.show();
    pane.setPath(pngPath);

    QTRY_COMPARE_WITH_TIMEOUT(pane.currentPage(), PreviewPane::ImagePage, 3000);
    QVERIFY(!pane.imageLabel()->pixmap().isNull());
}

void PreviewPaneTest::previewsTextWithCapAndHighlight() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString textPath = dir.filePath("large.cpp");
    QFile file(textPath);
    QVERIFY(file.open(QIODevice::WriteOnly));
    const QByteArray line("int value = 42; // comment\n");
    const qint64 targetBytes = PreviewPane::kMaxPreviewBytes + 4096;
    qint64 written = 0;
    while (written < targetBytes) {
        written += file.write(line);
    }
    file.close();

    PreviewPane pane;
    pane.resize(320, 240);
    pane.show();
    pane.setPath(textPath);

    QTRY_COMPARE_WITH_TIMEOUT(pane.currentPage(), PreviewPane::TextPage, 3000);
    QVERIFY(pane.textEdit()->isReadOnly());
    QVERIFY(pane.isTruncated());
    QVERIFY(pane.truncationLabel()->isVisible());
    QVERIFY(pane.textEdit()->toPlainText().toUtf8().size() <= PreviewPane::kMaxPreviewBytes);
}

void PreviewPaneTest::handlesDirectoriesAndBinaryGracefully() {
    QTemporaryDir dir;
    QVERIFY(dir.isValid());

    const QString subDir = dir.filePath("subdir");
    QVERIFY(QDir().mkdir(subDir));

    const QString binPath = dir.filePath("data.bin");
    QFile binFile(binPath);
    QVERIFY(binFile.open(QIODevice::WriteOnly));
    QByteArray raw("ELF");
    raw.append('\0');
    raw.append("binary\0payload", 14);
    binFile.write(raw);
    binFile.close();

    PreviewPane pane;
    pane.resize(320, 240);
    pane.show();

    pane.setPath(subDir);
    QTRY_VERIFY_WITH_TIMEOUT(pane.statusLabel()->text().contains("Folder"), 3000);
    QCOMPARE(pane.currentPage(), PreviewPane::StatusPage);

    pane.setPath(binPath);
    QTRY_VERIFY_WITH_TIMEOUT(pane.statusLabel()->text().contains("Binary"), 3000);
    QCOMPARE(pane.currentPage(), PreviewPane::StatusPage);

    pane.setPath(QString());
    QTRY_VERIFY_WITH_TIMEOUT(pane.statusLabel()->text().contains("Select a file"), 3000);
    QCOMPARE(pane.currentPage(), PreviewPane::StatusPage);
}

QTEST_MAIN(PreviewPaneTest)
#include "previewpane.moc"
