#include "Clipboard.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QMimeData>

FileClipboard::FileClipboard(QObject *parent)
    : QObject(parent)
{
    if (QClipboard *clipboard = QGuiApplication::clipboard()) {
        connect(clipboard, &QClipboard::dataChanged, this, &FileClipboard::systemClipboardChanged);
    }
}

void FileClipboard::copy(const QStringList &paths)
{
    m_paths = paths;
    m_cut = false;
    m_cutPending = false;
    m_published.clear();
    publish(paths);
    emit changed();
}

void FileClipboard::cut(const QStringList &paths)
{
    m_paths = paths;
    m_cut = true;
    m_cutPending = false;
    ++m_cutId;
    emit changed();
}

void FileClipboard::clear()
{
    m_paths.clear();
    m_cut = false;
    m_cutPending = false;
    emit changed();
}

bool FileClipboard::hasSomethingToPaste() const
{
    if (m_cut) {
        return !m_cutPending;
    }
    return !m_paths.isEmpty() || !knownSystemUrls().isEmpty();
}

QStringList FileClipboard::pasteSources() const
{
    if (m_cut) {
        return m_cutPending ? QStringList() : m_paths;
    }
    if (!m_paths.isEmpty()) {
        return m_paths;
    }
    // What another program copied: the local files it put there.
    QStringList paths;
    const QList<QUrl> urls = readSystemUrls();
    for (const QUrl &url : urls) {
        paths.append(url.toLocalFile());
    }
    return paths;
}

void FileClipboard::takeCut()
{
    if (m_cut) {
        m_cutPending = true;
    }
}

void FileClipboard::clearCut(int id)
{
    if (m_cut && m_cutId == id) {
        clear();
    }
}

// @MX:NOTE: m_publishing is set around setMimeData: the platform raises dataChanged
// for this clipboard's own writing too, and that is not another program taking over.
void FileClipboard::publish(const QStringList &paths)
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    if (!clipboard) {
        return;
    }
    QList<QUrl> urls;
    for (const QString &path : paths) {
        urls.append(QUrl::fromLocalFile(path));
    }
    auto *mime = new QMimeData;
    mime->setUrls(urls);
    m_published = urls;
    m_publishing = true;
    clipboard->setMimeData(mime);
    m_publishing = false;
    // The signal of this clipboard's own writing was skipped: read what is there now.
    m_system = readSystemUrls();
    m_systemKnown = true;
}

// @MX:WARN: dataChanged can come late and without a reason (the Cocoa platform raises it when the app becomes active)
// @MX:REASON: the copy is dropped only when the system clipboard no longer holds what was published, never on the signal alone; a cut is not published and so is never touched
void FileClipboard::systemClipboardChanged()
{
    if (m_publishing) {
        return;
    }
    // Read once here, not on every key that the buttons follow.
    m_system = readSystemUrls();
    m_systemKnown = true;
    if (!m_cut && !m_paths.isEmpty() && m_system != m_published) {
        m_paths.clear();
        m_published.clear();
    }
    emit changed();
}

const QList<QUrl> &FileClipboard::knownSystemUrls() const
{
    if (!m_systemKnown) {
        m_system = readSystemUrls();
        m_systemKnown = true;
    }
    return m_system;
}

QList<QUrl> FileClipboard::readSystemUrls()
{
    QClipboard *clipboard = QGuiApplication::clipboard();
    // Before anything is put there, and after clear(), there is no data at all.
    const QMimeData *mime = clipboard ? clipboard->mimeData() : nullptr;
    if (!mime) {
        return {};
    }
    QList<QUrl> urls;
    for (const QUrl &url : mime->urls()) {
        if (url.isLocalFile()) {
            urls.append(url);
        }
    }
    return urls;
}
