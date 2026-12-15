#include "PaneWidget.h"
#include "ops/Sftp.h"

#include "FileModel.h"
#include "FlatModel.h"
#ifdef Q_OS_MACOS
#include "tools/SpotlightSearch.h"
#endif
#include "FileProxyModel.h"
#include "FileView.h"
#include "PathBar.h"
#include "TabBar.h"
#include "app/Dialogs.h"
#include "app/Icons.h"
#include "app/Settings.h"
#include "ops/Clipboard.h"
#include "ops/ClipboardHistory.h"
#include "ops/FileOps.h"
#include "ops/OperationRunner.h"
#include "ops/Shell.h"
#include "ops/Thumbnails.h"
#include "ops/UndoJournal.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCoreApplication>
#include <QCursor>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QEvent>
#include <QFileInfo>
#include <QFileSystemModel>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMimeData>
#include <QMimeDatabase>
#include <QPainter>
#include <QSortFilterProxyModel>
#include <QStyle>
#include <QTabBar>
#include <QTimer>
#include <QToolBar>
#include <QToolButton>
#include <QSplitter>
#include <QTreeView>
#include <QVBoxLayout>

namespace {

// The filesystem model as the tree reads it: one column, the name. Hiding
// the other columns of a QFileSystemModel proved platform-dependent; a
// model that has only the name cannot bring them back anywhere.
class FolderTreeModel : public QFileSystemModel {
public:
    using QFileSystemModel::QFileSystemModel;

    int columnCount(const QModelIndex &parent = QModelIndex()) const override
    {
        Q_UNUSED(parent)
        return 1;
    }
};

// What the tree shows of the folders: the model holds every folder, hidden
// or not, and this one keeps the rows the user did not ask to see. While
// hidden files are off, a hidden folder has a row only when it is the folder
// shown or leads to it, so that the tree can follow and outline that folder.
class FolderTreeProxy : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    // The folder shown; its hidden ancestors get their rows.
    void setCurrentFolder(const QString &folder)
    {
        if (m_current == folder) {
            return;
        }
        m_current = folder;
        refilter();
    }

    void setShowHidden(bool show)
    {
        if (m_showHidden == show) {
            return;
        }
        m_showHidden = show;
        refilter();
    }

protected:
    // Decided per row on the GUI thread, from what the model already holds;
    // the folder's contents are not looked at.
    // @MX:WARN: [AUTO] filterAcceptsRow runs on the GUI thread for every row of every refilter
    // @MX:REASON: a disk scan of children here froze the GUI thread (/home is an autofs trigger)
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override
    {
        if (m_showHidden) {
            return true;
        }
        auto *files = qobject_cast<QFileSystemModel *>(sourceModel());
        if (!files) {
            return true;
        }
        const QModelIndex index = files->index(row, 0, parent);
        if (!files->fileInfo(index).isHidden()) {
            return true;
        }
        const QString folder = files->filePath(index);
        return m_current == folder || m_current.startsWith(folder + QLatin1Char('/'));
    }

private:
    // @MX:NOTE: [AUTO] beginFilterChange/endFilterChange exist from Qt 6.10 only
    // @MX:REASON: the project minimum is Qt 6.5; same guard as FileProxyModel.cpp
    void refilter()
    {
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
        beginFilterChange();
        endFilterChange();
#else
        invalidateFilter();
#endif
    }

    bool m_showHidden = false;
    QString m_current;
};

constexpr int kChangeDelay = 150;  // ms to wait for the rest of a burst of changes
constexpr int kIconSize = 16;      // the buttons in the row, in logical pixels

QString tr(const char *text)
{
    return QCoreApplication::translate("PaneWidget", text);
}

// "1 folder", "2 folders".
QString counted(int count, const QString &singular, const QString &plural)
{
    return QStringLiteral("%1 %2").arg(count).arg(count == 1 ? singular : plural);
}

// A line of text that gives up its end, with an ellipsis, when there is no
// room. Its length must not decide how wide a pane at least has to be.
class ElidedLabel : public QLabel {
public:
    using QLabel::QLabel;

    QSize minimumSizeHint() const override
    {
        return QSize(40, QLabel::minimumSizeHint().height());
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        const QRect box = contentsRect();
        const QString line = fontMetrics().elidedText(text(), Qt::ElideMiddle, qMax(0, box.width()));
        style()->drawItemText(&painter, box, Qt::AlignVCenter | Qt::AlignLeft, palette(), isEnabled(),
                              line, foregroundRole());
    }
};

// An application or another package looks like a folder, but is started rather than opened.
bool isPackage(const QString &path)
{
    const QFileInfo info(path);
    return info.isDir() && info.isBundle();
}

// The widget a tab drag's mime names: the side button of the dragged tab. The
// bytes are only trusted once the pointer is known to be one of this
// application's widgets, so that a foreign drag carrying the format cannot
// make the pane follow a pointer of its own making.
QWidget *widgetNamedByMime(const QMimeData &mime)
{
    bool ok = false;
    const quintptr named = mime.data(QString::fromLatin1(tabDragFormat)).toULongLong(&ok);
    if (!ok) {
        return nullptr;
    }
    auto *button = reinterpret_cast<QWidget *>(named);
    for (QWidget *widget : QApplication::allWidgets()) {
        if (widget == button) {
            return button;
        }
    }
    return nullptr;
}

// The pane a tab drag came from: the drag's source is the bar of the pane it
// belongs to, and the pane is the bar's parent — a pane is never found
// through a pointer to the pane next door. A drop delivered by hand (a
// test's event) has no source; its mime names the dragged tab's side button,
// and the button's parents walk back to the bar and the pane. Null when
// neither names another pane's bar.
PaneWidget *draggedFrom(const QDropEvent &event)
{
    if (auto *bar = qobject_cast<TabBar *>(event.source())) {
        return qobject_cast<PaneWidget *>(bar->parentWidget());
    }
    if (QWidget *button = widgetNamedByMime(*event.mimeData())) {
        if (auto *bar = qobject_cast<TabBar *>(button->parentWidget())) {
            return qobject_cast<PaneWidget *>(bar->parentWidget());
        }
    }
    return nullptr;
}

}  // namespace

PaneWidget::PaneWidget(Dialogs &dialogs, OperationRunner &runner, QWidget *parent,
                       QMenu *themeMenu, TabBar *tabs)
    : QWidget(parent)
    , m_dialogs(dialogs)
    , m_runner(runner)
    , m_model(new FileModel(this))
    , m_flat(new FlatModel(this))
    , m_proxy(new FileProxyModel(this))
    , m_mark(new QWidget)
    , m_watcher(new QFileSystemWatcher(this))
    , m_changeTimer(new QTimer(this))
    , m_folderTree(Settings::folderTree())
    , m_themeMenu(themeMenu)
{
    m_proxy->setSourceModel(m_model);
    m_proxy->setNaturalOrder(Settings::naturalOrder());
    m_proxy->setFoldersFirst(Settings::foldersFirst());
    m_tabs = tabs;
    buildUi();

    // What other programs do to the folder shows up by itself.
    m_changeTimer->setSingleShot(true);
    m_changeTimer->setInterval(kChangeDelay);
    connect(m_changeTimer, &QTimer::timeout, this, &PaneWidget::refresh);
    connect(m_watcher, &QFileSystemWatcher::directoryChanged, m_changeTimer,
            qOverload<>(&QTimer::start));

    connect(m_tree, &QTreeView::clicked, this, [this](const QModelIndex &index) {
        navigateTo(m_treeModel->filePath(m_treeProxy->mapToSource(index)));
    });
    // A level of the tree arrives after its expansion was asked for; the
    // walk towards the folder shown is finished then.
    connect(m_treeModel, &QFileSystemModel::directoryLoaded, this, [this] {
        if (m_folderTree && !m_treeSyncPath.isEmpty()) {
            syncTree(m_treeSyncPath);
        }
    });
    // @MX:NOTE: [AUTO] the re-sync on layoutChanged is queued: a direct call would touch a model that is signalling
    // @MX:REASON: the proxy relays layoutChanged after the last directoryLoaded and that undoes the scroll to the folder shown
    connect(m_treeProxy, &QSortFilterProxyModel::layoutChanged, this, [this] {
        if (m_folderTree && !m_treeSyncPath.isEmpty()) {
            syncTree(m_treeSyncPath);
        }
    }, Qt::QueuedConnection);
    connect(m_model, &FileModel::listingFinished, this, [this](const QString &folder) {
        syncTree(folder);
        restoreSelection(folder);
        if (m_folderSizes) {
            m_model->requestFolderSizes();
        }
        m_view->requestVisibleThumbnails();
        updateStatus();
    });
    connect(m_model, &FileModel::listingFailed, this, &PaneWidget::updateStatus);
    connect(m_flat, &FileModel::listingFinished, this, [this](const QString &) {
        if (m_flatKind == FlatKind::None) {
            return;
        }
        if (!m_flatCursor.isEmpty()) {
            m_view->setCurrentPath(m_flatCursor);
        }
        if (!m_flatMarks.isEmpty()) {
            m_view->setMarkedPaths(m_flatMarks);
        }
        m_flatCursor.clear();
        m_flatMarks.clear();
        updateStatus();
    });
    connect(m_flat, &FileModel::listingFailed, this, [this](const QString &, const QString &) {
        if (m_flatKind == FlatKind::Basket) {
        m_flatCursor = m_view->currentPath();
        m_flatMarks = m_view->selectedPaths();
        emit basketRefreshRequested();
        return;
    }
    if (m_flatKind != FlatKind::None) {
            updateStatus();
        }
    });
    // Marking a folder computes its size, whether or not the column is shown.
    connect(m_view, &FileView::sizeRequested, m_model, &FileModel::requestSizeFor);
    connect(m_proxy, &QAbstractItemModel::rowsInserted, this, &PaneWidget::updateStatus);
    connect(m_proxy, &QAbstractItemModel::rowsRemoved, this, &PaneWidget::updateStatus);

    // Any click in the pane makes it the one the shortcuts act on.
    for (QWidget *child : findChildren<QWidget *>()) {
        child->installEventFilter(this);
    }
}

void PaneWidget::buildUi()
{
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // The line over the tabs marks the pane the shortcuts act on.
    m_mark->setObjectName("paneMark");
    m_mark->setFixedHeight(2);
    m_mark->setProperty("active", false);
    layout->addWidget(m_mark);

    // The tabs
    if (!m_tabs) {
        m_tabs = new TabBar;
    }
    auto *tabRow = new QHBoxLayout;
    tabRow->setContentsMargins(0, 0, 0, 0);
    tabRow->setSpacing(0);
    m_tabs->setTabsClosable(false);
    m_tabs->setMovable(true);
    m_tabs->setExpanding(false);
    m_tabs->setElideMode(Qt::ElideMiddle);
    m_tabs->setUsesScrollButtons(true);
    m_tabs->setDocumentMode(true);
    m_tabs->setFocusPolicy(Qt::ClickFocus);
    tabRow->addWidget(m_tabs, 1);
    // A drop site for one thing only: a tab dragged in from the pane next
    // door. The file list and the bar take their own drops.
    setAcceptDrops(true);
    auto *add = new QToolButton;
    m_newTabButton = add;
    add->setObjectName("newTabButton");
    Icons::setIcon(add, "plus");
    add->setIconSize(QSize(kIconSize, kIconSize));  // alone, a button would take the style's smaller size
    add->setToolTip(tr("New tab (Ctrl+T)"));
    add->setFocusPolicy(Qt::TabFocus);
    tabRow->addWidget(add);
    layout->addLayout(tabRow);

    // The path
    m_path = new PathBar;
    layout->addWidget(m_path);

    // The buttons. A tool bar gives what doesn't fit to a menu at its end,
    // so the row doesn't decide how wide a pane has to be.
    m_toolbar = new QToolBar;
    m_toolbar->setObjectName("paneToolBar");
    m_toolbar->setMovable(false);
    m_toolbar->setFloatable(false);
    m_toolbar->setFocusPolicy(Qt::NoFocus);  // its buttons are reached by Tab, it isn't a stop of its own
    m_toolbar->setIconSize(QSize(kIconSize, kIconSize));
    m_toolbar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    m_toolbar->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_toolbar, &QToolBar::customContextMenuRequested, this, [this](const QPoint &pos) {
        emit toolBarMenuRequested(m_toolbar->mapToGlobal(pos));
    });

    m_openAction = new QAction(tr("Open"), this);
    Icons::setIcon(m_openAction, "folder-open");
    m_terminalAction = new QAction(tr("Terminal"), this);
    m_terminalAction->setToolTip(tr("Open a terminal in this folder"));
    Icons::setIcon(m_terminalAction, "terminal");
    addButton(m_openAction, nullptr, &PaneWidget::hasCursor);
    addButton(m_terminalAction, nullptr, nullptr);


    auto *row = new QHBoxLayout;
    row->setContentsMargins(4, 2, 4, 2);
    row->setSpacing(6);
    row->addWidget(m_toolbar, 1);
    m_filter = new QLineEdit;
    m_filter->setObjectName("filter");
    m_filter->setPlaceholderText(tr("Filter (Ctrl+F)"));
    m_filter->setClearButtonEnabled(true);
    m_filter->setMinimumWidth(110);
    m_filter->setMaximumWidth(240);
    m_filter->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    row->addWidget(m_filter);
    layout->addLayout(row);

    // The tree of folders beside the files: hidden until it is asked for.
    m_split = new QSplitter(Qt::Horizontal);
    m_split->setChildrenCollapsible(false);
    m_tree = new QTreeView;
    m_tree->setObjectName("folderTree");
    m_tree->setHeaderHidden(true);
    m_tree->setFocusPolicy(Qt::NoFocus);  // the keys belong to the file list
    // Names only, at the model level: a one-column QFileSystemModel, so no
    // size, type or date column exists to come back on any platform. Hidden
    // folders are in it always: the tree could not follow a folder below
    // one of them otherwise. The proxy in front decides which rows show.
    m_treeModel = new FolderTreeModel(m_tree);
    m_treeModel->setRootPath(QDir::rootPath());
    m_treeModel->setFilter(QDir::AllDirs | QDir::NoDotAndDotDot | QDir::Hidden);
    m_treeProxy = new FolderTreeProxy(m_tree);
    m_treeProxy->setSourceModel(m_treeModel);
    static_cast<FolderTreeProxy *>(m_treeProxy)->setShowHidden(Settings::showHidden());
    m_tree->setModel(m_treeProxy);
    m_tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    // Without a root index the tree shows the model's pseudo-root and the
    // drives instead of the contents of the disk.
    m_tree->setRootIndex(m_treeProxy->mapFromSource(m_treeModel->index(QDir::rootPath())));
    m_split->addWidget(m_tree);
    m_thumbnailsProvider = new ThumbnailProvider(ThumbnailStore::shared(), this);
    m_view = new FileView;
    m_view->setFileModel(m_proxy);
    m_view->setThumbnailProvider(m_thumbnailsProvider);
    m_split->addWidget(m_view);
    m_split->setStretchFactor(0, 0);
    m_split->setStretchFactor(1, 1);
    m_split->setSizes({220, 400});
    m_tree->setVisible(m_folderTree);
    layout->addWidget(m_split, 1);

    // The status line
    m_status = new ElidedLabel;
    m_status->setObjectName("paneStatus");
    m_status->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_status->setContentsMargins(6, 3, 6, 4);
    layout->addWidget(m_status);

    // Tabs
    connect(m_tabs, &QTabBar::currentChanged, this, [this](int index) {
        if (index < 0 || index >= m_tabList.size()) {
            return;
        }
        rememberSelection();
        m_selectNext.clear();
        m_lastCursorPath.clear();
        m_lastCursorRow = -1;
        m_reloading = false;
        loadTab();
        emit stateChanged();
    });
    connect(m_tabs, &QTabBar::tabCloseRequested, this, &PaneWidget::closeTab);
    connect(m_tabs, &TabBar::tabContextMenuRequested, this, &PaneWidget::showTabMenu);
    connect(m_tabs, &TabBar::filesDropped, this, &PaneWidget::droppedOnTab);
    // A drag held over a tab long enough switches to it; the active pane is
    // not touched.
    connect(m_tabs, &TabBar::hoverSwitch, m_tabs, &QTabBar::setCurrentIndex);
    connect(m_tabs, &QTabBar::tabBarDoubleClicked, this, &PaneWidget::renameTab);
    connect(m_tabs, &QTabBar::tabMoved, this, [this](int from, int to) {
        m_tabList.move(from, to);
        emit stateChanged();
    });
    connect(add, &QToolButton::clicked, this, [this] { addTab(); });

    // The path and the filter
    connect(m_path, &PathBar::pathChosen, this, &PaneWidget::navigateTo);
    connect(m_filter, &QLineEdit::textChanged, m_proxy, &FileProxyModel::setFilterText);

    // The files
    connect(m_view, &FileView::openRequested, this, [this](const QModelIndex &index) {
        if (!showsTheFoldersRows()) {
            return;  // a row of the folder before, still on screen
        }
        const QString path = index.data(FileModel::PathRole).toString();
        // A package, an application mostly, is started; a folder is opened.
        if (isPackage(path)) {
            Shell::open(path);
        } else if (index.data(FileModel::IsDirRole).toBool()) {
            navigateTo(path);
        } else {
            Shell::open(path);
        }
    });
    connect(m_view, &FileView::upRequested, this, &PaneWidget::goUp);
    // Esc in the list ends a cut; a copy is left for the next paste.
    connect(m_view, &FileView::escapePressed, this, [this] {
        if (m_flatKind == FlatKind::Basket) {
        m_flatCursor = m_view->currentPath();
        m_flatMarks = m_view->selectedPaths();
        emit basketRefreshRequested();
        return;
    }
    if (m_flatKind != FlatKind::None) {
            endFlat();
            return;
        }
        if (m_clipboard && m_clipboard->isCut()) {
            m_clipboard->clear();
        }
    });
    connect(m_view, &FileView::contextMenuRequested, this, &PaneWidget::showContextMenu);
    connect(m_view, &FileView::dropped, this, &PaneWidget::dropped);
    connect(m_view, &FileView::springLoadRequested, this, &PaneWidget::navigateTo);
    connect(m_view, &FileView::activated, this, [this] {
        setActive(true);
        emit activated(this);
    });
    // The view's own signals, not its selection model's: the selection model
    // is swapped with the look, and a connection to it would die with the
    // switch.
    connect(m_view, &FileView::selectionChanged, this, &PaneWidget::updateStatus);
    connect(m_view, &FileView::cursorChanged, this, &PaneWidget::updateStatus);

    // The pane's own two
    connect(m_openAction, &QAction::triggered, this, &PaneWidget::openCursor);
    connect(m_terminalAction, &QAction::triggered, this, &PaneWidget::openTerminalHere);
}

QString PaneWidget::directory() const
{
    return tab().path;
}

// Until the listing of the folder gone to arrives, the table still shows the
// rows of the folder before. They are kept on screen so that it doesn't go
// blank, but nothing may be done to them.
bool PaneWidget::showsTheFoldersRows() const
{
    return m_model->listedPath() == directory();
}

QStringList PaneWidget::selectedPaths() const
{
    return showsTheFoldersRows() ? m_view->selectedPaths() : QStringList();
}

QString PaneWidget::cursorPath() const
{
    return showsTheFoldersRows() ? m_view->currentPath() : QString();
}

QStringList PaneWidget::tabPaths() const
{
    QStringList paths;
    for (const Tab &entry : m_tabList) {
        paths.append(entry.path);
    }
    return paths;
}

QVector<PaneWidget::TabState> PaneWidget::tabStates() const
{
    QVector<TabState> states;
    states.reserve(m_tabList.size());
    for (const Tab &entry : m_tabList) {
        // The name as it is stored: an empty one is derived from the folder
        // again by whoever shows the tab next.
        states.append(TabState {entry.path, entry.title});
    }
    return states;
}

QVector<PaneWidget::TabFlags> PaneWidget::tabFlags() const
{
    QVector<TabFlags> flags;
    flags.reserve(m_tabList.size());
    for (const Tab &entry : m_tabList) {
        flags.append(TabFlags {entry.locked, entry.kept});
    }
    return flags;
}

// Index for index; what is past the tabs' end is ignored, and a tab without
// an entry stays as it is.
void PaneWidget::setTabFlags(const QVector<TabFlags> &flags)
{
    const int count = qMin(flags.size(), m_tabList.size());
    for (int index = 0; index < count; ++index) {
        setTabLocked(index, flags.at(index).locked);
        setTabKept(index, flags.at(index).kept);
    }
}

bool PaneWidget::canGoBack() const
{
    return tab().position > 0;
}

bool PaneWidget::canGoForward() const
{
    return tab().position >= 0 && tab().position + 1 < tab().history.size();
}

bool PaneWidget::showsHidden() const
{
    return m_proxy->showHidden();
}

// The theme menu under one button: pick, and the whole app follows. The
// tool bar is cleared and rebuilt by setActions, so the button is made
// again with it.
void PaneWidget::addThemeButton(const QString &id)
{
    if (!m_themeMenu) {
        return;
    }
    auto *themeButton = new QToolButton;
    themeButton->setToolTip(tr("Theme"));
    themeButton->setFocusPolicy(Qt::NoFocus);
    themeButton->setPopupMode(QToolButton::InstantPopup);
    themeButton->setMenu(m_themeMenu);
    Icons::setIcon(themeButton, "sun-moon");
    QAction *action = m_toolbar->addWidget(themeButton);
    if (!id.isEmpty()) {
        action->setProperty("barId", id);
    }
}

// @MX:ANCHOR: [SPEC-BARS-001]
// @MX:REASON: Single resolve rule for both toolbar and context menu: empty stored list means nothing shown, unknown ids dropped, duplicates collapsed, never-seen ids placed after their default predecessor.
QVector<QString> PaneWidget::resolveOrder(const QVector<QString> &defaults,
                                          const QStringList &stored)
{
    if (stored.isEmpty()) {
        return {};
    }
    QSet<QString> known;
    known.reserve(defaults.size());
    for (const QString &id : defaults) {
        known.insert(id);
    }

    QVector<QString> placed;
    placed.reserve(defaults.size());
    QSet<QString> seen;
    for (const QString &id : stored) {
        if (known.contains(id) && !seen.contains(id)) {
            placed.append(id);
            seen.insert(id);
        }
    }

    for (int i = 0; i < defaults.size(); ++i) {
        const QString &id = defaults[i];
        if (seen.contains(id)) {
            continue;
        }
        int insertPos = 0;
        for (int j = i - 1; j >= 0; --j) {
            const int idx = placed.indexOf(defaults[j]);
            if (idx >= 0) {
                insertPos = idx + 1;
                break;
            }
        }
        placed.insert(insertPos, id);
        seen.insert(id);
    }
    return placed;
}

void PaneWidget::setActions(const QList<Item> &defaults)
{
    QVector<QString> order;
    if (Settings::hasToolBarButtons()) {
        QVector<QString> defaultIds;
        defaultIds.reserve(defaults.size());
        for (const Item &item : defaults) {
            defaultIds.append(item.id);
        }
        order = resolveOrder(defaultIds, Settings::toolBarButtons());
    } else {
        order.reserve(defaults.size());
        for (const Item &item : defaults) {
            order.append(item.id);
        }
    }
    applyToolBar(defaults, order);
}

void PaneWidget::setActions(const QList<Item> &defaults, const QStringList &stored)
{
    QVector<QString> defaultIds;
    defaultIds.reserve(defaults.size());
    for (const Item &item : defaults) {
        defaultIds.append(item.id);
    }
    applyToolBar(defaults, resolveOrder(defaultIds, stored));
}

void PaneWidget::applyToolBar(const QList<Item> &defaults, const QVector<QString> &order)
{
    // The row is made anew; this pane's versions of the window's actions go with it.
    for (const Placed &placed : m_buttons) {
        if (placed.window) {
            placed.action->deleteLater();
        }
    }
    m_toolbar->clear();
    m_buttons.clear();

    QHash<QString, Item> byId;
    byId.reserve(defaults.size());
    for (const Item &item : defaults) {
        byId.insert(item.id, item);
    }

    for (const QString &id : order) {
        const auto it = byId.constFind(id);
        if (it == byId.constEnd()) {
            continue;
        }
        const Item &item = it.value();
        if (item.kind == Item::Separator) {
            QAction *sep = m_toolbar->addSeparator();
            sep->setProperty("barId", item.id);
        } else if (item.kind == Item::ThemeMenu) {
            addThemeButton(item.id);
        } else if (item.id == QLatin1String("pane.open")) {
            addButton(m_openAction, nullptr, &PaneWidget::hasCursor, item.id);
        } else if (item.id == QLatin1String("pane.terminal")) {
            addButton(m_terminalAction, nullptr, nullptr, item.id);
        } else if (item.action) {
            addButton(ownAction(item.action), item.action, item.ready, item.id);
        }
    }
    updateActions();
}

void PaneWidget::addButton(QAction *action, QAction *window, Ready ready, const QString &id)
{
    m_toolbar->addAction(action);
    // @MX:NOTE: [SPEC-BARS-001] Lookup seam for tests and dialog; lives on the placed/mirror action, never on the window's action.
    if (!id.isEmpty()) {
        action->setProperty("barId", id);
    }
    m_buttons.append({action, window, ready});
    // The tool bar makes the button for an action when it is first asked for.
    QWidget *button = m_toolbar->widgetForAction(action);
    // The keys belong to the file list; a button that keeps focus would
    // stand between Space and the row under the cursor.
    button->setFocusPolicy(Qt::NoFocus);
    button->installEventFilter(this);
}

QAction *PaneWidget::ownAction(QAction *action)
{
    // The same to look at as the window's action, and under the same icon, so
    // that a new theme finds this one too.
    auto *own = new QAction(this);
    own->setText(action->text());
    own->setToolTip(action->toolTip());
    own->setCheckable(action->isCheckable());
    Icons::setIcon(own, Icons::nameOf(action));
    connect(action, &QAction::changed, own, [own, action] {
        own->setToolTip(action->toolTip());
    });
    connect(own, &QAction::triggered, this, [this, action] {
        // The window's action goes by the pane that was used last: this one, from now on.
        setActive(true);
        emit activated(this);
        action->trigger();
        updateActions();
    });
    return own;
}

QToolButton *PaneWidget::buttonFor(const QAction *action) const
{
    for (const Placed &placed : m_buttons) {
        if (placed.window == action) {
            return qobject_cast<QToolButton *>(m_toolbar->widgetForAction(placed.action));
        }
    }
    return nullptr;
}

void PaneWidget::updateActions()
{
    for (const Placed &placed : m_buttons) {
        const bool ready = placed.ready ? (this->*placed.ready)() : true;
        if (placed.action->isCheckable()) {
            placed.action->setChecked(ready);
        } else {
            placed.action->setEnabled(ready);
        }
    }
}

void PaneWidget::setMenuItems(const QList<Item> &defaults)
{
    m_menuItems = defaults;
}

void PaneWidget::setFileClipboard(FileClipboard *clipboard)
{
    if (m_clipboard) {
        disconnect(m_clipboard, nullptr, this, nullptr);
    }
    m_clipboard = clipboard;
    if (m_clipboard) {
        connect(m_clipboard, &FileClipboard::changed, this, &PaneWidget::clipboardChanged);
    }
    clipboardChanged();
}

void PaneWidget::setUndoJournal(UndoJournal *journal)
{
    m_undoJournal = journal;
}

void PaneWidget::setClipboardHistory(ClipboardHistory *history)
{
    m_history = history;
}

QList<PaneWidget::Item> PaneWidget::fullMenuItems() const
{
    QList<Item> all;
    all.reserve(m_menuItems.size() + 3);
    all.append({QStringLiteral("ctx.open"), m_openAction, nullptr, Item::Button});
    all.append(m_menuItems);
    all.append({QStringLiteral("ctx.sep"), nullptr, nullptr, Item::Separator});
    all.append({QStringLiteral("ctx.terminal"), m_terminalAction, nullptr, Item::Button});
    return all;
}

void PaneWidget::fillContextMenu(QMenu *menu)
{
    for (const Item &item : fullMenuItems()) {
        if (item.kind == Item::Separator) {
            menu->addSeparator();
        } else if (item.action) {
            menu->addAction(item.action);
        }
    }
}

void PaneWidget::fillShownContextMenu(QMenu *menu)
{
    if (Settings::hasContextMenuItems()) {
        fillShownContextMenu(menu, Settings::contextMenuItems());
        return;
    }
    fillContextMenu(menu);
    menu->addSeparator();
    menu->addAction(tr("Customize context menu…"), this, &PaneWidget::customizeContextMenuRequested);
}

void PaneWidget::fillShownContextMenu(QMenu *menu, const QStringList &stored)
{
    const QList<Item> defaults = fullMenuItems();
    QVector<QString> defaultIds;
    defaultIds.reserve(defaults.size());
    QHash<QString, Item> byId;
    byId.reserve(defaults.size());
    for (const Item &item : defaults) {
        defaultIds.append(item.id);
        byId.insert(item.id, item);
    }

    const QVector<QString> order = resolveOrder(defaultIds, stored);
    for (const QString &id : order) {
        const auto it = byId.constFind(id);
        if (it == byId.constEnd()) {
            continue;
        }
        const Item &item = it.value();
        if (item.kind == Item::Separator) {
            menu->addSeparator();
        } else if (item.action) {
            menu->addAction(item.action);
        }
    }
    menu->addSeparator();
    menu->addAction(tr("Customize context menu…"), this, &PaneWidget::customizeContextMenuRequested);
}

void PaneWidget::fillToolBarMenu(QMenu *menu)
{
    menu->addAction(tr("Customize tool bar…"), this, &PaneWidget::customizeToolBarRequested);
}

void PaneWidget::nextTab()
{
    const int count = m_tabs->count();
    if (count > 1) {
        m_tabs->setCurrentIndex((m_tabs->currentIndex() + 1) % count);
    }
}

void PaneWidget::previousTab()
{
    const int count = m_tabs->count();
    if (count > 1) {
        m_tabs->setCurrentIndex((m_tabs->currentIndex() - 1 + count) % count);
    }
}

void PaneWidget::closeCurrentTab()
{
    closeTab(m_tabs->currentIndex());
}

void PaneWidget::setActive(bool active)
{
    if (m_active == active) {
        return;
    }
    m_active = active;
    // Only the line is restyled: the style sheet has rules for its "active"
    // property. Restyling the whole pane would reset the colors its children
    // inherit.
    m_mark->setProperty("active", active);
    m_mark->style()->unpolish(m_mark);
    m_mark->style()->polish(m_mark);
    m_mark->update();

    // The selection of the active pane is shown in full; the other pane's is fainter.
    m_view->setProperty("active", active);
    m_view->style()->unpolish(m_view);
    m_view->style()->polish(m_view);
    m_view->viewport()->update();
}

void PaneWidget::setFocusToFiles()
{
    m_view->setFocus(Qt::OtherFocusReason);
}

bool PaneWidget::eventFilter(QObject *watched, QEvent *event)
{
    const QEvent::Type type = event->type();
    if (!m_active && (type == QEvent::MouseButtonPress || type == QEvent::FocusIn
                      || type == QEvent::Wheel)) {
        setActive(true);
        emit activated(this);
    }
    return QWidget::eventFilter(watched, event);
}

PaneWidget::Tab &PaneWidget::tab()
{
    static Tab nowhere;  // before there is a tab
    const int index = m_tabs->currentIndex();
    return index >= 0 && index < m_tabList.size() ? m_tabList[index] : nowhere;
}

const PaneWidget::Tab &PaneWidget::tab() const
{
    static const Tab nowhere;
    const int index = m_tabs->currentIndex();
    return index >= 0 && index < m_tabList.size() ? m_tabList.at(index) : nowhere;
}

QString PaneWidget::tabTitle(int index) const
{
    const Tab &entry = m_tabList.at(index);
    if (!entry.title.isEmpty()) {
        return entry.title;
    }
    // The folder's name; the root of a volume goes by the volume's name.
    const QString name = QDir(entry.path).dirName();
    return name.isEmpty() ? Shell::volumeName(entry.path) : name;
}

// @MX:NOTE: [SPEC-TABS-001] one road to a new bar entry: addTab and the reopen of a closed tab go
// through insertTab, and setTabStates' rebuild uses the same createTab core, so every tab made
// anywhere carries the close button and, where the tab is locked or kept, the lock and the pin.
void PaneWidget::insertTab(int index, const QString &path, const QString &title,
                           const QString &select)
{
    rememberSelection();
    Tab created;
    created.path = Sftp::SftpPath::isSftpPath(path)
                       ? Sftp::SftpPath::parse(path).toString()
                       : QDir::cleanPath(path.isEmpty() ? directory() : path);
    if (created.path.isEmpty()) {
        created.path = QDir::homePath();
    }
    // A file: its folder is shown, with the file selected.
    QFileInfo info(created.path);
    if (info.isFile()) {
        m_selectNext = created.path;
        created.path = QDir::cleanPath(info.absolutePath());
    }
    created.title = title;
    created.history = {created.path};
    created.position = 0;

    const QSignalBlocker block(m_tabs);
    createTab(qBound(0, index, m_tabList.size()), created);
    m_tabs->setCurrentIndex(qBound(0, index, m_tabList.size() - 1));
    // The file to select survives the blocked currentChanged.
    if (!select.isEmpty()) {
        m_selectNext = select;
    }
    // currentChanged was blocked on purpose: the tab is loaded here, once.
    m_lastCursorPath.clear();
    m_lastCursorRow = -1;
    m_reloading = false;
    loadTab();
    emit stateChanged();
}

void PaneWidget::addTab(const QString &path)
{
    insertTab(m_tabList.size(), path);
}

void PaneWidget::createTab(int index, const Tab &created)
{
    m_tabList.insert(index, created);
    const int at = m_tabs->insertTab(index, tabTitle(index));
    m_tabs->setTabToolTip(at, created.path);
    m_tabs->setTabButton(at, QTabBar::RightSide, created.kept ? pinButton() : closeButton());
    if (created.locked) {
        m_tabs->setTabButton(at, QTabBar::LeftSide, lockButton());
    }
}

// The "×" of a tab. It finds its own tab when clicked, so that moving tabs
// doesn't move the closing to another one.
QToolButton *PaneWidget::closeButton()
{
    auto *close = new QToolButton(m_tabs);
    close->setObjectName("tabClose");
    close->setText(QStringLiteral("\u00d7"));
    close->setAutoRaise(true);
    close->setFixedSize(16, 16);
    close->setFocusPolicy(Qt::NoFocus);
    const auto updateCloseTip = [close, action = m_closeTabAction] {
        const QString key = (action && !action->shortcuts().isEmpty())
            ? action->shortcuts().first().toString()
            : QStringLiteral("Ctrl+W");
        close->setToolTip(tr("Close tab (%1)").arg(key));
    };
    updateCloseTip();
    if (m_closeTabAction) {
        connect(m_closeTabAction, &QAction::changed, close, updateCloseTip);
    }
    connect(close, &QToolButton::clicked, this, [this, close] {
        for (int index = 0; index < m_tabs->count(); ++index) {
            if (m_tabs->tabButton(index, QTabBar::RightSide) == close) {
                closeTab(index);
                return;
            }
        }
    });
    return close;
}

// The lock of a locked tab, on the tab's left side. The menu unticks it;
// the button only shows the state.
QToolButton *PaneWidget::lockButton()
{
    auto *lock = new QToolButton(m_tabs);
    lock->setObjectName("tabLock");
    lock->setAutoRaise(true);
    lock->setFixedSize(16, 16);
    lock->setFocusPolicy(Qt::NoFocus);
    lock->setToolTip(tr("Locked to this folder"));
    Icons::setIcon(lock, "lock");
    return lock;
}

// The pin of a kept tab, where the "×" stands. Clicking it unticks keep
// open; like the "×", it finds its own tab when clicked.
QToolButton *PaneWidget::pinButton()
{
    auto *pin = new QToolButton(m_tabs);
    pin->setObjectName("tabPin");
    pin->setAutoRaise(true);
    pin->setFixedSize(16, 16);
    pin->setFocusPolicy(Qt::NoFocus);
    pin->setToolTip(tr("Kept open: click to allow closing"));
    Icons::setIcon(pin, "pin");
    connect(pin, &QToolButton::clicked, this, [this, pin] {
        for (int index = 0; index < m_tabs->count(); ++index) {
            if (m_tabs->tabButton(index, QTabBar::RightSide) == pin) {
                setTabKept(index, false);
                return;
            }
        }
    });
    return pin;
}

// Locks a tab to the folder it shows, or unlocks it. Locking cuts the
// history down to that one folder, so Back and Forward have nothing to
// offer; unlocking keeps the tab where it is and records again from there.
void PaneWidget::setTabLocked(int index, bool locked)
{
    if (index < 0 || index >= m_tabList.size()) {
        return;
    }
    Tab &entry = m_tabList[index];
    if (entry.locked == locked) {
        return;
    }
    entry.locked = locked;
    if (locked) {
        // The lock is to the folder shown: one history entry, no way back or
        // forward, until the tab is unlocked.
        entry.history = {entry.path};
        entry.position = 0;
    }
    // The bar keeps the widget it replaces alive; this one is done with.
    QWidget *old = m_tabs->tabButton(index, QTabBar::LeftSide);
    m_tabs->setTabButton(index, QTabBar::LeftSide, locked ? lockButton() : nullptr);
    if (old) {
        old->deleteLater();
    }
    emit stateChanged();
}

// Keeps a tab open: the pin takes the "×"'s place on the right side, and
// closeTab refuses the tab until the pin is clicked or the menu unticks it.
void PaneWidget::setTabKept(int index, bool kept)
{
    if (index < 0 || index >= m_tabList.size()) {
        return;
    }
    Tab &entry = m_tabList[index];
    if (entry.kept == kept) {
        return;
    }
    entry.kept = kept;
    QWidget *old = m_tabs->tabButton(index, QTabBar::RightSide);
    m_tabs->setTabButton(index, QTabBar::RightSide, kept ? pinButton() : closeButton());
    if (old) {
        old->deleteLater();
    }
    emit stateChanged();
}

bool PaneWidget::isTabLocked(int index) const
{
    return index >= 0 && index < m_tabList.size() && m_tabList.at(index).locked;
}

bool PaneWidget::isTabKept(int index) const
{
    return index >= 0 && index < m_tabList.size() && m_tabList.at(index).kept;
}

void PaneWidget::closeTab(int index)
{
    // The last tab stays: a pane always shows a folder.
    if (index < 0 || index >= m_tabList.size() || m_tabList.size() < 2) {
        return;
    }
    // A kept tab is not closed, silently: the pin on the tab says why.
    if (m_tabList.at(index).kept) {
        return;
    }
    // Remembered for "Reopen closed tab", newest last, ten deep.
    const Tab &gone = m_tabList.at(index);
    m_closed.append({gone.path, gone.title, gone.locked, gone.kept});
    while (m_closed.size() > 10) {
        m_closed.removeFirst();
    }
    const bool current = index == m_tabs->currentIndex();
    m_tabList.removeAt(index);
    {
        const QSignalBlocker block(m_tabs);
        m_tabs->removeTab(index);
    }
    if (current) {
        m_selectNext.clear();
        m_lastCursorPath.clear();
        m_lastCursorRow = -1;
        m_reloading = false;
        loadTab();
    }
    emit stateChanged();
}

// @MX:NOTE: [SPEC-WORK-001] one rebuild, one loadTab(), one explicit stateChanged() on purpose: composing the
// replace from addTab would reload and emit per tab and leave the pane on its last tab. The bar's signals are
// blocked during the rebuild, as addTab's are.
void PaneWidget::setTabStates(const QVector<TabState> &tabs)
{
    // The last tab stays: a pane always shows a folder.
    if (tabs.isEmpty()) {
        return;
    }
    // The pane leaves every folder it showed: as navigateTo does for the one
    // folder it leaves, their marks are dropped — coming back, nothing is
    // marked until it is marked again, and the cursor comes back just the same.
    rememberSelection(false);
    for (const Tab &entry : m_tabList) {
        m_remembered[entry.path].selected = QStringList();
    }
    QList<Tab> replaced;
    replaced.reserve(tabs.size());
    for (const TabState &state : tabs) {
        Tab created;
        created.path = QDir::cleanPath(state.path);
        created.title = state.title;
        created.history = {created.path};
        created.position = 0;
        replaced.append(created);
    }

    const QSignalBlocker block(m_tabs);
    while (m_tabs->count() > 0) {
        m_tabs->removeTab(m_tabs->count() - 1);
    }
    m_tabList.clear();
    for (int index = 0; index < replaced.size(); ++index) {
        createTab(index, replaced.at(index));
    }
    // The first stored tab is current after an apply, not the last.
    m_tabs->setCurrentIndex(0);
    // currentChanged was blocked on purpose: the tab is loaded here, once.
    m_selectNext.clear();
    m_lastCursorRow = -1;
    m_reloading = false;
    loadTab();
    emit stateChanged();
}

void PaneWidget::renameTab(int index)
{
    if (index < 0 || index >= m_tabList.size()) {
        return;
    }
    const std::optional<QString> title =
            m_dialogs.askText(tr("Name the tab"), tr("Name of the tab (empty: the folder's name):"),
                              m_tabList.at(index).title);
    if (!title) {
        return;
    }
    setTabTitle(index, title->trimmed());
}

// @MX:NOTE: [SPEC-SESS-001] the non-asking setter: renameTab asks through the Dialogs seam, this one only
// sets, because the restart restore must stay silent; renameTab delegates its tail here so the store and
// display of a name is one site. The title is stored as given — the caller trims.
void PaneWidget::setTabTitle(int index, const QString &title)
{
    if (index < 0 || index >= m_tabList.size()) {
        return;
    }
    m_tabList[index].title = title;
    m_tabs->setTabText(index, tabTitle(index));
    emit stateChanged();
}

// From the top down, so an index stays an index while the tabs before it
// close; a kept tab refuses itself, and the current one is not asked.
void PaneWidget::closeOtherTabs()
{
    const int current = m_tabs->currentIndex();
    for (int index = m_tabList.size() - 1; index >= 0; --index) {
        if (index != current) {
            closeTab(index);
        }
    }
}

bool PaneWidget::canReopenClosedTab() const
{
    return !m_closed.isEmpty();
}

// The last tab closed in this pane comes back right after the current one,
// with its folder, name and ticks, and becomes current. The folder is not
// tested for existence — a restart opens what was open the same way.
void PaneWidget::reopenClosedTab()
{
    if (m_closed.isEmpty()) {
        return;
    }
    const ClosedTab back = m_closed.takeLast();
    const int index = qBound(0, m_tabs->currentIndex() + 1, m_tabList.size());
    insertTab(index, back.path, back.title);
    setTabLocked(index, back.locked);
    setTabKept(index, back.kept);
}

// For a drop of one of this pane's tabs on the pane next door.
// @MX:NOTE: [SPEC-TABS-001] the tab is found here by its close or pin button, not by the index the
// drag started with: the bar's own move shifts tabs while the pointer is still inside, and the
// button names the tab wherever it stands now
std::optional<PaneWidget::HandedTab> PaneWidget::handOverTab(QWidget *button, Qt::DropAction action)
{
    int index = -1;
    for (int i = 0; i < m_tabList.size(); ++i) {
        if (m_tabs->tabButton(i, QTabBar::RightSide) == button
            || m_tabs->tabButton(i, QTabBar::LeftSide) == button) {
            index = i;
            break;
        }
    }
    if (index < 0) {
        return std::nullopt;
    }
    const bool move = action == Qt::MoveAction;
    // The last tab stays: a pane always shows a folder. A copy is welcome.
    if (move && m_tabList.size() < 2) {
        return std::nullopt;
    }
    const Tab &entry = m_tabList.at(index);
    HandedTab handed;
    handed.path = entry.path;
    handed.title = entry.title;
    handed.locked = entry.locked;
    handed.kept = entry.kept;
    if (move) {
        handed.history = entry.history;
        handed.position = entry.position;
        const bool current = index == m_tabs->currentIndex();
        m_tabList.removeAt(index);
        {
            const QSignalBlocker block(m_tabs);
            m_tabs->removeTab(index);
        }
        if (current) {
            m_selectNext.clear();
            m_lastCursorRow = -1;
            m_reloading = false;
            loadTab();
        }
        emit stateChanged();
    } else {
        // A copy starts fresh: its history is the folder alone.
        handed.history = {entry.path};
        handed.position = 0;
    }
    return handed;
}

// A tab handed over by the pane next door comes in here, at `index`, current,
// with the folder, name, history and ticks it carried.
void PaneWidget::receiveTab(int index, const HandedTab &handed)
{
    insertTab(index, handed.path, handed.title);
    const int at = m_tabs->currentIndex();
    if (at < 0 || at >= m_tabList.size()) {
        return;
    }
    if (handed.locked != m_tabList.at(at).locked) {
        setTabLocked(at, handed.locked);
    }
    if (handed.kept != m_tabList.at(at).kept) {
        setTabKept(at, handed.kept);
    }
    // insertTab gives the tab a fresh history; a moved tab keeps its own,
    // and a locked one carries the one folder anyway.
    m_tabList[at].history = handed.history;
    m_tabList[at].position = handed.position;
}

// The pane is a drop site for one thing only: a tab dragged in from the pane
// next door. Everything else is refused, and nothing changes.
void PaneWidget::dragEnterEvent(QDragEnterEvent *event)
{
    if (!event->mimeData()->hasFormat(QString::fromLatin1(tabDragFormat)) || !draggedFrom(*event)
        || draggedFrom(*event) == this) {
        event->ignore();
        return;
    }
    event->acceptProposedAction();
}

void PaneWidget::dropEvent(QDropEvent *event)
{
    QWidget *button = widgetNamedByMime(*event->mimeData());
    PaneWidget *from = draggedFrom(*event);
    if (!button || !from || from == this) {
        event->ignore();
        return;
    }
    const auto handed = from->handOverTab(button, event->dropAction());
    if (!handed) {
        event->ignore();
        return;
    }
    // At the tab under the pointer when the drop lands on the bar, else at
    // the end; the tab becomes current there.
    const QPoint at = m_tabs->mapFromGlobal(mapToGlobal(event->position().toPoint()));
    const int index = m_tabs->tabAt(at);
    receiveTab(index < 0 ? m_tabList.size() : index, *handed);
    event->acceptProposedAction();
}

// The tab's menu, built on request. The menu lives until it is closed; it
// is popped up, not exec'd, so it does not hold a nested event loop open.
// A right-click beside the tabs opens nothing.
void PaneWidget::showTabMenu(int index, const QPoint &globalPos)
{
    if (index < 0) {
        return;
    }
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    fillTabMenu(menu, index);
    menu->popup(globalPos);
}

void PaneWidget::fillTabMenu(QMenu *menu, int index)
{
    const bool oneTab = m_tabList.size() < 2;
    menu->addAction(tr("New tab"), this, [this] { addTab(); });
    menu->addAction(tr("Rename…"), this, [this, index] { renameTab(index); });
    QAction *lock = menu->addAction(tr("Lock tab"), this, [this, index] {
        setTabLocked(index, !isTabLocked(index));
    });
    lock->setCheckable(true);
    lock->setChecked(isTabLocked(index));
    QAction *keep = menu->addAction(tr("Keep tab open"), this, [this, index] {
        setTabKept(index, !isTabKept(index));
    });
    keep->setCheckable(true);
    keep->setChecked(isTabKept(index));
    QAction *reopen = menu->addAction(tr("Reopen closed tab"), this, &PaneWidget::reopenClosedTab);
    reopen->setEnabled(canReopenClosedTab());
    menu->addSeparator();
    QAction *close = menu->addAction(tr("Close tab"), this, [this, index] { closeTab(index); });
    // The last tab stays, so the closing commands have nothing to do.
    close->setEnabled(!oneTab);
    QAction *closeOthers =
            menu->addAction(tr("Close other tabs"), this, &PaneWidget::closeOtherTabs);
    closeOthers->setEnabled(!oneTab);
}

void PaneWidget::navigateTo(const QString &path)
{
    if (Sftp::SftpPath::isSftpPath(path)) {
        const auto sp = Sftp::SftpPath::parse(path);
        if (!sp.isValid()) {
            m_dialogs.tell(tr("Invalid SFTP location"),
                           tr("Could not parse SFTP address: %1").arg(path));
            return;
        }
        const QString target = sp.toString();
        if (m_tabList.isEmpty()) {
            addTab(target);
            return;
        }
        showFolder(target);
        return;
    }

    if (Archives::ArchivePath::isArchivePath(path)) {
        const auto ap = Archives::ArchivePath::parse(path);
        const QFileInfo archInfo(ap.archiveFile);
        if (!archInfo.isFile() || !Archives::isBrowsableArchive(ap.archiveFile)) {
            m_dialogs.tell(tr("Can't open that"),
                           tr("%1 isn't a supported archive, or it no longer exists.").arg(ap.archiveFile));
            return;
        }
        const QString target = ap.toString();
        if (m_tabList.isEmpty()) {
            addTab(target);
            return;
        }
        showFolder(target);
        return;
    }

    QFileInfo info(path);
    QString target = QDir::cleanPath(info.absoluteFilePath());
    if (info.isFile()) {
        if (Archives::isBrowsableArchive(target)) {
            target = Archives::ArchivePath::join(target);
            if (m_tabList.isEmpty()) {
                addTab(target);
                return;
            }
            showFolder(target);
            return;
        }
        m_selectNext = target;
        target = QDir::cleanPath(info.absolutePath());
    } else if (!info.isDir()) {
        m_dialogs.tell(tr("Can't open that"),
                       tr("%1 isn't a folder, and isn't there any more.").arg(path));
        return;
    } else if (!info.isReadable()) {
        m_dialogs.tell(tr("No access"), tr("You are not allowed to open %1.").arg(target));
        return;
    }
    if (m_tabList.isEmpty()) {
        addTab(target);
        return;
    }
    showFolder(target);
}

void PaneWidget::showFolder(const QString &folder)
{
    // Leaving the folder drops its marks: coming back, nothing is marked
    // until it is marked again. The cursor comes back just the same.
    rememberSelection(false);
    Tab &current = tab();
    // A tab locked to its folder does not go anywhere: the folder asked for
    // opens in a new, plain tab right after it, which becomes current.
    // @MX:NOTE: [SPEC-TABS-001] the locked tab never leaves its folder; the asked-for one opens beside it
    // @MX:REASON: locking cut the tab's history to the one folder shown (setTabLocked), so Back and Forward
    // cannot leave it either; the file to select is handed to insertTab, because the currentChanged
    // lambda would clear m_selectNext.
    if (current.locked && current.path != folder) {
        insertTab(m_tabs->currentIndex() + 1, folder, QString(), m_selectNext);
        return;
    }
    // The same folder again only reloads it.
    if (current.position < 0 || current.history.at(current.position) != folder) {
        // There is no way forward from here any more.
        while (current.history.size() > current.position + 1) {
            current.history.removeLast();
        }
        current.history.append(folder);
        current.position = current.history.size() - 1;
    }
    current.path = folder;
    m_lastCursorPath.clear();
    m_lastCursorRow = -1;
    m_reloading = false;
    loadTab();
    emit stateChanged();
}

void PaneWidget::loadTab()
{
    if (m_flatKind == FlatKind::Basket) {
        m_flatCursor = m_view->currentPath();
        m_flatMarks = m_view->selectedPaths();
        emit basketRefreshRequested();
        return;
    }
    if (m_flatKind != FlatKind::None) {
        endFlat();
    }
    const QString folder = directory();
    m_path->setPath(folder);
    const int index = m_tabs->currentIndex();
    if (index >= 0 && index < m_tabList.size()) {
        m_tabs->setTabText(index, tabTitle(index));
        m_tabs->setTabToolTip(index, folder);
    }
    const QStringList watched = m_watcher->directories();
    if (!watched.isEmpty()) {
        m_watcher->removePaths(watched);
    }
    if (!folder.isEmpty() && !Archives::ArchivePath::isArchivePath(folder)
        && !Sftp::SftpPath::isSftpPath(folder)) {
        m_watcher->addPath(folder);
    }
    const bool elsewhere = folder != m_model->path();
    m_model->setPath(folder);
    if (elsewhere) {
        // Nothing looks selected, and so nothing looks ready to be worked on.
        m_view->selectionModel()->clear();
    }
    updateStatus();
}

void PaneWidget::goBack()
{
    Tab &current = tab();
    if (current.position <= 0) {
        return;
    }
    rememberSelection();
    --current.position;
    current.path = current.history.at(current.position);
    m_selectNext.clear();
    m_lastCursorPath.clear();
    m_lastCursorRow = -1;
    m_reloading = false;
    loadTab();
    emit stateChanged();
}

void PaneWidget::goForward()
{
    Tab &current = tab();
    if (current.position < 0 || current.position + 1 >= current.history.size()) {
        return;
    }
    rememberSelection();
    ++current.position;
    current.path = current.history.at(current.position);
    m_selectNext.clear();
    m_lastCursorPath.clear();
    m_lastCursorRow = -1;
    m_reloading = false;
    loadTab();
    emit stateChanged();
}

void PaneWidget::goUp()
{
    if (m_flatKind != FlatKind::None) {
        endFlat();
        return;
    }
    const QString folder = directory();
    if (folder.isEmpty()) {
        return;
    }
    if (Sftp::SftpPath::isSftpPath(folder)) {
        const QString parent = Sftp::SftpPath::parentOf(folder);
        if (parent.isEmpty()) {
            return;
        }
        m_selectNext = folder;
        showFolder(parent);
        return;
    }
    if (Archives::ArchivePath::isArchivePath(folder)) {
        const auto ap = Archives::ArchivePath::parse(folder);
        const QString parent = Archives::ArchivePath::parentOf(folder);
        if (parent.isEmpty()) {
            return;
        }
        m_selectNext = ap.innerPath.isEmpty() ? ap.archiveFile : folder;
        showFolder(parent);
        return;
    }
    QDir dir(folder);
    if (!dir.cdUp()) {
        return;  // the root of the volume
    }
    m_selectNext = folder;  // the folder we came out of
    showFolder(QDir::cleanPath(dir.absolutePath()));
}

void PaneWidget::goHome()
{
    navigateTo(QDir::homePath());
}

void PaneWidget::refresh()
{
    if (qEnvironmentVariableIsSet("RC_KEY_PROBE")) {
        qWarning() << "PROBE refresh of" << directory();
    }
    if (directory().isEmpty()) {
        return;
    }
    m_changeTimer->stop();
    // So that the cursor ends up back on the file it was on, when what it was
    // on is gone. By path: the view may show the folder as tiles, whose rows
    // are not the file rows.
    m_lastCursorPath = m_view->currentPath();
    m_lastCursorRow = m_view->currentIndex().row();
    m_reloading = true;
    if (m_flatKind == FlatKind::Basket) {
        m_flatCursor = m_view->currentPath();
        m_flatMarks = m_view->selectedPaths();
        emit basketRefreshRequested();
        return;
    }
    if (m_flatKind != FlatKind::None) {
        m_flatCursor = m_view->currentPath();
        m_flatMarks = m_view->selectedPaths();
        m_flat->reload();
        return;
    }
    rememberSelection();
    m_model->reload();
}

void PaneWidget::rememberSelection(bool keepMarks)
{
    if (m_flatKind == FlatKind::Basket) {
        m_flatCursor = m_view->currentPath();
        m_flatMarks = m_view->selectedPaths();
        emit basketRefreshRequested();
        return;
    }
    if (m_flatKind != FlatKind::None) {
        return;
    }
    const QString folder = m_model->path();
    if (folder.isEmpty()) {
        return;
    }
    // The marks are kept for a reload of the folder itself; going elsewhere
    // leaves them behind, and the folder is remembered with none.
    m_remembered.insert(folder, Selection{m_view->currentPath(),
                                          keepMarks ? m_view->selectedPaths() : QStringList()});
}

void PaneWidget::restoreSelection(const QString &folder)
{
    if (qEnvironmentVariableIsSet("RC_KEY_PROBE")) {
        qWarning() << "PROBE restoreSelection for" << folder;
    }
    // What was asked for, if it is there: the row gets the cursor, and
    // nothing is marked that was not marked.
    if (!m_selectNext.isEmpty()) {
        const QString pick = m_selectNext;
        m_selectNext.clear();
        if (m_proxy->indexForPath(pick).isValid()) {
            m_reloading = false;
            m_lastCursorPath.clear();
            m_lastCursorRow = -1;
            m_view->setCurrentPath(pick);
            m_view->scrollToPath(pick);
            return;
        }
    }

    // What was selected in this folder before, to the extent it still is.
    const Selection saved = m_remembered.value(folder);
    QStringList found;
    for (const QString &path : saved.selected) {
        if (m_proxy->indexForPath(path).isValid()) {
            found.append(path);
        }
    }
    if (!found.isEmpty()) {
        m_view->setMarkedPaths(found);
        const QString cursor = m_proxy->indexForPath(saved.cursor).isValid() ? saved.cursor
                                                                             : found.first();
        m_view->setCurrentPath(cursor);
        m_view->scrollToPath(cursor);
        m_reloading = false;
        m_lastCursorPath.clear();
        m_lastCursorRow = -1;
        return;
    }

    // Nothing is left to bring back. After a change in the folder, the cursor
    // goes to the file it was on; when that file is gone itself, to the row it
    // stood in; in a folder seen for the first time, to the first. The cursor
    // alone: nothing is marked until it is marked.
    QString fallback;
    if (m_reloading && !m_lastCursorPath.isEmpty()
        && m_proxy->indexForPath(m_lastCursorPath).isValid()) {
        fallback = m_lastCursorPath;
    } else if (m_reloading && m_lastCursorRow >= 0) {
        const int row = qMin(m_lastCursorRow, m_proxy->rowCount() - 1);
        if (row >= 0) {
            fallback = m_proxy->index(row, FileModel::NameColumn).data(FileModel::PathRole).toString();
        }
    }
    m_reloading = false;
    m_lastCursorPath.clear();
    m_lastCursorRow = -1;
    if (fallback.isEmpty() && m_proxy->rowCount() > 0) {
        fallback = m_proxy->index(0, FileModel::NameColumn).data(FileModel::PathRole).toString();
    }
    if (!fallback.isEmpty()) {
        m_view->setCurrentPath(fallback);
        m_view->scrollToPath(fallback);
    }
}


void PaneWidget::openCursor()
{
    const QString path = cursorPath();
    if (path.isEmpty()) {
        return;
    }
    if (Sftp::SftpPath::isSftpPath(path)) {
        const int row = m_model->rowOf(path);
        const FileEntry *entry = row >= 0 ? m_model->entry(row) : nullptr;
        if (entry && entry->isDir) {
            navigateTo(path);
        }
        return;
    }
    if (Archives::ArchivePath::isArchivePath(path)) {
        const int row = m_model->rowOf(path);
        const FileEntry *entry = row >= 0 ? m_model->entry(row) : nullptr;
        if (entry && entry->isDir) {
            navigateTo(path);
        }
        return;
    }
    if (isPackage(path)) {
        Shell::open(path);
        return;
    }
    if (QFileInfo(path).isFile() && Archives::isBrowsableArchive(path)) {
        navigateTo(Archives::ArchivePath::join(path));
        return;
    }
    if (QFileInfo(path).isDir()) {
        navigateTo(path);
        return;
    }
    // Files open with their applications: all that are selected.
    for (const QString &selected : selectedPaths()) {
        if (!QFileInfo(selected).isDir()) {
            Shell::open(selected);
        }
    }
}

void PaneWidget::openTerminalHere()
{
    if (!directory().isEmpty()) {
        Shell::openTerminal(directory());
    }
}

QString PaneWidget::unusedName(const QString &base) const
{
    const QString folder = directory();
    if (!QFileInfo::exists(folder + QLatin1Char('/') + base)) {
        return base;
    }
    for (int n = 2;; ++n) {
        const QString name = QStringLiteral("%1 %2").arg(base).arg(n);
        if (!QFileInfo::exists(folder + QLatin1Char('/') + name)) {
            return name;
        }
    }
}

void PaneWidget::newFolder()
{
    const QString folder = directory();
    if (folder.isEmpty()) {
        return;
    }
    const std::optional<QString> name =
            m_dialogs.askText(tr("New folder"), tr("Name of the new folder:"), unusedName(tr("New folder")));
    if (!name || name->isEmpty()) {
        return;
    }
    QString reason;
    if (!FileOps::isAllowedName(*name, &reason)) {
        m_dialogs.tell(tr("New folder"), reason);
        return;
    }
    QString error;
    if (!FileOps::makeFolder(folder + QLatin1Char('/') + *name, &error)) {
        m_dialogs.tell(tr("New folder"), error);
        return;
    }
    m_selectNext = folder + QLatin1Char('/') + *name;
    // A new folder is undone while it is empty; the executor refuses it
    // politely once anything has been put inside.
    if (m_undoJournal) {
        m_undoJournal->pushStep(tr("New folder"), UndoJournal::Step::Kind::NewFolder,
                                {UndoJournal::Record::created(m_selectNext)});
    }
    refresh();
}

void PaneWidget::newFile()
{
    const QString folder = directory();
    if (folder.isEmpty()) {
        return;
    }
    const std::optional<QString> name =
            m_dialogs.askText(tr("New file"), tr("Name of the new file:"), unusedName(tr("New file")));
    if (!name || name->isEmpty()) {
        return;
    }
    QString reason;
    if (!FileOps::isAllowedName(*name, &reason)) {
        m_dialogs.tell(tr("New file"), reason);
        return;
    }
    QString error;
    if (!FileOps::makeFile(folder + QLatin1Char('/') + *name, &error)) {
        m_dialogs.tell(tr("New file"), error);
        return;
    }
    m_selectNext = folder + QLatin1Char('/') + *name;
    refresh();
}

void PaneWidget::renameCursor()
{
    const QString path = cursorPath();
    const QString oldName = QFileInfo(path).fileName();
    if (path.isEmpty()) {
        return;
    }
    const std::optional<QString> name = m_dialogs.askText(tr("Rename"), tr("New name:"), oldName);
    if (!name || *name == oldName) {
        return;
    }
    QString error;
    if (!FileOps::rename(path, *name, &error)) {
        m_dialogs.tell(tr("Rename"), error);
        return;
    }
    m_selectNext = QDir(QFileInfo(path).absolutePath()).filePath(*name);
    if (m_undoJournal) {
        m_undoJournal->pushStep(tr("Rename"), UndoJournal::Step::Kind::Rename,
                                {UndoJournal::Record::renamed(m_selectNext, oldName, *name)});
    }
    refresh();
}

void PaneWidget::deleteSelected(bool permanently)
{
    // The row under the cursor stands for the selection when nothing is
    // marked, as in Total Commander.
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    if (paths.isEmpty()) {
        return;
    }
    const int count = paths.size();
    const QString items = count == 1 ? tr("this item") : tr("these %1 items").arg(count);
    const QString question = permanently ? tr("Delete %1 for good? This can't be undone.").arg(items)
                                         : tr("Move %1 to the Trash?").arg(items);
    const Dialogs::Answer answer =
            m_dialogs.ask(permanently ? tr("Delete") : tr("To the Trash"), question);
    if (answer != Dialogs::Answer::Yes) {
        return;
    }
    if (permanently) {
        m_runner.remove(paths);
    } else {
        m_runner.trash(paths);
    }
}

void PaneWidget::selectAll()
{
    m_view->selectAll();
}

void PaneWidget::selectPaths(const QStringList &paths)
{
    QStringList found;
    found.reserve(paths.size());
    for (const QString &path : paths) {
        if (m_proxy->indexForPath(path).isValid()) {
            found.append(path);
        }
    }
    m_view->setMarkedPaths(found);
    if (!found.isEmpty()) {
        m_view->setCurrentPath(found.first());
        m_view->scrollToPath(found.first());
    }
}

void PaneWidget::toggleHidden()
{
    m_proxy->setShowHidden(!m_proxy->showHidden());
    static_cast<FolderTreeProxy *>(m_treeProxy)->setShowHidden(m_proxy->showHidden());
    if (m_folderTree) {
        syncTree(m_treeSyncPath);
    }
    // A folder without hidden files lists the same as before, so nothing else would say.
    updateActions();
}

void PaneWidget::toggleFolderSizes()
{
    setShowsFolderSizes(!m_folderSizes);
}

void PaneWidget::toggleFolderTree()
{
    setShowsFolderTree(!m_folderTree);
}

void PaneWidget::setShowsFolderTree(bool show)
{
    m_folderTree = show;
    Settings::setFolderTree(show);
    if (show) {
        m_tree->setFixedWidth(240);
        m_tree->setVisible(true);
        syncTree(m_model->path());
    } else {
        m_tree->setMaximumWidth(QWIDGETSIZE_MAX);
        m_tree->setVisible(false);
    }
}

// The tree follows: the folder shown is the one outlined, with its parents
// opened. A level of the tree is loaded only after it is expanded, and the
// loading takes a moment — so the walk is redone every time a folder of the
// chain lands, until the folder shown is in view.
// @MX:WARN: [AUTO] syncTree must not keep a proxy index across an event-loop turn or a refilter
// @MX:REASON: a stale proxy index crashed 3 of 12 probe runs; every sync derives the index from m_treeSyncPath, and the current folder is set before mapFromSource or newly accepted hidden ancestors have no row yet
// @MX:TODO: m_treeSyncPath is not cleared after a successful sync, so every directoryLoaded scrolls back to the folder shown
void PaneWidget::syncTree(const QString &folder)
{
    if (!m_folderTree) {
        return;
    }
    m_treeSyncPath = folder;
    static_cast<FolderTreeProxy *>(m_treeProxy)->setCurrentFolder(folder);
    const QModelIndex index = m_treeProxy->mapFromSource(m_treeModel->index(folder));
    if (!index.isValid()) {
        return;
    }
    m_tree->setCurrentIndex(index);
    m_tree->scrollTo(index, QAbstractItemView::EnsureVisible);
    for (QModelIndex parent = index.parent(); parent.isValid(); parent = parent.parent()) {
        m_tree->expand(parent);
    }
    m_tree->expand(index);
}

void PaneWidget::setShowsFolderSizes(bool show)
{
    m_folderSizes = show;
    if (m_folderSizes) {
        m_model->requestFolderSizes();
    }
    updateActions();
}

void PaneWidget::setShowsThumbnails(bool show)
{
    if (m_thumbnails == show) {
        return;
    }
    m_thumbnails = show;
    if (!show) {
        // The tiles are a look of the thumbnails: off, the detailed list
        // comes back first, with the cursor and the marks where they were.
        setShowsTiles(false);
    }
    m_view->setShowsPreviews(show);
    updateActions();
    // The window's actions read the switch: the Tiles key is gated on it.
    emit stateChanged();
}

void PaneWidget::toggleThumbnails()
{
    setShowsThumbnails(!m_thumbnails);
}

// The tile view of the pane. The look switch itself carries the cursor and
// the marks over by path; the edge is read back from the settings there.
void PaneWidget::setShowsTiles(bool show)
{
    if (m_tiles == show && (!show || m_view->look() == Look::Tiles)) {
        return;
    }
    setLook(show ? Look::Tiles : Look::Details);
}

Look PaneWidget::look() const
{
    return m_view->look();
}

void PaneWidget::setLook(Look look)
{
    if (m_view->look() == look && m_tiles == (look == Look::Tiles)) {
        return;
    }
    m_tiles = (look == Look::Tiles);
    m_view->setLook(look);
    updateActions();
    emit stateChanged();
}

void PaneWidget::toggleTiles()
{
    setShowsTiles(!m_tiles);
}

void PaneWidget::showFilter()
{
    m_filter->setFocus(Qt::OtherFocusReason);
    m_filter->selectAll();
}

void PaneWidget::typePath()
{
    m_path->edit();
}

void PaneWidget::copyTo(const QString &targetFolder, const QStringList &paths)
{
    const QStringList what = paths.isEmpty() ? selectedPaths() : paths;
    if (what.isEmpty() || targetFolder.isEmpty()) {
        return;
    }
    m_runner.copy(what, targetFolder);
}

void PaneWidget::moveTo(const QString &targetFolder, const QStringList &paths)
{
    const QStringList what = paths.isEmpty() ? selectedPaths() : paths;
    if (what.isEmpty() || targetFolder.isEmpty()) {
        return;
    }
    m_runner.move(what, targetFolder);
}

void PaneWidget::compressSelected(Archives::Format format)
{
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    if (paths.isEmpty()) {
        return;
    }
    const QString folder = directory();
    const QString archivePath = Archives::archiveNameFor(paths, folder, format);
    m_runner.compress(paths, archivePath, [this, folder, archivePath](const QString &error) {
        if (error.isEmpty() && QFileInfo::exists(archivePath) && directory() == folder) {
            m_selectNext = archivePath;
        }
    });
}

void PaneWidget::extractSelected(Archives::ExtractMode mode, const QString &targetFolder)
{
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    if (paths.isEmpty()) {
        return;
    }
    const bool freshFolder = (mode == Archives::ExtractMode::OwnFolder);
    const QString dest = (mode == Archives::ExtractMode::OtherPane) ? targetFolder : directory();
    if (dest.isEmpty()) {
        return;
    }
    for (const QString &archivePath : paths) {
        if (!Archives::isArchive(archivePath)) {
            continue;
        }
        m_runner.extract(archivePath, dest, freshFolder);
    }
}

void PaneWidget::copyToOtherPane()
{
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    if (!paths.isEmpty()) {
        emit transferRequested(paths, false);
    }
}

void PaneWidget::moveToOtherPane()
{
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    if (!paths.isEmpty()) {
        emit transferRequested(paths, true);
    }
}

void PaneWidget::clipboardChanged()
{
    // The model is told which paths are cut; it knows nothing of the clipboard itself.
    const QStringList cut = m_clipboard && m_clipboard->isCut() ? m_clipboard->paths()
                                                               : QStringList();
    m_model->setCutPaths(cut);
    m_flat->setCutPaths(cut);
    // The view's thumbnails are dimmed by the same list.
    m_view->setCutPaths(cut);
    updateActions();
}

// The row under the cursor stands for the selection when nothing is marked,
// as for the other commands.
void PaneWidget::copySelected()
{
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    if (!paths.isEmpty() && m_clipboard) {
        m_clipboard->copy(paths);
    }
}

void PaneWidget::cutSelected()
{
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    if (!paths.isEmpty() && m_clipboard) {
        m_clipboard->cut(paths);
    }
}

// The text copies: the paths, or the names, of what Copy and Cut would take.
// They write the system clipboard and hand nothing to the file clipboard.
void PaneWidget::copyPaths()
{
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    putTextOnClipboard(paths.join(QLatin1Char('\n')));
}

void PaneWidget::copyNames()
{
    QStringList paths = selectedPaths();
    if (paths.isEmpty() && hasCursor()) {
        paths = {cursorPath()};
    }
    QStringList names;
    for (const QString &path : paths) {
        names.append(QDir(path).dirName());
    }
    putTextOnClipboard(names.join(QLatin1Char('\n')));
}

void PaneWidget::copyDirectoryPath()
{
    putTextOnClipboard(directory());
}

// @MX:NOTE: [SPEC-PATH-001] a write by another ends a copy of files on the file clipboard
// (REQ-CLIP-013), a cut stays; nothing here touches the file clipboard on purpose, it hears
// of the write through QClipboard::dataChanged by itself.
void PaneWidget::putTextOnClipboard(const QString &text)
{
    if (text.isEmpty()) {
        return;
    }
    // @MX:WARN: [SPEC-CLIPHIST-001]
    // @MX:REASON: Only feed of the app's own text copies; without it
    // only-this-app mode silently loses them.
    if (m_history) {
        m_history->recordTextCopy(text);
    }
    if (QClipboard *clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(text);
    }
}

QString PaneWidget::pasteTarget() const
{
    const QStringList selected = selectedPaths();
    if (selected.size() == 1 && selected.first() == cursorPath()) {
        const QModelIndex index = m_proxy->indexForPath(selected.first());
        if (index.isValid() && index.data(FileModel::IsDirRole).toBool()) {
            return selected.first();
        }
    }
    return directory();
}

bool PaneWidget::canPaste() const
{
    return m_clipboard && m_clipboard->hasSomethingToPaste();
}

// @MX:WARN: every rule of a paste runs here, before anything is given to the runner
// @MX:REASON: FileOps is not modified for this, and it stops the whole operation when one item is wrong; the order of the rules is that of plan.md §E.1
void PaneWidget::paste()
{
    FileClipboard *clip = m_clipboard;
    if (!clip) {
        return;
    }
    const QStringList all = clip->pasteSources();
    if (all.isEmpty()) {
        return;
    }
    const QString target = QDir::cleanPath(pasteTarget());
    if (target.isEmpty()) {
        return;
    }
    const QString title = tr("Paste");

    // What the paths name, links followed: the same folder can be spelled
    // another way on the clipboard, as Finder spells /var.
    const QString realTarget = FileView::realPath(target);

    // A folder can't go into itself or into its own contents.
    for (const QString &source : all) {
        const QString realSource = FileView::realPath(source);
        if (FileView::isAtOrInside(realTarget, realSource)) {
            m_dialogs.tell(title, tr("%1 can't be pasted into itself.").arg(source));
            return;
        }
    }

    // What is gone is left out; a link is there as long as the link is.
    QStringList there;
    for (const QString &source : all) {
        const QFileInfo info(source);
        if (info.exists() || info.isSymLink()) {
            there.append(source);
        }
    }
    if (there.isEmpty()) {
        m_dialogs.tell(title, all.size() == 1 ? tr("%1 isn't there any more.").arg(all.first())
                                              : tr("None of the %1 items is there any more.").arg(all.size()));
        // A cut that names nothing is over.
        if (clip->isCut()) {
            clip->clear();
        }
        return;
    }

    // What is in the folder already is left out.
    QStringList kept;
    for (const QString &source : there) {
        const QString realFolder = FileView::realPath(QFileInfo(source).absolutePath());
        if (!FileView::samePath(realFolder, realTarget)) {
            kept.append(source);
        }
    }
    if (kept.isEmpty()) {
        m_dialogs.tell(title, all.size() == 1 ? tr("%1 is already in this folder.").arg(all.first())
                                              : tr("The %1 items are already in this folder.").arg(all.size()));
        return;
    }
    if (kept.size() != all.size()) {
        m_dialogs.tell(title, tr("%1 of %2 items were left out.").arg(kept.size()).arg(all.size()));
    }

    // A cut is on its way from here: it cannot be pasted again, and it is
    // over whatever the move comes to.
    if (clip->isCut()) {
        const int id = clip->cutId();
        clip->takeCut();
        m_runner.move(kept, target, [clip, id](const QString &) { clip->clearCut(id); });
    } else {
        m_runner.copy(kept, target);
    }
}

void PaneWidget::dropped(const QList<QUrl> &urls, const QString &targetFolder,
                         Qt::DropAction action, bool ask)
{
    QStringList paths;
    for (const QUrl &url : urls) {
        if (url.isLocalFile()) {
            paths.append(url.toLocalFile());
        }
    }
    if (paths.isEmpty()) {
        return;
    }
    startTransfer(paths, targetFolder, action, ask);
}

void PaneWidget::startTransfer(const QStringList &paths, const QString &targetFolder,
                               Qt::DropAction action, bool ask)
{
    // Not right away: the drag is still being wound down, and it doesn't
    // take kindly to a menu opening under it.
    const QPoint at = QCursor::pos();
    QMetaObject::invokeMethod(
            this,
            [this, paths, targetFolder, action, ask, at] {
                bool move = action == Qt::MoveAction;
                if (ask) {
                    QMenu menu(this);
                    QAction *copy = menu.addAction(tr("Copy here"));
                    QAction *moveHere = menu.addAction(tr("Move here"));
                    menu.addSeparator();
                    menu.addAction(tr("Cancel"));
                    QAction *picked = menu.exec(at);
                    if (picked != copy && picked != moveHere) {
                        return;
                    }
                    move = picked == moveHere;
                }
                if (move) {
                    m_runner.move(paths, targetFolder);
                } else {
                    m_runner.copy(paths, targetFolder);
                }
            },
            Qt::QueuedConnection);
}

// Files were dropped on the tab at `index`: they go into the folder the tab
// shows, by the rule of a drop on the file list. The drop switches nothing —
// the tab stays where it is, and no pane becomes active.
void PaneWidget::droppedOnTab(int index, const QMimeData *mime, Qt::KeyboardModifiers mods)
{
    if (!mime || index < 0 || index >= m_tabList.size()) {
        return;
    }
    const QString folder = m_tabList.at(index).path;
    // A folder into itself, or into its own contents, is refused before
    // anything is asked or run.
    if (!FileView::dropIsPossible(*mime, folder)) {
        return;
    }
    bool ask = false;
    const Qt::DropAction action = FileView::dropAction(*mime, mods, &ask);
    QStringList paths;
    for (const QUrl &url : mime->urls()) {
        if (url.isLocalFile()) {
            paths.append(url.toLocalFile());
        }
    }
    startTransfer(paths, folder, action, ask);
}

void PaneWidget::showContextMenu(const QPoint &position)
{
    QMenu menu(this);
    fillShownContextMenu(&menu);
    menu.exec(m_view->viewport()->mapToGlobal(position));
}

void PaneWidget::updateStatus()
{
    // What the folder, the selection and the cursor are now decides what the buttons can do.
    updateActions();

    const int rows = m_proxy->rowCount();
    int folders = 0;
    for (int row = 0; row < rows; ++row) {
        folders += m_proxy->index(row, FileModel::NameColumn).data(FileModel::IsDirRole).toBool() ? 1 : 0;
    }
    const int files = rows - folders;

    QStringList parts;
    if (m_flatKind != FlatKind::None) {
        const QString countText = counted(rows, tr("file"), tr("files"));
        if (m_flatKind == FlatKind::Basket) {
            if (rows == 0) {
                parts << tr("Basket: empty");
            } else {
                parts << tr("Basket: %1").arg(counted(rows, tr("item"), tr("items")));
            }
        } else if (m_flat->isLoading()) {
            parts << tr("Flat: %1 so far \u2014 walking").arg(countText);
        } else if (m_flat->isCapped()) {
            parts << tr("Flat: %1 (stopped at %2 limit)").arg(countText).arg(FlatModel::kMaxResults);
        } else if (m_flat->wasStopped()) {
            parts << tr("Flat: %1 (stopped)").arg(countText);
        } else if (m_flatKind == FlatKind::BigFiles) {
            parts << tr("Big files: %1 over %2").arg(countText, humanSize(m_flat->minSize()));
        } else {
            parts << tr("Flat: %1 under %2").arg(countText, directory());
        }
    } else if (rows == 0) {
        parts << (m_model->isLoading() ? tr("Loading\u2026") : tr("Nothing here"));
    } else {
        if (folders > 0) {
            parts << counted(folders, tr("folder"), tr("folders"));
        }
        if (files > 0) {
            parts << counted(files, tr("file"), tr("files"));
        }
    }
    if (!m_proxy->filterText().isEmpty()) {
        const int total = m_flatKind != FlatKind::None ? m_flat->rowCount() : m_model->rowCount();
        parts << tr("%1 of %2 shown").arg(rows).arg(total);
    }

    const QStringList selected = m_view->selectedPaths();
    if (!selected.isEmpty()) {
        int selectedFolders = 0;
        int selectedFiles = 0;
        qint64 bytes = 0;
        for (const QString &path : selected) {
            const QModelIndex index = m_proxy->indexForPath(path);
            if (!index.isValid()) {
                continue;
            }
            if (index.data(FileModel::IsDirRole).toBool()) {
                ++selectedFolders;
            } else {
                ++selectedFiles;
                bytes += index.siblingAtColumn(FileModel::SizeColumn).data(FileModel::SortRole).toLongLong();
            }
        }
        QStringList what;
        if (selectedFolders > 0) {
            what << counted(selectedFolders, tr("folder"), tr("folders"));
        }
        if (selectedFiles > 0) {
            what << counted(selectedFiles, tr("file"), tr("files")) + QStringLiteral(" (") + humanSize(bytes) + QLatin1Char(')');
        }
        if (!what.isEmpty()) {
            parts << tr("Selected: %1").arg(what.join(QStringLiteral(", ")));
        }
    }

    const qint64 free = Shell::freeBytes(directory());
    if (free >= 0) {
        parts << tr("%1 free").arg(humanSize(free));
    }
    m_status->setText(parts.join(QStringLiteral("   \u00b7   ")));
    emit stateChanged();
}

namespace {
std::optional<qint64> parseSizeInBytes(const QString &raw)
{
    const QString text = raw.trimmed();
    if (text.isEmpty()) {
        return std::nullopt;
    }
    int end = text.size();
    qint64 mult = 1;
    const QChar last = text.back().toLower();
    if (last == QLatin1Char('b') && text.size() >= 2) {
        const QChar unit = text.at(text.size() - 2).toLower();
        if (unit == QLatin1Char('k')) {
            mult = 1024LL;
            end -= 2;
        } else if (unit == QLatin1Char('m')) {
            mult = 1024LL * 1024;
            end -= 2;
        } else if (unit == QLatin1Char('g')) {
            mult = 1024LL * 1024 * 1024;
            end -= 2;
        } else if (unit.isDigit()) {
            end -= 1;
        } else {
            return std::nullopt;
        }
    } else if (last == QLatin1Char('k')) {
        mult = 1024LL;
        end -= 1;
    } else if (last == QLatin1Char('m')) {
        mult = 1024LL * 1024;
        end -= 1;
    } else if (last == QLatin1Char('g')) {
        mult = 1024LL * 1024 * 1024;
        end -= 1;
    }
    bool ok = false;
    const qint64 n = text.left(end).trimmed().toLongLong(&ok);
    if (!ok || n < 0) {
        return std::nullopt;
    }
    return n * mult;
}
}  // namespace

void PaneWidget::setShowsFlat(bool on)
{
    if (on) {
        m_flat->setRoots({});
        enterFlat(FlatKind::AllFiles, -1);
    } else if (m_flatKind == FlatKind::AllFiles) {
        endFlat();
    }
}

void PaneWidget::setShowsFlatSelected()
{
    if (showsFlat()) {
        endFlat();
        return;
    }
    QStringList dirs;
    for (const QString &p : selectedPaths()) {
        if (QFileInfo(p).isDir()) {
            dirs.append(p);
        }
    }
    m_flat->setRoots(dirs);
    enterFlat(FlatKind::AllFiles, -1);
}

void PaneWidget::setShowsBigFiles(bool on)
{
    if (on) {
        findBigFiles();
    } else if (m_flatKind == FlatKind::BigFiles) {
        endFlat();
    }
}

void PaneWidget::findBigFiles()
{
    const QString offered = humanSize(Settings::bigFilesMinBytes());
    const std::optional<QString> answer = m_dialogs.askText(
        tr("Find big files"),
        tr("Smallest file size (e.g. 100M, 2G, 500k, or bytes):"), offered);
    if (!answer || answer->isEmpty()) {
        return;
    }
    const std::optional<qint64> bytes = parseSizeInBytes(*answer);
    if (!bytes) {
        m_dialogs.tell(tr("Find big files"),
                       tr("Could not understand \"%1\" as a size.").arg(*answer));
        return;
    }
    Settings::setBigFilesMinBytes(*bytes);
    enterFlat(FlatKind::BigFiles, *bytes);
}

void PaneWidget::enterFlat(FlatKind kind, qint64 minBytes)
{
    if (kind == FlatKind::None) {
        endFlat();
        return;
    }
    m_flatKind = kind;
    m_flatCursor.clear();
    m_flatMarks.clear();
    m_flat->setMinSize(minBytes);
    m_proxy->setSourceModel(m_flat);
    m_view->setShowsLocationColumn(true);
    if (kind == FlatKind::BigFiles) {
        m_view->sortByColumn(FileModel::SizeColumn, Qt::DescendingOrder);
    } else {
        m_view->sortByColumn(FileModel::NameColumn, Qt::AscendingOrder);
    }
    m_flat->setPath(directory());
    updateStatus();
}

void PaneWidget::showBasket(const QStringList &paths)
{
    if (m_flatKind == FlatKind::Basket) {
        m_flatCursor = m_view->currentPath();
        m_flatMarks = m_view->selectedPaths();
    } else {
        m_flatCursor.clear();
        m_flatMarks.clear();
    }
    m_flat->stop();
#ifdef Q_OS_MACOS
    if (m_spotlight) {
        m_spotlight->stop();
    }
#endif
    m_flatKind = FlatKind::Basket;
    m_proxy->setSourceModel(m_flat);
    m_view->setShowsLocationColumn(true);
    m_view->sortByColumn(FileModel::NameColumn, Qt::AscendingOrder);

    QList<FileEntry> entries;
    entries.reserve(paths.size());
    QMimeDatabase mimeDb;
    for (const QString &path : paths) {
        QFileInfo info(path);
        if (!info.exists()) {
            continue;
        }
        FileEntry entry;
        entry.name = info.fileName();
        entry.path = info.absoluteFilePath();
        entry.isDir = info.isDir();
        entry.isSymLink = info.isSymLink();
        entry.isHidden = info.isHidden();
        entry.location = info.absolutePath();
        entry.size = entry.isDir ? 0 : info.size();
        entry.modified = info.lastModified();
        entry.created = info.birthTime();
        entry.suffix = entry.isDir ? QString() : fileExtension(entry.name).toLower();
        entry.type = entry.isDir ? tr("Folder")
                                 : mimeDb.mimeTypeForFile(info, QMimeDatabase::MatchExtension).comment();
        entries.append(entry);
    }

    m_flat->beginExternalListing();
    m_flat->appendExternalEntries(entries);
    m_flat->finishExternalListing(false, false);
    updateStatus();
}

void PaneWidget::endFlat()
{
    if (m_flatKind == FlatKind::None) {
        return;
    }
    m_flatKind = FlatKind::None;
    m_flatCursor.clear();
    m_flatMarks.clear();
    m_flat->stop();
    m_flat->setRoots({});
#ifdef Q_OS_MACOS
    if (m_spotlight) {
        m_spotlight->stop();
    }
#endif
    m_view->setShowsLocationColumn(false);
    m_view->sortByColumn(FileModel::NameColumn, Qt::AscendingOrder);
    m_proxy->setSourceModel(m_model);
    m_proxy->setNaturalOrder(Settings::naturalOrder());
    m_proxy->setFoldersFirst(Settings::foldersFirst());
    restoreSelection(directory());
    syncTree(directory());
    updateStatus();
}

#ifdef Q_OS_MACOS
void PaneWidget::showSpotlightSearch(const QString &query)
{
    if (query.trimmed().isEmpty()) {
        return;
    }
    if (!m_spotlight) {
        m_spotlight = new SpotlightSearch(this);
        connect(m_spotlight, &SpotlightSearch::entriesFound,
                m_flat, &FlatModel::appendExternalEntries);
        connect(m_spotlight, &SpotlightSearch::finished,
                this, [this](int, bool capped, bool stopped) {
            if (m_flatKind == FlatKind::Spotlight || m_flatKind == FlatKind::Recents) {
                m_flat->finishExternalListing(capped, stopped);
                updateStatus();
            }
        });
        connect(m_spotlight, &SpotlightSearch::failed,
                this, [this](const QString &) {
            if (m_flatKind == FlatKind::Spotlight || m_flatKind == FlatKind::Recents) {
                m_flat->finishExternalListing(false, false);
                updateStatus();
            }
        });
    }
    m_spotlight->stop();
    m_flatKind = FlatKind::Spotlight;
    m_flatCursor.clear();
    m_flatMarks.clear();
    m_proxy->setSourceModel(m_flat);
    m_view->setShowsLocationColumn(true);
    m_view->sortByColumn(FileModel::NameColumn, Qt::AscendingOrder);
    m_flat->beginExternalListing();
    updateStatus();
    m_spotlight->searchByName(query);
}

void PaneWidget::showRecents()
{
    if (!m_spotlight) {
        m_spotlight = new SpotlightSearch(this);
        connect(m_spotlight, &SpotlightSearch::entriesFound,
                m_flat, &FlatModel::appendExternalEntries);
        connect(m_spotlight, &SpotlightSearch::finished,
                this, [this](int, bool capped, bool stopped) {
            if (m_flatKind == FlatKind::Spotlight || m_flatKind == FlatKind::Recents) {
                m_flat->finishExternalListing(capped, stopped);
                updateStatus();
            }
        });
        connect(m_spotlight, &SpotlightSearch::failed,
                this, [this](const QString &) {
            if (m_flatKind == FlatKind::Spotlight || m_flatKind == FlatKind::Recents) {
                m_flat->finishExternalListing(false, false);
                updateStatus();
            }
        });
    }
    m_spotlight->stop();
    m_flatKind = FlatKind::Recents;
    m_flatCursor.clear();
    m_flatMarks.clear();
    m_proxy->setSourceModel(m_flat);
    m_view->setShowsLocationColumn(true);
    m_view->sortByColumn(FileModel::ModifiedColumn, Qt::DescendingOrder);
    m_flat->beginExternalListing();
    updateStatus();
    m_spotlight->searchRecents();
}
#endif


void PaneWidget::followKey(QAction *action, KeyedSurface which)
{
    if (!action)
        return;
    auto firstKey = [action]() -> QString {
        return action->shortcuts().isEmpty() ? QString() : action->shortcuts().first().toString();
    };
    switch (which) {
    case KeyedSurface::NewTab: {
        auto update = [this, firstKey] {
            const QString k = firstKey();
            m_newTabButton->setToolTip(k.isEmpty() ? tr("New tab") : tr("New tab (%1)").arg(k));
        };
        update();
        connect(action, &QAction::changed, this, update);
        break;
    }
    case KeyedSurface::CloseTab: {
        m_closeTabAction = action;
        auto update = [this, firstKey] {
            const QString k = firstKey();
            const QString tip = k.isEmpty() ? tr("Close tab") : tr("Close tab (%1)").arg(k);
            for (int i = 0; i < m_tabs->count(); ++i) {
                if (QWidget *w = m_tabs->tabButton(i, QTabBar::RightSide))
                    w->setToolTip(tip);
            }
        };
        update();
        connect(action, &QAction::changed, this, update);
        break;
    }
    case KeyedSurface::Filter: {
        auto update = [this, firstKey] {
            const QString k = firstKey();
            m_filter->setPlaceholderText(k.isEmpty() ? tr("Filter") : tr("Filter (%1)").arg(k));
        };
        update();
        connect(action, &QAction::changed, this, update);
        break;
    }
    }
}
