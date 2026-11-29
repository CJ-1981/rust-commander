# Rust Commander — Modules

Module catalog with responsibilities and public interfaces. Signatures are copied from the headers under `src/`; line numbers point at the implementation.

## `main` — `src/main.cpp`

Not a module of `app_core`; the only translation unit of the `rust-commander` executable. Boots Qt, applies the theme, shows `MainWindow`. Also contains the `--render` mode. Entry points are listed in `entry-points.md`.

## `app` — application shell (`src/app`)

| File | Class / namespace | Base | Role |
|---|---|---|---|
| `MainWindow.{h,cpp}` | `MainWindow` | `QMainWindow` | The window: splitter with two `PaneWidget`s, menus, shortcuts, key row, volumes and favourites menus, theme menu, command line, `OperationRunner`, `Updater`. Tracks the active pane. |
| `Dialogs.{h,cpp}` | `Dialogs` (abstract), `GuiDialogs` | — | The user-question seam. |
| `Settings.{h,cpp}` | `Settings` | — | Static wrapper over one `QSettings`. |
| `Theme.{h,cpp}` | `Theme` | namespace | Modes, colour schemes, palette, stylesheet, text scale. |
| `Icons.{h,cpp}` | `Icons` | namespace | Lucide icons recoloured per theme. |
| `Updater.{h,cpp}` | `Updater` | `QObject` | GitHub Releases self-update. |
| `CommandLine.{h,cpp}` | `CommandLine` | `QLineEdit` | The in-window command line: completer, history, parser. |
| `AboutDialog.{h,cpp}` | `AboutDialog` | `QDialog` | About box with third-party licence texts from `:/licenses/`. |

### `MainWindow` (`src/app/MainWindow.h`, impl `MainWindow.cpp:79`)

Construction order (`MainWindow.cpp:79–138`): `m_dialogs` (the passed `Dialogs *`, or `new GuiDialogs(this)`) → `m_runner = new OperationRunner(*m_dialogs, this)` → `QSplitter` → `m_themeMenu` → `addPane()` twice → `createActions()` → `createMenus()` → `createCommandLine()` → `createKeyRow()` → central widget → connects → start folders from `Settings::tabPaths` (home folder when empty) → `Settings::restoreLayout` → `Theme::applyTextScale`.

Public interface:

```cpp
struct Actions { QAction *open, *view, *edit, *newFolder, *newFile, *rename, *copy, *move,
                 *trash, *erase, *terminal, *back, *forward, *up, *home, *typePath, *refresh,
                 *filter, *selectAll, *hidden, *folderSizes, *folderTree, *newTab, *nextTab,
                 *previousTab, *closeTab, *swapPanes, *addFavorite, *multiRename, *search,
                 *duplicates, *checksum, *compare, *about, *commandLine, *hotlist,
                 *selectGroup, *unselectGroup, *properties; };   // 40 QActions
explicit MainWindow(QWidget *parent = nullptr, Dialogs *dialogs = nullptr);
~MainWindow() override;
PaneWidget *leftPane() const;  PaneWidget *rightPane() const;  PaneWidget *activePane() const;
const Actions &actions() const;
QAction *biggerText() const;  QAction *smallerText() const;  QAction *normalText() const;
QMenu *volumesMenu() const;  QMenu *favoritesMenu() const;
QActionGroup *themeActions() const;  QSplitter *splitter() const;
protected: void closeEvent(QCloseEvent *) override;  bool eventFilter(QObject *, QEvent *) override;
```

No signals of its own. Private dispatch helpers: `setActivePane`, `switchPane`, `transfer(from, paths, move)`, `refreshActions`, `runCommandLine`, `selectGroup`, `zoomText`, `showViewer(path, edit)`, `fillVolumes`, `fillFavorites`, `removeFavorite`.

Wiring performed in `addPane()` (`MainWindow.cpp:142–155`): `PaneWidget::activated` → `setActivePane`; `stateChanged` → `refreshActions`; `transferRequested` → `transfer`; `viewRequested` / `editRequested` → `showViewer`. `OperationRunner::finished` → both panes `refresh()` (`:116`).

### `Dialogs` (`src/app/Dialogs.h`)

```cpp
class Dialogs {
public:
    enum class Answer { Yes, No, Cancel };
    virtual std::optional<QString> askText(const QString &title, const QString &label,
                                           const QString &value = {}) = 0;
    virtual Answer ask(const QString &title, const QString &text) = 0;
    virtual void tell(const QString &title, const QString &text) = 0;
    virtual FileOps::Existing askOverwrite(const QString &target) = 0;
};
class GuiDialogs : public Dialogs { explicit GuiDialogs(QWidget *parent); /* the four overrides */ };
```

`GuiDialogs` uses `QInputDialog`, `QMessageBox` (`Dialogs.cpp`). The test double is `ScriptedDialogs` in `tests/helpers.h` (public fields: `text`, `echoOffered`, `answer`, `overwrite`, `offered`, `questions`, `told`, `targets`, `textsAsked`).

### `Settings` (`src/app/Settings.h`, all static)

```cpp
struct Bookmark { QString name; QString path; };
static QSettings &values();                 // the single QSettings instance (Settings.cpp:14)
static void storeIn(const QString &folder); // switch to IniFormat under folder (Settings.cpp:6)
static Theme::Mode themeMode();  static void setThemeMode(Theme::Mode);
static bool showHidden();        static void setShowHidden(bool);
static QStringList commandHistory();  static void setCommandHistory(const QStringList &);
static double textScale();       static void setTextScale(double);
static bool folderTree();        static void setFolderTree(bool);
static QString scheme();         static void setScheme(const QString &);
static bool updatesAtStart();    static void setUpdatesAtStart(bool);
static QStringList tabPaths(int pane);  static void setTabPaths(int pane, const QStringList &);
static QVector<Bookmark> bookmarks();    static void setBookmarks(const QVector<Bookmark> &);
static void saveLayout(QMainWindow *, const QByteArray &splitterState);
static QByteArray restoreLayout(QMainWindow *);
```

Keys are listed in `data-flow.md` §4. Callers: `main.cpp`, `MainWindow.cpp`, `PaneWidget.cpp` (showHidden, folderTree) and two tests.

### `Theme` (`src/app/Theme.h`, namespace)

```cpp
enum class Mode { System, Light, Dark };
QString modeName(Mode);  Mode modeFromName(const QString &, Mode fallback);  bool systemIsDark();
void apply(Mode);  void apply(Mode, const QString &scheme);  QString scheme();
void applyTextScale(double factor);  bool refreshSystem();
QColor accent();  QColor muted();  QColor hover();
```

`kSchemes` (`Theme.cpp:192`) holds nine schemes: `default`, `default-dark`, `solarized-light`, `solarized-dark`, `monokai`, `gruvbox-dark`, `dracula`, `nord`, `one-dark`. `apply()` calls `Icons::reload()`.

### `Icons` (`src/app/Icons.h`, namespace)

```cpp
QIcon icon(const QString &name);            // ":/icons/<name>.svg", cached, recoloured
void setIcon(QObject *target, const QString &name);  // QAction or QAbstractButton
QString nameOf(const QObject *target);
void reload();                              // redraw all registered icons
```

### `Updater` (`src/app/Updater.h`, `QObject`)

```cpp
explicit Updater(QObject *parent = nullptr);
static QString currentVersion();                                 // APP_VERSION
static bool isNewer(const QString &candidate, const QString &current);
void check(QWidget *parent);        // always reports (Updater.cpp:81)
void checkQuietly();                // silent when up to date (Updater.cpp:86)
private: void install(QWidget *, version, assetName, assetUrl, digest);  void report(...);
```

No signals. The flow is in `data-flow.md` §5.

### `CommandLine` (`src/app/CommandLine.h`, `QLineEdit`)

```cpp
enum class Kind { Navigate, View, Edit, Open, Launch };
struct Command { Kind kind = Kind::Launch; QString path; QString program; QStringList arguments; };
static bool parse(const QString &line, const QString &folder, Command *command, QString *error);
void setHistory(const QStringList &history);  QStringList history() const;
signals: void commandEntered(const QString &line);  void focusRequested();
protected: void keyPressEvent(...) override;  void focusInEvent(...) override;
```

The widget only emits `commandEntered`; `MainWindow::runCommandLine()` parses and executes.

### `AboutDialog` (`src/app/AboutDialog.h`, `QDialog`)

```cpp
explicit AboutDialog(QWidget *parent = nullptr);
QComboBox *licenseChooser() const;  QString licenseText() const;
```

## `panels` — file panes (`src/panels`)

### `PaneWidget` (`src/app/panels/PaneWidget.h`; impl `src/panels/PaneWidget.cpp`)

One side of the window. Owns a `FileModel` + `FileProxyModel` + `FileView` chain, a `PathBar`, a `QTabBar` (private `struct Tab { path, title, history, position }`), a filter `QLineEdit`, a status `QLabel`, an optional folder tree (`QFileSystemModel` + `QTreeView`), and a `QFileSystemWatcher` + single-shot `QTimer` (`kChangeDelay` = 150 ms) that refreshes on outside changes. Holds references to the window's `Dialogs` and `OperationRunner`.

```cpp
PaneWidget(Dialogs &dialogs, OperationRunner &runner, QWidget *parent = nullptr, QMenu *themeMenu = nullptr);
// state
QString directory() const;  QStringList selectedPaths() const;  QString cursorPath() const;
bool isActive() const;  QStringList tabPaths() const;  bool canGoBack() const;  bool canGoForward() const;
bool hasSelection() const;  bool hasCursor() const;  bool hasWork() const;  bool showsHidden() const;
bool showsFolderSizes() const;  bool showsFolderTree() const;
FileView *files() const;  QLineEdit *filterField() const;  QLabel *statusLabel() const;
// actions of the window, shown in this pane
using Ready = bool (PaneWidget::*)() const;
struct Button { QAction *action = nullptr;  Ready ready = nullptr; };
void setActions(const QList<Button> &buttons);          // toolbar row
void setMenuActions(const QList<QAction *> &actions);   // context menu
QToolButton *buttonFor(const QAction *action) const;
void addThemeButton();
// tabs
void addTab(const QString &path = {});  void closeTab(int index);  void nextTab();  void previousTab();
void closeCurrentTab();
// navigation
void navigateTo(const QString &path);  void goBack();  void goForward();  void goUp();  void goHome();
void refresh();  void typePath();  void showFilter();  void setFocusToFiles();
// operations on selection / cursor
void openCursor();  void openTerminalHere();  void newFolder();  void newFile();  void renameCursor();
void deleteSelected(bool permanently);      // asks through Dialogs first
void selectAll();  void toggleHidden();  void toggleFolderSizes();  void toggleFolderTree();
void setShowsFolderSizes(bool show);  void setShowsFolderTree(bool show);  void syncTree(const QString &folder);
void copyTo(const QString &targetFolder, const QStringList &paths = {});
void moveTo(const QString &targetFolder, const QStringList &paths = {});
void copyToOtherPane();  void moveToOtherPane();   // emit transferRequested
void setActive(bool active);   // Q_PROPERTY active

signals:
    void activated(PaneWidget *pane);
    void transferRequested(const QStringList &paths, bool move);
    void viewRequested(const QString &path);
    void editRequested(const QString &path);
    void stateChanged();
protected: bool eventFilter(QObject *, QEvent *) override;
```

Quick operations run on the GUI thread through `FileOps` directly (`renameCursor`, `newFolder`, `newFile`); long ones go through `m_runner.copy / move / remove / trash` (`PaneWidget.cpp:982, 984, 1074, 1083, 1140, 1142`). `setShowsFolderSizes` comments say it remembers the choice in `Settings`, but no `Settings` call exists for it — the switch is per session.

### `FileModel` (`src/panels/FileModel.h`; `QAbstractTableModel`)

```cpp
struct FileEntry { QString name, path, type, suffix; qint64 size; QDateTime modified;
                   bool isDir, isSymLink, isHidden; };
QString humanSize(qint64 bytes);
inline constexpr auto dragSourceFormat = "application/x-rust-commander-source";

enum Column { NameColumn, SizeColumn, TypeColumn, ModifiedColumn, ColumnCount };
enum Role { PathRole = Qt::UserRole + 1, IsDirRole, IsSymLinkRole, FolderSizeRole, SortRole };
explicit FileModel(QObject *parent = nullptr);
QString path() const;  QString listedPath() const;  bool isLoading() const;  QString error() const;
const FileEntry *entry(int row) const;  int rowOf(const QString &path) const;
void setPath(const QString &path);  void reload();
void requestFolderSizes();  void requestSizeFor(const QString &path);
// QAbstractTableModel: flags, rowCount, columnCount, data, headerData, mimeTypes, supportedDropActions, mimeData
signals:
    void listingStarted(const QString &path);
    void listingFinished(const QString &path);
    void listingFailed(const QString &path, const QString &error);
```

Two member pools: `m_pool` (max 2 threads, listings) and `m_sizePool` (max 1 thread, folder sizes) (`FileModel.cpp:38–39`). A `quint64 m_generation` discards stale listings; a `shared_ptr<atomic<bool>> m_cancel` stops workers at destruction.

### `FileProxyModel` (`src/panels/FileProxyModel.h`; `QSortFilterProxyModel`)

```cpp
bool showHidden() const;  void setShowHidden(bool show);
QString filterText() const;  void setFilterText(const QString &text);   // words, * and ? wildcards
const FileEntry *entry(const QModelIndex &index) const;
QString folder() const;  bool isLoading() const;  QString error() const;
QModelIndex indexForPath(const QString &path) const;
protected: bool filterAcceptsRow(int, const QModelIndex &) const override;
           bool lessThan(const QModelIndex &, const QModelIndex &) const override;
```

Sorting: folders first (kept first in descending order too), then the sort column (`SortRole` for size, case-insensitive type, modified), then natural name order via `QCollator` (`FileProxyModel.cpp:107`).

### `FileView` (`src/panels/FileView.h`; `QTableView`)

```cpp
explicit FileView(QWidget *parent = nullptr);
void setFileModel(FileProxyModel *model);  FileProxyModel *fileModel() const;
QStringList selectedPaths() const;  QString currentPath() const;
void setDragOutEnabled(bool);  bool isDragOutEnabled() const;  int dropRow() const;
static bool dropIsPossible(const QMimeData &mime, const QString &targetFolder);
void paintEvent(...) override;  void resizeEvent(...) override;

signals:
    void openRequested(const QModelIndex &index);  void upRequested();
    void contextMenuRequested(const QPoint &position);
    void sizeRequested(const QString &path);
    void dropped(const QList<QUrl> &urls, const QString &targetFolder, Qt::DropAction action, bool ask);
    void dragStarted();  void activated();
protected: /* mouse, key, drag and drop event overrides; moveCursor; timerEvent; startDrag;
             virtual void performDrag(QMimeData *, const QPixmap &, const QPoint &hotSpot) */
```

Quick search (type-ahead, `openQuickSearch`), rubber-band selection and sweep selection are private.

### `PathBar` (`src/panels/PathBar.h`; `QWidget`)

```cpp
explicit PathBar(QWidget *parent = nullptr);
QString path() const;  void setPath(const QString &path);
QStringList folders() const;  QRect folderRect(int index) const;  bool isEditing() const;
QSize sizeHint() const override;
signals: void pathChosen(const QString &path);  void editingStarted();  void editingEnded(bool chosen);
public slots: void edit();  void stopEditing();
protected: void keyPressEvent(QKeyEvent *) override;
```

### `SelectGroupDialog` (`src/panels/SelectGroupDialog.h`; `QDialog`)

Modal wildcard dialog; used only by `MainWindow::selectGroup` (`dialog.exec()`, then `patterns()` and `what()`).

## `ops` — operations and system integration (`src/ops`)

### `FileOps` (`src/ops/FileOps.h`, namespace) — blocking, UI-free

```cpp
enum class Existing { Cancel, Skip, Overwrite, SkipAll, OverwriteAll };
struct MoveOptions { bool renameOnSameVolume = true; };
class Progress { virtual bool tick(qint64 done, qint64 total, const QString &current) = 0; };
class OverwritePrompt { virtual Existing ask(const QString &target) = 0; };
struct Totals { int files, folders; qint64 bytes; };
// long: run on a worker thread
bool copy(const QStringList &sources, const QString &targetFolder, OverwritePrompt &, Progress &,
          QString *error, Totals *totals = nullptr);
bool move(const QStringList &sources, const QString &targetFolder, OverwritePrompt &, Progress &,
          QString *error, Totals *totals = nullptr, const MoveOptions & = MoveOptions());
bool remove(const QStringList &paths, Progress &, QString *error, Totals *totals = nullptr,
            const QString &home = QDir::homePath());
bool trash(const QStringList &paths, QString *error, Totals *totals = nullptr,
           const QString &home = QDir::homePath());
// quick: fine on the GUI thread
bool makeFolder(const QString &path, QString *error);
bool makeFile(const QString &path, QString *error);
bool rename(const QString &path, const QString &newName, QString *error);
qint64 sizeOf(const QString &path);
bool isAllowedName(const QString &name, QString *reason = nullptr);
bool isProtected(const QString &path, const QString &home = QDir::homePath());
```

`error` is cleared on entry and left empty when the user stopped the operation.

### `OperationRunner` (`src/ops/OperationRunner.h`; `QObject`)

```cpp
using Done = std::function<void(const QString &error)>;   // called on the GUI thread
OperationRunner(Dialogs &dialogs, QWidget *parent);  ~OperationRunner() override;
bool isBusy() const;
void copy(const QStringList &sources, const QString &targetFolder, Done done = {});
void move(const QStringList &sources, const QString &targetFolder, Done done = {});
void remove(const QStringList &paths, Done done = {});
void trash(const QStringList &paths, Done done = {});
void cancel();
signals: void finished();
private: struct Job { QString title; std::function<bool(Progress &, OverwritePrompt &, QString *)> work; Done done; };
         class Bridge;  void enqueue(Job);  void run(Job);
         FileOps::Existing askOnGuiThread(const QString &target);
         void showProgress(qint64 done, qint64 total, const QString &current);
         void updateProgress(qint64 done, qint64 total, const QString &current);
```

The queue is a FIFO `QList<Job> m_queue`; one job at a time (`QFutureWatcher<QString> *m_watcher` non-null = busy). No caller in `src/` or `tests/` passes a `Done` callback today; all callers rely on `finished()`.

### `Shell` (`src/ops/Shell.h`, namespace)

```cpp
struct Volume { QString root; QString name; qint64 bytesTotal; qint64 bytesFree; };
bool open(const QString &path);                 // QDesktopServices::openUrl
bool openTerminal(const QString &folder);
bool terminalCommand(const QString &folder, QString *program, QStringList *arguments);
QList<Volume> volumes();
qint64 freeBytes(const QString &path);          // -1 when unknown
QString volumeName(const QString &path);
```

Terminal per OS (`Shell.cpp:60`): Windows → `wt.exe -d <folder>` else `cmd.exe /k`; macOS → `open -a Terminal <folder>`.

## `tools` — built-in tools (`src/tools`)

Each tool is an engine (namespace, no widgets) plus a window (`QDialog`). Every window has a static `open(...)` factory that creates the window, sets `Qt::WA_DeleteOnClose` and shows it, and takes `Dialogs &`.

| Engine (`namespace`) | Principal functions | Window | Window's principal public surface |
|---|---|---|---|
| `FileSearch` | `struct Query`, `Match`, `Progress`, `Summary`; `validate(const Query &)`; `matches(...)`; `Summary search(const Query &, Callback, std::atomic<bool> &stop)` | `SearchWindow` | `static open(startFolder, dialogs, parent)`; field accessors (`folderField()`, `nameField()`, `contentField()`, …); `bool isSearching()`; `QString statusText()`; `QStringList resultPaths()`; `QAbstractItemModel *resultsModel()`; `void startSearch()`; `void stopSearch()`; signals `revealRequested(QString)`, `searchFinished()` |
| `RenameRules` | `enum Case`; `struct Settings`, `Source`, `Result`; `QString problem(const Settings &)`; `Result newName(const Source &, const Settings &)` | `MultiRenameWindow` | `static open(files, dialogs, parent)`; `setFiles`, `files`, `setMask`, `setFind`, `setReplace`, `setRegularExpression`, `setCase`, `setCounterStart`, `setCounterWidth`, `setUnderscoresToSpaces`, `settings`, `resetSettings`; `QList<Row> rows()`; `renameCount`, `problemCount`, `statusText`, `canUndo`; `int renameAll()`; `int undo()`; `updatePreview()`; signal `filesChanged()` |
| `DuplicateFinder` | `struct Options`, `File`, `Group`, `Progress`, `Result`, `Rule`; `Result find(const Options &, const std::atomic<bool> &stop, const Report & = {})`; `QList<int> toRemove(const Group &, const Rule &)`; `isInFolder`; `unchanged` | `DuplicatesWindow` | `static open(startFolder, dialogs, parent)`; `options` / `setOptions`; `addFolder`, `removeFolder`; `isScanning`, `isRemoving`; `statusText`; `QList<Group> groups()`; `currentGroup`; `checkedPaths`; `totalText`; `setChecked(group, file, bool)`; `mark(const Rule &, int group = -1)`; `rule`; `startScan`, `stopScan`, `removeChecked(bool toTrash)`; signals `scanFinished()`, `removalFinished()` |
| `Checksums` | `enum Algorithm {Crc32, Md5, Sha1, Sha256, Sha512}`, `Status`, `Format`, `Comparison`; `struct Entry`, `Item`, `Check`, `Progress`, `ChecksumFile`; `hashFile`, `hashIn`, `compare`, `parse`, `read`, `isChecksumFile`, `itemsIn`, `check`, `summary`, `toText`, `write`, `algorithmName`, `algorithmFromName`, `hashLength`, … | `ChecksumWindow` | `static open(file, dialogs, parent)`; `setFiles`, `files`, `setAlgorithm`, `algorithm`, `hash`, `isHashing`, `stop`; `setChecksumFile`, `setFolder`, `checksumFile`, `folder`, `checks`; `saveChecksumFile(path)`; `verdict()`; accessors `expectedField`, `verdictLabel`, `table`, `statusLabel` |
| `LineDiff` | `struct Options`, `Text`, `Span`, `Row`, `Result`, `LineChanges`; `enum Kind`; `Text split(...)`; `LineChanges withinLine(...)`; `Result compare(const Text &, const Text &, const Options & = {})` | `CompareWindow` | `static open(left, right, dialogs, parent)`; `bool compare(left, right)`; `QList<LineDiff::Row> rows()`; `int differences()`; accessors for fields, check boxes, buttons, `statusLabel`, `table`; signal `swapped()` |
| — (no engine) | sizes computed with `QtConcurrent::run` in the window | `PropertiesWindow` | `PropertiesWindow(const QStringList &paths, QWidget *parent)` — the only tool window without `Dialogs`; `titleText`, `detailsText`, `sizeText` |

Threading per window: `SearchWindow` — `QtConcurrent::run` + `QFutureWatcher<Summary>`, results moved to the table by a 100 ms `QTimer` (`takeResults`), stop via `shared_ptr<atomic<bool>> m_stop`; `DuplicatesWindow` — separate watchers for scan and removal, stop via `shared_ptr<atomic<bool>> m_stopFlag`; `ChecksumWindow` — own `QThreadPool` with one thread, a queue of `Request`s with ids, per-page newest-request tracking; `MultiRenameWindow` — `renameAll()` / `undo()` run on the GUI thread, preview rebuilt on a `QTimer` debounce; `CompareWindow` — `compare()` runs synchronously on the GUI thread.

## `viewer` — text viewer / editor (`src/viewer`)

### `ViewerWindow` (`src/viewer/ViewerWindow.h`; `QWidget`)

```cpp
enum class Mode { View, Edit };
static ViewerWindow *open(const QString &path, Mode mode, Dialogs &dialogs, QWidget *parent);
ViewerWindow(const QString &path, Mode mode, Dialogs &dialogs, QWidget *parent = nullptr);
QString filePath() const;  QPlainTextEdit *editor() const;
bool isText() const;  bool isModified() const;
bool save();            // writes when changed; false on failure
bool saveIfAsked();     // asks through Dialogs::ask when modified
protected: void closeEvent(QCloseEvent *) override;  void keyPressEvent(QKeyEvent *) override;
```

Decodes UTF-8, falling back to Latin-1; keeps the file's line ending and encoding for saving.

## `tests` (`tests/`)

16 Qt Test programs, one per CTest entry, each a `class Test<Name> : public QObject` with `Q_OBJECT`, a `private slots:` block and `QTEST_MAIN(Test<Name>)` on its last line. `tests/helpers.h` holds `writeFile`, `makeFolder`, `setModified`, `setHiddenAttribute`, `waitListed`, `names`, `rowOfName`, `readFile` and `ScriptedDialogs`. Each test program is listed in `entry-points.md` §6.
