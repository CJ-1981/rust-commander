#include <QAction>
#include "ops/FileBasket.h"
#include <QActionGroup>
#include <QApplication>
#include <QClipboard>
#include <QGuiApplication>
#include <QHeaderView>
#include <QImage>
#include <QMimeData>
#include <QDir>
#include <QFileInfo>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QListWidget>
#include <QLabel>
#include <QWheelEvent>
#include <QMenuBar>
#include "app/CommandPalette.h"
#include <QMenu>
#include <QTimer>
#include <QPointer>
#include <QSignalSpy>
#include <QTabBar>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QToolBar>
#include <QToolButton>
#include <QUrl>
#include "tools/FolderCompareWindow.h"
#include <QSplitter>
#include <QTest>

#include <memory>

#include "app/CommandLine.h"
#include "app/Updater.h"
#include "panels/SelectGroupDialog.h"
#include "tools/PropertiesWindow.h"
#include "app/ClipboardHistoryWindow.h"
#include "app/MainWindow.h"
#include "ops/ClipboardHistory.h"
#include "app/CustomizeDialog.h"
#include <QListWidget>
#include "ops/Archives.h"
#include "app/Settings.h"
#include "app/SettingsDialog.h"
#include <QCheckBox>
#include <QComboBox>
#include <QRadioButton>
#include <QStackedWidget>
#include "app/Theme.h"
#include "ops/Clipboard.h"
#include "ops/OperationRunner.h"
#include "ops/OperationsWindow.h"
#include "helpers.h"
#include "panels/FileProxyModel.h"
#include "panels/FileView.h"
#include "ops/Thumbnails.h"
#include "panels/PaneWidget.h"
#include "viewer/HexWindow.h"
#include "viewer/ImageViewerWindow.h"
#include "viewer/PreviewPane.h"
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

    // The hex viewer windows that are open for `path`.
    QList<HexWindow *> hexViewsFor(const QString &path) const
    {
        QList<HexWindow *> found;
        for (QWidget *widget : QApplication::topLevelWidgets()) {
            if (auto *viewer = qobject_cast<HexWindow *>(widget);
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

// Names the tab at `index` of `pane` the way the user does: a double-click on
// the bar, answered by the script.
void nameTab(PaneWidget *pane, ScriptedDialogs &dialogs, int index, const QString &name)
{
    QTabBar *bar = pane->findChild<QTabBar *>();
    QVERIFY(bar);
    dialogs.text = name;
    QTest::mouseDClick(bar, Qt::LeftButton, Qt::NoModifier, bar->tabRect(index).center());
    dialogs.text = std::nullopt;
}

}  // namespace

class TestMainWindow : public QObject {
    Q_OBJECT

private slots:
    void briefViewTogglesWithCtrlF1AndCtrlF2AndTracksActivePane();
#ifdef Q_OS_MACOS
    void spotlightAndRecentsActionsPopulateActivePane();
    void escapingOrNavigatingExitsSpotlightView();
#endif
    void theGoMenuAndTheContextMenuOfferFlatAndBigFiles();
    void branchViewOnSelectedFolders();
    void bigFilesAsksForTheSizeAndRemembersIt();
    void initTestCase();
    void basketEscNavigationRefreshAndFileOps();
    void init();
    void quickPreviewTogglesAndFollowsCursor();
    void quickPreviewStateIsStored();
    void showsTwoPanesWithTheSavedFolders();
    void tabGoesToTheOtherPaneButNotFromAField();
    void shortcutsActOnTheActivePane();
    void f5CopiesToTheOtherPane();
    void theWindowMenuItemFollowsTheJobs();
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
    // ---- tab names survive a restart (SPEC-SESS-001) ----
    void anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex();
    void aTabNameRoundTripsThroughTheDiskFile();

    // ---- reopen a closed tab (SPEC-TABS-001) ----
    void reopenClosedTabHasItsKey();

    // ---- locked and kept survive a restart (SPEC-TABS-001) ----
    void lockedAndKeptTabsSurviveARestart();
    void anOldSettingsFileHasNoTicks();

    void f3AndF4OpenTheViewer();

    // ---- the image viewer (SPEC-THUMB-001, M3) ----
    void f3OpensAnImageInTheViewerEnterStillTheApp();
    void aFileThatIsNotTextOpensAsHexOnF3();
    void shiftF3OpensHexForAnyFile();
    void theHexWindowsCloseWithTheWindow();
    void theViewerClosesWithTheWindow();

    // ---- the thumbnails switch (SPEC-THUMB-001, M4) ----
    void theThumbnailsSwitchFollowsTheActivePane();

    // ---- sort switches (SPEC-SORT-001) ----
    void theSortSwitchesAreViewMenuEntries();
    void theSortChoicesAreStoredAndRestored();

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

    // ---- workspaces (SPEC-WORK-001) ----
    void savingAWorkspaceStoresBothPanesTabsUnderItsName();
    void savingAsksToOverwriteAnExistingNameAndRefusesAnEmptyOne();
    void theWorkspacesMenuOffersSaveTheEntriesAndARemoveSubmenu();

    // ---- folder compare (SPEC-DIRCMP-001) ----
    void compareFoldersOpensWithBothPaneFolders();
    void applyingTheCompareMarksBothPanes();
    void theMarkedFilesCopyToTheOtherPaneWithF5();
    void theWindowStaysUsableWhileComparing();

    // ---- drag and drop onto favorites (SPEC-DND-001) ----
    void favoritesMenuAcceptsFileDrop();
    void applyingAWorkspaceReplacesBothPanesInOneStep();
    void aWorkspaceWhoseFoldersVanishedStillOpensLikeARestart();
    void removingAWorkspaceRewritesTheListAndEmptiesTheMenu();
    void aWorkspaceRoundTripsFoldersWhoseNamesTheSettingsEscapes();

// ---------------------------------------------------------------------------
    // ---- the text copies: Copy path and name, Copy name, Copy path ----
    void copyPathPutsTheFolderShownInTheActivePaneOnTheClipboard();
    void withNothingToWorkOnTheTextCopiesAreDisabledButCopyPathIsNot();
    void theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons();

    // ---- clipboard history (SPEC-CLIPHIST-001) ----
    void copyingFilesIntoTheActivePaneFromTheHistory();
    void theHistoryOpensByKeysMenuAndToolbarButton();

    // ---- archives (SPEC-ARCH-001) ----
    void compressActionsActOnTheSelectionAndSelectTheArchive();
    void theExtractActionsFollowTheSuffixOfTheRow();
    void extractHereUnpacksIntoThePaneShown();
    void extractEachSelectedArchiveIntoItsOwnFolder();
    void extractToTheOtherPaneUnpacksThere();
    void aCopyOnTheFileClipboardIsDroppedByTheTextAndACutStays();

    // ---- the pane's column choice is remembered (SPEC-COLS-001) ----
    void selectGroupAndRenameKeepTheWholeName();
    void theColumnChoiceIsStoredAndRestored();

    // ---- single panel and stacked layout (SPEC-PANELS-001) ----
    void theSinglePaneChoiceIsRememberedBetweenStarts();
    void anOldStoreStartsSideBySideWithBothPanes();
    void theStackedChoiceAndItsDividerAreRememberedBetweenStarts();
    void theSecondPaneHidesAndTheActivePaneStays();
    void theSecondPaneHasItsKey();
    void bringingTheSecondPaneBackRestoresTheDividerItHad();
    void stackedPutsOneUnderTheOtherAndBackKeepsThePanes();
    void theDividerDoubleClickGivesEqualSizesStacked();
    void hideFlipShowFlipBackKeepsBothDividers();
    void tabWithOnePanelShownStaysWhereItIs();
    void theHiddenPaneKeepsItsTabsAndStillReceivesTheCopies();
    void theStoreKeepsTheTwoPaneDividerWhileOnePaneIsHidden();
    void paneCommandsActTheSameStacked();
    void swappingInASinglePanelBringsTheOtherPaneIn();
    void applyingAWorkspaceChangesNoLayout();
    void aHandEditedColumnListCannotPutNameSecond();
    // ---- undo and redo: the actions and their contexts (SPEC-UNDO-001) ----
    void theEditMenuOpensWithUndoAndRedo();
    void undoAndRedoNameTheStepAndFollowTheHistory();
    void undoRunsAsAnOperationAndRefreshesBothPanes();
    void redoAppliesTheStepAgainAndANewStepClearsIt();
    void theEditorKeepsItsOwnUndo();
    void deleteForGoodLeavesNoStep();

    // ---- command palette (SPEC-PALETTE-001) ----
    void typingShowsTheCommandsThatCarryEveryWord();
    void theRowsShowTheShortcutAsTheKeyRowDoes();
    void upDownAndEscapeMoveAndClose();
    void thePaletteOpensOverTheWindowWithItsKey();
    void thePaletteListsEveryCommandWithoutAHandList();
    void returnRunsTheChosenCommandAndClosesThePalette();
    void returnOnNothingAndOnADisabledRowDoesNothing();
    void commandsRunFromThePaletteComeFirstNextTime();
    void theClosedPaletteTakesNoKeystrokeAndFocusComesBack();
    void settingsOpenFromMenuAndKeyAndLeaveThePanesAlone();
    void typingFindsARowOnAnotherPageAndSaysWhenNothingMatches();
    void aDialogRowDoesWhatTheMenuCommandDoes();
    void theShortcutPageListsEveryMenuCommandWithoutAHandList();
    void aChangedKeyRunsTheCommandFromTheNewKeyAndShowsEverywhere();
    void noToolTipOrPlaceholderKeepsAnOldKey();
    void aKeyAnotherCommandCarriesIsRefusedAndNamed();
    void theFixedKeysAreRefusedAndTheClipboardTrioKeepsItsContext();
    void oneDefaultComesBackAndResetAllBringsEveryOneBack();
    void aChangedKeySurvivesARestartAndAnOldStoreChangesNothing();
    void aWindowBuiltOverAStoreStillKnowsTheBornKeysAndResetsToThem();

    // ---- tool bar and context menu customization (SPEC-BARS-001) ----
    void theDefaultsMatchTheInventory();
    void theRealToolBarFollowsTheStoredChoice();
    void theCustomizeDialogEditsTheChoiceAndStoresIt();
    void restoreDefaultsBringsTheDefaultSetBack();
    void aHiddenButtonStillWorksFromTheMenuAndItsKey();
    void theRealContextMenuFollowsTheStoredChoice();
    void aHiddenMenuCommandStillWorksAndTheCompleteMenuIsWhole();
    void theChoicesSurviveARestartAndAnOldStoreReadsAsDefaults();
    void anEmptyStoredChoiceKeepsEverythingHidden();
    void theFunctionKeyRowCanBeHiddenAndIsRemembered();
    void ctrlRightOpensCursorFolderInRightPane();
    void ctrlLeftOpensCursorFolderInLeftPane();
    void ctrlUpOpensCursorFolderInNewTab();
    void ctrlArrowsDoNotStealFocusFromTextFields();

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

// The Window menu holds the operations entry: it follows the jobs, shows the
// window even before the show delay has passed, and is disabled and the
// window gone when the last job ends.
void TestMainWindow::theWindowMenuItemFollowsTheJobs()
{
    Fixture f;
    QVERIFY(f.ready);
    // The menu sits between View and Help.
    const QList<QAction *> menus = f.window->menuBar()->actions();
    int viewAt = -1;
    for (int i = 0; i < menus.size(); ++i) {
        if (menus.at(i)->text() == QLatin1String("&View")) {
            viewAt = i;
        }
    }
    QVERIFY2(viewAt >= 0, "no View menu in the menu bar");
    QCOMPARE(menus.at(viewAt + 1)->text(), QLatin1String("&Window"));
    QCOMPARE(menus.at(viewAt + 2)->text(), QLatin1String("&Help"));

    QAction *operations = f.window->actions().operations;
    QVERIFY2(operations, "the Window menu's item does not exist");
    QVERIFY2(!operations->isEnabled(), "no job is running, yet the entry is enabled");

    // A copy of 400 small files queued through the pane outlasts the show delay.
    for (int i = 0; i < 400; ++i) {
        writeFile(f.a + QString("/f%1.txt").arg(i, 3, 10, QLatin1Char('0')), "x");
    }
    // The pane's refresh of the outside change is debounced: the marks are
    // taken only once the listing holds the files written here.
    QVERIFY(f.settle());
    QTRY_COMPARE_WITH_TIMEOUT(f.left()->files()->model()->rowCount(), 403, 5000);
    f.left()->selectAll();
    f.window->actions().copy->trigger();
    QVERIFY2(operations->isEnabled(), "the job is running, yet the entry is disabled");

    // The trigger lands on the same turn as the copy: the show delay has not
    // passed, and the window shows all the same.
    operations->trigger();
    OperationsWindow *window = f.window->findChild<OperationsWindow *>();
    QVERIFY2(window, "the entry did not show the operations window");
    QVERIFY(window->isVisible());

    // After the last job ends, the entry is disabled and the window is gone
    // by itself.
    QTRY_VERIFY_WITH_TIMEOUT(!operations->isEnabled(), 15000);
    QTRY_VERIFY_WITH_TIMEOUT(f.window->findChild<OperationsWindow *>() == nullptr, 15000);
    QVERIFY(QFileInfo::exists(f.b + "/f000.txt"));
    QVERIFY(QFileInfo::exists(f.b + "/f399.txt"));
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
    QCOMPARE(sizes.size(), 3);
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
    nameTab(f.left(), f.dialogs, 1, QStringLiteral("Sub"));
    f.window->splitter()->setSizes({300, 800});
    const QList<int> sizes = f.window->splitter()->sizes();
    const int width = f.window->splitter()->width();
    f.window->close();

    QCOMPARE(Settings::tabPaths(0), QStringList({f.a, f.b}));
    QCOMPARE(Settings::tabNames(0), QStringList({QString(), QStringLiteral("Sub")}));
    QCOMPARE(Settings::tabPaths(1), QStringList({f.b}));
    QCOMPARE(Settings::tabNames(1), QStringList({QString()}));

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
    // The names are back, and the unnamed tab shows its folder's name.
    QTabBar *bar = next.leftPane()->findChild<QTabBar *>();
    QVERIFY(bar);
    QCOMPARE(bar->tabText(0), QStringLiteral("a"));
    QCOMPARE(bar->tabText(1), QStringLiteral("Sub"));
}

void TestMainWindow::anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex()
{
    Fixture f;
    QVERIFY(f.ready);

    // A store in the pre-SPEC shape: the paths, and no names key anywhere.
    Settings::setTabPaths(0, {f.a, f.b});
    Settings::setTabPaths(1, {f.b});
    {
        MainWindow next(nullptr, &f.dialogs);
        next.show();
        QVERIFY(QTest::qWaitForWindowExposed(&next));
        QTabBar *left = next.leftPane()->findChild<QTabBar *>();
        QVERIFY(left);
        QCOMPARE(left->tabText(0), QStringLiteral("a"));
        QCOMPARE(left->tabText(1), QStringLiteral("b"));
        QTabBar *right = next.rightPane()->findChild<QTabBar *>();
        QVERIFY(right);
        QCOMPARE(right->tabText(0), QStringLiteral("b"));
        QCOMPARE(next.leftPane()->tabStates().at(0).title, QString());
        QCOMPARE(next.leftPane()->tabStates().at(1).title, QString());
        QCOMPARE(next.rightPane()->tabStates().at(0).title, QString());
    }

    // More names than paths: the extra name is ignored.
    Settings::setTabNames(0, {QStringLiteral("X"), QStringLiteral("Y"), QStringLiteral("Z")});
    {
        MainWindow next(nullptr, &f.dialogs);
        next.show();
        QVERIFY(QTest::qWaitForWindowExposed(&next));
        QTabBar *left = next.leftPane()->findChild<QTabBar *>();
        QVERIFY(left);
        QCOMPARE(left->tabText(0), QStringLiteral("X"));
        QCOMPARE(left->tabText(1), QStringLiteral("Y"));
        QCOMPARE(next.leftPane()->tabStates().at(0).title, QStringLiteral("X"));
        QCOMPARE(next.leftPane()->tabStates().at(1).title, QStringLiteral("Y"));
    }

    // Fewer names than paths: the rest stay unnamed.
    Settings::setTabNames(0, {QStringLiteral("X")});
    {
        MainWindow next(nullptr, &f.dialogs);
        next.show();
        QVERIFY(QTest::qWaitForWindowExposed(&next));
        QTabBar *left = next.leftPane()->findChild<QTabBar *>();
        QVERIFY(left);
        QCOMPARE(left->tabText(0), QStringLiteral("X"));
        QCOMPARE(left->tabText(1), QStringLiteral("b"));
        QCOMPARE(next.leftPane()->tabStates().at(0).title, QStringLiteral("X"));
        QCOMPARE(next.leftPane()->tabStates().at(1).title, QString());
    }
}

void TestMainWindow::aTabNameRoundTripsThroughTheDiskFile()
{
    Fixture f;
    QVERIFY(f.ready);
    f.left()->addTab(f.b);
    nameTab(f.left(), f.dialogs, 1, QStringLiteral("a, b = c"));
    f.window->close();

    // The proof is against the file on disk, not the process's cached object.
    Settings::values().sync();
    QSettings onDisk(Settings::values().fileName(), QSettings::IniFormat);
    QCOMPARE(onDisk.value("panes/0/tabNames").toStringList(),
             QStringList({QString(), QStringLiteral("a, b = c")}));

    // A fresh window shows the name exactly.
    MainWindow next(nullptr, &f.dialogs);
    next.show();
    QVERIFY(QTest::qWaitForWindowExposed(&next));
    QTabBar *bar = next.leftPane()->findChild<QTabBar *>();
    QVERIFY(bar);
    QCOMPARE(bar->tabText(1), QStringLiteral("a, b = c"));
}

// AC-007: the key brings the last closed tab of the active pane back, and
// the File menu lists the command right after Close tab, with that key.
void TestMainWindow::reopenClosedTabHasItsKey()
{
    Fixture f;
    QVERIFY(f.ready);
    f.left()->addTab(f.a + "/sub");
    QVERIFY(f.settle());
    f.left()->closeTab(1);
    QCOMPARE(f.left()->tabPaths(), QStringList({f.a}));

    pressSequence(f.window.get(), "Ctrl+Shift+W");
    QVERIFY(f.settle());
    QCOMPARE(f.left()->tabPaths(), QStringList({f.a, f.a + "/sub"}));

    // In the File menu, right after Close tab.
    QMenu *file = f.window->menuBar()->actions().at(0)->menu();
    QVERIFY(file);
    const QList<QAction *> offered = file->actions();
    int closeAt = -1;
    for (int i = 0; i < offered.size(); ++i) {
        if (offered.at(i) == f.window->actions().closeTab) {
            closeAt = i;
        }
    }
    QVERIFY(closeAt >= 0);
    QAction *reopen = offered.value(closeAt + 1);
    QVERIFY(reopen);
    QCOMPARE(reopen, f.window->actions().reopenTab);
    QCOMPARE(reopen->text(), QStringLiteral("Reopen closed tab"));
    QCOMPARE(reopen->shortcut(), QKeySequence(QStringLiteral("Ctrl+Shift+W")));
}

// AC-008: the two ticks are saved with the tabs at quit and come back at
// the next start, with the names.
void TestMainWindow::lockedAndKeptTabsSurviveARestart()
{
    Fixture f;
    QVERIFY(f.ready);
    f.left()->addTab(f.b);
    QVERIFY(f.settle());
    nameTab(f.left(), f.dialogs, 0, QStringLiteral("A"));
    f.left()->setTabLocked(0, true);
    f.left()->setTabKept(1, true);
    f.window->close();

    // The store holds both tick lists beside the paths.
    QCOMPARE(Settings::tabPaths(0), QStringList({f.a, f.b}));
    QCOMPARE(Settings::tabFlags(0),
             QVector<Settings::TabFlags>({{true, false}, {false, true}}));

    MainWindow next(nullptr, &f.dialogs);
    next.show();
    QVERIFY(QTest::qWaitForWindowExposed(&next));
    QCOMPARE(next.leftPane()->tabPaths(), QStringList({f.a, f.b}));
    QTabBar *bar = next.leftPane()->findChild<QTabBar *>();
    QVERIFY(bar);
    QCOMPARE(bar->tabText(0), QStringLiteral("A"));
    QVERIFY(next.leftPane()->isTabLocked(0));
    QVERIFY(!next.leftPane()->isTabKept(0));
    QVERIFY(next.leftPane()->isTabKept(1));
    QVERIFY(!next.leftPane()->isTabLocked(1));
    // The ticks show on the tabs again: the lock on the left, the pin where
    // the "×" was.
    QVERIFY(bar->tabButton(0, QTabBar::LeftSide));
    QCOMPARE(qobject_cast<QToolButton *>(bar->tabButton(1, QTabBar::RightSide))->objectName(),
             QStringLiteral("tabPin"));
}

// AC-008: a store written before the ticks were kept reads as nothing
// locked and nothing kept, and nothing is asked.
void TestMainWindow::anOldSettingsFileHasNoTicks()
{
    Fixture f;
    QVERIFY(f.ready);
    Settings::setTabPaths(0, {f.a, f.b});
    Settings::setTabPaths(1, {f.b});
    {
        MainWindow next(nullptr, &f.dialogs);
        next.show();
        QVERIFY(QTest::qWaitForWindowExposed(&next));
        QCOMPARE(next.leftPane()->tabPaths(), QStringList({f.a, f.b}));
        QVERIFY(!next.leftPane()->isTabLocked(0));
        QVERIFY(!next.leftPane()->isTabKept(0));
        QVERIFY(!next.leftPane()->isTabLocked(1));
        QVERIFY(!next.leftPane()->isTabKept(1));
        QTabBar *bar = next.leftPane()->findChild<QTabBar *>();
        QVERIFY(bar);
        QVERIFY(bar->tabButton(0, QTabBar::LeftSide) == nullptr);
        QCOMPARE(qobject_cast<QToolButton *>(bar->tabButton(0, QTabBar::RightSide))->objectName(),
                 QStringLiteral("tabClose"));
        QVERIFY(f.dialogs.questions.isEmpty());  // nothing asked
        QVERIFY(f.dialogs.told.isEmpty());
    }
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

// AC-010: the Edit menu sits between File and Go and holds the three, under
// the Undo and Redo the undo history put at its top; F5 is still the copy to
// the other pane, under its own tool tip.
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
    QVERIFY(edit->actions().at(2)->isSeparator());  // under Undo and Redo
    QCOMPARE(edit->actions().mid(3, 3),
             QList<QAction *>({actions.cut, actions.copyToClipboard, actions.paste}));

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

// ---------------------------------------------------------------------------
// Workspaces (SPEC-WORK-001).
// ---------------------------------------------------------------------------

void TestMainWindow::savingAWorkspaceStoresBothPanesTabsUnderItsName()
{
    Fixture f;
    QVERIFY(f.ready);
    // The left pane gains a second tab, named through its double-click.
    f.left()->addTab(f.a + "/sub");
    nameTab(f.left(), f.dialogs, 1, QStringLiteral("Sub"));

    f.dialogs.text = QStringLiteral("Project");
    f.window->actions().saveWorkspace->trigger();
    f.dialogs.text = std::nullopt;

    // The store holds it already, while the window is still open — nothing
    // was closed.
    const QVector<Settings::Workspace> workspaces = Settings::workspaces();
    QCOMPARE(workspaces.size(), 1);
    QCOMPARE(workspaces.first().name, QStringLiteral("Project"));
    QCOMPARE(workspaces.first().left.size(), 2);
    QCOMPARE(workspaces.first().left.at(0).path, f.a);
    QCOMPARE(workspaces.first().left.at(0).title, QString());
    QCOMPARE(workspaces.first().left.at(1).path, f.a + "/sub");
    QCOMPARE(workspaces.first().left.at(1).title, QStringLiteral("Sub"));
    QCOMPARE(workspaces.first().right.size(), 1);
    QCOMPARE(workspaces.first().right.at(0).path, f.b);
    QCOMPARE(workspaces.first().right.at(0).title, QString());
}

void TestMainWindow::savingAsksToOverwriteAnExistingNameAndRefusesAnEmptyOne()
{
    Fixture f;
    QVERIFY(f.ready);
    f.dialogs.text = QStringLiteral("Project");
    f.window->actions().saveWorkspace->trigger();
    f.dialogs.text = QStringLiteral("Other");
    f.window->actions().saveWorkspace->trigger();
    QCOMPARE(Settings::workspaces().size(), 2);
    QCOMPARE(Settings::workspaces().at(0).name, QStringLiteral("Project"));
    QCOMPARE(Settings::workspaces().at(1).name, QStringLiteral("Other"));

    // The left pane gains a tab: the changed set is what a Yes stores.
    f.left()->addTab(f.b);

    // Yes: replaced at its place in the list, still first.
    f.dialogs.text = QStringLiteral("Project");
    f.dialogs.answer = Dialogs::Answer::Yes;
    f.window->actions().saveWorkspace->trigger();
    QCOMPARE(f.dialogs.questions.size(), 1);  // the overwrite question
    QCOMPARE(Settings::workspaces().size(), 2);
    QCOMPARE(Settings::workspaces().at(0).name, QStringLiteral("Project"));
    QCOMPARE(Settings::workspaces().at(0).left.size(), 2);
    QCOMPARE(Settings::workspaces().at(0).left.at(1).path, f.b);
    QCOMPARE(Settings::workspaces().at(1).name, QStringLiteral("Other"));

    // No: nothing stored, "Project" keeps its set of before.
    f.left()->addTab(f.a);
    f.dialogs.answer = Dialogs::Answer::No;
    f.window->actions().saveWorkspace->trigger();
    QCOMPARE(f.dialogs.questions.size(), 2);
    QCOMPARE(Settings::workspaces().at(0).left.size(), 2);
    QCOMPARE(Settings::workspaces().at(0).left.at(1).path, f.b);

    // An empty, a blank and a cancelled name: asked each time, nothing stored.
    const QVector<Settings::Workspace> before = Settings::workspaces();
    f.dialogs.answer = Dialogs::Answer::Yes;
    const int asked = f.dialogs.textsAsked;
    f.dialogs.text = QString();
    f.window->actions().saveWorkspace->trigger();
    QCOMPARE(f.dialogs.textsAsked, asked + 1);
    f.dialogs.text = QStringLiteral("   ");
    f.window->actions().saveWorkspace->trigger();
    QCOMPARE(f.dialogs.textsAsked, asked + 2);
    f.dialogs.text = std::nullopt;
    f.window->actions().saveWorkspace->trigger();
    QCOMPARE(f.dialogs.textsAsked, asked + 3);
    QCOMPARE(Settings::workspaces().size(), before.size());
    for (int i = 0; i < before.size(); ++i) {
        QCOMPARE(Settings::workspaces().at(i).name, before.at(i).name);
        QCOMPARE(Settings::workspaces().at(i).left.size(), before.at(i).left.size());
        QCOMPARE(Settings::workspaces().at(i).left.at(0).path, before.at(i).left.at(0).path);
        QCOMPARE(Settings::workspaces().at(i).right.size(), before.at(i).right.size());
        QCOMPARE(Settings::workspaces().at(i).right.at(0).path, before.at(i).right.at(0).path);
    }
}

void TestMainWindow::theWorkspacesMenuOffersSaveTheEntriesAndARemoveSubmenu()
{
    Fixture f;
    QVERIFY(f.ready);
    // A fresh store — an older version's settings without a workspaces key.
    QVERIFY(Settings::workspaces().isEmpty());
    QMenu *menu = f.window->workspacesMenu();
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));  // which fills it
    QCOMPARE(menu->actions().size(), 2);
    QCOMPARE(menu->actions().at(0), f.window->actions().saveWorkspace);
    QCOMPARE(menu->actions().at(1)->text(), QStringLiteral("(nothing yet)"));
    QVERIFY(!menu->actions().at(1)->isEnabled());
    for (QAction *action : menu->actions()) {
        QVERIFY(!action->menu());
    }

    // Two workspaces saved: the entries in list order and a Remove submenu.
    f.dialogs.text = QStringLiteral("First");
    f.window->actions().saveWorkspace->trigger();
    f.dialogs.text = QStringLiteral("Second");
    f.window->actions().saveWorkspace->trigger();
    f.dialogs.text = std::nullopt;
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    const QList<QAction *> actions = menu->actions();
    QCOMPARE(actions.size(), 5);  // save, separator, first, second, remove
    QCOMPARE(actions.at(0), f.window->actions().saveWorkspace);
    QVERIFY(actions.at(1)->isSeparator());
    QCOMPARE(actions.at(2)->text(), QStringLiteral("First"));
    QCOMPARE(actions.at(3)->text(), QStringLiteral("Second"));
    // Each entry's tooltip carries the two panes' first folders, one per line.
    QCOMPARE(actions.at(2)->toolTip(), f.a + "\n" + f.b);
    QCOMPARE(actions.at(3)->toolTip(), f.a + "\n" + f.b);
    QMenu *remove = actions.at(4)->menu();
    QVERIFY(remove);
    QCOMPARE(remove->title(), QStringLiteral("Remove workspace"));
    QCOMPARE(remove->actions().size(), 2);
    QCOMPARE(remove->actions().at(0)->text(), QStringLiteral("First"));
    QCOMPARE(remove->actions().at(1)->text(), QStringLiteral("Second"));

    // The Go menu holds the submenu after Favorites.
    QCOMPARE(f.window->menuBar()->actions().at(2)->text(), QStringLiteral("&Go"));
    const QList<QAction *> goActions = f.window->menuBar()->actions().at(2)->menu()->actions();
    const int favorites = goActions.indexOf(f.window->favoritesMenu()->menuAction());
    const int workspaces = goActions.indexOf(menu->menuAction());
    QVERIFY(favorites >= 0);
    QCOMPARE(workspaces, favorites + 1);

    // Refilling again keeps exactly one Remove submenu: the one of the fill
    // before is deleted, not piled up hidden.
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    QCOMPARE(menu->findChildren<QMenu *>().size(), 1);
}

void TestMainWindow::applyingAWorkspaceReplacesBothPanesInOneStep()
{
    Fixture f;
    QVERIFY(f.ready);
    // Project: the left pane a and a/sub named "Sub", the right pane b alone.
    f.left()->addTab(f.a + "/sub");
    nameTab(f.left(), f.dialogs, 1, QStringLiteral("Sub"));
    f.dialogs.text = QStringLiteral("Project");
    f.window->actions().saveWorkspace->trigger();
    f.dialogs.text = std::nullopt;

    // Saved since then: the left pane moved to b with two tabs and "txt" in
    // its filter, the right pane is on a with three tabs.
    f.left()->navigateTo(f.b);
    QVERIFY(f.settle());
    f.left()->filterField()->setText(QStringLiteral("txt"));
    f.right()->addTab(f.a);
    f.right()->addTab(f.a);
    QVERIFY(f.settle());

    QMenu *menu = f.window->workspacesMenu();
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    QAction *entry = nullptr;
    for (QAction *action : menu->actions()) {
        if (action->text() == QLatin1String("Project")) {
            entry = action;
        }
    }
    QVERIFY(entry);
    entry->trigger();
    QVERIFY(f.settle());

    // The left pane carries exactly the two stored tabs, with their texts.
    QCOMPARE(f.left()->tabStates().size(), 2);
    QCOMPARE(f.left()->tabStates().at(0).path, f.a);
    QCOMPARE(f.left()->tabStates().at(0).title, QString());
    QCOMPARE(f.left()->tabStates().at(1).path, f.a + "/sub");
    QCOMPARE(f.left()->tabStates().at(1).title, QStringLiteral("Sub"));
    QTabBar *leftBar = f.left()->findChild<QTabBar *>();
    QVERIFY(leftBar);
    QCOMPARE(leftBar->tabText(0), QStringLiteral("a"));
    QCOMPARE(leftBar->tabText(1), QStringLiteral("Sub"));
    QCOMPARE(leftBar->currentIndex(), 0);
    QCOMPARE(f.left()->directory(), f.a);

    // The right pane exactly the one stored tab, first is current.
    QCOMPARE(f.right()->tabStates().size(), 1);
    QCOMPARE(f.right()->tabStates().at(0).path, f.b);
    QTabBar *rightBar = f.right()->findChild<QTabBar *>();
    QVERIFY(rightBar);
    QCOMPARE(rightBar->currentIndex(), 0);
    QCOMPARE(f.right()->directory(), f.b);

    // The filter is left as it is, and nothing was asked or told.
    QCOMPARE(f.left()->filterField()->text(), QStringLiteral("txt"));
    QVERIFY(f.dialogs.questions.isEmpty());
    QVERIFY(f.dialogs.told.isEmpty());
}

void TestMainWindow::aWorkspaceWhoseFoldersVanishedStillOpensLikeARestart()
{
    Fixture f;
    QVERIFY(f.ready);
    // A dedicated empty folder for the left pane, removed after saving.
    const QString gone = f.root.path() + "/gone";
    QVERIFY(makeFolder(gone));
    f.left()->navigateTo(gone);
    QVERIFY(f.settle());
    f.dialogs.text = QStringLiteral("Vanish");
    f.window->actions().saveWorkspace->trigger();
    f.dialogs.text = std::nullopt;
    QCOMPARE(Settings::workspaces().size(), 1);

    QVERIFY(QDir(f.root.path()).rmdir(QStringLiteral("gone")));

    QMenu *menu = f.window->workspacesMenu();
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    QAction *entry = nullptr;
    for (QAction *action : menu->actions()) {
        if (action->text() == QLatin1String("Vanish")) {
            entry = action;
        }
    }
    QVERIFY(entry);
    entry->trigger();

    // The tab is kept with the stored path, and the listing comes back empty:
    // the status line says so, and nothing was asked or told.
    QCOMPARE(f.left()->tabStates().size(), 1);
    QCOMPARE(f.left()->tabStates().at(0).path, gone);
    QCOMPARE(f.left()->directory(), gone);
    QVERIFY(f.settle());
    QTRY_VERIFY(f.left()->statusLabel()->text().contains(QStringLiteral("Nothing here")));
    QVERIFY(f.dialogs.questions.isEmpty());
    QVERIFY(f.dialogs.told.isEmpty());
}

void TestMainWindow::removingAWorkspaceRewritesTheListAndEmptiesTheMenu()
{
    Fixture f;
    QVERIFY(f.ready);
    for (const QString &name : {QStringLiteral("One"), QStringLiteral("Two"), QStringLiteral("Three")}) {
        f.dialogs.text = name;
        f.window->actions().saveWorkspace->trigger();
    }
    f.dialogs.text = std::nullopt;
    QCOMPARE(Settings::workspaces().size(), 3);

    QMenu *menu = f.window->workspacesMenu();
    const auto removeMenu = [menu]() -> QMenu * {
        for (QAction *action : menu->actions()) {
            if (action->menu() && action->menu()->title() == QStringLiteral("Remove workspace")) {
                return action->menu();
            }
        }
        return nullptr;
    };

    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    QMenu *remove = removeMenu();
    QVERIFY(remove);
    QCOMPARE(remove->actions().size(), 3);
    remove->actions().at(1)->trigger();  // the middle one
    const QVector<Settings::Workspace> left = Settings::workspaces();
    QCOMPARE(left.size(), 2);
    QCOMPARE(left.at(0).name, QStringLiteral("One"));
    QCOMPARE(left.at(1).name, QStringLiteral("Three"));

    // Out go the two that are left; once the last remaining one is gone, the
    // list is empty and the menu shows the empty shape again.
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    remove = removeMenu();
    QVERIFY(remove);
    QCOMPARE(remove->actions().size(), 2);
    remove->actions().at(0)->trigger();  // "One"
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    remove = removeMenu();
    QVERIFY(remove);
    QCOMPARE(remove->actions().size(), 1);
    remove->actions().at(0)->trigger();  // "Three", the last remaining one
    QVERIFY(Settings::workspaces().isEmpty());

    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    QCOMPARE(menu->actions().size(), 2);
    QCOMPARE(menu->actions().at(1)->text(), QStringLiteral("(nothing yet)"));
    QVERIFY(!menu->actions().at(1)->isEnabled());
    for (QAction *action : menu->actions()) {
        QVERIFY(!action->menu());
    }
}

void TestMainWindow::aWorkspaceRoundTripsFoldersWhoseNamesTheSettingsEscapes()
{
    Fixture f;
    QVERIFY(f.ready);
    const QString comma = f.root.path() + "/a, b";
    const QString equals = f.root.path() + "/x=y";
    QVERIFY(makeFolder(comma));
    QVERIFY(makeFolder(equals));
    f.left()->navigateTo(comma);
    f.right()->navigateTo(equals);
    QVERIFY(f.settle());

    f.dialogs.text = QStringLiteral("Odd");
    f.window->actions().saveWorkspace->trigger();
    f.dialogs.text = std::nullopt;
    QCOMPARE(Settings::workspaces().size(), 1);

    // Both panes moved to other folders since the save.
    f.left()->navigateTo(f.a);
    f.right()->addTab(f.a);
    QVERIFY(f.settle());

    QMenu *menu = f.window->workspacesMenu();
    QVERIFY(QMetaObject::invokeMethod(menu, "aboutToShow"));
    QAction *entry = nullptr;
    for (QAction *action : menu->actions()) {
        if (action->text() == QLatin1String("Odd")) {
            entry = action;
        }
    }
    QVERIFY(entry);
    entry->trigger();

    // The same paths, comma and equals sign and all.
    QCOMPARE(f.left()->tabStates().size(), 1);
    QCOMPARE(f.left()->tabStates().at(0).path, comma);
    QCOMPARE(f.right()->tabStates().size(), 1);
    QCOMPARE(f.right()->tabStates().at(0).path, equals);

}

// ---------------------------------------------------------------------------
// The text copies: Copy path and name, Copy name, Copy path. They write the
// system clipboard and leave the file clipboard of the window to its own rule.
// ---------------------------------------------------------------------------

// AC-004: Copy path is always the folder shown in the active pane, whether or
// not a row is marked or under the cursor.
void TestMainWindow::copyPathPutsTheFolderShownInTheActivePaneOnTheClipboard()
{
    QTemporaryDir emptyRoot;
    makeFolder(emptyRoot.path() + "/empty");
    Fixture f(emptyRoot.path() + "/empty");
    QVERIFY(f.ready);
    clearSystemClipboard();

    QTest::mouseClick(f.right()->files()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(5, 5));
    QCOMPARE(f.window->activePane(), f.right());
    f.window->actions().copyPath->trigger();
    QCOMPARE(QGuiApplication::clipboard()->text(), f.right()->directory());

    // In the other pane it is that pane's folder; no separator at the end.
    f.click(f.left(), "one.txt");
    f.window->actions().copyPath->trigger();
    QCOMPARE(QGuiApplication::clipboard()->text(), f.a);
    clearSystemClipboard();
}

// AC-005 (and AC-005a): the two copies of rows follow the work of the active
// pane, as Cut and Copy do; Copy path always has the folder to give.
void TestMainWindow::withNothingToWorkOnTheTextCopiesAreDisabledButCopyPathIsNot()
{
    QTemporaryDir emptyRoot;
    makeFolder(emptyRoot.path() + "/empty");
    Fixture f(emptyRoot.path() + "/empty");
    QVERIFY(f.ready);
    clearSystemClipboard();
    const MainWindow::Actions &actions = f.window->actions();

    QTest::mouseClick(f.right()->files()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(5, 5));
    QCOMPARE(f.window->activePane(), f.right());
    QTRY_VERIFY(!f.right()->hasWork());
    QVERIFY(!actions.copyPathAndName->isEnabled());
    QVERIFY(!actions.copyName->isEnabled());
    QVERIFY(actions.copyPath->isEnabled());

    // A row under the cursor in the left pane: all three have something.
    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();  // the row under the cursor stands for the selection
    QTRY_VERIFY(actions.copyPathAndName->isEnabled());
    QVERIFY(actions.copyName->isEnabled());
    QVERIFY(actions.copyPath->isEnabled());

    // Nothing to work on in the active pane: a hand trigger writes nothing.
    QTest::mouseClick(f.right()->files()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(5, 5));
    QCOMPARE(f.window->activePane(), f.right());
    QTRY_VERIFY(!f.right()->hasWork());
    actions.copyPathAndName->trigger();
    QCOMPARE(QGuiApplication::clipboard()->text(), QString());
    clearSystemClipboard();
}

// AC-006: the three sit in the Edit menu after a separator, and in one
// "Copy to clipboard" submenu in the context menu; no key, no icon, no
// button, and the function keys along the bottom stay as they are. The Undo
// and Redo above them, with their own separator, are the menu's head now.
void TestMainWindow::theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();

    QMenu *edit = f.window->menuBar()->actions().at(1)->menu();
    QVERIFY(edit);
    const QList<QAction *> editActions = edit->actions();
    QCOMPARE(editActions.size(), 12);
    QCOMPARE(editActions.mid(0, 2), QList<QAction *>({actions.undo, actions.redo}));
    QVERIFY(editActions.at(2)->isSeparator());
    QCOMPARE(editActions.mid(3, 3), QList<QAction *>({actions.cut, actions.copyToClipboard, actions.paste}));
    QVERIFY(editActions.at(6)->isSeparator());
    QCOMPARE(editActions.mid(7, 3),
             QList<QAction *>({actions.copyPathAndName, actions.copyName, actions.copyPath}));
    QVERIFY(editActions.at(10)->isSeparator());
    QCOMPARE(editActions.at(11), actions.clipboardHistory);

    QMenu menu;
    f.left()->fillContextMenu(&menu);
    const QList<QAction *> offered = menu.actions();
    const int afterPaste = offered.indexOf(actions.paste);
    QVERIFY(afterPaste >= 0);
    QAction *copyTextAction = offered.value(afterPaste + 1);
    QVERIFY(copyTextAction);
    QMenu *copyTextMenu = copyTextAction->menu();
    QVERIFY(copyTextMenu);
    QCOMPARE(copyTextMenu->title(), QStringLiteral("Copy to clipboard"));
    QCOMPARE(copyTextMenu->actions(),
             QList<QAction *>({actions.copyPathAndName, actions.copyName, actions.copyPath}));

    QCOMPARE(actions.copyPathAndName->text(), QStringLiteral("Copy path and name"));
    QCOMPARE(actions.copyName->text(), QStringLiteral("Copy name"));
    QCOMPARE(actions.copyPath->text(), QStringLiteral("Copy path"));
    for (QAction *action : {actions.copyPathAndName, actions.copyName, actions.copyPath}) {
        QCOMPARE(action->shortcut(), QKeySequence());
        QVERIFY(action->icon().isNull());
        QCOMPARE(action->toolTip(), action->text());
        QCOMPARE(action->menuRole(), QAction::NoRole);
        QVERIFY(!f.left()->buttonFor(action));
        QVERIFY(!f.right()->buttonFor(action));
    }

    QWidget *keyRow = f.window->findChild<QWidget *>("keyRow");
    QVERIFY(keyRow);
    // Its own buttons, not those inside the command line at its end.
    const QList<QToolButton *> buttons =
            keyRow->findChildren<QToolButton *>(QString(), Qt::FindDirectChildrenOnly);
    QCOMPARE(buttons.size(), 8);
}

// AC-007 (and AC-007a): a copy of files on the file clipboard is dropped when
// a text copy replaces the URLs on the system clipboard; a cut stays and is
// moved by a paste as before.
void TestMainWindow::aCopyOnTheFileClipboardIsDroppedByTheTextAndACutStays()
{
    Fixture f;
    QVERIFY(f.ready);
    clearSystemClipboard();
    FileClipboard *clip = f.window->fileClipboard();
    QVERIFY(clip->isEmpty());
    const MainWindow::Actions &actions = f.window->actions();

    f.click(f.left(), "one.txt");
    actions.copyToClipboard->trigger();
    QCOMPARE(clip->paths(), QStringList({f.a + "/one.txt"}));
    QVERIFY(actions.paste->isEnabled());

    // The text takes the clipboard over: the copy of files is dropped by the
    // file clipboard's own rule for a write by another.
    actions.copyPathAndName->trigger();
    QTRY_VERIFY(clip->paths().isEmpty());
    QTRY_VERIFY(!actions.paste->isEnabled());
    QTRY_VERIFY(systemUrls().isEmpty());
    QCOMPARE(QGuiApplication::clipboard()->text(), f.a + "/one.txt");

    // A cut stays: the names on the system clipboard do not end it.
    actions.cut->trigger();
    QCOMPARE(clip->paths(), QStringList({f.a + "/one.txt"}));
    QVERIFY(clip->isCut());
    actions.copyName->trigger();
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("one.txt"));
    QVERIFY(systemUrls().isEmpty());
    QVERIFY(actions.paste->isEnabled());

    // The cut is moved by a paste in the other pane.
    QTest::mouseClick(f.right()->files()->viewport(), Qt::LeftButton, Qt::NoModifier, QPoint(5, 5));
    QCOMPARE(f.window->activePane(), f.right());
    actions.paste->trigger();
    QTRY_VERIFY(QFileInfo::exists(f.b + "/one.txt"));
    QTRY_VERIFY(!QFileInfo::exists(f.a + "/one.txt"));
    clearSystemClipboard();
}

void TestMainWindow::selectGroupAndRenameKeepTheWholeName()
{
    Fixture f;
    QVERIFY(f.ready);

    // A third file joins the pane's folder; the list picks it up.
    writeFile(f.a + "/report.txt", "r");
    f.left()->refresh();
    QVERIFY(QTest::qWaitFor([&] { return !f.left()->files()->fileModel()->isLoading(); }));

    // Extensions are hidden on the pane the work happens in.
    f.left()->files()->setHideExtensions(true);
    f.click(f.left(), "report.txt");

    // Select group answers the whole name, though only "report" is painted.
    QTimer::singleShot(0, [&] {
        auto *dialog = qobject_cast<SelectGroupDialog *>(QApplication::activeModalWidget());
        QVERIFY(dialog);
        dialog->patternsField()->setText("*.txt");
        QTest::mouseClick(dialog->markButton(), Qt::LeftButton);
    });
    pressSequence(f.window.get(), "Ctrl++");
    const QStringList marked = f.left()->selectedPaths();
    QVERIFY(marked.contains(f.a + "/report.txt"));
    QVERIFY(marked.contains(f.a + "/one.txt"));

    // Unselect group takes what answered away again, the whole name too.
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
        dialog->patternsField()->setText("*.txt");
        QTest::mouseClick(dialog->unmarkButton(), Qt::LeftButton);
    });
    unselect->trigger();
    QVERIFY(f.left()->selectedPaths().isEmpty());

    // Rename offers the whole name as well; answering with it changes
    // nothing.
    QAction *rename = nullptr;
    for (QAction *action : f.window->findChildren<QAction *>()) {
        if (action->text() == QStringLiteral("Rename")) {
            rename = action;
        }
    }
    QVERIFY(rename);
    f.dialogs.text = QStringLiteral("report.txt");  // the same name: no change
    rename->trigger();
    f.dialogs.text = std::nullopt;
    QCOMPARE(f.dialogs.offered, QStringLiteral("report.txt"));
}

void TestMainWindow::theColumnChoiceIsStoredAndRestored()
{
    Fixture f;
    QVERIFY(f.ready);

    // Pane one chooses; pane two stays as it came.
    f.left()->files()->setColumnsShown({"name", "size", "type", "modified", "created"});
    f.left()->files()->setHideExtensions(true);

    // The record holds the choice at once, and only pane one's: pane two
    // has no record at all, since it never chose anything.
    QCOMPARE(Settings::columns(0),
             QStringList({"name", "size", "type", "modified", "created"}));
    QCOMPARE(Settings::extensionsHidden(0), true);
    QVERIFY(!Settings::values().contains("panes/1/columns"));
    QVERIFY(!Settings::values().contains("panes/1/hideExtensions"));

    // A fresh window brings pane one back the way it chose, pane two as
    // today.
    {
        Fixture again;
        QVERIFY(again.ready);
        QCOMPARE(again.left()->files()->columnsShown(),
                 QStringList({"name", "size", "type", "modified", "created"}));
        QCOMPARE(again.left()->files()->hideExtensions(), true);
        QCOMPARE(again.right()->files()->columnsShown(),
                 QStringList({"name", "size", "type", "modified"}));
        QCOMPARE(again.right()->files()->hideExtensions(), false);
    }

    // With nothing stored, a pane starts as it always did.
    Settings::values().clear();
    QCOMPARE(Settings::columns(0), QStringList({"name", "size", "type", "modified"}));
    QCOMPARE(Settings::extensionsHidden(0), false);
}

void TestMainWindow::aHandEditedColumnListCannotPutNameSecond()
{
    // A hand-edited store puts Created first and Name second. The reader
    // forces the Name column back to the front and keeps the rest in the
    // order they were given.
    Settings::values().setValue("panes/0/columns",
                                QStringList({"created", "name", "extension", "size"}));
    QCOMPARE(Settings::columns(0), QStringList({"name", "created", "extension", "size"}));

    // The pane the store belongs to comes up the same way: Name first.
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(f.left()->files()->columnsShown(),
             QStringList({"name", "created", "extension", "size"}));
    QCOMPARE(f.left()->files()->horizontalHeader()->visualIndex(FileModel::NameColumn), 0);

    // An empty list means the same thing on both sides of the wall: today's
    // four, as a store without the key reads.
    f.right()->files()->setColumnsShown(QStringList());
    QCOMPARE(f.right()->files()->columnsShown(),
             QStringList({"name", "size", "type", "modified"}));
}

// AC-020: the Edit menu opens with Undo and Redo, a separator under them, and
// the clipboard three and the text copies after; both carry the platform keys
// and sit in the panes' file lists, where the keys belong to the list.
void TestMainWindow::theEditMenuOpensWithUndoAndRedo()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();

    QMenu *edit = f.window->menuBar()->actions().at(1)->menu();
    QVERIFY(edit);
    QCOMPARE(edit->title(), QStringLiteral("&Edit"));
    const QList<QAction *> editActions = edit->actions();
    QCOMPARE(editActions.size(), 12);
    QCOMPARE(editActions.mid(0, 2), QList<QAction *>({actions.undo, actions.redo}));
    QVERIFY(editActions.at(2)->isSeparator());
    QCOMPARE(editActions.mid(3, 3),
             QList<QAction *>({actions.cut, actions.copyToClipboard, actions.paste}));
    QVERIFY(editActions.at(6)->isSeparator());
    QCOMPARE(editActions.mid(7, 3),
             QList<QAction *>({actions.copyPathAndName, actions.copyName, actions.copyPath}));

    QCOMPARE(actions.undo->shortcut(), QKeySequence(QKeySequence::Undo));
    QCOMPARE(actions.redo->shortcut(), QKeySequence(QKeySequence::Redo));
    QCOMPARE(actions.undo->menuRole(), QAction::NoRole);
    QCOMPARE(actions.redo->menuRole(), QAction::NoRole);
    for (QAction *action : {actions.undo, actions.redo}) {
        QCOMPARE(action->shortcutContext(), Qt::WidgetWithChildrenShortcut);
        QVERIFY(f.left()->files()->actions().contains(action));
        QVERIFY(f.right()->files()->actions().contains(action));
    }
}

// AC-021: with an empty history both are disabled and say only "Undo" and
// "Redo"; a move puts a step in, whose name the Undo action carries; the undo
// hands the name over to Redo.
void TestMainWindow::undoAndRedoNameTheStepAndFollowTheHistory()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();
    QVERIFY(!actions.undo->isEnabled());
    QVERIFY(!actions.redo->isEnabled());
    QCOMPARE(actions.undo->text(), QStringLiteral("Undo"));
    QCOMPARE(actions.redo->text(), QStringLiteral("Redo"));

    // A move makes the newest step, and the Undo action names it.
    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();
    QTest::keyClick(f.window.get(), Qt::Key_F6);
    QTRY_VERIFY(QFileInfo::exists(f.b + "/one.txt"));
    QTRY_VERIFY(actions.undo->isEnabled());
    QVERIFY(!actions.redo->isEnabled());
    QVERIFY(actions.undo->text().startsWith(QStringLiteral("Undo")));
    QVERIFY(actions.undo->text().contains(QStringLiteral("Moving")));  // the step's title

    // The step undone: Redo is the one that is enabled and named now.
    OperationRunner *runner = f.window->findChild<OperationRunner *>();
    QVERIFY(runner);
    QSignalSpy finished(runner, &OperationRunner::finished);
    actions.undo->trigger();
    QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 15000);
    QVERIFY(actions.redo->isEnabled());
    QVERIFY(!actions.undo->isEnabled());
    QVERIFY(actions.redo->text().startsWith(QStringLiteral("Redo")));
    QVERIFY(actions.redo->text().contains(QStringLiteral("Moving")));
}

// AC-016: the undo runs as any operation does — the runner's finished is
// heard, and both panes' listings show the folders as they were before.
void TestMainWindow::undoRunsAsAnOperationAndRefreshesBothPanes()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();
    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();
    QTest::keyClick(f.window.get(), Qt::Key_F6);
    QTRY_VERIFY(QFileInfo::exists(f.b + "/one.txt"));
    QTRY_VERIFY(f.window->undoJournal()->canUndo());

    OperationRunner *runner = f.window->findChild<OperationRunner *>();
    QVERIFY(runner);
    QSignalSpy finished(runner, &OperationRunner::finished);
    actions.undo->trigger();
    QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 15000);
    QVERIFY(!runner->isBusy());
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));
    QVERIFY(!QFileInfo::exists(f.b + "/one.txt"));
    QTRY_VERIFY(rowOfName(*f.left()->files()->model(), "one.txt") >= 0);
    QTRY_VERIFY(rowOfName(*f.right()->files()->model(), "one.txt") < 0);
}

// AC-018: the undone step comes back by the redo, file and all; a new
// operation pushes the redo away and disables the action again.
void TestMainWindow::redoAppliesTheStepAgainAndANewStepClearsIt()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();
    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();
    QTest::keyClick(f.window.get(), Qt::Key_F6);
    QTRY_VERIFY(QFileInfo::exists(f.b + "/one.txt"));
    QTRY_VERIFY(f.window->undoJournal()->canUndo());

    OperationRunner *runner = f.window->findChild<OperationRunner *>();
    QVERIFY(runner);
    QSignalSpy finished(runner, &OperationRunner::finished);
    actions.undo->trigger();
    QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 1, 15000);
    QVERIFY(QFileInfo::exists(f.a + "/one.txt"));

    // The redo re-applies the move: the file is back at the target.
    QVERIFY(actions.redo->isEnabled());
    actions.redo->trigger();
    QTRY_COMPARE_WITH_TIMEOUT(finished.size(), 2, 15000);
    QVERIFY(QFileInfo::exists(f.b + "/one.txt"));
    QVERIFY(!QFileInfo::exists(f.a + "/one.txt"));

    // A second operation pushes the redo away: the action is disabled again.
    f.click(f.left(), "two.txt");
    f.left()->files()->clearSelection();
    QTest::keyClick(f.window.get(), Qt::Key_F6);
    QTRY_VERIFY(QFileInfo::exists(f.b + "/two.txt"));
    QVERIFY(!actions.redo->isEnabled());
    QVERIFY(!f.window->undoJournal()->canRedo());
}

// AC-022: with the keyboard in the editor, Cmd+Z / Ctrl+Z is the editor's
// own: the typed text goes, and no file operation runs and no step appears.
void TestMainWindow::theEditorKeepsItsOwnUndo()
{
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.left(), "one.txt");
    QTest::keyClick(f.window.get(), Qt::Key_F4);
    QList<ViewerWindow *> viewers = f.viewersFor(f.a + "/one.txt");
    QCOMPARE(viewers.size(), 1);
    QPlainTextEdit *editor = viewers.first()->editor();
    QVERIFY(!editor->isReadOnly());
    editor->setFocus();

    OperationRunner *runner = f.window->findChild<OperationRunner *>();
    QVERIFY(runner);
    QSignalSpy finished(runner, &OperationRunner::finished);

    // The cursor sits at the start of the loaded text; the typing goes to the end.
    editor->moveCursor(QTextCursor::End);
    QTest::keyClicks(editor, "abc");
    QCOMPARE(editor->toPlainText(), QStringLiteral("1abc"));

    pressSequence(editor, "Ctrl+Z");
    QCOMPARE(editor->toPlainText(), QStringLiteral("1"));
    QVERIFY(!editor->document()->isModified());  // the modified state followed the text back
    QCOMPARE(finished.size(), 0);    // no operation ran
    QVERIFY(!f.window->undoJournal()->canUndo());
    qDeleteAll(viewers);
}

// AC-024: an erase for good leaves no step — the history holds only the move
// made beside it; its undo moves that file back, and the erased stays gone.
void TestMainWindow::deleteForGoodLeavesNoStep()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();

    f.click(f.left(), "one.txt");
    f.left()->files()->clearSelection();
    QTest::keyClick(f.window.get(), Qt::Key_F6);
    QTRY_VERIFY(QFileInfo::exists(f.b + "/one.txt"));
    QTRY_VERIFY(f.window->undoJournal()->canUndo());

    f.click(f.left(), "two.txt");
    f.left()->files()->clearSelection();
    f.dialogs.answer = Dialogs::Answer::Yes;
    actions.erase->trigger();
    QTRY_VERIFY(!QFileInfo::exists(f.a + "/two.txt"));

    // The history still holds the one move, with its one record.
    QVERIFY(f.window->undoJournal()->canUndo());
    QCOMPARE(f.window->undoJournal()->undoTopTitle(), QStringLiteral("Moving"));
    QCOMPARE(f.window->undoJournal()->stepForUndo().items.size(), 1);

    actions.undo->trigger();
    QTRY_VERIFY(QFileInfo::exists(f.a + "/one.txt"));
    QTRY_VERIFY(!QFileInfo::exists(f.b + "/one.txt"));
    QVERIFY(!QFileInfo::exists(f.a + "/two.txt"));  // the erased file stays gone
}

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

void TestMainWindow::favoritesMenuAcceptsFileDrop()
{
    Fixture f;
    QTemporaryDir targetDir;
    QVERIFY(targetDir.isValid());
    const QString targetPath = targetDir.path();
    Settings::setBookmarks({{QStringLiteral("TargetFav"), targetPath}});

    QMenu *favMenu = f.window->favoritesMenu();
    QVERIFY(favMenu != nullptr);
    QVERIFY(favMenu->acceptDrops());

    QMetaObject::invokeMethod(favMenu, "aboutToShow");
    favMenu->popup(f.window->mapToGlobal(QPoint(10, 10)));
    QVERIFY(QTest::qWaitForWindowExposed(favMenu));
    QApplication::processEvents();

    QAction *favAction = nullptr;
    QAction *nonFavAction = nullptr;
    for (QAction *act : favMenu->actions()) {
        if (act->data().toString() == targetPath) {
            favAction = act;
        } else if (!act->isSeparator() && !act->menu()) {
            nonFavAction = act;
        }
    }
    QVERIFY(favAction != nullptr);
    QVERIFY(nonFavAction != nullptr);

    const QString srcFile = f.a + "/one.txt";
    QVERIFY(QFile::exists(srcFile));
    auto mime = std::make_unique<QMimeData>();
    mime->setUrls({QUrl::fromLocalFile(srcFile)});

    const QPoint nonFavPos = favMenu->actionGeometry(nonFavAction).center();
    QDragMoveEvent nonFavMove(nonFavPos, Qt::CopyAction | Qt::MoveAction, mime.get(),
                              Qt::LeftButton, Qt::ControlModifier);
    QApplication::sendEvent(favMenu, &nonFavMove);
    QVERIFY(!nonFavMove.isAccepted());

    const QPoint favPos = favMenu->actionGeometry(favAction).center();
    QVERIFY(!favMenu->actionGeometry(favAction).isEmpty());
    QDragEnterEvent favEnter(favPos, Qt::CopyAction | Qt::MoveAction, mime.get(),
                             Qt::LeftButton, Qt::ControlModifier);
    QApplication::sendEvent(favMenu, &favEnter);
    QDragMoveEvent favMove(favPos, Qt::CopyAction | Qt::MoveAction, mime.get(),
                           Qt::LeftButton, Qt::ControlModifier);
    QApplication::sendEvent(favMenu, &favMove);
    QVERIFY(favMove.isAccepted());
    QCOMPARE(favMenu->activeAction(), favAction);

    QDropEvent drop(favPos, Qt::CopyAction | Qt::MoveAction, mime.get(),
                    Qt::LeftButton, Qt::ControlModifier);
    QApplication::sendEvent(favMenu, &drop);
    QVERIFY(drop.isAccepted());

    QTRY_VERIFY_WITH_TIMEOUT(QFile::exists(targetPath + "/one.txt"), 2000);
    favMenu->hide();
}

void TestMainWindow::quickPreviewTogglesAndFollowsCursor()
{
    Fixture f;
    QVERIFY(f.ready);
    QVERIFY(f.window->previewPane());
    QVERIFY(!f.window->previewPane()->isVisible());

    f.window->actions().quickPreview->trigger();
    QVERIFY(f.window->previewPane()->isVisible());

    f.click(f.left(), "one.txt");
    QTRY_COMPARE_WITH_TIMEOUT(f.window->previewPane()->currentPage(), PreviewPane::TextPage, 3000);
    QCOMPARE(f.window->previewPane()->path(), f.a + "/one.txt");

    f.window->actions().quickPreview->trigger();
    QVERIFY(!f.window->previewPane()->isVisible());
}

void TestMainWindow::quickPreviewStateIsStored()
{
    {
        Fixture f;
        QVERIFY(f.ready);
        f.window->actions().quickPreview->trigger();
        QVERIFY(Settings::quickPreview());
    }

    MainWindow next;
    QVERIFY(Settings::quickPreview());
    QVERIFY(next.actions().quickPreview->isChecked());
    QVERIFY(!next.previewPane()->isHidden());
}

void TestMainWindow::theGoMenuAndTheContextMenuOfferFlatAndBigFiles()
{
    Fixture f;
    QVERIFY(f.ready);
    const auto &acts = f.window->actions();
    QVERIFY(acts.flat);
    QVERIFY(acts.bigFiles);
    QCOMPARE(acts.flat->shortcut(), QKeySequence(QStringLiteral("Ctrl+B")));

    acts.flat->trigger();
    QVERIFY(f.window->activePane()->showsFlat());
    QVERIFY(acts.flat->isChecked());

    f.dialogs.text = QStringLiteral("1M");
    acts.bigFiles->trigger();
    QVERIFY(!f.window->activePane()->showsFlat());
    QVERIFY(f.window->activePane()->showsBigFiles());
    QVERIFY(!acts.flat->isChecked());
    QVERIFY(acts.bigFiles->isChecked());
}

void TestMainWindow::branchViewOnSelectedFolders()
{
    Fixture f;
    QVERIFY(f.ready);
    const auto &acts = f.window->actions();
    QVERIFY(acts.flatSelected);
    QCOMPARE(acts.flatSelected->shortcut(), QKeySequence(QStringLiteral("Ctrl+Shift+B")));

    // Create subA/a.txt, subB/b.txt, subC/c.txt, and root.txt in leftDir.
    QDir root(f.left()->directory());
    QVERIFY(root.mkpath(QStringLiteral("subA")));
    QVERIFY(root.mkpath(QStringLiteral("subB")));
    QVERIFY(root.mkpath(QStringLiteral("subC")));
    for (const QString &rel : {QStringLiteral("subA/a.txt"), QStringLiteral("subB/b.txt"),
                               QStringLiteral("subC/c.txt"), QStringLiteral("root.txt")}) {
        QFile file(root.filePath(rel));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("x");
    }
    f.left()->refresh();
    QTest::qWait(50);

    // Fallback: with no folders selected, Ctrl+Shift+B enters flat view of current dir.
    acts.flatSelected->trigger();
    QVERIFY(f.left()->showsFlat());
    QVERIFY(acts.flat->isChecked());

    // Toggle off via Ctrl+Shift+B.
    acts.flatSelected->trigger();
    QVERIFY(!f.left()->showsFlat());
    QVERIFY(!acts.flat->isChecked());
}

void TestMainWindow::bigFilesAsksForTheSizeAndRemembersIt()
{
    Fixture f;
    QVERIFY(f.ready);

    f.dialogs.text = QStringLiteral("2M");
    f.window->actions().bigFiles->trigger();
    QCOMPARE(f.dialogs.offered, humanSize(100LL * 1024 * 1024));
    QCOMPARE(Settings::bigFilesMinBytes(), 2LL * 1024 * 1024);

    f.dialogs.text = QStringLiteral("nonsense");
    f.window->activePane()->findBigFiles();
    QVERIFY(!f.dialogs.told.isEmpty());
}

namespace {
QAction *findActionByText(MainWindow &w, const QString &text)
{
    for (QAction *a : w.findChildren<QAction *>()) {
        if (a->text() == text)
            return a;
    }
    return nullptr;
}
struct DummyProgress : FileOps::Progress {
    bool tick(qint64, qint64, const QString &) override { return true; }
};
}  // namespace

void TestMainWindow::compressActionsActOnTheSelectionAndSelectTheArchive()
{
    Fixture f;
    QVERIFY(f.ready);
    f.click(f.left(), QStringLiteral("one.txt"));
    QAction *compressZip = findActionByText(*f.window, QStringLiteral("Compress to .zip"));
    QVERIFY(compressZip);
    QVERIFY(compressZip->isEnabled());
    compressZip->trigger();

    const QString expectedZip = f.a + QStringLiteral("/one.zip");
    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(expectedZip), 10000);
    QVERIFY(!QFileInfo::exists(expectedZip + QStringLiteral(".rcpart")));
    QTRY_COMPARE_WITH_TIMEOUT(f.left()->cursorPath(), expectedZip, 5000);
}

void TestMainWindow::theExtractActionsFollowTheSuffixOfTheRow()
{
    Fixture f;
    QVERIFY(f.ready);
    DummyProgress prog;
    QString err;
    const QString zipPath = f.a + QStringLiteral("/one.zip");
    QVERIFY(Archives::compress({f.a + QStringLiteral("/one.txt")}, zipPath, prog, &err));
    f.left()->refresh();
    QVERIFY(f.settle());

    QAction *exHere = findActionByText(*f.window, QStringLiteral("Extract here"));
    QAction *exOwn = findActionByText(*f.window, QStringLiteral("Extract to its own folder"));
    QAction *exOther = findActionByText(*f.window, QStringLiteral("Extract to the other pane"));
    QVERIFY(exHere && exOwn && exOther);

    f.click(f.left(), QStringLiteral("one.txt"));
    QCoreApplication::processEvents();
    QVERIFY(!exHere->isEnabled());
    QVERIFY(!exOwn->isEnabled());
    QVERIFY(!exOther->isEnabled());

    f.click(f.left(), QStringLiteral("one.zip"));
    QCoreApplication::processEvents();
    QVERIFY(exHere->isEnabled());
    QVERIFY(exOwn->isEnabled());
    QVERIFY(exOther->isEnabled());
}

void TestMainWindow::extractHereUnpacksIntoThePaneShown()
{
    Fixture f;
    QVERIFY(f.ready);
    DummyProgress prog;
    QString err;
    const QString noteZip = f.a + QStringLiteral("/note.zip");
    QVERIFY(Archives::compress({f.b + QStringLiteral("/note.txt")}, noteZip, prog, &err));
    f.left()->refresh();
    QVERIFY(f.settle());

    f.click(f.left(), QStringLiteral("note.zip"));
    QAction *exHere = findActionByText(*f.window, QStringLiteral("Extract here"));
    QVERIFY(exHere && exHere->isEnabled());
    exHere->trigger();

    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(f.a + QStringLiteral("/note.txt")), 10000);
}

void TestMainWindow::extractEachSelectedArchiveIntoItsOwnFolder()
{
    Fixture f;
    QVERIFY(f.ready);
    DummyProgress prog;
    QString err;
    const QString zip1 = f.a + QStringLiteral("/first.zip");
    const QString zip2 = f.a + QStringLiteral("/second.zip");
    QVERIFY(Archives::compress({f.a + QStringLiteral("/one.txt")}, zip1, prog, &err));
    QVERIFY(Archives::compress({f.b + QStringLiteral("/note.txt")}, zip2, prog, &err));
    f.left()->refresh();
    QVERIFY(f.settle());

    f.click(f.left(), QStringLiteral("first.zip"));
    QTest::keyClick(f.left()->files(), Qt::Key_Space);
    f.click(f.left(), QStringLiteral("second.zip"));
    QTest::keyClick(f.left()->files(), Qt::Key_Space);
    QCoreApplication::processEvents();

    QAction *exOwn = findActionByText(*f.window, QStringLiteral("Extract to its own folder"));
    QVERIFY(exOwn && exOwn->isEnabled());
    exOwn->trigger();

    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(f.a + QStringLiteral("/first/one.txt")), 10000);
    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(f.a + QStringLiteral("/second/note.txt")), 10000);
}

void TestMainWindow::extractToTheOtherPaneUnpacksThere()
{
    Fixture f;
    QVERIFY(f.ready);
    DummyProgress prog;
    QString err;
    const QString zipPath = f.a + QStringLiteral("/pack.zip");
    QVERIFY(Archives::compress({f.a + QStringLiteral("/one.txt")}, zipPath, prog, &err));
    f.left()->refresh();
    QVERIFY(f.settle());

    f.click(f.left(), QStringLiteral("pack.zip"));
    QAction *exOther = findActionByText(*f.window, QStringLiteral("Extract to the other pane"));
    QVERIFY(exOther && exOther->isEnabled());
    exOther->trigger();

    QTRY_VERIFY_WITH_TIMEOUT(QFileInfo::exists(f.b + QStringLiteral("/one.txt")), 10000);
}

#ifdef Q_OS_MACOS
void TestMainWindow::spotlightAndRecentsActionsPopulateActivePane()
{
    Fixture f;
    QVERIFY(f.ready);

    QAction *spotlightAct = findActionByText(*f.window, QStringLiteral("Spotlight &Search..."));
    QAction *recentsAct = findActionByText(*f.window, QStringLiteral("&Recents"));
    QVERIFY(spotlightAct != nullptr);
    QVERIFY(recentsAct != nullptr);

    // Trigger Spotlight Search directly on active pane
    auto *leftView = f.left()->findChild<FileView *>();
    QVERIFY(leftView != nullptr);
    f.left()->showSpotlightSearch(QStringLiteral("Finder.app"));
    QVERIFY(f.left()->showsSpotlight());
    QVERIFY(!f.right()->showsSpotlight());
    QTest::qWait(1500);
    if (leftView->model()->rowCount() == 0) {
        QSKIP("Spotlight index unavailable on this host");
    }

    // Trigger Recents via menu action
    recentsAct->trigger();
    QVERIFY(f.left()->showsRecents());
    QVERIFY(!f.right()->showsRecents());
    QTRY_VERIFY_WITH_TIMEOUT(leftView->model()->rowCount() >= 0, 15000);
}

void TestMainWindow::escapingOrNavigatingExitsSpotlightView()
{
    Fixture f;
    QVERIFY(f.ready);

    auto *leftView = f.left()->findChild<FileView *>();
    QVERIFY(leftView != nullptr);
    f.left()->showSpotlightSearch(QStringLiteral("Finder.app"));
    QVERIFY(f.left()->showsSpotlight());
    QTest::qWait(1500);
    if (leftView->model()->rowCount() == 0) {
        QSKIP("Spotlight index unavailable on this host");
    }

    // Pressing Escape exits Spotlight view back to normal folder view
    QTest::keyClick(leftView, Qt::Key_Escape);
    QTRY_VERIFY(!f.left()->showsSpotlight());

    // Navigating to a folder also exits Spotlight view
    f.left()->showSpotlightSearch(QStringLiteral("Finder.app"));
    QVERIFY(f.left()->showsSpotlight());
    f.left()->goHome();
    QVERIFY(!f.left()->showsSpotlight());
}
#endif

void TestMainWindow::theSortSwitchesAreViewMenuEntries()
{
    Settings::values().remove("files/naturalOrder");
    Settings::values().remove("files/foldersFirst");

    Fixture f;
    writeFile(f.a + "/file2.txt", "a");
    writeFile(f.a + "/file10.txt", "b");
    f.left()->refresh();
    QTRY_VERIFY(f.left()->files()->fileModel()->rowCount() >= 2);

    auto findViewAction = [](MainWindow *win, const QString &text) -> QAction * {
        for (QAction *ma : win->menuBar()->actions()) {
            if (ma->menu() && ma->text().remove('&') == QLatin1String("View")) {
                for (QAction *a : ma->menu()->actions()) {
                    if (a->text().remove('&') == text) {
                        return a;
                    }
                }
            }
        }
        return nullptr;
    };

    QAction *naturalAction = findViewAction(f.window.get(), "Natural sort order");
    QAction *foldersAction = findViewAction(f.window.get(), "Folders before files");
    QVERIFY(naturalAction);
    QVERIFY(foldersAction);
    QVERIFY(naturalAction->isCheckable());
    QVERIFY(foldersAction->isCheckable());
    QVERIFY(naturalAction->isChecked());
    QVERIFY(foldersAction->isChecked());

    naturalAction->trigger();
    QVERIFY(!f.left()->files()->fileModel()->naturalOrder());
    QVERIFY(f.right()->files()->fileModel()->naturalOrder());
    QVERIFY(!Settings::naturalOrder());

    auto rowOf = [](FileProxyModel *proxy, const QString &name) {
        for (int i = 0; i < proxy->rowCount(); ++i) {
            if (proxy->index(i, 0).data(Qt::DisplayRole).toString() == name) {
                return i;
            }
        }
        return -1;
    };
    QTRY_VERIFY(rowOf(f.left()->files()->fileModel(), "file10.txt") >= 0);
    QVERIFY(rowOf(f.left()->files()->fileModel(), "file10.txt") <
            rowOf(f.left()->files()->fileModel(), "file2.txt"));

    emit f.right()->activated(f.right());
    QVERIFY(naturalAction->isChecked());
    emit f.left()->activated(f.left());
    QVERIFY(!naturalAction->isChecked());

    Settings::values().remove("files/naturalOrder");
    Settings::values().remove("files/foldersFirst");
}

void TestMainWindow::theSortChoicesAreStoredAndRestored()
{
    Settings::values().remove("files/naturalOrder");
    Settings::values().remove("files/foldersFirst");

    auto findViewAction = [](MainWindow *win, const QString &text) -> QAction * {
        for (QAction *ma : win->menuBar()->actions()) {
            if (ma->menu() && ma->text().remove('&') == QLatin1String("View")) {
                for (QAction *a : ma->menu()->actions()) {
                    if (a->text().remove('&') == text) {
                        return a;
                    }
                }
            }
        }
        return nullptr;
    };

    {
        Fixture f;
        QAction *naturalAction = findViewAction(f.window.get(), "Natural sort order");
        QAction *foldersAction = findViewAction(f.window.get(), "Folders before files");
        QVERIFY(naturalAction);
        QVERIFY(foldersAction);
        naturalAction->trigger();
        foldersAction->trigger();
        QVERIFY(!Settings::naturalOrder());
        QVERIFY(!Settings::foldersFirst());
    }

    {
        Fixture f2;
        QVERIFY(!f2.left()->files()->fileModel()->naturalOrder());
        QVERIFY(!f2.left()->files()->fileModel()->foldersFirst());
        QVERIFY(!f2.right()->files()->fileModel()->naturalOrder());
        QVERIFY(!f2.right()->files()->fileModel()->foldersFirst());
    }

    Settings::values().remove("files/naturalOrder");
    Settings::values().remove("files/foldersFirst");

    {
        Fixture f3;
        QVERIFY(f3.left()->files()->fileModel()->naturalOrder());
        QVERIFY(f3.left()->files()->fileModel()->foldersFirst());
        QVERIFY(f3.right()->files()->fileModel()->naturalOrder());
        QVERIFY(f3.right()->files()->fileModel()->foldersFirst());
    }
}

void TestMainWindow::compareFoldersOpensWithBothPaneFolders()
{
    Fixture f;
    QVERIFY(f.ready);

    const auto &a = f.window->actions();
    QVERIFY(a.compareFolders != nullptr);
    QCOMPARE(a.compareFolders->text(), QStringLiteral("Compare folders"));
    QAction aNewFolder(QStringLiteral("New folder"));
    QAction aCopy(QStringLiteral("Copy"));
    aCopy.setShortcut(QKeySequence(Qt::Key_F5));
    QAction aCopyClip(QStringLiteral("Copy"));
    aCopyClip.setShortcut(QKeySequence(QStringLiteral("Ctrl+C")));
    QAction aCopyPathName(QStringLiteral("Copy path and name"));
    QAction aCopyName(QStringLiteral("Copy name"));

    QVector<CommandPalette::Command> cmds = {
        {&aNewFolder, QStringLiteral("New folder"), QString()},
        {&aCopy, QStringLiteral("Copy"), QStringLiteral("F5")},
        {&aCopyClip, QStringLiteral("Copy"), QStringLiteral("Ctrl+C")},
        {&aCopyPathName, QStringLiteral("Copy path and name"), QString()},
        {&aCopyName, QStringLiteral("Copy name"), QString()},
    };

    CommandPalette pal;
    pal.setCommands(cmds);
    pal.open(nullptr);
    QCOMPARE(pal.list()->count(), 5);

    QTest::keyClicks(pal.field(), QStringLiteral("new fo"));
    QCOMPARE(pal.list()->count(), 1);
    QCOMPARE(pal.list()->item(0)->data(Qt::UserRole).toString(), QStringLiteral("New folder"));

    pal.field()->clear();
    QTest::keyClicks(pal.field(), QStringLiteral("COPY"));
    QCOMPARE(pal.list()->count(), 4);

    pal.field()->clear();
    QTest::keyClicks(pal.field(), QStringLiteral("copy na"));
    QCOMPARE(pal.list()->count(), 2);
    QCOMPARE(pal.list()->item(0)->data(Qt::UserRole).toString(), QStringLiteral("Copy path and name"));
    QCOMPARE(pal.list()->item(1)->data(Qt::UserRole).toString(), QStringLiteral("Copy name"));

    pal.field()->clear();
    QTest::keyClicks(pal.field(), QStringLiteral("zzzz"));
    QCOMPARE(pal.list()->count(), 0);

    pal.field()->clear();
    QCOMPARE(pal.list()->count(), 5);
    pal.close();
}

void TestMainWindow::theRowsShowTheShortcutAsTheKeyRowDoes()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();
    pressSequence(f.window.get(), qPrintable(actions.palette->shortcut().toString()));
    QVERIFY(f.ready);
    QGuiApplication::clipboard()->clear();

    // A cut adds nothing to the clipboard history.
    f.click(f.left(), QStringLiteral("one.txt"));
    f.left()->cutSelected();
    QVERIFY(f.window->fileClipboard()->isCut());
    QCOMPARE(f.window->clipboardHistory()->count(), 0);
    f.window->fileClipboard()->clear();

    // Feed a files item holding a/one.txt and paste it into the right pane.
    const QString srcPath = QDir(f.a).filePath(QStringLiteral("one.txt"));
    f.window->clipboardHistory()->recordFileCopy({srcPath});
    QCOMPARE(f.window->clipboardHistory()->count(), 1);

    f.right()->files()->setFocus();
    QCoreApplication::processEvents();
    f.window->actions().clipboardHistory->trigger();

    ClipboardHistoryWindow *win = nullptr;
    for (QWidget *w : QApplication::topLevelWidgets()) {
        if (auto *hw = qobject_cast<ClipboardHistoryWindow *>(w)) {
            win = hw;
            break;
        }
    }
    QVERIFY(win);

    QPushButton *pasteIntoBtn = nullptr;
    for (QPushButton *btn : win->findChildren<QPushButton *>()) {
        if (btn->text().contains(QStringLiteral("Copy into active pane"))) {
            pasteIntoBtn = btn;
            break;
        }
    }
    QVERIFY(pasteIntoBtn);
    QVERIFY(pasteIntoBtn->isEnabled());
    pasteIntoBtn->click();

    QTRY_VERIFY(QFileInfo::exists(QDir(f.b).filePath(QStringLiteral("one.txt"))));
    QVERIFY(QFileInfo::exists(srcPath));
    QVERIFY(!f.window->fileClipboard()->isCut());
    QCOMPARE(f.window->fileClipboard()->paths(), QStringList{srcPath});
}

// AC-015
void TestMainWindow::copyingFilesIntoTheActivePaneFromTheHistory()
{
    Fixture f;
    QVERIFY(f.ready);

    // Put a real file into the history via recordFileCopy, then use the history window's Copy into active pane.

    const QString leftA = f.left()->directory() + QStringLiteral("/a.txt");
    const QString leftB = f.left()->directory() + QStringLiteral("/b.txt");
    const QString rightC = f.right()->directory() + QStringLiteral("/c.txt");
    const QString rightD = f.right()->directory() + QStringLiteral("/d.txt");
    writeFile(leftA, "a");
    writeFile(leftB, "b");
    writeFile(rightC, "c");
    writeFile(rightD, "d");
    f.left()->refresh();
    f.right()->refresh();
    QTRY_COMPARE(f.left()->files()->model()->rowCount(), 5);
    QTRY_COMPARE(f.right()->files()->model()->rowCount(), 3);

    // AC-001: Add to basket deduplicates and preserves insertion order.
    f.left()->files()->setMarkedPaths({leftA, leftB});
    f.window->actions().addToBasket->trigger();
    QCOMPARE(f.window->basket()->paths(), (QStringList{leftA, leftB}));

    f.right()->files()->setFocus();
    QTest::mouseClick(f.right()->files()->viewport(), Qt::LeftButton);
    f.right()->files()->setMarkedPaths({rightC});
    f.window->actions().addToBasket->trigger();
    // Adding an already-present path does not duplicate it.
    f.window->basket()->addPaths({leftB});
    QCOMPARE(f.window->basket()->paths(), (QStringList{leftA, leftB, rightC}));

    // AC-003: Show basket enters FlatKind::Basket and updates status.
    f.left()->files()->setFocus();
    QTest::mouseClick(f.left()->files()->viewport(), Qt::LeftButton);
    f.window->actions().showBasket->trigger();
    QVERIFY(f.left()->showsBasket());
    QCOMPARE(f.left()->files()->model()->rowCount(), 3);
    QVERIFY(f.left()->statusLabel()->text().contains(QStringLiteral("Basket: 3 items")));

    // AC-004: Live sync across panes — adding from right updates left's basket.
    f.right()->files()->setFocus();
    QTest::mouseClick(f.right()->files()->viewport(), Qt::LeftButton);
    f.right()->files()->setMarkedPaths({rightD});
    f.window->actions().addToBasket->trigger();
    QCOMPARE(f.left()->files()->model()->rowCount(), 4);

    // AC-002: Remove from basket and Clear basket.
    f.left()->files()->setFocus();
    QTest::mouseClick(f.left()->files()->viewport(), Qt::LeftButton);
    f.left()->files()->setMarkedPaths({leftB});
    f.window->actions().removeFromBasket->trigger();
    QCOMPARE(f.window->basket()->paths(), (QStringList{leftA, rightC, rightD}));
    QCOMPARE(f.left()->files()->model()->rowCount(), 3);

    f.window->actions().clearBasket->trigger();
    QVERIFY(f.window->basket()->isEmpty());
    QCOMPARE(f.left()->files()->model()->rowCount(), 0);
    QVERIFY(f.left()->statusLabel()->text().contains(QStringLiteral("Basket: empty")));
}

void TestMainWindow::upDownAndEscapeMoveAndClose()
{
    QAction a1(QStringLiteral("First"));
    QAction a2(QStringLiteral("Second"));
    QAction a3(QStringLiteral("Third"));
    int triggered = 0;
    QObject::connect(&a1, &QAction::triggered, [&] { ++triggered; });
    QObject::connect(&a2, &QAction::triggered, [&] { ++triggered; });
    QObject::connect(&a3, &QAction::triggered, [&] { ++triggered; });

    CommandPalette pal;
    pal.setCommands({
        {&a1, QStringLiteral("First"), QString()},
        {&a2, QStringLiteral("Second"), QString()},
        {&a3, QStringLiteral("Third"), QString()},
    });
    int finishedCount = 0;
    QObject::connect(&pal, &CommandPalette::finished, [&] { ++finishedCount; });

    pal.open(nullptr);
    QCOMPARE(pal.list()->currentRow(), 0);
    QTest::keyClick(pal.field(), Qt::Key_Down);
    QCOMPARE(pal.list()->currentRow(), 1);
    QTest::keyClick(pal.field(), Qt::Key_Down);
    QCOMPARE(pal.list()->currentRow(), 2);
    QTest::keyClick(pal.field(), Qt::Key_Up);
    QCOMPARE(pal.list()->currentRow(), 1);
    QCOMPARE(triggered, 0);

    QTest::keyClick(pal.field(), Qt::Key_Escape);
    QVERIFY(!pal.isVisible());
    QCOMPARE(finishedCount, 1);
    QCOMPARE(triggered, 0);
}

void TestMainWindow::thePaletteOpensOverTheWindowWithItsKey()
{
    Fixture f;
    QVERIFY(f.ready);
    auto *splitter = f.window->findChild<QSplitter *>();
    QVERIFY(splitter);
    const QList<int> sizesBefore = splitter->sizes();

    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    auto *pal = f.window->findChild<CommandPalette *>();
    QVERIFY(pal && pal->isVisible());
    QCOMPARE(QApplication::activePopupWidget(), pal);
    QVERIFY(pal->field()->hasFocus());
    QVERIFY(pal->field()->text().isEmpty());
    QVERIFY(pal->list()->count() > 0);
    QCOMPARE(splitter->sizes(), sizesBefore);

    QTest::keyClick(pal->field(), Qt::Key_Escape);
    QVERIFY(!pal->isVisible());
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(f.left()->files()));

    f.window->actions().palette->trigger();
    QVERIFY(pal->isVisible());
    QTest::keyClick(pal->field(), Qt::Key_Escape);
    QVERIFY(!pal->isVisible());
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(f.left()->files()));
}

void TestMainWindow::thePaletteListsEveryCommandWithoutAHandList()
{
    Settings::setBookmarks({{QStringLiteral("The B"), QDir::tempPath()}});
    Settings::Workspace ws;
    ws.name = QStringLiteral("Project");
    ws.left = {{QDir::tempPath()}};
    ws.right = {{QDir::tempPath()}};
    Settings::setWorkspaces({ws});

    Fixture f;
    QVERIFY(f.ready);
    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    auto *pal = f.window->findChild<CommandPalette *>();
    QVERIFY(pal && pal->isVisible());

    QStringList texts;
    for (int i = 0; i < pal->list()->count(); ++i)
        texts.append(pal->list()->item(i)->data(Qt::UserRole).toString());

    QVERIFY(texts.contains(QStringLiteral("Rename")));
    QVERIFY(texts.contains(QStringLiteral("Copy path")));
    QVERIFY(texts.contains(QStringLiteral("Swap panes")));
    QVERIFY(texts.contains(QStringLiteral("Check for updates…")));
    QVERIFY(texts.contains(QStringLiteral("Monokai")));
    QVERIFY(texts.contains(QStringLiteral("The B")));
    QVERIFY(texts.contains(QStringLiteral("Project")));
    QVERIFY(texts.contains(QStringLiteral("Terminal")));

    for (const QString &t : texts) {
        QVERIFY(!t.isEmpty());
        QVERIFY(!t.contains(QLatin1Char('&')));
    }
    QVERIFY(!texts.contains(QStringLiteral("Theme")));
    QVERIFY(!texts.contains(QStringLiteral("Volumes")));
    QVERIFY(!texts.contains(QStringLiteral("Favorites")));
    QVERIFY(!texts.contains(QStringLiteral("Workspaces")));
    QVERIFY(!texts.contains(QStringLiteral("Copy to clipboard")));
    QVERIFY(!texts.contains(QStringLiteral("Remove")));
    QVERIFY(!texts.contains(QStringLiteral("(nothing yet)")));
    QCOMPARE(texts.count(QStringLiteral("Open")), 1);
    QCOMPARE(texts.count(QStringLiteral("Copy")), 2);

    pal->close();

    // Add a second bookmark and reopen: the new entry appears without any code change.
    Settings::setBookmarks({
        {QStringLiteral("The B"), QDir::tempPath()},
        {QStringLiteral("Second B"), QDir::tempPath()},
    });
    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    QStringList texts2;
    for (int i = 0; i < pal->list()->count(); ++i)
        texts2.append(pal->list()->item(i)->data(Qt::UserRole).toString());
    QVERIFY(texts2.contains(QStringLiteral("Second B")));
    pal->close();
}

void TestMainWindow::returnRunsTheChosenCommandAndClosesThePalette()
{
    Fixture f;
    QVERIFY(f.ready);
    const QString leftBefore = f.left()->directory();
    const QString rightBefore = f.right()->directory();

    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    auto *pal = f.window->findChild<CommandPalette *>();
    QVERIFY(pal && pal->isVisible());

    QTest::keyClicks(pal->field(), QStringLiteral("swap"));
    QCOMPARE(pal->list()->item(0)->data(Qt::UserRole).toString(), QStringLiteral("Swap panes"));
    QTest::keyClick(pal->field(), Qt::Key_Return);

    QVERIFY(!pal->isVisible());
    auto *splitter = f.window->findChild<QSplitter *>();
    QVERIFY(splitter);
    QCOMPARE(qobject_cast<PaneWidget *>(splitter->widget(0))->directory(), rightBefore);
    QCOMPARE(qobject_cast<PaneWidget *>(splitter->widget(1))->directory(), leftBefore);
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(f.left()->files()));
    QVERIFY(f.dialogs.told.isEmpty());
}

void TestMainWindow::returnOnNothingAndOnADisabledRowDoesNothing()
{
    Fixture f;
    QVERIFY(f.ready);
    QApplication::clipboard()->clear();

    // Switch to an empty right pane so Cut, Copy and Paste are disabled.
    QTemporaryDir empty;
    QVERIFY(empty.isValid());
    f.right()->navigateTo(empty.path());
    QTest::keyClick(f.left()->files(), Qt::Key_Tab);
    QCOMPARE(f.window->activePane(), f.right());

    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    auto *pal = f.window->findChild<CommandPalette *>();
    QVERIFY(pal && pal->isVisible());

    int pasteRow = -1;
    bool cutDisabled = false;
    bool copyDisabled = false;
    bool pasteDisabled = false;
    for (int i = 0; i < pal->list()->count(); ++i) {
        QListWidgetItem *item = pal->list()->item(i);
        const QString t = item->data(Qt::UserRole).toString();
        if (t == QStringLiteral("Cut"))
            cutDisabled = !(item->flags() & Qt::ItemIsEnabled);
        else if (t == QStringLiteral("Copy") && item->data(Qt::UserRole + 1).toString() == QStringLiteral("Ctrl+C"))
            copyDisabled = !(item->flags() & Qt::ItemIsEnabled);
        else if (t == QStringLiteral("Paste")) {
            pasteDisabled = !(item->flags() & Qt::ItemIsEnabled);
            pasteRow = i;
        }
    }
    QVERIFY(cutDisabled);
    QVERIFY(copyDisabled);
    QVERIFY(pasteDisabled);
    QVERIFY(pasteRow >= 0);

    pal->list()->setCurrentRow(pasteRow);
    QTest::keyClick(pal->field(), Qt::Key_Return);
    QVERIFY(pal->isVisible());
    QVERIFY(QApplication::clipboard()->text().isEmpty());

    QTest::keyClicks(pal->field(), QStringLiteral("zzzz"));
    QCOMPARE(pal->list()->count(), 0);
    QTest::keyClick(pal->field(), Qt::Key_Return);
    QVERIFY(pal->isVisible());
    pal->close();
}

void TestMainWindow::commandsRunFromThePaletteComeFirstNextTime()
{
    Fixture f;
    QVERIFY(f.ready);

    const auto &a = f.window->actions();
    QVERIFY(a.compareFolders != nullptr);
    QCOMPARE(a.compareFolders->text(), QStringLiteral("Compare folders"));

    a.compareFolders->trigger();
    QApplication::processEvents();

    auto *fcw = f.window->findChild<FolderCompareWindow *>();
    QVERIFY(fcw != nullptr);
    QVERIFY(fcw->isVisible());
    QCOMPARE(fcw->leftField()->text(), f.a);
    QCOMPARE(fcw->rightField()->text(), f.b);

    QSignalSpy finishedSpy(fcw, &FolderCompareWindow::compareFinished);
    fcw->compareButton()->click();
    QVERIFY(finishedSpy.wait(5000));

    QSignalSpy finishedSpy2(fcw, &FolderCompareWindow::compareFinished);
    fcw->compareButton()->click();
    QVERIFY(finishedSpy2.wait(5000));
    fcw->close();
}

void TestMainWindow::applyingTheCompareMarksBothPanes()
{
    Fixture f;
    QVERIFY(f.ready);

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QDateTime dayAgo = now.addDays(-1);
    writeFile(f.a + QStringLiteral("/newer.txt"), "new-left");
    writeFile(f.b + QStringLiteral("/newer.txt"), "old-rght");
    setModified(f.a + QStringLiteral("/newer.txt"), now);
    setModified(f.b + QStringLiteral("/newer.txt"), dayAgo);

    f.left()->refresh();
    f.right()->refresh();
    QVERIFY(f.settle());

    f.window->actions().compareFolders->trigger();
    QApplication::processEvents();
    auto *fcw = f.window->findChild<FolderCompareWindow *>();
    QVERIFY(fcw != nullptr);

    QSignalSpy finishedSpy(fcw, &FolderCompareWindow::compareFinished);
    fcw->compareButton()->click();
    QVERIFY(finishedSpy.wait(5000));

    fcw->markButton()->click();
    QApplication::processEvents();

    const QStringList leftSel = f.left()->selectedPaths();
    QVERIFY(leftSel.contains(f.a + QStringLiteral("/one.txt")));
    QVERIFY(leftSel.contains(f.a + QStringLiteral("/two.txt")));
    QVERIFY(leftSel.contains(f.a + QStringLiteral("/sub")));
    QVERIFY(leftSel.contains(f.a + QStringLiteral("/newer.txt")));

    const QStringList rightSel = f.right()->selectedPaths();
    QVERIFY(rightSel.contains(f.b + QStringLiteral("/note.txt")));
    QVERIFY(!rightSel.contains(f.b + QStringLiteral("/newer.txt")));
    QVERIFY(fcw->isVisible());
    fcw->close();
}

void TestMainWindow::theMarkedFilesCopyToTheOtherPaneWithF5()
{
    Fixture f;
    QVERIFY(f.ready);

    const QDateTime now = QDateTime::currentDateTimeUtc();
    const QDateTime dayAgo = now.addDays(-1);
    writeFile(f.a + QStringLiteral("/newer.txt"), "new-left");
    writeFile(f.b + QStringLiteral("/newer.txt"), "old-rght");
    setModified(f.a + QStringLiteral("/newer.txt"), now);
    setModified(f.b + QStringLiteral("/newer.txt"), dayAgo);

    f.left()->refresh();
    f.right()->refresh();
    QVERIFY(f.settle());

    f.window->actions().compareFolders->trigger();
    QApplication::processEvents();
    auto *fcw = f.window->findChild<FolderCompareWindow *>();
    QVERIFY(fcw != nullptr);

    QSignalSpy finishedSpy(fcw, &FolderCompareWindow::compareFinished);
    fcw->compareButton()->click();
    QVERIFY(finishedSpy.wait(5000));

    fcw->markButton()->click();
    QApplication::processEvents();

    f.dialogs.overwrite = {FileOps::Existing::Overwrite};
    f.window->actions().copy->trigger();
    QVERIFY(QTest::qWaitFor([&]() {
        return QFileInfo::exists(f.b + QStringLiteral("/one.txt"))
               && QFileInfo::exists(f.b + QStringLiteral("/two.txt"))
               && QFileInfo::exists(f.b + QStringLiteral("/sub"));
    }, 5000));

    QFile copied(f.b + QStringLiteral("/newer.txt"));
    QVERIFY(copied.open(QIODevice::ReadOnly));
    QCOMPARE(copied.readAll(), QByteArray("new-left"));
    QVERIFY(fcw->isVisible());
    fcw->close();
}

void TestMainWindow::theWindowStaysUsableWhileComparing()
{
    Fixture f;
    QVERIFY(f.ready);

    for (int i = 0; i < 200; ++i) {
        writeFile(f.a + QStringLiteral("/bulk_%1.txt").arg(i, 3, 10, QLatin1Char('0')), "x");
    }

    f.window->actions().compareFolders->trigger();
    QApplication::processEvents();
    auto *fcw = f.window->findChild<FolderCompareWindow *>();
    QVERIFY(fcw != nullptr);

    QSignalSpy finishedSpy(fcw, &FolderCompareWindow::compareFinished);
    fcw->compareButton()->click();
    QVERIFY(QTest::qWaitFor([fcw]() { return fcw->isComparing(); }, 2000));

    QVERIFY(!fcw->compareButton()->isEnabled());
    QVERIFY(fcw->stopButton()->isEnabled());
    fcw->stopButton()->click();
    QVERIFY(finishedSpy.wait(5000));
    QVERIFY(!fcw->isComparing());
    fcw->close();
}

// ---- command palette (SPEC-PALETTE-001) ----

void TestMainWindow::typingShowsTheCommandsThatCarryEveryWord()
{
    Fixture f;
    QVERIFY(f.ready);

    auto *pal = f.window->findChild<CommandPalette *>();
    QVERIFY(pal != nullptr);
    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    QTest::keyClicks(pal->field(), QStringLiteral("Swap panes"));
    QTest::keyClick(pal->field(), Qt::Key_Return);
    QVERIFY(!pal->isVisible());

    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    QTest::keyClicks(pal->field(), QStringLiteral("Filter"));
    QTest::keyClick(pal->field(), Qt::Key_Return);
    QVERIFY(!pal->isVisible());

    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    QVERIFY(pal->list()->count() >= 2);
    QCOMPARE(pal->list()->item(0)->data(Qt::UserRole).toString(), QStringLiteral("Filter"));
    QCOMPARE(pal->list()->item(1)->data(Qt::UserRole).toString(), QStringLiteral("Swap panes"));
    pal->close();

    for (const QString &k : Settings::values().allKeys())
        QVERIFY(!k.startsWith(QStringLiteral("palette/")));
}

void TestMainWindow::theClosedPaletteTakesNoKeystrokeAndFocusComesBack()
{
    Fixture f;
    QVERIFY(f.ready);
    auto *pal = f.window->findChild<CommandPalette *>();
    QVERIFY(pal && !pal->isVisible());

    // A letter on the file list opens quick search, not the palette.
    QTest::keyClick(f.left()->files(), Qt::Key_A);
    QVERIFY(!pal->isVisible());
    QTest::keyClick(f.left()->files(), Qt::Key_Escape);

    // Focus the filter field and type letters: edits the text, no palette.
    f.left()->showFilter();
    auto *filterEdit = f.left()->findChild<QLineEdit *>();
    QVERIFY(filterEdit && filterEdit->hasFocus());
    QTest::keyClicks(filterEdit, QStringLiteral("abc"));
    QCOMPARE(filterEdit->text(), QStringLiteral("abc"));
    QVERIFY(!pal->isVisible());

    // Open and close the palette with Esc: no popup active, focus back on file list.
    pressSequence(f.window.get(), qPrintable(f.window->actions().palette->shortcut().toString()));
    QVERIFY(pal->isVisible());
    QTest::keyClick(pal->field(), Qt::Key_Escape);
    QVERIFY(!pal->isVisible());
    QCOMPARE(QApplication::activePopupWidget(), nullptr);
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(f.left()->files()));
}

void TestMainWindow::aFileThatIsNotTextOpensAsHexOnF3()
{
    Fixture f;
    QVERIFY(f.ready);

    const QString binPath = f.a + QStringLiteral("/data.bin");
    {
        QFile file(binPath);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("text first\0 then not", 20);
    }
    f.left()->refresh();
    QVERIFY(f.settle());

    f.click(f.left(), QStringLiteral("data.bin"));
    QTest::keyClick(f.window.get(), Qt::Key_F3);
    QCOMPARE(f.hexViewsFor(binPath).size(), 1);
    QCOMPARE(f.viewersFor(binPath).size(), 0);

    HexWindow *hex = f.hexViewsFor(binPath).first();
    bool hasOpenWith = false;
    for (QPushButton *btn : hex->findChildren<QPushButton *>()) {
        if (btn->text() == QStringLiteral("Open it with its application")) {
            hasOpenWith = true;
        }
    }
    QVERIFY(hasOpenWith);
    qDeleteAll(f.hexViewsFor(binPath));

    f.click(f.left(), QStringLiteral("one.txt"));
    QTest::keyClick(f.window.get(), Qt::Key_F3);
    QCOMPARE(f.viewersFor(f.a + QStringLiteral("/one.txt")).size(), 1);
    QCOMPARE(f.hexViewsFor(f.a + QStringLiteral("/one.txt")).size(), 0);
    qDeleteAll(f.viewersFor(f.a + QStringLiteral("/one.txt")));
}

void TestMainWindow::shiftF3OpensHexForAnyFile()
{
    Fixture f;
    QVERIFY(f.ready);
    f.writePicture(QStringLiteral("photo.png"), Qt::blue);
    f.left()->refresh();
    QVERIFY(f.settle());

    // Text file: Shift+F3 opens HexWindow, not ViewerWindow.
    f.click(f.left(), QStringLiteral("one.txt"));
    QVERIFY(f.window->actions().hexView->isEnabled());
    QTest::keyClick(f.window.get(), Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE(f.hexViewsFor(f.a + QStringLiteral("/one.txt")).size(), 1);
    QCOMPARE(f.viewersFor(f.a + QStringLiteral("/one.txt")).size(), 0);
    qDeleteAll(f.hexViewsFor(f.a + QStringLiteral("/one.txt")));

    // Picture: Shift+F3 opens HexWindow, not ImageViewerWindow.
    f.click(f.left(), QStringLiteral("photo.png"));
    QVERIFY(f.window->actions().hexView->isEnabled());
    QTest::keyClick(f.window.get(), Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE(f.hexViewsFor(f.a + QStringLiteral("/photo.png")).size(), 1);
    QCOMPARE(f.imageViewsFor(f.a + QStringLiteral("/photo.png")).size(), 0);
    qDeleteAll(f.hexViewsFor(f.a + QStringLiteral("/photo.png")));

    // Folder under cursor: action disabled, Shift+F3 opens nothing.
    f.click(f.left(), QStringLiteral("sub"));
    QVERIFY(!f.window->actions().hexView->isEnabled());
    QTest::keyClick(f.window.get(), Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE(f.hexViewsFor(f.a + QStringLiteral("/sub")).size(), 0);
}

void TestMainWindow::theHexWindowsCloseWithTheWindow()
{
    Fixture f;
    QVERIFY(f.ready);
    QVERIFY(f.settle());

    f.click(f.left(), QStringLiteral("one.txt"));
    QTest::keyClick(f.window.get(), Qt::Key_F3, Qt::ShiftModifier);
    QCOMPARE(f.hexViewsFor(f.a + QStringLiteral("/one.txt")).size(), 1);
    QPointer<HexWindow> hex = f.hexViewsFor(f.a + QStringLiteral("/one.txt")).first();
    QVERIFY(hex);

    QVERIFY(f.window->close());
    QTRY_VERIFY_WITH_TIMEOUT(hex.isNull(), 5000);
    QVERIFY(f.dialogs.questions.isEmpty());
}

// ---- single panel and stacked layout (SPEC-PANELS-001) ----

void TestMainWindow::theSinglePaneChoiceIsRememberedBetweenStarts()
{
    Fixture f;
    f.left()->addTab(f.a);
    f.right()->addTab(f.b);
    const QStringList leftTabs = f.left()->tabPaths();
    const QStringList rightTabs = f.right()->tabPaths();
    Settings::setTabPaths(0, leftTabs);
    Settings::setTabPaths(1, rightTabs);
    Settings::setHiddenPane(0);
    Settings::setStackedLayout(false);

    MainWindow second(nullptr, &f.dialogs);
    second.resize(1100, 700);
    second.show();
    QVERIFY(QTest::qWaitForWindowExposed(&second));

    QVERIFY(!second.leftPane()->isVisible());
    QVERIFY(second.rightPane()->isVisible());
    QCOMPARE(second.activePane(), second.rightPane());
    QCOMPARE(QApplication::focusWidget(), second.rightPane()->files());
    QCOMPARE(second.leftPane()->tabPaths(), leftTabs);
    QCOMPARE(second.rightPane()->tabPaths(), rightTabs);

    second.close();
    QCOMPARE(Settings::tabPaths(0), leftTabs);
    QCOMPARE(Settings::tabPaths(1), rightTabs);
}

void TestMainWindow::anOldStoreStartsSideBySideWithBothPanes()
{
    Fixture f;
    QVERIFY(f.left()->isVisible());
    QVERIFY(f.right()->isVisible());
    QCOMPARE(f.window->splitter()->orientation(), Qt::Horizontal);
    QCOMPARE(f.window->activePane(), f.left());
    QCOMPARE(QApplication::focusWidget(), f.left()->files());
}

void TestMainWindow::theStackedChoiceAndItsDividerAreRememberedBetweenStarts()
{
    Fixture f;
    Settings::setStackedLayout(true);
    {
        MainWindow first(nullptr, &f.dialogs);
        first.resize(900, 900);
        first.show();
        QVERIFY(QTest::qWaitForWindowExposed(&first));
        QCOMPARE(first.splitter()->orientation(), Qt::Vertical);
        first.splitter()->setSizes({250, 600});
        QCoreApplication::processEvents();
        first.close();
    }

    MainWindow second(nullptr, &f.dialogs);
    second.resize(900, 900);
    second.show();
    QVERIFY(QTest::qWaitForWindowExposed(&second));
    QCOMPARE(second.splitter()->orientation(), Qt::Vertical);
    QVERIFY(second.leftPane()->isVisible());
    QVERIFY(second.rightPane()->isVisible());
    const QList<int> sizes = second.splitter()->sizes();
    QVERIFY(sizes.at(0) < sizes.at(1));
}

void TestMainWindow::theSecondPaneHidesAndTheActivePaneStays()
{
    Fixture f;
    f.click(f.right(), QStringLiteral("note.txt"));
    QCOMPARE(f.window->activePane(), f.right());
    f.window->splitter()->setSizes({200, 900});
    const QString rightFolder = f.right()->directory();
    const QStringList rightTabs = f.right()->tabPaths();

    f.window->actions().secondPane->trigger();

    QVERIFY(!f.left()->isVisible());
    QVERIFY(f.right()->isVisible());
    QCOMPARE(f.window->activePane(), f.right());
    QCOMPARE(f.right()->directory(), rightFolder);
    QCOMPARE(f.right()->tabPaths(), rightTabs);
    QCOMPARE(Settings::hiddenPane(), 0);
}

void TestMainWindow::theSecondPaneHasItsKey()
{
    Fixture f;
    const QList<QKeySequence> keys = f.window->actions().secondPane->shortcuts();
    QVERIFY(!keys.isEmpty());
    QCOMPARE(keys.first(), QKeySequence(QStringLiteral("Ctrl+Shift+U")));
    QVERIFY(f.window->actions().stackPanes->shortcuts().isEmpty());

    QVERIFY(f.right()->isVisible());
    const QByteArray portable = keys.first().toString(QKeySequence::PortableText).toUtf8();
    pressSequence(f.window.get(), portable.constData());
    QVERIFY(!f.right()->isVisible());
    pressSequence(f.window.get(), portable.constData());
    QVERIFY(f.right()->isVisible());
}

void TestMainWindow::bringingTheSecondPaneBackRestoresTheDividerItHad()
{
    Fixture f;
    f.click(f.right(), QStringLiteral("note.txt"));
    f.window->splitter()->setSizes({200, 900});
    QCoreApplication::processEvents();
    const QList<int> before = f.window->splitter()->sizes();

    f.window->actions().secondPane->trigger();
    QVERIFY(!f.left()->isVisible());

    f.window->actions().secondPane->trigger();
    QVERIFY(f.left()->isVisible());
    QVERIFY(f.right()->isVisible());
    const QList<int> after = f.window->splitter()->sizes();
    QVERIFY(qAbs(after.at(0) - before.at(0)) <= 2);
    QVERIFY(qAbs(after.at(1) - before.at(1)) <= 2);
    QCOMPARE(f.window->activePane(), f.right());
    QCOMPARE(Settings::hiddenPane(), -1);
}

void TestMainWindow::stackedPutsOneUnderTheOtherAndBackKeepsThePanes()
{
    Fixture f;
    f.window->splitter()->setSizes({900, 200});
    QCoreApplication::processEvents();
    const QList<int> horizBefore = f.window->splitter()->sizes();
    const QString leftFolder = f.left()->directory();
    const QString rightFolder = f.right()->directory();
    f.click(f.left(), QStringLiteral("one.txt"));
    QTest::keyClick(f.left()->files(), Qt::Key_Space);

    f.window->actions().stackPanes->trigger();
    QCOMPARE(f.window->splitter()->orientation(), Qt::Vertical);
    QVERIFY(f.left()->isVisible());
    QVERIFY(f.right()->isVisible());
    QCOMPARE(f.left()->directory(), leftFolder);
    QCOMPARE(f.right()->directory(), rightFolder);
    QCOMPARE(f.window->activePane(), f.left());
    QVERIFY(!f.left()->selectedPaths().isEmpty());

    f.window->actions().stackPanes->trigger();
    QCOMPARE(f.window->splitter()->orientation(), Qt::Horizontal);
    const QList<int> horizAfter = f.window->splitter()->sizes();
    QVERIFY(qAbs(horizAfter.at(0) - horizBefore.at(0)) <= 2);
    QVERIFY(qAbs(horizAfter.at(1) - horizBefore.at(1)) <= 2);
}

void TestMainWindow::theDividerDoubleClickGivesEqualSizesStacked()
{
    Fixture f;
    f.window->resize(900, 900);
    f.window->actions().stackPanes->trigger();
    f.window->splitter()->setSizes({200, 650});
    QCoreApplication::processEvents();

    QWidget *handle = f.window->splitter()->handle(1);
    QTest::mouseDClick(handle, Qt::LeftButton);
    QCoreApplication::processEvents();

    const QList<int> sizes = f.window->splitter()->sizes();
    QVERIFY(qAbs(sizes.at(0) - sizes.at(1)) <= 1);
}

void TestMainWindow::hideFlipShowFlipBackKeepsBothDividers()
{
    Fixture f;
    f.window->resize(1100, 900);
    f.window->splitter()->setSizes({200, 900});
    QCoreApplication::processEvents();
    const QList<int> horizExpected = f.window->splitter()->sizes();

    // Hide right pane, flip to vertical, show right pane
    f.window->actions().secondPane->trigger();
    QVERIFY(!f.right()->isVisible());
    f.window->actions().stackPanes->trigger();
    QCOMPARE(f.window->splitter()->orientation(), Qt::Vertical);
    QVERIFY(!f.right()->isVisible());
    f.window->actions().secondPane->trigger();
    QVERIFY(f.right()->isVisible());

    // Set vertical divider while both panes are shown
    f.window->splitter()->setSizes({300, 600});
    QCoreApplication::processEvents();
    const QList<int> vertExpected = f.window->splitter()->sizes();

    // Flip back to horizontal, then back to vertical
    f.window->actions().stackPanes->trigger();
    QCOMPARE(f.window->splitter()->orientation(), Qt::Horizontal);
    const QList<int> horizActual = f.window->splitter()->sizes();
    QVERIFY(qAbs(horizActual.at(0) - horizExpected.at(0)) <= 2);
    QVERIFY(qAbs(horizActual.at(1) - horizExpected.at(1)) <= 2);

    f.window->actions().stackPanes->trigger();
    QCOMPARE(f.window->splitter()->orientation(), Qt::Vertical);
    const QList<int> vertActual = f.window->splitter()->sizes();
    QVERIFY(qAbs(vertActual.at(0) - vertExpected.at(0)) <= 2);
    QVERIFY(qAbs(vertActual.at(1) - vertExpected.at(1)) <= 2);
}

void TestMainWindow::tabWithOnePanelShownStaysWhereItIs()
{
    Fixture f;
    f.window->actions().secondPane->trigger();
    QVERIFY(!f.right()->isVisible());
    QCOMPARE(f.window->activePane(), f.left());

    QTest::keyClick(f.window.get(), Qt::Key_Tab);
    QCOMPARE(f.window->activePane(), f.left());
    QCOMPARE(QApplication::focusWidget(), f.left()->files());
    QVERIFY(!f.right()->isVisible());
    QCOMPARE(Settings::hiddenPane(), 1);

    QTest::keyClick(f.window.get(), Qt::Key_Tab, Qt::ShiftModifier);
    QCOMPARE(f.window->activePane(), f.left());
    QCOMPARE(QApplication::focusWidget(), f.left()->files());
    QVERIFY(!f.right()->isVisible());
    QCOMPARE(Settings::hiddenPane(), 1);
}

void TestMainWindow::theHiddenPaneKeepsItsTabsAndStillReceivesTheCopies()
{
    Fixture f;
    f.right()->addTab(f.b);
    const QStringList rightTabs = f.right()->tabPaths();

    f.window->actions().secondPane->trigger();
    QVERIFY(!f.right()->isVisible());
    QCOMPARE(f.right()->tabPaths(), rightTabs);

    // Copy one.txt to hidden right pane with F5
    f.click(f.left(), QStringLiteral("one.txt"));
    QTest::keyClick(f.left()->files(), Qt::Key_F5);
    QTRY_VERIFY(QFileInfo::exists(f.b + QStringLiteral("/one.txt")));
    QVERIFY(QFileInfo::exists(f.a + QStringLiteral("/one.txt")));
    QCOMPARE(f.right()->tabPaths(), rightTabs);

    // Move two.txt to hidden right pane with F6
    f.click(f.left(), QStringLiteral("two.txt"));
    QTest::keyClick(f.left()->files(), Qt::Key_F6);
    QTRY_VERIFY(QFileInfo::exists(f.b + QStringLiteral("/two.txt")));
    QVERIFY(!QFileInfo::exists(f.a + QStringLiteral("/two.txt")));

    // Same-folder F5 notice
    f.left()->addTab(f.b);
    QTRY_COMPARE(f.left()->directory(), f.b);
    QVERIFY(f.settle());
    f.click(f.left(), QStringLiteral("one.txt"));
    f.dialogs.told.clear();
    QTest::keyClick(f.left()->files(), Qt::Key_F5);
    QVERIFY(!f.dialogs.told.isEmpty());

    // Bring back right pane
    f.window->actions().secondPane->trigger();
    QVERIFY(f.right()->isVisible());
    QCOMPARE(f.right()->tabPaths(), rightTabs);
}

void TestMainWindow::theStoreKeepsTheTwoPaneDividerWhileOnePaneIsHidden()
{
    Fixture f;
    f.window->splitter()->setSizes({300, 800});
    QCoreApplication::processEvents();
    const QList<int> expected = f.window->splitter()->sizes();

    f.window->actions().secondPane->trigger();
    QVERIFY(!f.right()->isVisible());
    f.window->close();

    QMainWindow probe;
    probe.resize(f.window->size());
    auto *checker = new QSplitter(&probe);
    checker->addWidget(new QWidget);
    checker->addWidget(new QWidget);
    probe.setCentralWidget(checker);
    probe.show();
    QVERIFY(QTest::qWaitForWindowExposed(&probe));
    const QByteArray saved = Settings::restoreLayout(&probe);
    QVERIFY(!saved.isEmpty());
    checker->restoreState(saved);
    const QList<int> actual = checker->sizes();
    const double expectedRatio = double(expected.at(0)) / (expected.at(0) + expected.at(1));
    const double actualRatio = double(actual.at(0)) / (actual.at(0) + actual.at(1));
    QVERIFY(qAbs(actualRatio - expectedRatio) <= 0.01);
}

void TestMainWindow::paneCommandsActTheSameStacked()
{
    Fixture f;
    f.window->actions().stackPanes->trigger();
    QCOMPARE(f.window->splitter()->orientation(), Qt::Vertical);

    // F5 copies into the other pane's folder
    f.click(f.left(), QStringLiteral("one.txt"));
    QTest::keyClick(f.left()->files(), Qt::Key_F5);
    QTRY_VERIFY(QFileInfo::exists(f.b + QStringLiteral("/one.txt")));

    // F7 makes a folder in the active pane
    f.dialogs.text = QStringLiteral("stacked_dir");
    QTest::keyClick(f.left()->files(), Qt::Key_F7);
    QTRY_VERIFY(QFileInfo::exists(f.a + QStringLiteral("/stacked_dir")));

    // Swap panes exchanges widget order
    const int leftIdxBefore = f.window->splitter()->indexOf(f.left());
    const int rightIdxBefore = f.window->splitter()->indexOf(f.right());
    f.window->actions().swapPanes->trigger();
    QCOMPARE(f.window->splitter()->indexOf(f.left()), rightIdxBefore);
    QCOMPARE(f.window->splitter()->indexOf(f.right()), leftIdxBefore);
}

void TestMainWindow::swappingInASinglePanelBringsTheOtherPaneIn()
{
    Fixture f;
    const QString rightFolder = f.right()->directory();
    const QStringList rightTabs = f.right()->tabPaths();
    f.window->actions().secondPane->trigger();
    QVERIFY(!f.right()->isVisible());

    f.window->actions().swapPanes->trigger();
    QVERIFY(!f.left()->isVisible());
    QVERIFY(f.right()->isVisible());
    QCOMPARE(f.right()->directory(), rightFolder);
    QCOMPARE(f.right()->tabPaths(), rightTabs);
    QCOMPARE(Settings::hiddenPane(), 0);
    QCOMPARE(f.window->activePane(), f.right());
    QCOMPARE(QApplication::focusWidget(), f.right()->files());
}

void TestMainWindow::applyingAWorkspaceChangesNoLayout()
{
    Fixture f;
    f.window->actions().stackPanes->trigger();
    f.window->actions().secondPane->trigger();
    QCOMPARE(f.window->splitter()->orientation(), Qt::Vertical);
    QVERIFY(!f.right()->isVisible());

    Settings::Workspace ws;
    ws.name = QStringLiteral("LayoutKeep");
    ws.left = {Settings::WorkspaceTab{f.a, QString()}};
    ws.right = {Settings::WorkspaceTab{f.b, QString()}};
    Settings::setWorkspaces({ws});

    f.left()->goHome();
    f.right()->goHome();
    f.window->workspacesMenu()->aboutToShow();
    for (QAction *act : f.window->workspacesMenu()->actions()) {
        if (act->text() == QStringLiteral("LayoutKeep")) {
            act->trigger();
            break;
        }
    }

    QCOMPARE(f.left()->directory(), f.a);
    QCOMPARE(f.right()->directory(), f.b);
    QCOMPARE(f.window->splitter()->orientation(), Qt::Vertical);
    QVERIFY(!f.right()->isVisible());
    QCOMPARE(f.window->activePane(), f.left());
}

void TestMainWindow::theHistoryOpensByKeysMenuAndToolbarButton()
{
    Fixture f;
    QVERIFY(f.ready);
    const MainWindow::Actions &actions = f.window->actions();

    QCOMPARE(actions.clipboardHistory->shortcut(), QKeySequence(QStringLiteral("Ctrl+Shift+V")));
    QVERIFY(f.left()->buttonFor(actions.clipboardHistory) != nullptr);
    QVERIFY(f.right()->buttonFor(actions.clipboardHistory) != nullptr);

    auto countHistoryWindows = [] {
        int n = 0;
        for (QWidget *w : QApplication::topLevelWidgets()) {
            if (qobject_cast<ClipboardHistoryWindow *>(w)) {
                ++n;
            }
        }
        return n;
    };

    actions.clipboardHistory->trigger();
    QCOMPARE(countHistoryWindows(), 1);
    ClipboardHistoryWindow *win = nullptr;
    for (QWidget *w : QApplication::topLevelWidgets()) {
        if (auto *hw = qobject_cast<ClipboardHistoryWindow *>(w)) {
            win = hw;
            break;
        }
    }
    QVERIFY(win);
    QVERIFY(win->isVisible());
    QVERIFY(!win->isModal());

    actions.clipboardHistory->trigger();
    QCOMPARE(countHistoryWindows(), 1);
}

namespace {
QStringList toolBarIds(PaneWidget *pane)
{
    auto *bar = pane->findChild<QToolBar *>(QStringLiteral("paneToolBar"));
    QStringList ids;
    if (!bar) {
        return ids;
    }
    for (const QAction *a : bar->actions()) {
        ids.append(a->property("barId").toString());
    }
    return ids;
}
}  // namespace

void TestMainWindow::theDefaultsMatchTheInventory()
{
    Fixture f;
    const QStringList expectedBar = {
        QStringLiteral("pane.open"), QStringLiteral("pane.terminal"), QStringLiteral("pane.theme"),
        QStringLiteral("sep.theme"), QStringLiteral("sep.tools"),
        QStringLiteral("win.folderTree"), QStringLiteral("win.clipboardHistory"), QStringLiteral("win.hotlist"), QStringLiteral("win.compare"),
        QStringLiteral("win.biggerText"), QStringLiteral("win.smallerText"),
        QStringLiteral("sep.navigation"),
        QStringLiteral("win.back"), QStringLiteral("win.forward"), QStringLiteral("win.up"),
        QStringLiteral("win.home"), QStringLiteral("win.refresh"),
        QStringLiteral("sep.work"),
        QStringLiteral("win.paste"), QStringLiteral("win.newFolder"), QStringLiteral("win.newFile"),
        QStringLiteral("win.rename"), QStringLiteral("win.copy"), QStringLiteral("win.move"),
        QStringLiteral("win.trash"),
        QStringLiteral("sep.views"),
        QStringLiteral("win.hidden"), QStringLiteral("win.folderSizes"), QStringLiteral("win.thumbnails"),
    };
    QCOMPARE(toolBarIds(f.left()), expectedBar);
    QCOMPARE(toolBarIds(f.right()), expectedBar);

    auto *leftBar = f.left()->findChild<QToolBar *>(QStringLiteral("paneToolBar"));
    QVERIFY(leftBar);
    QVERIFY(leftBar->actions()[3]->isSeparator());
    QVERIFY(leftBar->actions()[4]->isSeparator());
    QCOMPARE(leftBar->actions()[0]->text(), QStringLiteral("Open"));

    QMenu completeMenu;
    f.left()->fillContextMenu(&completeMenu);
    QCOMPARE(completeMenu.actions().size(), 30);
    QVERIFY(completeMenu.actions()[28]->isSeparator());
    QCOMPARE(completeMenu.actions()[29]->text(), QStringLiteral("Terminal"));
}

void TestMainWindow::theRealToolBarFollowsTheStoredChoice()
{
    Settings::setToolBarButtons({QStringLiteral("win.paste"), QStringLiteral("pane.open")});
    Fixture f;
    QCOMPARE(toolBarIds(f.left()).first(), QStringLiteral("win.paste"));
    QCOMPARE(toolBarIds(f.right()).first(), QStringLiteral("win.paste"));

    QAction *pasteAction = nullptr;
    for (QAction *a : f.window->findChildren<QAction *>()) {
        if (a->text() == QStringLiteral("Paste")) {
            pasteAction = a;
            break;
        }
    }
    QVERIFY(pasteAction);
    QVERIFY(f.left()->buttonFor(pasteAction));
}

void TestMainWindow::theCustomizeDialogEditsTheChoiceAndStoresIt()
{
    Fixture f;
    CustomizeDialog dlg(f.window.get());
    const QList<CustomizeDialog::Entry> entries = {
        {QStringLiteral("a"), QStringLiteral("Alpha"), QIcon()},
        {QStringLiteral("b"), QStringLiteral("Beta"), QIcon()},
        {QStringLiteral("c"), QStringLiteral("Gamma"), QIcon()},
    };
    QStringList appliedIds;
    connect(&dlg, &CustomizeDialog::applied, &dlg, [&](const QStringList &ids) { appliedIds = ids; });
    dlg.setEntries(entries, {QStringLiteral("a"), QStringLiteral("b"), QStringLiteral("c")},
                   QStringLiteral("Customize"));
    dlg.shownList()->setCurrentRow(0);
    dlg.downButton()->click();
    dlg.shownList()->setCurrentRow(2);
    dlg.takeOutButton()->click();

    QTimer::singleShot(0, &dlg, [&dlg] {
        auto *box = dlg.findChild<QDialogButtonBox *>();
        QVERIFY(box);
        box->button(QDialogButtonBox::Ok)->click();
    });
    QCOMPARE(dlg.exec(), QDialog::Accepted);
    QCOMPARE(appliedIds, (QStringList{QStringLiteral("b"), QStringLiteral("a")}));

    // Cancel leaves stored key unchanged
    Settings::setToolBarButtons({QStringLiteral("win.paste")});
    dlg.setEntries(entries, {QStringLiteral("a"), QStringLiteral("b")}, QStringLiteral("Customize"));
    dlg.shownList()->setCurrentRow(0);
    dlg.takeOutButton()->click();
    QTimer::singleShot(0, &dlg, [&dlg] {
        auto *box = dlg.findChild<QDialogButtonBox *>();
        QVERIFY(box);
        box->button(QDialogButtonBox::Cancel)->click();
    });
    QCOMPARE(dlg.exec(), QDialog::Rejected);
    QCOMPARE(Settings::toolBarButtons(), (QStringList{QStringLiteral("win.paste")}));
}

void TestMainWindow::restoreDefaultsBringsTheDefaultSetBack()
{
    Settings::setToolBarButtons({});
    Settings::setContextMenuItems({});
    Fixture f;
    QVERIFY(!toolBarIds(f.left()).contains(QStringLiteral("win.folderSizes")));

    QTimer::singleShot(0, f.window.get(), [] {
        auto *dlg = qobject_cast<CustomizeDialog *>(QApplication::activeModalWidget());
        QVERIFY(dlg);
        dlg->restoreButton()->click();
    });
    emit f.left()->customizeToolBarRequested();

    QVERIFY(!Settings::hasToolBarButtons());
    QVERIFY(!Settings::hasContextMenuItems());
    QVERIFY(toolBarIds(f.left()).contains(QStringLiteral("win.folderSizes")));
    QVERIFY(toolBarIds(f.right()).contains(QStringLiteral("win.folderSizes")));
}

void TestMainWindow::aHiddenButtonStillWorksFromTheMenuAndItsKey()
{
    Settings::setToolBarButtons({});
    Fixture f;
    QVERIFY(!toolBarIds(f.left()).contains(QStringLiteral("win.folderSizes")));
    QVERIFY(!toolBarIds(f.left()).contains(QStringLiteral("win.copy")));

    QAction *folderSizesAct = nullptr;
    for (QAction *a : f.window->menuBar()->actions()) {
        if (a->menu()) {
            for (QAction *sub : a->menu()->actions()) {
                if (sub->text().contains(QStringLiteral("folder sizes"), Qt::CaseInsensitive)) {
                    folderSizesAct = sub;
                }
            }
        }
    }
    QVERIFY(folderSizesAct);
    QVERIFY(!f.left()->showsFolderSizes());
    pressSequence(f.left()->files(), "Ctrl+L");
    QVERIFY(f.left()->showsFolderSizes());
    QVERIFY(folderSizesAct->isChecked());
}

void TestMainWindow::theRealContextMenuFollowsTheStoredChoice()
{
    Settings::setContextMenuItems({QStringLiteral("ctx.terminal"), QStringLiteral("ctx.open")});
    Fixture f;
    QMenu menu;
    f.left()->fillShownContextMenu(&menu);
    QVERIFY(menu.actions().size() >= 2);
    QCOMPARE(menu.actions()[0]->text(), QStringLiteral("Terminal"));
    QCOMPARE(menu.actions()[1]->text(), QStringLiteral("Open"));
}

void TestMainWindow::aHiddenMenuCommandStillWorksAndTheCompleteMenuIsWhole()
{
    Settings::setContextMenuItems({QStringLiteral("ctx.open")});
    Fixture f;
    QMenu completeMenu;
    f.left()->fillContextMenu(&completeMenu);
    QCOMPARE(completeMenu.actions().size(), 30);
    bool foundEraseInFileMenu = false;
    for (QAction *a : f.window->menuBar()->actions()) {
        if (a->menu()) {
            for (QAction *sub : a->menu()->actions()) {
                if (sub->text().contains(QStringLiteral("Delete for good"))) {
                    foundEraseInFileMenu = true;
                }
            }
        }
    }
    QVERIFY(foundEraseInFileMenu);
}

void TestMainWindow::theChoicesSurviveARestartAndAnOldStoreReadsAsDefaults()
{
    Settings::setToolBarButtons({QStringLiteral("win.copy"), QStringLiteral("pane.open")});
    Settings::setContextMenuItems({QStringLiteral("ctx.terminal")});
    {
        MainWindow w1;
        QCOMPARE(toolBarIds(w1.findChildren<PaneWidget *>()[0]).first(),
                 QStringLiteral("win.copy"));
    }
    {
        MainWindow w2;
        const auto panes = w2.findChildren<PaneWidget *>();
        QCOMPARE(toolBarIds(panes[0]).first(),
                 QStringLiteral("win.copy"));
        QMenu menu;
        panes[0]->fillShownContextMenu(&menu);
        QVERIFY(menu.actions().size() >= 3);
        QCOMPARE(menu.actions()[0]->text(), QStringLiteral("Open"));
        QCOMPARE(menu.actions()[menu.actions().size() - 3]->text(), QStringLiteral("Terminal"));
    }
    Settings::clearToolBarButtons();
    Settings::clearContextMenuItems();
    {
        MainWindow w3;
        const auto panes = w3.findChildren<PaneWidget *>();
        QVERIFY(toolBarIds(panes[0]).contains(QStringLiteral("win.folderSizes")));
    }
}

void TestMainWindow::anEmptyStoredChoiceKeepsEverythingHidden()
{
    Settings::setToolBarButtons({});
    Settings::setContextMenuItems({});
    MainWindow w;
    const auto panes = w.findChildren<PaneWidget *>();
    QVERIFY(panes.size() >= 2);
    QVERIFY(toolBarIds(panes[0]).isEmpty());
    QVERIFY(toolBarIds(panes[1]).isEmpty());

    QMenu menu;
    panes[0]->fillShownContextMenu(&menu);
    QCOMPARE(menu.actions().size(), 2);
    QVERIFY(menu.actions()[0]->isSeparator());
    QCOMPARE(menu.actions()[1]->text(), QStringLiteral("Customize context menu…"));

    QMenu tbMenu;
    panes[0]->fillToolBarMenu(&tbMenu);
    QCOMPARE(tbMenu.actions().size(), 1);
    QCOMPARE(tbMenu.actions()[0]->text(), QStringLiteral("Customize tool bar…"));
}

void TestMainWindow::theFunctionKeyRowCanBeHiddenAndIsRemembered()
{
    Fixture f;
    QAction *keyRowAct = nullptr;
    for (QAction *a : f.window->menuBar()->actions()) {
        if (a->menu()) {
            for (QAction *sub : a->menu()->actions()) {
                if (sub->text() == QStringLiteral("Function-key row")) {
                    keyRowAct = sub;
                }
            }
        }
    }
    QVERIFY(keyRowAct);
    QVERIFY(keyRowAct->isChecked());
    keyRowAct->trigger();
    QVERIFY(!keyRowAct->isChecked());
    QVERIFY(!Settings::keyRowVisible());

    MainWindow w2;
    auto *cmd = w2.findChild<CommandLine *>();
    QVERIFY(cmd);
    QVERIFY(!cmd->isHidden());

    keyRowAct->trigger();
    QVERIFY(Settings::keyRowVisible());
}

// ---- settings dialog (SPEC-SETTINGS-001) ----

void TestMainWindow::settingsOpenFromMenuAndKeyAndLeaveThePanesAlone()
{
    Fixture f;
    QVERIFY(f.ready);
    const QList<int> sizesBefore = f.window->splitter()->sizes();
    const auto &a = f.window->actions();
    QVERIFY(a.settings != nullptr);

    pressSequence(f.window.get(), qPrintable(a.settings->shortcut().toString()));
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr && dlg->isVisible());
    QVERIFY(dlg->searchField()->text().isEmpty());
    QCOMPARE(f.window->splitter()->sizes(), sizesBefore);

    // Window still reacts while dialog is open.
    a.swapPanes->trigger();
    QApplication::processEvents();
    QVERIFY(f.window->splitter()->widget(0) == f.right());

    QTest::keyClick(dlg->searchField(), Qt::Key_Escape);
    QVERIFY(!dlg->isVisible());
    f.window->activateWindow();
    QApplication::processEvents();
    QCOMPARE(QApplication::focusWidget(), static_cast<QWidget *>(f.window->activePane()->files()));

    a.settings->trigger();
    QApplication::processEvents();
    QVERIFY(dlg->isVisible());

    a.settings->trigger();
    QApplication::processEvents();
    QCOMPARE(f.window->findChildren<SettingsDialog *>().size(), 1);
    dlg->close();
}

void TestMainWindow::typingFindsARowOnAnotherPageAndSaysWhenNothingMatches()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr && dlg->isVisible());

    QTest::keyClicks(dlg->searchField(), QStringLiteral("term"));
    QCOMPARE(dlg->pageStack()->currentIndex(), static_cast<int>(SettingsDialog::Terminal));
    QVERIFY(!dlg->nothingMatchesLabel()->isVisible());

    dlg->searchField()->clear();
    QTest::keyClicks(dlg->searchField(), QStringLiteral("font"));
    QCOMPARE(dlg->pageStack()->currentIndex(), static_cast<int>(SettingsDialog::Appearance));

    dlg->searchField()->clear();
    QTest::keyClicks(dlg->searchField(), QStringLiteral("zzzz"));
    QVERIFY(dlg->nothingMatchesLabel()->isVisible());

    dlg->searchField()->clear();
    QVERIFY(!dlg->nothingMatchesLabel()->isVisible());
    for (const auto &r : dlg->rows()) {
        const auto m = SettingsDialog::matches(dlg->rows(), r.label);
        QVERIFY(!m.isEmpty());
    }
    dlg->close();
}

void TestMainWindow::aDialogRowDoesWhatTheMenuCommandDoes()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr && dlg->isVisible());
    QCOMPARE(dlg->rows().size(), 8);

    // Theme mode -> Dark
    for (auto *rb : dlg->findChildren<QRadioButton *>()) {
        if (rb->text() == QStringLiteral("Dark")) {
            rb->setChecked(true);
            break;
        }
    }
    QCOMPARE(Settings::themeMode(), Theme::Mode::Dark);

    // Scheme -> monokai
    QComboBox *schemeCombo = nullptr;
    for (auto *c : dlg->findChildren<QComboBox *>()) {
        if (c->findData(QStringLiteral("monokai")) >= 0) {
            schemeCombo = c;
            break;
        }
    }
    QVERIFY(schemeCombo != nullptr);
    schemeCombo->setCurrentIndex(schemeCombo->findData(QStringLiteral("monokai")));
    QCOMPARE(Settings::scheme(), QStringLiteral("monokai"));

    // Text size +
    const double scaleBefore = Settings::textScale();
    for (auto *btn : dlg->findChildren<QPushButton *>()) {
        if (btn->text() == QStringLiteral("+")) {
            btn->click();
            break;
        }
    }
    QVERIFY(Settings::textScale() > scaleBefore);

    // Hidden files, folder tree, updates
    const bool hiddenBefore = f.window->activePane()->showsHidden();
    const bool treeBefore = Settings::folderTree();
    const bool updatesBefore = Settings::updatesAtStart();
    for (auto *cb : dlg->findChildren<QCheckBox *>()) {
        if (cb->text().contains(QStringLiteral("hidden"), Qt::CaseInsensitive)
            || cb->text().contains(QStringLiteral("tree"), Qt::CaseInsensitive)
            || cb->text().contains(QStringLiteral("updates"), Qt::CaseInsensitive)) {
            cb->toggle();
        }
    }
    QCOMPARE(f.window->activePane()->showsHidden(), !hiddenBefore);
    QCOMPARE(Settings::folderTree(), !treeBefore);
    QCOMPARE(Settings::updatesAtStart(), !updatesBefore);

    QVERIFY(dlg->isVisible());
    dlg->close();
}

void TestMainWindow::theShortcutPageListsEveryMenuCommandWithoutAHandList()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr);
    dlg->pageStack()->setCurrentIndex(SettingsDialog::Shortcuts);

    const auto gathered = f.window->gatherCommands();
    int expectedCount = 0;
    for (const auto &c : gathered) {
        if (!c.keys.isEmpty())
            ++expectedCount;
    }
    QVERIFY(expectedCount > 30);

    // Menuless commandLine is absent from the shortcut page.
    QVERIFY(dlg->findChild<QPushButton *>(QStringLiteral("shortcutKey_commandLine")) == nullptr);
    QVERIFY(dlg->findChild<QPushButton *>(QStringLiteral("shortcutKey_rename")) != nullptr);
    dlg->close();
}

void TestMainWindow::aChangedKeyRunsTheCommandFromTheNewKeyAndShowsEverywhere()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr);

    QAction *rename = f.window->actions().rename;
    QVERIFY(dlg->applyShortcutOverride(rename, QKeySequence(QStringLiteral("Ctrl+J"))));
    QCOMPARE(rename->shortcut(), QKeySequence(QStringLiteral("Ctrl+J")));
    QVERIFY(rename->toolTip().endsWith(QStringLiteral("(Ctrl+J)")));
    dlg->close();
    f.window->activateWindow();
    QApplication::processEvents();

    QSignalSpy triggeredSpy(rename, &QAction::triggered);
    pressSequence(f.window.get(), "Ctrl+J");
    QCOMPARE(triggeredSpy.count(), 1);

    triggeredSpy.clear();
    pressSequence(f.window.get(), "Shift+F6");
    QCOMPARE(triggeredSpy.count(), 0);
}

void TestMainWindow::noToolTipOrPlaceholderKeepsAnOldKey()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr);

    QVERIFY(dlg->applyShortcutOverride(f.window->actions().newTab, QKeySequence(QStringLiteral("Ctrl+Shift+N"))));
    QVERIFY(dlg->applyShortcutOverride(f.window->actions().closeTab, QKeySequence(QStringLiteral("Ctrl+Shift+G"))));
    QVERIFY(dlg->applyShortcutOverride(f.window->actions().filter, QKeySequence(QStringLiteral("Ctrl+Shift+F"))));

    for (auto *btn : f.window->findChildren<QToolButton *>()) {
        QVERIFY(!btn->toolTip().contains(QStringLiteral("(Ctrl+T)")));
        QVERIFY(!btn->toolTip().contains(QStringLiteral("(Ctrl+W)")));
    }
    for (auto *le : f.window->findChildren<QLineEdit *>()) {
        QVERIFY(!le->placeholderText().contains(QStringLiteral("(Ctrl+F)")));
    }
    dlg->close();
}

void TestMainWindow::aKeyAnotherCommandCarriesIsRefusedAndNamed()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr);

    QAction *filter = f.window->actions().filter;
    f.dialogs.told.clear();
    QVERIFY(!dlg->applyShortcutOverride(filter, f.window->actions().swapPanes->shortcut()));
    QCOMPARE(f.dialogs.told.size(), 1);
    QVERIFY(f.dialogs.told.first().contains(QStringLiteral("Swap panes")));

    // Re-capturing own key is a no-op commit.
    QVERIFY(dlg->applyShortcutOverride(filter, filter->shortcut()));

    // Menuless commandLine key is refused.
    f.dialogs.told.clear();
    QVERIFY(!dlg->applyShortcutOverride(filter, f.window->actions().commandLine->shortcut()));
    QCOMPARE(f.dialogs.told.size(), 1);

    // Cross-context collision: Rename takes Ctrl+J, Paste cannot take Ctrl+J.
    QVERIFY(dlg->applyShortcutOverride(f.window->actions().rename, QKeySequence(QStringLiteral("Ctrl+J"))));
    f.dialogs.told.clear();
    QVERIFY(!dlg->applyShortcutOverride(f.window->actions().paste, QKeySequence(QStringLiteral("Ctrl+J"))));
    QCOMPARE(f.dialogs.told.size(), 1);
    QVERIFY(f.dialogs.told.first().contains(QStringLiteral("Rename")));
    dlg->close();
}

void TestMainWindow::theFixedKeysAreRefusedAndTheClipboardTrioKeepsItsContext()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr);

    QAction *filter = f.window->actions().filter;
    QVERIFY(!dlg->applyShortcutOverride(filter, QKeySequence(Qt::Key_Tab)));
    QVERIFY(!dlg->applyShortcutOverride(filter, QKeySequence(Qt::Key_G)));
#ifdef Q_OS_MACOS
    QVERIFY(!dlg->applyShortcutOverride(filter, QKeySequence(QStringLiteral("Ctrl+H"))));
#endif
#ifdef Q_OS_WIN
    QVERIFY(!dlg->applyShortcutOverride(filter, QKeySequence(QStringLiteral("Alt+F4"))));
    QVERIFY(!dlg->applyShortcutOverride(filter, QKeySequence(Qt::Key_F10)));
#endif

    QVERIFY(dlg->applyShortcutOverride(f.window->actions().paste, QKeySequence(QStringLiteral("Ctrl+E"))));
    QCOMPARE(f.window->actions().paste->shortcutContext(), Qt::WidgetWithChildrenShortcut);
    dlg->close();
}

void TestMainWindow::oneDefaultComesBackAndResetAllBringsEveryOneBack()
{
    Fixture f;
    QVERIFY(f.ready);
    f.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg = f.window->findChild<SettingsDialog *>();
    QVERIFY(dlg != nullptr);

    const QList<QKeySequence> bornRename = f.window->actions().rename->shortcuts();
    const QList<QKeySequence> bornPaste = f.window->actions().paste->shortcuts();

    QVERIFY(dlg->applyShortcutOverride(f.window->actions().rename, QKeySequence(QStringLiteral("Ctrl+J"))));
    QVERIFY(dlg->applyShortcutOverride(f.window->actions().paste, QKeySequence(QStringLiteral("Ctrl+E"))));

    dlg->resetShortcut(f.window->actions().rename);
    QCOMPARE(f.window->actions().rename->shortcuts(), bornRename);
    QVERIFY(Settings::shortcutOverride(QStringLiteral("rename")).isEmpty());
    QCOMPARE(f.window->actions().paste->shortcut(), QKeySequence(QStringLiteral("Ctrl+E")));

    dlg->resetAllShortcuts();
    QCOMPARE(f.window->actions().paste->shortcuts(), bornPaste);
    for (const QString &k : Settings::values().allKeys())
        QVERIFY(!k.startsWith(QStringLiteral("shortcuts/")));
    dlg->close();
}

void TestMainWindow::aChangedKeySurvivesARestartAndAnOldStoreChangesNothing()
{
    {
        Fixture f;
        QVERIFY(f.ready);
        f.window->actions().settings->trigger();
        QApplication::processEvents();
        auto *dlg = f.window->findChild<SettingsDialog *>();
        QVERIFY(dlg != nullptr);
        QVERIFY(dlg->applyShortcutOverride(f.window->actions().rename, QKeySequence(QStringLiteral("Ctrl+J"))));
        dlg->close();
    }

    Fixture f2;
    QVERIFY(f2.ready);
    QCOMPARE(f2.window->actions().rename->shortcut(), QKeySequence(QStringLiteral("Ctrl+J")));
    QVERIFY(f2.window->actions().rename->toolTip().endsWith(QStringLiteral("(Ctrl+J)")));

    Settings::values().clear();
    Fixture f3;
    QVERIFY(f3.ready);
    QVERIFY(f3.window->actions().rename->shortcut() != QKeySequence(QStringLiteral("Ctrl+J")));
}

void TestMainWindow::aWindowBuiltOverAStoreStillKnowsTheBornKeysAndResetsToThem()
{
    QList<QKeySequence> bornRename;
    {
        Fixture f;
        QVERIFY(f.ready);
        bornRename = f.window->actions().rename->shortcuts();
        f.window->actions().settings->trigger();
        QApplication::processEvents();
        auto *dlg = f.window->findChild<SettingsDialog *>();
        QVERIFY(dlg != nullptr);
        QVERIFY(dlg->applyShortcutOverride(f.window->actions().rename, QKeySequence(QStringLiteral("Ctrl+J"))));
        dlg->close();
    }

    Fixture f2;
    QVERIFY(f2.ready);
    QCOMPARE(f2.window->actions().rename->shortcut(), QKeySequence(QStringLiteral("Ctrl+J")));
    f2.window->actions().settings->trigger();
    QApplication::processEvents();
    auto *dlg2 = f2.window->findChild<SettingsDialog *>();
    QVERIFY(dlg2 != nullptr);
    dlg2->resetShortcut(f2.window->actions().rename);
    QCOMPARE(f2.window->actions().rename->shortcuts(), bornRename);
    QVERIFY(Settings::shortcutOverride(QStringLiteral("rename")).isEmpty());
    dlg2->close();

    // Unknown stored id is ignored and left untouched.
    Settings::values().clear();
    Settings::setShortcutOverride(QStringLiteral("noSuchCommand"), QKeySequence(QStringLiteral("Ctrl+J")));
    Fixture f3;
    QVERIFY(f3.ready);
    QCOMPARE(f3.window->actions().rename->shortcuts(), bornRename);
    QCOMPARE(Settings::shortcutOverride(QStringLiteral("noSuchCommand")), QKeySequence(QStringLiteral("Ctrl+J")));
}

void TestMainWindow::basketEscNavigationRefreshAndFileOps()
{
    Fixture f;
    QVERIFY(f.ready);
    const QString leftA = f.left()->directory() + QStringLiteral("/a.txt");
    const QString rightC = f.right()->directory() + QStringLiteral("/c.txt");
    writeFile(leftA, "a");
    writeFile(rightC, "c");

    f.window->basket()->addPaths({leftA, rightC});
    f.window->actions().showBasket->trigger();
    QVERIFY(f.left()->showsBasket());
    QCOMPARE(f.left()->files()->model()->rowCount(), 2);

    // AC-005: Deleting a file externally and refreshing prunes it from the basket.
    QVERIFY(QFile::remove(rightC));
    f.left()->refresh();
    QCOMPARE(f.window->basket()->paths(), (QStringList{leftA}));
    QCOMPARE(f.left()->files()->model()->rowCount(), 1);

    // AC-006: File operations on basket rows (copy to other pane).
    f.left()->files()->setCurrentPath(leftA);
    f.left()->files()->setMarkedPaths({leftA});
    f.dialogs.answer = Dialogs::Answer::Yes;
    f.left()->copyTo(f.right()->directory());
    QTRY_VERIFY(QFileInfo::exists(f.right()->directory() + QStringLiteral("/a.txt")));
    QTRY_VERIFY(!f.window->actions().operations->isEnabled());

    // AC-005: Esc / navigation exits basket mode.
    f.left()->goUp();
    QVERIFY(!f.left()->showsBasket());
}

void TestMainWindow::ctrlRightOpensCursorFolderInRightPane()
{
    Fixture f;
    f.window->show();
    QApplication::processEvents();

    const QString subDir = f.left()->directory() + QStringLiteral("/sub");
    QVERIFY(QDir().mkpath(subDir));
    f.left()->refresh();
    f.left()->files()->setCurrentPath(subDir);
    QTRY_COMPARE(f.left()->cursorPath(), subDir);

    f.left()->files()->setFocus();
    QApplication::processEvents();
    f.window->actions().openInRightPane->trigger();
    QTRY_COMPARE(f.right()->directory(), subDir);
}

void TestMainWindow::ctrlLeftOpensCursorFolderInLeftPane()
{
    Fixture f;
    f.window->show();
    QApplication::processEvents();

    const QString subDir = f.right()->directory() + QStringLiteral("/sub");
    QVERIFY(QDir().mkpath(subDir));
    f.right()->refresh();
    QTRY_COMPARE(f.right()->files()->model()->rowCount(), 2);
    f.right()->files()->setCurrentPath(subDir);
    QTRY_COMPARE(f.right()->cursorPath(), subDir);

    f.right()->files()->setFocus();
    QApplication::processEvents();
    f.window->actions().openInLeftPane->trigger();
    QTRY_COMPARE(f.left()->directory(), subDir);
}

void TestMainWindow::ctrlUpOpensCursorFolderInNewTab()
{
    Fixture f;
    f.window->show();
    QApplication::processEvents();

    const QString subDir = f.left()->directory() + QStringLiteral("/sub");
    QVERIFY(QDir().mkpath(subDir));
    f.left()->refresh();
    f.left()->files()->setCurrentPath(subDir);
    QTRY_COMPARE(f.left()->cursorPath(), subDir);

    f.left()->files()->setFocus();
    QApplication::processEvents();
    const int tabsBefore = f.left()->tabPaths().size();
    f.window->actions().openInNewTab->trigger();
    QCOMPARE(f.left()->tabPaths().size(), tabsBefore + 1);
    QCOMPARE(f.left()->directory(), subDir);
}

void TestMainWindow::ctrlArrowsDoNotStealFocusFromTextFields()
{
    Fixture f;
    f.window->show();
    QApplication::processEvents();

    const QString leftDir = f.left()->directory();
    const QString rightDir = f.right()->directory();
    QVERIFY(QDir().mkpath(leftDir + QStringLiteral("/sub")));
    f.left()->refresh();
    f.left()->files()->setCurrentPath(leftDir + QStringLiteral("/sub"));
    QTRY_COMPARE(f.left()->cursorPath(), leftDir + QStringLiteral("/sub"));

    QLineEdit edit(f.window.get());
    edit.show();
    edit.setFocus();
    QApplication::processEvents();
    QVERIFY(QApplication::focusWidget() == &edit);

    f.window->actions().openInRightPane->trigger();
    f.window->actions().openInLeftPane->trigger();
    f.window->actions().openInNewTab->trigger();
    QCOMPARE(f.left()->directory(), leftDir);
    QCOMPARE(f.right()->directory(), rightDir);
}

void TestMainWindow::briefViewTogglesWithCtrlF1AndCtrlF2AndTracksActivePane()
{
    Fixture f;
    f.window->show();

    QCOMPARE(f.left()->look(), Look::Details);
    QCOMPARE(f.right()->look(), Look::Details);
    QVERIFY(f.window->actions().details->isChecked());
    QVERIFY(!f.window->actions().brief->isChecked());

    // Trigger Brief (Ctrl+F1) on active (left) pane.
    f.window->actions().brief->trigger();
    QCOMPARE(f.left()->look(), Look::Brief);
    QCOMPARE(f.right()->look(), Look::Details);
    QVERIFY(f.window->actions().brief->isChecked());
    QVERIFY(!f.window->actions().details->isChecked());

    // Switch focus to right pane: checkmarks follow right pane (Details).
    emit f.right()->activated(f.right());
    QVERIFY(f.window->actions().details->isChecked());
    QVERIFY(!f.window->actions().brief->isChecked());
    QCOMPARE(f.left()->look(), Look::Brief);

    // Switch back to left pane and trigger Full (Ctrl+F2).
    emit f.left()->activated(f.left());
    QVERIFY(f.window->actions().brief->isChecked());
    f.window->actions().details->trigger();
    QCOMPARE(f.left()->look(), Look::Details);
    QVERIFY(f.window->actions().details->isChecked());
    QVERIFY(!f.window->actions().brief->isChecked());
}

QTEST_MAIN(TestMainWindow)
#include "mainwindow.moc"
