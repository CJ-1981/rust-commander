#pragma once

#include <QMainWindow>
#include <QStringList>

#include "CommandPalette.h"
#include "panels/PaneWidget.h"

class CustomizeDialog;

class QAction;
class CommandLine;
class SettingsDialog;
class QActionGroup;
class QLabel;
class QMenu;
class Updater;
class QSplitter;
class Dialogs;
class FileBasket;
class FileClipboard;
class ClipboardHistory;
class ClipboardHistoryWindow;
class OperationRunner;
class PaneWidget;
class PreviewPane;
class TerminalWidget;
class UndoJournal;

// The application window: two file panes side by side, and menus and
// shortcuts, which act on the pane that was used last.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    // The actions the menus and shortcuts stand for.
    struct Actions {
        QAction *open = nullptr;
        QAction *view = nullptr;
        QAction *edit = nullptr;
        QAction *hexView = nullptr;
        QAction *newFolder = nullptr;
        QAction *newFile = nullptr;
        QAction *rename = nullptr;
        QAction *copy = nullptr;  // to the other pane
        QAction *move = nullptr;  // to the other pane
        QAction *cut = nullptr;             // to the clipboard, for a move
        QAction *copyToClipboard = nullptr;  // to the clipboard, for a copy
        QAction *paste = nullptr;
        QAction *clipboardHistory = nullptr;
        QAction *undo = nullptr;  // the history's newest step, back
        QAction *redo = nullptr;  // and forward again
        QAction *copyPathAndName = nullptr;  // the paths of the marks, as text
        QAction *copyName = nullptr;         // their names, as text
        QAction *copyPath = nullptr;         // the folder shown, as text
        QAction *trash = nullptr;
        QAction *erase = nullptr;  // for good
        QAction *terminal = nullptr;

        QAction *back = nullptr;
        QAction *forward = nullptr;
        QAction *up = nullptr;
        QAction *home = nullptr;
        QAction *typePath = nullptr;
        QAction *flat = nullptr;
        QAction *flatSelected = nullptr;
        QAction *bigFiles = nullptr;
        QAction *addToBasket = nullptr;
        QAction *showBasket = nullptr;
        QAction *removeFromBasket = nullptr;
        QAction *clearBasket = nullptr;
#ifdef Q_OS_MACOS
        QAction *spotlightSearch = nullptr;
        QAction *recents = nullptr;
#endif
        QAction *refresh = nullptr;
        QAction *filter = nullptr;
        QAction *selectAll = nullptr;
        QAction *hidden = nullptr;
        QAction *folderSizes = nullptr;
        QAction *thumbnails = nullptr;
        QAction *tiles = nullptr;  // Ctrl+1: list <-> tiles in the active pane
        QAction *brief = nullptr;  // Ctrl+F1: compact multi-column name-only view
        QAction *details = nullptr; // Ctrl+F2: full details view
        QAction *folderTree = nullptr;
        QAction *naturalOrder = nullptr;
        QAction *foldersFirst = nullptr;

        QAction *newTab = nullptr;
        QAction *nextTab = nullptr;
        QAction *previousTab = nullptr;
        QAction *closeTab = nullptr;
        QAction *reopenTab = nullptr;  // the last closed tab of the active pane
        QAction *openInLeftPane = nullptr;
        QAction *openInRightPane = nullptr;
        QAction *openInNewTab = nullptr;
        QAction *swapPanes = nullptr;
        QAction *secondPane = nullptr;
        QAction *stackPanes = nullptr;
        QAction *addFavorite = nullptr;
        QAction *saveWorkspace = nullptr;
        QAction *multiRename = nullptr;
        QAction *search = nullptr;
        QAction *duplicates = nullptr;
        QAction *checksum = nullptr;
        QAction *compare = nullptr;
        QAction *compareFolders = nullptr;
        QAction *compressZip = nullptr;
        QAction *compressTar = nullptr;
        QAction *extractHere = nullptr;
        QAction *extractOwnFolder = nullptr;
        QAction *extractOtherPane = nullptr;
        QAction *about = nullptr;
        QAction *commandLine = nullptr;
        QAction *hotlist = nullptr;
        QAction *selectGroup = nullptr;
        QAction *unselectGroup = nullptr;
        QAction *properties = nullptr;
        QAction *operations = nullptr;  // shows the operations window (the Window menu)
        QAction *quickPreview = nullptr;
        QAction *toggleTerminalPane = nullptr;
        QAction *palette = nullptr;
        QAction *settings = nullptr;
        QAction *exportSettings = nullptr;
        QAction *importSettings = nullptr;
    };

    struct ShortcutEntry {
        QAction *action = nullptr;
        QString text;
        QList<QKeySequence> shortcuts;
        Qt::ShortcutContext context = Qt::WindowShortcut;
    };

    QVector<CommandPalette::Command> gatherCommands() const;
    QVector<ShortcutEntry> windowShortcuts() const;
    const QHash<QString, QList<QKeySequence>> &bornShortcuts() const { return m_bornShortcuts; }
    void refreshKeyedSurfaces(QAction *action);

    QAction *biggerText() const { return m_biggerText; }
    QAction *smallerText() const { return m_smallerText; }
    QAction *normalText() const { return m_normalText; }

    // `dialogs` gets the questions; without it, window dialogs are shown.
    explicit MainWindow(QWidget *parent = nullptr, Dialogs *dialogs = nullptr);
    ~MainWindow() override;

    PaneWidget *leftPane() const { return m_left; }
    PaneWidget *rightPane() const { return m_right; }
    // The pane the shortcuts act on: the one that was used last.
    PaneWidget *activePane() const { return m_active; }
    const Actions &actions() const { return m_actions; }
    FileBasket *basket() const { return m_basket; }
    // What Copy and Cut put aside, for Paste in either pane.
    FileClipboard *fileClipboard() const { return m_clipboard; }
    ClipboardHistory *clipboardHistory() const { return m_history; }
    // The app's one undo history, for both panes and the multi-rename tool.
    UndoJournal *undoJournal() const { return m_undoJournal; }
    QMenu *volumesMenu() const { return m_volumes; }
    QMenu *favoritesMenu() const { return m_favorites; }
    QMenu *workspacesMenu() const { return m_workspaces; }
    QActionGroup *themeActions() const { return m_theme; }
    QSplitter *splitter() const { return m_splitter; }
    QSplitter *outerSplitter() const { return m_outerSplitter; }
    PreviewPane *previewPane() const { return m_preview; }
    TerminalWidget *terminalPane() const { return m_terminal; }

protected:
    void closeEvent(QCloseEvent *event) override;
    // Watches for Tab, which goes to the other pane unless a field is being typed in.
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    PaneWidget *addPane();
    void createActions();
    void createMenus();
    void createKeyRow();
    void setActivePane(PaneWidget *pane);
    void switchPane(bool backwards);
    void transfer(PaneWidget *from, const QStringList &paths, bool move);
    // Enables what the active pane can do, and marks what is on there.
    void refreshActions();
    void showClipboardHistory();
    // The Undo and Redo commands' work: the newest step reversed or
    // re-applied as an operation, on the runner's worker thread.
    void undoLast();
    void redoLast();
    void createCommandLine();
    // Marks or unmarks the rows the Select group dialog names.
    void selectGroup(bool select);
    // Steps the text size, and remembers it.
    void zoomText(double factor);
    void updatePreview();
    void showViewer(const QString &path, bool edit);
    void openBarDialog(bool contextMenu);
    // The pictures that walk with `path` in the image viewer: the active
    // pane's rows in their order when it lists `path`, else the pictures of
    // the folder, by name — what a typed path gets.
    QStringList imageSiblings(const QString &path) const;
    void fillVolumes();
    void fillFavorites();
    void removeFavorite(const QString &path);
    void fillWorkspaces();
    void saveWorkspace();
    void applyWorkspace(const QString &name);
    void removeWorkspace(const QString &name);
    void setSecondPaneVisible(bool show);
    void setStacked(bool stacked);
    void captureDivider();
    void toggleTerminalPane();
    void setTerminalDockPosition(bool right);

    QSplitter *m_outerSplitter = nullptr;
    QSplitter *m_splitter = nullptr;
    QByteArray m_dividerHorizontal;
    QByteArray m_dividerVertical;
    PaneWidget *m_left = nullptr;
    PaneWidget *m_right = nullptr;
    PaneWidget *m_active = nullptr;
    PreviewPane *m_preview = nullptr;
    TerminalWidget *m_terminal = nullptr;
    Dialogs *m_dialogs = nullptr;
    bool m_ownsDialogs = false;
    OperationRunner *m_runner = nullptr;
    FileClipboard *m_clipboard = nullptr;
    ClipboardHistory *m_history = nullptr;
    ClipboardHistoryWindow *m_historyWindow = nullptr;
    UndoJournal *m_undoJournal = nullptr;
    FileBasket *m_basket = nullptr;
    Actions m_actions;
    QMenu *m_volumes = nullptr;
    QMenu *m_favorites = nullptr;
    QMenu *m_workspaces = nullptr;
    QActionGroup *m_theme = nullptr;
    QMenu *m_themeMenu = nullptr;
    QMenu *m_copyTextMenu = nullptr;  // the three text copies, shown in the panes' context menus
    Updater *m_updater = nullptr;
    CommandLine *m_commandLine = nullptr;
    CommandPalette *m_palette = nullptr;
    SettingsDialog *m_settingsDialog = nullptr;
    QHash<QString, QList<QKeySequence>> m_bornShortcuts;
    void createPalette();
public:
    void exportSettings();
    void importSettings();

private:
    void openSettings();
    void captureBornShortcuts();
    void applyStoredShortcuts();
    QAction *m_biggerText = nullptr;
    QAction *m_smallerText = nullptr;
    QAction *m_normalText = nullptr;
    QAction *m_updaterCheck = nullptr;
    QAction *m_updaterAtStart = nullptr;
    void runCommandLine();
    QWidget *m_keyRow = nullptr;
    QList<QToolButton *> m_keyRowButtons;
    QAction *m_keyRowAction = nullptr;
    CustomizeDialog *m_customizeDialog = nullptr;
    QList<PaneWidget::Item> m_toolbarInventory;
    QList<PaneWidget::Item> m_menuInventory;
    bool m_dividerJustReset = false;  // the release after a double-click on the divider is swallowed
    QAction *m_quit = nullptr;
    QLabel *m_version = nullptr;
};
