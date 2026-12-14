#include "viewer/HexWindow.h"

#include "app/Dialogs.h"
#include "ops/Shell.h"
#include "viewer/HexModel.h"
#include "viewer/ViewerWindow.h"

#include <QAction>
#include <QClipboard>
#include <QFile>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

#include <algorithm>

HexWindow *HexWindow::open(const QString &path, Dialogs &dialogs, QWidget *parent)
{
    auto *w = new HexWindow(path, dialogs, parent);
    w->show();
    return w;
}

bool HexWindow::looksText(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return true;
    }
    const QByteArray sample = file.read(8192);
    return !sample.contains('\0');
}

HexWindow::HexWindow(const QString &path, Dialogs &dialogs, QWidget *parent)
    : QWidget(parent, Qt::Window)
    , m_path(path)
    , m_dialogs(dialogs)
    , m_parentWindow(parent)
{
    setAttribute(Qt::WA_DeleteOnClose);
    resize(760, 560);
    setWindowTitle(QStringLiteral("%1 — Hex viewer").arg(QFileInfo(m_path).fileName()));

    m_model = new HexModel(m_path, this);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(8, 8, 8, 8);
    root->setSpacing(6);

    // Header row: Text / Hex face switch + note + Open-with button.
    auto *header = new QHBoxLayout();
    header->setSpacing(6);

    m_textButton = new QPushButton(QStringLiteral("Text"), this);
    m_textButton->setObjectName(QStringLiteral("hexTextFace"));
    m_textButton->setCheckable(true);
    m_textButton->setChecked(false);
    connect(m_textButton, &QPushButton::clicked, this, &HexWindow::switchToText);

    m_hexButton = new QPushButton(QStringLiteral("Hex"), this);
    m_hexButton->setObjectName(QStringLiteral("hexHexFace"));
    m_hexButton->setCheckable(true);
    m_hexButton->setChecked(true);
    connect(m_hexButton, &QPushButton::clicked, this, [this]() {
        m_hexButton->setChecked(true);
    });

    m_noteLabel = new QLabel(this);

    m_openWithButton = new QPushButton(QStringLiteral("Open it with its application"), this);
    connect(m_openWithButton, &QPushButton::clicked, this, [this]() {
        Shell::open(m_path);
    });

    header->addWidget(m_textButton);
    header->addWidget(m_hexButton);
    header->addWidget(m_noteLabel, 1);
    header->addWidget(m_openWithButton);
    root->addLayout(header);

    // Fallback message (shown when the file cannot be opened or is too large).
    m_fallbackLabel = new QLabel(this);
    m_fallbackLabel->setWordWrap(true);
    root->addWidget(m_fallbackLabel);

    // Hex table.
    class HexTableView : public QTableView {
    public:
        using QTableView::QTableView;

    protected:
        void keyPressEvent(QKeyEvent *event) override
        {
            if (event->modifiers() == Qt::NoModifier && model() && model()->rowCount() > 0) {
                if (event->key() == Qt::Key_Home) {
                    setCurrentIndex(model()->index(0, 0));
                    scrollToTop();
                    return;
                }
                if (event->key() == Qt::Key_End) {
                    const int last = model()->rowCount() - 1;
                    setCurrentIndex(model()->index(last, 0));
                    scrollToBottom();
                    return;
                }
            }
            QTableView::keyPressEvent(event);
        }
    };
    m_table = new HexTableView(this);
    m_table->setModel(m_model);
    m_table->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::ExtendedSelection);
    m_table->horizontalHeader()->hide();
    m_table->verticalHeader()->hide();
    m_table->setAlternatingRowColors(true);
    m_table->setShowGrid(false);
    m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

    const QFontMetrics fm(m_table->font());
    m_table->setColumnWidth(0, fm.horizontalAdvance(QStringLiteral("00000000")) + 16);
    m_table->setColumnWidth(
        1, fm.horizontalAdvance(QStringLiteral("00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00")) + 24);
    m_table->horizontalHeader()->setStretchLastSection(true);

    root->addWidget(m_table, 1);

    if (!m_model->isOpen()) {
        if (m_model->isTooLarge()) {
            m_fallbackLabel->setText(
                QStringLiteral("This file is too large to show in the hex viewer (%1).")
                    .arg(QLocale().formattedDataSize(m_model->fileSize())));
        } else {
            m_fallbackLabel->setText(
                QStringLiteral("Could not read this file: %1").arg(m_model->errorString()));
        }
        m_fallbackLabel->show();
        m_table->hide();
    } else {
        m_fallbackLabel->hide();
        m_table->show();
        m_table->setFocus();
    }

    auto *copyAction = new QAction(this);
    copyAction->setShortcut(QKeySequence::Copy);
    copyAction->setShortcutContext(Qt::WidgetWithChildrenShortcut);
    m_table->addAction(copyAction);
    connect(copyAction, &QAction::triggered, this, &HexWindow::copySelection);
}

void HexWindow::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Escape) {
        close();
        return;
    }
    if (event->key() == Qt::Key_F3 && event->modifiers() == Qt::ShiftModifier) {
        switchToText();
        return;
    }
    QWidget::keyPressEvent(event);
}

void HexWindow::copySelection()
{
    if (!m_model || !m_model->isOpen() || !m_table->selectionModel()) {
        return;
    }

    QModelIndexList selected = m_table->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        return;
    }

    std::sort(selected.begin(), selected.end(), [](const QModelIndex &a, const QModelIndex &b) {
        return a.row() < b.row();
    });

    if (selected.size() > kMaxCopyRows) {
        selected.resize(kMaxCopyRows);
        m_noteLabel->setText(QStringLiteral("Copy limited to first %1 rows.").arg(kMaxCopyRows));
    }

    QStringList lines;
    lines.reserve(selected.size());
    for (const QModelIndex &idx : selected) {
        const int r = idx.row();
        lines.append(QStringLiteral("%1  %2  %3")
                         .arg(m_model->offsetText(r), m_model->hexText(r), m_model->charsText(r)));
    }
    QGuiApplication::clipboard()->setText(lines.join(QLatin1Char('\n')));
}

void HexWindow::switchToText()
{
    ViewerWindow::open(m_path, ViewerWindow::Mode::View, m_dialogs, m_parentWindow);
    close();
}
