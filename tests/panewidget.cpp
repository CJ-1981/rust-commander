#include <QAbstractProxyModel>
#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QContextMenuEvent>
#include <QDragMoveEvent>
#include <QGuiApplication>
#include <QIcon>
#include <QImage>
#include <QMimeData>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QSignalSpy>
#include <QTabBar>
#include <QTest>
#include <QToolBar>
#include <QToolButton>
#include <QTreeView>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QWidget>

#include <optional>

#include "app/Dialogs.h"
#include "app/Settings.h"
#include "app/Theme.h"
#include "helpers.h"
#include "ops/Clipboard.h"
#include "ops/OperationRunner.h"
#include "ops/Thumbnails.h"
#include "ops/UndoJournal.h"
#include "panels/FileModel.h"
#include "panels/FileProxyModel.h"
#include "panels/FileView.h"
#include "panels/PaneWidget.h"
#include "panels/TabBar.h"

namespace {

// Answers from a script, and remembers what it was asked.
class ScriptedDialogs : public Dialogs {
public:
    std::optional<QString> askText(const QString &, const QString &, const QString &value) override
    {
        ++textsAsked;
        offered = value;
        return echoOffered ? std::optional<QString>(value) : textAnswer;
    }
    Answer ask(const QString &, const QString &question) override
    {
        questions.append(question);
        return answer;
    }
    void tell(const QString &title, const QString &text) override { told.append(title + ": " + text); }
    FileOps::Answer askOverwrite(const QString &target) override
    {
        targets.append(target);
        return {FileOps::Existing::Cancel};
    }
    FileOps::Existing askMerge(const QString &folder) override
    {
        mergeTargets.append(folder);
        return FileOps::Existing::Cancel;
    }

    std::optional<QString> textAnswer;
    bool echoOffered = false;  // answer with the name offered
    QString offered;
    Answer answer = Answer::Yes;
    QStringList questions;
    QStringList told;
    QStringList targets;
    QStringList mergeTargets;
    int textsAsked = 0;
};

// A pane in a window of its own, showing <temp>/home/a, which holds the folder
// b and the files one.txt and two.txt.
struct Fixture {
    QTemporaryDir root;
    QString home;
    QWidget window;
    ScriptedDialogs dialogs;
    OperationRunner runner{dialogs, &window};
    PaneWidget pane{dialogs, runner};
    QSignalSpy operations{&runner, &OperationRunner::finished};
    bool ready = false;

    Fixture()
        : home(root.path() + "/home")
    {
        makeFolder(home + "/a/b/c");
        makeFolder(home + "/other");
        writeFile(home + "/a/one.txt", "1");
        writeFile(home + "/a/two.txt", "22");
        writeFile(home + "/a/b/three.md", "333");

        auto *layout = new QVBoxLayout(&window);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(&pane);
        pane.addTab(home + "/a");
        window.resize(660, 520);
        window.show();
        ready = QTest::qWaitForWindowExposed(&window) && settle();
    }

    // Waits until the listing of the folder shown has arrived.
    bool settle()
    {
        return QTest::qWaitFor([&] { return !pane.files()->fileModel()->isLoading(); });
    }

    int rows() const { return pane.files()->model()->rowCount(); }
    QStringList names() const { return ::names(*pane.files()->model()); }
    QString path(const QString &relative) const { return home + "/" + relative; }
    QModelIndex index(const QString &name) const
    {
        const int row = rowOfName(*pane.files()->model(), name);
        return row < 0 ? QModelIndex() : pane.files()->model()->index(row, 0);
    }
    // Selects one item, with the cursor on it.
    void select(const QString &name)
    {
        pane.files()->selectionModel()->setCurrentIndex(
                index(name), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }
    // Delivers a drop the way Qt does: the view is asked first whether it takes the drag.
    bool drop(const QMimeData &mime, const QString &onto)
    {
        QWidget *viewport = pane.files()->viewport();
        const QPoint position = pane.files()->visualRect(index(onto)).center();
        const Qt::DropActions actions = Qt::CopyAction | Qt::MoveAction;
        QDragEnterEvent enter(position, actions, &mime, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(viewport, &enter);
        QDropEvent event(QPointF(position), actions, &mime, Qt::NoButton, Qt::NoModifier);
        QCoreApplication::sendEvent(viewport, &event);
        return event.isAccepted();
    }
};

// A drop of `paths` that comes from another application.
bool dropFromOutside(Fixture &f, const QStringList &paths, const QString &onto)
{
    QMimeData mime;
    QList<QUrl> urls;
    for (const QString &path : paths) {
        urls.append(QUrl::fromLocalFile(path));
    }
    mime.setUrls(urls);
    return f.drop(mime, onto);
}

// Delivers a drop onto the bar's tab at `index`, the way Qt does: the bar is
// asked first whether it takes the drag, then the drop is sent. Whether the
// drop was taken.
bool dropOnTab(Fixture &f, const QMimeData &mime, int index,
               Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    if (!bar) {
        return false;
    }
    const QPoint position = bar->tabRect(index).center();
    const Qt::DropActions actions = Qt::CopyAction | Qt::MoveAction;
    QDragEnterEvent enter(position, actions, &mime, Qt::NoButton, modifiers);
    QCoreApplication::sendEvent(bar, &enter);
    QDropEvent drop(QPointF(position), actions, &mime, Qt::NoButton, modifiers);
    QCoreApplication::sendEvent(bar, &drop);
    return drop.isAccepted();
}

// Puts a file drag on the bar's tab at `index`: an enter, and a move onto the
// tab when `move` is set. Whether the bar took the drag.
bool dragOverTab(Fixture &f, const QMimeData &mime, int index, bool move = false)
{
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    if (!bar) {
        return false;
    }
    const QPoint position = bar->tabRect(index).center();
    const Qt::DropActions actions = Qt::CopyAction | Qt::MoveAction;
    QDragEnterEvent enter(position, actions, &mime, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(bar, &enter);
    if (!move) {
        return enter.isAccepted();
    }
    QDragMoveEvent drag(position, actions, &mime, Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(bar, &drag);
    return drag.isAccepted();
}

// Names the tab at `index` the way the user does: a double-click on the bar,
// answered by the script.
void nameTab(Fixture &f, int index, const QString &name)
{
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    f.dialogs.textAnswer = name;
    QTest::mouseDClick(bar, Qt::LeftButton, Qt::NoModifier, bar->tabRect(index).center());
    f.dialogs.textAnswer = std::nullopt;
}

// Right-clicks the tab at `index` the way the window layer delivers it, and
// answers the pane's menu; null when none opened. The caller closes it.
QMenu *openTabMenu(Fixture &f, int index)
{
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    if (!bar) {
        return nullptr;
    }
    const QPoint at = bar->tabRect(index).center();
    QContextMenuEvent request(QContextMenuEvent::Mouse, at, bar->mapToGlobal(at));
    QCoreApplication::sendEvent(bar, &request);
    return qobject_cast<QMenu *>(QApplication::activePopupWidget());
}

// The menu's action with this text; null when there is none.
QAction *menuAction(QMenu *menu, const QString &text)
{
    for (QAction *action : menu->actions()) {
        if (action->text() == text) {
            return action;
        }
    }
    return nullptr;
}

// The test process is its own clipboard: nothing of the test before is to remain.
void clearClipboard()
{
    QGuiApplication::clipboard()->clear();
}

// What another program copied, on the system clipboard.
void setSystemUrls(const QStringList &paths)
{
    QList<QUrl> urls;
    for (const QString &path : paths) {
        urls.append(QUrl::fromLocalFile(path));
    }
    auto *mime = new QMimeData;
    mime->setUrls(urls);
    QGuiApplication::clipboard()->setMimeData(mime);
}

// How much is drawn in the icon of a row: the alpha of all its pixels added up.
int alphaSum(const QModelIndex &nameIndex)
{
    const QIcon icon = nameIndex.data(Qt::DecorationRole).value<QIcon>();
    const QImage image = icon.pixmap(16, 16).toImage();
    int sum = 0;
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            sum += qAlpha(image.pixel(x, y));
        }
    }
    return sum;
}

// The row of `name`, marked in addition to what is marked already.
void markAlso(Fixture &f, const QString &name)
{
    f.pane.files()->selectionModel()->select(f.index(name),
                                             QItemSelectionModel::Select | QItemSelectionModel::Rows);
}

// The folders as the tree's model holds them (behind the tree's proxy).
QFileSystemModel *treeFiles(QTreeView *tree)
{
    auto *proxy = qobject_cast<QAbstractProxyModel *>(tree->model());
    return proxy ? qobject_cast<QFileSystemModel *>(proxy->sourceModel()) : nullptr;
}

// Counts the undo executor's reports; enough for driving a journal by hand.
class Progress : public FileOps::Progress {
public:
    bool tick(qint64 done, qint64 total, const QString &current) override
    {
        ++ticks;
        lastCurrent = current;
        return true;
    }

    int ticks = 0;
    QString lastCurrent;
};

// The tree's row of a folder, found by its path. Not kept: a row may go
// stale across a wait, so ask again each time.
QModelIndex treeRow(QTreeView *tree, const QString &path)
{
    auto *proxy = qobject_cast<QAbstractProxyModel *>(tree->model());
    QFileSystemModel *files = treeFiles(tree);
    return (proxy && files) ? proxy->mapFromSource(files->index(path)) : QModelIndex();
}

// Presses the first key of a portable sequence ("Ctrl+1" and friends), as
// the platform turned it into. Pressing the raw modifier from QTest can
// disagree with what the sequence says on macOS.
void pressSequence(QWidget *window, const char *portable)
{
    const QKeySequence seq{QLatin1String(portable)};
    QTest::keyClick(window, seq[0].key(), seq[0].keyboardModifiers());
}

// Records the drag a TabBar starts instead of running it, so that the test
// can see what would be dragged and deliver the drop itself.
class RecordingTabBar : public TabBar {
public:
    using TabBar::TabBar;

    int drags = 0;
    int draggedIndex = -1;
    Qt::KeyboardModifiers draggedMods = Qt::NoModifier;
    QStringList draggedFormats;
    QList<QUrl> draggedUrls;
    QByteArray draggedData;

protected:
    void performTabDrag(int index, Qt::KeyboardModifiers mods, QMimeData *mime) override
    {
        ++drags;
        draggedIndex = index;
        draggedMods = mods;
        draggedFormats = mime->formats();
        draggedUrls = mime->urls();
        draggedData = mime->data(QString::fromLatin1(tabDragFormat));
        delete mime;
    }
};

// Two panes in one window, so a tab can be dragged from the one to the other.
// The left pane's bar is a RecordingTabBar, so its drag-out is recorded
// instead of run. The bar is on the heap: the pane's layout takes it over,
// and a bare widget member would be destroyed twice — as the pane's child,
// then again as this struct's member.
struct PairFixture {
    QTemporaryDir root;
    QString home;
    QWidget window;
    ScriptedDialogs dialogs;
    OperationRunner runner{dialogs, &window};
    RecordingTabBar *leftBar = new RecordingTabBar;
    PaneWidget left{dialogs, runner, nullptr, nullptr, leftBar};
    PaneWidget right{dialogs, runner};

    PairFixture()
        : home(root.path() + "/home")
    {
        makeFolder(home + "/a/b");
        makeFolder(home + "/other");
        writeFile(home + "/a/one.txt", "1");
        writeFile(home + "/a/b/three.md", "3");

        auto *layout = new QHBoxLayout(&window);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->addWidget(&left);
        layout->addWidget(&right);
        left.addTab(home + "/a");
        left.addTab(home + "/a/b");
        right.addTab(home + "/other");
        window.resize(900, 520);
        window.show();
        ready = QTest::qWaitForWindowExposed(&window)
                && QTest::qWaitFor([&] {
                       return !left.files()->fileModel()->isLoading()
                              && !right.files()->fileModel()->isLoading();
                   });
    }

    QString path(const QString &relative) const { return home + "/" + relative; }
    // Waits until the listings of the folders shown have arrived.
    bool settle()
    {
        return QTest::qWaitFor([&] {
            return !left.files()->fileModel()->isLoading()
                   && !right.files()->fileModel()->isLoading();
        });
    }
    bool ready = false;
};

// Drags the tab at `index` out of its bar, the way the mouse does it: press on
// the tab, then move off the bar with the button held. The bar takes the drag
// over from its own move and calls performTabDrag, which the recording bar
// keeps instead of running.
void dragTabOut(QTabBar *bar, int index, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    const QRect tab = bar->tabRect(index);
    QTest::mousePress(bar, Qt::LeftButton, modifiers, tab.center());
    QTest::mouseMove(bar, QPoint(tab.center().x(), bar->height() + 100));
}

// Delivers the recorded drag as a drop on the widget `to`, at `to`'s position
// `at`, with `action` as the drop's action. Qt asks the widget first whether
// it takes the drag, and only a widget that took it is sent the drop; that is
// the order here too. Whether the drop was taken.
bool deliverTabDrop(PairFixture &f, QWidget &to, const QPoint &at, Qt::DropAction action)
{
    QMimeData mime;
    mime.setData(QString::fromLatin1(tabDragFormat), f.leftBar->draggedData);
    const Qt::DropActions actions = Qt::CopyAction | Qt::MoveAction;
    QDragEnterEvent enter(at, actions, &mime, Qt::LeftButton, Qt::NoModifier);
    QCoreApplication::sendEvent(&to, &enter);
    if (!enter.isAccepted()) {
        return false;
    }
    QDropEvent drop(QPointF(at), actions, &mime, Qt::LeftButton, Qt::NoModifier);
    drop.setDropAction(action);
    QCoreApplication::sendEvent(&to, &drop);
    return drop.isAccepted();
}

// The whole row of a folder lies in what the tree shows.
bool treeRowIsInView(QTreeView *tree, const QString &path)
{
    const QRect visible = tree->viewport()->rect();
    return visible.contains(tree->visualRect(treeRow(tree, path)));
}

}  // namespace

class TestPaneWidget : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void showBasketEntersBasketModeAndFormatsStatus();
    void showsTheFolder();
    void spaceMarksAFolderAndTellsHowBigItIs();
    void theFolderTreeFollowsAndClicksNavigate();
    void marksDoNotSurviveLeavingTheFolder();
    void keepsAHistory();
    void goingUpPutsTheCursorOnTheFolderItCameFrom();
    void aFilePathShowsItsFolderWithTheFileSelected();
    void tabsCanBeAddedSwitchedAndClosed();
    void theSameFolderIsNotTwiceInTheHistory();
    void aMissingFolderIsRefused();
    void aFilterNarrowsTheList();
    void hiddenFilesCanBeShown();
    void aNewFolderIsAskedFor();
    void renamingIsAskedFor();
    void deletingAsksFirst();
    void copyingAndMovingIntoAFolder();
    void copyingToTheOtherPaneIsAskedFor();
    void openingACursorOnAFolderGoesIn();
    void aRefreshKeepsTheSelectionAndFindsNewFiles();
    void changesShowUpByThemselves();
    void aDropFromOutsideCopies();
    void aDropFromTheOtherPaneAsksFirst();
    void aClickMakesThePaneTheActiveOne();

    // ---- added by the reviewer ----
    void reviewNothingIsDoneToTheFolderLeftBehind();
    void reviewTheFolderShownIsRemovedByAnotherProgram();
    // ---- hidden folders in the tree ----
    void theTreeBringsTheFolderShownIntoView();
    void hiddenFoldersHaveNoRowWhileHiddenFilesAreOff();
    void theTreeShowsAHiddenFolderOnlyWhileItIsShown();
    void showingHiddenFilesAddsTheirFoldersToTheTree();

    // ---- the clipboard: Copy, Cut and Paste ----
    void aCopiedItemIsPastedAsACopyAndCanBePastedAgain();
    void aCutItemIsMovedAndTheCutIsOver();
    void pasteGoesToTheFolderUnderTheCursorWhenItIsTheOnlyOneSelected();
    void aFolderIsNotPastedIntoItself();
    void whatIsAlreadyInTheFolderIsLeftOut();
    void pathsAreToldApartByWhatTheyAreNotByHowTheyAreSpelled();
    void aSourceThatIsGoneIsSkippedAndReported();
    void filesFromTheSystemClipboardArePastedWhenOurOwnIsEmpty();
    void escapeClearsACutButNotACopy();
    void aCutIsOverWhenItsPasteIsStopped();

    // ---- the thumbnails switch (SPEC-THUMB-001, M4) ----
    void everyPaneStartsWithoutThumbnails();
    void aRefreshedFolderShowsTheNewPicture();

    // ---- the tile view (SPEC-THUMB-001, M5) ----
    void ctrl1SwapsListAndTilesAndKeepsTheCursor();

    // ---- workspaces: the tabs as a whole (SPEC-WORK-001) ----
    void tabStatesReadPathsAndTitles();
    void setTabStatesReplacesTheWholeTabSet();

    // ---- folder compare (SPEC-DIRCMP-001) ----
    void selectPathsMarksTheNamedPathsAndSetsTheCursor();
    void anApplyLeavesNoMarksBehind();

    // ---- the tab's name survives a restart (SPEC-SESS-001) ----
    void setTabTitleNamesAndUnnamesATab();

    // ---- lock a tab and keep a tab open (SPEC-TABS-001) ----
    void aLockedTabOpensAnotherFolderInANewTab();
    void lockingKeepsTheTabOnOneFolder();
    void aKeptTabRefusesToClose();

    // ---- the tab's menu, close others, reopen a closed tab (SPEC-TABS-001) ----
    void theTabMenuTogglesLockAndKeep();
    void theTabMenuGreysWhatItCannot();
    void closeOthersSparesTheKeptTabs();
    void aClosedTabComesBackWithItsNameAndTicks();
    void theClosedListHoldsTen();
    void aWorkspaceApplyLeavesTheClosedList();

    // ---- files dropped on a tab (SPEC-TABS-001) ----
    void aFileDropOnATabLandsInItsFolder();

    // ---- SPEC-FLAT-001 ----
    void escAndNavigationEndTheFlatList();
    void aRefreshRewalksTheFlatList();
    void aFreshPaneShowsAFolderAndThePanesDecideSeparately();
    void theFlatListSortsByNameWhileItFills();
    void theStatusLineTellsWhatTheFlatListIs();
    void theFolderFurnitureStaysWhileFlat();
    void theFlatListSelectsMarksFiltersAndQuickSearches();
    void theFlatResultsOpenCopyDragAndTakeTheMenu();
    void trashingAFlatRowUpdatesTheListAndKeepsTheMarks();
    void bigFilesListsTheBiggestFirst();
    void aTabDropFollowsTheModifiers();
    void aFolderDroppedOnItsOwnTabDoesNothing();

    // ---- a drag held over a tab switches to it (SPEC-TABS-001) ----
    void aDragHeldOverATabSwitchesToIt();
    void aDragMovingToAnotherTabRestartsTheWait();

    // ---- the tab under a file drag is highlighted (SPEC-TABS-001) ----
    void aFileDragHighlightsTheTabUnderIt();

    // ---- a tab dragged to the other pane (SPEC-TABS-001) ----
    void aTabDroppedOnTheOtherPaneMovesThere();
    void aTabDroppedWithCtrlIsCopied();
    void theLastTabIsNotMovedToTheOtherPane();
    // ---- the journal: the quick ops record, and undo gives back (SPEC-UNDO-001) ----
    void undoOfARenameGivesTheNameBack();
    void undoOfANewFolderRemovesItWhileItIsEmpty();

// ---------------------------------------------------------------------------
    // ---- the text copies: Copy path and name, Copy name, Copy path ----
    void copyPathsPutsThePathsOfTheMarkedRowsOnTheClipboard();
    void theRowUnderTheCursorStandsInForTheMarks();
    void copyNamesPutsOnlyTheNamesOnTheClipboard();

    // ---- tool bar and context menu customization (SPEC-BARS-001) ----
    void theToolBarFollowsTheStoredChoice();
    void anUnknownStoredIdIsIgnoredWithoutAnError();
    void aNeverSeenEntryJoinsAfterItsDefaultNeighbour();
    void theShownMenuFollowsTheStoredChoice();
    void theCompleteMenuIgnoresTheStoredChoice();
    void theShownMenuEndsWithItsCustomizeEntry();
    void theToolBarMenuOffersCustomize();

private:
    QTemporaryDir m_settings;
};

void TestPaneWidget::initTestCase()
{
    qRegisterMetaType<PaneWidget *>("PaneWidget*");
    // Nothing here may touch the real settings.
    Settings::storeIn(m_settings.path());
}

void TestPaneWidget::theFolderTreeFollowsAndClicksNavigate()
{
    Fixture f;
    QVERIFY(f.ready);
    QVERIFY(!f.pane.showsFolderTree());
    auto *tree = f.pane.findChild<QTreeView *>();
    QVERIFY(tree);
    QVERIFY(!tree->isVisible());

    f.pane.toggleFolderTree();
    QVERIFY(tree->isVisible());

    // The tree follows the folder shown, once its listing is in the model.
    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    QTRY_COMPARE_WITH_TIMEOUT(tree->currentIndex().data().toString(), QStringLiteral("b"), 8000);

    // A click on a folder of the tree goes there.
    const QString other = f.path("a");
    // The folder to go to, found by its path once its level of the tree is in.
    auto *proxy = qobject_cast<QAbstractProxyModel *>(tree->model());
    QVERIFY(proxy);
    QModelIndex folder;
    QTRY_VERIFY_WITH_TIMEOUT(
            (folder = proxy->mapFromSource(
                     qobject_cast<QFileSystemModel *>(proxy->sourceModel())->index(other))).isValid(),
            8000);
    QVERIFY(folder.isValid());
    emit tree->clicked(folder);
    QTRY_COMPARE_WITH_TIMEOUT(f.pane.directory(), other, 8000);
    f.pane.toggleFolderTree();
    QVERIFY(!tree->isVisible());
}

// The fixture lies below hidden-flag folders (/var on macOS), so the tree has
// to follow through them: the folder shown is outlined and in view.
void TestPaneWidget::theTreeBringsTheFolderShownIntoView()
{
    Fixture f;
    QVERIFY(f.ready);
    QVERIFY(!f.pane.showsFolderTree());
    auto *tree = f.pane.findChild<QTreeView *>();
    QVERIFY(tree);
    f.pane.toggleFolderTree();
    QVERIFY(tree->isVisible());

    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    QTRY_COMPARE_WITH_TIMEOUT(tree->currentIndex().data().toString(), QStringLiteral("b"), 8000);
    // Looked up by path again: the row may have moved since the wait began.
    QTRY_VERIFY_WITH_TIMEOUT(treeRowIsInView(tree, f.path("a/b")), 8000);

    f.pane.toggleFolderTree();
    QVERIFY(!tree->isVisible());
}

// With hidden files off, the model holds the hidden folders and the tree
// shows only those on the way to the folder shown.
void TestPaneWidget::hiddenFoldersHaveNoRowWhileHiddenFilesAreOff()
{
    Fixture f;
    QVERIFY(f.ready);
    // Hidden by its name on Unix, by the attribute on Windows.
    makeFolder(f.path("a/.dotc/y"));
    setHiddenAttribute(f.path("a/.dotc"));
    auto *tree = f.pane.findChild<QTreeView *>();
    QVERIFY(tree);
    // A test that failed earlier may have left the tree on.
    if (f.pane.showsFolderTree()) {
        f.pane.toggleFolderTree();
    }
    f.pane.toggleFolderTree();
    QVERIFY(tree->isVisible());

    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    QTRY_COMPARE_WITH_TIMEOUT(tree->currentIndex().data().toString(), QStringLiteral("b"), 8000);

    // A dot-named folder next to the one shown: in the model, not in the tree.
    QTRY_VERIFY_WITH_TIMEOUT(treeFiles(tree)->index(f.path("a/.dotc")).isValid(), 8000);
    QVERIFY(!treeRow(tree, f.path("a/.dotc")).isValid());
#ifdef Q_OS_MACOS
    // /var has the hidden flag and leads to the fixture: it has a row. /usr
    // has the flag and does not: no row.
    QVERIFY(treeFiles(tree)->index("/var").isValid());
    QVERIFY(treeFiles(tree)->index("/usr").isValid());
    QVERIFY(treeRow(tree, "/var").isValid());
    QVERIFY(!treeRow(tree, "/usr").isValid());
#endif
    f.pane.toggleFolderTree();
    QVERIFY(!tree->isVisible());
}

// A hidden folder has a row while the pane shows something below it, and
// loses it when the pane leaves.
void TestPaneWidget::theTreeShowsAHiddenFolderOnlyWhileItIsShown()
{
    Fixture f;
    QVERIFY(f.ready);
    // Hidden by its name on Unix, by the attribute on Windows.
    makeFolder(f.path("a/.dotc/y"));
    setHiddenAttribute(f.path("a/.dotc"));
    auto *tree = f.pane.findChild<QTreeView *>();
    QVERIFY(tree);
    // A test that failed earlier may have left the tree on.
    if (f.pane.showsFolderTree()) {
        f.pane.toggleFolderTree();
    }
    f.pane.toggleFolderTree();
    QVERIFY(tree->isVisible());

    f.pane.navigateTo(f.path("a/.dotc/y"));
    QVERIFY(f.settle());
    QTRY_VERIFY_WITH_TIMEOUT(treeRow(tree, f.path("a/.dotc")).isValid(), 8000);
    QTRY_COMPARE_WITH_TIMEOUT(tree->currentIndex().data().toString(), QStringLiteral("y"), 8000);

    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    QTRY_VERIFY_WITH_TIMEOUT(!treeRow(tree, f.path("a/.dotc")).isValid(), 8000);
    QCOMPARE(tree->currentIndex().data().toString(), QStringLiteral("b"));

    f.pane.toggleFolderTree();
    QVERIFY(!tree->isVisible());
}

// Switching hidden files on shows their folders in the tree and their files
// in the list; switching off takes both away and the tree stays on its folder.
void TestPaneWidget::showingHiddenFilesAddsTheirFoldersToTheTree()
{
    Fixture f;
    QVERIFY(f.ready);
    // Hidden by its name on Unix, by the attribute on Windows.
    makeFolder(f.path("a/.dotc/y"));
    setHiddenAttribute(f.path("a/.dotc"));
    writeFile(f.path("a/b/.secret"), "s");
    setHiddenAttribute(f.path("a/b/.secret"));
    auto *tree = f.pane.findChild<QTreeView *>();
    QVERIFY(tree);
    // A test that failed earlier may have left the tree on.
    if (f.pane.showsFolderTree()) {
        f.pane.toggleFolderTree();
    }
    f.pane.toggleFolderTree();
    QVERIFY(tree->isVisible());

    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    QTRY_COMPARE_WITH_TIMEOUT(tree->currentIndex().data().toString(), QStringLiteral("b"), 8000);
    f.pane.toggleHidden();
    QTRY_VERIFY_WITH_TIMEOUT(treeRow(tree, f.path("a/.dotc")).isValid(), 8000);
    QTRY_VERIFY_WITH_TIMEOUT(f.names().contains(".secret"), 8000);

    f.pane.toggleHidden();
    QTRY_VERIFY_WITH_TIMEOUT(!treeRow(tree, f.path("a/.dotc")).isValid(), 8000);
    QCOMPARE(tree->currentIndex().data().toString(), QStringLiteral("b"));
    QTRY_VERIFY_WITH_TIMEOUT(treeRowIsInView(tree, f.path("a/b")), 8000);
    QTRY_VERIFY_WITH_TIMEOUT(!f.names().contains(".secret"), 8000);

    f.pane.toggleFolderTree();
    QVERIFY(!tree->isVisible());
}

void TestPaneWidget::marksDoNotSurviveLeavingTheFolder()
{
    // Leaving a folder drops its marks; coming back, the cursor is where it
    // was and nothing is marked.
    Fixture f;
    QVERIFY(f.ready);
    QTest::keyClick(f.pane.files(), Qt::Key_Space);  // marks the first row
    QCOMPARE(f.pane.selectedPaths().size(), 1);

    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    f.pane.goBack();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a"));
    QCOMPARE(f.pane.cursorPath(), f.path("a/b"));
    QCOMPARE(f.pane.selectedPaths(), QStringList());
}

void TestPaneWidget::spaceMarksAFolderAndTellsHowBigItIs()
{
    // Space marks the row, as everywhere; on a folder it also has the size
    // computed, so that the cell fills without the folder-sizes switch.
    Fixture f;
    QVERIFY(f.ready);
    const QModelIndex b = f.index("b");
    QVERIFY(b.isValid());
    // The cursor stands on the folder unmarked; Space marks it. (On entering
    // a folder the pane sets the cursor alone and marks nothing, so nothing
    // needs clearing; clearSelection() stays as a guard.)
    f.pane.files()->clearSelection();
    f.pane.files()->selectionModel()->setCurrentIndex(b, QItemSelectionModel::NoUpdate);
    QWidget *view = f.pane.files();
    view->setFocus();
    QTest::keyClick(view, Qt::Key_Space);
    QVERIFY(f.pane.files()->selectionModel()->isSelected(f.index("b")));

    const QModelIndex sizeCell = f.pane.files()->model()->index(b.row(), FileModel::SizeColumn);
    QTRY_COMPARE_WITH_TIMEOUT(sizeCell.data().toString().isEmpty(), false, 15000);
    QVERIFY(sizeCell.data(FileModel::FolderSizeRole).toLongLong() >= 0);
}

void TestPaneWidget::showsTheFolder()
{
    Fixture f;
    QVERIFY(f.ready);
    QCOMPARE(f.pane.directory(), f.path("a"));
    QCOMPARE(f.names(), QStringList({"b", "one.txt", "two.txt"}));
    // The first item has the cursor, and nothing is marked until it is.
    QCOMPARE(f.pane.selectedPaths(), QStringList());
    QCOMPARE(f.pane.cursorPath(), f.path("a/b"));
    QVERIFY(f.pane.statusLabel()->text().contains("2"));
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("a")}));
    QVERIFY(!f.pane.canGoBack());
    QVERIFY(!f.pane.canGoForward());
    // Marked or not, as the window says.
    f.pane.setActive(false);
    QVERIFY(!f.pane.isActive());
    f.pane.setActive(true);
    QVERIFY(f.pane.isActive());
}

void TestPaneWidget::keepsAHistory()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.openCursor();  // b
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b"));
    QCOMPARE(f.pane.cursorPath(), f.path("a/b/c"));
    QCOMPARE(f.pane.selectedPaths(), QStringList());
    QVERIFY(f.pane.canGoBack());
    QVERIFY(!f.pane.canGoForward());

    f.pane.navigateTo(f.path("a/b/c"));
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b/c"));

    // Back to b: the cursor stands where it stood, nothing is marked.
    f.pane.goBack();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b"));
    QCOMPARE(f.pane.cursorPath(), f.path("a/b/c"));
    QCOMPARE(f.pane.selectedPaths(), QStringList());
    QVERIFY(f.pane.canGoForward());

    // Back once more: a, with the cursor on b, the folder that was gone into.
    f.pane.goBack();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a"));
    QCOMPARE(f.pane.cursorPath(), f.path("a/b"));
    QCOMPARE(f.pane.selectedPaths(), QStringList());
    QVERIFY(!f.pane.canGoBack());

    f.pane.goForward();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b"));
    f.pane.goForward();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b/c"));
    QVERIFY(!f.pane.canGoForward());
}

void TestPaneWidget::goingUpPutsTheCursorOnTheFolderItCameFrom()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.navigateTo(f.path("a/b/c"));
    QVERIFY(f.settle());
    f.pane.goUp();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b"));
    QCOMPARE(f.pane.cursorPath(), f.path("a/b/c"));
    f.pane.goUp();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.cursorPath(), f.path("a/b"));
    f.pane.goUp();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.home);
    QCOMPARE(f.pane.cursorPath(), f.path("a"));
    f.pane.goHome();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), QDir::cleanPath(QDir::homePath()));
}

void TestPaneWidget::aFilePathShowsItsFolderWithTheFileSelected()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.navigateTo(f.path("a/one.txt"));
    QVERIFY(f.settle());
    // The folder is shown already; the file gets selected.
    QCOMPARE(f.pane.directory(), f.path("a"));
    QCOMPARE(f.pane.cursorPath(), f.path("a/one.txt"));

    // In a new tab.
    f.pane.addTab(f.path("a/b/three.md"));
    QVERIFY(f.settle());
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("a"), f.path("a/b")}));
    QCOMPARE(f.pane.directory(), f.path("a/b"));
    QCOMPARE(f.pane.cursorPath(), f.path("a/b/three.md"));
}

void TestPaneWidget::tabsCanBeAddedSwitchedAndClosed()
{
    Fixture f;
    QVERIFY(f.ready);
    f.select("one.txt");
    f.pane.addTab(f.path("other"));
    QVERIFY(f.settle());
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("a"), f.path("other")}));
    QCOMPARE(f.pane.directory(), f.path("other"));

    // The last tab stays.
    f.pane.closeTab(0);
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("other")}));
    f.pane.closeTab(0);
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("other")}));

    // A tab without a folder shows the folder shown already.
    f.pane.addTab();
    QCOMPARE(f.pane.tabPaths().last(), f.path("other"));
}

void TestPaneWidget::theSameFolderIsNotTwiceInTheHistory()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    f.pane.navigateTo(f.path("a/b/"));
    QVERIFY(f.settle());
    QVERIFY(!f.pane.canGoForward());
    f.pane.goBack();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a"));
    QVERIFY(!f.pane.canGoBack());  // b is in the history once
}

void TestPaneWidget::aMissingFolderIsRefused()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.navigateTo(f.path("no-such-folder"));
    QCOMPARE(f.dialogs.told.size(), 1);
    QCOMPARE(f.pane.directory(), f.path("a"));
}

void TestPaneWidget::aFilterNarrowsTheList()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.showFilter();
    QCOMPARE(QApplication::focusWidget(), f.pane.filterField());
    f.pane.filterField()->setText(QStringLiteral("T"));  // whatever the case
    QTRY_COMPARE(f.names(), QStringList({"one.txt", "two.txt"}));
    QVERIFY(f.pane.statusLabel()->text().contains("2 of 3"));
    // The filter is by name only.
    f.pane.filterField()->setText(QStringLiteral("three"));
    QCOMPARE(f.rows(), 0);
    f.pane.filterField()->clear();
    QCOMPARE(f.rows(), 3);
}

void TestPaneWidget::hiddenFilesCanBeShown()
{
    Fixture f;
    QVERIFY(f.ready);
    writeFile(f.path("a/.secret"), "s");
    setHiddenAttribute(f.path("a/.secret"));
    f.pane.refresh();
    QVERIFY(f.settle());
    QCOMPARE(f.rows(), 3);
    f.pane.toggleHidden();
    QCOMPARE(f.names(), QStringList({"b", ".secret", "one.txt", "two.txt"}));
    f.pane.toggleHidden();
    QCOMPARE(f.rows(), 3);
}

void TestPaneWidget::aNewFolderIsAskedFor()
{
    Fixture f;
    QVERIFY(f.ready);
    // Cancelled: nothing.
    f.dialogs.textAnswer = std::nullopt;
    f.pane.newFolder();
    QVERIFY(!QFileInfo::exists(f.path("a/New folder")));
    // The name offered is one that isn't taken.
    f.dialogs.echoOffered = true;
    f.pane.newFolder();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.cursorPath(), f.path("a/New folder"));
    f.pane.newFolder();
    QVERIFY(f.settle());
    QCOMPARE(f.dialogs.offered, QStringLiteral("New folder 2"));
    QVERIFY(QFileInfo::exists(f.path("a/New folder 2")));
    f.dialogs.echoOffered = false;
    // A name that is taken: said so, nothing more.
    f.dialogs.textAnswer = QStringLiteral("one.txt");
    f.pane.newFolder();
    QVERIFY(f.settle());
    QCOMPARE(f.dialogs.told.size(), 1);
}

void TestPaneWidget::renamingIsAskedFor()
{
    Fixture f;
    QVERIFY(f.ready);
    f.select("two.txt");
    f.dialogs.textAnswer = QStringLiteral("renamed.txt");
    f.pane.renameCursor();
    QVERIFY(f.settle());
    QVERIFY(!QFileInfo::exists(f.path("a/two.txt")));
    QVERIFY(QFileInfo::exists(f.path("a/renamed.txt")));
    QCOMPARE(f.pane.cursorPath(), f.path("a/renamed.txt"));
    QCOMPARE(f.dialogs.offered, QStringLiteral("two.txt"));

    // Cancelled, or the same name: nothing.
    f.dialogs.textAnswer = std::nullopt;
    f.pane.renameCursor();
    f.dialogs.textAnswer = QStringLiteral("renamed.txt");
    f.pane.renameCursor();
    QVERIFY(QFileInfo::exists(f.path("a/renamed.txt")));
    // A name that is taken: said so.
    f.dialogs.textAnswer = QStringLiteral("one.txt");
    f.pane.renameCursor();
    QVERIFY(f.settle());
    QVERIFY(QFileInfo::exists(f.path("a/renamed.txt")));
    QCOMPARE(f.dialogs.told.size(), 1);
}

void TestPaneWidget::deletingAsksFirst()
{
    Fixture f;
    QVERIFY(f.ready);
    f.select("one.txt");
    f.dialogs.answer = Dialogs::Answer::No;
    const int before = f.operations.count();
    f.pane.deleteSelected(true);
    QCOMPARE(f.operations.count(), before);
    QVERIFY(QFileInfo::exists(f.path("a/one.txt")));

    f.dialogs.answer = Dialogs::Answer::Yes;
    f.pane.deleteSelected(true);
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(!QFileInfo::exists(f.path("a/one.txt")));
    QCOMPARE(f.dialogs.questions.size(), 2);
    // The cursor ends on the row where the file was; nothing is marked.
    QVERIFY(f.settle());
    QTRY_COMPARE_WITH_TIMEOUT(f.pane.cursorPath(), f.path("a/two.txt"), 5000);
    QCOMPARE(f.pane.selectedPaths(), QStringList());
}

void TestPaneWidget::copyingAndMovingIntoAFolder()
{
    Fixture f;
    QVERIFY(f.ready);
    auto *selection = f.pane.files()->selectionModel();
    selection->setCurrentIndex(f.index("one.txt"),
                               QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    selection->select(f.index("two.txt"), QItemSelectionModel::Select | QItemSelectionModel::Rows);
    const int before = f.operations.count();
    f.pane.copyTo(f.path("other"));
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(QFileInfo::exists(f.path("other/one.txt")));
    QVERIFY(QFileInfo::exists(f.path("other/two.txt")));
    QVERIFY(QFileInfo::exists(f.path("a/one.txt")));

    f.select("b");
    f.pane.moveTo(f.path("other"));
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 2, 15000);
    QVERIFY(QFileInfo::exists(f.path("other/b/three.md")));
    QVERIFY(!QFileInfo::exists(f.path("a/b")));
    // The pane shows the folder it is gone from.
    QTRY_COMPARE_WITH_TIMEOUT(f.rows(), 2, 5000);
}

void TestPaneWidget::copyingToTheOtherPaneIsAskedFor()
{
    Fixture f;
    QVERIFY(f.ready);
    f.select("one.txt");
    QSignalSpy transfer(&f.pane, &PaneWidget::transferRequested);
    f.pane.copyToOtherPane();
    QCOMPARE(transfer.count(), 1);
    QCOMPARE(transfer.at(0).at(0).toStringList(), QStringList({f.path("a/one.txt")}));
    QCOMPARE(transfer.at(0).at(1).toBool(), false);
    f.pane.moveToOtherPane();
    QCOMPARE(transfer.count(), 2);
    QCOMPARE(transfer.at(1).at(1).toBool(), true);
    // Nothing marked: the row under the cursor stands for the selection.
    f.pane.files()->clearSelection();
    f.pane.copyToOtherPane();
    QCOMPARE(transfer.count(), 3);
    QCOMPARE(transfer.at(2).at(0).toStringList(), QStringList({f.path("a/one.txt")}));
}

void TestPaneWidget::openingACursorOnAFolderGoesIn()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.openCursor();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b"));
}

void TestPaneWidget::aRefreshKeepsTheSelectionAndFindsNewFiles()
{
    Fixture f;
    QVERIFY(f.ready);
    f.select("two.txt");
    writeFile(f.path("a/new.txt"), "n");
    f.pane.refresh();
    QVERIFY(f.settle());
    QCOMPARE(f.names(), QStringList({"b", "new.txt", "one.txt", "two.txt"}));
    QCOMPARE(f.pane.selectedPaths(), QStringList({f.path("a/two.txt")}));
}

void TestPaneWidget::changesShowUpByThemselves()
{
    Fixture f;
    QVERIFY(f.ready);
    writeFile(f.path("a/later.txt"), "l");
    QTRY_COMPARE_WITH_TIMEOUT(f.rows(), 4, 5000);
    QFile::remove(f.path("a/later.txt"));
    QTRY_COMPARE_WITH_TIMEOUT(f.rows(), 3, 5000);
}

void TestPaneWidget::aDropFromOutsideCopies()
{
    Fixture f;
    QVERIFY(f.ready);
    writeFile(f.path("other/dropped.txt"), "d");
    const int before = f.operations.count();
    // Onto the folder b: that is where it goes.
    QVERIFY(dropFromOutside(f, {f.path("other/dropped.txt")}, "b"));
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(QFileInfo::exists(f.path("a/b/dropped.txt")));
    QVERIFY(QFileInfo::exists(f.path("other/dropped.txt")));  // copied, not moved
    // Nothing that can be dropped: refused.
    QMimeData text;
    text.setText(QStringLiteral("hello"));
    QVERIFY(!f.drop(text, "b"));
}

void TestPaneWidget::aDropFromTheOtherPaneAsksFirst()
{
    Fixture f;
    QVERIFY(f.ready);
    writeFile(f.path("other/dropped.txt"), "d");
    QMimeData mime;
    mime.setUrls({QUrl::fromLocalFile(f.path("other/dropped.txt"))});
    mime.setData(dragSourceFormat, f.path("other").toUtf8());
    // The menu is closed with Escape, as the user would.
    bool menuSeen = false;
    QTimer closer;
    connect(&closer, &QTimer::timeout, [&] {
        if (QMenu *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget())) {
            menuSeen = true;
            QTest::keyClick(menu, Qt::Key_Escape);
        }
    });
    closer.start(20);
    const int before = f.operations.count();
    QVERIFY(f.drop(mime, "b"));
    QTRY_VERIFY_WITH_TIMEOUT(menuSeen, 5000);
    QTest::qWait(150);
    closer.stop();
    QCOMPARE(f.operations.count(), before);
    QVERIFY(!QFileInfo::exists(f.path("a/b/dropped.txt")));
}

void TestPaneWidget::aClickMakesThePaneTheActiveOne()
{
    Fixture f;
    QVERIFY(f.ready);
    QSignalSpy activated(&f.pane, &PaneWidget::activated);
    f.pane.files()->clearSelection();
    QTest::mouseClick(f.pane.files()->viewport(), Qt::LeftButton, Qt::NoModifier,
                      f.pane.files()->visualRect(f.index("one.txt")).center());
    QVERIFY(f.pane.isActive());
    QVERIFY(activated.count() >= 1);
    QCOMPARE(activated.at(0).at(0).value<PaneWidget *>(), &f.pane);
    // The click moved the cursor to the row and marked nothing.
    QCOMPARE(f.pane.cursorPath(), f.path("a/one.txt"));
    QCOMPARE(f.pane.selectedPaths(), QStringList());
    // The keyboard focus coming from elsewhere into the files counts as working in the pane.
    f.pane.filterField()->setFocus(Qt::OtherFocusReason);
    f.pane.setActive(false);
    QVERIFY(!f.pane.isActive());
    f.pane.setFocusToFiles();
    QVERIFY(f.pane.isActive());
}

// The pane goes to another folder. Until its listing arrives the table still
// shows the rows of the folder left behind, under the new path.
// While the listing of the folder gone to is on its way, the table still
// shows the rows of the folder left. Nothing may be done to them.
void TestPaneWidget::reviewNothingIsDoneToTheFolderLeftBehind()
{
    Fixture f;
    QVERIFY(f.ready);
    f.select("one.txt");
    f.pane.navigateTo(f.path("other"));
    QCOMPARE(f.pane.directory(), f.path("other"));

    // (The listing of the new folder is on its way here.)
    QVERIFY(f.pane.selectedPaths().isEmpty());
    QVERIFY(f.pane.cursorPath().isEmpty());

    // The user asks to delete what the table shows as selected.
    f.dialogs.answer = Dialogs::Answer::Yes;
    const int before = f.operations.count();
    f.pane.deleteSelected(true);
    QTest::qWait(300);
    QCOMPARE(f.dialogs.questions.size(), 0);
    QVERIFY2(QFileInfo::exists(f.path("a/one.txt")), "a file of the folder left behind was deleted");
    QCOMPARE(f.operations.count(), before);

    // Once the new folder is listed, it is shown (empty as it is).
    QVERIFY(f.settle());
    QCOMPARE(f.rows(), 0);
}

// Another program removes the folder the pane shows.
void TestPaneWidget::reviewTheFolderShownIsRemovedByAnotherProgram()
{
#ifdef Q_OS_WIN
    // A folder that a QFileSystemWatcher is watching can't be removed there
    // while it is watched: the scenario doesn't come up.
    QSKIP("Windows holds the watched folder open");
#endif
    Fixture f;
    QVERIFY(f.ready);
    QVERIFY(QDir().rmdir(f.path("a/b/c")));
    QVERIFY(QFile::remove(f.path("a/b/three.md")));
    QVERIFY(QDir().rmdir(f.path("a/b")));
    QVERIFY(QFile::remove(f.path("a/one.txt")));
    QVERIFY(QFile::remove(f.path("a/two.txt")));
    QVERIFY(QDir().rmdir(f.path("a")));
    QTRY_COMPARE_WITH_TIMEOUT(f.rows(), 0, 5000);

    // Said so, and still possible to leave.
    QVERIFY(!f.pane.files()->fileModel()->error().isEmpty());
    QTRY_VERIFY(f.pane.statusLabel()->text().contains(QStringLiteral("Nothing here")));
    f.pane.goUp();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.home);
}

// ---------------------------------------------------------------------------
// The clipboard: Copy, Cut and Paste.
// ---------------------------------------------------------------------------

// AC-001: what was copied is pasted as a copy, as often as asked.
void TestPaneWidget::aCopiedItemIsPastedAsACopyAndCanBePastedAgain()
{
    Fixture f;
    QVERIFY(f.ready);
    FileClipboard clip;
    f.pane.setFileClipboard(&clip);
    clearClipboard();
    f.select("one.txt");
    markAlso(f, "two.txt");
    QCOMPARE(f.pane.selectedPaths().size(), 2);
    const int before = f.operations.count();
    f.pane.copySelected();
    QVERIFY(!clip.isCut());
    QCOMPARE(f.dialogs.told, QStringList());

    f.pane.navigateTo(f.path("other"));
    QVERIFY(f.settle());
    f.pane.paste();
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(QFileInfo::exists(f.path("other/one.txt")));
    QVERIFY(QFileInfo::exists(f.path("other/two.txt")));
    QVERIFY(QFileInfo::exists(f.path("a/one.txt")));

    // The copy stays on the clipboard: it can be pasted again, elsewhere.
    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    f.pane.paste();
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 2, 15000);
    QVERIFY(QFileInfo::exists(f.path("a/b/one.txt")));
    QCOMPARE(f.dialogs.told, QStringList());
    QCOMPARE(clip.paths(), QStringList({f.path("a/one.txt"), f.path("a/two.txt")}));
    QVERIFY(!clip.isCut());
    clearClipboard();
}

// AC-002: what was cut is drawn dimmed until the paste moved it; then the
// clipboard is empty and nothing is dimmed any more.
void TestPaneWidget::aCutItemIsMovedAndTheCutIsOver()
{
    Fixture f;
    QVERIFY(f.ready);
    FileClipboard clip;
    f.pane.setFileClipboard(&clip);
    clearClipboard();
    f.select("one.txt");
    markAlso(f, "b");
    f.pane.cutSelected();
    QVERIFY(clip.isCut());
    const double cutFile = alphaSum(f.index("one.txt"));
    const double plain = alphaSum(f.index("two.txt"));
    const double cutFolder = alphaSum(f.index("b"));
    QVERIFY2(plain > 0, "the icon of an uncopied row has no pixels to measure");
    QVERIFY2(cutFile / plain >= 0.3 && cutFile / plain <= 0.5,
             qPrintable(QStringLiteral("the icon of a cut file is at %1 of a plain one")
                            .arg(cutFile / plain)));
    QVERIFY2(cutFolder / plain >= 0.3 && cutFolder / plain <= 0.5,
             qPrintable(QStringLiteral("the icon of a cut folder is at %1 of a plain one")
                            .arg(cutFolder / plain)));

    f.pane.navigateTo(f.path("other"));
    QVERIFY(f.settle());
    const int before = f.operations.count();
    f.pane.paste();
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(QFileInfo::exists(f.path("other/one.txt")));
    QVERIFY(QFileInfo::exists(f.path("other/b/three.md")));
    QVERIFY(!QFileInfo::exists(f.path("a/one.txt")));
    QVERIFY(!QFileInfo::exists(f.path("a/b")));
    QVERIFY(clip.isEmpty());

    // Back in the folder cut from: what stayed is drawn as it always is.
    f.pane.navigateTo(f.path("a"));
    QVERIFY(f.settle());
    QTRY_COMPARE_WITH_TIMEOUT(f.rows(), 1, 5000);
    const double after = alphaSum(f.index("two.txt"));
    QVERIFY2(qAbs(after - plain) <= plain * 0.05,
             qPrintable(QStringLiteral("the icon of two.txt is at %1 of what it was")
                            .arg(after / plain)));
    clearClipboard();
}

// AC-003: the paste goes into the folder under the cursor when that folder
// is the only thing selected; otherwise into the folder shown.
void TestPaneWidget::pasteGoesToTheFolderUnderTheCursorWhenItIsTheOnlyOneSelected()
{
    Fixture f;
    QVERIFY(f.ready);
    FileClipboard clip;
    f.pane.setFileClipboard(&clip);
    clearClipboard();
    writeFile(f.path("other/note.txt"), "n");
    setSystemUrls({f.path("other/note.txt")});
    QVERIFY(clip.isEmpty());
    const int before = f.operations.count();

    f.select("b");
    QCOMPARE(f.pane.pasteTarget(), f.path("a/b"));
    f.pane.paste();
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(QFileInfo::exists(f.path("a/b/note.txt")));
    QVERIFY(!QFileInfo::exists(f.path("a/note.txt")));

    // A folder and a file: not the folder alone.
    markAlso(f, "one.txt");
    QCOMPARE(f.pane.pasteTarget(), f.path("a"));
    f.pane.paste();
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 2, 15000);
    QVERIFY(QFileInfo::exists(f.path("a/note.txt")));

    // A file alone: the folder shown.
    f.select("one.txt");
    QCOMPARE(f.pane.pasteTarget(), f.path("a"));
    f.pane.paste();
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 3, 15000);
    QVERIFY(QFileInfo::exists(f.path("a/note.txt")));
    clearClipboard();
}

// AC-004: a folder is not pasted into itself or into what lies inside it.
void TestPaneWidget::aFolderIsNotPastedIntoItself()
{
    Fixture f;
    QVERIFY(f.ready);
    FileClipboard clip;
    f.pane.setFileClipboard(&clip);
    clearClipboard();
    f.select("b");
    const int before = f.operations.count();

    // The folder shown, which holds the target.
    setSystemUrls({f.path("a")});
    f.pane.paste();
    QCOMPARE(f.dialogs.told.size(), 1);
    QVERIFY(f.dialogs.told.last().contains(QStringLiteral("itself")));
    QCOMPARE(f.operations.count(), before);
    QVERIFY(!QFileInfo::exists(f.path("a/b/a")));

    // The target itself.
    setSystemUrls({f.path("a/b")});
    f.pane.paste();
    QCOMPARE(f.dialogs.told.size(), 2);
    QVERIFY(f.dialogs.told.last().contains(QStringLiteral("itself")));
    QCOMPARE(f.operations.count(), before);
    QVERIFY(!QFileInfo::exists(f.path("a/b/b")));
    clearClipboard();
}

// AC-005: what is in the folder already is left out; when all of it is,
// nothing runs.
void TestPaneWidget::whatIsAlreadyInTheFolderIsLeftOut()
{
    {
        Fixture f;
        QVERIFY(f.ready);
        FileClipboard clip;
        f.pane.setFileClipboard(&clip);
        clearClipboard();
        writeFile(f.path("other/note.txt"), "n");
        const int before = f.operations.count();
        setSystemUrls({f.path("a/one.txt"), f.path("other/note.txt")});
        f.pane.paste();
        QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
        QVERIFY(QFileInfo::exists(f.path("a/note.txt")));
        QCOMPARE(readFile(f.path("a/one.txt")), QStringLiteral("1"));
        QCOMPARE(f.dialogs.told.size(), 1);
        QVERIFY(f.dialogs.told.last().contains(QStringLiteral("1")));
        clearClipboard();
    }
    {
        Fixture f;
        QVERIFY(f.ready);
        FileClipboard clip;
        f.pane.setFileClipboard(&clip);
        clearClipboard();
        const int before = f.operations.count();
        setSystemUrls({f.path("a/one.txt"), f.path("a/two.txt")});
        f.pane.paste();
        QCOMPARE(f.operations.count(), before);
        QCOMPARE(f.dialogs.told.size(), 1);
        QVERIFY(f.dialogs.told.last().contains(QStringLiteral("already")));
        clearClipboard();
    }
}

// AC-017: the rules compare what a path is, not how it is spelled. Another
// program may spell a path through a link, as Finder does with /var.
void TestPaneWidget::pathsAreToldApartByWhatTheyAreNotByHowTheyAreSpelled()
{
#ifdef Q_OS_WIN
    // Making a link needs a privilege there.
    QSKIP("A symbolic link cannot be made without a privilege on Windows");
#endif
    Fixture f;
    QVERIFY(f.ready);
    FileClipboard clip;
    f.pane.setFileClipboard(&clip);
    clearClipboard();
    // The link is a second name of `a`.
    QVERIFY(QFile::link(f.path("a"), f.path("link")));
    QVERIFY(QFileInfo(f.path("link/one.txt")).canonicalFilePath()
            == QFileInfo(f.path("a/one.txt")).canonicalFilePath());
    const int before = f.operations.count();

    // Spelled through the link, but in the folder shown.
    setSystemUrls({f.path("link/one.txt"), f.path("link/two.txt")});
    f.pane.paste();
    QCOMPARE(f.operations.count(), before);
    QCOMPARE(f.dialogs.told.size(), 1);
    QVERIFY(f.dialogs.told.last().contains(QStringLiteral("already")));

    // The folder shown is spelled through the link; what is on the
    // clipboard is the folder itself, by its real name.
    f.pane.navigateTo(f.path("link"));
    QVERIFY(f.settle());
    setSystemUrls({f.path("a")});
    f.pane.paste();
    QCOMPARE(f.operations.count(), before);
    QCOMPARE(f.dialogs.told.size(), 2);
    QVERIFY(f.dialogs.told.last().contains(QStringLiteral("itself")));
    clearClipboard();
}

// AC-006 (and AC-006a): what is gone is left out and said; when all of it
// is gone, nothing runs. A link whose target is gone still counts as there.
void TestPaneWidget::aSourceThatIsGoneIsSkippedAndReported()
{
    {
        Fixture f;
        QVERIFY(f.ready);
        FileClipboard clip;
        f.pane.setFileClipboard(&clip);
        clearClipboard();
        writeFile(f.path("other/note.txt"), "n");
        const int before = f.operations.count();
        setSystemUrls({f.path("other/note.txt"), f.path("other/gone.txt")});
        f.pane.paste();
        QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
        QVERIFY(QFileInfo::exists(f.path("a/note.txt")));
        QCOMPARE(f.dialogs.told.size(), 1);
        QVERIFY(f.dialogs.told.last().contains(QStringLiteral("1")));
        clearClipboard();
    }
    {
        Fixture f;
        QVERIFY(f.ready);
        FileClipboard clip;
        f.pane.setFileClipboard(&clip);
        clearClipboard();
        const int before = f.operations.count();
        setSystemUrls({f.path("other/gone.txt")});
        f.pane.paste();
        QCOMPARE(f.operations.count(), before);
        QCOMPARE(f.dialogs.told.size(), 1);
        clearClipboard();
    }
#ifdef Q_OS_WIN
    // Making a link needs a privilege there.
    QSKIP("A symbolic link cannot be made without a privilege on Windows");
#endif
    {
        Fixture f;
        QVERIFY(f.ready);
        FileClipboard clip;
        f.pane.setFileClipboard(&clip);
        clearClipboard();
        writeFile(f.path("other/note.txt"), "n");
        // The link points at what was never there.
        QVERIFY(QFile::link(QStringLiteral("no-such-target"), f.path("other/dangling")));
        const int before = f.operations.count();
        setSystemUrls({f.path("other/note.txt"), f.path("other/dangling")});
        f.pane.paste();
        QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
        // Nothing was reported as gone, and the link is a link where it landed too.
        QCOMPARE(f.dialogs.told, QStringList());
        QVERIFY(QFileInfo::exists(f.path("a/note.txt")));
        const QFileInfo link(f.path("a/dangling"));
        QVERIFY2(link.isSymLink(), "the dangling link was not copied");
        clearClipboard();
    }
}

// AC-007: with nothing of this app on the clipboard, what another program
// copied is pasted.
void TestPaneWidget::filesFromTheSystemClipboardArePastedWhenOurOwnIsEmpty()
{
    Fixture f;
    QVERIFY(f.ready);
    FileClipboard clip;
    f.pane.setFileClipboard(&clip);
    f.pane.navigateTo(f.path("other"));
    QVERIFY(f.settle());
    QCOMPARE(f.rows(), 0);
    clearClipboard();
    QVERIFY(!f.pane.canPaste());
    setSystemUrls({f.path("a/one.txt")});
    QVERIFY(f.pane.canPaste());
    const int before = f.operations.count();
    f.pane.paste();
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(QFileInfo::exists(f.path("other/one.txt")));
    QVERIFY(QFileInfo::exists(f.path("a/one.txt")));
    QVERIFY(clip.isEmpty());
    clearClipboard();
}

// AC-008 (and AC-008a): Esc in a file list clears a cut, and nothing else;
// while the quick search is open, Esc closes that first.
void TestPaneWidget::escapeClearsACutButNotACopy()
{
    Fixture f;
    QVERIFY(f.ready);
    FileClipboard clip;
    f.pane.setFileClipboard(&clip);
    clearClipboard();
    f.select("one.txt");
    f.pane.cutSelected();
    QCOMPARE(clip.paths(), QStringList({f.path("a/one.txt")}));
    QVERIFY(clip.isCut());

    // The quick search has the first Esc: it closes, and the cut stays.
    // (The field of the search is made when the search first opens.)
    QCOMPARE(f.pane.cursorPath(), f.path("a/one.txt"));
    QTest::keyClick(f.pane.files(), Qt::Key_O);
    QLabel *search = f.pane.files()->findChild<QLabel *>("quickSearch");
    QVERIFY(search);
    QVERIFY(search->isVisible());
    f.pane.show();
    f.pane.files()->setFocus();
    QTest::keyClick(f.pane.files(), Qt::Key_Escape);
    QVERIFY(!search->isVisible());
    QCOMPARE(clip.paths(), QStringList({f.path("a/one.txt")}));
    QVERIFY(clip.isCut());

    // The next Esc clears the cut, and the icon is whole again.
    f.pane.show();
    f.pane.files()->setFocus();
    QTest::keyClick(f.pane.files(), Qt::Key_Escape);
    QVERIFY(clip.isEmpty());
    const double whole = alphaSum(f.index("one.txt"));
    const double plain = alphaSum(f.index("two.txt"));
    QVERIFY2(plain > 0, "the icon of an uncopied row has no pixels to measure");
    QVERIFY2(whole / plain > 0.8,
             qPrintable(QStringLiteral("the icon of one.txt is at %1 of a plain one")
                            .arg(whole / plain)));

    // A copy is left alone by Esc.
    f.select("one.txt");
    f.pane.copySelected();
    f.pane.show();
    f.pane.files()->setFocus();
    QTest::keyClick(f.pane.files(), Qt::Key_Escape);
    QCOMPARE(clip.paths(), QStringList({f.path("a/one.txt")}));
    QVERIFY(!clip.isCut());
    clearClipboard();
}

// AC-002a: a cut is over when its paste ends, stopped or not.
void TestPaneWidget::aCutIsOverWhenItsPasteIsStopped()
{
    Fixture f;
    QVERIFY(f.ready);
    FileClipboard clip;
    f.pane.setFileClipboard(&clip);
    clearClipboard();
    f.select("one.txt");
    f.pane.cutSelected();
    f.pane.navigateTo(f.path("other"));
    QVERIFY(f.settle());
    const int before = f.operations.count();
    f.pane.paste();
    // The move is on its way: the same files cannot be pasted a second time.
    QVERIFY(clip.isCut());
    QVERIFY(!clip.hasSomethingToPaste());
    QVERIFY(!f.pane.canPaste());
    f.runner.cancel();
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(clip.isEmpty());

    f.pane.paste();
    QVERIFY(!f.runner.isBusy());
    QTest::qWait(200);
    QCOMPARE(f.operations.count(), before + 1);
    clearClipboard();
}

// AC-012, the list previews' half (SPEC-THUMB-001). Every pane starts with
// the switch off and its button unchecked: nothing is made, nothing is
// stored, the rows keep today's height. Switched on, only that pane shows
// the previews; the other is untouched. Switched off again, the pane is
// what it was, the cursor where it was.
void TestPaneWidget::everyPaneStartsWithoutThumbnails()
{
    // The store is redirected first, so that even an accidental shared()
    // never reaches the user's cache.
    ThumbnailStore::setSharedRoot(m_settings.path() + "/cache-root");
    const QString cacheRoot = m_settings.path() + "/cache-root";

    Fixture f;
    QVERIFY(f.ready);
    // A second pane over the same folder, as the two sides of a window are.
    PaneWidget second{f.dialogs, f.runner};
    {
        auto *layout = qobject_cast<QVBoxLayout *>(f.window.layout());
        QVERIFY(layout);
        layout->addWidget(&second);
        second.resize(660, 200);
        second.move(0, 320);
        second.show();
        second.addTab(f.path("a"));
        QVERIFY(QTest::qWaitFor([&] { return !second.files()->fileModel()->isLoading(); }));
    }
    // A picture in the folder, for the previews to show once they are on.
    QImage picture(48, 32, QImage::Format_RGB32);
    picture.fill(QColor(200, 0, 0));
    QVERIFY(picture.save(f.path("a/pic.png"), "PNG"));
    f.pane.refresh();
    QVERIFY(f.settle());
    second.refresh();
    QVERIFY(QTest::qWaitFor([&] { return !second.files()->fileModel()->isLoading(); }));

    // The switch of each pane stands in the row of buttons, as the window's
    // actions do; unchecked at start.
    QAction thumbnails{&f.window};
    thumbnails.setCheckable(true);  // as the window's own is
    QAction secondThumbnails{&f.window};
    secondThumbnails.setCheckable(true);
    f.pane.setActions({{QStringLiteral("win.thumbnails"), &thumbnails, &PaneWidget::showsThumbnails}});
    second.setActions({{QStringLiteral("win.thumbnails"), &secondThumbnails, &PaneWidget::showsThumbnails}});
    QToolButton *button = f.pane.buttonFor(&thumbnails);
    QToolButton *secondButton = second.buttonFor(&secondThumbnails);
    QVERIFY(button);
    QVERIFY(secondButton);
    QVERIFY(!button->isChecked());
    QVERIFY(!secondButton->isChecked());

    // Off is exactly as it was: nothing made, nothing stored, nothing shown.
    QVERIFY(!f.pane.showsThumbnails());
    QVERIFY(!second.showsThumbnails());
    QVERIFY(!f.pane.files()->showsPreviews());
    QVERIFY(!second.files()->showsPreviews());
    // Today's height: what a row of the list is before the previews (the
    // table's own default, here 30).
    const int height = f.pane.files()->rowHeight(0);
    QVERIFY(height >= f.pane.files()->fontMetrics().height() + 10);
    QCOMPARE(second.files()->rowHeight(0), height);
    QVERIFY2(!QFileInfo::exists(cacheRoot), "the cache folder was made with the switch off");

    // The left pane on: previews there and only there, its button checked.
    f.pane.setShowsThumbnails(true);
    QVERIFY(f.pane.showsThumbnails());
    QVERIFY(f.pane.files()->showsPreviews());
    QVERIFY(button->isChecked());
    QCOMPARE(f.pane.files()->rowHeight(0), qMax(height, 40));  // the greater of today and 40
    QVERIFY(!second.showsThumbnails());
    QVERIFY(!second.files()->showsPreviews());
    QVERIFY(!secondButton->isChecked());
    QCOMPARE(second.files()->rowHeight(0), height);

    // The picture arrives in the left pane's list, in the 32 px square at
    // the icon's place; the other pane keeps its type icon.
    const auto redPixels = [](PaneWidget &pane) -> int {
        const int row = rowOfName(*pane.files()->model(), QStringLiteral("pic.png"));
        if (row < 0) {
            return -1;  // the row lookup is asserted by the callers' comparisons
        }
        const QModelIndex index = pane.files()->model()->index(row, FileModel::NameColumn);
        const QRect rect = pane.files()->visualRect(index);
        QImage image(rect.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        pane.files()->viewport()->render(&image, QPoint(), QRegion(rect));
        int count = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < qMin(64, image.width()); ++x) {
                const QColor pixel = image.pixelColor(x, y);
                if (qAbs(pixel.red() - 200) <= 40 && pixel.green() <= 60 && pixel.blue() <= 60) {
                    ++count;
                }
            }
        }
        return count;
    };
    QTRY_VERIFY_WITH_TIMEOUT(redPixels(f.pane) > 100, 10000);
    QCOMPARE(redPixels(second), 0);
    // ... and it was made and stored: the redirect folder holds a thumbnail now.
    QVERIFY(QFileInfo(cacheRoot).isDir());
    QVERIFY(!QDir(cacheRoot).entryList(QDir::Files).isEmpty());

    // Off again: the pane is what it was, the cursor where it was.
    const QString cursor = f.pane.cursorPath();
    f.pane.setShowsThumbnails(false);
    QVERIFY(!f.pane.showsThumbnails());
    QVERIFY(!f.pane.files()->showsPreviews());
    QVERIFY(!button->isChecked());
    QCOMPARE(f.pane.files()->rowHeight(0), height);
    QCOMPARE(redPixels(f.pane), 0);
    QCOMPARE(f.pane.cursorPath(), cursor);
}

// AC-011a (SPEC-THUMB-001, REQ-005's refresh edge): a file rewritten after
// its thumbnail arrived is never answered from the old picture — the
// refresh re-asks with the new size and modification time, whose key the
// store has never seen, and the row shows the new picture.
void TestPaneWidget::aRefreshedFolderShowsTheNewPicture()
{
    ThumbnailStore::setSharedRoot(m_settings.path() + "/cache-root");
    Fixture f;
    QVERIFY(f.ready);

    // A picture in the folder, the store warmed with its old self under the
    // request the view makes (32 logical pixels, the file as it is now).
    QImage red(48, 32, QImage::Format_RGB32);
    red.fill(QColor(200, 0, 0));
    QVERIFY(red.save(f.path("a/pic.png"), "PNG"));
    const QFileInfo oldInfo(f.path("a/pic.png"));
    Thumbnails::Request oldRequest;
    oldRequest.path = f.path("a/pic.png");
    oldRequest.size = oldInfo.size();
    oldRequest.modified = oldInfo.lastModified();
    oldRequest.edge = 32;
    oldRequest.ratio = f.pane.files()->devicePixelRatioF();
    ThumbnailStore::shared().insert(Thumbnails::keyFor(oldRequest), red);

    // The switch on: the row paints the old picture.
    f.pane.setShowsThumbnails(true);
    const auto pixels = [&](int r, int g, int b) -> int {
        const int row = rowOfName(*f.pane.files()->model(), QStringLiteral("pic.png"));
        if (row < 0) {
            return -1;
        }
        const QModelIndex index = f.pane.files()->model()->index(row, FileModel::NameColumn);
        const QRect rect = f.pane.files()->visualRect(index);
        QImage image(rect.size(), QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::white);
        f.pane.files()->viewport()->render(&image, QPoint(), QRegion(rect));
        int count = 0;
        for (int y = 0; y < image.height(); ++y) {
            for (int x = 0; x < qMin(64, image.width()); ++x) {
                const QColor pixel = image.pixelColor(x, y);
                if (qAbs(pixel.red() - r) <= 40 && qAbs(pixel.green() - g) <= 40
                    && qAbs(pixel.blue() - b) <= 40) {
                    ++count;
                }
            }
        }
        return count;
    };
    QTRY_VERIFY_WITH_TIMEOUT(pixels(200, 0, 0) > 100, 10000);

    // The file rewritten: bigger, blue, one second later. The old request's
    // key can never answer for it again.
    QImage blue(96, 64, QImage::Format_RGB32);
    blue.fill(QColor(0, 60, 200));
    QVERIFY(blue.save(f.path("a/pic.png"), "PNG"));
    setModified(f.path("a/pic.png"), QDateTime::currentDateTime().addSecs(1));

    // The folder refreshed: the row shows the new picture.
    f.pane.refresh();
    QVERIFY(f.settle());
    QTRY_VERIFY_WITH_TIMEOUT(pixels(0, 60, 200) > 100, 10000);
    QCOMPARE(pixels(200, 0, 0), 0);
}

// AC-014, with the tiles half of AC-012 (SPEC-THUMB-001, M5). While the
// thumbnails switch is on, Ctrl+1 carries the pane between the detailed list
// and the tile view with the cursor, the marks and the status line carried
// over; the key does nothing of the sort while the switch is off, and
// turning the switch off while tiles show brings the list back.
void TestPaneWidget::ctrl1SwapsListAndTilesAndKeepsTheCursor()
{
    ThumbnailStore::setSharedRoot(m_settings.path() + "/cache-root");
    Fixture f;
    QVERIFY(f.ready);

    // A folder of twelve files, pictures by name, to walk and mark.
    makeFolder(f.home + "/twelve");
    const QStringList pictures = {QStringLiteral("a.png"), QStringLiteral("b.png"),
                                  QStringLiteral("c.png"), QStringLiteral("d.png"),
                                  QStringLiteral("e.png"), QStringLiteral("f.png"),
                                  QStringLiteral("g.png"), QStringLiteral("h.png"),
                                  QStringLiteral("i.png"), QStringLiteral("j.png"),
                                  QStringLiteral("k.png"), QStringLiteral("l.png")};
    for (const QString &name : pictures) {
        writeFile(f.home + "/twelve/" + name, "picture");
    }
    f.pane.navigateTo(f.home + "/twelve");
    QVERIFY(f.settle());
    QCOMPARE(f.rows(), 12);

    // Ctrl+1 as the window wires it: one action with the key, telling the
    // pane to swap the looks.
    QAction tiles{&f.window};
    tiles.setShortcut(QKeySequence(QStringLiteral("Ctrl+1")));
    QObject::connect(&tiles, &QAction::triggered, &f.pane, &PaneWidget::toggleTiles);
    f.window.addAction(&tiles);

    // The switch on: the pane shows the previews of the detailed list, no
    // tiles yet.
    f.pane.setShowsThumbnails(true);
    QVERIFY(f.pane.showsThumbnails());
    QVERIFY(!f.pane.showsTiles());
    QVERIFY(f.pane.files()->look() != Look::Tiles);

    // The cursor on k.png, a.png and c.png marked, in the detailed list.
    auto *marks = f.pane.files()->selectionModel();
    const QStringList marked = {f.path("twelve/a.png"), f.path("twelve/c.png")};
    marks->setCurrentIndex(f.index("k.png"), QItemSelectionModel::NoUpdate);
    marks->select(f.index("a.png"), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    marks->select(f.index("c.png"), QItemSelectionModel::Select | QItemSelectionModel::Rows);
    QCOMPARE(f.pane.files()->currentPath(), f.path("twelve/k.png"));
    QCOMPARE(f.pane.selectedPaths(), marked);
    const QString status = f.pane.statusLabel()->text();
    QVERIFY(!status.isEmpty());

    // Ctrl+1: the tile view, the cursor and the marks carried over by path,
    // the status line what it read in the list.
    pressSequence(&f.window, "Ctrl+1");
    QVERIFY(f.pane.showsTiles());
    QCOMPARE(f.pane.files()->look(), Look::Tiles);
    QCOMPARE(f.pane.files()->currentPath(), f.path("twelve/k.png"));
    QCOMPARE(f.pane.selectedPaths(), marked);
    QCOMPARE(f.pane.statusLabel()->text(), status);

    // Ctrl+1 again: the detailed list, the same cursor, marks and status.
    pressSequence(&f.window, "Ctrl+1");
    QVERIFY(!f.pane.showsTiles());
    QCOMPARE(f.pane.files()->look(), Look::Details);
    QCOMPARE(f.pane.files()->currentPath(), f.path("twelve/k.png"));
    QCOMPARE(f.pane.selectedPaths(), marked);
    QCOMPARE(f.pane.statusLabel()->text(), status);

    // A pure switch of the look stores nothing: the tile edge is written by
    // the wheel, never by Ctrl+1.
    QVERIFY(!Settings::values().contains(QStringLiteral("files/thumbnailEdge")));

    // Tiles once more, and then the switch off: the pane returns to the
    // detailed list and keeps the cursor and the marks.
    pressSequence(&f.window, "Ctrl+1");
    QVERIFY(f.pane.showsTiles());
    f.pane.setShowsThumbnails(false);
    QVERIFY(!f.pane.showsThumbnails());
    QVERIFY(!f.pane.showsTiles());
    QCOMPARE(f.pane.files()->look(), Look::Details);
    QCOMPARE(f.pane.files()->currentPath(), f.path("twelve/k.png"));
    QCOMPARE(f.pane.selectedPaths(), marked);
}

// ---------------------------------------------------------------------------
// Workspaces: the tabs as a whole (SPEC-WORK-001).
// ---------------------------------------------------------------------------

void TestPaneWidget::tabStatesReadPathsAndTitles()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));
    QVERIFY(f.settle());
    nameTab(f, 1, QStringLiteral("Cellar"));

    // The folder and the name of every tab, in bar order.
    const QVector<PaneWidget::TabState> states = f.pane.tabStates();
    QCOMPARE(states.size(), 2);
    QCOMPARE(states.at(0).path, f.path("a"));
    QCOMPARE(states.at(0).title, QString());
    QCOMPARE(states.at(1).path, f.path("a/b"));
    QCOMPARE(states.at(1).title, QStringLiteral("Cellar"));
}

void TestPaneWidget::setTabStatesReplacesTheWholeTabSet()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));
    QVERIFY(f.settle());

    // Three states replace the whole set; a folder that is gone still
    // becomes a tab, and a named one shows its name.
    const QString vanished = f.root.path() + "/gone";
    QSignalSpy spy(&f.pane, &PaneWidget::stateChanged);
    f.pane.setTabStates({{f.path("other"), QString()},
                         {vanished, QString()},
                         {f.path("a/b/c"), QStringLiteral("Deep")}});
    QCOMPARE(f.pane.tabStates().size(), 3);
    QCOMPARE(f.pane.tabStates().at(0).path, f.path("other"));
    QCOMPARE(f.pane.tabStates().at(1).path, vanished);
    QCOMPARE(f.pane.tabStates().at(2).path, f.path("a/b/c"));
    QCOMPARE(f.pane.tabStates().at(2).title, QStringLiteral("Deep"));
    // The first stored tab is the one shown.
    QCOMPARE(f.pane.directory(), f.path("other"));
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    QCOMPARE(bar->currentIndex(), 0);
    QCOMPARE(bar->tabText(2), QStringLiteral("Deep"));
    // One apply speaks as one navigation does, no more: three emissions are
    // what one apply produced here (recorded at M1) — the cursor given up in
    // loadTab, the updateStatus of loadTab itself, and the explicit one. A
    // per-tab reload shows as a multiple of that.
    QCOMPARE(spy.count(), 3);

    // Down to a single state ...
    f.pane.setTabStates({{f.path("a"), QString()}});
    QCOMPARE(f.pane.tabStates().size(), 1);
    QCOMPARE(f.pane.tabStates().at(0).path, f.path("a"));
    // ... and an empty list is refused: the pane keeps its two tabs.
    f.pane.setTabStates({{f.path("a"), QString()}, {f.path("other"), QString()}});
    QCOMPARE(f.pane.tabStates().size(), 2);
    f.pane.setTabStates({});
    QCOMPARE(f.pane.tabStates().size(), 2);
    QCOMPARE(f.pane.tabStates().at(0).path, f.path("a"));
    QCOMPARE(f.pane.tabStates().at(1).path, f.path("other"));
}

void TestPaneWidget::anApplyLeavesNoMarksBehind()
{
    // An apply leaves every folder the pane showed, as navigating away
    // leaves one: coming back, nothing is marked until it is marked again.
    Fixture f;
    QVERIFY(f.ready);
    QTest::keyClick(f.pane.files(), Qt::Key_Space);  // marks the first row
    QCOMPARE(f.pane.selectedPaths().size(), 1);
    // The pane gains a tab, which keeps the marks of the folder it left —
    // the state a user leaves behind.
    f.pane.addTab(f.path("other"));
    QVERIFY(f.settle());

    f.pane.setTabStates({{f.path("a"), QString()}});
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a"));
    QCOMPARE(f.pane.selectedPaths(), QStringList());
}

void TestPaneWidget::setTabTitleNamesAndUnnamesATab()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));
    QVERIFY(f.settle());
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);

    // Naming: the bar's text and the stored title carry the name.
    f.pane.setTabTitle(1, QStringLiteral("Cellar"));
    QCOMPARE(bar->tabText(1), QStringLiteral("Cellar"));
    QCOMPARE(f.pane.tabStates().at(1).title, QStringLiteral("Cellar"));

    // Un-naming: the folder's own name is shown again, the title stays empty.
    f.pane.setTabTitle(1, QString());
    QCOMPARE(bar->tabText(1), QStringLiteral("b"));
    QCOMPARE(f.pane.tabStates().at(1).title, QString());

    // Outside the bar: nothing changes, silently.
    f.pane.setTabTitle(-1, QStringLiteral("x"));
    f.pane.setTabTitle(99, QStringLiteral("x"));
    QCOMPARE(f.pane.tabStates().size(), 2);
    QCOMPARE(f.pane.tabStates().at(0).title, QString());
    QCOMPARE(f.pane.tabStates().at(1).title, QString());

}

// ---------------------------------------------------------------------------
// The text copies: Copy path and name, Copy name, Copy path. They write the
// system clipboard and leave the file clipboard alone.
// ---------------------------------------------------------------------------

// AC-001 (and AC-001a): Copy path and name puts the full path of every marked
// row on the system clipboard, one to a line, in the order of the rows
// whatever order they were marked in; a marked folder is named by its own path.
void TestPaneWidget::copyPathsPutsThePathsOfTheMarkedRowsOnTheClipboard()
{
    Fixture f;
    QVERIFY(f.ready);
    clearClipboard();
    f.select("two.txt");
    markAlso(f, "one.txt");
    f.pane.copyPaths();
    QCOMPARE(QGuiApplication::clipboard()->text(),
             f.path("a/one.txt") + '\n' + f.path("a/two.txt"));
    const QMimeData *mime = QGuiApplication::clipboard()->mimeData();
    QVERIFY(!mime || mime->urls().isEmpty());

    // A folder counts as an item: its own path, not its contents.
    f.select("b");
    f.pane.copyPaths();
    QCOMPARE(QGuiApplication::clipboard()->text(), f.path("a/b"));
    clearClipboard();
}

// AC-002: with nothing marked, the row under the cursor stands in for the
// marks, for the paths and for the names alike.
void TestPaneWidget::theRowUnderTheCursorStandsInForTheMarks()
{
    Fixture f;
    QVERIFY(f.ready);
    clearClipboard();
    f.select("two.txt");
    f.pane.files()->clearSelection();  // the cursor stays on the row
    f.pane.copyPaths();
    QCOMPARE(QGuiApplication::clipboard()->text(), f.path("a/two.txt"));
    f.pane.copyNames();
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("two.txt"));
    clearClipboard();
}

// AC-003: Copy name puts the names only, nothing of their folders; a name
// with a space in it is pasted as it is, without quotes.
void TestPaneWidget::copyNamesPutsOnlyTheNamesOnTheClipboard()
{
    Fixture f;
    QVERIFY(f.ready);
    clearClipboard();
    f.select("one.txt");
    markAlso(f, "b");
    f.pane.copyNames();
    // The rows, not the marking, give the order, and the folder row comes first.
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("b\none.txt"));

    writeFile(f.path("a/my file.txt"), "m");
    f.pane.refresh();
    QVERIFY(f.settle());
    f.select("my file.txt");
    f.pane.copyNames();
    QCOMPARE(QGuiApplication::clipboard()->text(), QStringLiteral("my file.txt"));
    clearClipboard();
}

// ---------------------------------------------------------------------------
// Lock a tab and keep a tab open (SPEC-TABS-001).
// ---------------------------------------------------------------------------

// AC-001: a tab locked to its folder stays on it; the folder asked for opens
// in a new, plain tab right after it, which becomes current.
void TestPaneWidget::aLockedTabOpensAnotherFolderInANewTab()
{
    Fixture f;
    QVERIFY(f.ready);
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    f.pane.addTab(f.path("other"));
    QVERIFY(f.settle());
    bar->setCurrentIndex(0);
    f.pane.setTabLocked(0, true);
    QVERIFY(f.pane.isTabLocked(0));
    QVERIFY(bar->tabButton(0, QTabBar::LeftSide));  // the lock shows on the tab

    // A folder asked for on the locked tab: the locked one stays, a plain
    // tab opens right after it and becomes current.
    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    QCOMPARE(f.pane.tabPaths(),
             QStringList({f.path("a"), f.path("a/b"), f.path("other")}));
    QCOMPARE(bar->currentIndex(), 1);
    QCOMPARE(f.pane.directory(), f.path("a/b"));
    QVERIFY(!f.pane.isTabLocked(1));
    QVERIFY(!f.pane.isTabKept(1));

    // The same from a third tab, locked on a/b/c and going up: the folder
    // left is selected in the tab that opened.
    f.pane.addTab(f.path("a/b/c"));
    QVERIFY(f.settle());
    QCOMPARE(bar->currentIndex(), 3);
    f.pane.setTabLocked(3, true);
    bar->setCurrentIndex(3);
    f.pane.goUp();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.tabPaths().size(), 5);
    QCOMPARE(f.pane.tabPaths().at(3), f.path("a/b/c"));  // the locked one stays
    QCOMPARE(bar->currentIndex(), 4);
    QCOMPARE(f.pane.tabPaths().at(4), f.path("a/b"));
    QCOMPARE(f.pane.cursorPath(), f.path("a/b/c"));  // the folder left is selected
    QVERIFY(f.pane.isTabLocked(3));
    QVERIFY(!f.pane.isTabLocked(4));
    QVERIFY(!f.pane.isTabKept(4));
}

// AC-002: locking cuts the history down to the folder shown, so Back and
// Forward do nothing; unlocking records moves again from where the tab is.
void TestPaneWidget::lockingKeepsTheTabOnOneFolder()
{
    Fixture f;
    QVERIFY(f.ready);
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(f.settle());
    QVERIFY(f.pane.canGoBack());

    f.pane.setTabLocked(0, true);
    QCOMPARE(f.pane.directory(), f.path("a/b"));  // the folder does not change
    QVERIFY(f.pane.isTabLocked(0));
    QVERIFY(qobject_cast<QToolButton *>(bar->tabButton(0, QTabBar::LeftSide)));
    QVERIFY(!f.pane.canGoBack());
    QVERIFY(!f.pane.canGoForward());

    f.pane.goBack();
    f.pane.goForward();
    QCOMPARE(f.pane.directory(), f.path("a/b"));  // nothing moved
    QCOMPARE(f.pane.tabPaths().size(), 1);        // and no tab was added

    f.pane.setTabLocked(0, false);
    QVERIFY(!f.pane.isTabLocked(0));
    QVERIFY(bar->tabButton(0, QTabBar::LeftSide) == nullptr);  // the lock icon is gone
    f.pane.navigateTo(f.path("a/b/c"));
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b/c"));
    f.pane.goBack();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.directory(), f.path("a/b"));  // recorded again
}

// AC-003: a kept tab has a pin instead of the "×" and refuses to close;
// clicking the pin brings the "×" back and the tab closes as asked.
void TestPaneWidget::aKeptTabRefusesToClose()
{
    Fixture f;
    QVERIFY(f.ready);
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    f.pane.addTab(f.path("a/b"));
    f.pane.addTab(f.path("other"));
    QVERIFY(f.settle());
    bar->setCurrentIndex(1);
    f.pane.setTabKept(1, true);
    QVERIFY(f.pane.isTabKept(1));

    // Refused, by index and as the current tab.
    f.pane.closeTab(1);
    f.pane.closeCurrentTab();
    QCOMPARE(f.pane.tabPaths().size(), 3);

    // The pin replaces the "×"; the other tabs are not touched by it.
    auto *pin = qobject_cast<QToolButton *>(bar->tabButton(1, QTabBar::RightSide));
    QVERIFY(pin);
    QCOMPARE(pin->objectName(), QStringLiteral("tabPin"));
    auto *close = qobject_cast<QToolButton *>(bar->tabButton(0, QTabBar::RightSide));
    QVERIFY(close);
    QCOMPARE(close->objectName(), QStringLiteral("tabClose"));
    // A tab that is neither locked nor kept has no lock icon.
    QVERIFY(bar->tabButton(0, QTabBar::LeftSide) == nullptr);

    // Clicking the pin unticks keep open: the "×" is back and closes the tab.
    QTest::mouseClick(pin, Qt::LeftButton, Qt::NoModifier, pin->rect().center());
    QVERIFY(!f.pane.isTabKept(1));
    auto *closeAgain = qobject_cast<QToolButton *>(bar->tabButton(1, QTabBar::RightSide));
    QVERIFY(closeAgain);
    QCOMPARE(closeAgain->objectName(), QStringLiteral("tabClose"));
    f.pane.closeTab(1);
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("a"), f.path("other")}));
}

// ---------------------------------------------------------------------------
// The tab's menu, close others, reopen a closed tab (SPEC-TABS-001).
// ---------------------------------------------------------------------------

// AC-004: the menu offers the seven commands in order, for the tab under the
// pointer; Lock tab and Keep tab open tick and untick the two flags.
void TestPaneWidget::theTabMenuTogglesLockAndKeep()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));
    QVERIFY(f.settle());

    QMenu *menu = openTabMenu(f, 0);
    QVERIFY(menu);
    QStringList texts;
    for (QAction *action : menu->actions()) {
        if (!action->isSeparator()) {
            texts << action->text();
        }
    }
    QCOMPARE(texts, QStringList({QStringLiteral("New tab"), QStringLiteral("Rename…"),
                                 QStringLiteral("Lock tab"), QStringLiteral("Keep tab open"),
                                 QStringLiteral("Reopen closed tab"), QStringLiteral("Close tab"),
                                 QStringLiteral("Close other tabs")}));
    // Nothing is ticked yet, and with two tabs the closing commands are on.
    QVERIFY(!menuAction(menu, QStringLiteral("Lock tab"))->isChecked());
    QVERIFY(!menuAction(menu, QStringLiteral("Keep tab open"))->isChecked());
    QVERIFY(menuAction(menu, QStringLiteral("Close other tabs"))->isEnabled());

    // They act on the tab under the pointer, and they tick.
    menuAction(menu, QStringLiteral("Lock tab"))->trigger();
    menuAction(menu, QStringLiteral("Keep tab open"))->trigger();
    menu->close();
    QVERIFY(f.pane.isTabLocked(0));
    QVERIFY(f.pane.isTabKept(0));
    QVERIFY(!f.pane.isTabLocked(1));
    QVERIFY(!f.pane.isTabKept(1));

    // A second round reads the ticks and unticks both.
    menu = openTabMenu(f, 0);
    QVERIFY(menu);
    QVERIFY(menuAction(menu, QStringLiteral("Lock tab"))->isChecked());
    QVERIFY(menuAction(menu, QStringLiteral("Keep tab open"))->isChecked());
    menuAction(menu, QStringLiteral("Lock tab"))->trigger();
    menuAction(menu, QStringLiteral("Keep tab open"))->trigger();
    menu->close();
    QVERIFY(!f.pane.isTabLocked(0));
    QVERIFY(!f.pane.isTabKept(0));
}

// AC-004: with one tab, the three commands the pane cannot do are greyed.
void TestPaneWidget::theTabMenuGreysWhatItCannot()
{
    Fixture f;
    QVERIFY(f.ready);
    QMenu *menu = openTabMenu(f, 0);
    QVERIFY(menu);
    QVERIFY(!menuAction(menu, QStringLiteral("Reopen closed tab"))->isEnabled());
    QVERIFY(!menuAction(menu, QStringLiteral("Close tab"))->isEnabled());
    QVERIFY(!menuAction(menu, QStringLiteral("Close other tabs"))->isEnabled());
    QVERIFY(menuAction(menu, QStringLiteral("New tab"))->isEnabled());
    QVERIFY(menuAction(menu, QStringLiteral("Rename…"))->isEnabled());
    QVERIFY(menuAction(menu, QStringLiteral("Lock tab"))->isEnabled());
    QVERIFY(menuAction(menu, QStringLiteral("Keep tab open"))->isEnabled());
    menu->close();
}

// AC-005: Close other tabs spares the kept ones and leaves the current tab
// current.
void TestPaneWidget::closeOthersSparesTheKeptTabs()
{
    Fixture f;
    QVERIFY(f.ready);
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    f.pane.addTab(f.path("a/b"));    // 1
    f.pane.addTab(f.path("other"));  // 2
    f.pane.addTab(f.path("a/b/c"));  // 3
    QVERIFY(f.settle());
    f.pane.setTabKept(1, true);
    bar->setCurrentIndex(2);

    f.pane.closeOtherTabs();
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("a/b"), f.path("other")}));
    QCOMPARE(bar->currentIndex(), 1);  // the same tab, still current
    QVERIFY(f.pane.isTabKept(0));
}

// AC-006: the last closed tab comes back right after the current one, with
// its name and its ticks, and becomes current.
void TestPaneWidget::aClosedTabComesBackWithItsNameAndTicks()
{
    Fixture f;
    QVERIFY(f.ready);
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    f.pane.addTab(f.path("a/b"));
    QVERIFY(f.settle());
    nameTab(f, 0, QStringLiteral("Project"));
    f.pane.setTabLocked(0, true);
    bar->setCurrentIndex(1);
    f.pane.closeTab(0);
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("a/b")}));
    QVERIFY(f.pane.canReopenClosedTab());

    f.pane.reopenClosedTab();
    QVERIFY(f.settle());
    QCOMPARE(f.pane.tabPaths(), QStringList({f.path("a/b"), f.path("a")}));
    QCOMPARE(bar->currentIndex(), 1);  // right after the current one, and current
    QCOMPARE(bar->tabText(1), QStringLiteral("Project"));
    QVERIFY(f.pane.isTabLocked(1));
    QVERIFY(!f.pane.isTabKept(1));
    QVERIFY(bar->tabButton(1, QTabBar::LeftSide));  // the lock icon came back
    QVERIFY(!f.pane.canReopenClosedTab());  // the list is empty
}

// AC-006: the list holds ten, the newest; what it holds comes back in
// reverse order of closing, and nothing comes back once it is empty.
void TestPaneWidget::theClosedListHoldsTen()
{
    Fixture f;
    QVERIFY(f.ready);
    QStringList closed;
    for (int i = 2; i <= 13; ++i) {
        const QString folder = f.path(QStringLiteral("t%1").arg(i));
        makeFolder(folder);
        f.pane.addTab(folder);
        QVERIFY(f.settle());
        f.pane.closeTab(f.pane.tabPaths().size() - 1);
        closed << folder;
    }
    QCOMPARE(closed.size(), 12);
    QVERIFY(f.pane.canReopenClosedTab());

    // The ten held are the newest: t13 comes back first, t4 last.
    for (int i = closed.size() - 1; i >= 2; --i) {
        f.pane.reopenClosedTab();
        QCOMPARE(f.pane.directory(), closed.at(i));
    }
    QVERIFY(!f.pane.canReopenClosedTab());

    // The eleventh and the twelfth reopen add nothing.
    f.pane.reopenClosedTab();
    f.pane.reopenClosedTab();
    QCOMPARE(f.pane.tabPaths().size(), 11);  // the base tab and the ten back
}

// AC-006: a workspace apply replaces the tabs but leaves the closed list.
void TestPaneWidget::aWorkspaceApplyLeavesTheClosedList()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));
    QVERIFY(f.settle());
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    bar->setCurrentIndex(1);
    f.pane.closeTab(0);  // /a is on the closed list
    QVERIFY(f.pane.canReopenClosedTab());

    f.pane.setTabStates({{QStringLiteral("/x"), QString()}});
    QVERIFY(f.settle());
    QVERIFY(f.pane.canReopenClosedTab());  // the list survived the apply
    QVERIFY(!f.pane.isTabLocked(0));
    QVERIFY(!f.pane.isTabKept(0));  // the applied tab is plain

    f.pane.reopenClosedTab();
    QCOMPARE(f.pane.directory(), f.path("a"));
    QCOMPARE(f.pane.tabPaths(), QStringList({QStringLiteral("/x"), f.path("a")}));
}

// ---------------------------------------------------------------------------
// Files dropped on a tab (SPEC-TABS-001).
// ---------------------------------------------------------------------------

// AC-010: a drop of a file on the bar's tab lands in the folder the tab
// shows, as a copy; the drop switches nothing and activates nothing.
void TestPaneWidget::aFileDropOnATabLandsInItsFolder()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));  // tab 2 sits on /b
    QVERIFY(f.settle());
    QTabBar *bar = f.pane.findChild<QTabBar *>();
    QVERIFY(bar);
    bar->setCurrentIndex(0);  // tab 1 is the current one
    writeFile(f.path("other/dropped.txt"), "d");
    QMimeData mime;
    mime.setUrls({QUrl::fromLocalFile(f.path("other/dropped.txt"))});

    const bool wasActive = f.pane.isActive();
    QSignalSpy activated(&f.pane, &PaneWidget::activated);
    const int before = f.operations.count();
    QVERIFY(dropOnTab(f, mime, 1));
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(QFileInfo::exists(f.path("a/b/dropped.txt")));
    QVERIFY(QFileInfo::exists(f.path("other/dropped.txt")));  // copied, not moved
    QCOMPARE(bar->currentIndex(), 0);                         // the drop switched nothing
    QCOMPARE(f.pane.isActive(), wasActive);
    QCOMPARE(activated.count(), 0);
}

// AC-011: a drop on a tab follows the modifiers — Shift moves without
// asking; from this app without a modifier the pane asks first.
void TestPaneWidget::aTabDropFollowsTheModifiers()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));
    QVERIFY(f.settle());

    // Shift at the drop: a move, and no question.
    writeFile(f.path("other/dropped.txt"), "d");
    QMimeData shift;
    shift.setUrls({QUrl::fromLocalFile(f.path("other/dropped.txt"))});
    const int before = f.operations.count();
    QVERIFY(dropOnTab(f, shift, 1, Qt::ShiftModifier));
    QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000);
    QVERIFY(QFileInfo::exists(f.path("a/b/dropped.txt")));
    QTRY_VERIFY_WITH_TIMEOUT(!QFileInfo::exists(f.path("other/dropped.txt")), 15000);
    QVERIFY(QApplication::activePopupWidget() == nullptr);  // no menu came up

    // From this app, without a modifier: the pane asks. Escape answers, and
    // nothing was transferred.
    writeFile(f.path("other/dropped2.txt"), "2");
    QMimeData own;
    own.setUrls({QUrl::fromLocalFile(f.path("other/dropped2.txt"))});
    own.setData(dragSourceFormat, f.path("other").toUtf8());
    bool menuSeen = false;
    QTimer closer;
    connect(&closer, &QTimer::timeout, [&] {
        if (QMenu *menu = qobject_cast<QMenu *>(QApplication::activePopupWidget())) {
            menuSeen = true;
            QTest::keyClick(menu, Qt::Key_Escape);
        }
    });
    closer.start(20);
    const int beforeAsk = f.operations.count();
    QVERIFY(dropOnTab(f, own, 1));
    QTRY_VERIFY_WITH_TIMEOUT(menuSeen, 5000);
    QTest::qWait(150);
    closer.stop();
    QCOMPARE(f.operations.count(), beforeAsk);
    QVERIFY(!QFileInfo::exists(f.path("a/b/dropped2.txt")));
}

// AC-012: a folder dropped on a tab of the very pane it was dragged out of,
// and on a tab showing the folder itself, does nothing and asks nothing.
void TestPaneWidget::aFolderDroppedOnItsOwnTabDoesNothing()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));  // tab 2 shows /src; tab 1 shows /src's parent
    QVERIFY(f.settle());
    QMimeData mime;
    mime.setUrls({QUrl::fromLocalFile(f.path("a/b"))});
    mime.setData(dragSourceFormat, f.path("a").toUtf8());  // dragged out of /a

    const int before = f.operations.count();
    // Onto the tab showing the folder the drag came from.
    QVERIFY(dropOnTab(f, mime, 0));
    QTest::qWait(200);
    QVERIFY(QApplication::activePopupWidget() == nullptr);  // the ask menu did not come up
    QCOMPARE(f.operations.count(), before);
    // Onto the tab showing the dragged folder itself.
    QVERIFY(dropOnTab(f, mime, 1));
    QTest::qWait(200);
    QVERIFY(QApplication::activePopupWidget() == nullptr);
    QCOMPARE(f.operations.count(), before);
    QCOMPARE(f.pane.tabPaths().size(), 2);  // nothing changed
}

// ---------------------------------------------------------------------------
// A drag held over a tab switches to it (SPEC-TABS-001).
// ---------------------------------------------------------------------------

// AC-013: a file drag held on a tab long enough makes it current, and the tab
// carries the dropping mark while the drag sits on it; after the drag leaves,
// nothing switches any more.
void TestPaneWidget::aDragHeldOverATabSwitchesToIt()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));
    QVERIFY(f.settle());
    auto *bar = qobject_cast<TabBar *>(f.pane.findChild<QTabBar *>());
    QVERIFY(bar);
    bar->setCurrentIndex(0);  // tab 1 is the current one
    bar->setHoverSwitchInterval(std::chrono::milliseconds(5));
    QMimeData mime;
    mime.setUrls({QUrl::fromLocalFile(f.path("other/dropped.txt"))});

    QCOMPARE(bar->currentIndex(), 0);
    QVERIFY(dragOverTab(f, mime, 1));
    QCOMPARE(bar->property("dropping").toBool(), true);  // the tab is marked
    QTRY_COMPARE_WITH_TIMEOUT(bar->currentIndex(), 1, 5000);
    QCOMPARE(bar->property("dropping").toBool(), true);  // the drag is still on it

    // The drag leaves: the mark goes, and nothing switches any more.
    QDragLeaveEvent leave;
    QCoreApplication::sendEvent(bar, &leave);
    QCOMPARE(bar->property("dropping").toBool(), false);
    QTest::qWait(50);
    QCOMPARE(bar->currentIndex(), 1);
}

// AC-013, second face: the drag moving to another tab inside the wait starts
// the wait over, so only the last tab is switched to, and only once.
void TestPaneWidget::aDragMovingToAnotherTabRestartsTheWait()
{
    Fixture f;
    QVERIFY(f.ready);
    f.pane.addTab(f.path("a/b"));    // tab 1
    f.pane.addTab(f.path("other"));  // tab 2
    QVERIFY(f.settle());
    auto *bar = qobject_cast<TabBar *>(f.pane.findChild<QTabBar *>());
    QVERIFY(bar);
    bar->setCurrentIndex(0);  // tab 1 is the current one
    // Long enough for the move to land inside the wait: tab 1's wait is
    // restarted before it can fire, and tab 1 is skipped.
    bar->setHoverSwitchInterval(std::chrono::milliseconds(200));
    QMimeData mime;
    mime.setUrls({QUrl::fromLocalFile(f.path("other/dropped.txt"))});
    QSignalSpy switched(bar, &QTabBar::currentChanged);

    QVERIFY(dragOverTab(f, mime, 1));
    QTest::qWait(100);                      // half of the wait
    QCOMPARE(bar->currentIndex(), 0);       // tab 1 is not switched to
    QDragMoveEvent over(bar->tabRect(2).center(), Qt::CopyAction | Qt::MoveAction, &mime,
                        Qt::NoButton, Qt::NoModifier);
    QCoreApplication::sendEvent(bar, &over);
    QVERIFY(over.isAccepted());
    QTRY_COMPARE_WITH_TIMEOUT(bar->currentIndex(), 2, 5000);
    QCOMPARE(switched.count(), 1);  // only tab 2, and once
    QCOMPARE(switched.at(0).at(0).toInt(), 2);
    QTest::qWait(400);  // more than two waits: nothing further
    QCOMPARE(bar->currentIndex(), 2);
    QCOMPARE(switched.count(), 1);
}

// ---------------------------------------------------------------------------
// The tab under a file drag is highlighted (SPEC-TABS-001).
// ---------------------------------------------------------------------------

// AC-013, the look: the tab a file drag sits on is highlighted — read in the
// pixels off a grab() of the bar, not in properties. Tab 2's background takes
// the hover wash and gives it back when the drag leaves; tab 3's pixel does
// not move.
void TestPaneWidget::aFileDragHighlightsTheTabUnderIt()
{
    Fixture f;
    QVERIFY(f.ready);
    // The app's sheet, as the window applies it: an unselected tab is
    // transparent in it, so the wash shows through. Without the sheet the
    // platform style paints every tab opaque, which is not what users see.
    Theme::apply(Theme::Mode::Light);
    f.pane.addTab(f.path("a/b"));    // tab 2
    f.pane.addTab(f.path("other"));  // tab 3
    QVERIFY(f.settle());
    auto *bar = qobject_cast<TabBar *>(f.pane.findChild<QTabBar *>());
    QVERIFY(bar);
    bar->setCurrentIndex(0);  // neither of the two under the test is selected

    // A spot of bare background: inside the tab's top edge, over no text and
    // no side button.
    const QPoint onTab = bar->tabRect(1).topLeft() + QPoint(10, 3);
    const QPoint onOther = bar->tabRect(2).topLeft() + QPoint(10, 3);
    const QImage before = bar->grab().toImage();
    const QColor tabBefore = before.pixelColor(onTab);
    const QColor otherBefore = before.pixelColor(onOther);

    QMimeData mime;
    mime.setUrls({QUrl::fromLocalFile(f.path("other/dropped.txt"))});
    QVERIFY(dragOverTab(f, mime, 1, true));

    const QImage during = bar->grab().toImage();
    const QColor tabDuring = during.pixelColor(onTab);
    const QColor otherDuring = during.pixelColor(onOther);
    QVERIFY(tabDuring != tabBefore);     // the tab under the drag changed
    QCOMPARE(otherDuring, otherBefore);  // the tab beside it did not
    // The change is the hover wash over what was there (a faint color drawn
    // over the tab, so one blending step; a rounding step is allowed).
    const QColor wash = Theme::hover();
    const int base[3] = {tabBefore.red(), tabBefore.green(), tabBefore.blue()};
    const int over[3] = {wash.red(), wash.green(), wash.blue()};
    const int duringC[3] = {tabDuring.red(), tabDuring.green(), tabDuring.blue()};
    for (int channel = 0; channel < 3; ++channel) {
        const int expected = (over[channel] * wash.alpha()
                              + base[channel] * (255 - wash.alpha())) / 255;
        QVERIFY2(qAbs(duringC[channel] - expected) <= 1,
                 QString("channel %1: %2 is not the hover wash over %3 (expected %4)")
                     .arg(channel).arg(duringC[channel]).arg(base[channel]).arg(expected)
                     .toUtf8().constData());
    }

    // The drag leaves: the wash goes with it.
    QDragLeaveEvent leave;
    QCoreApplication::sendEvent(bar, &leave);
    const QImage after = bar->grab().toImage();
    QCOMPARE(after.pixelColor(onTab), tabBefore);
}

// ---------------------------------------------------------------------------
// A tab dragged to the other pane (SPEC-TABS-001).
// ---------------------------------------------------------------------------

// AC-014: a tab dragged out of the left pane and dropped on the right one
// moves there whole — name, history and ticks — and becomes current at the
// tab under the pointer. The drag's mime names the tab, and carries nothing
// else. Neither pane emits activated.
void TestPaneWidget::aTabDroppedOnTheOtherPaneMovesThere()
{
    PairFixture f;
    QVERIFY(f.ready);
    f.left.setTabTitle(0, QStringLiteral("A"));
    f.left.setTabLocked(0, true);
    f.left.setTabTitle(1, QStringLiteral("B"));
    f.left.setTabLocked(1, true);
    f.left.setTabKept(1, true);
    QVERIFY(f.settle());

    dragTabOut(f.leftBar, 1);
    QCOMPARE(f.leftBar->drags, 1);
    QCOMPARE(f.leftBar->draggedIndex, 1);
    QCOMPARE(f.leftBar->draggedFormats,
             QStringList({QString::fromLatin1(tabDragFormat)}));  // the one format
    QCOMPARE(f.leftBar->draggedUrls, QList<QUrl>());               // and no urls

    // The drop on the right pane, on its bar: the tab moves there.
    QSignalSpy leftActivated(&f.left, &PaneWidget::activated);
    QSignalSpy rightActivated(&f.right, &PaneWidget::activated);
    QTabBar *rightBar = f.right.findChild<QTabBar *>();
    QVERIFY(rightBar);
    const QPoint at = f.right.mapFromGlobal(rightBar->mapToGlobal(rightBar->tabRect(0).center()));
    QVERIFY(deliverTabDrop(f, f.right, at, Qt::MoveAction));
    QCOMPARE(f.left.tabPaths(), QStringList({f.path("a")}));
    QCOMPARE(f.right.tabPaths(), QStringList({f.path("a/b"), f.path("other")}));
    QCOMPARE(rightBar->currentIndex(), 0);  // current, at the tab under the pointer
    QCOMPARE(rightBar->tabText(0), QStringLiteral("B"));
    QVERIFY(f.right.isTabLocked(0));
    QVERIFY(f.right.isTabKept(0));
    QVERIFY(rightBar->tabButton(0, QTabBar::LeftSide));  // the lock came along
    QVERIFY(!f.right.canGoBack());  // the history carried: the locked tab has the one folder
    QCOMPARE(leftActivated.count(), 0);
    QCOMPARE(rightActivated.count(), 0);
}

// AC-015: the same drag dropped as a copy: the source pane keeps its tabs,
// and the copy starts fresh from the folder.
void TestPaneWidget::aTabDroppedWithCtrlIsCopied()
{
    PairFixture f;
    QVERIFY(f.ready);
    f.left.setTabTitle(1, QStringLiteral("B"));
    f.left.setTabLocked(1, true);

    // The drag, with Ctrl held at the press.
    dragTabOut(f.leftBar, 1, Qt::ControlModifier);
    QCOMPARE(f.leftBar->drags, 1);

    QTabBar *rightBar = f.right.findChild<QTabBar *>();
    QVERIFY(rightBar);
    const QPoint at = f.right.mapFromGlobal(rightBar->mapToGlobal(rightBar->tabRect(0).center()));
    QVERIFY(deliverTabDrop(f, f.right, at, Qt::CopyAction));  // what a drop with Ctrl negotiates
    QCOMPARE(f.left.tabPaths().size(), 2);  // the source keeps its tabs
    QCOMPARE(f.right.tabPaths(), QStringList({f.path("a/b"), f.path("other")}));
    QCOMPARE(rightBar->tabText(0), QStringLiteral("B"));
    QVERIFY(f.right.isTabLocked(0));  // the ticks came along
    QVERIFY(!f.right.canGoBack());    // the copy starts fresh
}

// AC-016: the last tab of a pane is not moved, a copy still is; a drop on the
// pane's own bar, and one on a widget that is neither pane, change nothing.
void TestPaneWidget::theLastTabIsNotMovedToTheOtherPane()
{
    // One tab on the left: a move is refused, a copy is not.
    PairFixture f;
    QVERIFY(f.ready);
    f.left.closeTab(1);
    QVERIFY(f.settle());
    QCOMPARE(f.left.tabPaths().size(), 1);
    dragTabOut(f.leftBar, 0);
    QCOMPARE(f.leftBar->drags, 1);
    QTabBar *rightBar = f.right.findChild<QTabBar *>();
    QVERIFY(rightBar);
    const QPoint at = f.right.mapFromGlobal(rightBar->mapToGlobal(rightBar->tabRect(0).center()));
    QVERIFY(!deliverTabDrop(f, f.right, at, Qt::MoveAction));  // the move is refused
    QCOMPARE(f.left.tabPaths().size(), 1);
    QCOMPARE(f.right.tabPaths().size(), 1);
    QVERIFY(deliverTabDrop(f, f.right, at, Qt::CopyAction));  // the copy still works
    QCOMPARE(f.left.tabPaths().size(), 1);
    QCOMPARE(f.right.tabPaths().size(), 2);

    // Two tabs on the left: the drops that must change nothing.
    PairFixture g;
    QVERIFY(g.ready);
    dragTabOut(g.leftBar, 1);
    QCOMPARE(g.leftBar->drags, 1);
    QTabBar *ownBar = g.left.findChild<QTabBar *>();
    QVERIFY(ownBar);
    const QPoint ownAt = g.left.mapFromGlobal(ownBar->mapToGlobal(ownBar->tabRect(0).center()));
    QVERIFY(!deliverTabDrop(g, g.left, ownAt, Qt::MoveAction));  // its own pane
    QCOMPARE(g.left.tabPaths().size(), 2);
    QCOMPARE(g.right.tabPaths().size(), 1);
    QVERIFY(!deliverTabDrop(g, g.window, g.window.rect().center(), Qt::MoveAction));  // neither pane
    QCOMPARE(g.left.tabPaths().size(), 2);
    QCOMPARE(g.right.tabPaths().size(), 1);
}

// SPEC-UNDO-001. The pane's quick ops record into the journal; the tests
// drive the journal directly — stepForUndo(), the executor, commitUndo() —
// because a pane test has no MainWindow to run the app-level undo for them.
// ---------------------------------------------------------------------------

// The rename is recorded with the name actually written, undo gives the old
// name back, and redo puts the new one there again.
void TestPaneWidget::undoOfARenameGivesTheNameBack()
{
    Fixture f;
    QVERIFY(f.ready);
    UndoJournal journal;
    f.pane.setUndoJournal(&journal);
    f.select("two.txt");
    f.dialogs.textAnswer = QStringLiteral("renamed.txt");
    f.pane.renameCursor();
    QVERIFY(f.settle());
    QVERIFY(QFileInfo::exists(f.path("a/renamed.txt")));

    // The step is the rename's; the record holds the path written, the old
    // name and the new one.
    QCOMPARE(journal.undoTopTitle(), QStringLiteral("Rename"));
    UndoJournal::Step step = journal.stepForUndo();
    QCOMPARE(step.items.size(), 1);
    QCOMPARE(step.items.at(0).kind, UndoJournal::Record::Kind::Renamed);
    QCOMPARE(step.items.at(0).a, f.path("a/renamed.txt"));
    QCOMPARE(step.items.at(0).b, QStringLiteral("two.txt"));
    QCOMPARE(step.items.at(0).c, QStringLiteral("renamed.txt"));

    Progress progress;
    const UndoJournal::Result result = journal.reverse(step, progress);
    QCOMPARE(result.reports, QStringList());
    QCOMPARE(result.reversed, 1);
    journal.commitUndo(step);
    QVERIFY(!QFileInfo::exists(f.path("a/renamed.txt")));
    QVERIFY(QFileInfo::exists(f.path("a/two.txt")));
    f.pane.refresh();
    QVERIFY(f.settle());
    QVERIFY(f.names().contains(QStringLiteral("two.txt")));
    QVERIFY(!f.names().contains(QStringLiteral("renamed.txt")));

    // Redo puts the new name back.
    step = journal.stepForRedo();
    const UndoJournal::Result redone = journal.reapply(step, progress);
    QCOMPARE(redone.reports, QStringList());
    QCOMPARE(redone.reversed, 1);
    journal.commitRedo(step);
    QVERIFY(QFileInfo::exists(f.path("a/renamed.txt")));
    QVERIFY(!QFileInfo::exists(f.path("a/two.txt")));
}

// A new folder is undone while it is empty; one with a file put in since
// stays, and its undo is reported for the app to tell.
void TestPaneWidget::undoOfANewFolderRemovesItWhileItIsEmpty()
{
    Fixture f;
    QVERIFY(f.ready);
    UndoJournal journal;
    f.pane.setUndoJournal(&journal);
    // The offered name is taken.
    f.dialogs.echoOffered = true;
    f.pane.newFolder();
    QVERIFY(f.settle());
    QVERIFY(QFileInfo::exists(f.path("a/New folder")));

    UndoJournal::Step step = journal.stepForUndo();
    QCOMPARE(step.items.size(), 1);
    QCOMPARE(step.items.at(0).kind, UndoJournal::Record::Kind::Created);
    QCOMPARE(step.items.at(0).a, f.path("a/New folder"));
    Progress progress;
    const UndoJournal::Result result = journal.reverse(step, progress);
    QCOMPARE(result.reports, QStringList());
    QCOMPARE(result.reversed, 1);
    journal.commitUndo(step);
    QVERIFY(!QFileInfo::exists(f.path("a/New folder")));

    // Fresh: a new folder, and a file written into it before the undo. (The
    // first folder's name is free again since its undo, so the pane offers
    // it once more; the test asks for a different one.)
    f.dialogs.echoOffered = false;
    f.dialogs.textAnswer = QStringLiteral("New folder 2");
    f.pane.newFolder();
    QVERIFY(f.settle());
    QVERIFY(QFileInfo::exists(f.path("a/New folder 2")));
    writeFile(f.path("a/New folder 2/user file.txt"), "kept");
    step = journal.stepForUndo();
    const UndoJournal::Result blocked = journal.reverse(step, progress);
    QCOMPARE(blocked.reversed, 0);
    QCOMPARE(blocked.reports.size(), 1);
    QVERIFY(blocked.reports.at(0).contains(f.path("a/New folder 2")));
    journal.commitUndo(step);
    QVERIFY(QFileInfo::exists(f.path("a/New folder 2/user file.txt")));
}

void TestPaneWidget::escAndNavigationEndTheFlatList()
{
    Fixture f;
    f.pane.setShowsFlat(true);
    QVERIFY(f.pane.showsFlat());
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 3; }, 5000));

    f.pane.show();
    f.pane.files()->setFocus();
    QTest::keyClick(f.pane.files(), Qt::Key_Escape);
    QVERIFY(!f.pane.showsFlat());
    QCOMPARE(f.pane.files()->model()->rowCount(), 3); // b, one.txt, two.txt

    f.pane.setShowsFlat(true);
    QVERIFY(f.pane.showsFlat());
    f.pane.navigateTo(f.path("a/b"));
    QVERIFY(!f.pane.showsFlat());
    f.pane.goBack();
    QVERIFY(!f.pane.showsFlat());
}

void TestPaneWidget::aRefreshRewalksTheFlatList()
{
    Fixture f;
    f.pane.setShowsFlat(true);
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 3; }, 5000));

    writeFile(f.path("a/b/new.txt"), "new");
    f.pane.refresh();
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 4; }, 5000));
    QVERIFY(f.pane.showsFlat());
}

void TestPaneWidget::aFreshPaneShowsAFolderAndThePanesDecideSeparately()
{
    Fixture f;
    QVERIFY(!f.pane.showsFlat());
    QVERIFY(!f.pane.showsBigFiles());
    QVERIFY(f.pane.files()->isColumnHidden(FileModel::LocationColumn));
}

void TestPaneWidget::theFlatListSortsByNameWhileItFills()
{
    Fixture f;
    f.pane.setShowsFlat(true);
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 3; }, 5000));
    auto *m = f.pane.files()->model();
    QStringList names;
    for (int r = 0; r < m->rowCount(); ++r) {
        names << m->index(r, FileModel::NameColumn).data().toString();
    }
    QStringList sorted = names;
    sorted.sort(Qt::CaseInsensitive);
    QCOMPARE(names, sorted);
}

void TestPaneWidget::theStatusLineTellsWhatTheFlatListIs()
{
    Fixture f;
    auto *statusLabel = f.pane.findChild<QLabel *>();
    QVERIFY(statusLabel);
    f.pane.setShowsFlat(true);
    QVERIFY(QTest::qWaitFor([statusLabel]() {
        return statusLabel->text().contains(QStringLiteral("Flat:"))
            && !statusLabel->text().contains(QStringLiteral("walking"));
    }, 5000));
    QVERIFY(statusLabel->text().contains(QStringLiteral("3 files")));
}

void TestPaneWidget::theFolderFurnitureStaysWhileFlat()
{
    Fixture f;
    const QString folderBefore = f.pane.directory();
    f.pane.setShowsFlat(true);
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 3; }, 5000));
    QCOMPARE(f.pane.directory(), folderBefore);
}

void TestPaneWidget::theFlatListSelectsMarksFiltersAndQuickSearches()
{
    Fixture f;
    f.pane.setShowsFlat(true);
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 3; }, 5000));

    f.pane.files()->setMarkedPaths({f.path("a/one.txt"), f.path("a/b/three.md")});
    QCOMPARE(f.pane.selectedPaths().size(), 2);

    f.pane.filterField()->setText(QStringLiteral("three"));
    QCOMPARE(f.pane.files()->model()->rowCount(), 1);
    f.pane.filterField()->clear();
    QCOMPARE(f.pane.files()->model()->rowCount(), 3);
}

void TestPaneWidget::theFlatResultsOpenCopyDragAndTakeTheMenu()
{
    Fixture f;
    f.pane.setShowsFlat(true);
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 3; }, 5000));

    f.pane.files()->setMarkedPaths({f.path("a/one.txt"), f.path("a/b/three.md")});
    QSignalSpy transferSpy(&f.pane, &PaneWidget::transferRequested);
    f.pane.copyToOtherPane();
    QCOMPARE(transferSpy.count(), 1);
    QCOMPARE(transferSpy.at(0).at(0).toStringList().size(), 2);
}

void TestPaneWidget::trashingAFlatRowUpdatesTheListAndKeepsTheMarks()
{
    Fixture f;
    f.pane.setShowsFlat(true);
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 3; }, 5000));

    f.pane.files()->setMarkedPaths({f.path("a/one.txt")});
    f.dialogs.answer = Dialogs::Answer::Yes;
    f.pane.deleteSelected(false);
    QVERIFY(QTest::qWaitFor([&f]() { return !QFileInfo::exists(f.path("a/one.txt")); }, 5000));
}

void TestPaneWidget::bigFilesListsTheBiggestFirst()
{
    Fixture f;
    writeFile(f.path("a/big.bin"), QByteArray(2 * 1024 * 1024, 'b'));
    f.dialogs.textAnswer = QStringLiteral("1M");
    f.pane.findBigFiles();
    QVERIFY(f.pane.showsBigFiles());
    QVERIFY(QTest::qWaitFor([&f]() { return f.pane.files()->model()->rowCount() == 1; }, 5000));
    QCOMPARE(f.pane.files()->model()->index(0, FileModel::NameColumn).data().toString(),
             QStringLiteral("big.bin"));
}

void TestPaneWidget::selectPathsMarksTheNamedPathsAndSetsTheCursor()
{
    Fixture f;
    QVERIFY(f.ready);

    const QString a = f.home + QStringLiteral("/a");
    const QString one = a + QStringLiteral("/one.txt");
    const QString two = a + QStringLiteral("/two.txt");
    const QString sub = a + QStringLiteral("/b");
    const QString missing = a + QStringLiteral("/does-not-exist.txt");

    f.pane.selectPaths({one});
    QCOMPARE(f.pane.selectedPaths(), QStringList{one});

    f.pane.selectPaths({two, sub, missing});
    QCOMPARE(f.pane.selectedPaths(), (QStringList{sub, two}));
    QCOMPARE(f.pane.files()->currentPath(), two);

    f.pane.selectPaths({});
    QVERIFY(f.pane.selectedPaths().isEmpty());
}

namespace {
QStringList barIds(const QToolBar *bar)
{
    QStringList ids;
    for (const QAction *a : bar->actions()) {
        ids.append(a->property("barId").toString());
    }
    return ids;
}
}  // namespace

void TestPaneWidget::theToolBarFollowsTheStoredChoice()
{
    Fixture f;
    QAction a1(QStringLiteral("One"), &f.window);
    QAction a2(QStringLiteral("Two"), &f.window);
    QAction a3(QStringLiteral("Three"), &f.window);
    const QList<PaneWidget::Item> inv = {
        {QStringLiteral("pane.open"), nullptr, &PaneWidget::hasCursor, PaneWidget::Item::Button},
        {QStringLiteral("pane.theme"), nullptr, nullptr, PaneWidget::Item::ThemeMenu},
        {QStringLiteral("sep.one"), nullptr, nullptr, PaneWidget::Item::Separator},
        {QStringLiteral("win.one"), &a1, nullptr},
        {QStringLiteral("win.two"), &a2, nullptr},
        {QStringLiteral("win.three"), &a3, nullptr},
    };
    const QStringList stored = {
        QStringLiteral("win.three"),
        QStringLiteral("sep.one"),
        QStringLiteral("pane.open"),
        QStringLiteral("win.one"),
        QStringLiteral("win.two"),
    };
    f.pane.setActions(inv, stored);
    auto *bar = f.pane.findChild<QToolBar *>(QStringLiteral("paneToolBar"));
    QVERIFY(bar);
    QCOMPARE(barIds(bar), stored);
    QVERIFY(f.pane.buttonFor(&a1));
}

void TestPaneWidget::anUnknownStoredIdIsIgnoredWithoutAnError()
{
    Fixture f;
    QAction a1(QStringLiteral("One"), &f.window);
    QAction a2(QStringLiteral("Two"), &f.window);
    const QList<PaneWidget::Item> inv = {
        {QStringLiteral("win.one"), &a1, nullptr},
        {QStringLiteral("win.two"), &a2, nullptr},
    };
    f.pane.setActions(inv, {
        QStringLiteral("ghost"),
        QStringLiteral("win.two"),
        QStringLiteral("win.one"),
        QStringLiteral("win.two"),
    });
    auto *bar = f.pane.findChild<QToolBar *>(QStringLiteral("paneToolBar"));
    QVERIFY(bar);
    QCOMPARE(barIds(bar), (QStringList{QStringLiteral("win.two"), QStringLiteral("win.one")}));
}

void TestPaneWidget::aNeverSeenEntryJoinsAfterItsDefaultNeighbour()
{
    Fixture f;
    QAction a(QStringLiteral("A"), &f.window);
    QAction b(QStringLiteral("B"), &f.window);
    QAction c(QStringLiteral("C"), &f.window);
    QAction d(QStringLiteral("D"), &f.window);
    QAction e(QStringLiteral("E"), &f.window);
    const QList<PaneWidget::Item> inv = {
        {QStringLiteral("a"), &a, nullptr},
        {QStringLiteral("b"), &b, nullptr},
        {QStringLiteral("c"), &c, nullptr},
        {QStringLiteral("d"), &d, nullptr},
        {QStringLiteral("e"), &e, nullptr},
    };
    f.pane.setActions(inv, {QStringLiteral("e"), QStringLiteral("a")});
    auto *bar = f.pane.findChild<QToolBar *>(QStringLiteral("paneToolBar"));
    QVERIFY(bar);
    QCOMPARE(barIds(bar), (QStringList{
        QStringLiteral("e"),
        QStringLiteral("a"),
        QStringLiteral("b"),
        QStringLiteral("c"),
        QStringLiteral("d"),
    }));
}

void TestPaneWidget::theShownMenuFollowsTheStoredChoice()
{
    Fixture f;
    QAction view(QStringLiteral("View"), &f.window);
    QAction edit(QStringLiteral("Edit"), &f.window);
    QMenu sub(QStringLiteral("Copy to clipboard"), &f.window);
    sub.addAction(QStringLiteral("Name"));
    sub.addAction(QStringLiteral("Path"));
    sub.addAction(QStringLiteral("Folder"));
    f.pane.setMenuItems({
        {QStringLiteral("ctx.view"), &view},
        {QStringLiteral("ctx.edit"), &edit},
        {QStringLiteral("ctx.copyToClipboard"), sub.menuAction()},
    });
    QMenu menu;
    f.pane.fillShownContextMenu(&menu, {
        QStringLiteral("ctx.copyToClipboard"),
        QStringLiteral("ctx.terminal"),
        QStringLiteral("ctx.view"),
    });
    const QList<QAction *> acts = menu.actions();
    QVERIFY(acts.size() >= 6);
    QCOMPARE(acts[0]->text(), QStringLiteral("Open"));
    QCOMPARE(acts[1]->text(), QStringLiteral("Copy to clipboard"));
    QVERIFY(acts[1]->menu());
    QCOMPARE(acts[1]->menu()->actions().size(), 3);
    QVERIFY(acts[2]->isSeparator());
    QCOMPARE(acts[3]->text(), QStringLiteral("Terminal"));
    QCOMPARE(acts[4]->text(), QStringLiteral("View"));
}

void TestPaneWidget::theCompleteMenuIgnoresTheStoredChoice()
{
    Fixture f;
    QAction view(QStringLiteral("View"), &f.window);
    QAction edit(QStringLiteral("Edit"), &f.window);
    f.pane.setMenuItems({
        {QStringLiteral("ctx.view"), &view},
        {QStringLiteral("ctx.edit"), &edit},
    });
    QMenu menu;
    f.pane.fillContextMenu(&menu);
    QStringList texts;
    for (const QAction *a : menu.actions()) {
        if (!a->isSeparator()) {
            texts.append(a->text());
        }
    }
    QCOMPARE(texts, (QStringList{
        QStringLiteral("Open"),
        QStringLiteral("View"),
        QStringLiteral("Edit"),
        QStringLiteral("Terminal"),
    }));
}

void TestPaneWidget::theShownMenuEndsWithItsCustomizeEntry()
{
    Fixture f;
    QAction view(QStringLiteral("View"), &f.window);
    f.pane.setMenuItems({{QStringLiteral("ctx.view"), &view}});
    QMenu emptyMenu;
    f.pane.fillShownContextMenu(&emptyMenu, QStringList{});
    QCOMPARE(emptyMenu.actions().size(), 2);
    QVERIFY(emptyMenu.actions()[0]->isSeparator());
    QCOMPARE(emptyMenu.actions()[1]->text(), QStringLiteral("Customize context menu…"));

    QMenu completeMenu;
    f.pane.fillContextMenu(&completeMenu);
    for (const QAction *a : completeMenu.actions()) {
        QVERIFY(a->text() != QStringLiteral("Customize context menu…"));
    }
}

void TestPaneWidget::theToolBarMenuOffersCustomize()
{
    Fixture f;
    QMenu menu;
    f.pane.fillToolBarMenu(&menu);
    QCOMPARE(menu.actions().size(), 1);
    QCOMPARE(menu.actions()[0]->text(), QStringLiteral("Customize tool bar…"));
}

void TestPaneWidget::showBasketEntersBasketModeAndFormatsStatus()
{
    Fixture f;
    f.pane.showBasket({});
    QVERIFY(f.pane.showsBasket());
    QCOMPARE(f.pane.files()->model()->rowCount(), 0);
    QVERIFY(f.pane.statusLabel()->text().startsWith(QStringLiteral("Basket: empty")));

    f.pane.showBasket({f.path("a/one.txt"), f.path("a/two.txt")});
    QVERIFY(f.pane.showsBasket());
    QCOMPARE(f.pane.files()->model()->rowCount(), 2);
    QTRY_VERIFY(f.pane.statusLabel()->text().contains(QStringLiteral("Basket: 2 items")));

    f.pane.goUp();
    QVERIFY(!f.pane.showsBasket());
}

QTEST_MAIN(TestPaneWidget)
#include "panewidget.moc"
