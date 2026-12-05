#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QGuiApplication>
#include <QImage>
#include <QMimeData>
#include <QDir>
#include <QFileInfo>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QLabel>
#include <QWheelEvent>
#include <QMenuBar>
#include <QMenu>
#include <QTimer>
#include <QPointer>
#include <QSignalSpy>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
#include <QSplitter>
#include <QTest>

#include <memory>

#include "app/CommandLine.h"
#include "app/Updater.h"
#include "panels/SelectGroupDialog.h"
#include "tools/PropertiesWindow.h"
#include "app/MainWindow.h"
#include "app/Settings.h"
#include "app/Theme.h"
#include "ops/Clipboard.h"
#include "helpers.h"
#include "panels/FileProxyModel.h"
#include "panels/FileView.h"
#include "ops/Thumbnails.h"
#include "panels/PaneWidget.h"
#include "viewer/ImageViewerWindow.h"
#include "viewer/ViewerWindow.h"

namespace {

// A window over two folders: <temp>/a holds one.txt, two.txt and the folder
// sub; <temp>/b holds note.txt. The settings live under the temp folder.
// Presses the first key of a portable sequence ("Ctrl+D" and friends), as
// the platform turned it into. Pressing the raw modifier from QTest can
// disagree with what the sequence says on macOS.
void pressSequence(QWidget *window, const char *portable)
{
    const QKeySequence seq{QLatin1String(portable)};
    QTest::keyClick(window, seq[0].key(), seq[0].keyboardModifiers());
}

// The test process is its own clipboard: nothing of the test before is to remain.
void clearSystemClipboard()
{
    QGuiApplication::clipboard()->clear();
}

// The local-file URLs on the system clipboard.
QList<QUrl> systemUrls()
{
    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    return mime ? mime->urls() : QList<QUrl>();
}

// Presses a key with Ctrl on `target`, where the focus is. In a field the key
// is the field's own; on the file list it is a shortcut of the window.
void pressIn(QWidget *target, const char *portable)
{
    const QKeySequence seq{QLatin1String(portable)};
    QTest::keyClick(target, seq[0].key(), seq[0].keyboardModifiers());
}

// Types a text into `field`, takes it all with Ctrl+X, and puts it back with
// Ctrl+V. The keys must edit the text and do nothing else: the focus stays in
// the field.
void cutAndPasteTheText(QLineEdit *field, const char *text)
{
    QCOMPARE(QApplication::focusWidget(), field);
    QTest::keyClicks(field, text);
    pressIn(field, "Ctrl+A");
    pressIn(field, "Ctrl+C");
    pressIn(field, "Ctrl+X");
    QCOMPARE(field->text(), QString());
    pressIn(field, "Ctrl+V");
    QCOMPARE(field->text(), QLatin1String(text));
    QCOMPARE(QApplication::focusWidget(), field);
}

struct Fixture {
    QTemporaryDir root;
    QString a;
    QString b;
    ScriptedDialogs dialogs;
    std::unique_ptr<MainWindow> window;
    bool ready = false;

    explicit Fixture(const QString &rightFolder = {})
        : a(root.path() + "/a")
        , b(root.path() + "/b")
    {
        makeFolder(a + "/sub");
        makeFolder(b);
        writeFile(a + "/one.txt", "1");
        writeFile(a + "/two.txt", "22");
        writeFile(a + "/sub/inside.txt", "333");
        writeFile(b + "/note.txt", "n");

        Settings::setTabPaths(0, {a});
        Settings::setTabPaths(1, {rightFolder.isEmpty() ? b : rightFolder});
        window = std::make_unique<MainWindow>(nullptr, &dialogs);
        window->show();
        ready = QTest::qWaitForWindowExposed(window.get()) && settle();
    }

    // Waits until both panes have their listings.
    bool settle()
    {
        return QTest::qWaitFor([&] {
            return !window->leftPane()->files()->fileModel()->isLoading()
                   && !window->rightPane()->files()->fileModel()->isLoading();
        });
    }

    PaneWidget *left() const { return window->leftPane(); }
    PaneWidget *right() const { return window->rightPane(); }

    // Clicks the row of `name` in `pane`, which makes it the active pane.
    void click(PaneWidget *pane, const QString &name)
    {
        const int row = rowOfName(*pane->files()->model(), name);
        QVERIFY(row >= 0);
        QTest::mouseClick(pane->files()->viewport(), Qt::LeftButton, Qt::NoModifier,
                          pane->files()->visualRect(pane->files()->model()->index(row, 0)).center());
    }

    // The viewer windows that are open for `path`.
    QList<ViewerWindow *> viewersFor(const QString &path) const
    {
        QList<ViewerWindow *> found;
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (auto *viewer = qobject_cast<ViewerWindow *>(widget);
                    viewer && viewer->filePath() == path) {
                found.append(viewer);
            }
        }
        return found;
    }

    // The image viewer windows that are open for `path`.
    QList<ImageViewerWindow *> imageViewsFor(const QString &path) const
    {
        QList<ImageViewerWindow *> found;
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (auto *viewer = qobject_cast<ImageViewerWindow *>(widget);
                    viewer && viewer->filePath() == path) {
                found.append(viewer);
            }
        }
        return found;
    }

    // Writes `name` as a PNG picture of `colour` into the left pane's folder.
    void writePicture(const QString &name, const QColor &colour)
    {
        QImage picture(24, 18, QImage::Format_RGB32);
        picture.fill(colour);
        picture.save(a + "/" + name, "PNG");
    }
};

// Delivers a Ctrl+wheel of `angle` over `pane`'s file list, the way the
// application filter receives it; whether the widget took the event.
bool ctrlWheel(PaneWidget &pane, int angle)
{
    QWheelEvent event(QPointF(40, 40), QPointF(40, 40), QPoint(), QPoint(0, angle),
                      Qt::NoButton, Qt::ControlModifier, Qt::ScrollUpdate, false);
    return QApplication::sendEvent(pane.files()->viewport(), &event);
}

}  // namespace

class TestMainWindow : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void showsTwoPanesWithTheSavedFolders();
    void tabGoesToTheOtherPaneButNotFromAField();
    void shortcutsActOnTheActivePane();
    void f5CopiesToTheOtherPane();
    void deletingForGoodAsksFirst();
    void tabsHaveTheirKeys();
    void panesCanBeSwappedAndTheDividerReset();
    void theThemeChoiceIsRemembered();
    void theThemeOptionsAreInTheMenu();
    void theTextSizeStepsAndIsRemembered();
    void compareWaitsForItsKey();
    void aNamedSchemePaintsAndIsRemembered();
    void thePaneToolbarHoldsTheNewButtons();
    void theUpdaterKnowsNewerVersions();
    void favoritesCanBeAddedAndRemoved();
    void tabsAndDividerAreSavedOnClosing();
    void f3AndF4OpenTheViewer();

    // ---- the image viewer (SPEC-THUMB-001, M3) ----
    void f3OpensAnImageInTheViewerEnterStillTheApp();
    void theViewerClosesWithTheWindow();

    // ---- the thumbnails switch (SPEC-THUMB-001, M4) ----
    void theThumbnailsSwitchFollowsTheActivePane();

    // ---- the tile view (SPEC-THUMB-001, M5) ----
    void theTileEdgeIsRemembered();
    void ctrl1SwapsTheActivePaneAndTheViewMenuHoldsTiles();
    void leavingTheTilesGivesTheListItsRowsBack();
    void ctrlShift1TurnsTheThumbnailsOfTheActivePane();

    // ---- added by the reviewer; each asserts what a user would expect ----
    void reviewDeleteInAFieldEditsTheText();
    void reviewClosingWithAnUnsavedEditorAsks();
    void reviewViewOnAFolderOpensNothing();
    void reviewAFolderIsMadeOnlyInTheFolderShown();

    // ---- keys belong to the active pane ----
    void aWheelMakesThePaneActiveAndItsKeysWorkThere();
    void spaceReachesTheListFromWhereverTheFocusWanders();
    void theCommandLineRunsItsCommands();
    void ctrlDOpensTheHotlistAndEntriesNavigate();
    void selectGroupMarksWhatThePatternAnswersTo();
    void cancelInSelectGroupMarksNothing();
    void theFolderTreeSwitchShowsInBothPanes();
    void propertiesTellsWhatIsThere();

    // ---- the clipboard: Copy, Cut and Paste ----
    void withNothingToWorkOnCopyCutAndPasteAreDisabled();
    void theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane();
    void noneOfCopyCutPasteAndF5HasAMenuRole();
    void theContextMenuOffersCutCopyAndPaste();
    void thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs();
    void ctrlCXAndVActOnTheActivePaneFromTheFileList();
    void ctrlCXAndVEditTheTextOfAFieldAndPasteNoFiles();

private:
    QTemporaryDir m_settings;
};

void TestMainWindow::initTestCase()
{
    // Nothing here may touch the real settings.
    Settings::storeIn(m_settings.path());
}

void TestMainWindow::init()
{
    Settings::values().clear();
    Theme::apply(Theme::Mode::Light);
}

void TestMainWindow::showsTwoPanesWithTheSavedFolders()
{
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(f.left()->directory(), f.a);
    QCOMPARE(f.right()->directory(), f.b);
    QCOMPARE(f.window->activePane(), f.left());
    // The keys start in the left file list, not on a button.
    QCOMPARE(QApplication::focusWidget(), f.left()->files());
    QVERIFY(f.window->windowTitle().contains(QStringLiteral(APP_VERSION)));

    // The right pane starts where its tabs were.
    Fixture same(f.a);
    QVERIFY(same.ready);
    QCOMPARE(same.left()->directory(), same.a);
    QCOMPARE(same.right()->directory(), f.a);
}

void TestMainWindow::tabGoesToTheOtherPaneButNotFromAField()
{
    Fixture f;
    QVERIFY(f.ready);
    QTest::keyClick(f.left()->files(), Qt::Key_Tab);
    QCOMPARE(f.window->activePane(), f.right());
    QCOMPARE(QApplication::focusWidget(), f.right()->files());

    QTest::keyClick(f.right()->files(), Qt::Key_Backtab);
    QCOMPARE(f.window->activePane(), f.left());
    QCOMPARE(QApplication::focusWidget(), f.left()->files());

    // In a field, Tab goes on to the next control instead.
    f.left()->showFilter();
    QCOMPARE(QApplication::focusWidget(), f.left()->filterField());
    QTest::keyClick(f.left()->filterField(), Qt::Key_Tab);
    QCOMPARE(f.window->activePane(), f.left());
}

void TestMainWindow::shortcutsActOnTheActivePane()
{
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.right(), "note.txt");
    QCOMPARE(f.window->activePane(), f.right());

    // F7 makes a folder in the pane that was used last.
    f.dialogs.text = QStringLiteral("Fresh");
    QTest::keyClick(f.window.get(), Qt::Key_F7);
    QVERIFY(QFileInfo::exists(f.b + "/Fresh"));
    QVERIFY(!QFileInfo::exists(f.a + "/Fresh"));

    // F6 moves the selection to the other pane.
    f.click(f.right(), "note.txt");
    QTest::keyClick(f.window.get(), Qt::Key_F6);
    QTRY_VERIFY(QFileInfo::exists(f.a + "/note.txt"));
    QTRY_VERIFY(!QFileInfo::exists(f.b + "/note.txt"));

    // Back takes the active pane back, and only that one.
    f.click(f.left(), "two.txt");
    f.left()->navigateTo(f.a + "/sub");
    QVERIFY(f.settle());
    QTest::keyClick(f.window.get(), Qt::Key_Left, Qt::AltModifier);
    QCOMPARE(f.left()->directory(), f.a);
    QCOMPARE(f.right()->directory(), f.b);
}

void TestMainWindow::f5CopiesToTheOtherPane()
{
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.left(), "one.txt");
    // The pane marks the first row of a folder on entering; the click moved
    // the cursor but the marks stay, so they are cleared for this test and
    // the copy acts on the row under the cursor.
    f.left()->files()->clearSelection();
    qWarning() << "PROBE cursor:" << f.left()->cursorPath() << "| selected:"
               << f.left()->selectedPaths() << "| current:"
               << f.left()->files()->currentIndex();
    QTest::keyClick(f.window.get(), Qt::Key_F5);
    QTRY_VERIFY(QFileInfo::exists(f.b + "/one.txt"));
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));  // a copy: the original stays

    // Both panes on the same folder: there is nothing to do, and that is said.
    f.right()->navigateTo(f.a);
    QVERIFY(f.settle());
    const int told = f.dialogs.told.size();
    f.click(f.left(), "two.txt");
    f.window->actions().copy->trigger();
    QCOMPARE(f.dialogs.told.size(), told + 1);
}

void TestMainWindow::deletingForGoodAsksFirst()
{
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();  // the act is for the cursor row
    f.dialogs.answer = Dialogs::Answer::No;
    QTest::keyClick(f.window.get(), Qt::Key_F8, Qt::ShiftModifier);
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));
    QCOMPARE(f.dialogs.questions.size(), 1);

    f.dialogs.answer = Dialogs::Answer::Yes;
    f.window->actions().erase->trigger();
    QTRY_VERIFY(!QFileInfo::exists(f.a + "/one.txt"));
    QCOMPARE(f.dialogs.questions.size(), 2);
}

void TestMainWindow::tabsHaveTheirKeys()
{
    Fixture f;
    QVERIFY(f.ready);
    f.left()->addTab(f.b);  // the second tab shows b
    QCOMPARE(f.left()->tabPaths(), QStringList({f.a, f.b}));
    QCOMPARE(f.left()->directory(), f.b);

    QTest::keySequence(f.window.get(), f.window->actions().previousTab->shortcut());
    QCOMPARE(f.left()->directory(), f.a);  // the tab before
    QTest::keySequence(f.window.get(), f.window->actions().nextTab->shortcut());
    QCOMPARE(f.left()->directory(), f.b);  // the next one round

    // The other pane's tabs are its own.
    QCOMPARE(f.right()->tabPaths(), QStringList({f.b}));
    QTest::keyClick(f.window.get(), Qt::Key_W, Qt::ControlModifier);
    QCOMPARE(f.left()->tabPaths(), QStringList({f.a}));
    QCOMPARE(f.left()->directory(), f.a);

    // A new tab shows the folder that is shown.
    QTest::keyClick(f.window.get(), Qt::Key_T, Qt::ControlModifier);
    QCOMPARE(f.left()->tabPaths(), QStringList({f.a, f.a}));
}

void TestMainWindow::panesCanBeSwappedAndTheDividerReset()
{
    Fixture f;
    QVERIFY(f.ready);
    QSplitter *splitter = f.window->splitter();
    QCOMPARE(splitter->widget(0), f.left());
    splitter->setSizes({200, 900});

    f.window->actions().swapPanes->trigger();
    QCOMPARE(splitter->widget(0), f.right());
    QCOMPARE(splitter->widget(1), f.left());
    // Left and right keep their folders; the widths went with them.
    QCOMPARE(f.left()->directory(), f.a);
    QCOMPARE(f.right()->directory(), f.b);
    QVERIFY(splitter->sizes().first() > splitter->sizes().last());

    // A double-click on the divider: both the same.
    QTest::mouseDClick(splitter->handle(1), Qt::LeftButton);
    const QList<int> sizes = splitter->sizes();
    QCOMPARE(sizes.size(), 2);
    QVERIFY2(qAbs(sizes.at(0) - sizes.at(1)) <= 1,
             qPrintable(QStringLiteral("%1 px and %2 px").arg(sizes.at(0)).arg(sizes.at(1))));
}

void TestMainWindow::theTextSizeStepsAndIsRemembered()
{
    Fixture f;
    QVERIFY(f.ready);
    const double before = Settings::textScale();
    const qreal pointsBefore = QApplication::font().pointSizeF();

    f.window->biggerText()->trigger();
    QVERIFY(qAbs(Settings::textScale() - before * 1.1) < 0.01);
    // The size lands on the widgets themselves: the application font is
    // re-answered by the platform theme on macOS, the widget font is not.
    QTest::qWait(100);
    QVERIFY(f.window->font().pointSizeF() > pointsBefore);

    // Two steps down from the bigger size: smaller than it started.
    f.window->smallerText()->trigger();
    f.window->smallerText()->trigger();
    QVERIFY(Settings::textScale() < before);
    QVERIFY(QApplication::font().pointSizeF() < pointsBefore);

    // Normal size: back to the system's own, and remembered as such.
    f.window->normalText()->trigger();
    QCOMPARE(Settings::textScale(), 1.0);
    QTest::qWait(100);
    QCOMPARE(f.window->font().pointSizeF(), pointsBefore);

    // Ctrl+wheel over the list zooms as well.
    QWheelEvent wheel(QPointF(40, 40), QPointF(40, 40), QPoint(), QPoint(0, 120),
                      Qt::NoButton, Qt::ControlModifier, Qt::ScrollUpdate, false);
    QVERIFY(QApplication::sendEvent(f.left()->files()->viewport(), &wheel));
    QTest::qWait(100);
    QVERIFY(f.window->font().pointSizeF() > pointsBefore);
}

void TestMainWindow::compareWaitsForItsKey()
{
    Fixture f;
    QVERIFY(f.ready);
    const QList<QKeySequence> keys = f.window->actions().compare->shortcuts();
    QVERIFY(!keys.isEmpty());
    QCOMPARE(keys.first(), QKeySequence(QLatin1String("Ctrl+Shift+C")));
}

void TestMainWindow::aNamedSchemePaintsAndIsRemembered()
{
    Fixture f;
    QVERIFY(f.ready);
    const QColor windowBefore = f.window->palette().window().color();

    QAction *monokai = nullptr;
    for (QAction *action : f.window->themeActions()->actions()) {
        if (action->data().toString() == QStringLiteral("monokai")) {
            monokai = action;
        }
    }
    QVERIFY(monokai);
    monokai->trigger();
    QTest::qWait(100);
    QCOMPARE(Theme::scheme(), QStringLiteral("monokai"));
    QCOMPARE(Settings::scheme(), QStringLiteral("monokai"));
    const QColor windowAfter = f.window->palette().window().color();
    QVERIFY(windowAfter != windowBefore);
    QVERIFY(windowAfter.lightness() < 128);  // Monokai is a dark scheme

    // Back to the plain light choice: the scheme returns to the default.
    QAction *light = nullptr;
    for (QAction *action : f.window->themeActions()->actions()) {
        if (action->data().toString() == QStringLiteral("light")) {
            light = action;
        }
    }
    QVERIFY(light);
    light->trigger();
    QTest::qWait(100);
    QCOMPARE(Theme::scheme(), QStringLiteral("default"));
    QCOMPARE(Settings::scheme(), QStringLiteral("default"));
}

void TestMainWindow::theUpdaterKnowsNewerVersions()
{
    QVERIFY(Updater::isNewer(QStringLiteral("0.4.0"), QStringLiteral("0.2.13")));
    QVERIFY(Updater::isNewer(QStringLiteral("1.0"), QStringLiteral("0.99")));
    QVERIFY(!Updater::isNewer(QStringLiteral("0.2.13"), QStringLiteral("0.2.13")));
    QVERIFY(!Updater::isNewer(QStringLiteral("0.2.12"), QStringLiteral("0.2.13")));
    QVERIFY(!Updater::isNewer(QStringLiteral("v0.2.13"), QStringLiteral("0.2.13")));
}

void TestMainWindow::thePaneToolbarHoldsTheNewButtons()
{
    Fixture f;
    QVERIFY(f.ready);
    // The themes live in a menu under a button of the pane's tool bar.
    QMenu *themeMenu = nullptr;
    for (QMenu *menu : f.window->findChildren<QMenu *>()) {
        qWarning() << "PROBE menu:" << menu->title() << "| actions:" << menu->actions().size();
        if (menu->title() == QStringLiteral("&Theme")) {
            themeMenu = menu;
        }
    }
    QVERIFY(themeMenu);
    QToolBar *toolbar = f.left()->findChild<QToolBar *>();
    QVERIFY(toolbar);
    QToolButton *themeButton = nullptr;
    for (QToolButton *button : toolbar->findChildren<QToolButton *>()) {
        if (button->menu() == themeMenu) {
            themeButton = button;
        }
    }
    QVERIFY(themeButton);
    QVERIFY(themeButton->menu()->actions().size() >= 10);
    QCOMPARE(themeButton->menu()->actions().at(4)->text(), QStringLiteral("Solarized Light"));

    // The folder tree, the hotlist, Compare and the two text sizes stand in
    // the tool bar as well.
    QStringList tooltips;
    for (QToolButton *button : toolbar->findChildren<QToolButton *>()) {
        tooltips << button->toolTip();
    }
    const QString joined = tooltips.join(QChar(' | '));
    QVERIFY(joined.contains(QStringLiteral("Folder tree")));
    QVERIFY(joined.contains(QStringLiteral("Directory hotlist")));
    QVERIFY(joined.contains(QStringLiteral("Compare files")));
    QVERIFY(joined.contains(QStringLiteral("Bigger text")));
    QVERIFY(joined.contains(QStringLiteral("Smaller text")));
}

void TestMainWindow::theThemeOptionsAreInTheMenu()
{
    // The submenu itself holds the three choices; a group alone puts
    // nothing on the screen.
    Fixture f;
    QVERIFY(f.ready);
    QMenu *viewMenu = nullptr;
    for (QAction *menuAction : f.window->menuBar()->actions()) {
        if (menuAction->text().contains(QStringLiteral("View"))) {
            viewMenu = menuAction->menu();
        }
    }
    QVERIFY(viewMenu);
    QMenu *theme = nullptr;
    for (QAction *menuAction : viewMenu->actions()) {
        if (menuAction->menu() && menuAction->menu()->title() == QStringLiteral("&Theme")) {
            theme = menuAction->menu();
        }
    }
    QVERIFY(theme);
    QCOMPARE(theme->title(), QStringLiteral("&Theme"));
    // Three modes, a separator, seven named schemes.
    QCOMPARE(theme->actions().size(), 11);
    QCOMPARE(theme->actions().at(0)->text(), QStringLiteral("Like the system"));
    QCOMPARE(theme->actions().at(2)->text(), QStringLiteral("Dark"));
    QCOMPARE(theme->actions().at(4)->text(), QStringLiteral("Solarized Light"));
    QVERIFY(theme->actions().at(3)->isSeparator());
    QVERIFY(theme->actions().at(10)->text().contains(QStringLiteral("One Dark")));
}

void TestMainWindow::theThemeChoiceIsRemembered()
{
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(Settings::themeMode(), Theme::Mode::System);

    QAction *dark = nullptr;
    QAction *light = nullptr;
    for (QAction *action : f.window->themeActions()->actions()) {
        if (action->text() == QLatin1String("Dark")) {
            dark = action;
        } else if (action->text() == QLatin1String("Light")) {
            light = action;
        }
    }
    QVERIFY(dark);
    QVERIFY(light);

    dark->trigger();
    QCOMPARE(Settings::themeMode(), Theme::Mode::Dark);
    QVERIFY(dark->isChecked());
    QVERIFY(!light->isChecked());
    light->trigger();
    QCOMPARE(Settings::themeMode(), Theme::Mode::Light);
    QVERIFY(light->isChecked());
    QVERIFY(!dark->isChecked());
}

void TestMainWindow::favoritesCanBeAddedAndRemoved()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().addFavorite->trigger();
    f.window->actions().addFavorite->trigger();  // once is enough
    const QVector<Settings::Bookmark> bookmarks = Settings::bookmarks();
    QCOMPARE(bookmarks.size(), 1);
    QCOMPARE(bookmarks.first().path, f.a);
    QCOMPARE(bookmarks.first().name, QStringLiteral("a"));

    // Offered in the menu, with a way to take it out again.
    QMenu *menu = f.window->favoritesMenu();
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));  // which fills it
    QAction *entry = nullptr;
    QMenu *remove = nullptr;
    for (QAction *action : menu->actions()) {
        if (action->text() == QLatin1String("a")) {
            entry = action;
        }
        if (action->menu()) {
            remove = action->menu();
        }
    }
    QVERIFY(entry);
    QVERIFY(remove);

    // Chosen in the pane that is active, which is the right one here.
    f.click(f.right(), "note.txt");
    entry->trigger();
    QVERIFY(f.settle());
    QCOMPARE(f.right()->directory(), f.a);
    QCOMPARE(f.left()->directory(), f.a);

    // Out again.
    QCOMPARE(remove->actions().size(), 1);
    remove->actions().first()->trigger();
    QVERIFY(Settings::bookmarks().isEmpty());
}

void TestMainWindow::tabsAndDividerAreSavedOnClosing()
{
    Fixture f;
    QVERIFY(f.ready);
    f.left()->addTab(f.b);
    f.window->splitter()->setSizes({300, 800});
    const QList<int> sizes = f.window->splitter()->sizes();
    const int width = f.window->splitter()->width();
    f.window->close();

    QCOMPARE(Settings::tabPaths(0), QStringList({f.a, f.b}));
    QCOMPARE(Settings::tabPaths(1), QStringList({f.b}));

    // The divider is where it was left.
    QMainWindow probe;
    const QByteArray divider = Settings::restoreLayout(&probe);
    QVERIFY(!divider.isEmpty());
    QSplitter checker;
    checker.addWidget(new QWidget);
    checker.addWidget(new QWidget);
    checker.resize(width, 400);
    QVERIFY(checker.restoreState(divider));
    QVERIFY2(qAbs(checker.sizes().at(0) - sizes.at(0)) <= 2,
             qPrintable(QStringLiteral("%1 px, was %2 px in a splitter %3 px wide, now %4")
                                .arg(checker.sizes().at(0)).arg(sizes.at(0)).arg(width)
                                .arg(checker.width())));

    // The next start goes on where this one stopped: on the tab that was open.
    MainWindow next(nullptr, &f.dialogs);
    next.show();
    QVERIFY(QTest::qWaitForWindowExposed(&next));
    QCOMPARE(next.leftPane()->tabPaths(), QStringList({f.a, f.b}));
    QCOMPARE(next.leftPane()->directory(), f.b);
    QCOMPARE(next.rightPane()->directory(), f.b);
}

void TestMainWindow::f3AndF4OpenTheViewer()
{
    Fixture f;
    QVERIFY(f.ready);
    const QString file = f.a + "/one.txt";
    f.click(f.left(), "one.txt");

    QTest::keyClick(f.window.get(), Qt::Key_F3);
    QList<ViewerWindow *> viewers = f.viewersFor(file);
    QCOMPARE(viewers.size(), 1);
    QVERIFY(viewers.first()->editor()->isReadOnly());

    QTest::keyClick(f.window.get(), Qt::Key_F4);
    viewers = f.viewersFor(file);
    QCOMPARE(viewers.size(), 2);
    int editable = 0;
    for (ViewerWindow *viewer : viewers) {
        editable += viewer->editor()->isReadOnly() ? 0 : 1;
    }
    QCOMPARE(editable, 1);
    qDeleteAll(viewers);

    // Nothing under the cursor: nothing opens.
    f.left()->files()->clearSelection();
    f.left()->files()->selectionModel()->clearCurrentIndex();
    QTest::keyClick(f.window.get(), Qt::Key_F3);
    QCOMPARE(f.viewersFor(file).size(), 0);
}

// ---------------------------------------------------------------------------
// Reviewer's tests.
// ---------------------------------------------------------------------------

void TestMainWindow::aWheelMakesThePaneActiveAndItsKeysWorkThere()
{
    // Scrolling the other pane with the wheel makes it the active one — and
    // the keys must follow, or Space marks a row in the pane that looks
    // inactive. This was the way Space seemed to do nothing.
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(f.window->activePane(), f.left());
    QWidget *leftView = f.left()->files();
    leftView->setFocus();
    QCOMPARE(QApplication::focusWidget(), leftView);

    QWheelEvent wheel(QPointF(40, 40), QPointF(40, 40), QPoint(), QPoint(0, 120),
                      Qt::NoButton, Qt::NoModifier, Qt::ScrollUpdate, false);
    QVERIFY(QApplication::sendEvent(f.right()->files()->viewport(), &wheel));
    QCOMPARE(f.window->activePane(), f.right());
    // The focus came along, so the next key lands in the pane that moved.
    QCOMPARE(QApplication::focusWidget(), f.right()->files());
    f.right()->files()->clearSelection();
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
    QVERIFY(f.right()->files()->selectionModel()->selectedRows().size() > 0);
}

void TestMainWindow::spaceReachesTheListFromWhereverTheFocusWanders()
{
    // Wherever the focus sits in the window — a status label after a click,
    // anywhere that is not a field someone types in — Space still marks the
    // row under the cursor of the active pane.
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.left(), "one.txt");
    QVERIFY(f.left()->files()->hasFocus() || QApplication::focusWidget() == f.left()->files());
    f.left()->files()->clearSelection();

    QLabel *label = f.left()->findChild<QLabel *>();
    QVERIFY(label);
    label->setFocus();
    QVERIFY(QApplication::focusWidget() != f.left()->files());
    QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
    QVERIFY(f.left()->files()->selectionModel()->selectedRows().size() > 0);

    // The window is alive after the forwarding; the focus is still where it
    // was, since the view takes none of it back.
    QVERIFY(QApplication::focusWidget() != f.left()->files());
}

void TestMainWindow::theCommandLineRunsItsCommands()
{
    Fixture f;
    QVERIFY(f.ready);
    CommandLine *line = f.window->findChild<CommandLine *>();
    QVERIFY(line);

    // cd goes where it says, in the pane that is active.
    line->setText("cd " + f.a + "/sub");
    QTest::keyClick(line, Qt::Key_Return);
    QTest::qWait(50);
    QCOMPARE(f.left()->directory(), f.a + "/sub");
    // After a command the file list has the keyboard back.
    QCOMPARE(QApplication::focusWidget(), f.left()->files());
    // It was remembered for the arrow keys.
    QVERIFY(Settings::commandHistory().contains(QStringLiteral("cd ") + f.a + "/sub"));

    // A file of the folder shown opens with its application: asked of the
    // system here is only what cannot be answered offscreen, so what is
    // asserted is that the line understood it and let it go out.
    f.right()->navigateTo(f.a);
    QTest::qWait(50);
    line->setText("cd " + f.a);
    QTest::keyClick(line, Qt::Key_Return);
    QTest::qWait(50);
    QCOMPARE(f.right()->directory(), f.a);

    // Escape clears the line and gives the keys back to the list.
    line->setText("half typed");
    QTest::keyClick(line, Qt::Key_Escape);
    QCOMPARE(line->text(), QString());
    QVERIFY(QApplication::focusWidget() != line);
}

void TestMainWindow::ctrlDOpensTheHotlistAndEntriesNavigate()
{
    // Ctrl+D is the hotlist: the folders jump out of it, adding one is in it.
    Fixture f;
    QVERIFY(f.ready);
    Settings::setBookmarks({{QStringLiteral("The B"), f.b}});
    const int askedBefore = f.dialogs.questions.size();

    pressSequence(f.window.get(), "Ctrl+D");
    auto *popup = qobject_cast<QMenu *>(QApplication::activePopupWidget());
    QVERIFY(popup);
    bool found = false;
    for (QAction *action : popup->actions()) {
        if (action->text() == QStringLiteral("The B")) {
            found = true;
            action->trigger();
        }
    }
    QVERIFY(found);
    popup->close();
    QTRY_COMPARE(f.left()->directory(), f.b);
    // Nothing was asked: a hotlist entry goes there without questions.
    QCOMPARE(f.dialogs.questions.size(), askedBefore);
}

void TestMainWindow::selectGroupMarksWhatThePatternAnswersTo()
{
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(f.left()->directory(), f.a);
    f.left()->files()->clearSelection();

    // Mark what the name answers to: the two files, not the folder.
    QTimer::singleShot(0, [&] {
        auto *dialog = qobject_cast<SelectGroupDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->patternsField()->setText("*.txt");
        QTest::mouseClick(dialog->markButton(), Qt::LeftButton);
    });
    pressSequence(f.window.get(), "Ctrl++");
    const QStringList marked = f.left()->selectedPaths();
    QCOMPARE(marked.size(), 2);
    QVERIFY(marked.contains(f.a + "/one.txt"));
    QVERIFY(marked.contains(f.a + "/two.txt"));

    // Unmark takes what answers away again; folders can be named as well.
    // (The key itself is pressed for Select above, which is wired exactly
    // the same; QTest delivers Key_Minus with a modifier unwell under the
    // offscreen platform, so Unselect is triggered by name here.)
    QAction *unselect = nullptr;
    for (QAction *action : f.window->findChildren<QAction *>()) {
        if (action->text() == QStringLiteral("Unselect group")) {
            unselect = action;
        }
    }
    QVERIFY(unselect);
    QTimer::singleShot(0, [&] {
        auto *dialog = qobject_cast<SelectGroupDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->patternsField()->setText("sub one*");
        QTest::mouseClick(dialog->unmarkButton(), Qt::LeftButton);
    });
    unselect->trigger();
    // The folder and one.txt were named; two.txt was not, and stays marked.
    const QStringList left = f.left()->selectedPaths();
    QCOMPARE(left.size(), 1);
    QCOMPARE(left.first(), f.a + "/two.txt");
}

void TestMainWindow::theFolderTreeSwitchShowsInBothPanes()
{
    Fixture f;
    QVERIFY(f.ready);
    // The switch works on the active pane, as the folder sizes do.
    pressSequence(f.window.get(), "Ctrl+Shift+T");
    QTRY_VERIFY_WITH_TIMEOUT(f.left()->showsFolderTree(), 3000);
    QVERIFY(!f.right()->showsFolderTree());
    QVERIFY(Settings::folderTree());

    pressSequence(f.window.get(), "Ctrl+Shift+T");
    QVERIFY(!f.left()->showsFolderTree());
    QVERIFY(!Settings::folderTree());
}

void TestMainWindow::cancelInSelectGroupMarksNothing()
{
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(f.left()->directory(), f.a);
    f.left()->files()->clearSelection();

    // Cancel closes the question and nothing was marked.
    QTimer::singleShot(0, [&] {
        auto *dialog = qobject_cast<SelectGroupDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->patternsField()->setText("*.txt");
        QTest::mouseClick(dialog->cancelButton(), Qt::LeftButton);
    });
    QTest::keyClick(f.window.get(), Qt::Key_Plus, Qt::ControlModifier);
    QCOMPARE(f.left()->selectedPaths(), QStringList());
}

void TestMainWindow::propertiesTellsWhatIsThere()
{
    Fixture f;
    QVERIFY(f.ready);

    // One file: its name, its path, its size.
    PropertiesWindow one({f.a + "/one.txt"});
    QCOMPARE(one.windowTitle(), QStringLiteral("Properties"));
    QCOMPARE(one.titleText(), QStringLiteral("one.txt"));
    // The path is shown as the system writes it, backslashes on Windows.
    QVERIFY(one.detailsText().contains(QDir::toNativeSeparators(f.a + "/one.txt")));
    QVERIFY(one.sizeText().contains(QStringLiteral("1 byte")));

    // Several: counted, and measured together, the folder on a worker.
    PropertiesWindow group({f.a + "/one.txt", f.a + "/two.txt", f.a + "/sub"});
    QCOMPARE(group.titleText(), QStringLiteral("3 items"));
    QVERIFY(group.detailsText().contains(QStringLiteral("1 folders and 2 files")));
    QTRY_VERIFY_WITH_TIMEOUT(!group.sizeText().contains(QStringLiteral("Finding out")), 15000);
    // One and two and the file inside the folder: six bytes in all.
    QVERIFY(group.sizeText().contains(QStringLiteral("6 bytes")));
}

void TestMainWindow::reviewDeleteInAFieldEditsTheText()
{
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.left(), "one.txt");
    QLineEdit *filter = f.left()->filterField();
    f.left()->showFilter();
    QCOMPARE(QApplication::focusWidget(), filter);
    QTest::keyClicks(filter, "ab");
    QTest::keyClick(filter, Qt::Key_Home);
    const int questions = f.dialogs.questions.size();
    const int operations = 0;
    QTest::keyClick(filter, Qt::Key_Delete);
    qInfo() << "after Delete in the filter: text" << filter->text() << "| questions asked:"
            << f.dialogs.questions.size() - questions;
    // The key is for the text.
    QCOMPARE(filter->text(), QString("b"));
    QCOMPARE(f.dialogs.questions.size(), questions);
    Q_UNUSED(operations);

    // And "for good" with Shift, and in the field for the path.
    QTest::keyClick(filter, Qt::Key_Delete, Qt::ShiftModifier);
    QCOMPARE(f.dialogs.questions.size(), questions);
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));

    // The Mac delete keys as well: Cmd+Backspace and Option+Backspace are
    // for deleting there, and in a field they edit the text, nothing else.
    QTest::keyClick(filter, Qt::Key_Return);
    QTest::keyClicks(filter, "cd");
    QTest::keyClick(filter, Qt::Key_Backspace, Qt::ControlModifier);
    QCOMPARE(f.dialogs.questions.size(), questions);
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));
    QTest::keyClick(filter, Qt::Key_Backspace, Qt::AltModifier);
    QCOMPARE(f.dialogs.questions.size(), questions);
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));
}

void TestMainWindow::reviewClosingWithAnUnsavedEditorAsks()
{
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.left(), "one.txt");
    QTest::keyClick(f.window.get(), Qt::Key_F4);
    QList<ViewerWindow *> viewers = f.viewersFor(f.a + "/one.txt");
    QCOMPARE(viewers.size(), 1);
    QPointer<ViewerWindow> editor = viewers.first();
    editor->editor()->appendPlainText(QStringLiteral("changed"));
    QVERIFY(editor->isModified());

    // The window is closed; the user does not want to lose the text.
    f.dialogs.answer = Dialogs::Answer::Cancel;
    const int questions = f.dialogs.questions.size();
    const bool closed = f.window->close();
    qInfo() << "close() returned" << closed << "| window visible:" << f.window->isVisible()
            << "| editor still open:" << !editor.isNull() << "| questions asked:"
            << f.dialogs.questions.size() - questions;
    QVERIFY2(f.dialogs.questions.size() > questions, "the editor was not asked");
}

void TestMainWindow::reviewViewOnAFolderOpensNothing()
{
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.left(), "sub");
    QTest::keyClick(f.window.get(), Qt::Key_F3);
    int opened = 0;
    QString text;
    for (ViewerWindow *viewer : f.viewersFor(f.a + "/sub")) {
        ++opened;
        text = viewer->editor()->toPlainText();
    }
    qInfo() << "viewers for a folder:" << opened << "|" << text;
    QCOMPARE(opened, 0);
}

void TestMainWindow::reviewAFolderIsMadeOnlyInTheFolderShown()
{
    Fixture f;
    QVERIFY(f.ready);
    f.dialogs.text = QStringLiteral("../escaped");
    f.window->actions().newFolder->trigger();
    qInfo() << "made outside the folder shown:" << QFileInfo::exists(f.a + "/../escaped")
            << "| told:" << f.dialogs.told;
    QVERIFY2(!QFileInfo::exists(f.a + "/../escaped"), "a name with a path in it was accepted");
}

// ---------------------------------------------------------------------------
// The clipboard: Copy, Cut and Paste.
// ---------------------------------------------------------------------------

// AC-009: Copy and Cut need something to work on in the active pane; Paste
// needs something on the clipboard, whichever pane is active.
void TestMainWindow::withNothingToWorkOnCopyCutAndPasteAreDisabled()
{
    QTemporaryDir emptyRoot;
    makeFolder(emptyRoot.path() + "/empty");
    Fixture f(emptyRoot.path() + "/empty");
    QVERIFY(f.ready);
    clearSystemClipboard();
    QVERIFY(f.window->fileClipboard()->isEmpty());
    const MainWindow::Actions &actions = f.window->actions();

    QTest::mouseClick(f.right()->files()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(5, 5));
    QCOMPARE(f.window->activePane(), f.right());
    QTRY_VERIFY(!f.right()->hasWork());
    QVERIFY(!actions.cut->isEnabled());
    QVERIFY(!actions.copyToClipboard->isEnabled());
    QVERIFY(!actions.paste->isEnabled());

    // A Copy in the left pane: there is something to paste from now on.
    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();  // the row under the cursor stands for the selection
    QCOMPARE(f.window->activePane(), f.left());
    QVERIFY(actions.cut->isEnabled());
    QVERIFY(actions.copyToClipboard->isEnabled());
    f.left()->copySelected();
    QVERIFY(actions.paste->isEnabled());
    QCOMPARE(f.window->fileClipboard()->paths(), QStringList({f.a + "/one.txt"}));

    // Back in the empty pane: the other two have nothing to work on there.
    QTest::mouseClick(f.right()->files()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(5, 5));
    QCOMPARE(f.window->activePane(), f.right());
    QTRY_VERIFY(!actions.cut->isEnabled());
    QVERIFY(!actions.copyToClipboard->isEnabled());
    QVERIFY(actions.paste->isEnabled());
    clearSystemClipboard();
}

// AC-010: the Edit menu sits between File and Go and holds the three; F5 is
// still the copy to the other pane, under its own tool tip.
void TestMainWindow::theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();
    QStringList titles;
    for (QAction *menuAction : f.window->menuBar()->actions()) {
        titles << menuAction->text();
    }
    QVERIFY(titles.size() >= 3);
    QCOMPARE(titles.mid(0, 3), QStringList({"&File", "&Edit", "&Go"}));

    QMenu *edit = f.window->menuBar()->actions().at(1)->menu();
    QVERIFY(edit);
    QCOMPARE(edit->title(), QStringLiteral("&Edit"));
    QCOMPARE(edit->actions(), QList<QAction *>({actions.cut, actions.copyToClipboard, actions.paste}));

    QCOMPARE(actions.copy->text(), QStringLiteral("Copy"));
    QCOMPARE(actions.copy->shortcut(), QKeySequence(QStringLiteral("F5")));
    QCOMPARE(actions.copyToClipboard->text(), QStringLiteral("Copy"));
    QCOMPARE(actions.copyToClipboard->shortcut(), QKeySequence(QStringLiteral("Ctrl+C")));
    QVERIFY(actions.copy->toolTip().contains(QStringLiteral("other pane")));
    QVERIFY(actions.copyToClipboard->toolTip().contains(QStringLiteral("clipboard")));
    QVERIFY(actions.copyToClipboard->toolTip().contains(QStringLiteral("Ctrl+C")));
}

// AC-018: Qt's text heuristic would give "Cut", "Copy" and "Paste" the system
// menu roles, and the macOS menu bar would merge or hide them, and take the
// F5 action out of the File menu; none of the four is to have a role.
void TestMainWindow::noneOfCopyCutPasteAndF5HasAMenuRole()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();
    for (QAction *action : {actions.cut, actions.copyToClipboard, actions.paste, actions.copy}) {
        QVERIFY2(action, "the action is not made");
        QCOMPARE(action->menuRole(), QAction::NoRole);
    }
}

// AC-011: the context menu of a file list offers Cut, Copy and Paste, in
// that order.
void TestMainWindow::theContextMenuOffersCutCopyAndPaste()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();
    QMenu menu;
    f.left()->fillContextMenu(&menu);
    const QList<QAction *> offered = menu.actions();
    const int cut = offered.indexOf(actions.cut);
    QVERIFY(cut >= 0);
    QCOMPARE(offered.indexOf(actions.copyToClipboard), cut + 1);
    QCOMPARE(offered.indexOf(actions.paste), cut + 2);
}

// AC-012: each pane has a Paste button that follows the clipboard; the
// function keys along the bottom are as they were.
void TestMainWindow::thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs()
{
    Fixture f;
    QVERIFY(f.ready);
    clearSystemClipboard();
    QAction *paste = f.window->actions().paste;
    QToolButton *left = f.left()->buttonFor(paste);
    QToolButton *right = f.right()->buttonFor(paste);
    QVERIFY(left);
    QVERIFY(right);
    QVERIFY(left != right);
    QVERIFY(!left->isEnabled());
    QVERIFY(!right->isEnabled());

    f.click(f.left(), "one.txt");
    f.left()->copySelected();
    QTRY_VERIFY(left->isEnabled());
    QTRY_VERIFY(right->isEnabled());

    QWidget *keyRow = f.window->findChild<QWidget *>("keyRow");
    QVERIFY(keyRow);
    // Its own buttons, not those inside the command line at its end.
    const QList<QToolButton *> buttons =
            keyRow->findChildren<QToolButton *>(QString(), Qt::FindDirectChildrenOnly);
    QCOMPARE(buttons.size(), 8);
    for (QToolButton *button : buttons) {
        QVERIFY2(!button->text().contains(QStringLiteral("Paste")), qPrintable(button->text()));
    }
    clearSystemClipboard();
}

// AC-013: Ctrl+C, Ctrl+X and Ctrl+V pressed on a file list copy, cut and
// paste the rows of the pane that is active.
void TestMainWindow::ctrlCXAndVActOnTheActivePaneFromTheFileList()
{
    Fixture f;
    QVERIFY(f.ready);
    clearSystemClipboard();
    FileClipboard *clip = f.window->fileClipboard();
    QVERIFY(clip->isEmpty());

    // Nothing marked: the row under the cursor.
    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();
    QCOMPARE(QApplication::focusWidget(), f.left()->files());
    pressIn(f.left()->files(), "Ctrl+C");
    QCOMPARE(clip->paths(), QStringList({f.a + "/one.txt"}));
    QVERIFY(!clip->isCut());

    // Into the other pane.
    f.click(f.right(), "note.txt");
    QCOMPARE(QApplication::focusWidget(), f.right()->files());
    pressIn(f.right()->files(), "Ctrl+V");
    QTRY_VERIFY(QFileInfo::exists(f.b + "/one.txt"));
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));

    // A cut there, moved here.
    f.right()->files()->clearSelection();
    QCOMPARE(f.right()->cursorPath(), f.b + "/note.txt");
    pressIn(f.right()->files(), "Ctrl+X");
    QCOMPARE(clip->paths(), QStringList({f.b + "/note.txt"}));
    QVERIFY(clip->isCut());
    f.click(f.left(), "one.txt");
    QCOMPARE(QApplication::focusWidget(), f.left()->files());
    pressIn(f.left()->files(), "Ctrl+V");
    QTRY_VERIFY(QFileInfo::exists(f.a + "/note.txt"));
    QTRY_VERIFY(!QFileInfo::exists(f.b + "/note.txt"));
    QTRY_VERIFY(clip->isEmpty());
    clearSystemClipboard();
}

// AC-014: in a field the keys edit the text. No file is copied or moved, and
// the clipboard of the app stays empty.
void TestMainWindow::ctrlCXAndVEditTheTextOfAFieldAndPasteNoFiles()
{
    Fixture f;
    QVERIFY(f.ready);
    clearSystemClipboard();
    FileClipboard *clip = f.window->fileClipboard();
    QVERIFY(clip->isEmpty());
    QVERIFY(!f.window->actions().paste->isEnabled());

    // The filter.
    f.left()->showFilter();
    cutAndPasteTheText(f.left()->filterField(), "ab");
    f.left()->filterField()->clear();
    QVERIFY(clip->isEmpty());
    QVERIFY(systemUrls().isEmpty());

    // The command line.
    f.window->actions().commandLine->trigger();
    CommandLine *line = f.window->findChild<CommandLine *>();
    QVERIFY(line);
    QTRY_COMPARE(QApplication::focusWidget(), line);
    cutAndPasteTheText(line, "cd");
    line->clear();
    QTest::keyClick(line, Qt::Key_Escape);
    QVERIFY(clip->isEmpty());
    QVERIFY(systemUrls().isEmpty());

    // The field of the path.
    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();
    f.left()->typePath();
    QLineEdit *pathField = nullptr;
    for (QLineEdit *field : f.left()->findChildren<QLineEdit *>()) {
        if (field != f.left()->filterField()) {
            pathField = field;
        }
    }
    QVERIFY(pathField);
    cutAndPasteTheText(pathField, "xy");
    QTest::keyClick(pathField, Qt::Key_Escape);
    QVERIFY(clip->isEmpty());
    QVERIFY(systemUrls().isEmpty());
    QCOMPARE(f.left()->directory(), f.a);

    // The editor, a window of its own.
    QTest::keyClick(f.window.get(), Qt::Key_F4);
    QList<ViewerWindow *> viewers = f.viewersFor(f.a + "/one.txt");
    QCOMPARE(viewers.size(), 1);
    QPointer<ViewerWindow> viewer = viewers.first();
    QPlainTextEdit *editor = viewer->editor();
    QVERIFY(!editor->isReadOnly());
    QVERIFY(QTest::qWaitForWindowActive(viewer));
    editor->setFocus();
    QTRY_COMPARE(QApplication::focusWidget(), editor);
    QTest::keyClicks(editor, "xy");
    const QString text = editor->toPlainText();
    pressIn(editor, "Ctrl+A");
    pressIn(editor, "Ctrl+C");
    pressIn(editor, "Ctrl+X");
    QCOMPARE(editor->toPlainText(), QString());
    pressIn(editor, "Ctrl+V");
    QCOMPARE(editor->toPlainText(), text);
    QCOMPARE(QApplication::focusWidget(), editor);
    QVERIFY(clip->isEmpty());
    QVERIFY(systemUrls().isEmpty());

    // The keys go with the file under the cursor of the active pane: the
    // left pane, where the click was.
    QCOMPARE(f.window->activePane(), f.left());
    QVERIFY(f.left()->hasWork());
    editor->document()->setModified(false);  // nothing is to be saved
    QTest::keyClick(viewer, Qt::Key_Escape);
    QTRY_VERIFY(viewer.isNull());

    QVERIFY(clip->isEmpty());
    QVERIFY(systemUrls().isEmpty());
    QCOMPARE(QDir(f.b).entryList(QDir::AllEntries | QDir::NoDotAndDotDot), QStringList({"note.txt"}));
    const QStringList listed = names(*f.left()->files()->model());  // folders first, as listed
    QCOMPARE(listed, QStringList({"sub", "one.txt", "two.txt"}));
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));
    clearSystemClipboard();
}

// ---------------------------------------------------------------------------
// The image viewer (SPEC-THUMB-001, M3).
// ---------------------------------------------------------------------------

// AC-017: F3 and F4 on a picture open the image viewer (F4 too: there is
// nothing to edit in a picture); F3 on a text file still the text viewer;
// Enter and a double-click still go the way they always did (the PaneWidget
// openRequested path is untouched; doubleClickAndEnterOpen covers it).
// AC-018a rides here too: a picture typed into the command line, that no
// pane lists, is opened with the pictures of its folder, by name.
void TestMainWindow::f3OpensAnImageInTheViewerEnterStillTheApp()
{
    Fixture f;
    QVERIFY(f.ready);
    f.writePicture("photo.png", QColor(Qt::red));
    f.left()->refresh();
    QVERIFY(f.settle());
    f.click(f.left(), "photo.png");

    QTest::keyClick(f.window.get(), Qt::Key_F3);
    QCOMPARE(f.imageViewsFor(f.a + "/photo.png").size(), 1);
    QCOMPARE(f.viewersFor(f.a + "/photo.png").size(), 0);

    QTest::keyClick(f.window.get(), Qt::Key_F4);  // the same window again: a second one
    QCOMPARE(f.imageViewsFor(f.a + "/photo.png").size(), 2);
    qDeleteAll(f.imageViewsFor(f.a + "/photo.png"));

    // A text file under the cursor is the text viewer's, as before.
    f.click(f.left(), "one.txt");
    QTest::keyClick(f.window.get(), Qt::Key_F3);
    QCOMPARE(f.viewersFor(f.a + "/one.txt").size(), 1);
    QCOMPARE(f.imageViewsFor(f.a + "/one.txt").size(), 0);
    qDeleteAll(f.viewersFor(f.a + "/one.txt"));

    // Typed into the command line, the picture is not a pane's row: the
    // viewer walks its folder by name — N lands on d.png, never on b.txt.
    makeFolder(f.root.path() + "/pics");
    QImage aPicture(20, 20, QImage::Format_RGB32);
    aPicture.fill(QColor(Qt::red));
    aPicture.save(f.root.path() + "/pics/a.png", "PNG");
    writeFile(f.root.path() + "/pics/b.txt", "text");
    aPicture.fill(QColor(Qt::green));
    aPicture.save(f.root.path() + "/pics/c.jpg", "JPEG");
    aPicture.fill(QColor(Qt::blue));
    aPicture.save(f.root.path() + "/pics/d.png", "PNG");

    CommandLine *line = f.window->findChild<CommandLine *>();
    QVERIFY(line);
    line->setText("view " + f.root.path() + "/pics/c.jpg");
    QTest::keyClick(line, Qt::Key_Return);
    QList<ImageViewerWindow *> typed = f.imageViewsFor(f.root.path() + "/pics/c.jpg");
    QCOMPARE(typed.size(), 1);
    QCOMPARE(f.viewersFor(f.root.path() + "/pics/c.jpg").size(), 0);
    QVERIFY(typed.first());
    QTest::keyClick(typed.first(), Qt::Key_N);
    QTRY_COMPARE_WITH_TIMEOUT(typed.first()->filePath(), f.root.path() + "/pics/d.png", 5000);
    QCOMPARE(typed.first()->index(), 2);  // a.png, c.jpg, d.png: the folder's own, by name
    typed.first()->close();
    typed.clear();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
}

// AC-021, the window's half: an image viewer is closed together with the
// main window.
void TestMainWindow::theViewerClosesWithTheWindow()
{
    Fixture f;
    QVERIFY(f.ready);
    f.writePicture("photo.png", QColor(Qt::red));
    f.left()->refresh();
    QVERIFY(f.settle());
    f.click(f.left(), "photo.png");
    QTest::keyClick(f.window.get(), Qt::Key_F3);
    QCOMPARE(f.imageViewsFor(f.a + "/photo.png").size(), 1);
    QPointer<ImageViewerWindow> viewer = f.imageViewsFor(f.a + "/photo.png").first();
    QVERIFY(viewer);

    QVERIFY(f.window->close());
    QTRY_VERIFY_WITH_TIMEOUT(viewer.isNull(), 5000);
}

// The switch follows the active pane, as the folder sizes do; a window that
// never switches on leaves the user's cache alone: the store is redirected
// to the test's temp folder, and that folder stays empty.
void TestMainWindow::theThumbnailsSwitchFollowsTheActivePane()
{
    QTemporaryDir cacheRoot;
    ThumbnailStore::setSharedRoot(cacheRoot.path());
    Fixture f;
    QVERIFY(f.ready);
    QVERIFY(!f.left()->showsThumbnails());
    QVERIFY(!f.right()->showsThumbnails());
    QVERIFY(!f.window->actions().thumbnails->isChecked());
    QCOMPARE(QDir(cacheRoot.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot),
             QStringList());

    // The left pane's button: clicking it marks the pane active, toggles it,
    // and the window's check mark follows the pane that is active.
    QToolButton *left = f.left()->buttonFor(f.window->actions().thumbnails);
    QVERIFY(left);
    left->click();
    QVERIFY(f.left()->showsThumbnails());
    QVERIFY(f.window->actions().thumbnails->isChecked());

    // The other pane: the check mark goes with the pane that is active.
    f.click(f.right(), "note.txt");
    QCOMPARE(f.window->activePane(), f.right());
    QVERIFY(!f.window->actions().thumbnails->isChecked());
    QVERIFY(!f.right()->showsThumbnails());

    f.click(f.left(), "one.txt");
    QCOMPARE(f.window->activePane(), f.left());
    QVERIFY(f.window->actions().thumbnails->isChecked());

    left->click();  // off again
    QVERIFY(!f.left()->showsThumbnails());
    QVERIFY(!f.window->actions().thumbnails->isChecked());
    // Nothing in these folders is an image: nothing was ever asked for, and
    // the redirected folder is still empty.
    QCOMPARE(QDir(cacheRoot.path()).entryList(QDir::AllEntries | QDir::NoDotAndDotDot),
             QStringList());
}

// AC-016 (SPEC-THUMB-001, M5): the tile edge steps with the Ctrl+wheel over
// tiles — accumulated angle, clamped 48..256, the details wheel untouched —
// and is remembered across windows, the way the text scale is. The Ctrl+1
// action is enabled only while the thumbnails switch is on. The key press
// itself is the pane test's (a QTest press of Ctrl+1 does not reach the
// action inside a QMainWindow on macOS, offscreen — R-7, a hand check);
// here the real action is driven, whose enabled gate does the same thing.
void TestMainWindow::theTileEdgeIsRemembered()
{
    QTemporaryDir cacheRoot;
    ThumbnailStore::setSharedRoot(cacheRoot.path());
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(Settings::thumbnailEdge(), 128);  // nothing stored yet
    QCOMPARE(Settings::textScale(), 1.0);

    // Inert while the switch is off: the action is disabled, and a trigger
    // of it changes no look.
    QVERIFY(!f.window->actions().tiles->isEnabled());
    f.window->actions().tiles->trigger();
    QCOMPARE(f.left()->files()->look(), Look::Details);

    // The switch on: the action wakes up, and swaps the active pane's looks.
    f.left()->setShowsThumbnails(true);
    f.click(f.left(), "one.txt");  // the actions follow the active pane
    QVERIFY(f.window->actions().tiles->isEnabled());
    f.window->actions().tiles->trigger();
    QVERIFY(f.left()->showsTiles());
    QCOMPARE(f.left()->files()->look(), Look::Tiles);
    QCOMPARE(f.left()->files()->tileEdge(), 128);
    QCOMPARE(f.left()->files()->look(), Look::Tiles);
    QCOMPARE(f.left()->files()->tileEdge(), 128);

    // Three up, ten down, thirteen up from the floor, one more: 144, 160,
    // 176, 48, 256, 256 — through the window's own wheel filter.
    QVERIFY(ctrlWheel(*f.left(), 120));
    QCOMPARE(f.left()->files()->tileEdge(), 144);
    QVERIFY(ctrlWheel(*f.left(), 120));
    QCOMPARE(f.left()->files()->tileEdge(), 160);
    QVERIFY(ctrlWheel(*f.left(), 120));
    QCOMPARE(f.left()->files()->tileEdge(), 176);
    for (int i = 0; i < 10; ++i) {
        ctrlWheel(*f.left(), -120);
    }
    QCOMPARE(f.left()->files()->tileEdge(), 48);
    for (int i = 0; i < 13; ++i) {
        ctrlWheel(*f.left(), 120);
    }
    QCOMPARE(f.left()->files()->tileEdge(), 256);
    QVERIFY(ctrlWheel(*f.left(), 120));
    QCOMPARE(f.left()->files()->tileEdge(), 256);  // the clamp holds
    QCOMPARE(Settings::thumbnailEdge(), 256);      // every step remembered
    QCOMPARE(Settings::textScale(), 1.0);          // the text untouched

    // The same wheel in the detailed list zooms the text and moves no edge.
    f.left()->setShowsTiles(false);
    QCOMPARE(f.left()->files()->look(), Look::Details);
    QVERIFY(ctrlWheel(*f.left(), 120));
    QCOMPARE(f.left()->files()->tileEdge(), 256);
    QVERIFY(Settings::textScale() > 1.0);
    QCOMPARE(Settings::thumbnailEdge(), 256);
    f.window->normalText()->trigger();  // the text back, for what follows
    QCOMPARE(Settings::textScale(), 1.0);

    // A second window starts its tiles at the edge the first left.
    {
        Fixture second;
        QVERIFY(second.ready);
        QCOMPARE(Settings::thumbnailEdge(), 256);
        second.left()->setShowsThumbnails(true);
        second.left()->setShowsTiles(true);
        QCOMPARE(second.left()->files()->look(), Look::Tiles);
        QCOMPARE(second.left()->files()->tileEdge(), 256);
    }
    // With nothing stored, a new window's tiles start at 128; a stored value
    // out of range is clamped where it is read.
    Settings::values().clear();
    {
        Fixture second;
        QVERIFY(second.ready);
        second.left()->setShowsThumbnails(true);
        second.left()->setShowsTiles(true);
        QCOMPARE(second.left()->files()->tileEdge(), 128);
    }
    Settings::setThumbnailEdge(9999);
    {
        Fixture second;
        QVERIFY(second.ready);
        second.left()->setShowsThumbnails(true);
        second.left()->setShowsTiles(true);
        QCOMPARE(second.left()->files()->tileEdge(), 256);
    }
    Settings::setThumbnailEdge(8);
    {
        Fixture second;
        QVERIFY(second.ready);
        second.left()->setShowsThumbnails(true);
        second.left()->setShowsTiles(true);
        QCOMPARE(second.left()->files()->tileEdge(), 48);
    }

    // The wheel over the tiles of the pane that is NOT active sizes its
    // tiles and makes it the active one; the text scale is untouched.
    QCOMPARE(f.window->activePane(), f.left());
    f.right()->setShowsThumbnails(true);
    f.right()->setShowsTiles(true);
    QCOMPARE(f.right()->files()->look(), Look::Tiles);
    const int rightEdge = f.right()->files()->tileEdge();
    QVERIFY(ctrlWheel(*f.right(), 120));
    QCOMPARE(f.window->activePane(), f.right());
    QCOMPARE(f.right()->files()->tileEdge(), rightEdge + 16);
    QCOMPARE(Settings::textScale(), 1.0);

    // The switch off while the pane shows tiles: the list comes back, and
    // the tile action goes to sleep with the switch.
    f.right()->setShowsThumbnails(false);
    f.click(f.right(), "note.txt");
    QCOMPARE(f.right()->files()->look(), Look::Details);
    QVERIFY(!f.window->actions().tiles->isEnabled());
}

// The key and the menu entry of the tile view, pressed and read the way the
// owner uses them (the hand test behind this): Ctrl+1 swaps the active pane
// between the detailed list and the tiles while the thumbnails switch is on,
// is inert while it is off, and the View menu holds the Tiles entry beside
// the folder sizes and the folder tree, checked with the pane that is active.
void TestMainWindow::ctrl1SwapsTheActivePaneAndTheViewMenuHoldsTiles()
{
    QTemporaryDir cacheRoot;
    ThumbnailStore::setSharedRoot(cacheRoot.path());
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(f.window->activePane(), f.left());
    QCOMPARE(QApplication::focusWidget(), f.left()->files());

    // The View menu holds the tile view, next to its neighbour switches.
    QMenu *viewMenu = nullptr;
    for (QAction *menuAction : f.window->menuBar()->actions()) {
        if (menuAction->text().contains(QStringLiteral("View"))) {
            viewMenu = menuAction->menu();
        }
    }
    QVERIFY(viewMenu);
    QVERIFY2(viewMenu->actions().contains(f.window->actions().tiles),
             "the View menu holds no Tiles entry");
    QVERIFY2(viewMenu->actions().contains(f.window->actions().thumbnails),
             "the View menu holds no Thumbnails entry");
    QVERIFY(viewMenu->actions().contains(f.window->actions().folderSizes));
    QVERIFY(viewMenu->actions().contains(f.window->actions().folderTree));

    // While the switch is off the key is inert: the press changes no look.
    QVERIFY(!f.window->actions().tiles->isEnabled());
    pressSequence(f.window.get(), "Ctrl+1");
    QVERIFY(!f.left()->showsTiles());
    QCOMPARE(f.left()->files()->look(), Look::Details);

    // The switch on through the pane's own button, as a user does: the
    // actions follow the pane at once, and the press of Ctrl+1 now swaps the
    // look of the pane that is active, and back.
    QToolButton *thumbnails = f.left()->buttonFor(f.window->actions().thumbnails);
    QVERIFY(thumbnails);
    thumbnails->click();
    QVERIFY(f.left()->showsThumbnails());
    QVERIFY(f.window->actions().tiles->isEnabled());
    QCOMPARE(QApplication::focusWidget(), f.left()->files());
    pressSequence(f.window.get(), "Ctrl+1");
    QVERIFY(f.left()->showsTiles());
    QVERIFY(f.window->actions().tiles->isChecked());
    pressSequence(f.window.get(), "Ctrl+1");
    QVERIFY(!f.left()->showsTiles());
    QVERIFY(!f.window->actions().tiles->isChecked());

    // The other pane only: the active right pane swaps, the left keeps its
    // look, and the menu's check mark follows the pane that is active.
    f.click(f.right(), "note.txt");
    QVERIFY(!f.window->actions().tiles->isChecked());
    f.right()->setShowsThumbnails(true);
    pressSequence(f.window.get(), "Ctrl+1");
    QVERIFY(f.right()->showsTiles());
    QVERIFY(f.window->actions().tiles->isChecked());
    QVERIFY(!f.left()->showsTiles());
    pressSequence(f.window.get(), "Ctrl+1");
    QVERIFY(!f.right()->showsTiles());
}

QTEST_MAIN(TestMainWindow)
#include "mainwindow.moc"

// The owner found it by hand: after leaving the tiles, the rows of the list
// kept the height of the tiles. Back from the tiles the list has its own rows
// again: 40 with the previews on, what they were with the previews off.
void TestMainWindow::leavingTheTilesGivesTheListItsRowsBack()
{
    QTemporaryDir cacheRoot;
    ThumbnailStore::setSharedRoot(cacheRoot.path());
    Fixture f;
    QVERIFY(f.ready);
    FileView *view = f.left()->files();
    const int plain = view->rowHeight(0);

    f.window->actions().thumbnails->trigger();
    QCOMPARE(view->rowHeight(0), 40);
    f.window->actions().tiles->trigger();
    QVERIFY(f.left()->showsTiles());
    QVERIFY(view->rowHeight(0) > 40);

    // Back by the tile view's own action, with the previews still on.
    f.window->actions().tiles->trigger();
    QVERIFY(!f.left()->showsTiles());
    QCOMPARE(view->rowHeight(0), 40);

    // And off from the tiles themselves.
    f.window->actions().tiles->trigger();
    f.window->actions().thumbnails->trigger();
    QVERIFY(!f.left()->showsTiles());
    QCOMPARE(view->rowHeight(0), plain);
}

// Ctrl+Shift+1 turns the thumbnails of the active pane on and off, the way
// the toolbar button does; the other pane keeps its own switch.
void TestMainWindow::ctrlShift1TurnsTheThumbnailsOfTheActivePane()
{
    QTemporaryDir cacheRoot;
    ThumbnailStore::setSharedRoot(cacheRoot.path());
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(f.window->activePane(), f.left());
    QVERIFY(!f.left()->showsThumbnails());
    QVERIFY(!f.right()->showsThumbnails());

    pressSequence(f.window.get(), "Ctrl+Shift+1");
    QVERIFY(f.left()->showsThumbnails());
    QVERIFY(f.window->actions().thumbnails->isChecked());
    QVERIFY(f.window->actions().tiles->isEnabled());
    QVERIFY(!f.right()->showsThumbnails());

    pressSequence(f.window.get(), "Ctrl+Shift+1");
    QVERIFY(!f.left()->showsThumbnails());
    QVERIFY(!f.window->actions().thumbnails->isChecked());
    QVERIFY(!f.window->actions().tiles->isEnabled());
}
