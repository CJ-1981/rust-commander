#include "FlatModel.h"

#include <QDir>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QMutexLocker>
#include <QtConcurrent>

namespace {
constexpr int kBatchEveryMs = 100;
}  // namespace

FlatModel::FlatModel(QObject *parent)
    : FileModel(parent)
{
    m_walkPool.setMaxThreadCount(1);
    m_take.setInterval(kBatchEveryMs);
    connect(&m_take, &QTimer::timeout, this, &FlatModel::takePending);

    m_watcher = new QFutureWatcher<FileSearch::Summary>(this);
    connect(m_watcher, &QFutureWatcher<FileSearch::Summary>::finished,
            this, &FlatModel::onWalkFinished);
}

FlatModel::~FlatModel()
{
    stop();
    if (m_watcher && m_watcher->isRunning()) {
        m_watcher->waitForFinished();
    }
    m_walkPool.waitForDone();
}

void FlatModel::setMinSize(qint64 bytes)
{
    m_minSize = bytes;
}

void FlatModel::stop()
{
    m_take.stop();
    if (m_walkCancel) {
        m_walkCancel->store(true, std::memory_order_relaxed);
    }
}

QVariant FlatModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_entries.size()) {
        return {};
    }
    if (index.column() == LocationColumn) {
        const FileEntry &e = m_entries.at(index.row());
        if (role == Qt::DisplayRole || role == SortRole) {
            return e.location;
        }
        if (role == Qt::ToolTipRole) {
            return QFileInfo(e.path).absolutePath();
        }
        return {};
    }
    return FileModel::data(index, role);
}

QVariant FlatModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation == Qt::Horizontal && role == Qt::DisplayRole && section == LocationColumn) {
        return tr("In folder");
    }
    return FileModel::headerData(section, orientation, role);
}

void FlatModel::load(const QString &path)
{
    stop();
    ++m_walkGen;
    const quint64 gen = m_walkGen;

    const QString root = QFileInfo(path).absoluteFilePath();
    m_path = root;
    m_listedPath = root;
    m_error.clear();
    m_capped = false;
    m_summary.reset();
    m_firstBatch = true;
    m_loading = true;
    emit listingStarted(m_path);

    auto shared = std::make_shared<Shared>();
    auto cancel = std::make_shared<std::atomic<bool>>(false);
    m_shared = shared;
    m_walkCancel = cancel;

    FileSearch::Query query;
    query.folders = m_roots.isEmpty() ? QStringList{root} : m_roots;
    query.what = FileSearch::Query::What::Files;
    query.includeHidden = true;
    query.recursive = true;
    query.skipBundles = true;
    query.maxResults = kMaxResults;
    query.minSize = m_minSize;

    const QDir rootDir(root);
    auto future = QtConcurrent::run(&m_walkPool, [query, shared, cancel, rootDir]() {
        QMimeDatabase mimeDb;
        FileSearch::Callback cb = [&shared, &mimeDb, &rootDir](const FileSearch::Match *m,
                                                                 const FileSearch::Progress &) {
            if (!m) {
                return;
            }
            FileEntry entry;
            entry.name = m->name;
            entry.path = m->path;
            entry.size = m->size;
            entry.modified = m->modified;
            entry.isDir = false;
            entry.isSymLink = false;
            entry.isHidden = m->hidden;
            const QFileInfo fi(m->path);
            entry.suffix = fi.suffix().toLower();
            entry.type = mimeDb.mimeTypeForFile(m->path, QMimeDatabase::MatchExtension).comment();
            QString rel = rootDir.relativeFilePath(m->folder);
            if (rel == QLatin1String(".")) {
                rel.clear();
            }
            entry.location = rel;

            QMutexLocker lock(&shared->mutex);
            shared->pending.append(std::move(entry));
        };
        return FileSearch::search(query, cb, *cancel);
    });

    m_take.start();
    m_watcher->setFuture(future);
    Q_UNUSED(gen);
}

void FlatModel::takePending()
{
    if (!m_shared) {
        return;
    }
    QList<FileEntry> batch;
    {
        QMutexLocker lock(&m_shared->mutex);
        if (m_shared->pending.isEmpty()) {
            return;
        }
        batch.swap(m_shared->pending);
    }

    if (m_firstBatch) {
        m_firstBatch = false;
        beginResetModel();
        m_entries = std::move(batch);
        endResetModel();
        return;
    }

    const int first = m_entries.size();
    const int last = first + batch.size() - 1;
    beginInsertRows(QModelIndex(), first, last);
    m_entries.append(std::move(batch));
    endInsertRows();
}

void FlatModel::onWalkFinished()
{
    m_take.stop();
    takePending();

    if (m_firstBatch) {
        m_firstBatch = false;
        if (!m_entries.isEmpty()) {
            beginResetModel();
            m_entries.clear();
            endResetModel();
        }
    }

    m_loading = false;
    m_summary = m_watcher->result();
    m_capped = m_summary->capped;
    if (!m_summary->error.isEmpty()) {
        m_error = m_summary->error;
        emit listingFailed(m_path, m_error);
    } else {
        emit listingFinished(m_path);
    }
}

void FlatModel::setRoots(const QStringList &roots)
{
    m_roots = roots;
}

void FlatModel::beginExternalListing()
{
    stop();
    m_roots.clear();
    m_capped = false;
    m_summary.reset();
    m_loading = true;
    m_error.clear();
    if (!m_entries.isEmpty()) {
        beginResetModel();
        m_entries.clear();
        endResetModel();
    }
}

void FlatModel::appendExternalEntries(const QList<FileEntry> &entries)
{
    if (entries.isEmpty()) {
        return;
    }
    const int first = m_entries.size();
    const int last = first + entries.size() - 1;
    beginInsertRows(QModelIndex(), first, last);
    m_entries.append(entries);
    endInsertRows();
}

void FlatModel::finishExternalListing(bool capped, bool stopped)
{
    m_loading = false;
    m_capped = capped;
    FileSearch::Summary s;
    s.capped = capped;
    s.stopped = stopped;
    m_summary = s;
    emit listingFinished(m_path);
}
