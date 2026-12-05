#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QElapsedTimer>
#include <QHeaderView>
#include <QImage>
#include <QMimeData>
#include <QPixmap>
#include <QScrollBar>
#include <QSignalSpy>
#include <QTest>
#include <QUrl>

#include <memory>

#include "helpers.h"
#include "ops/Thumbnails.h"
#include "panels/FileProxyModel.h"
#include "panels/FileView.h"
#include "panels/GridProxyModel.h"

namespace {

constexpr Qt::DropActions kCopyOrMove = Qt::CopyAction | Qt::MoveAction;

// Keeps the drag instead of running it, so that the test can see what the
// view would have dragged.
class RecordingView : public FileView {
public:
    using FileView::FileView;

    int drags = 0;
    QList<QUrl> draggedUrls;
    QByteArray draggedSource;

protected:
    void performDrag(QMimeData *mime, const QPixmap &image, const QPoint &) override
    {
        ++drags;
        draggedUrls = mime->urls();
        draggedSource = mime->data(dragSourceFormat);
        QVERIFY(image.size().width() > 0);
        delete mime;
    }
};

// A folder with folder-a, folder-b and file00.txt … file09.txt, shown in a
// window of their own. The view is a RecordingView. The checks run it in both
// looks: Details as it is, Tiles through setTiles, which pins the tile edge to
// a size that gives five grid columns at the fixture's 660 x 470.
struct Fixture {
    Fixture()
        : dir(root.path())
    {
        created = makeFolder(dir + "/folder-a") && makeFolder(dir + "/folder-b")
                 && makeFolder(dir + "/folder-a/inner");
        for (int i = 0; i < 10; ++i) {
            created = writeFile(dir + QString("/file%1.txt").arg(i, 2, 10, QLatin1Char('0')), "x")
                      && created;
        }
        proxy.setSourceModel(&model);
        view.setFileModel(&proxy);
        if (created) {
            model.setPath(dir);
        }
        listed = created && waitListed(model);

        view.resize(660, 470);
        view.show();
        listed = QTest::qWaitForWindowExposed(&view) && listed;
        view.setFocus(Qt::OtherFocusReason);
        QTest::qWait(20);
    }

    int rowOf(const QString &name) const { return rowOfName(proxy, name); }
    // The index of the file, in the model the view shows: a row of the proxy in
    // Details, the cell of its tile in Tiles.
    QModelIndex index(const QString &name) const
    {
        const int row = rowOf(name);
        if (view.look() != Look::Tiles) {
            return proxy.index(row, FileModel::NameColumn);
        }
        return static_cast<const GridProxyModel *>(view.model())->fileIndex(row);
    }
    int columnsCount() const
    {
        if (view.look() != Look::Tiles) {
            return 1;
        }
        return static_cast<const GridProxyModel *>(view.model())->columns();
    }
    // Switches the fixture to Tiles and checks the column count the edge gives,
    // so that a geometry drift fails loudly instead of shifting every point.
    void setTiles(int edge, int expectedColumns)
    {
        view.setTileEdge(edge);
        view.setLook(Look::Tiles);
        listed = listed && columnsCount() == expectedColumns;
    }
    // The grid row of a file's tile; its file row in Details.
    int tileRowOf(const QString &name) const { return index(name).row(); }
    QPoint pointOf(const QString &name)
    {
        const QModelIndex at = index(name);
        view.scrollTo(at);
        return view.visualRect(at).center();
    }
    // Below the last row, where the table is empty; in Tiles the last
    // unoccupied cell of the last grid row.
    QPoint emptyPoint()
    {
        if (view.look() != Look::Tiles) {
            return QPoint(view.viewport()->width() / 2, view.viewport()->height() - 12);
        }
        const int columns = columnsCount();
        const int lastRow = view.model()->rowCount() - 1;
        const QModelIndex first = static_cast<const GridProxyModel *>(view.model())->fileIndex(lastRow * columns);
        view.scrollTo(first);
        // The last column of the last grid row, where the files run out; when
        // even that column is filled, the first one that is free.
        int column = columns - 1;
        if (lastRow * columns + column < proxy.rowCount()) {
            column = qBound(0, proxy.rowCount() - lastRow * columns, columns - 1);
        }
        return QPoint(view.columnViewportPosition(column) + view.columnWidth(column) / 2,
                      view.rowViewportPosition(lastRow) + view.rowHeight(lastRow) / 2);
    }

    // Names of the selected rows, as the view reports them.
    QStringList selected() const
    {
        QStringList result;
        for (const QString &path : view.selectedPaths()) {
            result.append(QFileInfo(path).fileName());
        }
        return result;
    }
    QString currentName() const
    {
        return view.currentIndex().data().toString().normalized(QString::NormalizationForm_C);
    }
    void click(const QString &name, Qt::KeyboardModifiers modifiers = Qt::NoModifier)
    {
        QTest::mouseClick(view.viewport(), Qt::LeftButton, modifiers, pointOf(name));
    }

    QTemporaryDir root;
    QString dir;
    FileModel model;
    FileProxyModel proxy;
    RecordingView view;
    bool created = false;
    bool listed = false;
};

// Press, move in a straight line, release.
void dragMouse(QWidget *widget, const QPoint &from, const QPoint &to, int steps = 6)
{
    QTest::mousePress(widget, Qt::LeftButton, Qt::NoModifier, from);
    for (int i = 1; i <= steps; ++i) {
        QTest::mouseMove(widget, from + (to - from) * i / steps);
    }
    QTest::mouseRelease(widget, Qt::LeftButton, Qt::NoModifier, to);
}

// Delivers a drop to the view's viewport; whether it was accepted. Qt only
// delivers a drop to a view that took the drag when it entered, so that is
// sent first.
bool dropAt(Fixture &f, const QMimeData &mime, const QPoint &position,
            Qt::KeyboardModifiers modifiers = Qt::NoModifier)
{
    QDragEnterEvent enter(position, kCopyOrMove, &mime, Qt::NoButton, modifiers);
    QCoreApplication::sendEvent(f.view.viewport(), &enter);
    QDropEvent event(QPointF(position), kCopyOrMove, &mime, Qt::NoButton, modifiers);
    QCoreApplication::sendEvent(f.view.viewport(), &event);
    return event.isAccepted();
}

// Asks for the context menu at `position`, as a right-click does. (The window
// layer turns a right-click into this event; the test harness skips it.)
void rightClick(Fixture &f, const QPoint &position)
{
    QContextMenuEvent menu(QContextMenuEvent::Mouse, position,
                           f.view.viewport()->mapToGlobal(position));
    QCoreApplication::sendEvent(f.view.viewport(), &menu);
}

// Arguments of a FileView::dropped signal.
struct Drop {
    QList<QUrl> urls;
    QString target;
    Qt::DropAction action;
    bool ask;
};

Drop dropFrom(const QVariantList &arguments)
{
    return {arguments.at(0).value<QList<QUrl>>(), arguments.at(1).toString(),
            arguments.at(2).value<Qt::DropAction>(), arguments.at(3).toBool()};
}

QStringList fileNames(const QList<QUrl> &urls)
{
    QStringList names;
    for (const QUrl &url : urls) {
        names.append(QFileInfo(url.toLocalFile()).fileName());
    }
    return names;
}

// ---- the list previews (M4) ----

// An opaque picture of one colour.
QImage solidPicture(int width, int height, const QColor &colour)
{
    QImage image(width, height, QImage::Format_RGB32);
    image.fill(colour);
    return image;
}

bool writePng(const QString &path, const QImage &image)
{
    return image.save(path, "PNG");
}

// Renders the Name cell of `row` into an image, as the delegate paints it.
QImage paintNameCell(FileView &view, int row)
{
    const QModelIndex index = view.model()->index(row, FileModel::NameColumn);
    const QRect rect = view.visualRect(index);
    QImage image(rect.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::white);
    view.viewport()->render(&image, QPoint(), QRegion(rect));
    return image;
}

// How many pixels of `colour` (within `tolerance`) the left reach of the
// painted cell holds: the 32 x 32 square sits at the icon's place.
int countPixels(const QImage &image, const QColor &colour, int tolerance = 30)
{
    int count = 0;
    const int reach = qMin(64, image.width());
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < reach; ++x) {
            const QColor pixel = image.pixelColor(x, y);
            if (qAbs(pixel.red() - colour.red()) <= tolerance
                && qAbs(pixel.green() - colour.green()) <= tolerance
                && qAbs(pixel.blue() - colour.blue()) <= tolerance) {
                ++count;
            }
        }
    }
    return count;
}

// The picture the store is warmed with for `path`, under the request the
// view makes at 32 logical pixels.
void warmStore(ThumbnailStore &store, const QString &path, const QColor &colour, qreal ratio)
{
    const QFileInfo info(path);
    Thumbnails::Request request;
    request.path = path;
    request.size = info.size();
    request.modified = info.lastModified();
    request.edge = 32;
    request.ratio = ratio;
    QImage picture(32, 32, QImage::Format_ARGB32_Premultiplied);
    picture.fill(colour);
    store.insert(Thumbnails::keyFor(request), picture);
}

}  // namespace

class TestFileView : public QObject {
    Q_OBJECT

private slots:
    void clickSelectsShiftExtendsCtrlToggles();
    void pressAndDragSweepsARange();
    void dragStartsOnlyFromSelectedRows();
    void rubberBandSelects();
    void doubleClickAndEnterOpen();
    void insertAndSpaceMarkInPlace();
    void typingOpensTheQuickSearchAndJumps();
    void theQuickSearchTakesWildcardsAndEscapeGoesBack();
    void arrowsSelectOneRowShiftExtends();
    void arrowsWalkTheCursorAndLeaveTheMarks();
    void rightClickSelectsRowForMenu();
    void dropLandsInFolderUnderPointer();
    void dropChoosesCopyOrMove();
    void impossibleDropsAreRejected();
    void dragOverHighlightsFolderRow();
    void narrowPanesDropColumns();

    void everythingWorksInTheTileView();
    void navigationRestoresInTheTileView();
    void liveFilterWorksInTheTileView();

    // ---- the list previews (SPEC-THUMB-001, M4) ----
    void theListShowsThumbnailsInPlaceOfTypeIcons();
    void aLateThumbnailLeavesCursorAndMarksAlone();

private:
    // The bodies of the sixteen behaviours, against either look of the view:
    // every slot above calls its check with Details, and
    // everythingWorksInTheTileView calls all of them with Tiles.
    void check_clickSelectsShiftExtendsCtrlToggles(Look look);
    void check_pressAndDragSweepsARange(Look look);
    void check_dragStartsOnlyFromSelectedRows(Look look);
    void check_rubberBandSelects(Look look);
    void check_doubleClickAndEnterOpen(Look look);
    void check_insertAndSpaceMarkInPlace(Look look);
    void check_typingOpensTheQuickSearchAndJumps(Look look);
    void check_theQuickSearchTakesWildcardsAndEscapeGoesBack(Look look);
    void check_arrowsSelectOneRowShiftExtends(Look look);
    void check_arrowsWalkTheCursorAndLeaveTheMarks(Look look);
    void check_rightClickSelectsRowForMenu(Look look);
    void check_dropLandsInFolderUnderPointer(Look look);
    void check_dropChoosesCopyOrMove(Look look);
    void check_impossibleDropsAreRejected(Look look);
    void check_dragOverHighlightsFolderRow(Look look);
    void check_narrowPanesDropColumns(Look look);
    // One cursor move over a full viewport of 256 px tiles, timed as one
    // synchronous repaint; the number goes to the output, the bound lives in
    // plan.md §D (16 ms) and is recorded in the SPEC's progress, not asserted.
    void measureCursorMoveAt256PxTiles();
};

void TestFileView::clickSelectsShiftExtendsCtrlToggles()
{
    check_clickSelectsShiftExtendsCtrlToggles(Look::Details);
}

void TestFileView::check_clickSelectsShiftExtendsCtrlToggles(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QCOMPARE(f.proxy.rowCount(), 12);
    QSignalSpy activated(&f.view, &FileView::activated);

    // A plain click moves the cursor and leaves the marks alone.
    QTest::keyClick(&f.view, Qt::Key_Space);  // mark the first row, to have one
    QCOMPARE(f.selected(), QStringList({"folder-a"}));
    f.click("file03.txt");
    QCOMPARE(f.selected(), QStringList({"folder-a"}));
    QCOMPARE(f.currentName(), QString("file03.txt"));

    // Shift+click marks the range it passes over; other marks give way to it.
    f.click("file06.txt", Qt::ShiftModifier);
    QCOMPARE(f.selected(), QStringList({"file03.txt", "file04.txt", "file05.txt",
                                        "file06.txt"}));

    // Ctrl+click marks single rows and unmarks them again.
    f.click("file08.txt", Qt::ControlModifier);
    QCOMPARE(f.selected(), QStringList({"file03.txt", "file04.txt", "file05.txt",
                                        "file06.txt", "file08.txt"}));

    f.click("file04.txt", Qt::ControlModifier);  // toggles it off again
    QCOMPARE(f.selected(), QStringList({"file03.txt", "file05.txt", "file06.txt", "file08.txt"}));

    // A plain click on a marked row keeps the marks; the cursor stands there.
    f.click("file06.txt");
    QCOMPARE(f.selected(), QStringList({"file03.txt", "file05.txt", "file06.txt", "file08.txt"}));
    QCOMPARE(f.currentName(), QString("file06.txt"));

    // A click on empty space clears the marks.
    QTest::mouseClick(f.view.viewport(), Qt::LeftButton, Qt::NoModifier, f.emptyPoint());
    QCOMPARE(f.selected(), QStringList());
    QVERIFY(activated.count() >= 6);
}

void TestFileView::pressAndDragSweepsARange()
{
    check_pressAndDragSweepsARange(Look::Details);
}

void TestFileView::check_pressAndDragSweepsARange(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);

    // Press on an unselected row, move down: everything in between is selected.
    // In Tiles the sweep marks the rectangle of tiles between the two cells.
    dragMouse(f.view.viewport(), f.pointOf("file02.txt"), f.pointOf("file06.txt"));
    if (look == Look::Tiles) {
        QCOMPARE(f.selected(), QStringList({"file01.txt", "file02.txt",
                                            "file06.txt", "file07.txt"}));
    } else {
        QCOMPARE(f.selected(), QStringList({"file02.txt", "file03.txt", "file04.txt", "file05.txt",
                                            "file06.txt"}));
    }
    QCOMPARE(f.currentName(), QString("file06.txt"));

    // Upwards, and replacing what was selected before. In Tiles the two files
    // sit in neighbouring rows of tiles: the rectangle takes their columns in
    // both rows.
    dragMouse(f.view.viewport(), f.pointOf("file08.txt"), f.pointOf("file05.txt"));
    if (look == Look::Tiles) {
        QCOMPARE(f.selected(), QStringList({"file03.txt", "file04.txt", "file05.txt",
                                            "file08.txt", "file09.txt"}));
    } else {
        QCOMPARE(f.selected(), QStringList({"file05.txt", "file06.txt", "file07.txt", "file08.txt"}));
    }
    QCOMPARE(f.currentName(), QString("file05.txt"));

    // Moving past the last row keeps the whole range up to the pointer. In
    // Tiles the sweep starts at the first tile, so the rectangle covers the
    // whole grid.
    dragMouse(f.view.viewport(), f.pointOf(look == Look::Tiles ? "folder-a" : "file00.txt"),
              f.emptyPoint());
    if (look == Look::Tiles) {
        QCOMPARE(f.selected().size(), 12);
    } else {
        QCOMPARE(f.selected(), QStringList({"file00.txt", "file01.txt", "file02.txt", "file03.txt",
                                            "file04.txt", "file05.txt", "file06.txt", "file07.txt",
                                            "file08.txt", "file09.txt"}));
    }
    QCOMPARE(f.view.drags, 0);
}

void TestFileView::dragStartsOnlyFromSelectedRows()
{
    check_dragStartsOnlyFromSelectedRows(Look::Details);
}

void TestFileView::check_dragStartsOnlyFromSelectedRows(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QSignalSpy dragStarted(&f.view, &FileView::dragStarted);
    const int rowHeight = f.view.rowHeight(f.index("file03.txt").row());
    QVERIFY(rowHeight > 10);
    // In Tiles the sweep from file03 runs down its column of tiles, so the
    // range and the marked file to press on differ from the list's.
    const QString pressed = look == Look::Tiles ? "file08.txt" : "file04.txt";
    const QStringList dragged = look == Look::Tiles ? QStringList({"file03.txt", "file08.txt"})
                                                    : QStringList({"file03.txt", "file04.txt",
                                                                   "file05.txt"});

    // Press on file03, which is not selected: moving selects instead of dragging.
    dragMouse(f.view.viewport(), f.pointOf("file03.txt"),
              f.pointOf("file03.txt") + QPoint(0, 2 * rowHeight));
    QCOMPARE(f.view.drags, 0);
    if (look == Look::Tiles) {
        QCOMPARE(f.selected(), QStringList({"file03.txt", "file08.txt"}));
    } else {
        QCOMPARE(f.selected(), QStringList({"file03.txt", "file04.txt", "file05.txt"}));
    }

    // Press on a marked file: moving drags the whole selection.
    const QPoint moved = f.pointOf(pressed) + QPoint(0, rowHeight);
    QTest::mousePress(f.view.viewport(), Qt::LeftButton, Qt::NoModifier, f.pointOf(pressed));
    QTest::mouseMove(f.view.viewport(), moved);
    QTest::mouseRelease(f.view.viewport(), Qt::LeftButton, Qt::NoModifier, moved);
    QCOMPARE(f.view.drags, 1);
    QCOMPARE(dragStarted.count(), 1);
    QCOMPARE(fileNames(f.view.draggedUrls), dragged);
    QCOMPARE(f.view.draggedSource, f.dir.toUtf8());
    QVERIFY(f.view.isDragOutEnabled());

    // Switched off, the same gesture selects instead of dragging.
    f.view.setDragOutEnabled(false);
    QVERIFY(!f.view.isDragOutEnabled());
    dragMouse(f.view.viewport(), f.pointOf("file05.txt"),
              f.pointOf("file05.txt") + QPoint(0, -2 * rowHeight));
    QCOMPARE(f.view.drags, 1);
    QCOMPARE(dragStarted.count(), 1);
}

void TestFileView::rubberBandSelects()
{
    check_rubberBandSelects(Look::Details);
}

void TestFileView::check_rubberBandSelects(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QCOMPARE(f.selected(), QStringList());
    QVERIFY(f.emptyPoint().y() > f.pointOf("file09.txt").y());

    // From empty space up to the middle of file07: file07, file08 and file09.
    // In Tiles the empty space is the last tile of the last row, so the band
    // is dragged to the tile where that row starts (file05's) and takes the
    // row's tail from file05 to file07.
    const QString bandTo = look == Look::Tiles ? "file05.txt" : "file07.txt";
    dragMouse(f.view.viewport(), f.emptyPoint(), f.pointOf(bandTo));
    QCOMPARE(f.selected(), look == Look::Tiles ? QStringList({"file05.txt", "file06.txt",
                                                              "file07.txt"})
                                               : QStringList({"file07.txt", "file08.txt",
                                                              "file09.txt"}));

    // From empty space past the top: everything. The band has to span the
    // whole width for that; in Tiles it starts at the far column, so it is
    // dragged to above the first column instead of straight up.
    const QPoint pastTheTop = look == Look::Tiles ? QPoint(f.pointOf("folder-a").x(), 0)
                                                  : QPoint(f.emptyPoint().x(), 0);
    dragMouse(f.view.viewport(), f.emptyPoint(), pastTheTop);
    QCOMPARE(f.selected().size(), 12);

    // Back into empty space only: nothing.
    dragMouse(f.view.viewport(), f.emptyPoint(), f.emptyPoint() - QPoint(0, 4));
    QCOMPARE(f.selected(), QStringList());

    // Replaces an existing selection instead of adding to it.
    f.click("file01.txt");
    dragMouse(f.view.viewport(), f.emptyPoint(), f.pointOf("file08.txt"));
    QCOMPARE(f.selected(), QStringList({"file08.txt", "file09.txt"}));
    QCOMPARE(f.view.drags, 0);
}

void TestFileView::doubleClickAndEnterOpen()
{
    check_doubleClickAndEnterOpen(Look::Details);
}

void TestFileView::check_doubleClickAndEnterOpen(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QSignalSpy opened(&f.view, &FileView::openRequested);
    QSignalSpy up(&f.view, &FileView::upRequested);

    QTest::mouseDClick(f.view.viewport(), Qt::LeftButton, Qt::NoModifier, f.pointOf("folder-b"));
    QCOMPARE(opened.count(), 1);
    // The row of the opened item is the file's own only in Details; in Tiles
    // the item is the tile, so the path tells the file.
    if (look == Look::Tiles) {
        QCOMPARE(opened.at(0).at(0).toModelIndex().data(FileModel::PathRole).toString(),
                 f.dir + "/folder-b");
    } else {
        QCOMPARE(opened.at(0).at(0).toModelIndex().row(), f.rowOf("folder-b"));
    }
    // Opening is not renaming: no editor may appear.
    QVERIFY(f.view.indexWidget(f.index("folder-b")) == nullptr);

    f.view.setCurrentIndex(f.index("file05.txt"));
    QTest::keyClick(&f.view, Qt::Key_Return);
    QCOMPARE(opened.count(), 2);
    if (look == Look::Tiles) {
        QCOMPARE(opened.at(1).at(0).toModelIndex().data(FileModel::PathRole).toString(),
                 f.dir + "/file05.txt");
    } else {
        QCOMPARE(opened.at(1).at(0).toModelIndex().row(), f.rowOf("file05.txt"));
    }
    QTest::keyClick(&f.view, Qt::Key_Enter);
    QCOMPARE(opened.count(), 3);

    QTest::keyClick(&f.view, Qt::Key_Backspace);
    QCOMPARE(up.count(), 1);
    QCOMPARE(opened.count(), 3);
}

void TestFileView::insertAndSpaceMarkInPlace()
{
    check_insertAndSpaceMarkInPlace(Look::Details);
}

void TestFileView::check_insertAndSpaceMarkInPlace(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    f.view.setCurrentIndex(f.index("file00.txt"));
    QCOMPARE(f.selected(), QStringList({"file00.txt"}));

    // Space and Insert mark the row under the cursor, and the cursor stays.
    // Pressed on a marked row, they take the mark away.
    QTest::keyClick(&f.view, Qt::Key_Space);
    QCOMPARE(f.selected(), QStringList());
    QCOMPARE(f.currentName(), QString("file00.txt"));

    QTest::keyClick(&f.view, Qt::Key_Insert);
    QCOMPARE(f.selected(), QStringList({"file00.txt"}));
    QCOMPARE(f.currentName(), QString("file00.txt"));

    // A row further down is marked beside the first one. In Tiles Down walks
    // one row of tiles.
    const QString next = look == Look::Tiles ? "file05.txt" : "file01.txt";
    QTest::keyClick(&f.view, Qt::Key_Down);
    QCOMPARE(f.currentName(), next);
    QCOMPARE(f.selected(), QStringList({"file00.txt"}));
    QTest::keyClick(&f.view, Qt::Key_Space);
    QCOMPARE(f.selected(), QStringList({"file00.txt", next}));
    QCOMPARE(f.currentName(), next);

    // Pressed again, it goes.
    QTest::keyClick(&f.view, Qt::Key_Space);
    QCOMPARE(f.selected(), QStringList({"file00.txt"}));
    QCOMPARE(f.currentName(), next);

    // On the last row the cursor stays, and the marking works the same. In
    // Tiles the walk starts at file05 and two tile rows bring it to the last
    // file, by the clamp.
    const int downs = look == Look::Tiles ? 2 : 8;
    const QString last = QStringLiteral("file09.txt");
    for (int i = 0; i < downs; ++i) {
        QTest::keyClick(&f.view, Qt::Key_Down);
    }
    QCOMPARE(f.currentName(), last);
    QTest::keyClick(&f.view, Qt::Key_Space);
    QCOMPARE(f.selected(), QStringList({"file00.txt", last}));
    QCOMPARE(f.currentName(), last);
}

void TestFileView::typingOpensTheQuickSearchAndJumps()
{
    check_typingOpensTheQuickSearchAndJumps(Look::Details);
}

void TestFileView::check_typingOpensTheQuickSearchAndJumps(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);

    // Typing letters opens the small field and jumps to what answers.
    QTest::keyClicks(&f.view, "file0");
    if (look == Look::Tiles) {
        QCOMPARE(f.currentName(), QString("file00.txt"));
    } else {
        QCOMPARE(f.view.currentIndex().row(), f.rowOf("file00.txt"));
    }
    QVERIFY(f.view.findChild<QLabel *>());
    QVERIFY(f.view.findChild<QLabel *>()->isVisible());

    // Enter keeps what it found, and the keys act as themselves again.
    QTest::keyClick(&f.view, Qt::Key_Return);
    QVERIFY(!f.view.findChild<QLabel *>()->isVisible());
    if (look == Look::Tiles) {
        QCOMPARE(f.currentName(), QString("file00.txt"));
    } else {
        QCOMPARE(f.view.currentIndex().row(), f.rowOf("file00.txt"));
    }
    QTest::keyClick(&f.view, Qt::Key_Space);
    // Space marks, as it does when the quick search never was: the cursor
    // moves down one row, the mark stays where it was.
    QCOMPARE(f.selected().size(), 1);
    QVERIFY(f.view.selectionModel()->isSelected(f.index("file00.txt")));
}

void TestFileView::theQuickSearchTakesWildcardsAndEscapeGoesBack()
{
    check_theQuickSearchTakesWildcardsAndEscapeGoesBack(Look::Details);
}

void TestFileView::check_theQuickSearchTakesWildcardsAndEscapeGoesBack(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    f.view.selectionModel()->setCurrentIndex(f.index("folder-a"), QItemSelectionModel::NoUpdate);

    // Nothing is named like this: the field says so, and the cursor stays.
    QTest::keyClicks(&f.view, "zzz");
    if (look == Look::Tiles) {
        QCOMPARE(f.currentName(), QString("folder-a"));
    } else {
        QCOMPARE(f.view.currentIndex().row(), f.rowOf("folder-a"));
    }
    QVERIFY(f.view.findChild<QLabel *>()->isVisible());
    QVERIFY(f.view.findChild<QLabel *>()->text().contains(
                QStringLiteral("nothing")));

    // Escape puts the cursor back and is over with it.
    QTest::keyClick(&f.view, Qt::Key_Escape);
    QVERIFY(!f.view.findChild<QLabel *>()->isVisible());
    if (look == Look::Tiles) {
        QCOMPARE(f.currentName(), QString("folder-a"));
    } else {
        QCOMPARE(f.view.currentIndex().row(), f.rowOf("folder-a"));
    }

    // A pattern with a wildcard answers the way a filter would: file0? is
    // file00 and its brothers.
    QTest::keyClicks(&f.view, "file0?");
    if (look == Look::Tiles) {
        QCOMPARE(f.currentName(), QString("file00.txt"));
    } else {
        QCOMPARE(f.view.currentIndex().row(), f.rowOf("file00.txt"));
    }
    QTest::keyClick(&f.view, Qt::Key_Escape);
    if (look == Look::Tiles) {
        QCOMPARE(f.currentName(), QString("folder-a"));
    } else {
        QCOMPARE(f.view.currentIndex().row(), f.rowOf("folder-a"));
    }
}

void TestFileView::arrowsSelectOneRowShiftExtends()
{
    check_arrowsSelectOneRowShiftExtends(Look::Details);
}

void TestFileView::check_arrowsSelectOneRowShiftExtends(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    f.click("file00.txt");
    QTest::keyClick(&f.view, Qt::Key_Space);  // the row under the cursor is marked

    // A plain arrow walks the cursor; the mark stays behind. In Tiles a plain
    // Down walks one row of tiles.
    const QString below = look == Look::Tiles ? "file05.txt" : "file01.txt";
    QTest::keyClick(&f.view, Qt::Key_Down);
    QCOMPARE(f.selected(), QStringList({"file00.txt"}));
    QCOMPARE(f.currentName(), below);

    // Shift+arrows extend the selection from where the cursor stands, one file
    // at a time in either look.
    const QString first = look == Look::Tiles ? "file05.txt" : "file01.txt";
    const QString second = look == Look::Tiles ? "file06.txt" : "file02.txt";
    const QString third = look == Look::Tiles ? "file07.txt" : "file03.txt";
    QTest::keyClick(&f.view, Qt::Key_Down, Qt::ShiftModifier);
    QTest::keyClick(&f.view, Qt::Key_Down, Qt::ShiftModifier);
    QCOMPARE(f.selected(), QStringList({first, second, third}));
    QCOMPARE(f.currentName(), third);

    // A plain arrow back only walks: what is selected stays selected. In the
    // grid it walks one tile up — from file07's tile that lands on file02,
    // as it does in the list from file03's row.
    QTest::keyClick(&f.view, Qt::Key_Up);
    QCOMPARE(f.currentName(), QString("file02.txt"));
    QCOMPARE(f.selected(), QStringList({first, second, third}));

    QTest::keyClick(&f.view, Qt::Key_Home);
    QCOMPARE(f.currentName(), QString("folder-a"));
    QCOMPARE(f.selected().size(), 3);
    QTest::keyClick(&f.view, Qt::Key_End);
    // End is the last occupied cell in either look, and the last file is
    // file09 in both.
    QCOMPARE(f.currentName(), QString("file09.txt"));
    QCOMPARE(f.selected().size(), 3);
}

void TestFileView::arrowsWalkTheCursorAndLeaveTheMarks()
{
    check_arrowsWalkTheCursorAndLeaveTheMarks(Look::Details);
}

void TestFileView::check_arrowsWalkTheCursorAndLeaveTheMarks(Look look)
{
    // The pair that makes the keyboard work: Space marks the row under the
    // cursor, the arrows walk the cursor over the marks without touching
    // them.
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);

    QTest::keyClick(&f.view, Qt::Key_Space);  // marks the first row
    QCOMPARE(f.selected(), QStringList({"folder-a"}));
    QCOMPARE(f.currentName(), QString("folder-a"));

    // Two Downs put the cursor on file00 in the list; in the grid of five
    // columns they walk a column of tiles down to file08.
    const QString walked = look == Look::Tiles ? "file08.txt" : "file00.txt";
    for (int i = 0; i < 2; ++i) {
        QTest::keyClick(&f.view, Qt::Key_Down);
    }
    QCOMPARE(f.currentName(), walked);
    QTest::keyClick(&f.view, Qt::Key_Space);  // marks here as well
    QCOMPARE(f.selected(), QStringList({"folder-a", walked}));

    QTest::keyClick(&f.view, Qt::Key_Home);
    QTest::keyClick(&f.view, Qt::Key_End);
    QCOMPARE(f.selected(), QStringList({"folder-a", walked}));
    // End is the last occupied cell in either look, and the last file is
    // file09 in both.
    QCOMPARE(f.currentName(), QString("file09.txt"));

    // As the keys arrive from a real keyboard on macOS: the arrows are
    // keypad keys there, pressed with the keypad modifier. They walk the
    // cursor just the same, and the marks stay.
    QTest::keyClick(&f.view, Qt::Key_Up, Qt::KeypadModifier);
    QTest::keyClick(&f.view, Qt::Key_Down, Qt::KeypadModifier);
    QCOMPARE(f.currentName(), QString("file09.txt"));
    QCOMPARE(f.selected(), QStringList({"folder-a", walked}));
    QTest::keyClick(&f.view, Qt::Key_Space, Qt::KeypadModifier);
    QCOMPARE(f.selected().size(), 3);
    QTest::keyClick(&f.view, Qt::Key_Space, Qt::KeypadModifier);
    QCOMPARE(f.selected(), QStringList({"folder-a", walked}));

    // The last row is marked and unmarked in place.
    QTest::keyClick(&f.view, Qt::Key_Space);
    QCOMPARE(f.selected().size(), 3);
    QTest::keyClick(&f.view, Qt::Key_Space);
    QCOMPARE(f.selected(), QStringList({"folder-a", walked}));
}

void TestFileView::rightClickSelectsRowForMenu()
{
    check_rightClickSelectsRowForMenu(Look::Details);
}

void TestFileView::check_rightClickSelectsRowForMenu(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QSignalSpy menu(&f.view, &FileView::contextMenuRequested);
    f.click("file02.txt");
    rightClick(f, f.pointOf("file05.txt"));
    QCOMPARE(f.selected(), QStringList({"file05.txt"}));
    QCOMPARE(menu.count(), 1);
    QCOMPARE(menu.at(0).at(0).toPoint(), f.pointOf("file05.txt"));

    // On a selected row, the selection stays as it is.
    f.click("file06.txt", Qt::ControlModifier);
    QCOMPARE(f.selected(), QStringList({"file05.txt", "file06.txt"}));
    rightClick(f, f.pointOf("file06.txt"));
    QCOMPARE(f.selected(), QStringList({"file05.txt", "file06.txt"}));
    QCOMPARE(menu.count(), 2);

    // From empty space too.
    rightClick(f, f.emptyPoint());
    QCOMPARE(f.selected(), QStringList({"file05.txt", "file06.txt"}));
    QCOMPARE(menu.count(), 3);

    // The keyboard's menu key asks for it at the cursor row.
    QTest::keyClick(&f.view, Qt::Key_Menu);
    QCOMPARE(menu.count(), 4);
    QVERIFY(menu.at(3).at(0).toPoint().y() > 0);
}

void TestFileView::dropLandsInFolderUnderPointer()
{
    check_dropLandsInFolderUnderPointer(Look::Details);
}

void TestFileView::check_dropLandsInFolderUnderPointer(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QSignalSpy dropped(&f.view, &FileView::dropped);
    QMimeData mime;  // as if dragged in from another application
    mime.setUrls({QUrl::fromLocalFile(f.dir + "/elsewhere/photo.jpg")});

    // A folder row takes the drop.
    QVERIFY(dropAt(f, mime, f.pointOf("folder-b")));
    QCOMPARE(dropped.count(), 1);
    Drop result = dropFrom(dropped.at(0));
    QCOMPARE(fileNames(result.urls), QStringList({"photo.jpg"}));
    QCOMPARE(result.target, f.dir + "/folder-b");

    // A file row or empty space means the folder that is listed.
    QVERIFY(dropAt(f, mime, f.pointOf("file03.txt")));
    QCOMPARE(dropFrom(dropped.at(1)).target, f.dir);
    QVERIFY(dropAt(f, mime, f.emptyPoint()));
    QCOMPARE(dropFrom(dropped.at(2)).target, f.dir);
    QCOMPARE(dropped.count(), 3);
}

void TestFileView::dropChoosesCopyOrMove()
{
    check_dropChoosesCopyOrMove(Look::Details);
}

void TestFileView::check_dropChoosesCopyOrMove(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QSignalSpy dropped(&f.view, &FileView::dropped);
    QMimeData external;
    external.setUrls({QUrl::fromLocalFile(f.dir + "/outside.txt")});
    QMimeData internal;  // dragged from the other pane
    internal.setUrls(external.urls());
    internal.setData(dragSourceFormat, (f.dir + "/elsewhere").toUtf8());

    // From another application: a copy, and never a question. Only a modifier
    // that says so makes it a move.
    for (Qt::KeyboardModifiers modifiers : {Qt::NoModifier, Qt::ControlModifier}) {
        QVERIFY(dropAt(f, external, f.emptyPoint(), modifiers));
        QCOMPARE(dropFrom(dropped.last()).action, Qt::CopyAction);
        QCOMPARE(dropFrom(dropped.last()).ask, false);
    }
    QVERIFY(dropAt(f, external, f.emptyPoint(), Qt::ShiftModifier));
    QCOMPARE(dropFrom(dropped.last()).action, Qt::MoveAction);
    QCOMPARE(dropFrom(dropped.last()).ask, false);
    QCOMPARE(dropped.count(), 3);

    // From this application, without a modifier: the pane has to ask.
    QVERIFY(dropAt(f, internal, f.emptyPoint()));
    Drop result = dropFrom(dropped.at(3));
    QCOMPARE(result.ask, true);
    QCOMPARE(result.action, Qt::CopyAction);
    QCOMPARE(result.target, f.dir);

    // With a modifier, that is the answer.
    QVERIFY(dropAt(f, internal, f.emptyPoint(), Qt::ShiftModifier));
    result = dropFrom(dropped.at(4));
    QCOMPARE(result.ask, false);
    QCOMPARE(result.action, Qt::MoveAction);

    QVERIFY(dropAt(f, internal, f.emptyPoint(), Qt::AltModifier));
    QCOMPARE(dropFrom(dropped.at(5)).action, Qt::MoveAction);

    QVERIFY(dropAt(f, internal, f.emptyPoint(), Qt::ControlModifier));
    result = dropFrom(dropped.at(6));
    QCOMPARE(result.ask, false);
    QCOMPARE(result.action, Qt::CopyAction);
}

void TestFileView::impossibleDropsAreRejected()
{
    check_impossibleDropsAreRejected(Look::Details);
}

void TestFileView::check_impossibleDropsAreRejected(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QSignalSpy dropped(&f.view, &FileView::dropped);

    QMimeData sameFolder;
    sameFolder.setUrls({QUrl::fromLocalFile(f.dir + "/file00.txt")});
    sameFolder.setData(dragSourceFormat, f.dir.toUtf8());
    // Dragged out of this folder and dropped back onto it.
    QVERIFY(!dropAt(f, sameFolder, f.emptyPoint()));
    QVERIFY(!dropAt(f, sameFolder, f.pointOf("file04.txt")));

    // A folder onto itself.
    QMimeData ontoItself;
    ontoItself.setUrls({QUrl::fromLocalFile(f.dir + "/folder-a")});
    QVERIFY(!dropAt(f, ontoItself, f.pointOf("folder-a")));
    QVERIFY(!FileView::dropIsPossible(ontoItself, f.dir + "/folder-a/inner"));
    // … but next to it is fine.
    QVERIFY(FileView::dropIsPossible(ontoItself, f.dir + "/folder-b"));
    QVERIFY(dropAt(f, ontoItself, f.pointOf("folder-b")));

    // The listed folder itself is part of the dragged folder.
    QMimeData parent;
    parent.setUrls({QUrl::fromLocalFile(f.root.path())});
    QVERIFY(!FileView::dropIsPossible(parent, f.dir));

    // Nothing that can be dropped.
    QMimeData web;
    web.setUrls({QUrl("https://example.com/file.txt")});
    QVERIFY(!FileView::dropIsPossible(web, f.dir));
    QVERIFY(!dropAt(f, web, f.emptyPoint()));
    QMimeData text;
    text.setText("hello");
    QVERIFY(!FileView::dropIsPossible(text, f.dir));
    QVERIFY(!FileView::dropIsPossible(text, QString()));
    QCOMPARE(dropped.count(), 1);
}

void TestFileView::dragOverHighlightsFolderRow()
{
    check_dragOverHighlightsFolderRow(Look::Details);
}

void TestFileView::check_dragOverHighlightsFolderRow(Look look)
{
    Fixture f;
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
    }
    QVERIFY(f.listed);
    QWidget *viewport = f.view.viewport();
    QMimeData external;
    external.setUrls({QUrl::fromLocalFile(f.dir + "/outside.txt")});

    QCOMPARE(f.view.dropRow(), -1);
    QDragEnterEvent enter(f.pointOf("folder-b"), kCopyOrMove, &external, Qt::NoButton,
                          Qt::NoModifier);
    QCoreApplication::sendEvent(viewport, &enter);
    QVERIFY(enter.isAccepted());
    // The row of what is hovered: the file's own in the list, its tile's in
    // the grid.
    QCOMPARE(f.view.dropRow(), f.tileRowOf("folder-b"));

    // Over a file, the drop goes to the listed folder: no row is highlighted.
    QDragMoveEvent overFile(f.pointOf("file04.txt"), kCopyOrMove, &external, Qt::NoButton,
                            Qt::NoModifier);
    QCoreApplication::sendEvent(viewport, &overFile);
    QVERIFY(overFile.isAccepted());
    QCOMPARE(f.view.dropRow(), -1);

    // The drag leaves.
    QDragLeaveEvent leave;
    QCoreApplication::sendEvent(viewport, &leave);
    QCOMPARE(f.view.dropRow(), -1);

    // What can't be dropped isn't accepted, and isn't highlighted either.
    QMimeData itself;
    itself.setUrls({QUrl::fromLocalFile(f.dir + "/folder-a")});
    QDragEnterEvent refused(f.pointOf("folder-a"), kCopyOrMove, &itself, Qt::NoButton,
                            Qt::NoModifier);
    QCoreApplication::sendEvent(viewport, &refused);
    QVERIFY(!refused.isAccepted());
    QCOMPARE(f.view.dropRow(), -1);
}

void TestFileView::narrowPanesDropColumns()
{
    check_narrowPanesDropColumns(Look::Details);
}

void TestFileView::check_narrowPanesDropColumns(Look look)
{
    Fixture f;
    QVERIFY(f.listed);
    if (look == Look::Tiles) {
        f.setTiles(120, 5);
        // The tiles are laid out by the width: narrower, fewer columns. The
        // file model's own columns are not touched.
        f.view.resize(900, 470);
        QCOMPARE(f.columnsCount(), 7);
        f.view.resize(520, 470);
        QCOMPARE(f.columnsCount(), 4);
        f.view.resize(300, 470);
        QCOMPARE(f.columnsCount(), 2);
        f.view.resize(190, 470);
        QCOMPARE(f.columnsCount(), 1);
        QVERIFY(!f.view.horizontalHeader()->isVisible());
        // And back again.
        f.view.resize(660, 470);
        QCOMPARE(f.columnsCount(), 5);
        QCOMPARE(f.proxy.columnCount(), FileModel::ColumnCount);
        return;
    }

    const auto shown = [&]() {
        QStringList columns;
        for (int column = 0; column < FileModel::ColumnCount; ++column) {
            if (!f.view.isColumnHidden(column)) {
                columns.append(f.model.headerData(column, Qt::Horizontal).toString());
            }
        }
        return columns;
    };

    f.view.resize(900, 470);
    QCOMPARE(shown(), QStringList({"Name", "Size", "Type", "Modified"}));

    // Room for the names first: the type goes, then the date, then the size.
    f.view.resize(520, 470);
    QCOMPARE(shown(), QStringList({"Name", "Size", "Modified"}));
    f.view.resize(300, 470);
    QCOMPARE(shown(), QStringList({"Name", "Size"}));
    f.view.resize(190, 470);
    QCOMPARE(shown(), QStringList({"Name"}));
    QVERIFY(f.view.columnWidth(FileModel::NameColumn) >= 150);

    // And back again.
    f.view.resize(900, 470);
    QCOMPARE(shown(), QStringList({"Name", "Size", "Type", "Modified"}));
    QCOMPARE(f.proxy.columnCount(), FileModel::ColumnCount);
}

void TestFileView::everythingWorksInTheTileView()
{
    check_clickSelectsShiftExtendsCtrlToggles(Look::Tiles);
    check_pressAndDragSweepsARange(Look::Tiles);
    check_dragStartsOnlyFromSelectedRows(Look::Tiles);
    check_rubberBandSelects(Look::Tiles);
    check_doubleClickAndEnterOpen(Look::Tiles);
    check_insertAndSpaceMarkInPlace(Look::Tiles);
    check_typingOpensTheQuickSearchAndJumps(Look::Tiles);
    check_theQuickSearchTakesWildcardsAndEscapeGoesBack(Look::Tiles);
    check_arrowsSelectOneRowShiftExtends(Look::Tiles);
    check_arrowsWalkTheCursorAndLeaveTheMarks(Look::Tiles);
    check_rightClickSelectsRowForMenu(Look::Tiles);
    check_dropLandsInFolderUnderPointer(Look::Tiles);
    check_dropChoosesCopyOrMove(Look::Tiles);
    check_impossibleDropsAreRejected(Look::Tiles);
    check_dragOverHighlightsFolderRow(Look::Tiles);
    check_narrowPanesDropColumns(Look::Tiles);

    // The grid itself, at three columns (the edge is pinned to give exactly
    // that at the fixture's width).
    Fixture f;
    f.setTiles(176, 3);
    QVERIFY(f.listed);
    QCOMPARE(f.columnsCount(), 3);

    // Down walks a row of tiles, Right and Left walk one tile, Up comes back.
    QTest::keyClick(&f.view, Qt::Key_Home);
    QCOMPARE(f.currentName(), QString("folder-a"));
    QTest::keyClick(&f.view, Qt::Key_Left);
    QCOMPARE(f.currentName(), QString("folder-a"));  // stays at the first cell
    QTest::keyClick(&f.view, Qt::Key_Right);
    QCOMPARE(f.currentName(), QString("folder-b"));
    QTest::keyClick(&f.view, Qt::Key_Home);
    QTest::keyClick(&f.view, Qt::Key_Down);
    QCOMPARE(f.currentName(), QString("file01.txt"));  // a row of tiles: file 3 of the list
    QTest::keyClick(&f.view, Qt::Key_Up);
    QCOMPARE(f.currentName(), QString("folder-a"));
    QTest::keyClick(&f.view, Qt::Key_End);
    QCOMPARE(f.currentName(), QString("file09.txt"));  // the last occupied cell
    QTest::keyClick(&f.view, Qt::Key_Home);
    QCOMPARE(f.currentName(), QString("folder-a"));

    // A sweep marks the rectangle of tiles between the two cells: from cell
    // (0,0) to cell (1,2), the files 0 to 5 of the list.
    dragMouse(f.view.viewport(), f.pointOf("folder-a"), f.pointOf("file03.txt"));
    QCOMPARE(f.selected(), QStringList({"folder-a", "folder-b", "file00.txt", "file01.txt",
                                        "file02.txt", "file03.txt"}));
    QCOMPARE(f.currentName(), QString("file03.txt"));

    // A rubber band over the corners of four tiles marks those four tiles, not
    // the rows below them: the files 0, 1, 3 and 4 of the list. The sweep's
    // marks give way, and the cursor stands on the first tile, unmarked, so
    // the press is not taken for a drag.
    f.view.clearSelection();
    f.view.selectionModel()->setCurrentIndex(f.index("folder-a"), QItemSelectionModel::NoUpdate);
    // QTest delivers a press at (0,0) as one at the centre of the widget, so
    // the corner is pressed one pixel in.
    const QPoint topLeft = f.view.visualRect(f.index("folder-a")).topLeft() + QPoint(1, 1);
    const QPoint innerBottomRight = f.view.visualRect(f.index("file02.txt")).bottomRight();
    dragMouse(f.view.viewport(), topLeft, innerBottomRight - QPoint(1, 1));
    if (qEnvironmentVariableIsSet("RC_M0_TRACE")) {
        qWarning() << "TRACE band" << topLeft << innerBottomRight << f.selected();
    }
    QCOMPARE(f.selected(), QStringList({"folder-a", "folder-b", "file01.txt", "file02.txt"}));

    // Insert marks the tile under the cursor and nothing else.
    QTest::keyClick(&f.view, Qt::Key_Insert);
    QCOMPARE(f.selected(), QStringList({"folder-a", "folder-b", "file01.txt"}));
    QCOMPARE(f.currentName(), QString("file02.txt"));
    QTest::keyClick(&f.view, Qt::Key_Insert);
    QCOMPARE(f.selected(), QStringList({"folder-a", "folder-b", "file01.txt", "file02.txt"}));

    // The quick search finds file07, which sits in the second column of its
    // row: the search is over the files, not over the columns.
    QTest::keyClicks(&f.view, "file07");
    QCOMPARE(f.currentName(), QString("file07.txt"));
    QTest::keyClick(&f.view, Qt::Key_Escape);

    // A drop on the folder tile highlights that tile.
    QMimeData external;
    external.setUrls({QUrl::fromLocalFile(f.dir + "/outside.txt")});
    QDragEnterEvent enter(f.pointOf("folder-b"), kCopyOrMove, &external, Qt::NoButton,
                          Qt::NoModifier);
    QCoreApplication::sendEvent(f.view.viewport(), &enter);
    QVERIFY(enter.isAccepted());
    QCOMPARE(f.view.dropRow(), f.tileRowOf("folder-b"));
    QDragLeaveEvent leave;
    QCoreApplication::sendEvent(f.view.viewport(), &leave);

    // A file deleted under the cursor re-flows the grid without a stale index.
    f.view.setCurrentIndex(f.index("file03.txt"));
    QCOMPARE(f.currentName(), QString("file03.txt"));
    QVERIFY(QFile::remove(f.dir + "/file03.txt"));
    f.model.reload();
    QVERIFY(waitListed(f.model));
    QCOMPARE(f.proxy.rowCount(), 11);
    QCOMPARE(f.view.model()->rowCount(), 4);

    // The dimming reaches the tiles through the model's own roles: the hidden
    // name in the muted foreground colour, the cut icon dimmed.
    writeFile(f.dir + "/.secret.png", "s");
    setHiddenAttribute(f.dir + "/.secret.png");
    writeFile(f.dir + "/cut.png", "c");
    f.proxy.setShowHidden(true);
    f.model.reload();
    QVERIFY(waitListed(f.model));
    f.model.setCutPaths({f.dir + "/cut.png"});
    QTest::qWait(20);
    const QModelIndex secret = f.index(".secret.png");
    const QModelIndex plain = f.index("file00.txt");
    QVERIFY(secret.data(Qt::ForegroundRole).isValid());  // hidden: the muted colour
    QVERIFY(!plain.data(Qt::ForegroundRole).isValid());  // plain: none
    QVERIFY(!f.index("cut.png").data(Qt::DecorationRole).value<QIcon>().isNull());

    // The re-emitted signals of the view are alive after the switch: the
    // connections are made again with the model (bindSelectionModel).
    QSignalSpy cursorSpy(&f.view, &FileView::cursorChanged);
    QSignalSpy selectionSpy(&f.view, &FileView::selectionChanged);
    QTest::keyClick(&f.view, Qt::Key_Down);
    QVERIFY(cursorSpy.count() >= 1);
    QTest::keyClick(&f.view, Qt::Key_Space);
    QVERIFY(selectionSpy.count() >= 1);

    measureCursorMoveAt256PxTiles();
}

void TestFileView::measureCursorMoveAt256PxTiles()
{
    Fixture m;
    m.view.resize(1180, 660);
    m.view.setTileEdge(256);
    m.view.setLook(Look::Tiles);
    QVERIFY(QTest::qWaitForWindowExposed(&m.view));
    QCOMPARE(m.columnsCount(), 4);
    QTest::qWait(50);

    // One move of the cursor over the full viewport of tiles, timed as the
    // synchronous repaint it asks for (plan.md §D). The number is recorded,
    // not asserted: the bound of 16 ms decides what M5 has to repaint.
    QTest::keyClick(&m.view, Qt::Key_Down);
    QCOMPARE(m.currentName(), QString("file02.txt"));
    QTest::qWait(50);
    QElapsedTimer timer;
    timer.start();
    m.view.viewport()->repaint();
    qInfo() << "M0 measurement: one cursor move at 1180 x 660 with 256 px tiles,"
            << timer.elapsed() << "ms (bound 16 ms)";
}

void TestFileView::navigationRestoresInTheTileView()
{
    Fixture f;
    f.setTiles(120, 5);
    QVERIFY(f.listed);

    // The cursor on one file, two others marked.
    const QString cursor = f.dir + "/file05.txt";
    const QStringList marks = {f.dir + "/file02.txt", f.dir + "/file07.txt"};
    f.view.setMarkedPaths(marks);
    f.view.setCurrentPath(cursor);
    f.view.scrollToPath(cursor);
    QCOMPARE(f.currentName(), QString("file05.txt"));
    QCOMPARE(f.selected(), QStringList({"file02.txt", "file07.txt"}));

    // navigateTo elsewhere and back, then refresh(): each time the pane brings
    // the cursor and the marks home by path, through the view's own API.
    const auto bringBack = [&] {
        f.view.setMarkedPaths(marks);
        f.view.setCurrentPath(cursor);
        f.view.scrollToPath(cursor);
    };

    f.model.setPath(f.dir + "/folder-a");
    QVERIFY(waitListed(f.model));
    QCOMPARE(f.proxy.rowCount(), 1);

    f.model.setPath(f.dir);
    QVERIFY(waitListed(f.model));
    bringBack();
    QCOMPARE(f.currentName(), QString("file05.txt"));
    QCOMPARE(f.selected(), QStringList({"file02.txt", "file07.txt"}));

    f.model.reload();
    QVERIFY(waitListed(f.model));
    bringBack();
    QCOMPARE(f.currentName(), QString("file05.txt"));
    QCOMPARE(f.selected(), QStringList({"file02.txt", "file07.txt"}));
}

void TestFileView::liveFilterWorksInTheTileView()
{
    // Twelve files, three of them named with a "p".
    QTemporaryDir root;
    const QString dir = root.path();
    bool created = true;
    const QStringList all = {"air.txt",   "black.txt", "blue.txt",  "delta.txt", "gamma.txt",
                             "green.txt", "map.png",   "one.txt",   "red.txt",   "six.txt",
                             "soup.txt",  "tape.txt"};
    for (const QString &name : all) {
        created = writeFile(dir + "/" + name, "x") && created;
    }
    QVERIFY(created);

    FileModel model;
    FileProxyModel proxy;
    RecordingView view;
    proxy.setSourceModel(&model);
    view.setFileModel(&proxy);
    model.setPath(dir);
    QVERIFY(waitListed(model));
    view.resize(660, 470);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    view.setTileEdge(120);
    view.setLook(Look::Tiles);
    QCOMPARE(proxy.rowCount(), 12);

    // The filter narrows the grid to the files that answer, in list order.
    proxy.setFilterText(QStringLiteral("p"));
    const QStringList matching = {"map.png", "soup.txt", "tape.txt"};
    QCOMPARE(rowOfName(proxy, QString()) < 0, true);  // the helper stays usable
    QCOMPARE(names(proxy), matching);
    QCOMPARE(view.model()->rowCount(), 1);
    auto *grid = static_cast<const GridProxyModel *>(view.model());
    QCOMPARE(grid->fileIndex(matching.size()).isValid(), false);  // exactly three tiles
    for (int i = 0; i < matching.size(); ++i) {
        QCOMPARE(view.model()->data(grid->fileIndex(i)).toString(), matching.at(i));
    }
    // The cursor lands on the first of them.
    QCOMPARE(view.currentIndex().data().toString(), QString("map.png"));

    // The quick search finds only among the tiles that are left.
    QTest::keyClicks(&view, "soup");
    QCOMPARE(view.currentIndex().data().toString(), QString("soup.txt"));
    QTest::keyClick(&view, Qt::Key_Return);

    // Clearing the filter shows all twelve again, the cursor where it was.
    proxy.setFilterText(QString());
    QCOMPARE(names(proxy), all);
    QCOMPARE(view.currentIndex().data().toString(), QString("soup.txt"));
}

// AC-010 (and its edges AC-010a, AC-010b). While the previews are switched
// on, a.png's Name cell shows its picture in the 32 x 32 square at the
// icon's place and the rows are 40 pixels high; b.txt and dir/ keep their
// icons; a hidden and a linked picture show theirs, the hidden name stays in
// the muted colour and the link tooltip keeps its line; a cut picture is
// painted at the cut opacity; switched off, everything is as it was before,
// to the pixel and to the row height.
void TestFileView::theListShowsThumbnailsInPlaceOfTypeIcons()
{
    QTemporaryDir root;
    const QString dir = root.path();
    const QColor red(200, 0, 0), green(0, 150, 0), yellow(255, 240, 0);
    makeFolder(dir + "/dir");
    QVERIFY(writePng(dir + "/a.png", solidPicture(48, 32, red)));
    writeFile(dir + "/b.txt", "text");
    QVERIFY(writePng(dir + "/.secret.png", solidPicture(48, 32, green)));
    setHiddenAttribute(dir + "/.secret.png");
    QVERIFY(writePng(dir + "/cut.png", solidPicture(48, 32, yellow)));
    // The link: a second name of a.png. Its picture is a.png's, read
    // through the link, as the engine decodes it.
    QVERIFY(QFile::link(dir + "/a.png", dir + "/link.png"));

    // The store is warmed, so the pane paints the moment the previews are on.
    ThumbnailStore::setSharedRoot(root.path() + "/cache");
    ThumbnailStore store(dir + "/cache");
    ThumbnailProvider provider(store);

    FileModel model;
    FileProxyModel proxy;
    FileView view;
    proxy.setSourceModel(&model);
    view.setFileModel(&proxy);
    view.setThumbnailProvider(&provider);
    model.setPath(dir);
    QVERIFY(waitListed(model));
    view.resize(660, 470);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    QTest::qWait(20);

    const qreal ratio = view.devicePixelRatioF();
    warmStore(store, dir + "/a.png", red, ratio);
    warmStore(store, dir + "/.secret.png", green, ratio);
    warmStore(store, dir + "/link.png", red, ratio);  // the target's picture
    warmStore(store, dir + "/cut.png", yellow, ratio);

    // The hidden picture joins the folder.
    proxy.setShowHidden(true);
    const int aRow = rowOfName(proxy, "a.png");
    const int secretRow = rowOfName(proxy, ".secret.png");
    const int linkRow = rowOfName(proxy, "link.png");
    const int cutRow = rowOfName(proxy, "cut.png");
    const int textRow = rowOfName(proxy, "b.txt");
    const int dirRow = rowOfName(proxy, "dir");
    QVERIFY(aRow >= 0 && secretRow >= 0 && linkRow >= 0 && cutRow >= 0 && textRow >= 0
            && dirRow >= 0);

    // As it is before: today's row height (the table's own, here 30), the
    // type icon.
    const QImage beforeOff = paintNameCell(view, aRow);
    const int heightBefore = view.rowHeight(aRow);
    QVERIFY(heightBefore >= view.fontMetrics().height() + 10);

    view.setShowsPreviews(true);
    QCOMPARE(view.rowHeight(aRow), 40);  // the greater of today's height and 40

    // a.png's Name cell has the picture; b.txt and dir/ show none of the
    // four colours.
    QVERIFY(countPixels(paintNameCell(view, aRow), red) > 100);
    QCOMPARE(countPixels(paintNameCell(view, textRow), red), 0);
    QCOMPARE(countPixels(paintNameCell(view, textRow), green), 0);
    QCOMPARE(countPixels(paintNameCell(view, dirRow), red), 0);
    QCOMPARE(countPixels(paintNameCell(view, dirRow), green), 0);

    // AC-010a: the hidden and the linked picture show theirs (the link's is
    // the target's, red).
    QVERIFY(countPixels(paintNameCell(view, secretRow), green) > 100);
    QVERIFY(countPixels(paintNameCell(view, linkRow), red) > 100);
    const QModelIndex secretIndex = proxy.index(secretRow, FileModel::NameColumn);
    const QModelIndex linkIndex = proxy.index(linkRow, FileModel::NameColumn);
    QVERIFY(secretIndex.data(Qt::ForegroundRole).isValid());  // the muted hidden colour
    QVERIFY2(linkIndex.data(Qt::ToolTipRole).toString()
                 .contains(QStringLiteral("Symbolic link to")),
             "the link's tooltip lost its line");

    // AC-010b: the cut picture at the cut opacity — the yellow blends with
    // the row behind it, so its blue channel is no longer 0; the name keeps
    // today's treatment.
    model.setCutPaths({dir + "/cut.png"});
    view.setCutPaths({dir + "/cut.png"});
    const QImage cutCell = paintNameCell(view, cutRow);
    int dimmed = 0;
    const QImage plainCell = paintNameCell(view, aRow);
    for (int y = 0; y < cutCell.height(); ++y) {
        for (int x = 0; x < qMin(64, cutCell.width()); ++x) {
            const QColor pixel = cutCell.pixelColor(x, y);
            if (pixel.red() > 230 && pixel.green() > 220 && pixel.blue() > 90
                && pixel.blue() < 210) {
                ++dimmed;
            }
        }
    }
    QVERIFY2(dimmed > 50, qPrintable(QStringLiteral("dimmed yellow pixels: %1").arg(dimmed)));
    QVERIFY(!proxy.index(cutRow, FileModel::NameColumn).data(Qt::ForegroundRole).isValid());
    QVERIFY(countPixels(plainCell, red) > 100);  // an uncut picture at full colour

    // Switched off: today again, to the pixel and to the height.
    view.setShowsPreviews(false);
    QCOMPARE(view.rowHeight(aRow), heightBefore);
    const QImage afterOff = paintNameCell(view, aRow);
    QCOMPARE(countPixels(afterOff, red), 0);
    QCOMPARE(afterOff, beforeOff);
}

// AC-011. The thumbnails arrive after the list is shown: the cursor, the
// marks, the scroll and the rows stay where they were, and each of the
// three rows now shows its picture. No dataChanged went through the model.
void TestFileView::aLateThumbnailLeavesCursorAndMarksAlone()
{
    QTemporaryDir root;
    const QString dir = root.path();
    const QColor red(200, 0, 0);
    for (int i = 0; i < 20; ++i) {
        QVERIFY(writePng(dir + QString("/p%1.png").arg(i, 2, 10, QLatin1Char('0')),
                         solidPicture(48, 32, red)));
    }

    // Nothing is warmed: the thumbnails are late, decoded on the provider's
    // own threads. The shared store is redirected: no test touches the
    // user's cache.
    ThumbnailStore::setSharedRoot(dir + "/cache");
    ThumbnailStore store(dir + "/cache");
    ThumbnailProvider provider(store);

    FileModel model;
    FileProxyModel proxy;
    FileView view;
    proxy.setSourceModel(&model);
    view.setFileModel(&proxy);
    view.setThumbnailProvider(&provider);
    model.setPath(dir);
    QVERIFY(waitListed(model));
    // Tall enough that all twenty rows are on the screen: only the visible
    // rows are made (REQ-007), and the AC's row 15 must be one of them.
    view.resize(660, 800);
    view.show();
    QVERIFY(QTest::qWaitForWindowExposed(&view));
    QTest::qWait(20);
    QSignalSpy dataChanged(&proxy, &QAbstractItemModel::dataChanged);

    // Cursor on row 3, rows 5, 6 and 9 marked, the list at the top.
    const QString p03 = dir + "/p03.png";
    const QStringList marks = {dir + "/p05.png", dir + "/p06.png", dir + "/p09.png"};
    view.setCurrentPath(p03);
    view.setMarkedPaths(marks);
    view.scrollToPath(dir + "/p00.png");
    QCOMPARE(view.currentPath(), p03);
    QCOMPARE(view.selectedPaths(), marks);
    const int scrollBefore = view.verticalScrollBar()->value();
    const QStringList rowsBefore = names(proxy);

    view.setShowsPreviews(true);
    QTRY_VERIFY_WITH_TIMEOUT(!provider.cached(dir + "/p02.png").isNull()
                                 && !provider.cached(dir + "/p08.png").isNull()
                                 && !provider.cached(dir + "/p15.png").isNull(),
                             10000);

    // Nothing moved.
    QCOMPARE(view.currentPath(), p03);
    QCOMPARE(view.selectedPaths(), marks);
    QCOMPARE(view.verticalScrollBar()->value(), scrollBefore);
    QCOMPARE(names(proxy), rowsBefore);
    QCOMPARE(dataChanged.count(), 0);

    // Each of the three rows now shows the picture.
    QVERIFY(countPixels(paintNameCell(view, 2), red) > 100);
    QVERIFY(countPixels(paintNameCell(view, 8), red) > 100);
    QVERIFY(countPixels(paintNameCell(view, 15), red) > 100);
}

QTEST_MAIN(TestFileView)
#include "fileview.moc"
