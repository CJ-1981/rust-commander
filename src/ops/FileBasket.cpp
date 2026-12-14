#include "ops/FileBasket.h"

#include <QSet>

FileBasket::FileBasket(QObject *parent)
    : QObject(parent)
{
}

void FileBasket::addPaths(const QStringList &paths)
{
    if (paths.isEmpty())
        return;

    QSet<QString> existing(m_paths.cbegin(), m_paths.cend());
    bool modified = false;
    for (const QString &path : paths) {
        if (path.isEmpty() || existing.contains(path))
            continue;
        existing.insert(path);
        m_paths.append(path);
        modified = true;
    }

    if (modified)
        emit changed();
}

void FileBasket::removePaths(const QStringList &paths)
{
    if (paths.isEmpty() || m_paths.isEmpty())
        return;

    QSet<QString> toRemove(paths.cbegin(), paths.cend());
    const int before = m_paths.count();
    m_paths.erase(
        std::remove_if(m_paths.begin(), m_paths.end(),
                       [&toRemove](const QString &p) { return toRemove.contains(p); }),
        m_paths.end());

    if (m_paths.count() != before)
        emit changed();
}

void FileBasket::clear()
{
    if (m_paths.isEmpty())
        return;

    m_paths.clear();
    emit changed();
}
