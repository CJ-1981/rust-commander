#include "TabBar.h"

#include "FileView.h"

#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QStyle>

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
    // Files may be dropped on a tab; where they go is the pane's decision.
    setAcceptDrops(true);
    // A drag held over a tab long enough switches to it. A timer, because a
    // drag held perfectly still sends no move event to count the wait with.
    m_hover.setSingleShot(true);
    connect(&m_hover, &QTimer::timeout, this, [this] {
        if (m_hovered >= 0) {
            emit hoverSwitch(m_hovered);
        }
    });
}

void TabBar::setHoverSwitchInterval(std::chrono::milliseconds ms)
{
    m_hoverInterval = ms;
}

// Files dropped on a tab (SPEC-TABS-001): a drag carrying urls is taken over
// any of the tabs and marks the one it is on; a drag without urls is refused,
// and a drop of one is left to the pane.

void TabBar::dragEnterEvent(QDragEnterEvent *event)
{
    dragMoveEvent(event);
}

void TabBar::dragMoveEvent(QDragMoveEvent *event)
{
    if (!event->mimeData()->hasUrls()) {
        event->ignore();
        return;
    }
    event->acceptProposedAction();
    hoverOver(tabAt(event->position().toPoint()));
}

void TabBar::dragLeaveEvent(QDragLeaveEvent *event)
{
    QTabBar::dragLeaveEvent(event);
    hoverOver(-1);
}

void TabBar::dropEvent(QDropEvent *event)
{
    if (!event->mimeData()->hasUrls()) {
        event->ignore();
        return;
    }
    bool ask = false;
    const Qt::DropAction action = FileView::dropAction(*event->mimeData(), event->modifiers(), &ask);
    // The action is set on the event for the dragging application's sake;
    // what happens to the files is the pane's decision.
    if (action & event->possibleActions()) {
        event->setDropAction(action);
    }
    event->accept();
    hoverOver(-1);
    emit filesDropped(tabAt(event->position().toPoint()), event->mimeData(), event->modifiers());
}

void TabBar::hoverOver(int index)
{
    if (index == m_hovered) {
        return;
    }
    m_hovered = index;
    markDropping(index >= 0);
    if (index >= 0) {
        m_hover.start(int(m_hoverInterval.count()));
    } else {
        m_hover.stop();
    }
}

void TabBar::markDropping(bool dropping)
{
    if (property("dropping").toBool() == dropping) {
        return;
    }
    setProperty("dropping", dropping);
    style()->unpolish(this);
    style()->polish(this);
    update();
}
