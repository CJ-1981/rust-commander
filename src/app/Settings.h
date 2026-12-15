#pragma once

#include <QByteArray>
#include <QJsonDocument>
#include <QKeySequence>
#include <QSettings>
#include <QString>
#include <QStringList>
#include <QVector>

#include "Theme.h"
#include "tools/RenameRules.h"

class QMainWindow;

// Everything the app remembers between launches.
class Settings {
public:
    struct Bookmark {
        QString name;
        QString path;
    };

    // The folder and the name of one tab, as a workspace stores it.
    struct WorkspaceTab {
        QString path;
        QString title;  // empty: the folder's name
    };

    // The two ticks of one tab: locked to its folder, and kept open.
    struct TabFlags {
        bool locked = false;
        bool kept = false;
        bool operator==(const TabFlags &other) const = default;
    };

    // The tabs of both panes under a name.
    struct Workspace {
        QString name;
        QVector<WorkspaceTab> left;
        QVector<WorkspaceTab> right;
    };

    // The store itself.
    static QSettings &values();

    // Keeps the settings in files under `folder`, instead of where the
    // system keeps them; for tests and off-screen rendering. Call before
    // anything else here is used.
    static void storeIn(const QString &folder);

    static Theme::Mode themeMode();
    static void setThemeMode(Theme::Mode mode);

    static bool showHidden();
    static void setShowHidden(bool show);
    // What was run from the command line, oldest first.
    static QStringList commandHistory();
    static void setCommandHistory(const QStringList &history);
    // Clipboard history switches (content is never stored in Settings).
    static bool clipboardHistoryOn();
    static void setClipboardHistoryOn(bool on);
    static bool clipboardHistoryOnlyThisApp();
    static void setClipboardHistoryOnlyThisApp(bool only);
    static bool clipboardHistoryPaused();
    static void setClipboardHistoryPaused(bool paused);
    // The size of the text against the system's own: 1.0 is as it came.
    static double textScale();
    static void setTextScale(double scale);
    // The edge of a tile of the tile view, in logical pixels: 48..256, the
    // value read back clamped into that range, 128 when nothing is stored.
    // The one thing this SPEC stores across sessions.
    static int thumbnailEdge();
    static void setThumbnailEdge(int edge);
    // Whether the tree of folders stands beside the file list.
    static bool folderTree();
    static void setFolderTree(bool show);
    // Whether file names sort in natural order (digits as numbers).
    static bool naturalOrder();
    static void setNaturalOrder(bool natural);
    // Whether folders always sort before files.
    static bool foldersFirst();
    static void setFoldersFirst(bool foldersFirst);
    // The named color scheme: "default", or one of the famous ones.
    static QString scheme();
    static void setScheme(const QString &scheme);
    // Whether the app asks GitHub for a newer version at startup.
    static bool updatesAtStart();
    static void setUpdatesAtStart(bool check);

    // The chosen terminal application id (bundle id on macOS, "wt"/"cmd" on Windows; empty = default).
    static QString terminalApp();
    static void setTerminalApp(const QString &id);

    // Embedded terminal pane settings.
    static bool terminalPaneVisible();
    static void setTerminalPaneVisible(bool visible);
    static QString terminalPanePosition();
    static void setTerminalPanePosition(const QString &position);
    static bool terminalPaneSyncToPane();
    static void setTerminalPaneSyncToPane(bool sync);
    static int terminalPaneSize();
    static void setTerminalPaneSize(int size);

    // Per-command shortcut overrides, keyed by command objectName.
    static QKeySequence shortcutOverride(const QString &id);
    static void setShortcutOverride(const QString &id, const QKeySequence &keys);
    static void clearShortcutOverrides();

    // The folders open in each pane's tabs, left to right.
    static QStringList tabPaths(int pane);
    static void setTabPaths(int pane, const QStringList &paths);
    // The names of each pane's tabs, in the same order as tabPaths();
    // a store from before they were kept reads as all empty.
    static QStringList tabNames(int pane);
    static void setTabNames(int pane, const QStringList &names);
    // The columns shown in a pane's file list, stable ids in display order;
    // a column absent from the list is hidden by choice. A store without the
    // key reads as today's four in today's order; a hand-edited list has
    // unknown names and repeats dropped and the Name column forced first.
    static QStringList columns(int pane);
    static void setColumns(int pane, const QStringList &ids);
    // Whether a pane's file list shows its names without their extensions.
    static bool extensionsHidden(int pane);
    static void setExtensionsHidden(int pane, bool hide);
    // Which of each pane's tabs are locked or kept, in the same order as
    // tabPaths(); a store from before they were kept reads as none.
    static QVector<TabFlags> tabFlags(int pane);
    static void setTabFlags(int pane, const QVector<TabFlags> &flags);

    // The smallest size Find big files asks for; default 100 MiB.
    static qint64 bigFilesMinBytes();
    static void setBigFilesMinBytes(qint64 bytes);

    static QVector<Bookmark> bookmarks();
    static void setBookmarks(const QVector<Bookmark> &bookmarks);

    // The saved workspaces, in list order.
    static QVector<Workspace> workspaces();
    static void setWorkspaces(const QVector<Workspace> &workspaces);

    // Window size, position and the position of the divider between the panes.
    static void saveLayout(QMainWindow *window, const QByteArray &splitterState);
    // Restores the window; returns the saved divider state, or an empty array.
    static QByteArray restoreLayout(QMainWindow *window);
    // The two panes one under the other (true), or side by side (the default).
    static bool stackedLayout();
    static void setStackedLayout(bool stacked);
    // The pane (0 or 1) a single-panel layout keeps hidden; -1 shows both.
    static int hiddenPane();
    static void setHiddenPane(int pane);

    // The last-used rules of the multi-rename tool.
    static RenameRules::Settings multiRename();
    static void setMultiRename(const RenameRules::Settings &settings);

    static bool quickPreview();
    static void setQuickPreview(bool show);
    // Whether quick-search in FileView only opens on Alt+Letter (leaving bare letters free).
    static bool quickSearchAltOnly();
    static void setQuickSearchAltOnly(bool altOnly);

    // Shown toolbar button ids in order. Missing key = defaults; present-but-empty = hide all.
    static bool hasToolBarButtons();
    static QStringList toolBarButtons();
    static void setToolBarButtons(const QStringList &ids);
    static void clearToolBarButtons();

    // Shown context-menu item ids in order. Missing key = defaults; present-but-empty = hide all.
    static bool hasContextMenuItems();
    static QStringList contextMenuItems();
    static void setContextMenuItems(const QStringList &ids);
    static void clearContextMenuItems();

    // Whether the eight function-key buttons at the bottom are visible (default true).
    static bool keyRowVisible();
    static void setKeyRowVisible(bool visible);

    // Portable JSON export / import of all QSettings keys.
    static QJsonDocument toJsonDocument();
    static bool fromJsonDocument(const QJsonDocument &doc, QString *errorOut = nullptr);
    static bool exportToJson(const QString &filePath, QString *errorOut = nullptr);
    static bool importFromJson(const QString &filePath, QString *errorOut = nullptr);
};
