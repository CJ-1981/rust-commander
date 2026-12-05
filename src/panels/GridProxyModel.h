#pragma once

#include <QAbstractProxyModel>

// Sits between the file proxy and the view while a pane shows the tile view:
// the files as a grid, `columns` tiles to a row of the pane's width. Cell
// (row, column) is file row * columns + column; the last row is short, and its
// empty cells answer no index at all, so the view treats them as empty space.
// It never sorts and never filters: the file proxy below decides both.
class GridProxyModel : public QAbstractProxyModel {
    Q_OBJECT

public:
    explicit GridProxyModel(QObject *parent = nullptr);

    // Relayouts the grid when the count changes; the view carries the cursor
    // and the marks over by path while it happens.
    // @MX:TODO: [AUTO] setColumnCount — a re-layout while a drag hovers resets the grid; a flicker there is acceptable until M5
    void setColumnCount(int columns);
    int columns() const { return m_columns; }
    // Rereads the shape of the source, whose rows have changed.
    void relayout();

    // The file row of a cell, and the cell of a file row. An empty cell gives
    // -1; a file row past the files gives no index.
    int fileRow(const QModelIndex &cell) const;
    QModelIndex fileIndex(int fileRow) const;

    void setSourceModel(QAbstractItemModel *sourceModel) override;

protected:
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &child) const override;
    QModelIndex mapFromSource(const QModelIndex &sourceIndex) const override;
    QModelIndex mapToSource(const QModelIndex &proxyIndex) const override;
    QVariant data(const QModelIndex &proxyIndex, int role = Qt::DisplayRole) const override;
    Qt::ItemFlags flags(const QModelIndex &proxyIndex) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;
    QMimeData *mimeData(const QModelIndexList &indexes) const override;
    Qt::DropActions supportedDropActions() const override;

private:
    int fileCount() const;

    int m_columns = 1;
};
