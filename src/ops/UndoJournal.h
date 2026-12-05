#pragma once

#include <QList>
#include <QObject>
#include <QString>

#include "ops/FileOps.h"

// The session's undo history for the file operations: steps of per-item
// records, the two stacks, the texts the Undo and Redo actions show, and the
// executor that walks a step back or re-applies it. The journal holds paths
// only, and the reversal asks no questions — an item that cannot be brought
// back is a report, never a dialog.
class UndoJournal : public QObject {
    Q_OBJECT

public:
    // What one write did to one path.
    // @MX:ANCHOR: [SPEC-UNDO-001] UndoJournal::Record — the six record kinds and their a/b/c:
    //   Trashed:     a = original path,      b = path in the Trash
    //   Copied:      a = from,               b = to (as written),
    //                c = where the copy sits while it is undone — the path
    //                in the Trash, filled by the undo; data only, never read as "already undone"
    //   Moved:       a = from,               b = to
    //   Renamed:     a = path (new),         b = old name, c = new name
    //   Created:     a = path
    //   NotUndoable: a = why
    // `undone` is state, not data: the undo marks the records it reversed, a
    // retry skips the marked ones, a full undo leaves the whole step marked
    // and carries it to the redo stack, and the redo clears the marks.
    // @MX:REASON: the records are all a retry and a redo can go on; the journal holds paths only, and the path written — not the path asked about — is what lands here; reading `c` as "already undone" breaks the retry
    struct Record {
        enum class Kind { Trashed, Copied, Moved, Renamed, Created, NotUndoable };
        Kind kind = Kind::NotUndoable;
        QString a, b, c;
        bool undone = false;

        static Record trashed(const QString &original, const QString &inTrash);
        static Record copied(const QString &from, const QString &to);
        static Record moved(const QString &from, const QString &to);
        static Record renamed(const QString &path, const QString &oldName, const QString &newName);
        static Record created(const QString &path);
        static Record notUndoable(const QString &why);
    };

    // One operation: every record the work completed, in the order it
    // happened. Nothing is ever removed from a step.
    struct Step {
        enum class Kind { Copy, Move, Trash, Rename, NewFolder, BatchRename, Other };
        Kind kind = Kind::Other;
        QString title;
        QList<Record> items;
        bool undoable = true;  // false once a NotUndoable record is appended
    };

    // What one pass over a step did.
    struct Result {
        QStringList reports;   // one per failed item, ready to be told
        int reversed = 0;      // the records this pass reversed (undo) or re-applied (redo)
        bool stopped = false;  // the progress said stop; what is done stays done
    };

    explicit UndoJournal(QObject *parent = nullptr);

    // Where the executor's removals stop: the home folder and its ancestors,
    // as FileOps::remove decides for its own. Defaults to the real home.
    void setHome(const QString &home) { m_home = home; }
    QString home() const { return m_home; }

    // A new step: the redo stack is cleared, and the oldest step beyond ten
    // is dropped. A step that carries a NotUndoable record is not undoable.
    void pushStep(const QString &title, Step::Kind kind, QList<Record> items);

    bool canUndo() const { return !m_undo.isEmpty(); }
    bool canRedo() const { return !m_redo.isEmpty(); }
    // Whether the newest step of the history is a batch rename: the
    // multi-rename window's Undo button works on nothing else.
    bool topStepIsBatchRename() const;
    // "Undo Move" while there is a step to act on, plain "Undo" otherwise.
    QString undoText() const;
    QString redoText() const;
    // The newest step's title; empty while the history is.
    QString undoTopTitle() const;

    // The newest step of the side, as it stands: its records carry the marks
    // and the trash paths a half-done pass left behind.
    Step stepForUndo() const { return m_undo.value(m_undo.size() - 1); }
    Step stepForRedo() const { return m_redo.value(m_redo.size() - 1); }

    // Puts a pass's outcome back into the history: the records' marks and
    // trash paths are written into the stored step. A step whose every
    // record is marked crosses to the other stack; a half-done one stays
    // where it is, for a retry to finish it.
    void commitUndo(const Step &step);
    void commitRedo(const Step &step);
    // Drops the newest step of the undo stack (or, with `fromRedo`, of the
    // redo stack): a step that cannot be undone, or a dead one whose pass
    // reversed nothing. Nothing is put on the other side.
    void commitSkipped(bool fromRedo = false);

    // The reversals. `reverse` walks a step back in three phases — what the
    // step wrote onto or inside a trashed original first, then the restores,
    // then everything else, last done first. `reapply` walks it forward,
    // clearing the marks as it goes. A copy is never deleted: it goes to the
    // Trash and its record keeps where it went, and the redo moves it back
    // from there. Nothing is overwritten and nothing protected is removed;
    // every failed item is a report, and the pass goes on.
    Result reverse(Step &step, FileOps::Progress &progress) const;
    Result reapply(Step &step, FileOps::Progress &progress) const;

signals:
    // The history moved: the actions' texts and enabled states follow it.
    void changed();

private:
    // One record of a pass: check, act, report. Fills `report` and returns
    // false when the item failed; the record is marked by the caller.
    bool reverseRecord(Record &record, FileOps::Progress &progress, QString *report) const;
    bool reapplyRecord(Record &record, FileOps::Progress &progress, QString *report) const;
    // Whether the executor may remove what is at `path`; when it may not,
    // `report` carries the engine's own words and this is false.
    bool mayRemove(const QString &path, QString *report) const;

    QList<Step> m_undo;  // the newest last; at most ten
    QList<Step> m_redo;
    QString m_home;
};
