#include "TabBar.h"

#include "FileView.h"
#include "app/Theme.h"

#include <QApplication>
#include <QCoreApplication>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDragMoveEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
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

// A tab dragged out to the other pane (SPEC-TABS-001): the press remembers
// which tab it was on, and once the pointer leaves the bar with the button
// still held, the drag is taken over from the bar's own move.

void TabBar::mousePressEvent(QMouseEvent *event)
{
    m_pressed = tabAt(event->position().toPoint());
    m_pressPos = event->position().toPoint();
    // The tab is named by its close or pin button at the press: the bar's own
    // move shifts tabs while the pointer is still inside, and tabAt answers
    // -1 once the pointer is outside.
    m_pressButton = m_pressed >= 0 ? tabButton(m_pressed, QTabBar::RightSide) : nullptr;
    QTabBar::mousePressEvent(event);
}

// @MX:WARN: [SPEC-TABS-001] after the drag-out this bar is sent the QMouseEvent release the base
// class still waits for; without it the base is left in its pressed-and-moving state — the tab
// stays half-moved, and the next click lands on the wrong tab or moves it instead
// @MX:REASON: the takeover from mouseMoveEvent ends the base's own move by hand, because
// QDrag::exec has consumed the gesture and no release of its own will come
void TabBar::mouseMoveEvent(QMouseEvent *event)
{
    const QPoint position = event->position().toPoint();
    const int slack = QApplication::startDragDistance();
    const QRect edge = rect().marginsAdded(QMargins(slack, slack, slack, slack));
    if (m_pressed >= 0 && (event->buttons() & Qt::LeftButton) && !edge.contains(position)) {
        // The bar's own move may have shifted the tab while the pointer was
        // still inside; its close or pin button names it wherever it stands
        // now.
        int index = m_pressed;
        for (int i = 0; i < count(); ++i) {
            if (tabButton(i, QTabBar::RightSide) == m_pressButton) {
                index = i;
                break;
            }
        }
        auto *mime = new QMimeData;
        mime->setData(QString::fromLatin1(tabDragFormat),
                      QByteArray::number(quintptr(m_pressButton)));
        performTabDrag(index, event->modifiers(), mime);
        QMouseEvent release(QEvent::MouseButtonRelease, event->position(), event->globalPosition(),
                            Qt::LeftButton, Qt::NoButton, event->modifiers());
        QCoreApplication::sendEvent(this, &release);
        m_pressed = -1;
        m_pressButton = nullptr;
        return;
    }
    QTabBar::mouseMoveEvent(event);
}

void TabBar::performTabDrag(int index, Qt::KeyboardModifiers mods, QMimeData *mime)
{
    Q_UNUSED(index)
    QDrag drag(this);
    drag.setMimeData(mime);
    // Moving is proposed; Ctrl proposes a copy. Whether the tab moves or is
    // copied is decided where it is dropped.
    drag.exec(Qt::CopyAction | Qt::MoveAction,
              mods & Qt::ControlModifier ? Qt::CopyAction : Qt::MoveAction);
}

void TabBar::hoverOver(int index)
{
    if (index == m_hovered) {
        return;
    }
    m_hovered = index;
    markDropping(index >= 0);
    update();  // the highlight follows the tab, also from one tab to the next
    if (index >= 0) {
        m_hover.start(int(m_hoverInterval.count()));
    } else {
        m_hover.stop();
    }
}

// The tab a file drag sits on is washed with the theme's hover colour, in the
// tab's own shape: the sheet rounds a tab's top corners by 6 px
// (Theme.cpp, `QTabBar::tab`), so the wash does too. It is painted under the
// bar's own tabs and shows because the sheet leaves an unselected tab
// transparent. @MX:REASON: a
// `QTabBar::tab[dropping="true"]` rule reads the bar's properties, not a
// tab's, and matched nothing — no tab was highlighted.
// @MX:NOTE: [SPEC-TABS-001] the base paints afterwards, so a selected tab's own
// background covers the wash: it shows no second highlight
void TabBar::paintEvent(QPaintEvent *event)
{
    if (m_hovered >= 0) {
        const QRectF tab = tabRect(m_hovered);
        QPainterPath shape;
        const qreal radius = 6;
        shape.moveTo(tab.left(), tab.bottom());
        shape.lineTo(tab.left(), tab.top() + radius);
        shape.arcTo(QRectF(tab.left(), tab.top(), 2 * radius, 2 * radius), 180, -90);
        shape.lineTo(tab.right() - radius, tab.top());
        shape.arcTo(QRectF(tab.right() - 2 * radius, tab.top(), 2 * radius, 2 * radius), 90, -90);
        shape.lineTo(tab.right(), tab.bottom());
        shape.closeSubpath();
        QPainter painter(this);
        painter.fillPath(shape, Theme::hover());
    }
    QTabBar::paintEvent(event);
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
