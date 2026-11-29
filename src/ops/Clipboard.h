#pragma once

#include <QList>
#include <QObject>
#include <QStringList>
#include <QUrl>

class QClipboard;

// What Copy and Cut put aside, so that Paste can bring it into a folder:
// the paths, and whether they are to be copied or moved. One is shared by
// the panes of a window. A copy is published to the system clipboard as
// local-file URLs, so that other programs can paste it; a cut is this app's
// own, as no system agrees on what a cut file is.
class FileClipboard : public QObject {
    Q_OBJECT

public:
    explicit FileClipboard(QObject *parent = nullptr);

    // Holds `paths` as a copy and publishes them to the system clipboard.
    void copy(const QStringList &paths);
    // Holds `paths` as a cut, for a move. Nothing is published; what the
    // clipboard held is replaced.
    void cut(const QStringList &paths);
    // Forgets what is held; the system clipboard is left alone.
    void clear();

    // The paths held, as a copy or as a cut.
    QStringList paths() const { return m_paths; }
    bool isCut() const { return m_cut; }
    bool isEmpty() const { return m_paths.isEmpty(); }
    // Whether Paste has something to bring: of this clipboard, or of the
    // system clipboard. Not while a cut is on its way: pasting it once more
    // would move the same files twice.
    bool hasSomethingToPaste() const;
    // What Paste brings: the paths held here, or else the local files on
    // the system clipboard.
    QStringList pasteSources() const;
    // Tells this clipboard that its cut is being moved. The paths stay
    // (the rows stay dimmed) until the move is over.
    void takeCut();
    // Which cut is held; a new cut has another number.
    int cutId() const { return m_cutId; }
    // Ends the cut with that number, whatever became of its move. A cut
    // made since, or a copy, is kept.
    void clearCut(int id);

signals:
    // What is held, or whether Paste has something to bring, may have changed.
    void changed();

private:
    void systemClipboardChanged();
    void publish(const QStringList &paths);
    // The local-file URLs on the system clipboard; empty when there are none.
    static QList<QUrl> readSystemUrls();
    // The same, read when the system clipboard changed and kept until then:
    // asking whether there is something to paste does not read the platform.
    const QList<QUrl> &knownSystemUrls() const;

    bool m_publishing = false;  // while this clipboard writes the system clipboard itself
    bool m_cut = false;
    bool m_cutPending = false;  // a cut is being moved
    int m_cutId = 0;            // raised by every cut
    QStringList m_paths;
    QList<QUrl> m_published;    // what the last copy put on the system clipboard
    // The system clipboard is not read on every key: what is there is read
    // when it changes (dataChanged), and kept until then.
    mutable QList<QUrl> m_system;        // the local-file URLs seen there last
    mutable bool m_systemKnown = false;  // whether it was read at all
};
