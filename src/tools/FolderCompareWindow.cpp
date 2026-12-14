#include "FolderCompareWindow.h"

#include "app/Dialogs.h"

#include <QAbstractTableModel>
#include <QCheckBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMetaObject>
#include <QProgressBar>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>
#include <QtConcurrentRun>

class FolderCompareWindow::Model final : public QAbstractTableModel
{
public:
    enum Column {
        Name = 0,
        Verdict,
        LeftSize,
        LeftModified,
        RightSize,
        RightModified,
        ColumnCount,
    };

    explicit Model(QObject *parent = nullptr)
        : QAbstractTableModel(parent)
    {
    }

    void setEntries(QVector<FolderCompare::Entry> entries)
    {
        beginResetModel();
        m_entries = std::move(entries);
        endResetModel();
    }

    int rowCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
    }

    int columnCount(const QModelIndex &parent = QModelIndex()) const override
    {
        return parent.isValid() ? 0 : ColumnCount;
    }

    QVariant headerData(int section, Qt::Orientation orientation, int role) const override
    {
        if (orientation != Qt::Horizontal || role != Qt::DisplayRole) {
            return {};
        }
        switch (section) {
        case Name:
            return tr("Name");
        case Verdict:
            return tr("Verdict");
        case LeftSize:
            return tr("Left size");
        case LeftModified:
            return tr("Left modified");
        case RightSize:
            return tr("Right size");
        case RightModified:
            return tr("Right modified");
        default:
            return {};
        }
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size()) {
            return {};
        }
        const FolderCompare::Entry &e = m_entries[index.row()];
        if (role == Qt::TextAlignmentRole) {
            if (index.column() == LeftSize || index.column() == RightSize) {
                return int(Qt::AlignRight | Qt::AlignVCenter);
            }
            return int(Qt::AlignLeft | Qt::AlignVCenter);
        }
        if (role != Qt::DisplayRole) {
            return {};
        }
        const QLocale locale;
        switch (index.column()) {
        case Name:
            return e.name;
        case Verdict:
            return FolderCompare::verdictText(e.verdict);
        case LeftSize:
            if (!e.hasLeft || e.isFolder) {
                return {};
            }
            return locale.toString(e.leftSize);
        case LeftModified:
            if (!e.hasLeft) {
                return {};
            }
            return locale.toString(e.leftModified, QLocale::ShortFormat);
        case RightSize:
            if (!e.hasRight || e.isFolder) {
                return {};
            }
            return locale.toString(e.rightSize);
        case RightModified:
            if (!e.hasRight) {
                return {};
            }
            return locale.toString(e.rightModified, QLocale::ShortFormat);
        default:
            return {};
        }
    }

private:
    QVector<FolderCompare::Entry> m_entries;
};

FolderCompareWindow::FolderCompareWindow(const QString &leftFolder, const QString &rightFolder,
                                         Dialogs &dialogs, QWidget *parent)
    : QDialog(parent)
    , m_dialogs(dialogs)
    , m_model(new Model(this))
{
    setWindowTitle(tr("Compare folders"));
    resize(820, 520);

    auto *root = new QVBoxLayout(this);

    auto *grid = new QGridLayout;
    m_leftField = new QLineEdit(leftFolder, this);
    auto *browseLeftBtn = new QPushButton(tr("Browse..."), this);
    m_rightField = new QLineEdit(rightFolder, this);
    auto *browseRightBtn = new QPushButton(tr("Browse..."), this);

    grid->addWidget(new QLabel(tr("Left:"), this), 0, 0);
    grid->addWidget(m_leftField, 0, 1);
    grid->addWidget(browseLeftBtn, 0, 2);
    grid->addWidget(new QLabel(tr("Right:"), this), 1, 0);
    grid->addWidget(m_rightField, 1, 1);
    grid->addWidget(browseRightBtn, 1, 2);
    root->addLayout(grid);

    m_contentCheck = new QCheckBox(tr("Compare by content"), this);
    root->addWidget(m_contentCheck);

    auto *btnRow = new QHBoxLayout;
    m_compareBtn = new QPushButton(tr("Compare"), this);
    m_compareBtn->setDefault(true);
    m_stopBtn = new QPushButton(tr("Stop"), this);
    m_markBtn = new QPushButton(tr("Mark in panes"), this);
    btnRow->addWidget(m_compareBtn);
    btnRow->addWidget(m_stopBtn);
    btnRow->addWidget(m_markBtn);
    btnRow->addStretch();
    root->addLayout(btnRow);

    m_progress = new QProgressBar(this);
    m_progress->setVisible(false);
    root->addWidget(m_progress);

    m_table = new QTableView(this);
    m_table->setModel(m_model);
    m_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_table->setSelectionMode(QAbstractItemView::SingleSelection);
    m_table->verticalHeader()->setVisible(false);
    m_table->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(m_table, 1);

    m_status = new QLabel(this);
    m_status->setObjectName(QStringLiteral("folderCompareStatus"));
    root->addWidget(m_status);

    connect(browseLeftBtn, &QPushButton::clicked, this, &FolderCompareWindow::browseLeft);
    connect(browseRightBtn, &QPushButton::clicked, this, &FolderCompareWindow::browseRight);
    connect(m_compareBtn, &QPushButton::clicked, this, &FolderCompareWindow::startCompare);
    connect(m_stopBtn, &QPushButton::clicked, this, &FolderCompareWindow::stopCompare);
    connect(m_markBtn, &QPushButton::clicked, this, &FolderCompareWindow::markInPanes);

    updateButtons();
}

// @MX:NOTE: [SPEC-DIRCMP-001]
// @MX:REASON: the window must not die under a reporting worker; the queued reports drop themselves once the receiver is gone, but the worker needs the wait.
FolderCompareWindow::~FolderCompareWindow()
{
    if (m_stopFlag) {
        m_stopFlag->store(true, std::memory_order_relaxed);
    }
    if (m_watcher) {
        m_watcher->waitForFinished();
    }
}

FolderCompareWindow *FolderCompareWindow::open(const QString &leftFolder,
                                               const QString &rightFolder, Dialogs &dialogs,
                                               QWidget *parent)
{
    auto *w = new FolderCompareWindow(leftFolder, rightFolder, dialogs, parent);
    w->setAttribute(Qt::WA_DeleteOnClose);
    w->show();
    w->raise();
    w->activateWindow();
    return w;
}

void FolderCompareWindow::browseLeft()
{
    const QString picked =
        QFileDialog::getExistingDirectory(this, tr("Left folder"), m_leftField->text());
    if (!picked.isEmpty()) {
        m_leftField->setText(picked);
    }
}

void FolderCompareWindow::browseRight()
{
    const QString picked =
        QFileDialog::getExistingDirectory(this, tr("Right folder"), m_rightField->text());
    if (!picked.isEmpty()) {
        m_rightField->setText(picked);
    }
}

void FolderCompareWindow::startCompare()
{
    if (m_comparing) {
        return;
    }

    m_comparing = true;
    m_hasResult = false;
    m_stopFlag = std::make_shared<std::atomic<bool>>(false);
    updateButtons();

    m_progress->setRange(0, 0);
    m_progress->setVisible(true);
    m_status->setText(tr("Comparing..."));

    FolderCompare::Options opts;
    opts.leftFolder = m_leftField->text();
    opts.rightFolder = m_rightField->text();
    opts.compareContent = m_contentCheck->isChecked();

    auto stopFlag = m_stopFlag;
    auto *watcher = new QFutureWatcher<FolderCompare::Result>(this);
    m_watcher = watcher;

    connect(watcher, &QFutureWatcher<FolderCompare::Result>::finished, this, [this, watcher]() {
        const FolderCompare::Result result = watcher->result();
        if (m_watcher == watcher) {
            m_watcher = nullptr;
        }
        watcher->deleteLater();
        finishCompare(result);
    });

    const FolderCompare::Report report = [this](const FolderCompare::Progress &p) {
        QMetaObject::invokeMethod(
            this, [this, p]() { showProgress(p); }, Qt::QueuedConnection);
    };

    watcher->setFuture(QtConcurrent::run([opts, stopFlag, report]() {
        return FolderCompare::compare(opts, *stopFlag, report);
    }));
}

void FolderCompareWindow::stopCompare()
{
    if (m_stopFlag) {
        m_stopFlag->store(true, std::memory_order_relaxed);
    }
    m_stopBtn->setEnabled(false);
}

void FolderCompareWindow::showProgress(const FolderCompare::Progress &progress)
{
    if (!m_comparing) {
        return;
    }
    if (progress.comparingBytes && progress.bytesTotal > 0) {
        m_progress->setRange(0, 100);
        const int pct = static_cast<int>((progress.bytesRead * 100) / progress.bytesTotal);
        m_progress->setValue(pct);
    } else {
        m_progress->setRange(0, 0);
        m_status->setText(tr("Comparing... %1 entries").arg(progress.entriesScanned));
    }
}

void FolderCompareWindow::finishCompare(const FolderCompare::Result &result)
{
    m_comparing = false;
    m_hasResult = true;
    m_lastResult = result;
    m_progress->setVisible(false);

    m_model->setEntries(result.entries);
    m_status->setText(FolderCompare::summaryText(result));
    updateButtons();
    emit compareFinished();
}

void FolderCompareWindow::markInPanes()
{
    if (!m_hasResult) {
        return;
    }
    const QStringList leftPaths = FolderCompare::pathsToMark(m_lastResult, FolderCompare::Side::Left);
    const QStringList rightPaths = FolderCompare::pathsToMark(m_lastResult, FolderCompare::Side::Right);
    emit applyRequested(leftPaths, rightPaths);
    m_status->setText(tr("%1 marked in the panes").arg(leftPaths.size() + rightPaths.size()));
}

void FolderCompareWindow::updateButtons()
{
    m_compareBtn->setEnabled(!m_comparing);
    m_stopBtn->setEnabled(m_comparing);
    m_markBtn->setEnabled(!m_comparing && m_hasResult);
}
