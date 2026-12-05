#pragma once

#include <QPoint>
#include <QTabBar>

// The pane's tab bar. For now it owns one thing of its own: saying where a
// context menu was asked for. The drops and the drag-out of a tab join it
// later (SPEC-TABS-001, plan §G.1).
class TabBar : public QTabBar {
    Q_OBJECT

public:
    explicit TabBar(QWidget *parent = nullptr);

signals:
    // A context menu was asked for the tab at `index` (-1: none), at
    // `globalPos`. A right-click on a tab counts; the menu key is not in
    // scope.
    void tabContextMenuRequested(int index, const QPoint &globalPos);
};
