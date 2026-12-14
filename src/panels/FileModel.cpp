#include "FileModel.h"
#include "ops/Archives.h"
#include "ops/Sftp.h"

#include <QCollator>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QGuiApplication>
#include <QLocale>
#include <QMimeData>
#include <QMimeDatabase>
#include <QMimeType>
#include <QPainter>
#include <QPalette>
#include <QPixmap>
#include <QThreadPool>
#include <QUrl>
#include <QtConcurrent/QtConcurrentRun>

#include <algorithm>

namespace {

QString tr(const char *text)
{
    return QCoreApplication::translate("FileModel", text);
}

}  // namespace

// A cut item is on its way elsewhere: it is still there, only dimmed. The
// same figure as the icons of what can't be used.
constexpr qreal kCutOpacity = 0.4;

QString humanSize(qint64 bytes)
{
    return QLocale::system().formattedDataSize(bytes, 1, QLocale::DataSizeTraditionalFormat);
}

QString fileExtension(const QString &name)
{
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    // The dot must not start the name, and at least one character must
    // follow it.
    if (dot <= 0 || dot + 1 >= name.size()) {
        return {};
    }
    return name.mid(dot + 1);
}

QStringList fileColumnIds()
{
    static const QStringList ids = {
        QStringLiteral("name"),         QStringLiteral("size"),
        QStringLiteral("type"),         QStringLiteral("modified"),
        QStringLiteral("created"),      QStringLiteral("extension")};
    return ids;
}

int fileColumnFromId(const QString &id)
{
    return fileColumnIds().indexOf(id);
}

FileModel::FileModel(QObject *parent)
    : QAbstractTableModel(parent)
{
    m_pool.setMaxThreadCount(2);
    m_sizePool.setMaxThreadCount(1);
}

FileModel::~FileModel()
{
    // The thread pool is destroyed after this and waits for its workers.
    *m_cancel = true;
}

const FileEntry *FileModel::entry(int row) const
{
    return row >= 0 && row < m_entries.size() ? &m_entries.at(row) : nullptr;
}

int FileModel::rowOf(const QString &path) const
{
    for (int row = 0; row < m_entries.size(); ++row) {
        if (m_entries.at(row).path == path) {
            return row;
        }
    }
    return -1;
}

void FileModel::setPath(const QString &path)
{
    load(QDir::cleanPath(QFileInfo(path).absoluteFilePath()));
}

void FileModel::reload()
{
    // The listing is reread because the folder changed: what the sizes were
    // may no longer be so. A plain navigation keeps them.
    m_sizesStale = true;
    if (!m_path.isEmpty()) {
        load(m_path);
    }
}

void FileModel::load(const QString &path)
{
    m_path = path;
    m_error.clear();
    m_loading = true;
    const quint64 generation = ++m_generation;
    // What was listed before stays on screen until the new listing is there,
    // so that the list doesn't go blank for a moment on every refresh.

    auto *watcher = new QFutureWatcher<Listing>(this);
    connect(watcher, &QFutureWatcher<Listing>::finished, this,
            [this, watcher, generation] {
                watcher->deleteLater();
                // A newer request superseded this one: drop the stale result.
                if (generation != m_generation) {
                    return;
                }
                const Listing listing = watcher->result();
                m_loading = false;
                m_listedPath = m_path;
                m_error = listing.error;
                if (qEnvironmentVariableIsSet("RC_KEY_PROBE")) {
                    qWarning() << "PROBE listing arrived for" << m_path;
                }
                beginResetModel();
                m_entries = listing.entries;
                if (m_sizesStale) {
                    m_folderSizes.clear();
                    m_sizesStale = false;
                }
                m_sizeRequests.clear();
                endResetModel();
                if (m_error.isEmpty()) {
                    emit listingFinished(m_path);
                } else {
                    emit listingFailed(m_path, m_error);
                }
            });
    watcher->setFuture(QtConcurrent::run(&m_pool, [path, cancel = m_cancel]() -> FileModel::Listing {
        FileModel::Listing result;
        result.path = path;

        if (Archives::ArchivePath::isArchivePath(path)) {
            const auto ap = Archives::ArchivePath::parse(path);
            QList<Archives::ArchiveEntry> archEntries;
            QString err;
            if (!Archives::listEntries(ap.archiveFile, ap.innerPath, &archEntries, &err)) {
                result.error = err;
                return result;
            }
            QMimeDatabase mimeDb;
            for (const auto &ae : archEntries) {
                if (cancel && cancel->load(std::memory_order_relaxed))
                    return result;
                FileEntry entry;
                entry.name = ae.name;
                entry.path = Archives::ArchivePath::join(ap.archiveFile, ae.innerPath);
                entry.isDir = ae.isDir;
                entry.isSymLink = ae.isSymLink;
                entry.size = ae.size;
                entry.modified = ae.modified;
                entry.suffix = ae.isDir ? QString() : fileExtension(ae.name).toLower();
                entry.type = ae.isDir
                    ? tr("Folder")
                    : mimeDb.mimeTypeForFile(ae.name, QMimeDatabase::MatchExtension).comment();
                result.entries.append(std::move(entry));
            }
            return result;
        }

        if (Sftp::SftpPath::isSftpPath(path)) {
            QList<Sftp::SftpEntry> sftpEntries;
            QString err;
            if (!Sftp::listEntries(path, &sftpEntries, &err)) {
                result.error = err;
                return result;
            }
            QMimeDatabase mimeDb;
            for (const auto &se : sftpEntries) {
                if (cancel && cancel->load(std::memory_order_relaxed))
                    return result;
                FileEntry entry;
                entry.name = se.name;
                entry.path = se.path;
                entry.isDir = se.isDir;
                entry.isSymLink = se.isSymLink;
                entry.isHidden = se.isHidden;
                entry.size = se.size;
                entry.modified = se.modified;
                entry.suffix = se.isDir ? QString() : fileExtension(se.name).toLower();
                entry.type = se.isDir
                    ? tr("Folder")
                    : mimeDb.mimeTypeForFile(se.name, QMimeDatabase::MatchExtension).comment();
                result.entries.append(std::move(entry));
            }
            return result;
        }

        const QFileInfo folder(path);
        if (!folder.exists() || !folder.isDir()) {
            result.error = tr("This is not a folder, or it no longer exists.");
            return result;
        }

        if (Sftp::SftpPath::isSftpPath(path)) {
            QList<Sftp::SftpEntry> sftpEntries;
            QString err;
            if (!Sftp::listEntries(path, &sftpEntries, &err)) {
                result.error = err;
                return result;
            }
            QMimeDatabase mimeDb;
            for (const auto &se : sftpEntries) {
                if (cancel && cancel->load(std::memory_order_relaxed))
                    return result;
                FileEntry entry;
                entry.name = se.name;
                entry.path = se.path;
                entry.isDir = se.isDir;
                entry.isSymLink = se.isSymLink;
                entry.isHidden = se.isHidden;
                entry.size = se.size;
                entry.modified = se.modified;
                entry.suffix = se.isDir ? QString() : fileExtension(se.name).toLower();
                entry.type = se.isDir
                    ? tr("Folder")
                    : mimeDb.mimeTypeForFile(se.name, QMimeDatabase::MatchExtension).comment();
                result.entries.append(std::move(entry));
            }
            return result;
        }
        if (!folder.isReadable()) {
            result.error = tr("You don't have permission to open this folder.");
            return result;
        }

        if (Sftp::SftpPath::isSftpPath(path)) {
            QList<Sftp::SftpEntry> sftpEntries;
            QString err;
            if (!Sftp::listEntries(path, &sftpEntries, &err)) {
                result.error = err;
                return result;
            }
            QMimeDatabase mimeDb;
            for (const auto &se : sftpEntries) {
                if (cancel && cancel->load(std::memory_order_relaxed))
                    return result;
                FileEntry entry;
                entry.name = se.name;
                entry.path = se.path;
                entry.isDir = se.isDir;
                entry.isSymLink = se.isSymLink;
                entry.isHidden = se.isHidden;
                entry.size = se.size;
                entry.modified = se.modified;
                entry.suffix = se.isDir ? QString() : fileExtension(se.name).toLower();
                entry.type = se.isDir
                    ? tr("Folder")
                    : mimeDb.mimeTypeForFile(se.name, QMimeDatabase::MatchExtension).comment();
                result.entries.append(std::move(entry));
            }
            return result;
        }

        QDir dir(path);
        dir.setFilter(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System);
        dir.setSorting(QDir::NoSort);

        QMimeDatabase mimeDb;
        for (const QFileInfo &info : dir.entryInfoList()) {
            FileEntry entry;
            // Ask first: on macOS, isSymLink() makes an entry that came from a
            // directory listing report that it is not hidden (Qt 6.10).
            entry.isHidden = info.isHidden();
            entry.name = info.fileName();
            entry.path = info.absoluteFilePath();
            entry.isDir = info.isDir();
            entry.size = entry.isDir ? 0 : info.size();
            entry.modified = info.lastModified();
            // @MX:NOTE: [SPEC-COLS-001] the birth time is read once per
            // listing pass, under the same cancel check as the rest; on
            // network volumes it may cost a round trip per entry.
            entry.created = info.birthTime();
            entry.suffix = info.suffix().toLower();
            entry.isSymLink = info.isSymLink();
            if (entry.isDir) {
                entry.type = tr("Folder");
            } else {
                entry.type = mimeDb.mimeTypeForFile(info).comment();
                if (entry.type.isEmpty()) {
                    entry.type = entry.suffix.isEmpty() ? tr("File")
                                                        : entry.suffix.toUpper() + ' ' + tr("file");
                }
            }
            result.entries.append(entry);
            if (result.entries.size() % 256 == 0 && cancel->load(std::memory_order_relaxed)) {
                return result;
            }
        }

        // A stable order, so that the listing doesn't jump before it is sorted
        // by the view's criteria.
        QCollator collator;
        collator.setNumericMode(true);
        collator.setCaseSensitivity(Qt::CaseInsensitive);
        std::sort(result.entries.begin(), result.entries.end(),
                  [&collator](const FileEntry &a, const FileEntry &b) {
                      if (a.isDir != b.isDir) {
                          return a.isDir;
                      }
                      return collator.compare(a.name, b.name) < 0;
                  });
        return result;
    }));
    emit listingStarted(path);
}

void FileModel::requestFolderSizes()
{
    for (const FileEntry &entry : m_entries) {
        if (entry.isDir) {
            requestSizeFor(entry.path);
        }
    }
}

void FileModel::requestSizeFor(const QString &path)
{
    if (!QFileInfo(path).isDir() || m_folderSizes.contains(path)
        || m_sizeRequests.contains(path)) {
        return;
    }
    m_sizeRequests.insert(path);
    auto *watcher = new QFutureWatcher<FolderSize>(this);
    connect(watcher, &QFutureWatcher<FolderSize>::finished, this,
            [this, watcher] {
                watcher->deleteLater();
                const FolderSize result = watcher->result();
                m_sizeRequests.remove(result.path);
                // A cancelled measurement is incomplete: keep it out of the cache.
                if (!m_cancel->load(std::memory_order_relaxed)) {
                    setFolderSize(result.path, result.bytes, result.items);
                }
            });
    watcher->setFuture(QtConcurrent::run(&m_sizePool, [path, cancel = m_cancel]() -> FileModel::FolderSize {
        // Symlinked folders are not followed, so a link loop can't run forever.
        QDirIterator it(path, QDir::Files | QDir::NoDotAndDotDot | QDir::Hidden | QDir::System,
                        QDirIterator::Subdirectories);
        FileModel::FolderSize total;
        total.path = path;
        while (it.hasNext()) {
            if (cancel->load(std::memory_order_relaxed)) {
                return total;
            }
            it.next();
            const QFileInfo info = it.fileInfo();
            if (!info.isSymLink()) {
                total.bytes += info.size();
            }
            ++total.items;
        }
        return total;
    }));
}

void FileModel::setFolderSize(const QString &path, qint64 bytes, qint64 items)
{
    if (qEnvironmentVariableIsSet("RC_KEY_PROBE")) {
        qWarning() << "PROBE size arrived for" << path;
    }
    m_folderSizes.insert(path, qMakePair(bytes, items));
    const int row = rowOf(path);
    if (row >= 0) {
        // Only what the size touches: a change that says every role
        // changed makes the views reset themselves, which throws the marks
        // and the cursor away.
        emit dataChanged(index(row, SizeColumn), index(row, SizeColumn),
                         {Qt::DisplayRole, Qt::ToolTipRole, FolderSizeRole, SortRole});
        emit dataChanged(index(row, NameColumn), index(row, NameColumn), {Qt::ToolTipRole});
    }
}

qint64 FileModel::folderSizeOf(const FileEntry &entry) const
{
    const auto it = m_folderSizes.constFind(entry.path);
    return it == m_folderSizes.end() ? -1 : it->first;
}

void FileModel::setCutPaths(const QStringList &paths)
{
    const QSet<QString> cut(paths.cbegin(), paths.cend());
    if (m_cut == cut) {
        return;
    }
    const QSet<QString> before = m_cut;
    m_cut = cut;
    // @MX:WARN: dataChanged is emitted for the Name column and the DecorationRole only
    // @MX:REASON: a change of every role, or of a column the proxy sorts or filters by, makes the proxy re-sort or re-run the filter, which moves the rows under the cursor
    for (int row = 0; row < m_entries.size(); ++row) {
        const QString &path = m_entries.at(row).path;
        if (before.contains(path) != m_cut.contains(path)) {
            emit dataChanged(index(row, NameColumn), index(row, NameColumn), {Qt::DecorationRole});
        }
    }
}

QIcon FileModel::iconFor(const FileEntry &entry) const
{
    if (entry.isDir) {
        return m_icons.icon(QFileIconProvider::Folder);
    }
    // One icon per file type, however many files there are.
    const QString key = entry.suffix.isEmpty() ? QStringLiteral("<none>") : entry.suffix;
    const auto it = m_fileIcons.constFind(key);
    if (it != m_fileIcons.constEnd()) {
        return it.value();
    }
    const QIcon icon = m_icons.icon(QFileInfo(entry.path));
    m_fileIcons.insert(key, icon);
    return icon;
}

QIcon FileModel::dimmedIconFor(const FileEntry &entry) const
{
    const QString key = entry.isDir           ? QStringLiteral("<folder>")
                        : entry.suffix.isEmpty() ? QStringLiteral("<none>")
                                                 : entry.suffix;
    const auto it = m_dimmedIcons.constFind(key);
    if (it != m_dimmedIcons.constEnd()) {
        return it.value();
    }
    // The icon as the platform gives it, in its usual sizes, painted at
    // 40%: transparent what was transparent, faint what was drawn.
    const QIcon whole = iconFor(entry);
    QIcon dimmed;
    for (const int size : {16, 24, 32, 48, 64}) {
        const QPixmap source = whole.pixmap(size, size);
        const qreal ratio = source.devicePixelRatio();
        QPixmap pixmap(int(size * ratio), int(size * ratio));
        pixmap.setDevicePixelRatio(ratio);
        pixmap.fill(Qt::transparent);
        QPainter painter(&pixmap);
        painter.setOpacity(kCutOpacity);
        painter.drawPixmap(QPointF(0, 0), source);
        dimmed.addPixmap(pixmap);
    }
    m_dimmedIcons.insert(key, dimmed);
    return dimmed;
}

Qt::ItemFlags FileModel::flags(const QModelIndex &index) const
{
    if (!index.isValid()) {
        return Qt::NoItemFlags;
    }
    const FileEntry *entry = this->entry(index.row());
    if (!entry) {
        return Qt::NoItemFlags;
    }
    Qt::ItemFlags result = Qt::ItemIsEnabled | Qt::ItemIsSelectable | Qt::ItemIsDragEnabled;
    if (entry->isDir) {
        result |= Qt::ItemIsDropEnabled;
    }
    return result;
}

int FileModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_entries.size();
}

int FileModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : ColumnCount;
}

QVariant FileModel::data(const QModelIndex &index, int role) const
{
    const FileEntry *entry = index.isValid() ? this->entry(index.row()) : nullptr;
    if (!entry || index.column() >= ColumnCount) {
        return {};
    }

    switch (role) {
    case Qt::DisplayRole:
        switch (index.column()) {
        case NameColumn:
            return entry->name;
        case SizeColumn:
            if (entry->isDir) {
                const qint64 bytes = folderSizeOf(*entry);
                return bytes < 0 ? QString() : humanSize(bytes);
            }
            return humanSize(entry->size);
        case TypeColumn:
            return entry->type;
        case ModifiedColumn:
            // The year in full, so that "26.11.26" and "26.11.27" are told apart.
            return QLocale::system().toString(entry->modified, QStringLiteral("yyyy-MM-dd HH:mm"));
        case CreatedColumn:
            return entry->created.isValid()
                       ? QLocale::system().toString(entry->created, QStringLiteral("yyyy-MM-dd HH:mm"))
                       : QString();
        case ExtensionColumn:
            // The dot in a folder's name is not an extension.
            return entry->isDir ? QString() : fileExtension(entry->name);
        default:
            return {};
        }
    case Qt::ToolTipRole: {
        QString tip = entry->path;
        if (entry->isSymLink) {
            const QString target = QFileInfo(entry->path).symLinkTarget();
            if (!target.isEmpty()) {
                tip += QStringLiteral("\n") + tr("Symbolic link to %1").arg(target);
            }
        }
        if (entry->isDir) {
            const auto it = m_folderSizes.constFind(entry->path);
            if (it != m_folderSizes.constEnd()) {
                tip += QStringLiteral("\n") + tr("%1 in %2 items").arg(humanSize(it->first)).arg(it->second);
            }
        }
        return tip;
    }
    case Qt::DecorationRole:
        if (index.column() != NameColumn) {
            return {};
        }
        return m_cut.contains(entry->path) ? QVariant(dimmedIconFor(*entry)) : QVariant(iconFor(*entry));
    case Qt::TextAlignmentRole:
        return index.column() == SizeColumn ? QVariant(Qt::AlignRight | Qt::AlignVCenter) : QVariant();
    case Qt::ForegroundRole:
        if (entry->isHidden) {
            return QGuiApplication::palette().placeholderText().color();
        }
        return {};
    case PathRole:
        return entry->path;
    case IsDirRole:
        return entry->isDir;
    case IsSymLinkRole:
        return entry->isSymLink;
    case FolderSizeRole:
        return entry->isDir ? QVariant(folderSizeOf(*entry)) : QVariant();
    case SortRole:
        switch (index.column()) {
        case NameColumn:
            return entry->name;
        case SizeColumn:
            return entry->isDir ? QVariant(qMax<qint64>(0, folderSizeOf(*entry))) : QVariant(entry->size);
        case TypeColumn:
            return entry->type;
        case ModifiedColumn:
            return entry->modified;
        case CreatedColumn:
            return entry->created;
        case ExtensionColumn:
            return entry->isDir ? QString() : fileExtension(entry->name);
        default:
            return {};
        }
    default:
        return {};
    }
}

QVariant FileModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole || section >= ColumnCount) {
        return {};
    }
    switch (section) {
    case NameColumn:
        return tr("Name");
    case SizeColumn:
        return tr("Size");
    case TypeColumn:
        return tr("Type");
    case ModifiedColumn:
        return tr("Modified");
    case CreatedColumn:
        return tr("Created");
    case ExtensionColumn:
        return tr("Extension");
    default:
        return {};
    }
}

QStringList FileModel::mimeTypes() const
{
    return {QStringLiteral("text/uri-list"), QString::fromLatin1(dragSourceFormat)};
}

Qt::DropActions FileModel::supportedDropActions() const
{
    // What the panes accept as a drop target; whether the items are copied or
    // moved is decided by the pane that receives them.
    return Qt::CopyAction | Qt::MoveAction;
}

QMimeData *FileModel::mimeData(const QModelIndexList &indexes) const
{
    // The selection has an index per column; take each row once.
    auto *mime = new QMimeData;
    QList<QUrl> urls;
    QSet<int> rows;
    for (const QModelIndex &index : indexes) {
        if (index.isValid() && !rows.contains(index.row())) {
            rows.insert(index.row());
            if (const FileEntry *entry = this->entry(index.row())) {
                urls.append(QUrl::fromLocalFile(entry->path));
            }
        }
    }
    mime->setUrls(urls);
    mime->setData(QString::fromLatin1(dragSourceFormat), m_path.toUtf8());
    return mime;
}
