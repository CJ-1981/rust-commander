#pragma once

#include <QBasicTimer>
#include <QFontMetrics>
#include <QImage>
#include <QItemSelection>
#include <QLabel>
#include <QList>
#include <QStringList>
#include <QTableView>
#include <QTimer>
#include <QUrl>

#include <chrono>
#include <functional>

class FileProxyModel;
class GridProxyModel;
class QLabel;
class QMenu;
class ThumbnailProvider;
class QContextMenuEvent;
class QDragEnterEvent;
class QDragLeaveEvent;
class QDragMoveEvent;
class QDropEvent;
class QFocusEvent;
class QKeyEvent;
class QMimeData;
class QMouseEvent;
class QPaintEvent;
class QStyledItemDelegate;
class QTimerEvent;
struct FileEntry;

// One of the three looks of a pane's list: the detailed table, the grid of
// tiles, or the compact multi-column brief view.
enum class Look { Details, Tiles, Brief };

// The file table of one pane: selecting with mouse and keyboard, opening
// items, and drag and drop to and from other applications.
//
// Mouse: a click selects one row; Ctrl-click toggles and Shift-click extends;
// pressing an unselected row and moving the pointer selects the rows in
// between; pressing empty space draws a rubber band over the rows it touches;
// a double-click opens.
// Keyboard: arrows, Shift-arrows, Home/End, PgUp/PgDn; Insert and Space mark
// the current row and move down; Enter opens; Backspace goes up. Ctrl-arrows
// and Ctrl-Space move the cursor and toggle without touching the marks.
// In the tile view the same gestures work over the grid: the arrows walk it
// by rows of tiles, a sweep and a rubber band mark the rectangle of tiles
// between two cells.
class FileView : public QTableView {
    Q_OBJECT

public:
    explicit FileView(QWidget *parent = nullptr);

    void setFileModel(FileProxyModel *model);
    FileProxyModel *fileModel() const { return m_model; }

    // The look of the list. The cursor and the marks are carried over by path.
    void setLook(Look look);
    Look look() const { return m_look; }
    // The edge of a tile in pixels; the grid follows it and the pane's width.
    // A pane entering the tile view reads it back from the settings, so a
    // new window starts where the last wheel left.
    void setTileEdge(int edge);
    int tileEdge() const { return m_tileEdge; }

    // One turn of Ctrl+mouse wheel over the tile view: the angle adds up,
    // every full 120 takes the edge one step of 16 pixels, clamped 48..256,
    // and each step is remembered in the settings. The wheel over a pane
    // that shows tiles never reaches the text zoom (the application filter
    // consumes it), so the pane is made the active one here.
    // @MX:WARN: [AUTO] resizeTiles — the application wheel filter consumes a Ctrl+wheel and never lets the pane's own eventFilter see it
    // @MX:REASON: MainWindow::eventFilter returns true for a Ctrl+wheel over tiles, so PaneWidget would not make this pane active; this function emits activated() itself
    void resizeTiles(int angleDelta);

    // The lines a tile's name is painted in: one line when it fits, else a
    // break after what fits, the rest on a second line, elided when that
    // does not fit either.
    static QStringList tileNameLines(const QString &name, const QFontMetrics &metrics, int width);

    // The message painted in the list when a listed folder is empty.
    static QString emptyMessageFor(bool loading, const QString &error, int listedEntries);

    // The maker of the list's thumbnails. The store is the only cache: the
    // view holds no images of its own, the delegate asks through the view.
    void setThumbnailProvider(ThumbnailProvider *provider);

    // The mini previews of the detailed list: while they are on, a picture
    // takes the type icon's place in the Name column, in a square of 32
    // logical pixels, and the rows are as high as the greater of their height
    // today and 40 pixels.
    void setShowsPreviews(bool on);
    bool showsPreviews() const { return m_previews; }

    // The paths that were cut, to be moved by a paste: their picture is
    // drawn at the cut opacity, as the model draws its icons.
    void setCutPaths(const QStringList &paths);

    // Asks the provider for the pictures of the rows that are visible now.
    // The pane calls it when a listing arrives; the view on switching the
    // previews on, on scrolling and on resizing.
    void requestVisibleThumbnails();

    // The columns shown and their order, spelled as the settings spell them
    // ("name", "size", "type", "modified", "created", "extension"). The Name
    // column is always among them and always first; unknown names and
    // repeats are dropped.
    void setColumnsShown(const QStringList &ids);
    void setShowsLocationColumn(bool on);
    QStringList columnsShown() const;
    // Whether the names are painted without their extensions. What the model
    // hands out stays the full name.
    void setHideExtensions(bool hide);
    bool hideExtensions() const { return m_hideExtensions; }

    // Paths of the selected rows, top to bottom.
    QStringList selectedPaths() const;
    // Path of the row under the cursor; if there is none, of the first selected
    // row.
    QString currentPath() const;
    // The way the pane brings the cursor and the marks home after a navigation,
    // in either look: the marks at `paths` (what was marked gives way), the
    // cursor on `path`, scrolled into view.
    void setMarkedPaths(const QStringList &paths);
    void setCurrentPath(const QString &path);
    void scrollToPath(const QString &path);

    // Whether the selected items can be dragged out of the view. Dragging
    // starts only from a press on a row that was already selected.
    void setDragOutEnabled(bool enabled);
    bool isDragOutEnabled() const { return dragEnabled(); }

    // The row highlighted as the target of a drag hovering over it, or -1.
    int dropRow() const { return m_dropRow; }
    void setSpringLoadInterval(std::chrono::milliseconds ms);
    QString dragActionLabel() const { return m_dragActionLabel; }

    // Whether a drop of `mime` onto `targetFolder` would do something.
    static bool dropIsPossible(const QMimeData &mime, const QString &targetFolder);
    // What a drop of `mime` means under these keys: Copy or Move. `ask` is
    // set when the files come from this app and no modifier chose, and the
    // user is to be asked which it is to be.
    // @MX:ANCHOR: [SPEC-TABS-001] the one rule for what a drop means; the file list's dropEvent and
    // the pane's tab drop both ask it, so their answers cannot drift apart
    static Qt::DropAction dropAction(const QMimeData &mime, Qt::KeyboardModifiers modifiers,
                                     bool *ask);
    // Whether two paths name the same item. Case matters, except on Windows.
    static bool samePath(const QString &a, const QString &b);
    // Whether `path` is `folder` itself or lies inside it.
    static bool isAtOrInside(const QString &path, const QString &folder);
    // The path of what `path` names, links followed: the same folder spelled
    // through a link gives the same result. What is not there (a link whose
    // target is gone, a vanished file) has no such path, and is given back
    // cleaned.
    static QString realPath(const QString &path);

    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void changeEvent(QEvent *event) override;

signals:
    // Enter or a double-click on a row.
    void openRequested(const QModelIndex &index);
    void upRequested();
    // The user asked for the context menu; the position is in the viewport.
    void contextMenuRequested(const QPoint &position);
    // The cursor marked a folder: the pane asks the model for its size.
    void sizeRequested(const QString &path);
    // Files were dropped onto `targetFolder`. `ask` is set when they come from
    // this app and no modifier chose between copying and moving.
    void dropped(const QList<QUrl> &urls, const QString &targetFolder, Qt::DropAction action, bool ask);
    void springLoadRequested(const QString &path);
    // A drag of the selected items is starting; it ends when the drag ends.
    void dragStarted();
    // The user worked in this view.
    void activated();
    // Esc was pressed here with no quick search open.
    void escapePressed();
    // One of the pane's column choices changed: the shown set, their order,
    // or the hide-extensions choice.
    void columnsChanged();
    // The cursor or the marks moved. The pane keeps its status line from
    // these rather than from the selection model, which is swapped with the
    // model at every change of look.
    void cursorChanged();
    void selectionChanged();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    QModelIndex moveCursor(CursorAction cursorAction, Qt::KeyboardModifiers modifiers) override;
    void focusInEvent(QFocusEvent *event) override;
    void timerEvent(QTimerEvent *event) override;

    void startDrag(Qt::DropActions supportedActions) override;
    // Runs the drag once it has been decided. Separated out so that tests can
    // see what would be dragged without starting a system drag.
    virtual void performDrag(QMimeData *mime, const QPixmap &image, const QPoint &hotSpot);
    // The column menu on the header, built fresh on every request; its
    // actions are wired to this view. Separated out so that tests can ask for
    // the menu and trigger its actions without running it.
    QMenu *buildHeaderMenu(const QPoint &headerPosition);
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    // What a press starts, decided on press, before the base class selects
    // the row.
    enum class Press {
        None,    // a modifier click or another button: dragging extends the
                 // selection, as far as the base class takes it
        Sweep,   // press on an unselected row: dragging selects the rows it
                 // passes over, not a file drag
        Drag,    // press on a selected row: dragging drags the selection
        Rubber,  // press on empty space: dragging draws a rubber band
    };

    // Marks or unmarks the current row and moves the cursor down.
    void toggleCurrent();
    void toggleInPlace();
    // Moves the cursor by file rows; a step is a row of tiles over the grid.
    void moveCursor(int fileRows);
    void moveCursorTo(int fileRow);
    // Marks the files from where a run of Shift+arrows began to `fileRow`, one
    // file at a time over the grid, what was marked giving way.
    void extendSelectionTo(int fileRow);
    int visibleRows() const;
    // Selects the rows from the pressed one to the one at `position`, also
    // when that is below the last row; over the grid, the rectangle of tiles.
    void sweepTo(const QPoint &position);
    void sweepTiles(const QPoint &position, QItemSelectionModel *selection);
    // Hides the columns that don't fit when the pane is narrow. Details only:
    // the grid has no columns of its own to hide.
    void updateColumns();
    // Selects the rows the rubber band touches; over the grid, the rectangle
    // of tiles under it.
    void selectRubberRows();
    void rubberTiles(QItemSelectionModel *selection);
    void setDropRow(int row);
    // Shows or hides one of the chosen columns; the menu's checks work it.
    void setColumnChosen(int column, bool chosen);
    // Moves one column one visual place left (-1) or right (+1); the Name
    // column never moves.
    void moveColumn(int column, int places);
    // The chosen list is the display order: read it back off the header,
    // which the moves and the choices reorder.
    void syncChosenToHeader();
    // Shared by dragEnterEvent and dragMoveEvent.
    void updateDrag(QDragMoveEvent *event);
    void updateDropRow(const QPoint &position, const QMimeData &mime);
    // The folder a drop at viewport `position` would land in.
    QString dropTarget(const QPoint &position) const;
    // Rect of the row of `index` in the coordinates the delegate paints in;
    // the tile's own rect in the grid.
    QRect rowRect(const QModelIndex &index) const;

    // Type-ahead quick search, as in Total Commander: typing a letter opens
    // a small field over the list, typing goes on narrowing, Enter keeps
    // where it found, Escape puts the cursor back.
    void openQuickSearch(const QChar &first);
    void quickSearchAppend(const QChar &next);
    void quickSearchBackspace();
    void quickSearchClose(bool restore);
    void quickSearchFind(bool fromStart);
    // Whether a name answers to the pattern: substring, or wildcards when
    // the pattern has * or ?.
    static bool quickMatches(const QString &name, const QString &pattern);

    // @MX:WARN: [AUTO] fileIndexOf / viewIndexOfFile — every index that crosses between the view and the file proxy goes through them; handing a view index to m_model, or a file row where a row of tiles is meant, reads the wrong file in Tiles
    // @MX:REASON: the view's model is the grid in Tiles, whose rows are rows of tiles (FileProxyModel::entry maps foreign indexes through the wrong proxy)
    // The file row of a view index, and the view index of a file row.
    int fileIndexOf(const QModelIndex &viewIndex) const;
    QModelIndex viewIndexOfFile(int fileRow) const;
    // The view index of the file at `path`, or an invalid one.
    QModelIndex viewIndexOfPath(const QString &path) const;
    // The entry behind a view index, through the file proxy.
    const FileEntry *entryOf(const QModelIndex &viewIndex) const;
    int currentFileRow() const;
    int columns() const;
    // Wraps a change that resets the grid: the cursor and the marks are taken
    // by path before it and brought back after it.
    void changeGrid(const std::function<void()> &change);
    // True while a grid reset is under way: the snapshot below is then the
    // only memory of what was marked, the indexes of the moment being stale.
    bool m_inGridChange = false;
    // The picture of `index`'s row for the delegate, already dimmed when the
    // row is cut; a null image when there is none to show.
    QImage previewFor(const QModelIndex &index) const;
    // The same for a tile: the store's picture of the tile's file, dimmed
    // when the tile is cut; a null image when there is none, so the tile
    // paints its type icon.
    QImage tilePictureFor(const QModelIndex &index) const;
    void onThumbnailReady(const QString &path, int edge, const QImage &image);
    void updateGridGeometry();
    int columnsForWidth(int width) const;
    int tileHeight() const;
    void setupDetailsHeader();
    // The height of a row of the list: the preview's when they are on, what
    // it was when off. The tiles leave their own cell height behind.
    void applyDetailsRowHeight();
    // What a selection names: whole rows of the list, single tiles of the grid.
    QItemSelectionModel::SelectionFlags rowSelectFlags() const;
    // The connections to the selection model live here and nowhere else; made
    // again after every setModel.
    void bindSelectionModel();

    FileProxyModel *m_model = nullptr;
    GridProxyModel *m_grid = nullptr;
    ThumbnailProvider *m_thumbnails = nullptr;  // not owned: the pane owns it
    // One delegate per look, built once; the look switch swaps them.
    QStyledItemDelegate *m_detailsDelegate = nullptr;
    QStyledItemDelegate *m_tileDelegate = nullptr;
    QStyledItemDelegate *m_briefDelegate = nullptr;
    Look m_look = Look::Details;
    int m_tileEdge = 128;
    int m_wheelAngle = 0;  // the Ctrl+wheel angle not yet spent on a step
    bool m_previews = false;
    int m_detailsRowHeight = 0;  // what a row of the list is high when the previews are off
    QStringList m_cutPaths;
    int m_shiftAnchorFile = -1;  // where a run of Shift+arrows began, over the grid
    QStringList m_lastMarkPaths; // the marks, by path, as of the last change
    QString m_lastCursorPath;    // the cursor, by path, as of the last change
    QStringList m_chosenColumns;  // the columns shown and their order, by stable id
    bool m_showsLocationColumn = false;
    bool m_hideExtensions = false;
    Press m_press = Press::None;
    QPoint m_pressPos;
    QItemSelection m_pressedSelection;  // what was marked when a plain click landed
    bool m_clickedWithoutMoving = false;  // the pointer went on to drag or sweep
    QLabel *m_quickSearch = nullptr;   // the field with the pattern, over the list
    QString m_quickPattern;
    int m_quickStart = -1;             // where the cursor was when the search began
    int m_quickCursor = -1;            // where it stands now, in the search
    QRect m_rubber;
    QPoint m_pointer;
    QBasicTimer m_scrollTimer;  // scrolls while a rubber band touches an edge
    int m_dropRow = -1;         // proxy row highlighted as drop target
    int m_dropColumn = 0;       // the column of that row; a tile over the grid
    QTimer m_springTimer;
    std::chrono::milliseconds m_springInterval{700};
    QString m_dragActionLabel;
};
