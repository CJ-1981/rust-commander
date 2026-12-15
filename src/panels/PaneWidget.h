#pragma once

#include "ops/Archives.h"

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QWidget>

#include <optional>

class QAction;
class Dialogs;
class FileClipboard;
class ClipboardHistory;
class QDragEnterEvent;
class QDropEvent;
class FileModel;
class FlatModel;
#ifdef Q_OS_MACOS
class SpotlightSearch;
#endif
class FileProxyModel;
class ThumbnailProvider;
class QFileSystemModel;
class QMenu;
class QSortFilterProxyModel;
class QSplitter;
class QTreeView;
class FileView;
enum class Look;
class QFileSystemWatcher;
class QHBoxLayout;
class QLabel;
class QLineEdit;
class QMimeData;
class QModelIndex;
class OperationRunner;
class PathBar;
class TabBar;
class QToolBar;
class QToolButton;
class QTimer;
class UndoJournal;

// One side of the window: a row of folder tabs, the path, a row of icon
// buttons for what can be done without function keys, the file table and a
// status line.
class PaneWidget : public QWidget {
    Q_OBJECT
    Q_PROPERTY(bool active READ isActive WRITE setActive)

public:
    // `tabs`: the bar the pane is to use; a pane makes its own when none is
    // given. Tests give one, to record what a drag-out would drag.
    PaneWidget(Dialogs &dialogs, OperationRunner &runner, QWidget *parent = nullptr,
               QMenu *themeMenu = nullptr, TabBar *tabs = nullptr);

    // The folder shown in the current tab.
    QString directory() const;
    // Paths of the selected items, top to bottom.
    QStringList selectedPaths() const;
    // The item under the cursor; if there is none, the first selected one.
    QString cursorPath() const;
    bool isActive() const { return m_active; }
    // The folders of the tabs, for the next start.
    QStringList tabPaths() const;
    // The folder and the name of a tab, as a workspace stores them.
    struct TabState {
        QString path;   // the folder the tab shows
        QString title;  // the name the user gave the tab; empty: the folder's name
    };
    // The folder and the name of every tab, left to right.
    QVector<TabState> tabStates() const;
    // The two ticks of one tab, as the restart stores them.
    struct TabFlags {
        bool locked = false;
        bool kept = false;
        bool operator==(const TabFlags &other) const = default;
    };
    // Which tabs are locked or kept, in bar order; and the setting of them,
    // index for index, as the restart read them.
    QVector<TabFlags> tabFlags() const;
    void setTabFlags(const QVector<TabFlags> &flags);
    bool canGoBack() const;
    bool canGoForward() const;
    bool hasSelection() const { return !selectedPaths().isEmpty(); }
    bool hasCursor() const { return !cursorPath().isEmpty(); }
    // There is something to copy, move or delete: a mark, or the cursor row.
    bool hasWork() const { return hasSelection() || hasCursor(); }
    bool showsHidden() const;
    FileView *files() const { return m_view; }
    QLineEdit *filterField() const { return m_filter; }
    QLabel *statusLabel() const { return m_status; }

    enum class KeyedSurface { NewTab, CloseTab, Filter };
    void followKey(QAction *action, KeyedSurface which);
    // The maker of this pane's thumbnails. The `--tiles` render waits on it
    // before it grabs the window.
    ThumbnailProvider *thumbnailsProvider() const { return m_thumbnailsProvider; }

    // What tells whether this pane has something for a button to do.
    using Ready = bool (PaneWidget::*)() const;

    // A button, theme menu, or separator in a default inventory.
    struct Item {
        QString id;                     // stable, untranslated, never shown
        QAction *action = nullptr;      // null for ThemeMenu and Separator
        Ready ready = nullptr;          // whether the button can be used; for one with a check mark, whether it is on
        enum Kind { Button, ThemeMenu, Separator } kind = Button;
    };
    // Shows the resolved toolbar items in this pane's row.
    void setActions(const QList<Item> &defaults);
    void setActions(const QList<Item> &defaults, const QStringList &stored);
    // The window's items for the context menu (between pane's Open and sep+Terminal).
    void setMenuItems(const QList<Item> &defaults);
    // Fills `menu` with the complete default context menu (all entries in default order).
    // @MX:NOTE: [SPEC-BARS-001] Complete filler used by SPEC-PALETTE-001; must not be filtered or include customize chrome.
    void fillContextMenu(QMenu *menu);
    // Fills `menu` with the resolved context menu plus pinned separator and "Customize context menu…".
    void fillShownContextMenu(QMenu *menu);
    void fillShownContextMenu(QMenu *menu, const QStringList &stored);
    // Fills `menu` with "Customize tool bar…".
    void fillToolBarMenu(QMenu *menu);
    // Resolves a stored id list against `defaults`.
    static QVector<QString> resolveOrder(const QVector<QString> &defaults,
                                         const QStringList &stored);
    // Fills `menu` with what the tab at `index` can do: New tab, Rename…,
    // Lock tab, Keep tab open, Reopen closed tab, Close tab, Close other
    // tabs, ticked and enabled as the tab and the pane allow.
    void fillTabMenu(QMenu *menu, int index);
    // The button in this pane's row for one of the window's actions; null when there is none.
    QToolButton *buttonFor(const QAction *action) const;
    // The next tab round, the one before; closing the last one does nothing.
    void nextTab();
    void previousTab();
    void closeCurrentTab();
    bool showsFolderSizes() const { return m_folderSizes; }
    bool showsFolderTree() const { return m_folderTree; }
    // The thumbnails switch: one per pane, for the session only, off when
    // the pane starts. Nothing of it is stored.
    bool showsThumbnails() const { return m_thumbnails; }
    // Shows or hides the tree of folders beside the list.
    void toggleFolderTree();
    // The theme menu under a button of the tool bar.
    void addThemeButton(const QString &id = QStringLiteral("pane.theme"));
    void setShowsFolderTree(bool show);
    // The tree outlines the folder shown.
    void syncTree(const QString &folder);
    // Sets, remembers (Settings) and starts the computing of folder sizes.
    void setShowsFolderSizes(bool show);
    // Switches the mini previews of the detailed list on and off; off, the
    // pane is exactly as it was before them — the tile view included, which
    // comes back to the detailed list when the switch goes off.
    void setShowsThumbnails(bool show);
    void toggleThumbnails();
    // The tile view of the pane, which Ctrl+1 swaps in while the thumbnails
    // switch is on. Per session, like the previews; nothing of it is stored.
    bool showsTiles() const { return m_tiles; }
    void setShowsTiles(bool show);
    Look look() const;
    void setLook(Look look);
    void toggleTiles();
    // Marks the pane as the one the shortcuts act on.
    void setActive(bool active);
    // Moves the keyboard focus to the file table.
    void setFocusToFiles();

    // Tabs
    void addTab(const QString &path = {});
    void closeTab(int index);
    // A tab at `index`, made current: the one road of addTab, of the lock
    // branch in showFolder and of reopening a closed tab.
    void insertTab(int index, const QString &path, const QString &title = {},
                   const QString &select = {});
    // Replaces the whole tab set in one step: the bar is rebuilt, the new
    // first tab is shown, and the folder is loaded once in all.
    void setTabStates(const QVector<TabState> &tabs);
    void setTabTitle(int index, const QString &title);
    // A locked tab stays on the folder it shows; locking cuts its history
    // down to that folder, and unlocking records moves again from there.
    void setTabLocked(int index, bool locked);
    // A kept tab has no "×" and is refused by closeTab.
    void setTabKept(int index, bool kept);
    bool isTabLocked(int index) const;
    bool isTabKept(int index) const;
    // Closes every other tab; the current one stays current, and a kept one
    // refuses by itself.
    void closeOtherTabs();
    // The last tab this pane closed comes back, right after the current one,
    // with its folder, name and ticks; it becomes current. The list is in
    // memory only and holds ten.
    void reopenClosedTab();
    bool canReopenClosedTab() const;

    // A tab handed over between panes: what the other pane needs to make the
    // same tab on its side.
    struct HandedTab {
        QString path;
        QString title;
        QStringList history;
        int position = 0;
        bool locked = false;
        bool kept = false;
    };
    // For a drop of one of this pane's tabs on the pane next door: hands over
    // the tab whose side button is `button` — whole, and gone from here, for
    // a move; a fresh copy of it for a copy. The last tab of a pane is not
    // moved. Nothing comes back when no tab carries the button, or when the
    // move is refused.
    std::optional<HandedTab> handOverTab(QWidget *button, Qt::DropAction action);
    // Puts a tab handed over by the pane next door in here, at `index`, and
    // makes it current.
    void receiveTab(int index, const HandedTab &tab);

    // Going places
    // A folder; a file is selected in its folder.
    void navigateTo(const QString &path);
    void goBack();
    void goForward();
    void goUp();
    void goHome();
    void refresh();
    bool showsFlat() const { return m_flatKind == FlatKind::AllFiles; }
    bool showsBigFiles() const { return m_flatKind == FlatKind::BigFiles; }
    bool showsBasket() const { return m_flatKind == FlatKind::Basket; }
    void setShowsFlat(bool on);
    void setShowsFlatSelected();
    void findBigFiles();
    void setShowsBigFiles(bool on);
    void showBasket(const QStringList &paths);
#ifdef Q_OS_MACOS
    bool showsSpotlight() const { return m_flatKind == FlatKind::Spotlight; }
    bool showsRecents() const { return m_flatKind == FlatKind::Recents; }
    void showSpotlightSearch(const QString &query);
    void showRecents();
#endif

    // Doing things, on the selection and the cursor of this pane
    void openCursor();
    void openTerminalHere();
    void newFolder();
    void newFile();
    void renameCursor();
    // For good with `permanently`, to the Trash otherwise; after asking.
    void deleteSelected(bool permanently);
    void selectAll();
    // @MX:ANCHOR: [SPEC-DIRCMP-001]
    // @MX:REASON: the one seam by which code marks a pane; the compare window, and later SYNC-001, go through it rather than touching the selection model.
    void selectPaths(const QStringList &paths);
    void toggleHidden();
    void toggleFolderSizes();
    void showFilter();
    // The path bar as a field, with the whole path selected.
    void typePath();
    // What Copy and Cut put aside for Paste; shared by the panes of a
    // window. Without one, Copy, Cut and Paste do nothing.
    void setFileClipboard(FileClipboard *clipboard);
    // The window's clipboard, or none.
    FileClipboard *fileClipboard() const { return m_clipboard; }
    // The app's clipboard history; without one, text copies are not recorded.
    void setClipboardHistory(ClipboardHistory *history);
    // The app's undo history: the quick ops that can be undone record into
    // it. Without one, they work as before and record nothing.
    void setUndoJournal(UndoJournal *journal);
    // Puts what is marked (or the row under the cursor) on the clipboard,
    // to be copied or to be moved by a paste.
    void copySelected();
    void cutSelected();
    // The paths of what is marked (or the row under the cursor) as text on
    // the system clipboard, one to a line.
    void copyPaths();
    // The names of the same rows as text.
    void copyNames();
    // The folder shown in the current tab as text, whether or not a row is
    // marked or under the cursor.
    void copyDirectoryPath();
    // Brings what the clipboard holds into this pane: a copy is copied, a
    // cut is moved.
    void paste();
    // Where a paste would land: the folder under the cursor when it is the
    // only item selected, otherwise the folder shown.
    QString pasteTarget() const;
    // Whether Paste has something to bring.
    bool canPaste() const;
    void copyTo(const QString &targetFolder, const QStringList &paths = QStringList());
    void moveTo(const QString &targetFolder, const QStringList &paths = QStringList());
    void compressSelected(Archives::Format format);
    void extractSelected(Archives::ExtractMode mode, const QString &targetFolder = {});
    // To the other pane, which decides where that is.
    void copyToOtherPane();
    void moveToOtherPane();

signals:
    // The user worked in this pane.
    void activated(PaneWidget *pane);
    void transferRequested(const QStringList &paths, bool move);
    void viewRequested(const QString &path);
    void editRequested(const QString &path);
    // The folder, the selection or the tabs changed.
    void stateChanged();
    void toolBarMenuRequested(const QPoint &globalPos);
    void customizeToolBarRequested();
    void customizeContextMenuRequested();
    void basketRefreshRequested();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    // A drop site for one thing only: a tab dragged in from the pane next
    // door. Everything else is refused, and nothing changes.
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    struct Tab {
        QString path;         // the folder shown
        QString title;        // when the user gave the tab a name
        QStringList history;  // where the tab has been, for Back and Forward
        int position = -1;
        bool locked = false;  // pinned to the folder it shows
        bool kept = false;    // refuses to close
    };

    // What was selected in a folder, to find it again on the way back.
    struct Selection {
        QString cursor;
        QStringList selected;
    };

    // A button in the row: the action it shows, and the window's action it
    // goes through to (null for one of the pane's own).
    struct Placed {
        QAction *action;
        QAction *window;
        Ready ready;
    };

    // What a tab closed by the user carried, for "Reopen closed tab"; in
    // memory only, newest last, at most ten.
    struct ClosedTab {
        QString path;
        QString title;
        bool locked = false;
        bool kept = false;
    };

    void buildUi();
    // Puts `action` in the row of buttons.
    void addButton(QAction *action, QAction *window, Ready ready, const QString &id = {});
    void applyToolBar(const QList<Item> &defaults, const QVector<QString> &order);
    QList<Item> fullMenuItems() const;
    // This pane's version of one of the window's actions, for the row.
    QAction *ownAction(QAction *action);
    // Lets every button in the row say whether this pane has something for it to do.
    void updateActions();
    Tab &tab();
    const Tab &tab() const;
    QString tabTitle(int index) const;
    // Shows the current tab's folder: path bar, listing and the folder watched for changes.
    void loadTab();
    // Shows `folder` in the current tab, adding it to the tab's history.
    void showFolder(const QString &folder);
    // Selects what was asked for, or what was selected in this folder before.
    void restoreSelection(const QString &folder);
    void rememberSelection(bool keepMarks = true);
    // The name to offer for something new: `base`, or "base 2", "base 3", ...
    QString unusedName(const QString &base) const;
    void renameTab(int index);
    void showTabMenu(int index, const QPoint &globalPos);
    QToolButton *closeButton();
    // The lock of a locked tab (left side) and the pin of a kept one (where
    // the "×" stands); the close button stays as it is.
    QToolButton *lockButton();
    QToolButton *pinButton();
    // The list and bar entries of a tab ready to show: its position in the
    // list, the bar tab with its tooltip and buttons. No signal and no load:
    // the caller decides when the folder is loaded and who speaks.
    void createTab(int index, const Tab &created);
public:
    void dropped(const QList<QUrl> &urls, const QString &targetFolder, Qt::DropAction action,
                 bool ask);

private:
    // The tail both drops share, the file list's and the tab's: the ask menu
    // when no modifier chose, then the move or the copy.
    void startTransfer(const QStringList &paths, const QString &targetFolder,
                       Qt::DropAction action, bool ask);
    // Files were dropped on the tab at `index`: a transfer into the folder
    // the tab shows, by the rule of a drop on the file list.
    void droppedOnTab(int index, const QMimeData *mime, Qt::KeyboardModifiers mods);
    void showContextMenu(const QPoint &position);
    void updateStatus();
    // The clipboard changed: the rows that are cut are drawn as they now
    // are, and the buttons say whether there is something to paste.
    void clipboardChanged();
    // Whether the rows shown are those of the folder shown.
    bool showsTheFoldersRows() const;
    // Writes `text` to the system clipboard. The file clipboard follows a
    // write by another on its own: a copy of files is dropped, a cut stays.
    void putTextOnClipboard(const QString &text);

    Dialogs &m_dialogs;
    OperationRunner &m_runner;
    enum class FlatKind { None, AllFiles, BigFiles, Spotlight, Recents, Basket };
    void enterFlat(FlatKind kind, qint64 minBytes = -1);
    void endFlat();
#ifdef Q_OS_MACOS
    SpotlightSearch *m_spotlight = nullptr;
#endif

    FileModel *m_model;
    FlatModel *m_flat;
    FlatKind m_flatKind = FlatKind::None;
    QString m_flatCursor;
    QStringList m_flatMarks;
    FileProxyModel *m_proxy;
    FileView *m_view;
    QSplitter *m_split = nullptr;
    QTreeView *m_tree = nullptr;
    QFileSystemModel *m_treeModel = nullptr;
    QSortFilterProxyModel *m_treeProxy = nullptr;
    QMenu *m_themeMenu = nullptr;  // shown under the toolbar's theme button
    bool m_folderTree = false;
    QString m_treeSyncPath;  // the folder the tree is being walked towards
    TabBar *m_tabs;
    QList<ClosedTab> m_closed;  // tabs closed in this pane, newest last
    PathBar *m_path;
    QToolBar *m_toolbar;
    QLineEdit *m_filter;
    QToolButton *m_newTabButton = nullptr;
    QAction *m_closeTabAction = nullptr;
    QLabel *m_status;
    QWidget *m_mark;          // the line over the tabs, for the pane that is active
    QFileSystemWatcher *m_watcher;
    QTimer *m_changeTimer;  // changes come in bursts; one refresh is enough
    QList<Tab> m_tabList;
    QList<Placed> m_buttons;     // the buttons in the row, the pane's own first
    QList<Item> m_menuItems;     // the window's, for the context menu
    QAction *m_openAction;
    QAction *m_terminalAction;
    FileClipboard *m_clipboard = nullptr;
    ClipboardHistory *m_history = nullptr;
    UndoJournal *m_undoJournal = nullptr;
    QHash<QString, Selection> m_remembered;
    QString m_selectNext;  // what to select once the listing is there
    QString m_lastCursorPath;  // the cursor of the folder that was reloaded
    int m_lastCursorRow = -1;  // its row, for when the file itself is gone
    bool m_reloading = false;
    bool m_active = false;
    bool m_folderSizes = false;
    bool m_thumbnails = false;
    bool m_tiles = false;  // the pane shows the tile view
    // One maker of thumbnails per pane, on the store every pane of the
    // process shares. It asks for nothing until the previews are on.
    ThumbnailProvider *m_thumbnailsProvider = nullptr;
};
