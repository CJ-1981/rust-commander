#include "CommandPalette.h"

#include <QAction>
#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QHideEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPalette>
#include <QVBoxLayout>

namespace {
constexpr int kPaletteWidth = 460;
constexpr int kPaletteMaxHeight = 360;
constexpr int kMaxRecent = 10;
} // namespace

// @MX:NOTE: [SPEC-PALETTE-001] Qt::Popup frame; never calls exec() so tests can drive it offscreen.
CommandPalette::CommandPalette(QWidget *parent)
    : QFrame(parent, Qt::Popup) {
    setObjectName(QStringLiteral("commandPalette"));
    setFrameShape(QFrame::StyledPanel);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->setSpacing(6);

    m_field = new QLineEdit(this);
    m_field->setPlaceholderText(tr("Type a command…"));
    m_field->setClearButtonEnabled(true);
    m_field->installEventFilter(this);
    layout->addWidget(m_field);

    m_list = new QListWidget(this);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setUniformItemSizes(true);
    m_list->installEventFilter(this);
    layout->addWidget(m_list, 1);

    connect(m_field, &QLineEdit::textChanged, this, &CommandPalette::rebuildList);
    connect(m_list, &QListWidget::itemActivated, this, [this](QListWidgetItem *) {
        triggerCurrent();
    });
}

void CommandPalette::setCommands(QVector<Command> commands) {
    m_all = std::move(commands);
}

void CommandPalette::setRecent(QStringList recent) {
    m_recent = std::move(recent);
    if (m_recent.size() > kMaxRecent)
        m_recent.resize(kMaxRecent);
}

void CommandPalette::open(QWidget *over) {
    m_closing = false;
    m_field->clear();
    rebuildList(QString());

    const int width = qMin(kPaletteWidth, over ? qMax(240, over->width() - 32) : kPaletteWidth);
    const int height = qMin(kPaletteMaxHeight, over ? qMax(200, over->height() * 2 / 3) : kPaletteMaxHeight);
    resize(width, height);

    if (over) {
        const QPoint topLeft = over->mapToGlobal(QPoint(0, 0));
        const int x = topLeft.x() + (over->width() - width) / 2;
        const int y = topLeft.y() + over->height() / 6;
        move(x, y);
    }

    show();
    m_field->setFocus();
    m_field->selectAll();
}

void CommandPalette::close() {
    if (m_closing)
        return;
    m_closing = true;
    QFrame::close();
    emit finished();
}

void CommandPalette::hideEvent(QHideEvent *event) {
    QFrame::hideEvent(event);
    if (!m_closing) {
        m_closing = true;
        emit finished();
    }
}

QVector<CommandPalette::Command> CommandPalette::orderAndFilter(const QVector<Command> &all,
                                                                const QStringList &recent,
                                                                const QString &typed) {
    const QStringList words = typed.split(QLatin1Char(' '), Qt::SkipEmptyParts);

    QVector<Command> matched;
    matched.reserve(all.size());
    for (const Command &cmd : all) {
        bool ok = true;
        for (const QString &word : words) {
            if (!cmd.text.contains(word, Qt::CaseInsensitive)) {
                ok = false;
                break;
            }
        }
        if (ok)
            matched.append(cmd);
    }

    if (recent.isEmpty())
        return matched;

    QVector<Command> result;
    result.reserve(matched.size());
    QVector<bool> taken(matched.size(), false);

    // Place the first matching occurrence of each recent command first, in recent order.
    for (const QString &r : recent) {
        for (int i = 0; i < matched.size(); ++i) {
            if (!taken[i] && matched[i].text == r) {
                taken[i] = true;
                result.append(matched[i]);
                break;
            }
        }
    }

    for (int i = 0; i < matched.size(); ++i) {
        if (!taken[i])
            result.append(matched[i]);
    }
    return result;
}

void CommandPalette::rebuildList(const QString &typed) {
    m_list->clear();
    m_shown = orderAndFilter(m_all, m_recent, typed);

    for (const Command &cmd : m_shown) {
        auto *item = new QListWidgetItem(m_list);
        const bool enabled = cmd.action && cmd.action->isEnabled();
        if (!enabled)
            item->setFlags(item->flags() & ~Qt::ItemIsEnabled);

        // Store text and keys in UserRole so QListWidget does not double-paint behind the row widget.
        item->setData(Qt::UserRole, cmd.text);
        item->setData(Qt::UserRole + 1, cmd.keys);

        auto *row = new QWidget(m_list);
        auto *hl = new QHBoxLayout(row);
        hl->setContentsMargins(6, 3, 6, 3);
        hl->setSpacing(12);

        auto *nameLabel = new QLabel(cmd.text, row);
        nameLabel->setEnabled(enabled);
        hl->addWidget(nameLabel, 1);

        if (!cmd.keys.isEmpty()) {
            auto *keyLabel = new QLabel(cmd.keys, row);
            keyLabel->setEnabled(enabled);
            keyLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            QPalette pal = keyLabel->palette();
            pal.setColor(QPalette::WindowText, pal.color(QPalette::PlaceholderText));
            keyLabel->setPalette(pal);
            hl->addWidget(keyLabel);
        }

        item->setSizeHint(row->sizeHint());
        m_list->setItemWidget(item, row);
    }

    if (m_list->count() > 0)
        m_list->setCurrentRow(0);
}

void CommandPalette::moveSelection(int delta) {
    const int count = m_list->count();
    if (count == 0)
        return;
    int row = m_list->currentRow();
    if (row < 0)
        row = 0;
    else
        row = qBound(0, row + delta, count - 1);
    m_list->setCurrentRow(row);
}

void CommandPalette::triggerCurrent() {
    const int row = m_list->currentRow();
    if (row < 0 || row >= m_shown.size())
        return;

    QAction *action = m_shown[row].action;
    // @MX:WARN: [SPEC-PALETTE-001]
    // @MX:REASON: Only isEnabled() at the moment of Return decides; the row's grey state is a look,
    // and triggering a disabled action is silently nothing, so this guard enforces REQ-PALETTE-006.
    if (!action || !action->isEnabled())
        return;

    const QString text = m_shown[row].text;
    m_recent.removeAll(text);
    m_recent.prepend(text);
    if (m_recent.size() > kMaxRecent)
        m_recent.resize(kMaxRecent);

    close();
    action->trigger();
}

bool CommandPalette::eventFilter(QObject *watched, QEvent *event) {
    if ((watched == m_field || watched == m_list) && event->type() == QEvent::KeyPress) {
        auto *ke = static_cast<QKeyEvent *>(event);
        switch (ke->key()) {
        case Qt::Key_Up:
            moveSelection(-1);
            return true;
        case Qt::Key_Down:
            moveSelection(1);
            return true;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            triggerCurrent();
            return true;
        case Qt::Key_Escape:
            close();
            return true;
        default:
            break;
        }
    }
    return QFrame::eventFilter(watched, event);
}
