#include "GridProxyModel.h"

#include "FileModel.h"

GridProxyModel::GridProxyModel(QObject *parent)
    : QAbstractProxyModel(parent)
{
}

void GridProxyModel::setSourceModel(QAbstractItemModel *source)
{
    if (sourceModel()) {
        disconnect(sourceModel(), nullptr, this, nullptr);
    }
    QAbstractProxyModel::setSourceModel(source);
    // Data-only changes come through, so dimming (a cut, a hidden file)
    // reaches its tile. The structural ones — a listing, a filter change —
    // are the view's: it calls relayout() and carries the cursor and the
    // marks over by path while the grid resets.
    if (source) {
        connect(sourceModel(), &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex &topLeft, const QModelIndex &bottomRight,
                       const QList<int> &roles) {
                    for (int row = topLeft.row(); row <= bottomRight.row(); ++row) {
                        const QModelIndex cell = fileIndex(row);
                        if (cell.isValid()) {
                            emit dataChanged(cell, cell, roles);
                        }
                    }
                });
    }
}

int GridProxyModel::fileCount() const
{
    return sourceModel() ? sourceModel()->rowCount() : 0;
}

void GridProxyModel::setColumnCount(int columns)
{
    columns = qMax(1, columns);
    if (m_columns == columns) {
        return;
    }
    m_columns = columns;
    relayout();
}

// @MX:TODO: [AUTO] setColumnCount — a relayout mid-drag resets the grid; a flicker here is acceptable until the drag-over re-layout of M5
void GridProxyModel::relayout()
{
    beginResetModel();
    endResetModel();
}

int GridProxyModel::fileRow(const QModelIndex &cell) const
{
    return cell.isValid() ? cell.row() * m_columns + cell.column() : -1;
}

QModelIndex GridProxyModel::fileIndex(int fileRow) const
{
    if (fileRow < 0 || fileRow >= fileCount()) {
        return {};
    }
    return index(fileRow / m_columns, fileRow % m_columns);
}

int GridProxyModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() || !sourceModel()) {
        return 0;
    }
    return (fileCount() + m_columns - 1) / m_columns;
}

int GridProxyModel::columnCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_columns;
}

QModelIndex GridProxyModel::index(int row, int column, const QModelIndex &parent) const
{
    if (parent.isValid() || row < 0 || column < 0 || column >= m_columns || row >= rowCount()) {
        return {};
    }
    // The empty cells of the short last row have no index: over them the view
    // is empty space, as below the last row of the list.
    if (row * m_columns + column >= fileCount()) {
        return {};
    }
    return createIndex(row, column);
}

QModelIndex GridProxyModel::parent(const QModelIndex &) const
{
    return {};
}

QModelIndex GridProxyModel::mapFromSource(const QModelIndex &sourceIndex) const
{
    if (!sourceIndex.isValid() || sourceIndex.column() != FileModel::NameColumn) {
        return {};
    }
    return fileIndex(sourceIndex.row());
}

QModelIndex GridProxyModel::mapToSource(const QModelIndex &proxyIndex) const
{
    const int row = fileRow(proxyIndex);
    if (row < 0 || row >= fileCount()) {
        return {};
    }
    return sourceModel()->index(row, FileModel::NameColumn);
}

// The tiles show what the list's rows show: the name, the icon, the tooltip,
// the muted colour of a hidden file, and the roles the pane asks for by path.
// No alignment (a tile fills its cell) and no sort role (the grid never
// sorts); nothing else is forwarded.
QVariant GridProxyModel::data(const QModelIndex &proxyIndex, int role) const
{
    switch (role) {
    case Qt::DisplayRole:
    case Qt::DecorationRole:
    case Qt::ToolTipRole:
    case Qt::ForegroundRole:
    case FileModel::PathRole:
    case FileModel::IsDirRole:
    case FileModel::IsSymLinkRole:
    case FileModel::FolderSizeRole:
        break;
    default:
        return {};
    }
    const QModelIndex source = mapToSource(proxyIndex);
    return source.isValid() ? sourceModel()->data(source, role) : QVariant();
}

Qt::ItemFlags GridProxyModel::flags(const QModelIndex &proxyIndex) const
{
    const QModelIndex source = mapToSource(proxyIndex);
    return source.isValid() ? sourceModel()->flags(source) : Qt::NoItemFlags;
}

QVariant GridProxyModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    // The header is hidden over the grid; every column would be the Name.
    return sourceModel() ? sourceModel()->headerData(FileModel::NameColumn, orientation, role)
                         : QVariant();
}

QMimeData *GridProxyModel::mimeData(const QModelIndexList &indexes) const
{
    QModelIndexList source;
    for (const QModelIndex &index : indexes) {
        const QModelIndex mapped = mapToSource(index);
        if (mapped.isValid()) {
            source.append(mapped);
        }
    }
    return sourceModel() ? sourceModel()->mimeData(source) : nullptr;
}

Qt::DropActions GridProxyModel::supportedDropActions() const
{
    return sourceModel() ? sourceModel()->supportedDropActions() : Qt::IgnoreAction;
}
