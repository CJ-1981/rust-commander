#include "app/ClipboardHistoryWindow.h"

#include "app/Dialogs.h"
#include "ops/ClipboardHistory.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

namespace {

QString kindLabel(ClipboardItem::Kind kind)
{
    switch (kind) {
    case ClipboardItem::Kind::Files:
        return QStringLiteral("Files");
    case ClipboardItem::Kind::Picture:
        return QStringLiteral("Picture");
    case ClipboardItem::Kind::Text:
        return QStringLiteral("Text");
    }
    return {};
}

QString itemPreview(const ClipboardItem &item)
{
    switch (item.kind) {
    case ClipboardItem::Kind::Text: {
        const qsizetype nl = item.text.indexOf(QLatin1Char('\n'));
        QString firstLine = (nl >= 0) ? item.text.left(nl) : item.text;
        firstLine = firstLine.simplified();
        if (firstLine.size() > 120)
            firstLine = firstLine.left(117) + QStringLiteral("...");
        return firstLine;
    }
    case ClipboardItem::Kind::Files: {
        QStringList names;
        const int limit = qMin(3, static_cast<int>(item.paths.size()));
        for (int i = 0; i < limit; ++i) {
            names.append(QFileInfo(item.paths.at(i)).fileName());
        }
        QString summary = names.join(QStringLiteral(", "));
        if (item.paths.size() > 3) {
            summary += QStringLiteral(" ... %1 more").arg(item.paths.size() - 3);
        }
        return summary;
    }
    case ClipboardItem::Kind::Picture:
        return QStringLiteral("Picture %1x%2").arg(item.image.width()).arg(item.image.height());
    }
    return {};
}

} // namespace

ClipboardHistoryWindow::ClipboardHistoryWindow(ClipboardHistory *history, Dialogs &dialogs, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , m_history(history)
    , m_dialogs(dialogs)
{
    setWindowTitle(tr("Clipboard History"));
    resize(620, 440);

    auto *root = new QVBoxLayout(this);

    m_search = new QLineEdit(this);
    m_search->setPlaceholderText(tr("Search"));
    m_search->setClearButtonEnabled(true);
    root->addWidget(m_search);

    m_list = new QListWidget(this);
    root->addWidget(m_list, 1);

    auto *buttons = new QHBoxLayout();
    m_copyAgainBtn = new QPushButton(tr("Copy again"), this);
    m_pasteIntoPaneBtn = new QPushButton(tr("Copy into active pane"), this);
    m_saveAsFileBtn = new QPushButton(tr("Save as file..."), this);
    m_deleteBtn = new QPushButton(tr("Delete"), this);
    m_clearAllBtn = new QPushButton(tr("Clear all"), this);
    m_pauseBtn = new QPushButton(tr("Pause"), this);
    m_pauseBtn->setCheckable(true);
    m_onlyThisAppBtn = new QPushButton(tr("Only this app"), this);
    m_onlyThisAppBtn->setCheckable(true);

    buttons->addWidget(m_copyAgainBtn);
    buttons->addWidget(m_pasteIntoPaneBtn);
    buttons->addWidget(m_saveAsFileBtn);
    buttons->addWidget(m_deleteBtn);
    buttons->addWidget(m_clearAllBtn);
    buttons->addStretch();
    buttons->addWidget(m_pauseBtn);
    buttons->addWidget(m_onlyThisAppBtn);
    root->addLayout(buttons);

    m_status = new QLabel(this);
    root->addWidget(m_status);

    m_pauseBtn->setChecked(m_history->isPaused());
    m_onlyThisAppBtn->setChecked(m_history->onlyThisApp());

    connect(m_search, &QLineEdit::textChanged, this, &ClipboardHistoryWindow::rebuild);
    connect(m_history, &ClipboardHistory::changed, this, &ClipboardHistoryWindow::rebuild);
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int) { updateButtons(); });

    connect(m_copyAgainBtn, &QPushButton::clicked, this, &ClipboardHistoryWindow::copySelectedAgain);
    connect(m_pasteIntoPaneBtn, &QPushButton::clicked, this, &ClipboardHistoryWindow::pasteSelectedIntoPane);
    connect(m_saveAsFileBtn, &QPushButton::clicked, this, &ClipboardHistoryWindow::saveSelectedAsFile);
    connect(m_deleteBtn, &QPushButton::clicked, this, &ClipboardHistoryWindow::deleteSelected);
    connect(m_clearAllBtn, &QPushButton::clicked, this, &ClipboardHistoryWindow::clearAll);

    connect(m_pauseBtn, &QPushButton::toggled, m_history, &ClipboardHistory::setPaused);
    connect(m_onlyThisAppBtn, &QPushButton::toggled, m_history, &ClipboardHistory::setOnlyThisApp);

    rebuild();
}

void ClipboardHistoryWindow::setFolderSource(std::function<QString()> source)
{
    m_folderSource = std::move(source);
    updateButtons();
}

void ClipboardHistoryWindow::setPasteFiles(std::function<void(const QStringList &)> paste)
{
    m_pasteFiles = std::move(paste);
    updateButtons();
}

void ClipboardHistoryWindow::rebuild()
{
    const QString query = m_search->text();
    const auto &allItems = m_history->items();

    m_list->clear();
    const QLocale locale;
    int shown = 0;
    for (int i = 0; i < allItems.size(); ++i) {
        const ClipboardItem &item = allItems.at(i);
        if (!ClipboardHistory::matches(item, query))
            continue;
        auto *row = new QListWidgetItem(
            QStringLiteral("[%1] %2").arg(kindLabel(item.kind), itemPreview(item)), m_list);
        row->setData(Qt::UserRole, i);
        row->setToolTip(locale.toString(item.when, QLocale::ShortFormat));
        ++shown;
    }

    if (m_list->count() > 0) {
        m_list->setCurrentRow(0);
    }

    if (query.isEmpty()) {
        m_status->setText(tr("%1 items").arg(allItems.size()));
    } else {
        m_status->setText(tr("%1 of %2 items").arg(shown).arg(allItems.size()));
    }
    updateButtons();
}

int ClipboardHistoryWindow::selectedHistoryIndex() const
{
    const QListWidgetItem *cur = m_list->currentItem();
    if (!cur)
        return -1;
    return cur->data(Qt::UserRole).toInt();
}

void ClipboardHistoryWindow::updateButtons()
{
    const int idx = selectedHistoryIndex();
    const bool hasSelection = idx >= 0 && idx < m_history->count();
    m_copyAgainBtn->setEnabled(hasSelection);
    m_deleteBtn->setEnabled(hasSelection);
    m_clearAllBtn->setEnabled(m_history->count() > 0);

    bool canPasteFiles = false;
    bool canSaveAsFile = false;
    if (hasSelection) {
        const auto kind = m_history->items().at(idx).kind;
        canPasteFiles = (kind == ClipboardItem::Kind::Files) && static_cast<bool>(m_pasteFiles);
        canSaveAsFile = (kind == ClipboardItem::Kind::Text || kind == ClipboardItem::Kind::Picture)
                        && static_cast<bool>(m_folderSource);
    }
    m_pasteIntoPaneBtn->setEnabled(canPasteFiles);
    m_saveAsFileBtn->setEnabled(canSaveAsFile);
}

void ClipboardHistoryWindow::copySelectedAgain()
{
    const int idx = selectedHistoryIndex();
    if (idx < 0)
        return;
    m_history->copyItemAgain(idx);
}

void ClipboardHistoryWindow::pasteSelectedIntoPane()
{
    const int idx = selectedHistoryIndex();
    if (idx < 0 || idx >= m_history->count() || !m_pasteFiles)
        return;
    const ClipboardItem &item = m_history->items().at(idx);
    if (item.kind != ClipboardItem::Kind::Files)
        return;
    m_pasteFiles(item.paths);
}

void ClipboardHistoryWindow::saveSelectedAsFile()
{
    const int idx = selectedHistoryIndex();
    if (idx < 0 || idx >= m_history->count() || !m_folderSource)
        return;
    const ClipboardItem &item = m_history->items().at(idx);
    if (item.kind == ClipboardItem::Kind::Files)
        return;

    const QString folder = m_folderSource();
    if (folder.isEmpty())
        return;

    const bool isText = (item.kind == ClipboardItem::Kind::Text);
    const QString defaultName = isText ? QStringLiteral("Clipboard text.txt")
                                       : QStringLiteral("Clipboard image.png");
    const QString ext = isText ? QStringLiteral(".txt") : QStringLiteral(".png");

    const auto nameOpt = m_dialogs.askText(
        tr("Save as file"), tr("File name:"), defaultName);
    if (!nameOpt.has_value())
        return;

    QString name = nameOpt->trimmed();
    if (name.isEmpty())
        return;
    if (!name.endsWith(ext, Qt::CaseInsensitive))
        name += ext;

    const QString targetPath = QDir(folder).filePath(name);
    if (QFileInfo::exists(targetPath)) {
        const auto ans = m_dialogs.ask(
            tr("File exists"),
            tr("Replace \"%1\"?").arg(name));
        if (ans != Dialogs::Answer::Yes)
            return;
    }

    if (isText) {
        QFile f(targetPath);
        if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            m_dialogs.tell(tr("Save failed"), tr("Could not write \"%1\".").arg(targetPath));
            return;
        }
        f.write(item.text.toUtf8());
        f.close();
    } else {
        if (!item.image.save(targetPath, "PNG")) {
            m_dialogs.tell(tr("Save failed"), tr("Could not save \"%1\".").arg(targetPath));
            return;
        }
    }

    emit folderMayHaveChanged();
}

void ClipboardHistoryWindow::deleteSelected()
{
    const int idx = selectedHistoryIndex();
    if (idx < 0)
        return;
    m_history->removeAt(idx);
}

void ClipboardHistoryWindow::clearAll()
{
    m_history->clear();
}
