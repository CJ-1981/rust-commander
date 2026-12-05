#pragma once

#include <QPoint>
#include <QTabBar>

class QDragEnterEvent;
class QDragLeaveEvent;
class QDragMoveEvent;
class QDropEvent;
class QMimeData;
class QMouseEvent;

// The pane's tab bar. It says where a context menu was asked for, and where a
// file drag hovers or lands; what those mean is the pane's decision. The
// drag-out of a tab joins it later (SPEC-TABS-001, plan §G.1).
class TabBar : public QTabBar {
    Q_OBJECT

public:
    explicit TabBar(QWidget *parent = nullptr);

signals:
    // A context menu was asked for the tab at `index` (-1: none), at
    // `globalPos`. A right-click on a tab counts; the menu key is not in
    // scope.
    void tabContextMenuRequested(int index, const QPoint &globalPos);
    // Files were dropped on the tab at `index` (-1: none). The mime and the
    // keys at the drop are carried as they came; what a drop of them means is
    // the pane's decision.
    void filesDropped(int index, const QMimeData *mime, Qt::KeyboardModifiers mods);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    // The tab a file drag is over (-1: none of them): marked while the drag
    // sits on it, for the style sheet's dropping rule.
    void hoverOver(int index);
    // Shows whether a file drag sits on one of the tabs. The property is the
    // bar's: a QTabBar has no per-tab widget to carry one.
    void markDropping(bool dropping);

    int m_hovered = -1;  // the tab the file drag is over
};
