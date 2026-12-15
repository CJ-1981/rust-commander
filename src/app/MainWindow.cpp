#include "MainWindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include "SettingsDialog.h"

#include "ops/Archives.h"

#include "AboutDialog.h"
#include "CommandLine.h"
#include "CustomizeDialog.h"
#include "Dialogs.h"
#include "Icons.h"
#include "Settings.h"
#include "Theme.h"
#include "Updater.h"
#include "app/ClipboardHistoryWindow.h"
#include "ops/Clipboard.h"
#include "ops/ClipboardHistory.h"
#include "ops/FileBasket.h"
#include "ops/OperationRunner.h"
#include "ops/Shell.h"
#include "ops/UndoJournal.h"
#include "panels/FileModel.h"
#include "panels/FileProxyModel.h"
#include "panels/SelectGroupDialog.h"
#include "panels/FileView.h"
#include "panels/PaneWidget.h"
#include "tools/ChecksumWindow.h"
#include "tools/CompareWindow.h"
#include "tools/FolderCompareWindow.h"
#include "tools/SearchWindow.h"
#include <QInputDialog>
#include "tools/DuplicatesWindow.h"
#include "tools/MultiRenameWindow.h"
#include "tools/PropertiesWindow.h"
#include "ops/Thumbnails.h"
#include "viewer/HexWindow.h"
#include "viewer/ImageViewerWindow.h"
#include "viewer/PreviewPane.h"
#include "terminal/TerminalWidget.h"
#include "viewer/ViewerWindow.h"

#include <QActionGroup>
#include <QApplication>
#include <QDragEnterEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QCloseEvent>
#include <QCoreApplication>
#include <QDir>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMenuBar>

#include <algorithm>
#include <QItemSelectionModel>
#include <memory>
#include <QProcess>
#include <QRegularExpression>
#include <QPlainTextEdit>
#include <QSplitter>
#include <QStatusBar>
#include <QTextEdit>
#include <QToolButton>
#include <QVBoxLayout>

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("MainWindow", text);
}

// Where Tab means "next field" rather than "other pane".
bool typesText(QWidget *widget)
{
    return qobject_cast<QLineEdit *>(widget) || qobject_cast<QPlainTextEdit *>(widget)
           || qobject_cast<QTextEdit *>(widget);
}

QString targetFolderForCursor(PaneWidget *pane)
{
    if (!pane)
        return {};
    const QString cursor = pane->cursorPath();
    if (!cursor.isEmpty() && QFileInfo(cursor).isDir())
        return cursor;
    return pane->directory();
}

// The folders a pane starts with: where its tabs were, or the home folder.
QStringList startFolders(int pane)
{
    QStringList paths = Settings::tabPaths(pane);
    if (paths.isEmpty()) {
        paths = {QDir::homePath()};
    }
    return paths;
}

// What a pane's tabs are and what a workspace stores: the same folder and
// name, in the two types' own words.
QVector<Settings::WorkspaceTab> workspaceTabsOf(const QVector<PaneWidget::TabState> &states)
{
    QVector<Settings::WorkspaceTab> tabs;
    tabs.reserve(states.size());
    for (const PaneWidget::TabState &state : states) {
        tabs.append(Settings::WorkspaceTab {state.path, state.title});
    }
    return tabs;
}

QVector<PaneWidget::TabState> tabStatesOf(const QVector<Settings::WorkspaceTab> &tabs)
{
    QVector<PaneWidget::TabState> states;
    states.reserve(tabs.size());
    for (const Settings::WorkspaceTab &tab : tabs) {
        states.append(PaneWidget::TabState {tab.path, tab.title});
    }
    return states;
}

// The names a pane's tabs carry, in bar order: what the restart saves beside
// the folder paths.
QStringList tabNamesOf(const QVector<PaneWidget::TabState> &states)
{
    QStringList names;
    names.reserve(states.size());
    for (const PaneWidget::TabState &state : states) {
        names.append(state.title);
    }
    return names;
}

// Which tabs are locked or kept, in bar order: the ticks the restart saves
// beside the names, in the two types' own words.
QVector<Settings::TabFlags> tabFlagsOf(const QVector<PaneWidget::TabFlags> &flags)
{
    QVector<Settings::TabFlags> saved;
    saved.reserve(flags.size());
    for (const PaneWidget::TabFlags &flag : flags) {
        saved.append(Settings::TabFlags {flag.locked, flag.kept});
    }
    return saved;
}

QVector<PaneWidget::TabFlags> paneFlagsOf(const QVector<Settings::TabFlags> &flags)
{
    QVector<PaneWidget::TabFlags> pane;
    pane.reserve(flags.size());
    for (const Settings::TabFlags &flag : flags) {
        pane.append(PaneWidget::TabFlags {flag.locked, flag.kept});
    }
    return pane;
}

QKeySequence key(const char *keys)
{
    return QKeySequence(QLatin1String(keys));
}

}  // namespace

namespace {

class FavoritesMenu : public QMenu {
public:
    using DropHandler = std::function<void(const QList<QUrl> &, const QString &, Qt::DropAction, bool)>;

    FavoritesMenu(const QString &title, QWidget *parent, DropHandler onDrop)
        : QMenu(title, parent)
        , m_onDrop(std::move(onDrop))
    {
        setAcceptDrops(true);
    }

protected:
    void dragEnterEvent(QDragEnterEvent *event) override { handleDrag(event); }
    void dragMoveEvent(QDragMoveEvent *event) override { handleDrag(event); }

    void dropEvent(QDropEvent *event) override
    {
        const QString target = targetForPoint(event->position().toPoint(), *event->mimeData());
        if (target.isEmpty()) {
            event->ignore();
            return;
        }
        bool ask = false;
        const Qt::DropAction action = FileView::dropAction(*event->mimeData(), event->modifiers(), &ask);
        if (!ask && (action & event->possibleActions())) {
            event->setDropAction(action);
        }
        event->accept();
        if (m_onDrop) {
            m_onDrop(event->mimeData()->urls(), target, action, ask);
        }
    }

private:
    QString targetForPoint(const QPoint &pos, const QMimeData &mime) const
    {
        if (!mime.hasUrls()) {
            return {};
        }
        QAction *action = actionAt(pos);
        if (!action) {
            return {};
        }
        const QString path = action->data().toString();
        if (path.isEmpty() || !FileView::dropIsPossible(mime, path)) {
            return {};
        }
        return path;
    }

    void handleDrag(QDragMoveEvent *event)
    {
        const QPoint pos = event->position().toPoint();
        const QString target = targetForPoint(pos, *event->mimeData());
        if (target.isEmpty()) {
            setActiveAction(nullptr);
            event->ignore();
            return;
        }
        setActiveAction(actionAt(pos));
        event->acceptProposedAction();
    }

    DropHandler m_onDrop;
};

} // namespace

MainWindow::MainWindow(QWidget *parent, Dialogs *dialogs)
    : QMainWindow(parent)
    , m_dialogs(dialogs ? dialogs : new GuiDialogs(this))
    , m_ownsDialogs(dialogs == nullptr)
    , m_runner(new OperationRunner(*m_dialogs, this))
    , m_undoJournal(new UndoJournal(this))
{
    setWindowTitle(tr("Rust Commander %1").arg(QLatin1String(APP_VERSION)));
    resize(1180, 720);

    m_outerSplitter = new QSplitter(
        Settings::terminalPanePosition() == QLatin1String("Right") ? Qt::Horizontal : Qt::Vertical,
        this);
    m_outerSplitter->setChildrenCollapsible(false);
    m_outerSplitter->setHandleWidth(7);

    m_splitter = new QSplitter(Qt::Horizontal, m_outerSplitter);
    m_splitter->setChildrenCollapsible(false);
    m_splitter->setHandleWidth(7);
    // The shell of the theme menu: the panes put it under their theme
    // button as they are built, and createActions fills it.
    m_themeMenu = new QMenu(tr("&Theme"), this);
    m_clipboard = new FileClipboard(this);
    m_history = new ClipboardHistory(this);
    m_left = addPane();
    m_right = addPane();
    m_preview = new PreviewPane(m_splitter);
    m_splitter->addWidget(m_preview);

    m_terminal = new TerminalWidget(m_outerSplitter);
    m_terminal->setSyncEnabled(Settings::terminalPaneSyncToPane());
    m_terminal->setDockPositionLabel(Settings::terminalPanePosition() == QLatin1String("Right"));
    m_terminal->setVisible(false);
    m_outerSplitter->addWidget(m_splitter);
    m_outerSplitter->addWidget(m_terminal);
    m_outerSplitter->setStretchFactor(0, 1);
    m_outerSplitter->setStretchFactor(1, 0);

    connect(m_terminal, &TerminalWidget::closeRequested, this, [this]() {
        if (m_terminal->isVisible())
            toggleTerminalPane();
    });
    connect(m_terminal, &TerminalWidget::dockPositionToggleRequested, this, [this]() {
        setTerminalDockPosition(m_outerSplitter->orientation() == Qt::Vertical);
    });
    connect(m_terminal, &TerminalWidget::syncToggled, this, [](bool enabled) {
        Settings::setTerminalPaneSyncToPane(enabled);
    });

    auto *central = new QWidget;
    auto *layout = new QVBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    layout->addWidget(m_outerSplitter, 1);
    createActions();
    createMenus();
    applyStoredShortcuts();
    createCommandLine();
    createPalette();
    createKeyRow();
    const bool showPreview = Settings::quickPreview();
    m_preview->setVisible(showPreview);
    m_actions.quickPreview->setChecked(showPreview);
    layout->addWidget(m_keyRow);
    setCentralWidget(central);
    statusBar()->hide();

    // A double-click on the divider gives both panes the same width.
    m_splitter->handle(1)->installEventFilter(this);
    // Tab goes to the other pane, wherever in the window it is pressed.
    qApp->installEventFilter(this);

    // The Paste button and menu entry follow the clipboard; the Undo and
    // Redo texts and enabled states follow the history.
    m_basket = new FileBasket(this);
    connect(m_clipboard, &FileClipboard::changed, this, &MainWindow::refreshActions);
    // @MX:NOTE: [SPEC-CLIPHIST-001]
    // A cut never publishes and is never recorded; only copies reach the history.
    connect(m_clipboard, &FileClipboard::changed, this, [this] {
        if (!m_clipboard->isCut() && !m_clipboard->paths().isEmpty()) {
            m_history->recordFileCopy(m_clipboard->paths());
        }
    });
    connect(m_undoJournal, &UndoJournal::changed, this, &MainWindow::refreshActions);
    connect(m_basket, &FileBasket::changed, this, [this] {
        if (m_left->showsBasket())
            m_left->showBasket(m_basket->paths());
        if (m_right->showsBasket())
            m_right->showBasket(m_basket->paths());
        refreshActions();
    });
    auto pruneBasket = [this] {
        QStringList missing;
        for (const QString &p : m_basket->paths()) {
            if (!QFileInfo::exists(p))
                missing.append(p);
        }
        if (!missing.isEmpty()) {
            m_basket->removePaths(missing);
        }
    };
    connect(m_left, &PaneWidget::basketRefreshRequested, this, pruneBasket);
    connect(m_right, &PaneWidget::basketRefreshRequested, this, pruneBasket);

    // Every finished job's records become one step of the history, before
    // anything hears of the job's end.
    m_runner->setStepSink([this](const QString &title, UndoJournal::Step::Kind kind,
                                 QList<UndoJournal::Record> items) {
        m_undoJournal->pushStep(title, kind, std::move(items));
    });

    // After a copy, a move or a delete, both panes show what is there now.
    connect(m_runner, &OperationRunner::finished, this, [this] {
        m_left->refresh();
        m_right->refresh();
    });

    // The Window menu's entry exists while operations do.
    connect(m_runner, &OperationRunner::jobStarted, this,
            [this] { m_actions.operations->setEnabled(true); });
    connect(m_runner, &OperationRunner::finished, this,
            [this] { m_actions.operations->setEnabled(m_runner->isBusy()); });

    // The tabs come back where they were, names and ticks included; the last
    // tab added is the one shown, as at every start.
    const QStringList leftNames = Settings::tabNames(0);
    const QStringList rightNames = Settings::tabNames(1);
    int index = 0;
    for (const QString &path : startFolders(0)) {
        m_left->addTab(path);
        if (index < leftNames.size()) {
            m_left->setTabTitle(index, leftNames.at(index));
        }
        ++index;
    }
    m_left->setTabFlags(paneFlagsOf(Settings::tabFlags(0)));
    index = 0;
    for (const QString &path : startFolders(1)) {
        m_right->addTab(path);
        if (index < rightNames.size()) {
            m_right->setTabTitle(index, rightNames.at(index));
        }
        ++index;
    }
    m_right->setTabFlags(paneFlagsOf(Settings::tabFlags(1)));
    const QByteArray divider = Settings::restoreLayout(this);
    const bool stacked = Settings::stackedLayout();
    if (!divider.isEmpty()) {
        m_splitter->restoreState(divider);
    } else {
        m_splitter->setSizes({1, 1});
    }
    m_splitter->setOrientation(stacked ? Qt::Vertical : Qt::Horizontal);
    if (!divider.isEmpty()) {
        if (stacked) {
            m_dividerVertical = divider;
        } else {
            m_dividerHorizontal = divider;
        }
    }
    {
        const QSignalBlocker blocker(m_actions.stackPanes);
        m_actions.stackPanes->setChecked(stacked);
    }
    connect(m_splitter, &QSplitter::splitterMoved, this, [this](int, int) { captureDivider(); });
    // Each pane's column choice comes back beside its tabs; a pane that
    // never chose anything reads as today's four, extensions shown.
    m_left->files()->setColumnsShown(Settings::columns(0));
    m_left->files()->setHideExtensions(Settings::extensionsHidden(0));
    m_right->files()->setColumnsShown(Settings::columns(1));
    m_right->files()->setHideExtensions(Settings::extensionsHidden(1));
    // What comes back here is not a change the user made, so the saving of a
    // choice starts only now, once every pane has its own back: a change is
    // a deliberate act, and is written the moment it is made, for the pane
    // that made it.
    for (PaneWidget *pane : {m_left, m_right}) {
        connect(pane->files(), &FileView::columnsChanged, this, [this, pane] {
            const int index = pane == m_left ? 0 : 1;
            Settings::setColumns(index, pane->files()->columnsShown());
            Settings::setExtensionsHidden(index, pane->files()->hideExtensions());
        });
    }
    // The keys go to the file list, not to a button.
    const int hidden = Settings::hiddenPane();
    PaneWidget *shown = m_left;
    if (hidden == 0 || hidden == 1) {
        PaneWidget *toHide = hidden == 0 ? m_left : m_right;
        shown = hidden == 0 ? m_right : m_left;
        toHide->hide();
        const QSignalBlocker blocker(m_actions.secondPane);
        m_actions.secondPane->setChecked(false);
    }
    shown->setFocusToFiles();
    setActivePane(shown);
    // The remembered text size, said on every widget there is.
    Theme::applyTextScale(qBound(0.5, Settings::textScale(), 3.0));
}

MainWindow::~MainWindow() = default;

PaneWidget *MainWindow::addPane()
{
    auto *pane = new PaneWidget(*m_dialogs, *m_runner, m_splitter, m_themeMenu);
    m_splitter->addWidget(pane);
    pane->setFileClipboard(m_clipboard);
    pane->setClipboardHistory(m_history);
    pane->setUndoJournal(m_undoJournal);
    connect(pane, &PaneWidget::activated, this, &MainWindow::setActivePane);
    connect(pane, &PaneWidget::stateChanged, this, &MainWindow::refreshActions);
    connect(pane, &PaneWidget::stateChanged, this, [this, pane] {
        if (m_preview && m_preview->isVisible() && pane == m_active) {
            updatePreview();
        }
        if (m_terminal && m_terminal->isVisible() && pane == m_active
            && Settings::terminalPaneSyncToPane()) {
            m_terminal->cdTo(pane->directory());
        }
    });
    connect(pane, &PaneWidget::transferRequested, this,
            [this, pane](const QStringList &paths, bool move) { transfer(pane, paths, move); });
    connect(pane, &PaneWidget::viewRequested, this,
            [this](const QString &path) { showViewer(path, false); });
    connect(pane, &PaneWidget::editRequested, this,
            [this](const QString &path) { showViewer(path, true); });
    return pane;
}

void MainWindow::createActions()
{
    Actions &a = m_actions;
    // An action is made with the name of its icon, which stays with it: that
    // is how the icons find their way when the theme changes.
    const auto make = [this](const QString &id, QAction **slot, const char *icon, const QString &text,
                             const QList<QKeySequence> &keys, auto handler) {
        QAction *action = new QAction(text, this);
        // @MX:ANCHOR: [SPEC-SETTINGS-001]
        // @MX:REASON: The storage identity of every keyed command; a new command without an id is invisible to the override store.
        action->setObjectName(id);
        Icons::setIcon(action, QLatin1String(icon));
        action->setShortcuts(keys);
        action->setToolTip(keys.isEmpty()
                                   ? text
                                   : QStringLiteral("%1 (%2)").arg(text, keys.first().toString()));
        connect(action, &QAction::triggered, this, handler);
        if (slot) {
            *slot = action;
        }
        return action;
    };
    const auto pane = [this]() -> PaneWidget * { return m_active; };

    // The Total Commander keys; the function keys are shown along the bottom.
    make(QStringLiteral("open"), &a.open, "folder-open", tr("Open"), {}, [pane] { pane()->openCursor(); });
    make(QStringLiteral("view"), &a.view, "eye", tr("View"), {key("F3")}, [this, pane] { showViewer(pane()->cursorPath(), false); });
    make(QStringLiteral("edit"), &a.edit, "square-pen", tr("Edit"), {key("F4")}, [this, pane] { showViewer(pane()->cursorPath(), true); });
    make(QStringLiteral("hexView"), &a.hexView, "binary", tr("Hex view"), {key("Shift+F3")}, [this, pane] {
        const QFileInfo info(pane()->cursorPath());
        if (info.exists() && info.isFile()) {
            HexWindow::open(info.absoluteFilePath(), *m_dialogs, this);
        }
    });
    make(QStringLiteral("newFolder"), &a.newFolder, "folder-plus", tr("New folder"), {key("F7")}, [pane] { pane()->newFolder(); });
    make(QStringLiteral("newFile"), &a.newFile, "file-plus", tr("New file"), {key("Ctrl+N")}, [pane] { pane()->newFile(); });
    make(QStringLiteral("rename"), &a.rename, "text-cursor-input", tr("Rename"), {key("Shift+F6"), key("F2")},
         [pane] { pane()->renameCursor(); });
    make(QStringLiteral("copy"), &a.copy, "copy", tr("Copy"), {key("F5")}, [pane] { pane()->copyToOtherPane(); });
    a.copy->setToolTip(tr("Copy the selected items to the other pane (F5)"));
    // @MX:NOTE: [SPEC-CLIP-001] NoRole keeps the macOS menu bar from merging or hiding "Cut", "Copy" and "Paste",
    // which Qt's text heuristic gives the system menu roles, and from taking this action, also called "Copy", out of File
    a.copy->setMenuRole(QAction::NoRole);
    make(QStringLiteral("move"), &a.move, "folder-input", tr("Move"), {key("F6")}, [pane] { pane()->moveToOtherPane(); });
    a.move->setToolTip(tr("Move the selected items to the other pane (F6)"));
    // @MX:NOTE: [SPEC-UNDO-001] NoRole keeps "Undo" and "Redo" in this window's own Edit menu,
    // beside the Cut, Copy and Paste they sit over, instead of merged into the macOS menu bar's
    // system Edit menu; WidgetWithChildrenShortcut is what leaves the text fields' and the
    // editor's own text undo alone: the shortcut is only looked for in a file list and below.
    // Made without `make` because they have no icon (the icon set has no undo
    // glyph for them yet), as the text copies are; the platform keys are theirs.
    a.undo = new QAction(tr("Undo"), this);
    a.undo->setObjectName(QStringLiteral("undo"));
    a.undo->setShortcuts({QKeySequence(QKeySequence::Undo)});
    a.redo = new QAction(tr("Redo"), this);
    a.redo->setObjectName(QStringLiteral("redo"));
    a.redo->setShortcuts({QKeySequence(QKeySequence::Redo)});
    connect(a.undo, &QAction::triggered, this, [this] { undoLast(); });
    connect(a.redo, &QAction::triggered, this, [this] { redoLast(); });
    for (QAction *action : {a.undo, a.redo}) {
        action->setToolTip(QStringLiteral("%1 (%2)").arg(
                action->text(), action->shortcut().toString(QKeySequence::PortableText)));
        action->setMenuRole(QAction::NoRole);
        action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        for (PaneWidget *widget : {m_left, m_right}) {
            widget->files()->addAction(action);
        }
    }
    make(QStringLiteral("cut"), &a.cut, "scissors", tr("Cut"), {key("Ctrl+X")}, [pane] { pane()->cutSelected(); });
    a.cut->setToolTip(tr("Cut the selected items, to move them by a paste (Ctrl+X)"));
    make(QStringLiteral("copyToClipboard"), &a.copyToClipboard, "copy", tr("Copy"), {key("Ctrl+C")}, [pane] { pane()->copySelected(); });
    a.copyToClipboard->setToolTip(tr("Copy the selected items to the clipboard (Ctrl+C)"));
    make(QStringLiteral("paste"), &a.paste, "clipboard-paste", tr("Paste"), {key("Ctrl+V")}, [pane] { pane()->paste(); });
    a.paste->setToolTip(tr("Paste what was copied or cut into this folder (Ctrl+V)"));
    // @MX:NOTE: [SPEC-CLIPHIST-001]
    // WidgetWithChildrenShortcut keeps Ctrl+Shift+V out of text fields (paste-plain).
    make(QStringLiteral("clipboardHistory"), &a.clipboardHistory, "clipboard-list", tr("Clipboard history"), {key("Ctrl+Shift+V")},
         [this] { showClipboardHistory(); });
    a.clipboardHistory->setToolTip(tr("Show the clipboard history (Ctrl+Shift+V)"));
    a.cut->setMenuRole(QAction::NoRole);
    a.copyToClipboard->setMenuRole(QAction::NoRole);
    a.paste->setMenuRole(QAction::NoRole);
    a.clipboardHistory->setMenuRole(QAction::NoRole);
    for (QAction *action : {a.cut, a.copyToClipboard, a.paste, a.clipboardHistory}) {
        action->setShortcutContext(Qt::WidgetWithChildrenShortcut);
        for (PaneWidget *widget : {m_left, m_right}) {
            widget->files()->addAction(action);
        }
    }
    // @MX:NOTE: [SPEC-PATH-001] the three text copies are made without `make` because they have
    // no icon, and get no shortcut on purpose, so that no key is taken from a text field.
    a.copyPathAndName = new QAction(tr("Copy path and name"), this);
    a.copyName = new QAction(tr("Copy name"), this);
    a.copyPath = new QAction(tr("Copy path"), this);
    for (QAction *action : {a.copyPathAndName, a.copyName, a.copyPath}) {
        action->setToolTip(action->text());
        action->setMenuRole(QAction::NoRole);
    }
    connect(a.copyPathAndName, &QAction::triggered, this, [pane] { pane()->copyPaths(); });
    connect(a.copyName, &QAction::triggered, this, [pane] { pane()->copyNames(); });
    connect(a.copyPath, &QAction::triggered, this, [pane] { pane()->copyDirectoryPath(); });
    // The context menu takes the three as one group; the Edit menu shows them
    // one under the other, so they are added there themselves.
    m_copyTextMenu = new QMenu(tr("Copy to clipboard"), this);
    m_copyTextMenu->addAction(a.copyPathAndName);
    m_copyTextMenu->addAction(a.copyName);
    m_copyTextMenu->addAction(a.copyPath);
    QList<QKeySequence> trashKeys = {key("F8"), key("Del")};
    QList<QKeySequence> eraseKeys = {key("Shift+F8"), key("Shift+Del")};
#ifdef Q_OS_MACOS
    // What a Mac keyboard has: Cmd+Backspace moves to the Trash as Finder
    // does, Option+Backspace is free here. The Del of the first two keys is
    // fn+Backspace there, which is no way to work.
    trashKeys += {key("Ctrl+Backspace"), key("Alt+Backspace")};
    eraseKeys += {key("Ctrl+Shift+Backspace")};
#endif
    make(QStringLiteral("trash"), &a.trash, "trash", tr("Delete"), trashKeys, [pane] { pane()->deleteSelected(false); });
    a.trash->setToolTip(tr("Move the selected items to the Trash (F8)"));
    make(QStringLiteral("erase"), &a.erase, "eraser", tr("Delete for good"), eraseKeys,
         [pane] { pane()->deleteSelected(true); });
    a.erase->setToolTip(tr("Delete the selected items for good (Shift+F8)"));
    make(QStringLiteral("terminal"), &a.terminal, "terminal", tr("Open terminal here"), {key("Ctrl+Alt+T")},
         [pane] { pane()->openTerminalHere(); });

    // The tools act on this pane's selection and folder.
    make(QStringLiteral("multiRename"), &a.multiRename, "square-pen", tr("Multi-rename"), {key("Ctrl+M")}, [this, pane] {
        QStringList files = pane()->selectedPaths();
        if (files.isEmpty() && !pane()->cursorPath().isEmpty()) {
            files = {pane()->cursorPath()};
        }
        MultiRenameWindow *window = MultiRenameWindow::open(files, *m_dialogs, m_undoJournal, this);
        // The window's Undo button runs the very undo the Edit menu's Undo
        // runs: one path, on the worker thread.
        window->setUndoTrigger([this] { undoLast(); });
    });
    make(QStringLiteral("duplicates"), &a.duplicates, "copy", tr("Find duplicate files"), {key("Ctrl+Shift+D")}, [this, pane] {
        DuplicatesWindow::open(pane()->directory(), *m_dialogs, this);
    });
    make(QStringLiteral("search"), &a.search, "search", tr("Search files"), {key("Ctrl+F3")}, [this, pane] {
        SearchWindow::open(pane()->directory(), *m_dialogs, this);
    });
    make(QStringLiteral("checksum"), &a.checksum, "list-checks", tr("Checksums"), {}, [this, pane] {
        // The file under the cursor is hashed, or checked against a checksum
        // file when it is one.
        ChecksumWindow::open(pane()->cursorPath().isEmpty() ? pane()->directory()
                                                            : pane()->cursorPath(),
                             *m_dialogs, this);
    });
    // Two selected files are compared; with less chosen, the window opens
    // with what there is and the sides are filled in there.
    make(QStringLiteral("compare"), &a.compare, "git-compare", tr("Compare files"), {key("Ctrl+Shift+C")}, [this, pane] {
        const QStringList files = pane()->selectedPaths();
        CompareWindow::open(files.value(0), files.value(1), *m_dialogs, this);
    });
    make(QStringLiteral("compareFolders"), &a.compareFolders, "arrow-left-right", tr("Compare folders"), {}, [this, pane] {
        PaneWidget *active = pane();
        PaneWidget *other = (active == m_left) ? m_right : m_left;
        FolderCompareWindow *w =
            FolderCompareWindow::open(active->directory(), other->directory(), *m_dialogs, this);
        connect(w, &FolderCompareWindow::applyRequested, this,
                [this](const QStringList &leftPaths, const QStringList &rightPaths) {
                    m_left->selectPaths(leftPaths);
                    m_right->selectPaths(rightPaths);
                });
    });
    make(QStringLiteral("compressZip"), &a.compressZip, "file-archive", tr("Compress to .zip"), {},
         [pane] { pane()->compressSelected(Archives::Format::Zip); });
    make(QStringLiteral("compressTar"), &a.compressTar, "file-archive", tr("Compress to .tar"), {},
         [pane] { pane()->compressSelected(Archives::Format::Tar); });
    make(QStringLiteral("extractHere"), &a.extractHere, "folder-open", tr("Extract here"), {},
         [pane] { pane()->extractSelected(Archives::ExtractMode::Here); });
    make(QStringLiteral("extractOwnFolder"), &a.extractOwnFolder, "folder-plus", tr("Extract to its own folder"), {},
         [pane] { pane()->extractSelected(Archives::ExtractMode::OwnFolder); });
    make(QStringLiteral("extractOtherPane"), &a.extractOtherPane, "folder-input", tr("Extract to the other pane"), {},
         [this, pane] {
             PaneWidget *other = (pane() == m_left) ? m_right : m_left;
             pane()->extractSelected(Archives::ExtractMode::OtherPane, other->directory());
         });

    a.commandLine = make(QString(), nullptr, "terminal", tr("Command line"), {key("Ctrl+K")},
                         [this] {
                             m_commandLine->setFocus(Qt::OtherFocusReason);
                             m_commandLine->setHistory(Settings::commandHistory());
                         });
    make(QStringLiteral("back"), &a.back, "arrow-left", tr("Back"), {key("Alt+Left")}, [pane] { pane()->goBack(); });
    make(QStringLiteral("forward"), &a.forward, "arrow-right", tr("Forward"), {key("Alt+Right")}, [pane] { pane()->goForward(); });
    make(QStringLiteral("up"), &a.up, "arrow-up", tr("Up"), {key("Alt+Up")}, [pane] { pane()->goUp(); });
    make(QStringLiteral("home"), &a.home, "house", tr("Home"), {key("Alt+Home")}, [pane] { pane()->goHome(); });
    make(QStringLiteral("typePath"), &a.typePath, "corner-down-left", tr("Type a path"), {key("Ctrl+G")}, [pane] { pane()->typePath(); });
    make(QStringLiteral("flat"), &a.flat, "list-tree", tr("Flat view"), {key("Ctrl+B")},
         [this, pane] { pane()->setShowsFlat(m_actions.flat->isChecked()); });
    a.flat->setCheckable(true);
    make(QStringLiteral("flatSelected"), &a.flatSelected, "list-tree", tr("Flat view (selected folders)"),
         {key("Ctrl+Shift+B")}, [pane] { pane()->setShowsFlatSelected(); });
    make(QStringLiteral("bigFiles"), &a.bigFiles, "arrow-down-wide-narrow", tr("Find big files"), {},
         [this, pane] { pane()->setShowsBigFiles(m_actions.bigFiles->isChecked()); });
    a.bigFiles->setCheckable(true);
    make(QStringLiteral("addToBasket"), &a.addToBasket, "", tr("Add to basket"), {},
         [this, pane] { m_basket->addPaths(pane()->selectedPaths()); });
    make(QStringLiteral("showBasket"), &a.showBasket, "", tr("Show basket"), {},
         [this, pane] { pane()->showBasket(m_basket->paths()); });
    make(QStringLiteral("removeFromBasket"), &a.removeFromBasket, "", tr("Remove from basket"), {},
         [this, pane] { m_basket->removePaths(pane()->selectedPaths()); });
    make(QStringLiteral("clearBasket"), &a.clearBasket, "", tr("Clear basket"), {},
         [this] { m_basket->clear(); });
#ifdef Q_OS_MACOS
    make(QStringLiteral("spotlightSearch"), &a.spotlightSearch, "search", tr("Spotlight &Search..."), {}, [this, pane] {
        bool ok = false;
        const QString query = QInputDialog::getText(
                this, tr("Spotlight Search"), tr("Search Mac by name:"),
                QLineEdit::Normal, QString(), &ok);
        if (ok && !query.trimmed().isEmpty()) {
            pane()->showSpotlightSearch(query.trimmed());
        }
    });
    make(QStringLiteral("recents"), &a.recents, "clock", tr("&Recents"), {}, [this, pane] {
        pane()->showRecents();
    });
#endif
    make(QStringLiteral("selectGroup"), &a.selectGroup, "list-checks", tr("Select group"), {key("Ctrl++"), key("Ctrl+=")},
         [this] { selectGroup(true); });
    make(QStringLiteral("unselectGroup"), &a.unselectGroup, "list-checks", tr("Unselect group"), {key("Ctrl+-")},
         [this] { selectGroup(false); });
    make(QStringLiteral("properties"), &a.properties, "info", tr("Properties"),
         {key("Alt+Enter"),
#ifdef Q_OS_MACOS
          key("Ctrl+I")
#endif
         },
         [this, pane] {
             QStringList paths = pane()->selectedPaths();
             if (paths.isEmpty() && !pane()->cursorPath().isEmpty()) {
                 paths = {pane()->cursorPath()};
             }
             auto *properties = new PropertiesWindow(paths, this);
             properties->setAttribute(Qt::WA_DeleteOnClose);
             properties->show();
         });
    make(QStringLiteral("refresh"), &a.refresh, "refresh-cw", tr("Refresh"), {key("Ctrl+R")}, [pane] { pane()->refresh(); });
    make(QStringLiteral("filter"), &a.filter, "list-filter", tr("Filter"), {key("Ctrl+F")}, [pane] { pane()->showFilter(); });
    make(QStringLiteral("selectAll"), &a.selectAll, "list-checks", tr("Select all"), {key("Ctrl+A")}, [pane] { pane()->selectAll(); });

#ifdef Q_OS_MACOS
    const char *hiddenKeys = "Ctrl+Shift+H";  // Cmd+H hides the app there
#else
    const char *hiddenKeys = "Ctrl+H";
#endif
    // An open eye once hidden files are shown; refreshActions() swaps them.
    a.hidden = make(QString(), nullptr, "eye-off", tr("Show hidden files"), {key(hiddenKeys)},
                    [pane] { pane()->toggleHidden(); });
    a.hidden->setCheckable(true);
    a.folderSizes = make(QString(), nullptr, "list-filter", tr("Show folder sizes"), {key("Ctrl+L")},
                         [pane] { pane()->toggleFolderSizes(); });
    a.folderSizes->setCheckable(true);
    // The thumbnails: a switch per pane, for the session only. Ctrl+Shift+1
    // turns it, beside Ctrl+1 for the tiles.
    a.thumbnails = make(QString(), nullptr, "image", tr("Thumbnails"), {key("Ctrl+Shift+1")},
                        [pane] { pane()->toggleThumbnails(); });
    a.thumbnails->setCheckable(true);
    // The tile view: Ctrl+1 swaps the active pane between the detailed list
    // and the tiles. It is enabled only while the pane's thumbnails switch
    // is on — while the switch is off, the key does nothing.
    a.tiles = make(QString(), nullptr, "layout-grid", tr("Tiles"), {key("Ctrl+1")},
                   [pane] { pane()->toggleTiles(); });
    a.tiles->setCheckable(true);
    a.brief = make(QString(), nullptr, nullptr, tr("Brief"), {key("Ctrl+F1")},
                   [pane] { pane()->setLook(Look::Brief); });
    a.brief->setCheckable(true);
    a.details = make(QString(), nullptr, nullptr, tr("Full"), {key("Ctrl+F2")},
                     [pane] { pane()->setLook(Look::Details); });
    a.details->setCheckable(true);
    a.folderTree = make(QString(), nullptr, "folder-tree", tr("Folder tree"), {key("Ctrl+Shift+T")},
                        [pane] { pane()->toggleFolderTree(); });
    a.folderTree->setCheckable(true);
    a.naturalOrder = new QAction(tr("Natural sort order"), this);
    a.naturalOrder->setCheckable(true);
    connect(a.naturalOrder, &QAction::triggered, this, [this, pane](bool checked) {
        pane()->files()->fileModel()->setNaturalOrder(checked);
        Settings::setNaturalOrder(checked);
        refreshActions();
    });
    a.foldersFirst = new QAction(tr("Folders before files"), this);
    a.foldersFirst->setCheckable(true);
    connect(a.foldersFirst, &QAction::triggered, this, [this, pane](bool checked) {
        pane()->files()->fileModel()->setFoldersFirst(checked);
        Settings::setFoldersFirst(checked);
        refreshActions();
    });
    a.quickPreview = make(QStringLiteral("quickPreview"), &a.quickPreview, "eye", tr("Quick preview"), {key("Ctrl+Q")},
                          [this] {
                              const bool show = m_actions.quickPreview->isChecked();
                              Settings::setQuickPreview(show);
                              if (m_preview) {
                                  m_preview->setVisible(show);
                                  if (show) {
                                      updatePreview();
                                  }
                              }
                          });
    a.quickPreview->setCheckable(true);

    make(QStringLiteral("toggleTerminalPane"), &a.toggleTerminalPane, "terminal", tr("Terminal Pane"), {key("Ctrl+`")},
         [this]() { toggleTerminalPane(); });
    a.toggleTerminalPane->setCheckable(true);

    make(QStringLiteral("newTab"), &a.newTab, "plus", tr("New tab"), {key("Ctrl+T")}, [pane] { pane()->addTab(); });
#ifdef Q_OS_MACOS
    // Cmd+Tab and Cmd+Shift+Tab switch applications and windows there.
    const char *nextTabKeys = "Ctrl+Alt+Right";
    const char *previousTabKeys = "Ctrl+Alt+Left";
#else
    const char *nextTabKeys = "Ctrl+Tab";
    const char *previousTabKeys = "Ctrl+Shift+Tab";
#endif
    make(QStringLiteral("nextTab"), &a.nextTab, "chevrons-right", tr("Next tab"), {key(nextTabKeys)}, [pane] { pane()->nextTab(); });
    make(QStringLiteral("previousTab"), &a.previousTab, "chevrons-left", tr("Previous tab"), {key(previousTabKeys)},
         [pane] { pane()->previousTab(); });
    make(QStringLiteral("closeTab"), &a.closeTab, "x", tr("Close tab"), {key("Ctrl+W")}, [pane] { pane()->closeCurrentTab(); });
    make(QStringLiteral("reopenTab"), &a.reopenTab, "refresh-cw", tr("Reopen closed tab"), {key("Ctrl+Shift+W")},
         [pane] { pane()->reopenClosedTab(); });
    make(QStringLiteral("openInLeftPane"), &a.openInLeftPane, "arrow-left", tr("Open in left pane"), {key("Ctrl+Left")},
         [this, pane] {
             if (typesText(QApplication::focusWidget()))
                 return;
             m_left->navigateTo(targetFolderForCursor(pane()));
         });
    make(QStringLiteral("openInRightPane"), &a.openInRightPane, "arrow-right", tr("Open in right pane"), {key("Ctrl+Right")},
         [this, pane] {
             if (typesText(QApplication::focusWidget()))
                 return;
             m_right->navigateTo(targetFolderForCursor(pane()));
         });
    make(QStringLiteral("openInNewTab"), &a.openInNewTab, "folder-plus", tr("Open in new tab"), {key("Ctrl+Up")},
         [pane] {
             if (typesText(QApplication::focusWidget()))
                 return;
             PaneWidget *p = pane();
             const QString cursor = p->cursorPath();
             if (!cursor.isEmpty() && QFileInfo(cursor).isDir())
                 p->addTab(cursor);
         });
    make(QStringLiteral("swapPanes"), &a.swapPanes, "arrow-left-right", tr("Swap panes"), {key("Ctrl+U")}, [this] {
        const int leftIdx = m_splitter->indexOf(m_left);
        const int rightIdx = m_splitter->indexOf(m_right);
        if (leftIdx >= 0 && rightIdx >= 0) {
            m_splitter->insertWidget(leftIdx, m_right);
            m_splitter->insertWidget(rightIdx, m_left);
        }
        const bool leftHidden = !m_left->isVisible();
        const bool rightHidden = !m_right->isVisible();
        if (leftHidden || rightHidden) {
            PaneWidget *wasHidden = leftHidden ? m_left : m_right;
            PaneWidget *wasShown = leftHidden ? m_right : m_left;
            wasShown->hide();
            wasHidden->show();
            Settings::setHiddenPane(wasShown == m_left ? 0 : 1);
            setActivePane(wasHidden);
            wasHidden->setFocusToFiles();
        }
    });
    // Ctrl+D is Total Commander's hotlist: the list of folders, from where
    // the active pane jumps to one. Adding a folder is in the list itself.
    make(QStringLiteral("hotlist"), &a.hotlist, "star", tr("Directory hotlist"), {key("Ctrl+D")}, [this] {
        m_favorites->popup(m_active->mapToGlobal(QPoint(6, 0)));
    });
    make(QStringLiteral("addFavorite"), &a.addFavorite, "star", tr("Add this folder to the favorites"), {}, [this] {
        const QString folder = m_active->directory();
        if (folder.isEmpty()) {
            return;
        }
        const QVector<Settings::Bookmark> bookmarks = Settings::bookmarks();
        for (const Settings::Bookmark &bookmark : bookmarks) {
            if (bookmark.path == folder) {
                return;
            }
        }
        QVector<Settings::Bookmark> updated = bookmarks;
        Settings::Bookmark added;
        added.name = QDir(folder).dirName();
        added.path = folder;
        updated.append(added);
        Settings::setBookmarks(updated);
    });
    make(QStringLiteral("saveWorkspace"), &a.saveWorkspace, "folder-plus", tr("Save tabs as workspace…"), {}, [this] {
        saveWorkspace();
    });
    m_biggerText = new QAction(tr("&Bigger text"), this);
    m_biggerText->setObjectName(QStringLiteral("biggerText"));
    Icons::setIcon(m_biggerText, "a-arrow-up");
    m_biggerText->setShortcut(key("Ctrl+Alt+="));
    connect(m_biggerText, &QAction::triggered, this, [this] { zoomText(1.1); });
    m_smallerText = new QAction(tr("&Smaller text"), this);
    m_smallerText->setObjectName(QStringLiteral("smallerText"));
    Icons::setIcon(m_smallerText, "a-arrow-down");
    m_smallerText->setShortcut(key("Ctrl+Alt+-"));
    connect(m_smallerText, &QAction::triggered, this, [this] { zoomText(1.0 / 1.1); });
    m_normalText = new QAction(tr("&Normal size"), this);
    connect(m_normalText, &QAction::triggered, this, [this] { zoomText(-1); });

    make(QStringLiteral("palette"), &a.palette, "command", tr("Command palette"), {key("Ctrl+Shift+P")}, [this] {
        m_palette->setCommands(gatherCommands());
        m_palette->open(this);
    });

    make(QStringLiteral("settings"), &a.settings, "settings", tr("Settings…"), {key("Ctrl+,")},
         [this] { openSettings(); });
    a.settings->setMenuRole(QAction::PreferencesRole);
    make(QStringLiteral("exportSettings"), &a.exportSettings, "export", tr("Export Settings…"), {},
         [this] { exportSettings(); });
    make(QStringLiteral("importSettings"), &a.importSettings, "import", tr("Import Settings…"), {},
         [this] { importSettings(); });

    for (PaneWidget *pane : {m_left, m_right}) {
        pane->followKey(a.newTab, PaneWidget::KeyedSurface::NewTab);
        pane->followKey(a.closeTab, PaneWidget::KeyedSurface::CloseTab);
        pane->followKey(a.filter, PaneWidget::KeyedSurface::Filter);
    }

    captureBornShortcuts();

    m_updater = new Updater(this);
    m_updaterCheck = new QAction(tr("Check for &updates…"), this);
    connect(m_updaterCheck, &QAction::triggered, this, [this] { m_updater->check(this); });
    m_updaterAtStart = new QAction(tr("Check for updates at &startup"), this);
    m_updaterAtStart->setCheckable(true);
    m_updaterAtStart->setChecked(Settings::updatesAtStart());
    connect(m_updaterAtStart, &QAction::toggled, this, [this](bool on) {
        Settings::setUpdatesAtStart(on);
    });
    if (Settings::updatesAtStart() && QApplication::platformName() != QLatin1String("offscreen")) {
        QTimer::singleShot(2000, this, [this] { m_updater->check(this); });
    }

    make(QStringLiteral("about"), &a.about, "info", tr("About Rust Commander"), {}, [this] { AboutDialog(this).exec(); });

    m_theme = new QActionGroup(this);
    for (Theme::Mode mode : {Theme::Mode::System, Theme::Mode::Light, Theme::Mode::Dark}) {
        const QString name = mode == Theme::Mode::System  ? tr("Like the system")
                             : mode == Theme::Mode::Light ? tr("Light")
                                                          : tr("Dark");
        QAction *action = m_theme->addAction(name);
        action->setCheckable(true);
        action->setData(Theme::modeName(mode));
        m_themeMenu->addAction(action);
    }
    m_themeMenu->addSeparator();
    // The famous schemes, each its own palette.
    const QList<QPair<const char *, const char *>> schemes = {
        {"solarized-light", "Solarized Light"}, {"solarized-dark", "Solarized Dark"},
        {"monokai", "Monokai"},                 {"gruvbox-dark", "Gruvbox Dark"},
        {"dracula", "Dracula"},                 {"nord", "Nord"},
        {"one-dark", "One Dark"}};
    for (const auto &scheme : schemes) {
        QAction *action = m_theme->addAction(QCoreApplication::translate("Theme", scheme.second));
        action->setCheckable(true);
        action->setData(QLatin1String(scheme.first));
        m_themeMenu->addAction(action);
    }
    const QString currentScheme = Settings::scheme();
    for (QAction *action : m_theme->actions()) {
        const QString data = action->data().toString();
        action->setChecked(data == Theme::modeName(Settings::themeMode())
                           || data == currentScheme);
    }
    connect(m_theme, &QActionGroup::triggered, this, [this](QAction *action) {
        const QString name = action->data().toString();
        if (name == QStringLiteral("system") || name == QStringLiteral("light")
            || name == QStringLiteral("dark")) {
            const Theme::Mode mode = Theme::modeFromName(name, Theme::Mode::System);
            Settings::setThemeMode(mode);
            Settings::setScheme(QStringLiteral("default"));
            Theme::apply(mode, QStringLiteral("default"));
        } else {
            Settings::setScheme(name);
            Theme::apply(Settings::themeMode(), name);
        }
    });

    m_quit = new QAction(tr("Quit"), this);
    m_quit->setObjectName(QStringLiteral("quit"));
    Icons::setIcon(m_quit, "log-out");
    m_quit->setMenuRole(QAction::QuitRole);
    m_quit->setShortcuts({QKeySequence(QKeySequence::Quit), key("Ctrl+Q")});
    connect(m_quit, &QAction::triggered, this, &QWidget::close);

    // The one fixed door to the operations window. Made without `make`
    // because it has no icon, and with NoRole so the macOS menu bar keeps it
    // in the Window menu instead of a system one (as the text copies are).
    a.operations = new QAction(tr("&Operations"), this);
    a.operations->setMenuRole(QAction::NoRole);
    a.operations->setEnabled(false);  // it exists while operations do
    connect(a.operations, &QAction::triggered, this, [this] { m_runner->showOperationsWindow(); });

    a.secondPane = new QAction(tr("Second pane"), this);
    a.secondPane->setMenuRole(QAction::NoRole);
    a.secondPane->setCheckable(true);
    a.secondPane->setChecked(true);
    a.secondPane->setShortcut(key("Ctrl+Shift+U"));
    connect(a.secondPane, &QAction::toggled, this, &MainWindow::setSecondPaneVisible);

    a.stackPanes = new QAction(tr("One under the other"), this);
    a.stackPanes->setMenuRole(QAction::NoRole);
    a.stackPanes->setCheckable(true);
    a.stackPanes->setChecked(false);
    connect(a.stackPanes, &QAction::toggled, this, &MainWindow::setStacked);

    // What the panes' context menus offer, besides their own.
    m_menuInventory = {
        {QStringLiteral("ctx.view"), a.view},
        {QStringLiteral("ctx.edit"), a.edit},
        {QStringLiteral("ctx.rename"), a.rename},
        {QStringLiteral("ctx.copy"), a.copy},
        {QStringLiteral("ctx.move"), a.move},
        {QStringLiteral("ctx.trash"), a.trash},
        {QStringLiteral("ctx.erase"), a.erase},
        {QStringLiteral("ctx.compressZip"), a.compressZip},
        {QStringLiteral("ctx.compressTar"), a.compressTar},
        {QStringLiteral("ctx.extractHere"), a.extractHere},
        {QStringLiteral("ctx.extractOwnFolder"), a.extractOwnFolder},
        {QStringLiteral("ctx.extractOtherPane"), a.extractOtherPane},
        {QStringLiteral("ctx.newFolder"), a.newFolder},
        {QStringLiteral("ctx.newFile"), a.newFile},
        {QStringLiteral("ctx.cut"), a.cut},
        {QStringLiteral("ctx.copyToClipboard"), a.copyToClipboard},
        {QStringLiteral("ctx.paste"), a.paste},
        {QStringLiteral("ctx.copyText"), m_copyTextMenu->menuAction()},
        {QStringLiteral("ctx.selectAll"), a.selectAll},
        {QStringLiteral("ctx.properties"), a.properties},
        {QStringLiteral("ctx.flat"), a.flat},
        {QStringLiteral("ctx.flatSelected"), a.flatSelected},
        {QStringLiteral("ctx.bigFiles"), a.bigFiles},
        {QStringLiteral("ctx.addToBasket"), a.addToBasket},
        {QStringLiteral("ctx.showBasket"), a.showBasket},
        {QStringLiteral("ctx.removeFromBasket"), a.removeFromBasket},
        {QStringLiteral("ctx.clearBasket"), a.clearBasket},
    };
    m_left->setMenuItems(m_menuInventory);
    m_right->setMenuItems(m_menuInventory);

    // What each pane's row of buttons holds, with what of that pane says
    // whether there is something for the button to do.
    m_toolbarInventory = {
        {QStringLiteral("pane.open"), nullptr, &PaneWidget::hasCursor, PaneWidget::Item::Button},
        {QStringLiteral("pane.terminal"), nullptr, nullptr, PaneWidget::Item::Button},
        {QStringLiteral("pane.theme"), nullptr, nullptr, PaneWidget::Item::ThemeMenu},
        {QStringLiteral("sep.theme"), nullptr, nullptr, PaneWidget::Item::Separator},
        {QStringLiteral("sep.tools"), nullptr, nullptr, PaneWidget::Item::Separator},
        {QStringLiteral("win.folderTree"), a.folderTree, &PaneWidget::showsFolderTree},
        {QStringLiteral("win.clipboardHistory"), a.clipboardHistory, nullptr},
        {QStringLiteral("win.hotlist"), a.hotlist, nullptr},
        {QStringLiteral("win.compare"), a.compare, nullptr},
        {QStringLiteral("win.biggerText"), m_biggerText, nullptr},
        {QStringLiteral("win.smallerText"), m_smallerText, nullptr},
        {QStringLiteral("sep.navigation"), nullptr, nullptr, PaneWidget::Item::Separator},
        {QStringLiteral("win.back"), a.back, &PaneWidget::canGoBack},
        {QStringLiteral("win.forward"), a.forward, &PaneWidget::canGoForward},
        {QStringLiteral("win.up"), a.up, nullptr},
        {QStringLiteral("win.home"), a.home, nullptr},
        {QStringLiteral("win.refresh"), a.refresh, nullptr},
        {QStringLiteral("sep.work"), nullptr, nullptr, PaneWidget::Item::Separator},
        {QStringLiteral("win.paste"), a.paste, &PaneWidget::canPaste},
        {QStringLiteral("win.newFolder"), a.newFolder, nullptr},
        {QStringLiteral("win.newFile"), a.newFile, nullptr},
        {QStringLiteral("win.rename"), a.rename, &PaneWidget::hasCursor},
        {QStringLiteral("win.copy"), a.copy, &PaneWidget::hasWork},
        {QStringLiteral("win.move"), a.move, &PaneWidget::hasWork},
        {QStringLiteral("win.trash"), a.trash, &PaneWidget::hasWork},
        {QStringLiteral("sep.views"), nullptr, nullptr, PaneWidget::Item::Separator},
        {QStringLiteral("win.hidden"), a.hidden, &PaneWidget::showsHidden},
        {QStringLiteral("win.folderSizes"), a.folderSizes, &PaneWidget::showsFolderSizes},
        {QStringLiteral("win.thumbnails"), a.thumbnails, &PaneWidget::showsThumbnails},
    };
    m_left->setActions(m_toolbarInventory);
    m_right->setActions(m_toolbarInventory);

    for (PaneWidget *pane : {m_left, m_right}) {
        connect(pane, &PaneWidget::toolBarMenuRequested, this, [this, pane](const QPoint &pos) {
            QMenu menu(this);
            pane->fillToolBarMenu(&menu);
            menu.exec(pos);
        });
        connect(pane, &PaneWidget::customizeToolBarRequested, this, [this] {
            openBarDialog(false);
        });
        connect(pane, &PaneWidget::customizeContextMenuRequested, this, [this] {
            openBarDialog(true);
        });
    }
}

void MainWindow::createMenus()
{
    const Actions &a = m_actions;
    QMenu *file = menuBar()->addMenu(tr("&File"));
    file->addAction(a.open);
    file->addAction(a.view);
    file->addAction(a.edit);
    file->addAction(a.hexView);
    file->addSeparator();
    file->addAction(a.newFolder);
    file->addAction(a.newFile);
    file->addAction(a.rename);
    file->addSeparator();
    file->addAction(a.copy);
    file->addAction(a.move);
    file->addAction(a.trash);
    file->addAction(a.erase);
    file->addSeparator();
    file->addAction(a.compressZip);
    file->addAction(a.compressTar);
    file->addAction(a.extractHere);
    file->addAction(a.extractOwnFolder);
    file->addAction(a.extractOtherPane);
    file->addSeparator();
    file->addAction(a.terminal);
    file->addSeparator();
    file->addAction(a.search);
    file->addAction(a.multiRename);
    file->addAction(a.duplicates);
    file->addAction(a.checksum);
    file->addAction(a.compare);
    file->addAction(a.compareFolders);
    file->addSeparator();
    file->addAction(a.selectGroup);
    file->addAction(a.unselectGroup);
    file->addAction(a.properties);
    file->addSeparator();
    file->addAction(a.closeTab);
    file->addAction(a.reopenTab);
    file->addSeparator();
    file->addAction(a.settings);
    file->addAction(a.exportSettings);
    file->addAction(a.importSettings);
    file->addSeparator();
    file->addAction(m_quit);

    QMenu *edit = menuBar()->addMenu(tr("&Edit"));
    edit->addAction(a.undo);
    edit->addAction(a.redo);
    edit->addSeparator();
    edit->addAction(a.cut);
    edit->addAction(a.copyToClipboard);
    edit->addAction(a.paste);
    edit->addSeparator();
    edit->addAction(a.copyPathAndName);
    edit->addAction(a.copyName);
    edit->addAction(a.copyPath);
    edit->addSeparator();
    edit->addAction(a.clipboardHistory);

    QMenu *go = menuBar()->addMenu(tr("&Go"));
    go->addAction(a.back);
    go->addAction(a.forward);
    go->addAction(a.up);
    go->addAction(a.home);
    go->addAction(a.typePath);
    go->addSeparator();
    go->addAction(a.flat);
    go->addAction(a.flatSelected);
    go->addAction(a.bigFiles);
    go->addSeparator();
    go->addAction(a.addToBasket);
    go->addAction(a.showBasket);
    go->addAction(a.removeFromBasket);
    go->addAction(a.clearBasket);
#ifdef Q_OS_MACOS
    go->addAction(a.spotlightSearch);
    go->addAction(a.recents);
#endif
    go->addSeparator();
    m_volumes = go->addMenu(tr("&Volumes"));
    Icons::setIcon(m_volumes->menuAction(), "hard-drive");
    connect(m_volumes, &QMenu::aboutToShow, this, &MainWindow::fillVolumes);
    auto *favMenu = new FavoritesMenu(
            tr("F&avorites"), go,
            [this](const QList<QUrl> &urls, const QString &target, Qt::DropAction action, bool ask) {
                if (m_active) {
                    m_active->dropped(urls, target, action, ask);
                }
            });
    go->addMenu(favMenu);
    m_favorites = favMenu;
    connect(m_favorites, &QMenu::aboutToShow, this, &MainWindow::fillFavorites);
    m_workspaces = go->addMenu(tr("&Workspaces"));
    Icons::setIcon(m_workspaces->menuAction(), "folder-input");
    connect(m_workspaces, &QMenu::aboutToShow, this, &MainWindow::fillWorkspaces);
    go->addAction(a.hotlist);

    QMenu *view = menuBar()->addMenu(tr("&View"));
    view->addAction(a.refresh);
    view->addAction(a.filter);
    view->addAction(a.selectAll);
    view->addSeparator();
    view->addAction(a.hidden);
    view->addAction(a.folderSizes);
    view->addAction(a.folderTree);
    view->addAction(a.naturalOrder);
    view->addAction(a.foldersFirst);
    view->addAction(a.quickPreview);
    view->addAction(a.toggleTerminalPane);
    view->addAction(a.thumbnails);
    view->addAction(a.tiles);
    view->addAction(a.brief);
    view->addAction(a.details);
    view->addSeparator();
    view->addAction(a.newTab);
    view->addAction(a.nextTab);
    view->addAction(a.previousTab);
    view->addAction(a.swapPanes);
    view->addAction(a.secondPane);
    view->addAction(a.stackPanes);
    view->addMenu(m_themeMenu);


    view->addSeparator();
    view->addAction(m_biggerText);
    view->addAction(m_smallerText);
    view->addAction(m_normalText);
    view->addSeparator();
    view->addAction(a.palette);
    m_keyRowAction = new QAction(tr("Function-key row"), this);
    m_keyRowAction->setCheckable(true);
    m_keyRowAction->setChecked(Settings::keyRowVisible());
    connect(m_keyRowAction, &QAction::toggled, this, [this](bool on) {
        Settings::setKeyRowVisible(on);
        if (!m_keyRowButtons.isEmpty()) {
            for (QToolButton *btn : m_keyRowButtons) {
                btn->setVisible(on);
            }
        }
    });
    view->addAction(m_keyRowAction);

    QMenu *windowMenu = menuBar()->addMenu(tr("&Window"));
    windowMenu->addAction(a.operations);

    QMenu *help = menuBar()->addMenu(tr("&Help"));
    help->addAction(m_updaterCheck);
    help->addAction(m_updaterAtStart);
    help->addSeparator();
    help->addAction(a.about);

    // (The remembered text size is applied at the end of the constructor,
    // once every pane exists.)
}

void MainWindow::createKeyRow()
{
    // Along the bottom, like Total Commander's row: the function keys as
    // buttons, for anyone who would rather click.
    m_keyRow = new QWidget;
    m_keyRow->setObjectName("keyRow");
    auto *layout = new QHBoxLayout(m_keyRow);
    layout->setContentsMargins(6, 4, 6, 6);
    layout->setSpacing(4);
    // @MX:WARN: [SPEC-BARS-001] Only the eight buttons are hidden; hiding m_keyRow itself would hide the command line.
    m_keyRowButtons.clear();
    const bool showButtons = Settings::keyRowVisible();
    const QList<QAction *> row = {m_actions.view, m_actions.edit,     m_actions.copy, m_actions.move,
                                  m_actions.newFolder, m_actions.rename, m_actions.trash, m_actions.erase};
    for (QAction *action : row) {
        // Not the action's own button: that shows the action's text, which
        // has no key in it.
        auto *button = new QToolButton;
        button->setText(action->shortcuts().first().toString() + QLatin1String("  ") + action->text());
        // The keys belong to the file list; a button that keeps focus would
        // stand between Space and the row under the cursor.
        button->setFocusPolicy(Qt::NoFocus);
        connect(button, &QToolButton::clicked, action, &QAction::trigger);
        const auto follow = [button, action] {
            button->setEnabled(action->isEnabled());
            button->setToolTip(action->toolTip());
            button->setText(action->shortcuts().isEmpty()
                                ? action->text()
                                : action->shortcuts().first().toString() + QLatin1String("  ") + action->text());
        };
        connect(action, &QAction::changed, button, follow);
        follow();
        button->setVisible(showButtons);
        m_keyRowButtons.append(button);
        layout->addWidget(button);
    }
    layout->addStretch(1);
    layout->addWidget(m_commandLine, 1);
    m_version = new QLabel(tr("Rust Commander %1").arg(QLatin1String(APP_VERSION)));
    layout->addWidget(m_version);
}

// What was typed is parsed against the folder shown of the active pane, and
// carried out: cd, view, edit, a file that is there, or a program to start.
void MainWindow::createCommandLine()
{
    m_commandLine = new CommandLine;
    connect(m_commandLine, &CommandLine::commandEntered, this, [this](const QString &line) {
        runCommandLine();
        Q_UNUSED(line)
    });
    connect(m_commandLine, &CommandLine::focusRequested, this,
            [this] { m_active->setFocusToFiles(); });
    // The focus of the key row belongs to the file list; the command line is
    // reached by its key, and its Esc hands the keys back.
    m_commandLine->setFocusPolicy(Qt::StrongFocus);
}

void MainWindow::createPalette()
{
    m_palette = new CommandPalette(this);
    connect(m_palette, &CommandPalette::finished, this, [this] {
        m_active->setFocusToFiles();
    });
}

// @MX:ANCHOR: [SPEC-PALETTE-001]
// @MX:REASON: The one definition of "what a command is": a command appears in the palette
// iff its action sits in a menu-bar menu or in a pane's context menu; a tool-bar-only
// action is not listed, and a new SPEC registers a command by putting it in a menu, not here.
QVector<CommandPalette::Command> MainWindow::gatherCommands() const
{
    QVector<CommandPalette::Command> out;
    QSet<QString> seen;

    auto stripMnemonic = [](QString s) {
        s.remove(QLatin1Char('&'));
        return s;
    };

    auto addAction = [&](QAction *act) {
        const QString text = stripMnemonic(act->text());
        if (text.isEmpty())
            return;
        QStringList allKeys;
        for (const QKeySequence &seq : act->shortcuts())
            allKeys.append(seq.toString());
        const QString dedupe = text + QLatin1Char('\0') + allKeys.join(QLatin1Char(','));
        if (seen.contains(dedupe))
            return;
        seen.insert(dedupe);
        const QString firstKey = allKeys.isEmpty() ? QString() : allKeys.first();
        out.append({act, text, firstKey});
    };

    auto walkMenu = [&](auto &self, QMenu *menu, bool enabledOnly) -> void {
        if (!menu)
            return;
        const bool isDynamic = (menu == m_volumes || menu == m_favorites || menu == m_workspaces);
        if (isDynamic) {
            QMetaObject::invokeMethod(menu, "aboutToShow");
            enabledOnly = true;
        }
        for (QAction *act : menu->actions()) {
            if (act->isSeparator())
                continue;
            if (act->menu()) {
                self(self, act->menu(), enabledOnly);
            } else {
                if (enabledOnly && !act->isEnabled())
                    continue;
                addAction(act);
            }
        }
    };

    for (QAction *top : menuBar()->actions()) {
        if (top->menu())
            walkMenu(walkMenu, top->menu(), false);
    }

    if (m_active) {
        QMenu ctx;
        m_active->fillContextMenu(&ctx);
        walkMenu(walkMenu, &ctx, false);
    }

    return out;
}

// Marks or unmarks every visible row whose name answers to any of the
// patterns the dialog holds.
// Steps the text size by `factor`, or resets it to the system size when
// `factor` is negative, and remembers the result.
void MainWindow::zoomText(double factor)
{
    double scale = factor < 0 ? 1.0 : qBound(0.5, Settings::textScale() * factor, 3.0);
    Settings::setTextScale(scale);
    Theme::applyTextScale(scale);
}

void MainWindow::selectGroup(bool select)
{
    qWarning() << "PROBE selectGroup" << select;
    SelectGroupDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    const QStringList patterns = dialog.patterns();
    if (patterns.isEmpty()) {
        return;
    }
    const SelectGroupDialog::What what = dialog.what();
    QAbstractItemModel *list = m_active->files()->model();
    QItemSelectionModel *marks = m_active->files()->selectionModel();
    for (int row = 0; row < list->rowCount(); ++row) {
        const QModelIndex first = list->index(row, 0);
        const bool isDir = first.data(FileModel::IsDirRole).toBool();
        if ((what == SelectGroupDialog::What::Files && isDir)
            || (what == SelectGroupDialog::What::Folders && !isDir)) {
            continue;
        }
        const QString name = first.data().toString();
        const bool matches = std::any_of(patterns.cbegin(), patterns.cend(),
                                         [&name](const QString &pattern) {
                                             return QRegularExpression::fromWildcard(
                                                        pattern, Qt::CaseInsensitive)
                                                        .match(name)
                                                        .hasMatch();
                                         });
        if (!matches) {
            continue;
        }
        QItemSelection range;
        range.select(first.siblingAtColumn(0), first.siblingAtColumn(FileModel::ColumnCount - 1));
        marks->select(range, select ? QItemSelectionModel::Select : QItemSelectionModel::Deselect);
    }
}

void MainWindow::runCommandLine()
{
    const QString typed = m_commandLine->text();
    m_commandLine->clear();
    CommandLine::Command command;
    QString error;
    if (!CommandLine::parse(typed, m_active->directory(), &command, &error)) {
        if (!error.isEmpty()) {
            m_dialogs->tell(tr("Command line"), error);
        }
        return;
    }
    // Remembered for the arrow keys, with the newest first, at most 30.
    QStringList history = Settings::commandHistory();
    history.removeAll(typed);
    history.append(typed);
    while (history.size() > 30) {
        history.removeFirst();
    }
    Settings::setCommandHistory(history);

    switch (command.kind) {
    case CommandLine::Kind::Navigate:
        m_active->navigateTo(command.path);
        break;
    case CommandLine::Kind::View:
        showViewer(command.path, false);
        break;
    case CommandLine::Kind::Edit:
        showViewer(command.path, true);
        break;
    case CommandLine::Kind::Open:
        if (!Shell::open(command.path)) {
            m_dialogs->tell(tr("Command line"), tr("%1 could not be opened.").arg(command.path));
        }
        break;
    case CommandLine::Kind::Launch:
        if (!QProcess::startDetached(command.program, command.arguments)) {
            m_dialogs->tell(tr("Command line"),
                            tr("%1 could not be started.").arg(command.program));
        }
        break;
    }
    m_commandLine->setHistory(Settings::commandHistory());
    m_active->setFocusToFiles();
}

void MainWindow::setActivePane(PaneWidget *pane)
{
    if (!pane || m_active == pane) {
        return;
    }
    m_active = pane;
    m_left->setActive(pane == m_left);
    m_right->setActive(pane == m_right);
    // The active pane is where the keys go. A field someone is typing in
    // keeps its place; anything else in this window that held the focus
    // gives it to the file list, so that Space marks and Enter opens there.
    QWidget *focus = QApplication::focusWidget();
    if (!focus || (focus->window() == this && !typesText(focus))) {
        pane->setFocusToFiles();
    }
    refreshActions();
    if (m_preview && m_preview->isVisible()) {
        updatePreview();
    }
    if (m_terminal && m_terminal->isVisible() && Settings::terminalPaneSyncToPane()) {
        m_terminal->cdTo(pane->directory());
    }
}

void MainWindow::updatePreview()
{
    if (!m_preview) return;
    m_preview->setPath(m_active ? m_active->cursorPath() : QString());
}

void MainWindow::switchPane(bool backwards)
{
    if (!m_left->isVisible() || !m_right->isVisible()) {
        return;
    }
    setActivePane(m_active == m_left ? m_right : m_left);
    m_active->setFocusToFiles();
}

void MainWindow::transfer(PaneWidget *from, const QStringList &paths, bool move)
{
    PaneWidget *to = from == m_left ? m_right : m_left;
    const QString target = to->directory();
    if (target.isEmpty() || paths.isEmpty()) {
        return;
    }
    if (target == from->directory()) {
        m_dialogs->tell(move ? tr("Move") : tr("Copy"), tr("Both panes show the same folder."));
        return;
    }
    if (move) {
        from->moveTo(target, paths);
    } else {
        from->copyTo(target, paths);
    }
}

void MainWindow::refreshActions()
{
    PaneWidget *pane = m_active;
    if (!pane) {
        return;
    }
    // There is work when something is marked; when nothing is, the row under
    // the cursor stands for the selection.
    const bool work = !pane->selectedPaths().isEmpty() || !pane->cursorPath().isEmpty();
    const bool cursor = !pane->cursorPath().isEmpty();
    // Copy path needs no row: the folder shown is always there to give.
    for (QAction *action : {m_actions.copy, m_actions.move, m_actions.trash, m_actions.erase,
                            m_actions.cut, m_actions.copyToClipboard, m_actions.copyPathAndName,
                            m_actions.copyName, m_actions.compressZip, m_actions.compressTar}) {
        action->setEnabled(work);
    }
    QStringList effective = pane->selectedPaths();
    if (effective.isEmpty() && !pane->cursorPath().isEmpty()) {
        effective = {pane->cursorPath()};
    }
    const bool oneArchive = effective.size() == 1 && Archives::isArchive(effective.first());
    const bool allArchives = !effective.isEmpty()
        && std::all_of(effective.cbegin(), effective.cend(), Archives::isArchive);
    PaneWidget *other = (pane == m_left) ? m_right : m_left;
    const bool otherDiffers = other && (other->directory() != pane->directory());
    m_actions.extractHere->setEnabled(oneArchive);
    m_actions.extractOtherPane->setEnabled(oneArchive && otherDiffers);
    m_actions.extractOwnFolder->setEnabled(allArchives);
    // What the clipboard holds, not what this pane shows.
    m_actions.paste->setEnabled(pane->canPaste());
    // What the history holds, and the step its top names.
    m_actions.undo->setEnabled(m_undoJournal->canUndo());
    m_actions.undo->setText(m_undoJournal->undoText());
    m_actions.redo->setEnabled(m_undoJournal->canRedo());
    m_actions.redo->setText(m_undoJournal->redoText());
    for (QAction *action : {m_actions.open, m_actions.view, m_actions.edit, m_actions.rename}) {
        action->setEnabled(cursor);
    }
    const QFileInfo cursorInfo(pane->cursorPath());
    m_actions.hexView->setEnabled(cursor && cursorInfo.exists() && cursorInfo.isFile());
    m_actions.back->setEnabled(pane->canGoBack());
    m_actions.forward->setEnabled(pane->canGoForward());
    m_actions.hidden->setChecked(pane->files()->fileModel()->showHidden());
    m_actions.folderSizes->setChecked(pane->showsFolderSizes());
    m_actions.thumbnails->setChecked(pane->showsThumbnails());
    // Ctrl+1 only while the thumbnails are on: the look swap has nothing to
    // swap between without the previews.
    m_actions.tiles->setEnabled(pane->showsThumbnails());
    m_actions.tiles->setChecked(pane->showsTiles());
    m_actions.brief->setChecked(pane->look() == Look::Brief);
    m_actions.details->setChecked(pane->look() == Look::Details);
    m_actions.flat->setChecked(pane->showsFlat());
    m_actions.bigFiles->setChecked(pane->showsBigFiles());
    const bool hasBasketTarget = !pane->selectedPaths().isEmpty();
    m_actions.addToBasket->setEnabled(hasBasketTarget);
    m_actions.removeFromBasket->setEnabled(pane->showsBasket() && hasBasketTarget);
    m_actions.clearBasket->setEnabled(!m_basket->isEmpty());
    m_actions.folderTree->setChecked(pane->showsFolderTree());
    m_actions.naturalOrder->setChecked(pane->files()->fileModel()->naturalOrder());
    m_actions.foldersFirst->setChecked(pane->files()->fileModel()->foldersFirst());
    // An open eye over files that are shown, a closed one over files that are not.
    Icons::setIcon(m_actions.hidden, m_actions.hidden->isChecked() ? "eye" : "eye-off");
}

// The Undo command's work: the newest step of the history reversed as an
// operation — the runner's worker thread, the progress window, its Stop —
// and both panes refreshed by the runner's finished when it is over.
void MainWindow::undoLast()
{
    UndoJournal::Step step = m_undoJournal->stepForUndo();
    if (step.title.isEmpty()) {
        return;
    }
    // A step that cannot be undone is skipped, not a block: it is taken off
    // the history, said so, and the next Undo reaches the step under it.
    if (!step.undoable) {
        QString why;
        for (const UndoJournal::Record &record : step.items) {
            if (record.kind == UndoJournal::Record::Kind::NotUndoable) {
                why = record.a;
            }
        }
        m_dialogs->tell(tr("Undo"), tr("%1 cannot be undone: %2.").arg(step.title, why));
        m_undoJournal->commitSkipped();
        return;
    }
    // The worker fills the step's marks and the trash paths; the outcome is
    // committed here, when the job is over.
    auto worked = std::make_shared<UndoJournal::Step>(step);
    auto result = std::make_shared<UndoJournal::Result>();
    m_runner->run(step.title,
                  [this, worked, result](FileOps::Progress &progress, FileOps::OverwritePrompt &,
                                         QString *, FileOps::Recorder *) {
                      *result = m_undoJournal->reverse(*worked, progress);
                      // False with an empty error: stopped by the user.
                      return !result->stopped;
                  },
                  [this, worked, result](const QString &) {
                      for (const QString &report : result->reports) {
                          m_dialogs->tell(tr("Undo"), report);
                      }
                      if (result->reports.isEmpty() || result->reversed > 0 || result->stopped) {
                          m_undoJournal->commitUndo(*worked);
                      } else {
                          // Nothing was reversed: a dead step is dropped, so
                          // that the next Undo reaches the step under it.
                          m_undoJournal->commitSkipped();
                      }
                  });
}

// The Redo command's work: the same shape, the stacks exchanged, the records
// re-applied forward.
void MainWindow::redoLast()
{
    UndoJournal::Step step = m_undoJournal->stepForRedo();
    if (step.title.isEmpty()) {
        return;
    }
    auto worked = std::make_shared<UndoJournal::Step>(step);
    auto result = std::make_shared<UndoJournal::Result>();
    m_runner->run(step.title,
                  [this, worked, result](FileOps::Progress &progress, FileOps::OverwritePrompt &,
                                         QString *, FileOps::Recorder *) {
                      *result = m_undoJournal->reapply(*worked, progress);
                      return !result->stopped;
                  },
                  [this, worked, result](const QString &) {
                      for (const QString &report : result->reports) {
                          m_dialogs->tell(tr("Redo"), report);
                      }
                      if (result->reports.isEmpty() || result->reversed > 0 || result->stopped) {
                          m_undoJournal->commitRedo(*worked);
                      } else {
                          m_undoJournal->commitSkipped(true);
                      }
                  });
}

void MainWindow::showViewer(const QString &path, bool edit)
{
    // Only files: there is nothing to show as text in a folder.
    const QFileInfo info(path);
    if (!info.exists() || !info.isFile()) {
        return;
    }
    // A picture goes to the image viewer, whichever key asked for it: F4 on
    // one shows it too, for there is nothing in a picture to edit.
    const QString absolute = info.absoluteFilePath();
    if (Thumbnails::isImagePath(absolute)) {
        ImageViewerWindow::open(absolute, imageSiblings(absolute), this);
        return;
    }
    if (!HexWindow::looksText(absolute)) {
        HexWindow::open(absolute, *m_dialogs, this);
        return;
    }
    ViewerWindow::open(path, edit ? ViewerWindow::Mode::Edit : ViewerWindow::Mode::View,
                       *m_dialogs, this);
}

QStringList MainWindow::imageSiblings(const QString &path) const
{
    QStringList siblings;
    const FileProxyModel *model = m_active ? m_active->files()->fileModel() : nullptr;
    if (model && model->indexForPath(path).isValid()) {
        // The pane's rows, in the order the pane lists them.
        for (int row = 0; row < model->rowCount(); ++row) {
            const QString rowPath = model->index(row, FileModel::NameColumn)
                                            .data(FileModel::PathRole).toString();
            if (Thumbnails::isImagePath(rowPath)) {
                siblings.append(rowPath);
            }
        }
        return siblings;
    }
    // A typed path (the command line), not a row: the folder on disk, by name.
    const QFileInfoList entries =
            QDir(QFileInfo(path).absolutePath()).entryInfoList(QDir::Files, QDir::Name);
    for (const QFileInfo &entry : entries) {
        if (Thumbnails::isImagePath(entry.absoluteFilePath())) {
            siblings.append(entry.absoluteFilePath());
        }
    }
    return siblings;
}

void MainWindow::fillVolumes()
{
    m_volumes->clear();
    for (const Shell::Volume &volume : Shell::volumes()) {
        QAction *action = m_volumes->addAction(volume.name);
        action->setToolTip(volume.root);
        const QString root = QDir::fromNativeSeparators(volume.root);
        connect(action, &QAction::triggered, this,
                [this, root] { m_active->navigateTo(root); });
    }
}

void MainWindow::fillFavorites()
{
    m_favorites->clear();
    m_favorites->addAction(m_actions.addFavorite);
    const QVector<Settings::Bookmark> bookmarks = Settings::bookmarks();
    if (bookmarks.isEmpty()) {
        QAction *none = m_favorites->addAction(tr("(nothing yet)"));
        none->setEnabled(false);
        return;
    }
    m_favorites->addSeparator();
    QMenu *remove = m_favorites->addMenu(tr("Remove"));
    for (const Settings::Bookmark &bookmark : bookmarks) {
        const QString path = bookmark.path;
        QAction *open = m_favorites->addAction(bookmark.name);
        open->setToolTip(path);
        open->setData(path);
        connect(open, &QAction::triggered, this, [this, path] { m_active->navigateTo(path); });
        QAction *gone = remove->addAction(bookmark.name);
        connect(gone, &QAction::triggered, this, [this, path] { removeFavorite(path); });
    }
}

void MainWindow::removeFavorite(const QString &path)
{
    QVector<Settings::Bookmark> kept;
    for (const Settings::Bookmark &bookmark : Settings::bookmarks()) {
        if (bookmark.path != path) {
            kept.append(bookmark);
        }
    }
    Settings::setBookmarks(kept);
}

// The list is read and rebuilt on every open, as the favorites are: the save
// first, "(nothing yet)" while none is stored, otherwise a separator, an
// entry per workspace and a Remove workspace submenu with the same names.
void MainWindow::fillWorkspaces()
{
    m_workspaces->clear();
    // clear() keeps the Remove submenu of the fill before alive (its menu
    // action is the submenu's own): it is deleted here, so that refilling
    // does not pile up hidden menus.
    const QList<QMenu *> staleSubmenus = m_workspaces->findChildren<QMenu *>();
    for (QMenu *stale : staleSubmenus) {
        delete stale;
    }
    m_workspaces->addAction(m_actions.saveWorkspace);
    const QVector<Settings::Workspace> workspaces = Settings::workspaces();
    if (workspaces.isEmpty()) {
        QAction *none = m_workspaces->addAction(tr("(nothing yet)"));
        none->setEnabled(false);
        return;
    }
    m_workspaces->addSeparator();
    for (const Settings::Workspace &workspace : workspaces) {
        const QString name = workspace.name;
        QAction *open = m_workspaces->addAction(name);
        // Where the workspace goes: the first folder of each pane.
        open->setToolTip(workspace.left.value(0).path + "\n" + workspace.right.value(0).path);
        connect(open, &QAction::triggered, this, [this, name] { applyWorkspace(name); });
    }
    QMenu *remove = m_workspaces->addMenu(tr("Remove workspace"));
    for (const Settings::Workspace &workspace : workspaces) {
        const QString name = workspace.name;
        QAction *gone = remove->addAction(name);
        connect(gone, &QAction::triggered, this, [this, name] { removeWorkspace(name); });
    }
}

void MainWindow::saveWorkspace()
{
    const std::optional<QString> name =
            m_dialogs->askText(tr("Name the workspace"), tr("Name of the workspace:"));
    // An empty answer, blank spaces or a cancel: nothing is stored.
    if (!name || name->trimmed().isEmpty()) {
        return;
    }
    const QString workspaceName = name->trimmed();
    Settings::Workspace saved;
    saved.name = workspaceName;
    saved.left = workspaceTabsOf(m_left->tabStates());
    saved.right = workspaceTabsOf(m_right->tabStates());
    QVector<Settings::Workspace> workspaces = Settings::workspaces();
    // A name that is saved already: asked, and replaced where it stands, so
    // the list keeps the user's save order.
    for (int i = 0; i < workspaces.size(); ++i) {
        if (workspaces[i].name == workspaceName) {
            const Dialogs::Answer overwrite =
                    m_dialogs->ask(tr("Save workspace"),
                                   tr("There is a workspace named %1 already. Overwrite it?")
                                           .arg(workspaceName));
            if (overwrite != Dialogs::Answer::Yes) {
                return;
            }
            workspaces[i] = saved;
            Settings::setWorkspaces(workspaces);
            return;
        }
    }
    workspaces.append(saved);
    Settings::setWorkspaces(workspaces);
}

void MainWindow::applyWorkspace(const QString &name)
{
    // Both panes go back in one step, without questions, as a hotlist entry
    // does. A folder that is gone shows as a restart shows it: a quiet tab.
    for (const Settings::Workspace &workspace : Settings::workspaces()) {
        if (workspace.name == name) {
            m_left->setTabStates(tabStatesOf(workspace.left));
            m_right->setTabStates(tabStatesOf(workspace.right));
            return;
        }
    }
}

void MainWindow::removeWorkspace(const QString &name)
{
    QVector<Settings::Workspace> kept;
    for (const Settings::Workspace &workspace : Settings::workspaces()) {
        if (workspace.name != name) {
            kept.append(workspace);
        }
    }
    Settings::setWorkspaces(kept);
}

// @MX:ANCHOR: [SPEC-PANELS-001] captures the two-pane divider only while both panes are shown.
void MainWindow::captureDivider()
{
    if (!m_left->isVisible() || !m_right->isVisible()) {
        return;
    }
    if (m_splitter->orientation() == Qt::Vertical) {
        m_dividerVertical = m_splitter->saveState();
    } else {
        m_dividerHorizontal = m_splitter->saveState();
    }
}

void MainWindow::setSecondPaneVisible(bool show)
{
    if (!show) {
        captureDivider();
        PaneWidget *toHide = m_active == m_left ? m_right : m_left;
        toHide->hide();
        Settings::setHiddenPane(toHide == m_left ? 0 : 1);
    } else {
        m_left->show();
        m_right->show();
        const QByteArray &state = m_splitter->orientation() == Qt::Vertical
            ? m_dividerVertical
            : m_dividerHorizontal;
        if (!state.isEmpty()) {
            m_splitter->restoreState(state);
        } else {
            m_splitter->setSizes({1, 1});
        }
        Settings::setHiddenPane(-1);
    }
}

void MainWindow::setStacked(bool stacked)
{
    captureDivider();
    m_splitter->setOrientation(stacked ? Qt::Vertical : Qt::Horizontal);
    if (m_left->isVisible() && m_right->isVisible()) {
        const QByteArray &state = stacked ? m_dividerVertical : m_dividerHorizontal;
        if (!state.isEmpty()) {
            m_splitter->restoreState(state);
        } else {
            m_splitter->setSizes({1, 1});
        }
    }
    Settings::setStackedLayout(stacked);
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_splitter->handle(1)) {
        if (event->type() == QEvent::MouseButtonDblClick) {
            m_splitter->setSizes({1, 1});
            m_dividerJustReset = true;
            return true;
        }
        // The release after that double-click would end a drag of the
        // divider to where the pointer is, undoing the reset.
        if (event->type() == QEvent::MouseButtonRelease && m_dividerJustReset) {
            m_dividerJustReset = false;
            return true;
        }
        if (event->type() == QEvent::MouseButtonPress) {
            m_dividerJustReset = false;
        }
    }
    // Some wheel events arrive for receivers that are not widgets at all
    // (macOS reports scroll over the native chrome), and a blind cast of
    // the receiver crashed the app. Command or Control over the window
    // zooms, as the platform convention goes — the tiles of a tile view
    // first, the text everywhere else.
    if (event->type() == QEvent::Wheel && watched->isWidgetType()) {
        auto *wheel = static_cast<QWheelEvent *>(event);
        QWidget *over = static_cast<QWidget *>(watched);
        const Qt::KeyboardModifiers zoomKeys =
                wheel->modifiers() & (Qt::ControlModifier | Qt::MetaModifier);
        if (over && over->window() == this && wheel->buttons() == Qt::NoButton
            && zoomKeys && !wheel->angleDelta().isNull()) {
            // Over the tiles of a pane, the wheel sizes the tiles: the view
            // is asked directly and the event is consumed here, so the
            // pane's own filter never sees it — which is why resizeTiles
            // makes the pane the active one itself. The first FileView up
            // the chain decides: a detailed list keeps the text zoom.
            // @MX:WARN: [AUTO] the tile view must be tried before the text zoom in this branch
            // @MX:REASON: a Ctrl+wheel over the detailed list zooms the text (tests/mainwindow.cpp theTextSizeStepsAndIsRemembered pins it); a branch the other way round would resize tiles there and the text in tiles
            for (QWidget *under = over; under; under = under->parentWidget()) {
                auto *view = qobject_cast<FileView *>(under);
                if (!view) {
                    continue;
                }
                if (view->look() == Look::Tiles) {
                    view->resizeTiles(wheel->angleDelta().y());
                    return true;
                }
                break;
            }
            zoomText(wheel->angleDelta().y() > 0 ? 1.1 : 1.0 / 1.1);
            return true;
        }
    }
    if (event->type() == QEvent::KeyPress) {
        auto *press = static_cast<QKeyEvent *>(event);
        const bool tab = press->key() == Qt::Key_Tab && press->modifiers() == Qt::NoModifier;
        // Ctrl+Tab arrives as Backtab with Ctrl held: that one is a shortcut.
        const bool backwards = (press->key() == Qt::Key_Backtab && !press->modifiers().testFlag(Qt::ControlModifier)
                                && !press->modifiers().testFlag(Qt::AltModifier))
                               || (press->key() == Qt::Key_Tab
                                   && press->modifiers() == Qt::ShiftModifier);
        if (tab || backwards) {
            QWidget *focus = QApplication::focusWidget();
            if (focus && focus->window() == this && !typesText(focus)
                && !QApplication::activePopupWidget()) {
                switchPane(backwards);
                return true;
            }
            return QMainWindow::eventFilter(watched, event);
        }
        // A key that belongs to the file list, pressed while the focus sits
        // elsewhere in this window — on a button, a label, the pane chrome —
        // goes to the file list of the active pane, as in Total Commander.
        // Fields someone types in keep their keys; a view that has the focus
        // already handles its own.
        static const QList<Qt::Key> listKeys = {Qt::Key_Space,     Qt::Key_Insert,
                                                Qt::Key_Return,    Qt::Key_Enter,
                                                Qt::Key_Backspace, Qt::Key_Menu};
        QWidget *focus = QApplication::focusWidget();
        // The last check is for this very forwarding: the event handed to the
        // view comes through the filter once more, and forwarding it again
        // would go on for ever.
        if (focus && focus->window() == this && !typesText(focus)
            && !qobject_cast<FileView *>(focus) && !qobject_cast<FileView *>(watched)
            && !QApplication::activePopupWidget()) {
            const bool bare = press->modifiers() == Qt::NoModifier;
            const bool printable = bare && !press->text().isEmpty()
                                   && press->text().at(0).isPrint()
                                   && press->text().at(0).row() == 0;
            if ((bare && listKeys.contains(press->key())) || printable) {
                if (m_active && m_active->files()) {
                    FileView *view = m_active->files();
                    QKeyEvent forwarded(press->type(), press->key(), press->modifiers(),
                                        press->text(), press->isAutoRepeat(), press->count());
                    const bool taken = QApplication::sendEvent(view, &forwarded);
                    if (taken && forwarded.isAccepted()) {
                        return true;
                    }
                }
            }
        }
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    // Editors with changes are asked first; one that stays open keeps the window.
    for (ViewerWindow *viewer : findChildren<ViewerWindow *>()) {
        if (!viewer->close()) {
            event->ignore();
            return;
        }
    }
    // An image viewer holds nothing that could be lost: closed without a question.
    for (ImageViewerWindow *viewer : findChildren<ImageViewerWindow *>()) {
        viewer->close();
    }
    for (HexWindow *viewer : findChildren<HexWindow *>()) {
        viewer->close();
    }
    Settings::setTabPaths(0, m_left->tabPaths());
    Settings::setTabPaths(1, m_right->tabPaths());
    Settings::setTabNames(0, tabNamesOf(m_left->tabStates()));
    Settings::setTabNames(1, tabNamesOf(m_right->tabStates()));
    Settings::setTabFlags(0, tabFlagsOf(m_left->tabFlags()));
    Settings::setTabFlags(1, tabFlagsOf(m_right->tabFlags()));
    captureDivider();
    const QByteArray &divider = m_splitter->orientation() == Qt::Vertical
        ? m_dividerVertical
        : m_dividerHorizontal;
    Settings::saveLayout(this, divider.isEmpty() ? m_splitter->saveState() : divider);
    if (m_terminal)
        m_terminal->stop();
    event->accept();
}

void MainWindow::toggleTerminalPane()
{
    if (!m_terminal)
        return;

    const bool show = !m_terminal->isVisible();
    m_terminal->setVisible(show);
    if (m_actions.toggleTerminalPane)
        m_actions.toggleTerminalPane->setChecked(show);
    Settings::setTerminalPaneVisible(show);

    if (show) {
        const QString dir = m_active ? m_active->directory() : QString();
        m_terminal->ensureStarted(dir);
        const int sz = Settings::terminalPaneSize();
        const int total = m_outerSplitter->orientation() == Qt::Vertical
            ? m_outerSplitter->height()
            : m_outerSplitter->width();
        if (total > sz + 100)
            m_outerSplitter->setSizes({total - sz, sz});
    }
}

void MainWindow::setTerminalDockPosition(bool right)
{
    if (!m_outerSplitter || !m_terminal)
        return;

    m_outerSplitter->setOrientation(right ? Qt::Horizontal : Qt::Vertical);
    m_terminal->setDockPositionLabel(right);
    Settings::setTerminalPanePosition(right ? QStringLiteral("Right") : QStringLiteral("Bottom"));
}

void MainWindow::showClipboardHistory()
{
    if (!m_historyWindow) {
        m_historyWindow = new ClipboardHistoryWindow(m_history, *m_dialogs, this);
        m_historyWindow->setFolderSource([this] { return m_active ? m_active->directory() : QString(); });
        m_historyWindow->setPasteFiles([this](const QStringList &paths) {
            m_clipboard->copy(paths);
            if (m_active) {
                m_active->paste();
            }
        });
        connect(m_historyWindow, &ClipboardHistoryWindow::folderMayHaveChanged, this, [this] {
            m_left->refresh();
            m_right->refresh();
        });
    }
    m_historyWindow->show();
    m_historyWindow->raise();
    m_historyWindow->activateWindow();
}

void MainWindow::openBarDialog(bool contextMenu)
{
    if (!m_customizeDialog) {
        m_customizeDialog = new CustomizeDialog(this);
        connect(m_customizeDialog, &CustomizeDialog::restoreDefaultsRequested, this, [this] {
            Settings::clearToolBarButtons();
            Settings::clearContextMenuItems();
            m_left->setActions(m_toolbarInventory);
            m_right->setActions(m_toolbarInventory);
        });
    }

    QList<CustomizeDialog::Entry> entries;
    QVector<QString> defaultIds;
    if (contextMenu) {
        QList<PaneWidget::Item> full;
        full.append({QStringLiteral("ctx.open"), nullptr});
        full.append(m_menuInventory);
        full.append({QStringLiteral("ctx.sep"), nullptr, nullptr, PaneWidget::Item::Separator});
        full.append({QStringLiteral("ctx.terminal"), nullptr});
        for (const PaneWidget::Item &item : full) {
            defaultIds.append(item.id);
            QString label;
            QIcon icon;
            if (item.id == QLatin1String("ctx.open")) {
                label = tr("Open");
            } else if (item.id == QLatin1String("ctx.terminal")) {
                label = tr("Terminal");
            } else if (item.action) {
                label = item.action->text();
                icon = item.action->icon();
            }
            entries.append({item.id, label, icon, item.kind == PaneWidget::Item::Separator});
        }
    } else {
        for (const PaneWidget::Item &item : m_toolbarInventory) {
            defaultIds.append(item.id);
            QString label;
            QIcon icon;
            if (item.id == QLatin1String("pane.open")) {
                label = tr("Open");
            } else if (item.id == QLatin1String("pane.terminal")) {
                label = tr("Terminal");
            } else if (item.kind == PaneWidget::Item::ThemeMenu) {
                label = tr("Theme");
            } else if (item.action) {
                label = item.action->toolTip().isEmpty() ? item.action->text() : item.action->toolTip();
                icon = item.action->icon();
            }
            entries.append({item.id, label, icon, item.kind == PaneWidget::Item::Separator});
        }
    }

    QStringList shownIds;
    if (contextMenu) {
        if (Settings::hasContextMenuItems()) {
            const QVector<QString> resolved =
                    PaneWidget::resolveOrder(defaultIds, Settings::contextMenuItems());
            shownIds = QStringList(resolved.begin(), resolved.end());
        } else {
            shownIds = QStringList(defaultIds.begin(), defaultIds.end());
        }
    } else {
        if (Settings::hasToolBarButtons()) {
            const QVector<QString> resolved =
                    PaneWidget::resolveOrder(defaultIds, Settings::toolBarButtons());
            shownIds = QStringList(resolved.begin(), resolved.end());
        } else {
            shownIds = QStringList(defaultIds.begin(), defaultIds.end());
        }
    }

    disconnect(m_customizeDialog, &CustomizeDialog::applied, this, nullptr);
    connect(m_customizeDialog, &CustomizeDialog::applied, this, [this, contextMenu](const QStringList &ids) {
        if (contextMenu) {
            Settings::setContextMenuItems(ids);
        } else {
            Settings::setToolBarButtons(ids);
            m_left->setActions(m_toolbarInventory);
            m_right->setActions(m_toolbarInventory);
        }
    });

    m_customizeDialog->setEntries(entries, shownIds,
                                  contextMenu ? tr("Customize context menu") : tr("Customize tool bar"));
    m_customizeDialog->exec();
}

// @MX:WARN: [SPEC-SETTINGS-001]
// @MX:REASON: The born keys must be read before applyStoredShortcuts() runs; a capture taken afterwards stores the override as the "default", and Reset gives the stored key back.
void MainWindow::captureBornShortcuts()
{
    m_bornShortcuts.clear();
    for (QAction *action : findChildren<QAction *>()) {
        const QString id = action->objectName();
        if (!id.isEmpty() && !action->shortcuts().isEmpty())
            m_bornShortcuts.insert(id, action->shortcuts());
    }
}

void MainWindow::applyStoredShortcuts()
{
    for (auto it = m_bornShortcuts.cbegin(); it != m_bornShortcuts.cend(); ++it) {
        const QKeySequence stored = Settings::shortcutOverride(it.key());
        if (stored.isEmpty())
            continue;
        if (QAction *action = findChild<QAction *>(it.key())) {
            action->setShortcuts({stored});
            refreshKeyedSurfaces(action);
        }
    }
}

// @MX:NOTE: [SPEC-SETTINGS-001] Trailing-parenthesis rule: updates every action tooltip ending with " (key)"; a text that embeds a key elsewhere needs a follower of its own.
void MainWindow::refreshKeyedSurfaces(QAction *action)
{
    if (!action)
        return;
    const QString tip = action->toolTip();
    if (tip.endsWith(QLatin1Char(')'))) {
        const int open = tip.lastIndexOf(QLatin1String(" ("));
        if (open > 0) {
            const QString base = tip.left(open);
            if (action->shortcuts().isEmpty()) {
                action->setToolTip(base);
            } else {
                action->setToolTip(QStringLiteral("%1 (%2)").arg(base, action->shortcuts().first().toString()));
            }
        }
    }
}

QVector<MainWindow::ShortcutEntry> MainWindow::windowShortcuts() const
{
    QVector<ShortcutEntry> out;
    for (QAction *action : findChildren<QAction *>()) {
        if (action->shortcuts().isEmpty())
            continue;
        QString label = action->text();
        label.remove(QLatin1Char('&'));
        out.append({action, label, action->shortcuts(), action->shortcutContext()});
    }
    return out;
}

void MainWindow::openSettings()
{
    if (!m_settingsDialog) {
        m_settingsDialog = new SettingsDialog(*this, m_dialogs, this);
        connect(m_settingsDialog, &QDialog::finished, this, [this] {
            if (m_active && m_active->files())
                m_active->files()->setFocus(Qt::OtherFocusReason);
        });
    }
    m_settingsDialog->openAndRaise();
}

void MainWindow::exportSettings()
{
    const QString filePath = QFileDialog::getSaveFileName(
        this,
        tr("Export Settings"),
        QStringLiteral("rust-commander-settings.json"),
        tr("JSON Files (*.json);;All Files (*)"));
    if (filePath.isEmpty())
        return;

    QString error;
    if (!Settings::exportToJson(filePath, &error)) {
        QMessageBox::warning(this, tr("Export Settings"),
                             tr("Could not export settings:\n%1").arg(error));
        return;
    }

    QMessageBox::information(this, tr("Export Settings"),
                             tr("Settings exported to %1.").arg(filePath));
}

void MainWindow::importSettings()
{
    const QString filePath = QFileDialog::getOpenFileName(
        this,
        tr("Import Settings"),
        QString(),
        tr("JSON Files (*.json);;All Files (*)"));
    if (filePath.isEmpty())
        return;

    QString error;
    if (!Settings::importFromJson(filePath, &error)) {
        QMessageBox::warning(this, tr("Import Settings"),
                             tr("Could not import settings:\n%1").arg(error));
        return;
    }

    Theme::apply(Settings::themeMode(), Settings::scheme());
    if (m_settingsDialog && m_settingsDialog->isVisible())
        m_settingsDialog->openAndRaise();

    QMessageBox::information(
        this,
        tr("Import Settings"),
        tr("Settings imported from %1.\n\nTheme has been updated. "
           "Restart the application if you want to apply all imported preferences "
           "(shortcuts, toolbar, window layout, and tab state).")
            .arg(filePath));
}
