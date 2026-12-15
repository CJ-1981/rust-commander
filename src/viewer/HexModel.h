#pragma once

#include <QAbstractTableModel>
#include <QByteArray>
#include <QFile>
#include <QHash>
#include <QQueue>
#include <QString>

#include <limits>

// Lazily reads a file in 4 KiB pages for the hex viewer.
// The model is strictly read-only and never modifies the underlying file.
class HexModel : public QAbstractTableModel {
    Q_OBJECT

public:
    static constexpr qint64 kPageSize = 4096;
    static constexpr int kMaxPages = 128;
    // @MX:NOTE: [AUTO] QAbstractItemModel::rowCount returns int; at 16 bytes/row this caps viewable files at ~32 GiB.
    static constexpr int kMaxRows = (std::numeric_limits<int>::max)();
    static constexpr qint64 kMaxHexBytes = static_cast<qint64>(kMaxRows) * 16;

    explicit HexModel(const QString &path, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;

    QString filePath() const { return m_path; }
    bool isOpen() const { return m_open; }
    bool isTooLarge() const { return m_tooLarge; }
    QString errorString() const { return m_errorString; }
    qint64 fileSize() const { return m_size; }

    qint64 bytesRead() const { return m_bytesRead; }
    int pagesLoaded() const { return m_cache.size(); }

    QByteArray rowBytes(int row) const;
    QString offsetText(int row) const;
    QString hexText(int row) const;
    QString charsText(int row) const;

private:
    QByteArray pageData(qint64 pageIndex) const;

    QString m_path;
    mutable QFile m_file;
    bool m_open = false;
    bool m_tooLarge = false;
    QString m_errorString;
    qint64 m_size = 0;
    int m_rowCount = 0;
    int m_offsetDigits = 8;

    mutable QHash<qint64, QByteArray> m_cache;
    mutable QQueue<qint64> m_fifo;
    mutable qint64 m_bytesRead = 0;
};
