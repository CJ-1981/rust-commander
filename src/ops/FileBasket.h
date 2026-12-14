#pragma once

#include <QObject>
#include <QStringList>

// Session-scoped, in-memory collection of file/folder paths shared across panes.
// Paths are deduplicated and kept in insertion order; not persisted to settings.
class FileBasket : public QObject
{
    Q_OBJECT
public:
    explicit FileBasket(QObject *parent = nullptr);

    void addPaths(const QStringList &paths);
    void removePaths(const QStringList &paths);
    void clear();

    QStringList paths() const { return m_paths; }
    bool isEmpty() const { return m_paths.isEmpty(); }
    int count() const { return m_paths.count(); }
    bool contains(const QString &path) const { return m_paths.contains(path); }

signals:
    void changed();

private:
    QStringList m_paths;
};
