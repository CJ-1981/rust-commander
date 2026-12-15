#include "FileView.h"

#include "FileModel.h"
#include "FileProxyModel.h"
#include "GridProxyModel.h"
#include "app/Settings.h"
#include "app/Theme.h"
#include "ops/Thumbnails.h"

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
constexpr int kPreviewSize = 32;     // the square a thumbnail takes in the Name column
constexpr int kBriefColumnWidth = 220;
constexpr qreal kCutOpacity = 0.4;   // the opacity FileModel draws cut icons with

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
    // color means no outline. `thumbnail` gives the picture that takes the
    // type icon's place while the previews are on; `previewsOn` says
    // whether they are, for the row height. `hideExtensions` is the pane's
    // display choice.
    FileDelegate(QObject *parent, std::function<QColor(int)> cursorColor,
                 std::function<QRect(const QModelIndex &)> rowRect,
                 std::function<QImage(const QModelIndex &)> thumbnail,
                 std::function<bool()> previewsOn,
                 std::function<bool()> hideExtensions)
        : QStyledItemDelegate(parent)
        , m_cursorColor(std::move(cursorColor))
        , m_rowRect(std::move(rowRect))
        , m_thumbnail(std::move(thumbnail))
        , m_previewsOn(std::move(previewsOn))
        , m_hideExtensions(std::move(hideExtensions))
    {
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        // The picture takes the type icon's place: drawn as the icon, in a
        // square of its own, so the name keeps its place beside it.
        const QImage picture = m_thumbnail(index);
        if (!picture.isNull()) {
            opt.icon = QIcon(QPixmap::fromImage(picture));
            opt.decorationSize = QSize(kPreviewSize, kPreviewSize);
        }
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
        int minimum = option.fontMetrics.height() + 10;
        if (m_previewsOn()) {
            minimum = qMax(minimum, kPreviewSize + 8);
        }
        size.setHeight(qMax(size.height(), minimum));
        return size;
    }

private:
    std::function<QColor(int)> m_cursorColor;
    std::function<QRect(const QModelIndex &)> m_rowRect;
    std::function<QImage(const QModelIndex &)> m_thumbnail;
    std::function<bool()> m_previewsOn;
    std::function<bool()> m_hideExtensions;
};

// The delegate of the tile view: the picture square-fitted into the top
// edge x edge of the cell, the name below it on the lines it breaks into,
// and the cursor fill and outline colours of the list. A tile without a
// picture paints the model's icon — its dimmed variant where the item is
// cut — and its name in the model's ForegroundRole colour, the muted one of
// a hidden file, trimmed of its extension while the pane says so.
class TileDelegate : public QStyledItemDelegate {
public:
    // The seams to the view, in the style of FileDelegate's: the cursor
    // colour of a tile, the rect the outline spans, the picture of a tile,
    // the edge of the squares and the pane's hide-extensions choice.
    TileDelegate(QObject *parent, std::function<QColor(const QModelIndex &)> cursorColor,
                 std::function<QRect(const QModelIndex &)> rowRect,
                 std::function<QImage(const QModelIndex &)> picture,
                 std::function<int()> edge, std::function<bool()> hideExtensions)
        : QStyledItemDelegate(parent)
        , m_cursorColor(std::move(cursorColor))
        , m_rowRect(std::move(rowRect))
        , m_picture(std::move(picture))
        , m_edge(std::move(edge))
        , m_hideExtensions(std::move(hideExtensions))
    {
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        // The tile the cursor stands on is filled softly, as a row of the
        // list is; the selection keeps its own fill, painted by the view.
        const QColor line = m_cursorColor(index);
        if (line.isValid() && !(option.state & QStyle::State_Selected)) {
            QColor fill = line;
            fill.setAlpha(36);
            painter->fillRect(option.rect, fill);
        }

        const QFontMetrics metrics(option.fontMetrics);
        const int tile = m_edge();
        // The square sits at the top of the cell, centred where the cell is
        // wider than the edge (the last column takes the remainder).
        const QRect square(option.rect.left() + (option.rect.width() - tile) / 2,
                           option.rect.top(), tile, tile);
        const QImage picture = m_picture(index);
        if (!picture.isNull()) {
            // The store holds the picture square-fitted already; scaled once
            // more only when the store's canvas is not the square of the
            // moment. (drawImage with a target rect would stretch the image
            // to the whole square.)
            const QImage fitted = picture.scaled(square.size(), Qt::KeepAspectRatio,
                                                 Qt::SmoothTransformation);
            painter->drawImage(square.topLeft(), fitted);
        } else {
            const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
            if (!icon.isNull()) {
                icon.paint(painter, square);
            }
        }

        // The name below the square, on one line when it fits, two when it
        // does not: the colour of a hidden file comes from the model, a
        // marked tile's from the highlight.
        QColor text;
        if (option.state & QStyle::State_Selected) {
            text = option.palette.color(QPalette::HighlightedText);
        } else {
            const QVariant foreground = index.data(Qt::ForegroundRole);
            text = foreground.isValid() ? foreground.value<QColor>()
                                        : option.palette.color(QPalette::Text);
        }
        painter->setPen(text);
        // The name follows the pane's hide-extensions choice, exactly as the
        // list paints it: a file's extension goes, a folder's dotted name
        // stays whole.
        QString name = index.data().toString();
        if (m_hideExtensions() && !index.data(FileModel::IsDirRole).toBool()) {
            const QString extension = fileExtension(name);
            if (!extension.isEmpty()) {
                name.chop(extension.size() + 1);
            }
        }
        const QStringList lines = FileView::tileNameLines(name, metrics,
                                                          option.rect.width() - 8);
        QRect lineRect(option.rect.left() + 4, square.bottom() + 1, option.rect.width() - 8,
                       metrics.height());
        for (const QString &textLine : lines) {
            painter->drawText(lineRect, Qt::AlignHCenter | Qt::AlignTop, textLine);
            lineRect.translate(0, metrics.height());
        }

        // The outline marks the tile the cursor stands on — over a marked
        // tile too, in a colour that reads against the mark's fill.
        if (!line.isValid()) {
            return;
        }
        QColor outline = line;
        if (option.state & QStyle::State_Selected) {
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
        Q_UNUSED(index)
        return QSize(m_edge(), m_edge() + option.fontMetrics.height() * 2 + 8);
    }

private:
    std::function<QColor(const QModelIndex &)> m_cursorColor;
    std::function<QRect(const QModelIndex &)> m_rowRect;
    std::function<QImage(const QModelIndex &)> m_picture;
    std::function<int()> m_edge;
    std::function<bool()> m_hideExtensions;
};

// The picture at the cut opacity, the way FileModel draws cut icons.
QImage dimmedPicture(const QImage &picture)
{
    QImage dimmed(picture.size(), QImage::Format_ARGB32_Premultiplied);
    dimmed.fill(Qt::transparent);
    QPainter painter(&dimmed);
    painter.setOpacity(kCutOpacity);
    painter.drawImage(0, 0, picture);
    painter.end();
    return dimmed;
}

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

// Compact name-only delegate for Look::Brief: small icon + elided filename.
class BriefDelegate : public QStyledItemDelegate {
public:
    BriefDelegate(QObject *parent, std::function<QColor(const QModelIndex &)> cursorColor,
                  std::function<bool()> hideExtensions)
        : QStyledItemDelegate(parent)
        , m_cursorColor(std::move(cursorColor))
        , m_hideExtensions(std::move(hideExtensions))
    {
    }

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override
    {
        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);
        if (m_hideExtensions() && !index.data(FileModel::IsDirRole).toBool()) {
            const QString extension = fileExtension(opt.text);
            if (!extension.isEmpty()) {
                opt.text.chop(extension.size() + 1);
            }
        }
        const QWidget *widget = opt.widget;
        const QStyle *style = widget ? widget->style() : QApplication::style();
        const QColor line = m_cursorColor(index);
        if (line.isValid() && !(opt.state & QStyle::State_Selected)) {
            QColor fill = line;
            fill.setAlpha(36);
            painter->fillRect(option.rect, fill);
        }
        style->drawControl(QStyle::CE_ItemViewItem, &opt, painter, widget);
        if (!line.isValid()) {
            return;
        }
        QColor outline = line;
        outline.setAlpha(opt.state & QStyle::State_Selected ? 220 : 180);
        painter->save();
        painter->setPen(QPen(outline, 1));
        painter->setBrush(Qt::NoBrush);
        painter->drawRect(option.rect.adjusted(0, 0, -1, -1));
        painter->restore();
    }

private:
    std::function<QColor(const QModelIndex &)> m_cursorColor;
    std::function<bool()> m_hideExtensions;
};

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

    m_springTimer.setSingleShot(true);
    connect(&m_springTimer, &QTimer::timeout, this, [this] {
        if (m_dropRow < 0) {
            return;
        }
        const FileEntry *entry = entryOf(model()->index(m_dropRow, qMax(0, m_dropColumn)));
        if (!entry || !entry->isDir) {
            return;
        }
        const QString path = entry->path;
        setDropRow(-1);
        emit springLoadRequested(path);
    });

    m_detailsDelegate = new FileDelegate(
            this,
            [this](int row) -> QColor {
                // The cursor is drawn the same whether the list has the
                // keyboard or not: a faint outline reads as no outline.
                return currentIndex().row() == row ? Theme::accent() : QColor();
            },
            [this](const QModelIndex &index) { return rowRect(index); },
            [this](const QModelIndex &index) { return previewFor(index); },
            [this] { return m_previews && m_look == Look::Details; },
            [this] { return m_hideExtensions; });
    setItemDelegate(m_detailsDelegate);
    m_tileDelegate = new TileDelegate(this,
                                      [this](const QModelIndex &index) -> QColor {
                                          // The tile the cursor stands on, as
                                          // one cell: the tile row alone would
                                          // fill its three neighbours too.
                                          return currentIndex() == index ? Theme::accent()
                                                                         : QColor();
                                      },
                                      [this](const QModelIndex &index) { return rowRect(index); },
                                      [this](const QModelIndex &index) {
                                          return tilePictureFor(index);
                                      },
                                      [this] { return m_tileEdge; },
                                      [this] { return m_hideExtensions; });
    m_briefDelegate = new BriefDelegate(
        this,
        [this](const QModelIndex &index) -> QColor {
            return currentIndex() == index ? Theme::accent() : QColor();
        },
        [this] { return m_hideExtensions; });
    // A scroll brings rows in whose pictures are not asked for yet.
    connect(verticalScrollBar(), &QScrollBar::valueChanged, this,
            [this] { if (m_previews) requestVisibleThumbnails(); });
    m_detailsRowHeight = verticalHeader()->defaultSectionSize();
}

void FileView::setFileModel(FileProxyModel *model)
{
    m_model = model;
    m_showsLocationColumn = false;
    if (!m_grid) {
        m_grid = new GridProxyModel(this);
        // The structural changes of the folder relayout the grid; the cursor
        // and the marks are carried over by path while it resets. In Details
        // the view sees the proxy directly and nothing here runs.
        const auto relayout = [this] { changeGrid([this] { m_grid->relayout(); }); };
        connect(model, &QAbstractItemModel::modelReset, this, relayout);
        connect(model, &QAbstractItemModel::layoutChanged, this, relayout);
        connect(model, &QAbstractItemModel::rowsInserted, this, relayout);
        connect(model, &QAbstractItemModel::rowsRemoved, this, relayout);
        connect(model, &QAbstractItemModel::rowsMoved, this, relayout);
    }
    m_grid->setSourceModel(model);
    setModel(model);
    bindSelectionModel();
    setupDetailsHeader();
    horizontalHeader()->resizeSection(FileModel::LocationColumn, 160);
    setSortingEnabled(true);
    updateColumns();
}

// @MX:ANCHOR: [AUTO] setLook — the one place the view's model and geometry change; both looks of a pane are defined by it
// @MX:REASON: every part of FileView branches on the look; a change here reshapes the whole pane
void FileView::setLook(Look look)
{
    if (!m_model || look == m_look) {
        return;
    }
    // The cursor and the marks cross the switch by path, as over a navigation.
    const QStringList marks = selectedPaths();
    const QString cursor = currentPath();
    m_look = look;
    m_shiftAnchorFile = -1;
    m_inGridChange = true;
    if (look == Look::Tiles) {
        // The edge comes back from the settings: a pane enters the tile view
        // at the edge the last wheel left, clamped 48..256, 128 when nothing
        // is stored — how a new window starts where the last one was.
        setTileEdge(Settings::thumbnailEdge());
        // One mark per tile: the row-expansion of the list would mark whole
        // rows of tiles.
        setSelectionBehavior(QAbstractItemView::SelectItems);
        setSortingEnabled(false);
        setModel(m_grid);
        bindSelectionModel();
        setItemDelegate(m_tileDelegate);
        horizontalHeader()->hide();
        verticalHeader()->setDefaultSectionSize(tileHeight());
        updateGridGeometry();
    } else if (look == Look::Brief) {
        setSelectionBehavior(QAbstractItemView::SelectItems);
        setSortingEnabled(false);
        setModel(m_grid);
        bindSelectionModel();
        setItemDelegate(m_briefDelegate);
        horizontalHeader()->hide();
        verticalHeader()->setDefaultSectionSize(m_detailsRowHeight);
        updateGridGeometry();
    } else {
        const int sortCol = m_model->sortColumn();
        const Qt::SortOrder sortOrd = m_model->sortOrder();
        setSelectionBehavior(QAbstractItemView::SelectRows);
        setModel(m_model);
        bindSelectionModel();
        setItemDelegate(m_detailsDelegate);
        horizontalHeader()->show();
        setSortingEnabled(true);
        setupDetailsHeader();
        if (sortCol >= 0) {
            sortByColumn(sortCol, sortOrd);
        }
        updateColumns();
        // The tiles set their cell height on the same header.
        applyDetailsRowHeight();
    }
    m_inGridChange = false;
    setMarkedPaths(marks);
    setCurrentPath(cursor);
    scrollToPath(cursor);
    // A look change brings rows in whose pictures are not asked for yet.
    if (m_previews) {
        requestVisibleThumbnails();
    }
}

void FileView::setTileEdge(int edge)
{
    edge = qBound(48, edge, 256);
    if (m_tileEdge == edge) {
        return;
    }
    m_tileEdge = edge;
    if (m_look == Look::Tiles) {
        verticalHeader()->setDefaultSectionSize(tileHeight());
        updateGridGeometry();
    }
}

// @MX:WARN: [AUTO] resizeTiles — the application wheel filter consumes a Ctrl+wheel over tiles, so PaneWidget's own filter never sees it
// @MX:REASON: MainWindow::eventFilter returns true for the event, which would leave the pane inactive; this function emits activated() itself, which the pane turns into setActive(true)
void FileView::resizeTiles(int angleDelta)
{
    if (m_look != Look::Tiles) {
        return;
    }
    // The angle adds up over the events of a gesture: a wheel notch sends
    // 120 at once, a trackpad many small deltas. Every full 120 is one step
    // of 16 pixels; what is left over waits for the next event. A step that
    // would pass a clamp drops what is left, so that pushing against it
    // stores none of it.
    m_wheelAngle += angleDelta;
    while (qAbs(m_wheelAngle) >= 120) {
        const int next = m_tileEdge + (m_wheelAngle > 0 ? 16 : -16);
        m_wheelAngle += m_wheelAngle > 0 ? -120 : 120;
        if (next < 48 || next > 256) {
            m_wheelAngle = 0;
            break;
        }
        setTileEdge(next);
        Settings::setThumbnailEdge(m_tileEdge);
    }
    // The wheel over a pane's tiles is work in that pane: it becomes the
    // active one, as a plain wheel over it does.
    emit activated();
}

// The lines a tile's name is painted in: one line when it fits, else a break
// after what fits, the rest on a second line, elided when that does not fit
// either.
QStringList FileView::tileNameLines(const QString &name, const QFontMetrics &metrics, int width)
{
    if (width <= 0 || metrics.horizontalAdvance(name) <= width) {
        return {name};
    }
    int cut = name.size();
    while (cut > 1 && metrics.horizontalAdvance(name.left(cut)) > width) {
        --cut;
    }
    const QString rest = name.mid(cut);
    if (metrics.horizontalAdvance(rest) > width) {
        return {name.left(cut), metrics.elidedText(rest, Qt::ElideRight, width)};
    }
    return {name.left(cut), rest};
}

void FileView::setThumbnailProvider(ThumbnailProvider *provider)
{
    if (m_thumbnails == provider) {
        return;
    }
    m_thumbnails = provider;
    if (m_thumbnails) {
        connect(m_thumbnails, &ThumbnailProvider::ready, this, &FileView::onThumbnailReady);
    }
}

void FileView::setShowsPreviews(bool on)
{
    if (m_previews == on) {
        return;
    }
    m_previews = on;
    if (m_look == Look::Details) {
        applyDetailsRowHeight();
    }
    if (on) {
        requestVisibleThumbnails();
    }
}

void FileView::applyDetailsRowHeight()
{
    // The rows are as high as the greater of what they are, the text
    // needs and the 32 px square; off, they are what they were. The
    // delegate's own minimum answers for the same thing (a row asked for
    // its size hint takes the preview into account).
    verticalHeader()->setDefaultSectionSize(
            m_previews
                    ? qMax(m_detailsRowHeight, qMax(fontMetrics().height() + 10, kPreviewSize + 8))
                    : m_detailsRowHeight);
    doItemsLayout();
}

void FileView::setCutPaths(const QStringList &paths)
{
    if (m_cutPaths == paths) {
        return;
    }
    m_cutPaths = paths;
    // The rows and tiles that show a picture now show it dimmed (or the
    // other way round); a repaint is all that is needed, the model is not
    // touched.
    if (m_previews) {
        viewport()->update();
    }
}

// The picture of a row of the detailed list, or a null image when none is
// shown there: previews off, another column, not an image, nothing arrived
// yet — the type icon stays until the picture is in the store. A cut row's
// picture comes back dimmed, the way the model dims its icons.
QImage FileView::previewFor(const QModelIndex &index) const
{
    if (!m_previews || m_look != Look::Details || !m_thumbnails
        || index.column() != FileModel::NameColumn) {
        return {};
    }
    const FileEntry *entry = m_model ? m_model->entry(index) : nullptr;
    if (!entry) {
        return {};
    }
    const QImage picture = m_thumbnails->cached(entry->path);
    if (picture.isNull()) {
        return {};
    }
    if (m_cutPaths.contains(entry->path)) {
        return dimmedPicture(picture);
    }
    return picture;
}

// The picture of a tile of the grid, or a null image when none is shown:
// previews off, not an image, nothing arrived yet — the type icon stays
// until the picture is in the store. A cut tile's picture comes back dimmed,
// the way the model dims its icons.
QImage FileView::tilePictureFor(const QModelIndex &index) const
{
    if (!m_previews || !m_thumbnails) {
        return {};
    }
    const FileEntry *entry = entryOf(index);
    if (!entry) {
        return {};
    }
    const QImage picture = m_thumbnails->cached(entry->path);
    if (picture.isNull()) {
        return {};
    }
    if (m_cutPaths.contains(entry->path)) {
        return dimmedPicture(picture);
    }
    return picture;
}

// @MX:ANCHOR: [AUTO] requestVisibleThumbnails — the one place the pane's pictures are asked for: called when a listing lands, when the previews are switched on, on a scroll and on a resize
// @MX:REASON: every caller goes through the same guards (previews on, Details, provider there), so a missed ask cannot split across the four entrances
// The rows that are on the screen now are asked for their pictures; what is
// in the store's memory already is not asked again (the provider knows). In
// the tile view the rows are rows of tiles: the range of files is read off
// the grid, and the pictures are asked at the tile's edge. In the list they
// are asked at the 32 px of the previews.
void FileView::requestVisibleThumbnails()
{
    if (!m_previews || !m_thumbnails || !m_model) {
        return;
    }
    const int cols = columns();
    const int first = rowAt(0);
    if (first < 0) {
        return;
    }
    int lastRow = rowAt(viewport()->height());
    if (lastRow < 0) {
        // Below the last row: that row is on the screen.
        lastRow = m_look == Look::Tiles ? (m_model->rowCount() - 1) / cols
                                        : m_model->rowCount() - 1;
    }
    const int last = qMin(lastRow * cols + (cols - 1), m_model->rowCount() - 1);
    const qreal ratio = devicePixelRatioF();
    const int edge = m_look == Look::Tiles ? m_tileEdge : kPreviewSize;
    for (int file = first * cols; file <= last; ++file) {
        const FileEntry *entry = m_model->entry(m_model->index(file, FileModel::NameColumn));
        if (!entry || entry->isDir || !Thumbnails::isImagePath(entry->path)) {
            continue;
        }
        // Always asked, never pre-filtered by what cached() holds: the ask
        // itself is what ties the path to the key of the file as it is NOW,
        // so a changed file's old picture can neither stop the new ask nor
        // be painted for it again (REQ-005). A picture already in the
        // store's memory costs the provider a key lookup, nothing more.
        Thumbnails::Request request;
        request.path = entry->path;
        request.size = entry->size;
        request.modified = entry->modified;
        request.edge = edge;
        request.ratio = ratio;
        m_thumbnails->request(request);
    }
}

// @MX:WARN: [AUTO] onThumbnailReady — a thumbnail must never arrive as a dataChanged: the model's rows would re-sort and re-filter and move under the cursor
// @MX:REASON: FileModel.cpp:264-265 — a broad dataChanged moves the rows; the row's rect is repainted here instead, and the model is not touched
// A picture arrived: the row is drawn again. No dataChanged — the row's rect
// repaints and that is all.
void FileView::onThumbnailReady(const QString &path, int edge, const QImage &image)
{
    Q_UNUSED(edge)
    Q_UNUSED(image)
    const QModelIndex index = viewIndexOfPath(path);
    if (index.isValid()) {
        viewport()->update(visualRect(index));
    }
}

// The connections to the selection model live here and nowhere else: setModel
// installs a new selection model, and a connection made elsewhere dies with
// the old one — the cursor repaint and the pane's status line would go dark.
// @MX:WARN: [AUTO] bindSelectionModel — setModel swaps the selection model; every connection to it must be (re)made here, or the cursor repaint and the status line stop
// @MX:REASON: the look switch and the listings both replace the model; a dead connection fails silently (FileView.cpp used to lose the cursor repaint this way)
void FileView::bindSelectionModel()
{
    if (!selectionModel()) {
        return;
    }
    // Every move of the cursor redraws the list: the outline spans all
    // columns, and partial repaints leave pieces of the old one behind.
    connect(selectionModel(), &QItemSelectionModel::currentChanged, this,
            [this](const QModelIndex &, const QModelIndex &) {
                viewport()->update();
                if (!m_inGridChange) {
                    m_lastCursorPath = currentPath();
                }
                emit cursorChanged();
            });
    connect(selectionModel(), &QItemSelectionModel::selectionChanged, this, [this] {
        if (!m_inGridChange) {
            m_lastMarkPaths = selectedPaths();
        }
        emit selectionChanged();
    });
}

void FileView::setupDetailsHeader()
{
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

QItemSelectionModel::SelectionFlags FileView::rowSelectFlags() const
{
    // A selection names whole rows of the list, single tiles of the grid.
    return m_look == Look::Details ? QItemSelectionModel::Rows : QItemSelectionModel::NoUpdate;
}

int FileView::columns() const
{
    return (m_look == Look::Tiles || m_look == Look::Brief) && m_grid ? m_grid->columns() : 1;
}

int FileView::columnsForWidth(int width) const
{
    const int cellWidth = (m_look == Look::Brief) ? kBriefColumnWidth : m_tileEdge;
    return qMax(1, width / cellWidth);
}

int FileView::tileHeight() const
{
    return m_tileEdge + fontMetrics().height() * 2 + 8;
}

// The width decides the columns; the last column takes the remainder, so the
// tiles fill the row to the pixel.
void FileView::updateGridGeometry()
{
    if (!m_grid || (m_look != Look::Tiles && m_look != Look::Brief)) {
        return;
    }
    changeGrid([this] {
        m_grid->setColumnCount(columnsForWidth(viewport()->width()));
        const int count = m_grid->columns();
        const int width = qMax(1, viewport()->width());
        const int cell = width / count;
        for (int column = 0; column < count; ++column) {
            horizontalHeader()->resizeSection(
                column, column == count - 1 ? width - cell * (count - 1) : cell);
        }
    });
}

// @MX:WARN: [AUTO] fileIndexOf / viewIndexOfFile / entryOf — every index that crosses between the view and the file proxy goes through them; a view index handed to m_model reads the wrong file in Tiles
// @MX:REASON: the view's model is the grid there, whose rows are rows of tiles; FileProxyModel::entry maps foreign indexes through the wrong proxy
int FileView::fileIndexOf(const QModelIndex &viewIndex) const
{
    if (!viewIndex.isValid()) {
        return -1;
    }
    if (m_look == Look::Details) {
        return viewIndex.row();
    }
    return m_grid ? m_grid->fileRow(viewIndex) : -1;
}

QModelIndex FileView::viewIndexOfFile(int fileRow) const
{
    if (!m_model || fileRow < 0 || fileRow >= m_model->rowCount()) {
        return {};
    }
    if (m_look == Look::Details) {
        return m_model->index(fileRow, FileModel::NameColumn);
    }
    return m_grid ? m_grid->fileIndex(fileRow) : QModelIndex();
}

const FileEntry *FileView::entryOf(const QModelIndex &viewIndex) const
{
    if (!m_model) {
        return nullptr;
    }
    if (m_look == Look::Details) {
        return m_model->entry(viewIndex);
    }
    if (!m_grid) {
        return nullptr;
    }
    const int fileRow = m_grid->fileRow(viewIndex);
    return fileRow < 0 ? nullptr : m_model->entry(m_model->index(fileRow, FileModel::NameColumn));
}

int FileView::currentFileRow() const
{
    return fileIndexOf(currentIndex());
}

// A change that resets the grid: the cursor and the marks are taken by path
// before it and brought back after it, so a relayout moves nothing the user
// can see. The paths are the ones noted at the last change of the cursor or
// the marks — a relayout may be the very thing that makes the current indexes
// read as other files (a filter change reflows the proxy before it is seen
// here).
void FileView::changeGrid(const std::function<void()> &change)
{
    if (m_look != Look::Tiles && m_look != Look::Brief) {
        change();
        return;
    }
    m_inGridChange = true;
    change();
    m_inGridChange = false;
    setMarkedPaths(m_lastMarkPaths);
    setCurrentPath(m_lastCursorPath);
    // A path that is gone (the filter narrowed, the file vanished) leaves the
    // cursor empty; it starts again at the first cell, as the pane does in a
    // folder seen for the first time.
    if (!currentIndex().isValid()) {
        moveCursorTo(0);
    }
    scrollToPath(m_lastCursorPath);
}

QModelIndex FileView::viewIndexOfPath(const QString &path) const
{
    if (!m_model) {
        return {};
    }
    const QModelIndex file = m_model->indexForPath(path);
    return file.isValid() ? viewIndexOfFile(file.row()) : QModelIndex();
}

void FileView::setMarkedPaths(const QStringList &paths)
{
    auto *selection = selectionModel();
    if (!selection || !m_model) {
        return;
    }
    QItemSelection range;
    for (const QString &path : paths) {
        const QModelIndex index = viewIndexOfPath(path);
        if (!index.isValid()) {
            continue;
        }
        if (m_look == Look::Details) {
            range.select(index, index.siblingAtColumn(model()->columnCount() - 1));
        } else {
            range.select(index, index);
        }
    }
    selection->select(range, QItemSelectionModel::ClearAndSelect);
}

void FileView::setCurrentPath(const QString &path)
{
    const QModelIndex index = viewIndexOfPath(path);
    if (index.isValid()) {
        selectionModel()->setCurrentIndex(index, QItemSelectionModel::NoUpdate);
    }
}

void FileView::scrollToPath(const QString &path)
{
    const QModelIndex index = viewIndexOfPath(path);
    if (index.isValid()) {
        scrollTo(index);
    }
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
        if (column == FileModel::LocationColumn) {
            continue;
        }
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
                      && header->visualIndex(openedAt) < FileModel::LocationColumn - 1);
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
    if (!selectionModel() || !m_model) {
        return paths;
    }
    QModelIndexList rows;
    if (m_look == Look::Details) {
        rows = selectionModel()->selectedRows(FileModel::NameColumn);
    } else {
        for (const QModelIndex &index : selectionModel()->selectedIndexes()) {
            if (index.isValid()) {
                rows.append(index);
            }
        }
    }
    // The selection model keeps its ranges in the order they came about, not
    // the order they are shown in.
    std::sort(rows.begin(), rows.end(), [this](const QModelIndex &a, const QModelIndex &b) {
        return fileIndexOf(a) < fileIndexOf(b);
    });
    for (const QModelIndex &index : rows) {
        if (const FileEntry *entry = entryOf(index)) {
            paths.append(entry->path);
        }
    }
    return paths;
}

QString FileView::currentPath() const
{
    if (const FileEntry *entry = entryOf(currentIndex())) {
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
    if (m_look == Look::Tiles) {
        // The tile's own rect: the delegate outlines the cell, not the strip.
        const int column = index.column();
        return QRect(columnViewportPosition(column) - horizontalOffset(),
                     rowViewportPosition(index.row()) - verticalOffset(), columnWidth(column),
                     rowHeight(index.row()));
    }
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

QString FileView::emptyMessageFor(bool loading, const QString &error, int listedEntries)
{
    if (!loading && error.isEmpty() && listedEntries == 0) {
        return tr("This folder is empty");
    }
    return QString();
}

void FileView::paintEvent(QPaintEvent *event)
{
    if (qEnvironmentVariableIsSet("RC_PAINT_PROBE")) {
        qWarning() << "PROBE paint rect" << event->rect();
    }
    QTableView::paintEvent(event);

    if (m_model) {
        const auto *source = qobject_cast<FileModel *>(m_model->sourceModel());
        const int listedEntries = source ? source->rowCount() : 0;
        const QString emptyMsg = emptyMessageFor(m_model->isLoading(), m_model->error(), listedEntries);
        if (!emptyMsg.isEmpty()) {
            QPainter emptyPainter(viewport());
            emptyPainter.setPen(palette().color(QPalette::Disabled, QPalette::Text));
            emptyPainter.drawText(viewport()->rect(), Qt::AlignCenter, emptyMsg);
        }
    }

    const bool dropOnRow = m_dropRow >= 0;
    const bool rubber = m_press == Press::Rubber && !m_rubber.isNull();
    const bool hasDragLabel = !m_dragActionLabel.isEmpty();
    if (!dropOnRow && !rubber && !hasDragLabel) {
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
        // The tile (or row) under the pointer itself, not the strip of the
        // list: m_dropRow is a row of the view's model either way.
        painter.drawRoundedRect(
                QRectF(rowRect(model()->index(m_dropRow, qMax(0, m_dropColumn))))
                        .adjusted(0.5, 0.5, -0.5, -0.5),
                4, 4);
        painter.restore();
    }
    if (rubber) {
        painter.drawRoundedRect(QRectF(m_rubber).adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
    }
    if (hasDragLabel) {
        const QFontMetrics fm(font());
        const int padX = 8;
        const int padY = 4;
        const QSize textSize = fm.size(Qt::TextSingleLine, m_dragActionLabel);
        const QRectF pill(viewport()->width() - textSize.width() - padX * 2 - 8,
                          viewport()->height() - textSize.height() - padY * 2 - 8,
                          textSize.width() + padX * 2,
                          textSize.height() + padY * 2);
        QColor bg = palette().color(QPalette::Window);
        bg.setAlpha(230);
        painter.setBrush(bg);
        painter.setPen(QPen(Theme::accent(), 1.0));
        painter.drawRoundedRect(pill.adjusted(0.5, 0.5, -0.5, -0.5), 4, 4);
        painter.setPen(palette().color(QPalette::WindowText));
        painter.drawText(pill, Qt::AlignCenter, m_dragActionLabel);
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
    setColumnHidden(FileModel::LocationColumn,
                    !(m_showsLocationColumn && previous && fits(FileModel::LocationColumn)));
}

void FileView::setShowsLocationColumn(bool on)
{
    if (m_showsLocationColumn == on) {
        return;
    }
    m_showsLocationColumn = on;
    updateColumns();
}

void FileView::resizeEvent(QResizeEvent *event)
{
    QTableView::resizeEvent(event);
    if (m_look == Look::Tiles || m_look == Look::Brief) {
        updateGridGeometry();
    } else {
        updateColumns();
    }
    // A resize brings rows (or tiles) in whose pictures are not asked for yet.
    if (m_previews) {
        requestVisibleThumbnails();
    }
}

// A change of the font — the text scale — is the height of the two lines of
// name: the tiles are laid out again for it, while the picture square stays
// at the chosen edge (the cell grows, the picture does not).
void FileView::changeEvent(QEvent *event)
{
    QTableView::changeEvent(event);
    if (m_look == Look::Tiles && event->type() == QEvent::FontChange) {
        verticalHeader()->setDefaultSectionSize(tileHeight());
    }
}

void FileView::mousePressEvent(QMouseEvent *event)
{
    m_press = Press::None;
    m_clickedWithoutMoving = false;
    if (event->button() == Qt::LeftButton) {
        m_pressPos = event->position().toPoint();
        m_pointer = m_pressPos;
        m_rubber = QRect();
        m_shiftAnchorFile = -1;
        const QModelIndex index = indexAt(m_pressPos);
        if (!index.isValid()) {
            // The view can't select from empty space by itself, and its
            // scrolling for its own drag selection would get in the way.
            m_press = Press::Rubber;
            setAutoScroll(false);
        } else if ((m_look == Look::Tiles || m_look == Look::Brief)
                   && event->modifiers() == Qt::ShiftModifier) {
            // In the grid, Shift+click marks the files between the cursor and
            // the tile pressed; the base class would mark whole rows of tiles.
            extendSelectionTo(fileIndexOf(index));
            emit activated();
            return;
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
            moveCursorTo(fileIndexOf(index));
        }
    }
    emit activated();
    QTableView::mousePressEvent(event);
    if (m_press == Press::Drag || m_press == Press::Sweep) {
        selectionModel()->select(m_pressedSelection,
                                 QItemSelectionModel::ClearAndSelect | rowSelectFlags());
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
                                 QItemSelectionModel::ClearAndSelect | rowSelectFlags());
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
                                          QItemSelectionModel::ClearAndSelect | rowSelectFlags());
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

static bool altKey(const QKeyEvent *event)
{
    const Qt::KeyboardModifiers masked = event->modifiers() & ~Qt::KeypadModifier;
    return masked == Qt::AltModifier;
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
        } else if (altKey(event)) {
            const QString text = event->text();
            if (text.size() == 1 && text.at(0).isPrint() && !text.at(0).isSpace()) {
                quickSearchAppend(text.at(0));
                return;
            }
        }
        quickSearchClose(false);
    }

    // In the grid, Shift+arrows and Shift+Home/End extend the marks one file
    // at a time, as in the list; the base class would extend by whole rows of
    // tiles.
    if ((m_look == Look::Tiles || m_look == Look::Brief)
        && event->modifiers() == Qt::ShiftModifier) {
        switch (event->key()) {
        case Qt::Key_Up:
        case Qt::Key_Left:
            extendSelectionTo(currentFileRow() - 1);
            return;
        case Qt::Key_Down:
        case Qt::Key_Right:
            extendSelectionTo(currentFileRow() + 1);
            return;
        case Qt::Key_Home:
            extendSelectionTo(0);
            return;
        case Qt::Key_End:
            if (m_model) {
                extendSelectionTo(m_model->rowCount() - 1);
            }
            return;
        default:
            break;
        }
    }

    if (bareKey(event)) {
        // One press walks this many file rows: a row of the list, or a row of
        // tiles; Left and Right walk one file in either look.
        const auto step = [this](int key) {
            if (m_look != Look::Tiles && m_look != Look::Brief) {
                return key == Qt::Key_Up || key == Qt::Key_Left ? -1 : 1;
            }
            switch (key) {
            case Qt::Key_Up:
                return -columns();
            case Qt::Key_Down:
                return columns();
            case Qt::Key_Left:
                return -1;
            default:
                return 1;
            }
        };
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
            moveCursor(step(event->key()));
            return;
        case Qt::Key_Down:
        case Qt::Key_Right:
            moveCursor(step(event->key()));
            return;
        case Qt::Key_PageUp:
        case Qt::Key_PageDown:
            // A page is the visible rows of the list, or the visible rows of
            // tiles — whole tile rows of them.
            moveCursor((event->key() == Qt::Key_PageDown ? 1 : -1)
                       * ((m_look == Look::Tiles || m_look == Look::Brief)
                              ? qMax(1, visibleRows() * columns())
                                                : qMax(1, visibleRows() - 1)));
            return;
        case Qt::Key_Home:
            moveCursorTo(0);
            return;
        case Qt::Key_End:
            // The last occupied cell: the count of the files, not of the rows
            // the grid lays them out in.
            moveCursorTo(m_model->rowCount() - 1);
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
                    selectionModel()->setCurrentIndex(current, QItemSelectionModel::ClearAndSelect
                                                                      | rowSelectFlags());
                }
                emit contextMenuRequested(visualRect(current).center());
            }
            return;
        }
        default:
            break;
        }
        // A letter starts the quick search; everything else stays as it was.
        if (!Settings::quickSearchAltOnly()) {
            const QString text = event->text();
            if (text.size() == 1 && text.at(0).isPrint() && !text.at(0).isSpace()
                && model() && model()->rowCount() > 0) {
                openQuickSearch(text.at(0));
                return;
            }
        }
    } else if (altKey(event)) {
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
    m_quickStart = currentFileRow();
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
        const QModelIndex back = viewIndexOfFile(m_quickStart);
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
    // The search walks the files of the proxy in their own rows, so that a
    // hit is found whichever column of the grid it sits in.
    QAbstractItemModel *list = m_model;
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
        const QModelIndex foundIndex = viewIndexOfFile(found);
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
// Commander. Shift+arrows, which extend the marks, stay with the base class
// in the list; in the grid they are the view's. The arithmetic is in file
// rows: a step is a row of the list, or a row of tiles.
void FileView::moveCursor(int fileRows)
{
    moveCursorTo(currentFileRow() + fileRows);
}

void FileView::moveCursorTo(int fileRow)
{
    if (!m_model) {
        return;
    }
    const int last = m_model->rowCount() - 1;
    if (last < 0) {
        return;
    }
    const QModelIndex target = viewIndexOfFile(qBound(0, fileRow, last));
    if (!target.isValid()) {
        return;
    }
    m_shiftAnchorFile = -1;
    selectionModel()->setCurrentIndex(target, QItemSelectionModel::NoUpdate);
    scrollTo(target);
    // The outline spans every column, while partial repaints of the base
    // class would leave pieces of the old outline behind. The whole list is
    // redrawn instead; it is the cheap part of the program.
    viewport()->update();
}

// Marks the files from where a run of Shift+arrows (or Shift+click) began to
// `fileRow`, one file at a time, what was marked giving way — as the list's
// Shift gestures do; the base class would extend by whole rows of tiles.
void FileView::extendSelectionTo(int fileRow)
{
    const int current = currentFileRow();
    if (current < 0 || !m_model || m_model->rowCount() == 0) {
        return;
    }
    fileRow = qBound(0, fileRow, m_model->rowCount() - 1);
    if (m_shiftAnchorFile < 0) {
        m_shiftAnchorFile = current;
    }
    const QModelIndex anchor = viewIndexOfFile(qMin(m_shiftAnchorFile, fileRow));
    const QModelIndex end = viewIndexOfFile(qMax(m_shiftAnchorFile, fileRow));
    if (!anchor.isValid() || !end.isValid()) {
        return;
    }
    selectionModel()->select(QItemSelection(anchor, end), QItemSelectionModel::ClearAndSelect);
    selectionModel()->setCurrentIndex(end, QItemSelectionModel::NoUpdate);
    scrollTo(end);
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
    // The mark is the selection: Space and Insert put it on the row under the
    // cursor and take it off again, and the cursor stays where it is.
    // The arrows walk the cursor over the marks without touching them. In the
    // grid the mark is the one tile; in the list it spans the row's columns.
    QItemSelection row;
    if (m_look == Look::Tiles) {
        row.select(current, current);
    } else {
        row.select(current.siblingAtColumn(0), current.siblingAtColumn(FileModel::ColumnCount - 1));
    }
    selection->select(row, selection->isSelected(current) ? QItemSelectionModel::Deselect
                                                           : QItemSelectionModel::Select);
    // Marking a folder also tells how big it is.
    const QModelIndex file = m_look == Look::Tiles ? current : current.siblingAtColumn(0);
    if (file.data(FileModel::IsDirRole).toBool()) {
        const QString path = file.data(FileModel::PathRole).toString();
        if (!path.isEmpty()) {
            emit sizeRequested(path);
        }
    }
}

void FileView::sweepTo(const QPoint &position)
{
    auto *selection = selectionModel();
    if (!selection || !m_model) {
        return;
    }
    if (m_look == Look::Tiles) {
        sweepTiles(position, selection);
        return;
    }
    const int anchor = rowAt(m_pressPos.y());
    if (anchor < 0) {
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
    range.select(m_model->index(from, 0), m_model->index(to, m_model->columnCount() - 1));
    selection->select(range, QItemSelectionModel::ClearAndSelect);
    const int column = currentIndex().isValid() ? currentIndex().column() : FileModel::NameColumn;
    selection->setCurrentIndex(m_model->index(row, column), QItemSelectionModel::NoUpdate);
}

// The sweep over the grid: the rectangle of tiles between the tile pressed and
// the tile under the pointer; past the last row of tiles means the last
// occupied cell.
void FileView::sweepTiles(const QPoint &position, QItemSelectionModel *selection)
{
    const QModelIndex anchorCell = indexAt(m_pressPos);
    if (!anchorCell.isValid()) {
        return;
    }
    const QRect area = viewport()->rect();
    const int count = columns();
    const int pointerRow = qBound(0, rowAt(qBound(0, position.y(), area.bottom())),
                                  (m_model->rowCount() - 1) / count);
    const int pointerColumn = qBound(0, columnAt(qBound(0, position.x(), area.right())), count - 1);
    const int top = qMin(anchorCell.row(), pointerRow);
    const int bottom = qMax(anchorCell.row(), pointerRow);
    const int left = qMin(anchorCell.column(), pointerColumn);
    const int right = qMax(anchorCell.column(), pointerColumn);
    QItemSelection range;
    // One range per row of tiles: the cells of a grid row are contiguous.
    for (int tileRow = top; tileRow <= bottom; ++tileRow) {
        const int from = tileRow * count + left;
        if (from >= m_model->rowCount()) {
            continue;  // the empty cells of the short last row
        }
        range.select(viewIndexOfFile(from),
                     viewIndexOfFile(qMin(tileRow * count + right, m_model->rowCount() - 1)));
    }
    selection->select(range, QItemSelectionModel::ClearAndSelect);
    const QModelIndex cursorCell = indexAt(QPoint(qBound(0, position.x(), area.right()),
                                                  qBound(0, position.y(), area.bottom())));
    selection->setCurrentIndex(cursorCell.isValid() ? cursorCell
                                                    : viewIndexOfFile(m_model->rowCount() - 1),
                                 QItemSelectionModel::NoUpdate);
}

void FileView::selectRubberRows()
{
    auto *selection = selectionModel();
    if (!selection || !m_model || m_rubber.isNull()) {
        return;
    }
    if (m_look == Look::Tiles) {
        rubberTiles(selection);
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
    range.select(m_model->index(top, 0), m_model->index(bottom, m_model->columnCount() - 1));
    selection->select(range, QItemSelectionModel::ClearAndSelect);
    // The cursor sits at the end of the band the pointer is at.
    const int cursorRow = rowAt(qBound(0, m_pointer.y(), yBottom));
    const QModelIndex cursor = m_model->index(cursorRow >= 0 ? cursorRow : bottom, 0);
    selection->setCurrentIndex(cursor, QItemSelectionModel::NoUpdate);
}

// The band over the grid: the rectangle of tiles from the tile at its top-left
// corner to the tile at its bottom-right corner, a corner below the last row
// of tiles or right of the last column meaning the last occupied cell.
void FileView::rubberTiles(QItemSelectionModel *selection)
{
    const QRect area = viewport()->rect();
    const int count = columns();
    const int lastRow = (m_model->rowCount() - 1) / count;
    const int topTile = rowAt(qBound(0, m_rubber.top(), area.bottom()));
    const int yBottom = qMin(m_rubber.bottom(), area.bottom());
    if (topTile < 0 || topTile > lastRow) {
        // The band shrank back into empty space.
        selection->clear();
        return;
    }
    int bottomTile = rowAt(yBottom);
    if (bottomTile < 0 || bottomTile > lastRow) {
        // Below the last row of tiles, the band still touches that row.
        bottomTile = lastRow;
    }
    const int leftColumn = qBound(0, columnAt(qBound(0, m_rubber.left(), area.right())), count - 1);
    const int rightColumn = qBound(0, columnAt(qBound(0, m_rubber.right(), area.right())), count - 1);
    QItemSelection range;
    for (int tileRow = topTile; tileRow <= bottomTile; ++tileRow) {
        const int from = tileRow * count + leftColumn;
        if (from >= m_model->rowCount()) {
            continue;  // the empty cells of the short last row
        }
        range.select(viewIndexOfFile(from),
                     viewIndexOfFile(qMin(tileRow * count + rightColumn, m_model->rowCount() - 1)));
    }
    selection->select(range, QItemSelectionModel::ClearAndSelect);
    // The cursor sits at the end of the band the pointer is at.
    const QModelIndex cursorCell = indexAt(QPoint(qBound(0, m_pointer.x(), area.right()),
                                                  qBound(0, m_pointer.y(), yBottom)));
    selection->setCurrentIndex(cursorCell.isValid() ? cursorCell
                                                    : viewIndexOfFile(m_model->rowCount() - 1),
                                 QItemSelectionModel::NoUpdate);
}

void FileView::setSpringLoadInterval(std::chrono::milliseconds ms)
{
    m_springInterval = ms;
}

void FileView::setDropRow(int row)
{
    if (m_dropRow == row) {
        return;
    }
    m_springTimer.stop();
    m_dropRow = row;
    if (m_dropRow >= 0) {
        m_springTimer.start(m_springInterval);
    }
    viewport()->update();
}

void FileView::updateDropRow(const QPoint &position, const QMimeData &mime)
{
    // Only a folder row is highlighted; elsewhere the drop goes to this folder.
    const QModelIndex index = indexAt(position);
    const FileEntry *entry = entryOf(index);
    if (entry && entry->isDir && dropIsPossible(mime, entry->path)) {
        setDropRow(index.row());
        m_dropColumn = index.column();
    } else {
        setDropRow(-1);
        m_dropColumn = 0;
    }
}

QString FileView::dropTarget(const QPoint &position) const
{
    // A folder row takes the drop; anything else means this folder.
    const FileEntry *entry = entryOf(indexAt(position));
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
    QModelIndexList rows;
    if (m_look == Look::Details) {
        rows = selectionModel()->selectedRows(FileModel::NameColumn);
    } else {
        for (const QModelIndex &index : selectionModel()->selectedIndexes()) {
            if (index.isValid()) {
                rows.append(index);
            }
        }
    }
    if (rows.isEmpty()) {
        return;
    }
    auto *mime = model()->mimeData(rows);
    if (!mime) {
        return;
    }

    // A picture of the first rows of the selection, under the pointer: strips
    // as wide as the viewport in the list, the united rect of the dragged
    // tiles in the grid.
    QRect bounds;
    for (const QModelIndex &row : rows) {
        const QRect cell = visualRect(row);
        const QRect strip = m_look == Look::Tiles
                ? cell
                : QRect(0, cell.top(), viewport()->width(), cell.height());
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
        bool ask = false;
        const Qt::DropAction action = dropAction(mime, event->modifiers(), &ask);
        QString label;
        if (ask) {
            label = tr("Copy / Move…");
        } else if (action == Qt::MoveAction) {
            label = tr("Move");
        } else {
            label = tr("Copy");
        }
        if (m_dragActionLabel != label) {
            m_dragActionLabel = label;
            viewport()->update();
        }
        event->acceptProposedAction();
    } else {
        if (!m_dragActionLabel.isEmpty()) {
            m_dragActionLabel.clear();
            viewport()->update();
        }
        event->ignore();
    }
}

void FileView::dragLeaveEvent(QDragLeaveEvent *event)
{
    QTableView::dragLeaveEvent(event);
    setDropRow(-1);
    if (!m_dragActionLabel.isEmpty()) {
        m_dragActionLabel.clear();
        viewport()->update();
    }
}

void FileView::dropEvent(QDropEvent *event)
{
    // The base class delivers drops to the model, which doesn't take them.
    stopAutoScroll();
    setState(QAbstractItemView::NoState);
    setDropRow(-1);
    if (!m_dragActionLabel.isEmpty()) {
        m_dragActionLabel.clear();
        viewport()->update();
    }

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
