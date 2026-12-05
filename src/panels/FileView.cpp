#include "FileView.h"

#include "FileModel.h"
#include "FileProxyModel.h"
#include "app/Theme.h"

#include <QApplication>
#include <QContextMenuEvent>
#include <QDrag>
#include <QDir>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QLabel>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QRegularExpression>
#include <QPixmap>
#include <QScrollBar>
#include <QStyleOptionViewItem>
#include <QStyledItemDelegate>
#include <QTimerEvent>
#include <QUrl>

#include <algorithm>
#include <functional>

namespace {

constexpr int kEdgeMargin = 24;      // distance from an edge at which a rubber band scrolls
constexpr int kScrollInterval = 60;  // ms between scroll steps
constexpr int kMaxDragImageRows = 6;
constexpr int kMinNameWidth = 120;  // what the Name column keeps in a narrow pane
constexpr int kScrollBarWidth = 10;  // room left for a scrollbar

// Paths differ in case only on Windows.
#ifdef Q_OS_WIN
constexpr Qt::CaseSensitivity kPathCase = Qt::CaseInsensitive;
#else
constexpr Qt::CaseSensitivity kPathCase = Qt::CaseSensitive;
#endif

QStringList localFiles(const QMimeData &mime)
{
    QStringList paths;
    for (const QUrl &url : mime.urls()) {
        if (url.isLocalFile()) {
            paths.append(url.toLocalFile());
        }
    }
    return paths;
}

// Whether `folder` is one of `paths`, or lies inside one of them (those
// being folders): a folder can't go into itself or into its own contents.
bool targetInsideDragged(const QStringList &paths, const QString &folder)
{
    for (const QString &path : paths) {
        if (FileView::isAtOrInside(folder, path)) {
            return true;
        }
    }
    return false;
}

class FileDelegate : public QStyledItemDelegate {
public:
    // `cursorColor` tells which color to outline a row with; an invalid
    // color means no outline. `hideExtensions` is the pane's display choice.
    FileDelegate(QObject *parent, std::function<QColor(int)> cursorColor,
                 std::function<QRect(const QModelIndex &)> rowRect,
                 std::function<bool()> hideExtensions)
        : QStyledItemDelegate(parent)
        , m_cursorColor(std::move(cursorColor))
        , m_rowRect(std::move(rowRect))
        , m_hideExtensions(std::move(hideExtensions))
    {
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        // @MX:WARN: [SPEC-COLS-001] what the model hands out stays the full
        // name; only what is painted may be cut.
        // @MX:REASON: the quick search and Select group read DisplayRole, and
        // opening, renaming and copying read the record — trimming anything
        // but the painted text would break them all.
        // Only names keep their end in view when they don't fit; for a type
        // such as "Portable Document Format" the start matters more.
        if (index.column() != FileModel::NameColumn) {
            opt.textElideMode = Qt::ElideRight;
        } else if (m_hideExtensions() && !index.data(FileModel::IsDirRole).toBool()) {
            // Names without their extension, while the pane says so; a name
            // without an extension, and a folder's dotted name, stay whole.
            const QString extension = fileExtension(opt.text);
            if (!extension.isEmpty()) {
                opt.text.chop(extension.size() + 1);
            }
        }
        const QWidget *widget = opt.widget;
        const QStyle *style = widget ? widget->style() : QApplication::style();
        // The row the cursor stands on gets a soft fill, so that walking
        // with the arrows is visible even where nothing is marked.
        const QColor line = m_cursorColor(index.row());
        if (line.isValid() && !(opt.state & QStyle::State_Selected)) {
            QColor fill = line;
            fill.setAlpha(36);
            painter->fillRect(option.rect, fill);
        }
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, widget);

        // The outline marks the cursor row — over a marked row too, in a
        // color that reads against the mark's fill, so the cursor can be
        // followed everywhere. It is drawn over the whole row; each cell
        // shows the part that falls on it.
        if (qEnvironmentVariableIsSet("RC_PAINT_PROBE")
            && line.isValid()
            && index.column() == 0) {
            qWarning() << "PROBE outline drawn row" << index.row() << "rect" << m_rowRect(index);
        }
        if (!line.isValid()) {
            return;
        }
        QColor outline = line;
        if (opt.state & QStyle::State_Selected) {
            outline = QColor(Qt::white);
            outline.setAlpha(220);
        }
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(outline, 1.0));
        painter->drawRoundedRect(QRectF(m_rowRect(index)).adjusted(1.5, 1.5, -1.5, -1.5), 4, 4);
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(qMax(size.height(), option.fontMetrics.height() + 10));
        return size;
    }

private:
    std::function<QColor(int)> m_cursorColor;
    std::function<QRect(const QModelIndex &)> m_rowRect;
    std::function<bool()> m_hideExtensions;
};

}  // namespace

bool FileView::samePath(const QString &a, const QString &b)
{
    return a.compare(b, kPathCase) == 0;
}

bool FileView::isAtOrInside(const QString &path, const QString &folder)
{
    const QString cleaned = QDir::cleanPath(folder);
    return samePath(path, cleaned) || QDir::cleanPath(path).startsWith(cleaned + QLatin1Char('/'), kPathCase);
}

QString FileView::realPath(const QString &path)
{
    const QString canonical = QFileInfo(path).canonicalFilePath();
    return canonical.isEmpty() ? QDir::cleanPath(path) : canonical;
}

FileView::FileView(QWidget *parent)
    : QTableView(parent)
{
    // A pane that has not chosen anything shows today's four, in today's
    // order, extensions shown.
    m_chosenColumns = fileColumnIds().mid(0, 4);

    setSelectionBehavior(QAbstractItemView::SelectRows);
    setSelectionMode(QAbstractItemView::ExtendedSelection);
    setDragDropMode(QAbstractItemView::DragDrop);
    setDefaultDropAction(Qt::CopyAction);
    setDropIndicatorShown(false);
    setEditTriggers(QAbstractItemView::NoEditTriggers);
    setShowGrid(false);
    setWordWrap(false);
    setAlternatingRowColors(true);
    // Keep the end of a long name, where the extension is.
    setTextElideMode(Qt::ElideMiddle);
    verticalHeader()->hide();
    horizontalHeader()->setHighlightSections(false);

    setItemDelegate(new FileDelegate(this,
                                     [this](int row) -> QColor {
                                         // The cursor is drawn the same whether
                                         // the list has the keyboard or not: a
                                         // faint outline reads as no outline.
                                         return currentIndex().row() == row ? Theme::accent()
                                                                            : QColor();
                                     },
                                     [this](const QModelIndex &index) { return rowRect(index); },
                                     [this] { return m_hideExtensions; }));
}

void FileView::setFileModel(FileProxyModel *model)
{
    m_model = model;
    setModel(model);

    // Every move of the cursor redraws the list: the outline spans all
    // columns, and partial repaints leave pieces of the old one behind.
    connect(selectionModel(), &QItemSelectionModel::currentChanged, this,
            [this](const QModelIndex &, const QModelIndex &) { viewport()->update(); });

    QHeaderView *header = horizontalHeader();
    header->setSectionResizeMode(FileModel::NameColumn, QHeaderView::Stretch);
    header->resizeSection(FileModel::SizeColumn, 92);
    header->resizeSection(FileModel::TypeColumn, 196);
    header->resizeSection(FileModel::ModifiedColumn, 136);
    header->resizeSection(FileModel::CreatedColumn, 136);
    header->resizeSection(FileModel::ExtensionColumn, 72);
    // Clicking a header sorts by that column. A new header indicates
    // "descending", so say "ascending" first or the list would start upside
    // down.
    header->setSortIndicator(FileModel::NameColumn, Qt::AscendingOrder);
    setSortingEnabled(true);
    // The column chooser lives on the header; the menu is built fresh when
    // the user asks for it. The tests ask the builder directly and never run
    // a menu.
    header->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(header, &QHeaderView::customContextMenuRequested, this,
            [this](const QPoint &position) {
                QMenu *menu = buildHeaderMenu(position);
                menu->exec(horizontalHeader()->mapToGlobal(position));
            });
    updateColumns();
}

void FileView::setColumnsShown(const QStringList &ids)
{
    // The same normalisation the stored list gets from Settings::columns,
    // which is where every direct caller's list comes from: an empty list
    // reads as today's four, as a store without the key does; unknown names
    // and repeats are dropped; the Name column cannot be hidden by anybody
    // and always keeps the first place, whatever the list said.
    const QStringList defaults = fileColumnIds().mid(0, 4);
    QStringList chosen;
    for (const QString &id : ids) {
        if (fileColumnFromId(id) >= 0 && !chosen.contains(id)) {
            chosen.append(id);
        }
    }
    if (chosen.isEmpty()) {
        chosen = defaults;
    }
    chosen.removeAll(defaults.first());
    chosen.prepend(defaults.first());
    m_chosenColumns = chosen;

    // The list is the display order: move each section to its place, Name
    // first.
    QHeaderView *header = horizontalHeader();
    for (int target = 1; target < chosen.size(); ++target) {
        const int column = fileColumnFromId(chosen.at(target));
        const int current = header->visualIndex(column);
        if (current >= 0 && current != target) {
            header->moveSection(current, target);
        }
    }
    updateColumns();
    emit columnsChanged();
}

QStringList FileView::columnsShown() const
{
    return m_chosenColumns;
}

void FileView::setHideExtensions(bool hide)
{
    if (m_hideExtensions == hide) {
        return;
    }
    m_hideExtensions = hide;
    viewport()->update();
    emit columnsChanged();
}

QMenu *FileView::buildHeaderMenu(const QPoint &headerPosition)
{
    QHeaderView *header = horizontalHeader();
    const int openedAt = header->logicalIndexAt(headerPosition);

    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);

    // One checkable entry per column other than Name; a check is the pane's
    // choice, so the Name column, which nobody may hide, has no entry.
    for (int column = FileModel::NameColumn + 1; column < FileModel::ColumnCount; ++column) {
        QAction *action = menu->addAction(model()->headerData(column, Qt::Horizontal).toString());
        action->setCheckable(true);
        action->setChecked(m_chosenColumns.contains(fileColumnIds().at(column)));
        connect(action, &QAction::toggled, this,
                [this, column](bool chosen) { setColumnChosen(column, chosen); });
    }

    // The order, one place at a time, for the column the menu was opened on;
    // Name stays first, so the first move left is the edge.
    QAction *left = menu->addAction(tr("Move left"));
    left->setEnabled(openedAt > FileModel::NameColumn && header->visualIndex(openedAt) > 1);
    connect(left, &QAction::triggered, this, [this, openedAt] { moveColumn(openedAt, -1); });
    QAction *right = menu->addAction(tr("Move right"));
    right->setEnabled(openedAt > FileModel::NameColumn
                      && header->visualIndex(openedAt) < FileModel::ColumnCount - 1);
    connect(right, &QAction::triggered, this, [this, openedAt] { moveColumn(openedAt, +1); });

    menu->addSeparator();
    QAction *hide = menu->addAction(tr("Hide extensions"));
    hide->setCheckable(true);
    hide->setChecked(m_hideExtensions);
    connect(hide, &QAction::toggled, this, &FileView::setHideExtensions);
    return menu;
}

void FileView::setColumnChosen(int column, bool chosen)
{
    const QString id = fileColumnIds().at(column);
    if (chosen == m_chosenColumns.contains(id)) {
        return;
    }
    if (chosen) {
        m_chosenColumns.append(id);
    } else {
        m_chosenColumns.removeAll(id);
    }
    syncChosenToHeader();
    updateColumns();
    emit columnsChanged();
}

void FileView::moveColumn(int column, int places)
{
    QHeaderView *header = horizontalHeader();
    const int visual = header->visualIndex(column);
    const int target = visual + places;
    if (column <= FileModel::NameColumn || target <= FileModel::NameColumn
        || target >= FileModel::ColumnCount) {
        return;
    }
    header->moveSection(visual, target);
    syncChosenToHeader();
    updateColumns();
    emit columnsChanged();
}

void FileView::syncChosenToHeader()
{
    QHeaderView *header = horizontalHeader();
    const QStringList chosen = m_chosenColumns;
    QStringList ordered;
    ordered.reserve(chosen.size());
    for (const QString &id : chosen) {
        const int place = header->visualIndex(fileColumnFromId(id));
        int at = 0;
        while (at < ordered.size()
               && header->visualIndex(fileColumnFromId(ordered.at(at))) < place) {
            ++at;
        }
        ordered.insert(at, id);
    }
    m_chosenColumns = ordered;
}

QStringList FileView::selectedPaths() const
{
    QStringList paths;
    if (!selectionModel()) {
        return paths;
    }
    QModelIndexList rows = selectionModel()->selectedRows(FileModel::NameColumn);
    // The selection model keeps its ranges in the order they came about, not
    // the order they are shown in.
    std::sort(rows.begin(), rows.end(),
              [](const QModelIndex &a, const QModelIndex &b) { return a.row() < b.row(); });
    for (const QModelIndex &index : rows) {
        if (const FileEntry *entry = m_model->entry(index)) {
            paths.append(entry->path);
        }
    }
    return paths;
}

QString FileView::currentPath() const
{
    if (const FileEntry *entry = m_model->entry(currentIndex())) {
        return entry->path;
    }
    return selectedPaths().value(0);
}

void FileView::setDragOutEnabled(bool enabled)
{
    setDragEnabled(enabled);
}

bool FileView::dropIsPossible(const QMimeData &mime, const QString &targetFolder)
{
    const QStringList paths = localFiles(mime);
    if (paths.isEmpty() || targetFolder.isEmpty()) {
        return false;
    }
    // Dragged out of the very folder they would land in: nothing to do.
    const QString source = QString::fromUtf8(mime.data(dragSourceFormat));
    if (!source.isEmpty() && samePath(source, targetFolder)) {
        return false;
    }
    return !targetInsideDragged(paths, targetFolder);
}

// @MX:ANCHOR: [SPEC-TABS-001] the one rule for what a drop means; the file list's dropEvent and the
// pane's tab drop both ask it, so their answers cannot drift apart
Qt::DropAction FileView::dropAction(const QMimeData &mime, Qt::KeyboardModifiers modifiers,
                                    bool *ask)
{
    *ask = false;
    if (modifiers & Qt::ControlModifier) {
        return Qt::CopyAction;
    }
    if (modifiers & (Qt::ShiftModifier | Qt::AltModifier)) {
        return Qt::MoveAction;
    }
    if (mime.hasFormat(QString::fromLatin1(dragSourceFormat))) {
        // From this app without a modifier: let the user choose. Files from
        // another app are always copied, never removed from where they are.
        *ask = true;
    }
    return Qt::CopyAction;
}

QRect FileView::rowRect(const QModelIndex &index) const
{
    // Cell rects, as the delegate paints them, are scrolled by the offsets
    // of the headers. The rect ends at the visually last section, which a
    // reordered header may put anywhere among the logical columns; the Name
    // column is pinned to the front, so the left edge stays where it is.
    const int left = columnViewportPosition(0) - horizontalOffset();
    int last = 0;
    int lastVisual = 0;
    for (int column = 1; column < FileModel::ColumnCount; ++column) {
        const int visual = horizontalHeader()->visualIndex(column);
        if (visual > lastVisual) {
            lastVisual = visual;
            last = column;
        }
    }
    const int right = columnViewportPosition(last) - horizontalOffset() + columnWidth(last);
    return QRect(left, rowViewportPosition(index.row()) - verticalOffset(), right - left,
                 rowHeight(index.row()));
}

void FileView::paintEvent(QPaintEvent *event)
{
    if (qEnvironmentVariableIsSet("RC_PAINT_PROBE")) {
        qWarning() << "PROBE paint rect" << event->rect();
    }
    QTableView::paintEvent(event);

    const bool dropOnRow = m_dropRow >= 0;
    const bool rubber = m_press == Press::Rubber && !m_rubber.isNull();
    if (!dropOnRow && !rubber) {
        return;
    }

    QPainter painter(viewport());
    painter.setRenderHint(QPainter::Antialiasing);
    QColor fill = Theme::accent();
    fill.setAlpha(36);
    painter.setBrush(fill);
    painter.setPen(QPen(Theme::accent(), 1.0));

    if (dropOnRow) {
        painter.save();
        painter.translate(horizontalOffset(), verticalOffset());
        painter.drawRoundedRect(QRectF(rowRect(m_model->index(m_dropRow, 0))).adjusted(0.5, 0.5, -0.5, -0.5),
                                4, 4);
        painter.restore();
    }
    if (rubber) {
        painter.drawRoundedRect(QRectF(m_rubber).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
    }
}

// @MX:WARN: [SPEC-COLS-001] the give-away chain below is pinned by
// narrowPanesDropColumns; the chosen set layers on top of it, and a column
// hidden by choice must never be shown by the width rule.
// @MX:REASON: changing which column gives way first or letting the width rule
// resurrect a chosen-away column is a visible regression in every narrow pane.
// The name is what matters; the other columns give way, the type first, when
// the pane is too narrow for all of them. Decided by the view's own width so
// that a scrollbar appearing can't make a column flicker on and off. Only
// the chosen columns walk the chain, in keep-priority order (Size keeps its
// room longest, the newest columns give way first); a column not chosen is
// hidden by choice.
void FileView::updateColumns()
{
    int room = width() - 2 * frameWidth() - kScrollBarWidth - kMinNameWidth;
    const auto fits = [&](int column) {
        if (room < columnWidth(column)) {
            return false;
        }
        room -= columnWidth(column);
        return true;
    };
    bool previous = true;  // the Name column always keeps room to be read
    for (const int column :
         {FileModel::SizeColumn, FileModel::ModifiedColumn, FileModel::TypeColumn,
          FileModel::CreatedColumn, FileModel::ExtensionColumn}) {
        if (!m_chosenColumns.contains(fileColumnIds().at(column))) {
            setColumnHidden(column, true);  // hidden by choice, off the chain
            continue;
        }
        const bool shown = previous && fits(column);
        setColumnHidden(column, !shown);
        previous = shown;
    }
}

void FileView::resizeEvent(QResizeEvent *event)
{
    QTableView::resizeEvent(event);
    updateColumns();
}

void FileView::mousePressEvent(QMouseEvent *event)
{
    m_press = Press::None;
    m_clickedWithoutMoving = false;
    if (event->button() == Qt::LeftButton) {
        m_pressPos = event->position().toPoint();
        m_pointer = m_pressPos;
        m_rubber = QRect();
        const QModelIndex index = indexAt(m_pressPos);
        if (!index.isValid()) {
            // The view can't select from empty space by itself, and its
            // scrolling for its own drag selection would get in the way.
            m_press = Press::Rubber;
            setAutoScroll(false);
        } else if (event->modifiers() != Qt::NoModifier) {
            m_press = Press::None;
        } else {
            // A plain click moves the cursor and says nothing about the
            // marks: they belong to Space and to the clicks that name them
            // (Ctrl+click, a sweep, a band). The base class is still the one
            // that starts a drag, so what it did to the selection on the way
            // is undone, unless the pointer went on to really drag or sweep.
            m_press = selectionModel()->isSelected(index) ? Press::Drag : Press::Sweep;
            m_pressedSelection = selectionModel()->selection();
            moveCursorTo(index.row());
        }
    }
    emit activated();
    QTableView::mousePressEvent(event);
    if (m_press == Press::Drag || m_press == Press::Sweep) {
        selectionModel()->select(m_pressedSelection,
                                 QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }
}

void FileView::mouseMoveEvent(QMouseEvent *event)
{
    const Press press = m_press;
    if (press == Press::Rubber) {
        const QPoint pos = event->position().toPoint();
        m_pointer = pos;
        m_rubber = QRect(m_pressPos, pos).normalized();
        selectRubberRows();
        viewport()->update();

        // Scroll while the band reaches past an edge of the viewport.
        const QRect area = viewport()->rect();
        const bool atEdge = pos.y() <= area.top() + kEdgeMargin || pos.y() >= area.bottom() - kEdgeMargin;
        QScrollBar *bar = verticalScrollBar();
        if (atEdge && bar->maximum() > bar->minimum()) {
            m_scrollTimer.start(kScrollInterval, this);
        } else {
            m_scrollTimer.stop();
        }
    }
    QTableView::mouseMoveEvent(event);
    if (press == Press::Sweep) {
        sweepTo(event->position().toPoint());
    }
    if ((press == Press::Sweep || press == Press::Drag)
        && (event->position().toPoint() - m_pressPos).manhattanLength()
               > QApplication::startDragDistance() + 2) {
        m_clickedWithoutMoving = true;
    }
}

void FileView::mouseReleaseEvent(QMouseEvent *event)
{
    const Press press = m_press;
    const bool clicked = !m_clickedWithoutMoving;
    const QItemSelection pressedSelection = m_pressedSelection;
    m_press = Press::None;
    m_scrollTimer.stop();
    QTableView::mouseReleaseEvent(event);

    if (press == Press::Sweep && !clicked) {
        sweepTo(event->position().toPoint());
    }
    if (press == Press::Rubber) {
        setAutoScroll(true);
        // The base class ends a press with its own idea of what should be
        // selected; the band has the last word.
        if (!m_rubber.isNull()) {
            selectRubberRows();
        }
        m_rubber = QRect();
        viewport()->update();
    }
    // A click, as against a drag or a sweep, ends where it began: the marks
    // are what they were before it.
    if ((press == Press::Drag || press == Press::Sweep) && clicked) {
        selectionModel()->select(pressedSelection,
                                 QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }
}

void FileView::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        const QModelIndex index = indexAt(event->position().toPoint());
        if (index.isValid()) {
            emit openRequested(index);
        }
    }
    QTableView::mouseDoubleClickEvent(event);
}

void FileView::contextMenuEvent(QContextMenuEvent *event)
{
    const QModelIndex index = indexAt(event->pos());
    if (index.isValid() && !selectionModel()->isSelected(index)) {
        // The menu acts on the row under the pointer, unless it is one of the
        // selected rows.
        selectionModel()->setCurrentIndex(index,
                                          QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    }
    emit activated();
    emit contextMenuRequested(event->pos());
}

// A key with nothing on its side: no Shift, no Ctrl. The arrows and their
// kind are keypad keys, and macOS presses them with the keypad modifier
// set — a real Up or Down arrives as "keypad", and would be turned away by
// a check for bare modifiers.
static bool bareKey(const QKeyEvent *event)
{
    const Qt::KeyboardModifiers masked = event->modifiers() & ~Qt::KeypadModifier;
    return masked == Qt::NoModifier;
}

void FileView::keyPressEvent(QKeyEvent *event)
{
#ifdef Q_OS_MACOS
    // Ctrl+Space, which marks the row under the cursor, is Spotlight's there.
    if (event->key() == Qt::Key_Space && event->modifiers() == (Qt::ControlModifier | Qt::AltModifier)) {
        toggleInPlace();
        return;
    }
#endif
    // While the quick search is up, the keys belong to it: letters go on
    // narrowing, Backspace takes the last letter off, Enter keeps what it
    // found, Escape puts the cursor back. Anything else closes the search
    // and is used as it always is.
    if (m_quickSearch && m_quickSearch->isVisible()) {
        if (bareKey(event)) {
            switch (event->key()) {
            case Qt::Key_Backspace:
                quickSearchBackspace();
                return;
            case Qt::Key_Return:
            case Qt::Key_Enter:
                quickSearchClose(false);
                return;
            case Qt::Key_Escape:
                quickSearchClose(true);
                return;
            default:
                break;
            }
            const QString text = event->text();
            if (text.size() == 1 && text.at(0).isPrint() && !text.at(0).isSpace()) {
                quickSearchAppend(text.at(0));
                return;
            }
        }
        quickSearchClose(false);
    }

    if (bareKey(event)) {
        switch (event->key()) {
        case Qt::Key_Backspace:
            emit upRequested();
            return;
        case Qt::Key_Return:
        case Qt::Key_Enter: {
            const QModelIndex current = currentIndex();
            if (current.isValid()) {
                emit openRequested(current);
            }
            return;
        }
        case Qt::Key_Insert:
        case Qt::Key_Space:
            toggleCurrent();
            return;
        case Qt::Key_Up:
        case Qt::Key_Left:
            moveCursor(-1);
            return;
        case Qt::Key_Down:
        case Qt::Key_Right:
            moveCursor(1);
            return;
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
            moveCursor((event->key() == Qt::Key_PageDown ? 1 : -1) * qMax(1, visibleRows() - 1));
            return;
        case Qt::Key_Home:
            moveCursorTo(0);
            return;
        case Qt::Key_End:
            moveCursorTo(model()->rowCount() - 1);
            return;
        case Qt::Key_Escape:
            // Above, Esc closed the quick search when it was open.
            emit escapePressed();
            return;
        case Qt::Key_Menu: {
            // The context menu for the cursor row.
            const QModelIndex current = currentIndex();
            if (current.isValid()) {
                if (!selectionModel()->isSelected(current)) {
                    selectionModel()->setCurrentIndex(
                        current, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
                }
                emit contextMenuRequested(visualRect(current).center());
            }
            return;
        }
        default:
            break;
        }
        // A letter starts the quick search; everything else stays as it was.
        const QString text = event->text();
        if (text.size() == 1 && text.at(0).isPrint() && !text.at(0).isSpace()
            && model() && model()->rowCount() > 0) {
            openQuickSearch(text.at(0));
            return;
        }
    }
    QTableView::keyPressEvent(event);
}

// ---- quick search ----

bool FileView::quickMatches(const QString &name, const QString &pattern)
{
    if (pattern.contains(u'*') || pattern.contains(u'?')) {
        return QRegularExpression::fromWildcard(pattern, Qt::CaseInsensitive,
                                                QRegularExpression::UnanchoredWildcardConversion)
            .match(name)
            .hasMatch();
    }
    return name.contains(pattern, Qt::CaseInsensitive);
}

void FileView::openQuickSearch(const QChar &first)
{
    const QModelIndex current = currentIndex();
    m_quickStart = current.isValid() ? current.row() : -1;
    m_quickCursor = m_quickStart;
    m_quickPattern = first;
    if (!m_quickSearch) {
        m_quickSearch = new QLabel(viewport());
        m_quickSearch->setObjectName("quickSearch");
        m_quickSearch->setAutoFillBackground(true);
        m_quickSearch->setFocusPolicy(Qt::NoFocus);
        m_quickSearch->setAttribute(Qt::WA_TransparentForMouseEvents);
        m_quickSearch->setStyleSheet(QStringLiteral("QLabel#quickSearch {"
                                                    " background: palette(window); color: palette(text);"
                                                    " border: 1px solid palette(mid); border-radius: 6px;"
                                                    " padding: 3px 10px; }"));
    }
    m_quickSearch->show();
    m_quickSearch->raise();
    quickSearchFind(false);
}

void FileView::quickSearchAppend(const QChar &next)
{
    m_quickPattern.append(next);
    quickSearchFind(false);
}

void FileView::quickSearchBackspace()
{
    m_quickPattern.chop(1);
    if (m_quickPattern.isEmpty()) {
        quickSearchClose(true);
        return;
    }
    quickSearchFind(true);
}

void FileView::quickSearchClose(bool restore)
{
    if (restore && m_quickStart >= 0) {
        const QModelIndex back = model()->index(m_quickStart, 0);
        if (back.isValid()) {
            selectionModel()->setCurrentIndex(back, QItemSelectionModel::NoUpdate);
            scrollTo(back);
        }
    }
    if (m_quickSearch) {
        m_quickSearch->hide();
    }
    m_quickPattern.clear();
    m_quickStart = -1;
    m_quickCursor = -1;
}

void FileView::quickSearchFind(bool fromStart)
{
    QAbstractItemModel *list = model();
    if (!list || list->rowCount() == 0) {
        return;
    }
    const int rows = list->rowCount();
    // Every letter searches from where the search began, so that what is
    // typed narrows towards the first answer instead of walking on.
    const int from = qBound(-1, m_quickStart, rows - 1);
    int found = -1;
    for (int step = 1; step <= rows; ++step) {
        const int row = (from + step) % rows;
        if (quickMatches(list->index(row, 0).data().toString(), m_quickPattern)) {
            found = row;
            break;
        }
    }
    if (found >= 0) {
        const QModelIndex foundIndex = list->index(found, 0);
        selectionModel()->setCurrentIndex(foundIndex, QItemSelectionModel::NoUpdate);
        scrollTo(foundIndex);
        m_quickCursor = found;
    }
    const QString foundText =
            found >= 0 ? QString() : QStringLiteral("  ·  ") + tr("nothing like this");
    m_quickSearch->setText(QStringLiteral("<b>%1</b>%2").arg(m_quickPattern.toHtmlEscaped(), foundText));
    m_quickSearch->adjustSize();
    m_quickSearch->move(viewport()->width() - m_quickSearch->width() - 12,
                        viewport()->height() - m_quickSearch->height() - 12);
}

QModelIndex FileView::moveCursor(CursorAction cursorAction, Qt::KeyboardModifiers modifiers)
{
    // In a table, Home and End go to the first and the last column, and only
    // with Ctrl to the first and the last row. Here the cursor stays on one
    // column, so they go to the first and the last row either way.
    if (cursorAction == MoveHome || cursorAction == MoveEnd) {
        return QTableView::moveCursor(cursorAction, modifiers | Qt::ControlModifier);
    }
    return QTableView::moveCursor(cursorAction, modifiers);
}

void FileView::focusInEvent(QFocusEvent *event)
{
    QTableView::focusInEvent(event);
    emit activated();
}

void FileView::timerEvent(QTimerEvent *event)
{
    if (event->timerId() != m_scrollTimer.timerId()) {
        QTableView::timerEvent(event);
        return;
    }
    QScrollBar *bar = verticalScrollBar();
    const int before = bar->value();
    const int step = bar->singleStep() > 0 ? bar->singleStep() : 20;
    bar->setValue(before + (m_pointer.y() > m_pressPos.y() ? step : -step));
    if (bar->value() == before) {
        m_scrollTimer.stop();  // reached the end
        return;
    }
    // The rows under the fixed corners of the band changed.
    m_rubber = QRect(m_pressPos, m_pointer).normalized();
    selectRubberRows();
    viewport()->update();
}

// Marks or unmarks the row under the cursor and leaves the cursor there.
// Moves the cursor without touching what is marked: the marks are the
// selection, and the arrows walk the cursor over them, as in Total
// Commander. Shift+arrows, which extend the marks, stay with the base class.
void FileView::moveCursor(int rows)
{
    moveCursorTo(currentIndex().row() + rows);
}

void FileView::moveCursorTo(int row)
{
    if (!model()) {
        return;
    }
    const int last = model()->rowCount() - 1;
    if (last < 0) {
        return;
    }
    const QModelIndex target = model()->index(qBound(0, row, last), 0);
    if (!target.isValid()) {
        return;
    }
    selectionModel()->setCurrentIndex(target, QItemSelectionModel::NoUpdate);
    scrollTo(target);
    // The outline spans every column, while partial repaints of the base
    // class would leave pieces of the old outline behind. The whole list is
    // redrawn instead; it is the cheap part of the program.
    viewport()->update();
}

int FileView::visibleRows() const
{
    const int height = qMax(1, rowHeight(0));
    return qMax(1, viewport()->height() / height);
}

void FileView::toggleInPlace()
{
    toggleCurrent();
}

void FileView::toggleCurrent()
{
    auto *selection = selectionModel();
    const QModelIndex current = currentIndex();
    if (!selection || !current.isValid()) {
        return;
    }
    // The mark is the selection: Space and Insert put it on the row under
    // the cursor and take it off again, and the cursor stays where it is.
    // The arrows walk the cursor over the marks without touching them.
    QItemSelection row;
    row.select(current.siblingAtColumn(0), current.siblingAtColumn(FileModel::ColumnCount - 1));
    selection->select(row, selection->isSelected(current) ? QItemSelectionModel::Deselect
                                                           : QItemSelectionModel::Select);
    // Marking a folder also tells how big it is.
    const QModelIndex first = current.siblingAtColumn(0);
    if (first.data(FileModel::IsDirRole).toBool()) {
        const QString path = first.data(FileModel::PathRole).toString();
        if (!path.isEmpty()) {
            emit sizeRequested(path);
        }
    }
}

void FileView::sweepTo(const QPoint &position)
{
    auto *selection = selectionModel();
    const int anchor = rowAt(m_pressPos.y());
    if (!selection || !m_model || anchor < 0) {
        return;
    }
    // The base class selects the rows the pointer passes over, but leaves the
    // last row out once the pointer is below it or near the bottom edge.
    int row = rowAt(qBound(0, position.y(), viewport()->rect().bottom()));
    if (row < 0) {
        row = m_model->rowCount() - 1;
    }
    const int from = qMin(anchor, row);
    const int to = qMax(anchor, row);
    QItemSelection range;
    range.select(m_model->index(from, 0), m_model->index(to, FileModel::ColumnCount - 1));
    selection->select(range, QItemSelectionModel::ClearAndSelect);
    const int column = currentIndex().isValid() ? currentIndex().column() : FileModel::NameColumn;
    selection->setCurrentIndex(m_model->index(row, column), QItemSelectionModel::NoUpdate);
}

void FileView::selectRubberRows()
{
    auto *selection = selectionModel();
    if (!selection || !m_model || m_rubber.isNull()) {
        return;
    }
    const int yBottom = qMin(m_rubber.bottom(), viewport()->rect().bottom());
    const int top = rowAt(m_rubber.top());
    int bottom = rowAt(yBottom);
    // Below the last row, the band still touches that row.
    if (bottom < 0) {
        bottom = m_model->rowCount() - 1;
    }
    if (top < 0 || top > bottom) {
        // The band shrank back into empty space.
        selection->clear();
        return;
    }
    QItemSelection range;
    range.select(m_model->index(top, 0), m_model->index(bottom, FileModel::ColumnCount - 1));
    selection->select(range, QItemSelectionModel::ClearAndSelect);
    // The cursor sits at the end of the band the pointer is at.
    const int cursorRow = rowAt(qBound(0, m_pointer.y(), yBottom));
    const QModelIndex cursor = m_model->index(cursorRow >= 0 ? cursorRow : bottom, 0);
    selection->setCurrentIndex(cursor, QItemSelectionModel::NoUpdate);
}

void FileView::setDropRow(int row)
{
    if (m_dropRow == row) {
        return;
    }
    m_dropRow = row;
    viewport()->update();
}

void FileView::updateDropRow(const QPoint &position, const QMimeData &mime)
{
    // Only a folder row is highlighted; elsewhere the drop goes to this folder.
    const QModelIndex index = indexAt(position);
    const FileEntry *entry = m_model->entry(index);
    if (entry && entry->isDir && dropIsPossible(mime, entry->path)) {
        setDropRow(index.row());
    } else {
        setDropRow(-1);
    }
}

QString FileView::dropTarget(const QPoint &position) const
{
    // A folder row takes the drop; anything else means this folder.
    const FileEntry *entry = m_model->entry(indexAt(position));
    return entry && entry->isDir ? entry->path : m_model->folder();
}

void FileView::startDrag(Qt::DropActions)
{
    // Only a press on a row that was already selected drags. After any other
    // press the drag is refused, and the base class carries on by extending
    // the selection to where the pointer goes.
    if (m_press != Press::Drag) {
        return;
    }
    m_press = Press::None;
    const QModelIndexList rows = selectionModel()->selectedRows(FileModel::NameColumn);
    if (rows.isEmpty()) {
        return;
    }
    auto *mime = model()->mimeData(selectionModel()->selectedIndexes());
    if (!mime) {
        return;
    }

    // A picture of the first rows of the selection, under the pointer.
    QRect bounds;
    for (const QModelIndex &row : rows) {
        const QRect cell = visualRect(row);
        const QRect strip(0, cell.top(), viewport()->width(), cell.height());
        bounds = bounds.isNull() ? strip : bounds.united(strip);
    }
    const int maxHeight = kMaxDragImageRows * rowHeight(rows.first().row());
    bounds.setHeight(qMin(bounds.height(), maxHeight));

    const qreal ratio = devicePixelRatioF();
    QPixmap pixmap(qRound(bounds.width() * ratio), qRound(bounds.height() * ratio));
    pixmap.setDevicePixelRatio(ratio);
    pixmap.fill(Qt::transparent);
    viewport()->render(&pixmap, QPoint(), QRegion(bounds));

    emit dragStarted();
    performDrag(mime, pixmap, m_pressPos - bounds.topLeft());
}

void FileView::performDrag(QMimeData *mime, const QPixmap &image, const QPoint &hotSpot)
{
    QDrag drag(this);
    drag.setMimeData(mime);
    drag.setPixmap(image);
    drag.setHotSpot(hotSpot);
    // Copy only, whatever the target asks for: whether the items move is
    // decided where they are dropped, and nothing is ever taken away.
    drag.exec(Qt::CopyAction, Qt::CopyAction);
}

void FileView::dragEnterEvent(QDragEnterEvent *event)
{
    QTableView::dragEnterEvent(event);
    updateDrag(event);
}

void FileView::dragMoveEvent(QDragMoveEvent *event)
{
    QTableView::dragMoveEvent(event);
    updateDrag(event);
}

// After the base class: highlights the folder under the pointer, and decides
// whether the drag may land here at all.
void FileView::updateDrag(QDragMoveEvent *event)
{
    const QPoint pos = event->position().toPoint();
    const QMimeData &mime = *event->mimeData();
    updateDropRow(pos, mime);
    if (dropIsPossible(mime, dropTarget(pos))) {
        event->acceptProposedAction();
    } else {
        event->ignore();
    }
}

void FileView::dragLeaveEvent(QDragLeaveEvent *event)
{
    QTableView::dragLeaveEvent(event);
    setDropRow(-1);
}

void FileView::dropEvent(QDropEvent *event)
{
    // The base class delivers drops to the model, which doesn't take them.
    stopAutoScroll();
    setState(QAbstractItemView::NoState);
    setDropRow(-1);

    const QMimeData &mime = *event->mimeData();
    const QString target = dropTarget(event->position().toPoint());
    if (!dropIsPossible(mime, target)) {
        event->ignore();
        return;
    }

    bool ask = false;
    const Qt::DropAction action = dropAction(mime, event->modifiers(), &ask);

    // The action is set on the event for the dragging application's sake; the
    // copy or move itself is done by the pane.
    if (action & event->possibleActions()) {
        event->setDropAction(action);
    }
    event->accept();
    emit dropped(mime.urls(), target, action, ask);
}
