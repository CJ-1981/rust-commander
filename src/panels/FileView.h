#pragma once

#include <QBasicTimer>
#include <QItemSelection>
#include <QLabel>
#include <QList>
#include <QStringList>
#include <QTableView>
#include <QUrl>

class FileProxyModel;
class QLabel;
class QMenu;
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
class QTimerEvent;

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
class FileView : public QTableView {
    Q_OBJECT

public:
    explicit FileView(QWidget *parent = nullptr);

    void setFileModel(FileProxyModel *model);
    FileProxyModel *fileModel() const { return m_model; }

    // The columns shown and their order, spelled as the settings spell them
    // ("name", "size", "type", "modified", "created", "extension"). The Name
    // column is always among them and always first; unknown names and
    // repeats are dropped.
    void setColumnsShown(const QStringList &ids);
    QStringList columnsShown() const;
    // Whether the names are painted without their extensions. What the model
    // hands out stays the full name.
    void setHideExtensions(bool hide);
    bool hideExtensions() const { return m_hideExtensions; }

    // Paths of the selected rows, top to bottom.
    QStringList selectedPaths() const;
    // Path of the row under the cursor; if there is none, of the first
    // selected row.
    QString currentPath() const;

    // Whether the selected items can be dragged out of the view. Dragging
    // starts only from a press on a row that was already selected.
    void setDragOutEnabled(bool enabled);
    bool isDragOutEnabled() const { return dragEnabled(); }

    // The row highlighted as the target of a drag hovering over it, or -1.
    int dropRow() const { return m_dropRow; }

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
    // A drag of the selected items is starting; it ends when the drag ends.
    void dragStarted();
    // The user worked in this view.
    void activated();
    // Esc was pressed here with no quick search open.
    void escapePressed();
    // One of the pane's column choices changed: the shown set, their order,
    // or the hide-extensions choice.
    void columnsChanged();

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
    // Moves the cursor; the marks stay. A row of 0 means by the page.
    void moveCursor(int rows);
    void moveCursorTo(int row);
    int visibleRows() const;
    // Selects the rows from the pressed one to the one at `position`, also
    // when that is below the last row.
    void sweepTo(const QPoint &position);
    // Hides the columns that don't fit when the pane is narrow.
    void updateColumns();
    // Selects the rows the rubber band touches.
    void selectRubberRows();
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
    // Rect of the row of `index` in the coordinates the delegate paints in.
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

    FileProxyModel *m_model = nullptr;
    QStringList m_chosenColumns;  // the columns shown and their order, by stable id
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
};
