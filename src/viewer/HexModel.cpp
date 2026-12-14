#include "viewer/HexModel.h"

#include "app/Theme.h"

#include <QApplication>
#include <QPalette>

HexModel::HexModel(const QString &path, QObject *parent)
    : QAbstractTableModel(parent)
    , m_path(path)
    , m_file(path)
{
    if (!m_file.open(QIODevice::ReadOnly)) {
        m_errorString = m_file.errorString();
        return;
    }

    m_size = m_file.size();
    if (m_size > kMaxHexBytes) {
        m_tooLarge = true;
        m_file.close();
        return;
    }

    m_open = true;
    m_rowCount = static_cast<int>((m_size + 15) / 16);

    // Compute offset hex digit width once from the last row's offset (minimum 8).
    const qint64 lastOffset = m_rowCount > 0 ? static_cast<qint64>(m_rowCount - 1) * 16 : 0;
    const int needed = QString::number(lastOffset, 16).size();
    m_offsetDigits = qMax(8, needed);
}

int HexModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid() || !m_open) {
        return 0;
    }
    return m_rowCount;
}

int HexModel::columnCount(const QModelIndex &parent) const
{
    if (parent.isValid()) {
        return 0;
    }
    return 3;
}

QVariant HexModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || !m_open || index.row() < 0 || index.row() >= m_rowCount) {
        return {};
    }

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case 0:
            return offsetText(index.row());
        case 1:
            return hexText(index.row());
        case 2:
            return charsText(index.row());
        default:
            return {};
        }
    }

    if (role == Qt::ForegroundRole) {
        if (index.column() == 0) {
            return Theme::muted();
        }
        return QApplication::palette().color(QPalette::Text);
    }

    return {};
}

QByteArray HexModel::pageData(qint64 pageIndex) const
{
    auto it = m_cache.constFind(pageIndex);
    if (it != m_cache.constEnd()) {
        return it.value();
    }

    if (!m_file.isOpen()) {
        return {};
    }

    const qint64 offset = pageIndex * kPageSize;
    if (!m_file.seek(offset)) {
        return {};
    }

    QByteArray bytes = m_file.read(kPageSize);
    m_bytesRead += bytes.size();

    if (m_cache.size() >= kMaxPages && !m_fifo.isEmpty()) {
        const qint64 oldest = m_fifo.dequeue();
        m_cache.remove(oldest);
    }
    m_cache.insert(pageIndex, bytes);
    m_fifo.enqueue(pageIndex);
    return bytes;
}

QByteArray HexModel::rowBytes(int row) const
{
    if (!m_open || row < 0 || row >= m_rowCount) {
        return {};
    }

    const qint64 offset = static_cast<qint64>(row) * 16;
    const qint64 pageIndex = offset / kPageSize;
    const int offsetInPage = static_cast<int>(offset % kPageSize);

    const QByteArray page = pageData(pageIndex);
    if (offsetInPage >= page.size()) {
        return {};
    }

    const int available = qMin(16, page.size() - offsetInPage);
    return page.mid(offsetInPage, available);
}

QString HexModel::offsetText(int row) const
{
    const qint64 offset = static_cast<qint64>(row) * 16;
    return QStringLiteral("%1").arg(offset, m_offsetDigits, 16, QLatin1Char('0'));
}

QString HexModel::hexText(int row) const
{
    const QByteArray bytes = rowBytes(row);
    if (bytes.isEmpty()) {
        return {};
    }

    QString out;
    out.reserve(bytes.size() * 3 - 1);
    for (int i = 0; i < bytes.size(); ++i) {
        if (i > 0) {
            out.append(QLatin1Char(' '));
        }
        const auto b = static_cast<unsigned char>(bytes.at(i));
        out.append(QStringLiteral("%1").arg(b, 2, 16, QLatin1Char('0')));
    }
    return out;
}

QString HexModel::charsText(int row) const
{
    const QByteArray bytes = rowBytes(row);
    if (bytes.isEmpty()) {
        return {};
    }

    QString out;
    out.reserve(bytes.size());
    for (int i = 0; i < bytes.size(); ++i) {
        const auto b = static_cast<unsigned char>(bytes.at(i));
        if (b >= 0x20 && b <= 0x7E) {
            out.append(QLatin1Char(static_cast<char>(b)));
        } else {
            out.append(QLatin1Char('.'));
        }
    }
    return out;
}
