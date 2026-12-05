#include "TabBar.h"

TabBar::TabBar(QWidget *parent)
    : QTabBar(parent)
{
    // The bar only says which tab was under the pointer and where; the pane
    // decides what the menu holds.
    setContextMenuPolicy(Qt::CustomContextMenu);
    connect(this, &QTabBar::customContextMenuRequested, this,
            [this](const QPoint &position) {
                emit tabContextMenuRequested(tabAt(position), mapToGlobal(position));
            });
}
