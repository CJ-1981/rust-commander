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

// The pane's tab bar. It says where a context menu was asked for, where a
// file drag hovers or lands, and when a drag was held over a tab long enough;
// what those mean is the pane's decision. The drag-out of a tab joins it
// later (SPEC-TABS-001, plan §G.1).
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
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    // The tab a file drag is over (-1: none of them): marked while the drag
    // sits on it, and the hover clock — started when the drag enters a tab,
    // restarted when it moves to another one, stopped off the tabs and at the
    // drop.
    void hoverOver(int index);
    // Shows whether a file drag sits on one of the tabs. The property is the
    // bar's: a QTabBar has no per-tab widget to carry one.
    void markDropping(bool dropping);

    int m_hovered = -1;  // the tab the file drag is over
    QTimer m_hover;      // single shot: a drag held still sends no move events
    std::chrono::milliseconds m_hoverInterval{600};
};
