#include "CustomizeDialog.h"

#include <QDialogButtonBox>
#include <QHash>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSet>
#include <QVBoxLayout>

namespace {
QString cleanLabel(const QString &text)
{
    QString out = text;
    out.remove(QLatin1Char('&'));
    return out;
}
}  // namespace

CustomizeDialog::CustomizeDialog(QWidget *parent)
    : QDialog(parent)
{
    setModal(true);
    resize(560, 380);

    auto *root = new QVBoxLayout(this);

    auto *columns = new QHBoxLayout;

    // Shown column
    auto *shownCol = new QVBoxLayout;
    shownCol->addWidget(new QLabel(tr("Shown")));
    m_shown = new QListWidget;
    m_shown->setObjectName(QStringLiteral("shownList"));
    shownCol->addWidget(m_shown);
    columns->addLayout(shownCol, 1);

    // Middle buttons
    auto *midCol = new QVBoxLayout;
    midCol->addStretch();
    m_takeOut = new QPushButton(tr("Take out"));
    m_putBack = new QPushButton(tr("Put back"));
    m_up = new QPushButton(tr("Up"));
    m_down = new QPushButton(tr("Down"));
    midCol->addWidget(m_takeOut);
    midCol->addWidget(m_putBack);
    midCol->addSpacing(12);
    midCol->addWidget(m_up);
    midCol->addWidget(m_down);
    midCol->addStretch();
    columns->addLayout(midCol);

    // Hidden column
    auto *hiddenCol = new QVBoxLayout;
    hiddenCol->addWidget(new QLabel(tr("Hidden")));
    m_hidden = new QListWidget;
    m_hidden->setObjectName(QStringLiteral("hiddenList"));
    hiddenCol->addWidget(m_hidden);
    columns->addLayout(hiddenCol, 1);

    root->addLayout(columns, 1);

    // Bottom buttons
    auto *bottom = new QHBoxLayout;
    m_restore = new QPushButton(tr("Restore defaults"));
    bottom->addWidget(m_restore);
    bottom->addStretch();

    auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    bottom->addWidget(box);
    root->addLayout(bottom);

    connect(m_takeOut, &QPushButton::clicked, this, &CustomizeDialog::moveSelectedOut);
    connect(m_putBack, &QPushButton::clicked, this, &CustomizeDialog::moveSelectedBack);
    connect(m_up, &QPushButton::clicked, this, &CustomizeDialog::moveSelectedUp);
    connect(m_down, &QPushButton::clicked, this, &CustomizeDialog::moveSelectedDown);
    connect(m_restore, &QPushButton::clicked, this, [this]() {
        emit restoreDefaultsRequested();
        accept();
    });
    connect(box, &QDialogButtonBox::accepted, this, [this]() {
        QStringList ids;
        ids.reserve(m_shown->count());
        for (int i = 0; i < m_shown->count(); ++i) {
            ids.append(m_shown->item(i)->data(Qt::UserRole).toString());
        }
        emit applied(ids);
        accept();
    });
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);

    connect(m_shown, &QListWidget::currentRowChanged, this, &CustomizeDialog::updateButtons);
    connect(m_hidden, &QListWidget::currentRowChanged, this, &CustomizeDialog::updateButtons);
    updateButtons();
}

void CustomizeDialog::setEntries(const QList<Entry> &defaults,
                                 const QStringList &shownIds,
                                 const QString &title)
{
    setWindowTitle(title);
    m_shown->clear();
    m_hidden->clear();

    QHash<QString, Entry> byId;
    byId.reserve(defaults.size());
    for (const Entry &entry : defaults) {
        byId.insert(entry.id, entry);
    }

    QSet<QString> shownSet;
    for (const QString &id : shownIds) {
        const auto it = byId.constFind(id);
        if (it != byId.constEnd() && !shownSet.contains(id)) {
            populateItem(m_shown, it.value());
            shownSet.insert(id);
        }
    }

    for (const Entry &entry : defaults) {
        if (!shownSet.contains(entry.id)) {
            populateItem(m_hidden, entry);
        }
    }

    if (m_shown->count() > 0) {
        m_shown->setCurrentRow(0);
    }
    if (m_hidden->count() > 0) {
        m_hidden->setCurrentRow(0);
    }
    updateButtons();
}

void CustomizeDialog::populateItem(QListWidget *list, const Entry &entry)
{
    const QString text = entry.isSeparator ? tr("Separator") : cleanLabel(entry.label);
    auto *item = new QListWidgetItem(entry.icon, text);
    item->setData(Qt::UserRole, entry.id);
    list->addItem(item);
}

void CustomizeDialog::moveSelectedOut()
{
    const int row = m_shown->currentRow();
    if (row < 0) {
        return;
    }
    QListWidgetItem *item = m_shown->takeItem(row);
    m_hidden->addItem(item);
    m_hidden->setCurrentItem(item);
    updateButtons();
}

void CustomizeDialog::moveSelectedBack()
{
    const int row = m_hidden->currentRow();
    if (row < 0) {
        return;
    }
    QListWidgetItem *item = m_hidden->takeItem(row);
    m_shown->addItem(item);
    m_shown->setCurrentItem(item);
    updateButtons();
}

void CustomizeDialog::moveSelectedUp()
{
    const int row = m_shown->currentRow();
    if (row <= 0) {
        return;
    }
    QListWidgetItem *item = m_shown->takeItem(row);
    m_shown->insertItem(row - 1, item);
    m_shown->setCurrentRow(row - 1);
    updateButtons();
}

void CustomizeDialog::moveSelectedDown()
{
    const int row = m_shown->currentRow();
    if (row < 0 || row >= m_shown->count() - 1) {
        return;
    }
    QListWidgetItem *item = m_shown->takeItem(row);
    m_shown->insertItem(row + 1, item);
    m_shown->setCurrentRow(row + 1);
    updateButtons();
}

void CustomizeDialog::updateButtons()
{
    const int shownRow = m_shown->currentRow();
    const int hiddenRow = m_hidden->currentRow();
    m_takeOut->setEnabled(shownRow >= 0);
    m_putBack->setEnabled(hiddenRow >= 0);
    m_up->setEnabled(shownRow > 0);
    m_down->setEnabled(shownRow >= 0 && shownRow < m_shown->count() - 1);
}
