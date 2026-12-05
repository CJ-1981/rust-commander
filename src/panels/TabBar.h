#pragma once

#include <QPoint>
#include <QTabBar>
#include <QTimer>

#include <chrono>

class QDragEnterEvent;
class QDragLeaveEvent;
class QDragMoveEvent;
class QDropEvent;
class QMimeData;
class QMouseEvent;

// The format a dragged-out tab names itself by. The data carries the side
// button of the tab as it stood at the drag's press, which names the tab
// wherever the bar's own move has shifted it to in the meantime.
inline constexpr auto tabDragFormat = "application/x-rust-commander-tab";

// The pane's tab bar. It says where a context menu was asked for, where a
// file drag hovers or lands, when a drag was held over a tab long enough, and
// when one of its tabs is dragged out; what those mean is the pane's decision
// (SPEC-TABS-001, plan §G.1).
class TabBar : public QTabBar {
    Q_OBJECT

public:
    explicit TabBar(QWidget *parent = nullptr);

    // The wait before a drag held over a tab switches to it.
    void setHoverSwitchInterval(std::chrono::milliseconds ms);

signals:
    // A context menu was asked for the tab at `index` (-1: none), at
    // `globalPos`. A right-click on a tab counts; the menu key is not in
    // scope.
    void tabContextMenuRequested(int index, const QPoint &globalPos);
    // Files were dropped on the tab at `index` (-1: none). The mime and the
    // keys at the drop are carried as they came; what a drop of them means is
    // the pane's decision.
    void filesDropped(int index, const QMimeData *mime, Qt::KeyboardModifiers mods);
    // A drag was held over the tab at `index` for the hover interval.
    void hoverSwitch(int index);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    // Runs the drag-out of the tab at `index` once it has been decided; the
    // mime names the tab. Separated out so that tests can see what would be
    // dragged without starting a system drag: the seam FileView::performDrag
    // opened.
    virtual void performTabDrag(int index, Qt::KeyboardModifiers mods, QMimeData *mime);

private:
    // The tab a file drag is over (-1: none of them): marked while the drag
    // sits on it, and the hover clock — started when the drag enters a tab,
    // restarted when it moves to another one, stopped off the tabs and at the
    // drop.
    void hoverOver(int index);
    // Shows whether a file drag sits on one of the tabs. The property is the
    // bar's: a QTabBar has no per-tab widget to carry one.
    void markDropping(bool dropping);

    // The tab a file drag sits on is highlighted by painting, not by a style
    // rule: the bar draws its tabs itself, so a `QTabBar::tab[...]` selector
    // reads the bar's properties alone and cannot tell one tab from the next.
    void paintEvent(QPaintEvent *event) override;

    int m_pressed = -1;      // the tab under the last press, -1 when over none
    QPoint m_pressPos;       // where that press landed
    QWidget *m_pressButton = nullptr;  // the pressed tab's close or pin
    int m_hovered = -1;      // the tab the file drag is over
    QTimer m_hover;          // single shot: a drag held still sends no move events
    std::chrono::milliseconds m_hoverInterval{600};
};
