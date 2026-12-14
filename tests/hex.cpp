#include "app/Theme.h"
#include "helpers.h"
#include "viewer/HexModel.h"
#include "viewer/HexWindow.h"
#include "viewer/ViewerWindow.h"

#include <QApplication>
#include <QClipboard>
#include <QFile>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImage>
#include <QLabel>
#include <QPointer>
#include <QPushButton>
#include <QScrollBar>
#include <QTableView>
#include <QTemporaryDir>
#include <QtTest>

namespace {

struct TempTheme {
    TempTheme(Theme::Mode mode, const QString &scheme) { Theme::apply(mode, scheme); }
    ~TempTheme() { Theme::apply(Theme::Mode::System, QStringLiteral("default")); }
};

QByteArray onDisk(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        return {};
    }
    return f.readAll();
}

void writeBytes(const QString &path, const QByteArray &data)
{
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    QCOMPARE(f.write(data), data.size());
}

QList<ViewerWindow *> viewersFor(const QString &path)
{
    QList<ViewerWindow *> out;
    for (QWidget *w : QApplication::topLevelWidgets()) {
        if (auto *v = qobject_cast<ViewerWindow *>(w)) {
            if (v->isVisible() && v->filePath() == path) {
                out.append(v);
            }
        }
    }
    return out;
}

} // namespace

class HexTest : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_dir.isValid());
    }

    // AC-001: rows are offset, hex pairs, and characters; short last row and placeholder.
    void rowsAreOffsetHexPairsAndCharacters()
    {
        const QString path1 = m_dir.filePath(QStringLiteral("seventeen.bin"));
        const QByteArray bytes1("0123456789ABCDEF!", 17);
        writeBytes(path1, bytes1);

        ScriptedDialogs dialogs;
        QPointer<HexWindow> win = HexWindow::open(path1, dialogs, nullptr);
        QVERIFY(win);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));

        HexModel *m = win->model();
        QVERIFY(m);
        QCOMPARE(m->rowCount(), 2);
        QCOMPARE(m->columnCount(), 3);

        QCOMPARE(m->data(m->index(0, 0)).toString(), QStringLiteral("00000000"));
        QCOMPARE(m->data(m->index(0, 1)).toString(),
                 QStringLiteral("30 31 32 33 34 35 36 37 38 39 41 42 43 44 45 46"));
        QCOMPARE(m->data(m->index(0, 2)).toString(), QStringLiteral("0123456789ABCDEF"));

        QCOMPARE(m->data(m->index(1, 0)).toString(), QStringLiteral("00000010"));
        QCOMPARE(m->data(m->index(1, 1)).toString(), QStringLiteral("21"));
        QCOMPARE(m->data(m->index(1, 2)).toString(), QStringLiteral("!"));

        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        // Non-printable bytes become '.'
        const QString path2 = m_dir.filePath(QStringLiteral("nonprint.bin"));
        QByteArray bytes2;
        bytes2.append('\0');
        bytes2.append('A');
        bytes2.append(static_cast<char>(0xE9));
        bytes2.append(static_cast<char>(0x1F));
        bytes2.append(static_cast<char>(0x7F));
        bytes2.append('Z');
        writeBytes(path2, bytes2);

        win = HexWindow::open(path2, dialogs, nullptr);
        QCOMPARE(win->model()->data(win->model()->index(0, 2)).toString(), QStringLiteral(".A...Z"));

        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    // AC-002: only the rows shown are read; cache eviction, truncation, and marking read nothing.
    void onlyTheRowsShownAreRead()
    {
        const QString path = m_dir.filePath(QStringLiteral("one_mib.bin"));
        QByteArray data(1024 * 1024, '\0');
        for (int i = 0; i < data.size(); ++i) {
            data[i] = static_cast<char>((i * 31) & 0xFF);
        }
        writeBytes(path, data);

        ScriptedDialogs dialogs;
        QPointer<HexWindow> win = HexWindow::open(path, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));
        QCoreApplication::processEvents();

        HexModel *m = win->model();
        QVERIFY(m->pagesLoaded() < 16);
        QVERIFY(m->bytesRead() <= 16 * HexModel::kPageSize);

        // Walk three screens down.
        QTableView *t = win->table();
        t->setFocus();
        for (int i = 0; i < 3; ++i) {
            QTest::keyClick(t, Qt::Key_PageDown);
        }
        QCoreApplication::processEvents();
        QVERIFY(m->pagesLoaded() < 16);

        // Far row seek probe.
        const int farRow = 50000;
        const qint64 farOffset = static_cast<qint64>(farRow) * 16;
        QCOMPARE(m->data(m->index(farRow, 0)).toString(),
                 QStringLiteral("%1").arg(farOffset, 8, 16, QLatin1Char('0')));
        QCOMPARE(m->data(m->index(farRow, 1)).toString(), m->hexText(farRow));
        QCOMPARE(m->data(m->index(farRow, 2)).toString(), m->charsText(farRow));

        // Pass kMaxPages (128): pagesLoaded() stays at 128.
        for (int p = 0; p < HexModel::kMaxPages + 20; ++p) {
            const int row = p * (HexModel::kPageSize / 16);
            if (row < m->rowCount()) {
                m->data(m->index(row, 1));
            }
        }
        QCOMPARE(m->pagesLoaded(), HexModel::kMaxPages);

        // Truncate file on disk; far row renders offset with empty hex/chars.
        QVERIFY(QFile::resize(path, 1024));
        // Evict or read a page past new end that isn't cached:
        const int pastEndRow = 60000;
        QCOMPARE(m->data(m->index(pastEndRow, 0)).toString(),
                 QStringLiteral("%1").arg(static_cast<qint64>(pastEndRow) * 16, 8, 16, QLatin1Char('0')));
        QCOMPARE(m->data(m->index(pastEndRow, 1)).toString(), QString());
        QCOMPARE(m->data(m->index(pastEndRow, 2)).toString(), QString());

        // Select-all reads nothing.
        t->viewport()->repaint();
        QCoreApplication::processEvents();
        const qint64 beforeBytes = m->bytesRead();
        const int beforePages = m->pagesLoaded();
        t->selectAll();
        QCoreApplication::processEvents();
        QCOMPARE(m->bytesRead(), beforeBytes);
        QCOMPARE(m->pagesLoaded(), beforePages);

        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    // AC-003: nothing in the hex window changes the file on disk.
    void nothingInTheHexWindowChangesTheFile()
    {
        const QString path = m_dir.filePath(QStringLiteral("readonly.bin"));
        const QByteArray original("Hello\0World\xFF\x01\x02\x03", 15);
        writeBytes(path, original);

        ScriptedDialogs dialogs;
        QPointer<HexWindow> win = HexWindow::open(path, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));

        QTableView *t = win->table();
        t->setFocus();
        QTest::keyClick(t, Qt::Key_Down);
        QCOMPARE(onDisk(path), original);

        t->selectAll();
        QTest::keyClick(t, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(onDisk(path), original);

        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(onDisk(path), original);

        win = HexWindow::open(path, dialogs, nullptr);
        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCOMPARE(onDisk(path), original);
    }

    // AC-006: Up, Down, PageDown, PageUp, Home, End walk the rows.
    void theKeysWalkTheRows()
    {
        const QString path = m_dir.filePath(QStringLiteral("walk.bin"));
        writeBytes(path, QByteArray(4096, 'x'));

        ScriptedDialogs dialogs;
        QPointer<HexWindow> win = HexWindow::open(path, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));

        QTableView *t = win->table();
        t->setFocus();
        t->setCurrentIndex(win->model()->index(0, 0));
        QCOMPARE(t->currentIndex().row(), 0);

        QTest::keyClick(t, Qt::Key_Up);
        QCOMPARE(t->currentIndex().row(), 0);

        QTest::keyClick(t, Qt::Key_Down);
        QCOMPARE(t->currentIndex().row(), 1);
        QTest::keyClick(t, Qt::Key_Down);
        QCOMPARE(t->currentIndex().row(), 2);
        QTest::keyClick(t, Qt::Key_Up);
        QCOMPARE(t->currentIndex().row(), 1);

        QTest::keyClick(t, Qt::Key_PageDown);
        const int afterPageDown = t->currentIndex().row();
        QVERIFY(afterPageDown > 1);
        QTest::keyClick(t, Qt::Key_PageUp);
        QCOMPARE(t->currentIndex().row(), 1);

        QTest::keyClick(t, Qt::Key_End);
        QCOMPARE(t->currentIndex().row(), 255);
        QTest::keyClick(t, Qt::Key_Down);
        QCOMPARE(t->currentIndex().row(), 255);

        QTest::keyClick(t, Qt::Key_Home);
        QCOMPARE(t->currentIndex().row(), 0);

        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    // AC-007: marked rows copy as shown, bounded to kMaxCopyRows.
    void markedRowsCopyAsShown()
    {
        const QString path = m_dir.filePath(QStringLiteral("copy.bin"));
        QByteArray data;
        for (int i = 0; i < 64; ++i) {
            data.append(static_cast<char>('A' + (i % 26)));
        }
        writeBytes(path, data);

        ScriptedDialogs dialogs;
        QPointer<HexWindow> win = HexWindow::open(path, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));

        QTableView *t = win->table();
        HexModel *m = win->model();
        t->setFocus();

        t->selectionModel()->select(m->index(0, 0),
                                    QItemSelectionModel::Select | QItemSelectionModel::Rows);
        t->selectionModel()->select(m->index(2, 0),
                                    QItemSelectionModel::Select | QItemSelectionModel::Rows);
        QTest::keyClick(t, Qt::Key_C, Qt::ControlModifier);

        const QString expected0 = QStringLiteral("%1  %2  %3")
                                      .arg(m->offsetText(0), m->hexText(0), m->charsText(0));
        const QString expected2 = QStringLiteral("%1  %2  %3")
                                      .arg(m->offsetText(2), m->hexText(2), m->charsText(2));
        QCOMPARE(QGuiApplication::clipboard()->text(), expected0 + QLatin1Char('\n') + expected2);

        // Nothing marked -> clipboard sentinel survives.
        t->selectionModel()->clearSelection();
        QGuiApplication::clipboard()->setText(QStringLiteral("SENTINEL"));
        QTest::keyClick(t, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("SENTINEL"));

        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        // Bound test: 70 KiB file (> 4096 rows).
        const QString bigPath = m_dir.filePath(QStringLiteral("seventy_kib.bin"));
        writeBytes(bigPath, QByteArray(70 * 1024, 'B'));
        win = HexWindow::open(bigPath, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));
        t = win->table();
        t->setFocus();
        t->selectAll();
        QTest::keyClick(t, Qt::Key_C, Qt::ControlModifier);

        const QStringList copiedLines = QGuiApplication::clipboard()->text().split(QLatin1Char('\n'));
        QCOMPARE(copiedLines.size(), HexWindow::kMaxCopyRows);
        QVERIFY(win->model()->pagesLoaded() <= 18);

        bool foundNote = false;
        for (QLabel *lbl : win->findChildren<QLabel *>()) {
            if (lbl->text().contains(QString::number(HexWindow::kMaxCopyRows))) {
                foundNote = true;
                break;
            }
        }
        QVERIFY(foundNote);

        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    // AC-008: Text/Hex control and Shift+F3 hand over to ViewerWindow and close HexWindow.
    void theSwitchHandsOverToTheTextViewer()
    {
        const QString textPath = m_dir.filePath(QStringLiteral("switch.txt"));
        writeBytes(textPath, QByteArray("hello text"));

        ScriptedDialogs dialogs;
        QPointer<HexWindow> win = HexWindow::open(textPath, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));

        auto *textBtn = win->findChild<QPushButton *>(QStringLiteral("hexTextFace"));
        QVERIFY(textBtn);
        QTest::mouseClick(textBtn, Qt::LeftButton);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        QVERIFY(win.isNull());
        QList<ViewerWindow *> viewers = viewersFor(textPath);
        QCOMPARE(viewers.size(), 1);
        QVERIFY(viewers.first()->isText());
        viewers.first()->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        // Shift+F3 inside HexWindow also hands over.
        win = HexWindow::open(textPath, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));
        QTest::keyClick(win, Qt::Key_F3, Qt::ShiftModifier);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(win.isNull());
        viewers = viewersFor(textPath);
        QCOMPARE(viewers.size(), 1);
        viewers.first()->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);

        // Non-text file handed over shows placeholder (isText() == false).
        const QString binPath = m_dir.filePath(QStringLiteral("switch.bin"));
        writeBytes(binPath, QByteArray("text\0bin", 8));
        win = HexWindow::open(binPath, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));
        QTest::keyClick(win, Qt::Key_F3, Qt::ShiftModifier);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(win.isNull());
        viewers = viewersFor(binPath);
        QCOMPARE(viewers.size(), 1);
        QVERIFY(!viewers.first()->isText());
        viewers.first()->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(dialogs.questions.isEmpty());
    }

    // AC-009: missing file says so and offers its application; zero-byte file is empty table.
    void aFileThatCannotBeReadSaysSoAndOffersItsApplication()
    {
        const QString missing = m_dir.filePath(QStringLiteral("does_not_exist.bin"));
        ScriptedDialogs dialogs;
        QPointer<HexWindow> win = HexWindow::open(missing, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));

        QCOMPARE(win->model()->rowCount(), 0);
        bool hasMsg = false;
        for (QLabel *lbl : win->findChildren<QLabel *>()) {
            if (lbl->text().contains(QStringLiteral("Could not read"), Qt::CaseInsensitive)) {
                hasMsg = true;
            }
        }
        QVERIFY(hasMsg);

        bool hasBtn = false;
        for (QPushButton *btn : win->findChildren<QPushButton *>()) {
            if (btn->text() == QStringLiteral("Open it with its application")) {
                hasBtn = true;
            }
        }
        QVERIFY(hasBtn);

        QTest::keyClick(win, Qt::Key_Down);
        QVERIFY(win->isVisible());

        QTest::keyClick(win, Qt::Key_Escape);
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QVERIFY(win.isNull());

        // Zero-byte file: readable, empty table, no fallback message.
        const QString emptyPath = m_dir.filePath(QStringLiteral("empty.bin"));
        writeBytes(emptyPath, QByteArray());
        win = HexWindow::open(emptyPath, dialogs, nullptr);
        win->show();
        QVERIFY(QTest::qWaitForWindowExposed(win));
        QVERIFY(win->model()->isOpen());
        QCOMPARE(win->model()->rowCount(), 0);
        QVERIFY(win->table()->isVisible());

        win->close();
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    }

    // AC-010: scheme paints it and fixed font sizes it.
    void theSchemePaintsItAndTheFixedFontSizesIt()
    {
        const QString path = m_dir.filePath(QStringLiteral("paint.bin"));
        writeBytes(path, QByteArray("0123456789ABCDEF", 16));

        ScriptedDialogs dialogs;
        const struct {
            const char *name;
            Theme::Mode mode;
        } kSchemes[] = {
            {"default", Theme::Mode::Light},         {"default-dark", Theme::Mode::Dark},
            {"solarized-light", Theme::Mode::Light}, {"solarized-dark", Theme::Mode::Dark},
            {"monokai", Theme::Mode::Dark},          {"gruvbox-dark", Theme::Mode::Dark},
            {"dracula", Theme::Mode::Dark},          {"nord", Theme::Mode::Dark},
            {"one-dark", Theme::Mode::Dark},
        };
        int s = 0;
        for (const auto &scheme : kSchemes) {
            const TempTheme guard(scheme.mode, QString::fromLatin1(scheme.name));
            QPointer<HexWindow> win = HexWindow::open(path, dialogs, nullptr);
            win->show();
            QVERIFY(QTest::qWaitForWindowExposed(win));

            HexModel *m = win->model();
            QCOMPARE(m->data(m->index(0, 0), Qt::ForegroundRole).value<QColor>(), Theme::muted());
            QCOMPARE(m->data(m->index(0, 1), Qt::ForegroundRole).value<QColor>(),
                     QApplication::palette().color(QPalette::Text));
            QCOMPARE(m->data(m->index(0, 2), Qt::ForegroundRole).value<QColor>(),
                     QApplication::palette().color(QPalette::Text));

            const QFont fixed = QFontDatabase::systemFont(QFontDatabase::FixedFont);
            QCOMPARE(win->table()->font().family(), fixed.family());

            if (s == 0) {
                const QImage img = win->table()->grab().toImage();
                QVERIFY(!img.isNull());
                const QRgb first = img.pixel(0, 0);
                bool hasDifferent = false;
                for (int y = 0; y < img.height() && !hasDifferent; y += 4) {
                    for (int x = 0; x < img.width(); x += 4) {
                        if (img.pixel(x, y) != first) {
                            hasDifferent = true;
                            break;
                        }
                    }
                }
                QVERIFY(hasDifferent);
            }

            ++s;
            win->close();
            QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        }
    }

private:
    QTemporaryDir m_dir;
};

QTEST_MAIN(HexTest)
#include "hex.moc"
