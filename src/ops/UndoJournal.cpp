#include "UndoJournal.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <algorithm>
#include <filesystem>
#include <system_error>

namespace fs = std::filesystem;

namespace {

constexpr int kDepth = 10;  // the steps the history keeps, the oldest first out

QString tr(const char *text)
{
    return QCoreApplication::translate("UndoJournal", text);
}

bool fail(QString *report, const QString &message)
{
    if (report) {
        *report = message;
    }
    return false;
}

bool fail(QString *report, const QString &path, const std::error_code &ec)
{
    return fail(report, QStringLiteral("%1: %2").arg(path, QString::fromStdString(ec.message())));
}

fs::path toPath(const QString &text)
{
#ifdef Q_OS_WIN
    return fs::path(text.toStdWString());
#else
    return fs::path(text.toStdString());
#endif
}

// Something is there, even a link to nowhere: a way with it is taken.
bool existsAt(const QString &path)
{
    std::error_code ec;
    return fs::exists(fs::symlink_status(toPath(path), ec));
}

// A folder of `path` that is not there is made: the emptied shell of a
// merged move comes back with its files.
void makeParents(const QString &path, std::error_code &ec)
{
    const fs::path parent = toPath(path).parent_path();
    if (fs::exists(fs::symlink_status(parent, ec))) {
        ec.clear();
        return;
    }
    fs::create_directories(parent, ec);
}

// Answers every question with Cancel: the reversal's copy over volumes must
// not ask, so a way that was taken in the meantime is a failed item.
class NeverAsking : public FileOps::OverwritePrompt {
public:
    FileOps::Answer ask(const QString &) override { return {FileOps::Existing::Cancel}; }
    FileOps::Existing askMerge(const QString &) override { return FileOps::Existing::Cancel; }
};

// One side refuses to rename to the other (they are on different volumes):
// the item is copied and what it leaves behind is removed only once the item
// is verified to have come out at `to`. Undo never asks — the prompt answers
// Cancel, so an empty error here means the way was taken, and is reported.
bool moveBetweenVolumes(const QString &from, const QString &to, FileOps::Progress &progress,
                        QString *report)
{
    NeverAsking prompt;
    QString error;
    if (!FileOps::copy({from}, QFileInfo(to).absolutePath(), prompt, progress, &error)) {
        if (error.isEmpty()) {
            return fail(report, tr("%1 could not be copied to %2: the way is taken.").arg(from, to));
        }
        return fail(report, error);
    }
    if (!existsAt(to)) {
        return fail(report, tr("%1 did not come out at %2.").arg(from, to));
    }
    std::error_code ec;
    fs::remove_all(toPath(from), ec);
    if (ec) {
        return fail(report, from, ec);
    }
    return true;
}

// The path a report and a progress row name for a record: where the item
// sits now, not where it is going.
QString currentOf(const UndoJournal::Record &record)
{
    using Kind = UndoJournal::Record::Kind;
    switch (record.kind) {
    case Kind::Renamed:
    case Kind::Created:
    case Kind::NotUndoable:
        return record.a;
    case Kind::Trashed:
    case Kind::Copied:
    case Kind::Moved:
        return record.b;
    }
    return record.a;
}

}  // namespace

UndoJournal::UndoJournal(QObject *parent)
    : QObject(parent)
{
}

UndoJournal::Record UndoJournal::Record::trashed(const QString &original, const QString &inTrash)
{
    Record record;
    record.kind = Kind::Trashed;
    record.a = original;
    record.b = inTrash;
    return record;
}

UndoJournal::Record UndoJournal::Record::copied(const QString &from, const QString &to)
{
    Record record;
    record.kind = Kind::Copied;
    record.a = from;
    record.b = to;
    return record;
}

UndoJournal::Record UndoJournal::Record::moved(const QString &from, const QString &to)
{
    Record record;
    record.kind = Kind::Moved;
    record.a = from;
    record.b = to;
    return record;
}

UndoJournal::Record UndoJournal::Record::renamed(const QString &path, const QString &oldName,
                                                 const QString &newName)
{
    Record record;
    record.kind = Kind::Renamed;
    record.a = path;
    record.b = oldName;
    record.c = newName;
    return record;
}

UndoJournal::Record UndoJournal::Record::created(const QString &path)
{
    Record record;
    record.kind = Kind::Created;
    record.a = path;
    return record;
}

UndoJournal::Record UndoJournal::Record::notUndoable(const QString &why)
{
    Record record;
    record.kind = Kind::NotUndoable;
    record.a = why;
    return record;
}

void UndoJournal::pushStep(const QString &title, Step::Kind kind, QList<Record> items)
{
    Step step;
    step.kind = kind;
    step.title = title;
    step.items = std::move(items);
    for (const Record &record : step.items) {
        if (record.kind == Record::Kind::NotUndoable) {
            step.undoable = false;
        }
    }
    m_undo.append(step);
    m_redo.clear();
    while (m_undo.size() > kDepth) {
        m_undo.removeFirst();
    }
    emit changed();
}

bool UndoJournal::topStepIsBatchRename() const
{
    return !m_undo.isEmpty() && m_undo.last().kind == Step::Kind::BatchRename;
}

QString UndoJournal::undoText() const
{
    return m_undo.isEmpty() ? tr("Undo") : tr("Undo %1").arg(m_undo.last().title);
}

QString UndoJournal::redoText() const
{
    return m_redo.isEmpty() ? tr("Redo") : tr("Redo %1").arg(m_redo.last().title);
}

QString UndoJournal::undoTopTitle() const
{
    return m_undo.isEmpty() ? QString() : m_undo.last().title;
}

void UndoJournal::commitUndo(const Step &step)
{
    if (m_undo.isEmpty()) {
        return;
    }
    m_undo.last().items = step.items;
    // Whole: every record marked, the step crosses to the redo stack; a
    // half-done one stays, for the next press to finish it.
    const bool whole = std::all_of(step.items.cbegin(), step.items.cend(),
                                   [](const Record &record) { return record.undone; });
    if (whole) {
        m_redo.append(m_undo.takeLast());
    }
    emit changed();
}

void UndoJournal::commitRedo(const Step &step)
{
    if (m_redo.isEmpty()) {
        return;
    }
    m_redo.last().items = step.items;
    // Whole: no record marked any more, the step goes back to the undo side.
    const bool whole = !std::any_of(step.items.cbegin(), step.items.cend(),
                                    [](const Record &record) { return record.undone; });
    if (whole) {
        m_undo.append(m_redo.takeLast());
    }
    emit changed();
}

void UndoJournal::commitSkipped(bool fromRedo)
{
    if (fromRedo && !m_redo.isEmpty()) {
        m_redo.removeLast();
        emit changed();
    } else if (!m_undo.isEmpty()) {
        m_undo.removeLast();
        emit changed();
    }
}

UndoJournal::Result UndoJournal::reverse(Step &step, FileOps::Progress &progress) const
{
    // @MX:WARN: [SPEC-UNDO-001] the undo walk never overwrites and never deletes — a Copied record is undone only by QFile::moveToTrash (its `c` filled, never fs::remove), a Created folder is removed only while it is empty, a restore and a move-back need a free way and make missing parents, and nothing isProtected (against the journal's `home`) is removed; a failure is an item outcome in `reports`, not an error, and the pass goes on
    // @MX:REASON: undo's worth is that it costs nothing that was there before the step it reverses; a deletion or an overwrite here would destroy the very work it is pressed to give back
    Result result;
    const qint64 total = step.items.size();
    qint64 done = 0;
    // Does one record and books the outcome; false when the progress stopped
    // the pass at this item boundary — what is done stays done.
    const auto workThrough = [&](Record &record) -> bool {
        QString report;
        const bool ok = reverseRecord(record, progress, &report);
        ++done;
        if (!progress.tick(done, total, currentOf(record))) {
            result.stopped = true;
            return false;
        }
        if (ok) {
            ++result.reversed;
            record.undone = true;
        } else {
            result.reports.append(report);
        }
        return true;
    };

    // What the step trashed: whatever it wrote onto or inside these paths
    // goes first, so that the restores find their way free (the replace pair).
    QStringList originals;
    for (const Record &record : step.items) {
        if (record.kind == Record::Kind::Trashed) {
            originals.append(record.a);
        }
    }
    const auto insideAReplacement = [&originals](const QString &path) {
        for (const QString &original : originals) {
            if (path == original || path.startsWith(original + QLatin1Char('/'))) {
                return true;
            }
        }
        return false;
    };

    // Phase 1: the replacements — the copies and the folders the step made
    // onto or inside a trashed original — last written, first undone.
    for (int i = step.items.size() - 1; i >= 0; --i) {
        Record &record = step.items[i];
        if (record.undone) {
            continue;
        }
        const bool replacement = (record.kind == Record::Kind::Copied
                                  && insideAReplacement(record.b))
                                 || (record.kind == Record::Kind::Created
                                     && insideAReplacement(record.a));
        if (replacement && !workThrough(record)) {
            return result;
        }
    }

    // Phase 2: the restores, in record order — the way was freed above.
    for (Record &record : step.items) {
        if (!record.undone && record.kind == Record::Kind::Trashed && !workThrough(record)) {
            return result;
        }
    }

    // Phase 3: the rest, in reverse record order — the last thing the
    // operation did is the first thing undone. The Trashed records had
    // their phase above; a record the pass already reversed stays for the
    // redo; a NotUndoable record is the caller's skip, not this walk's.
    for (int i = step.items.size() - 1; i >= 0; --i) {
        Record &record = step.items[i];
        if (record.undone || record.kind == Record::Kind::NotUndoable
            || record.kind == Record::Kind::Trashed) {
            continue;
        }
        if (!workThrough(record)) {
            return result;
        }
    }
    return result;
}

UndoJournal::Result UndoJournal::reapply(Step &step, FileOps::Progress &progress) const
{
    Result result;
    const qint64 total = step.items.size();
    qint64 done = 0;
    const auto workThrough = [&](Record &record) -> bool {
        QString report;
        const bool ok = reapplyRecord(record, progress, &report);
        ++done;
        if (!progress.tick(done, total, currentOf(record))) {
            result.stopped = true;
            return false;
        }
        if (ok) {
            ++result.reversed;
            record.undone = false;
        } else {
            result.reports.append(report);
        }
        return true;
    };

    // Forward: the records re-applied in the order the work happened, the
    // marks cleared as they go. A record already cleared was re-applied by
    // an earlier pass; the retry skips it by the mark.
    for (Record &record : step.items) {
        if (!record.undone) {
            continue;
        }
        if (!workThrough(record)) {
            return result;
        }
    }
    return result;
}

bool UndoJournal::mayRemove(const QString &path, QString *report) const
{
    if (FileOps::isProtected(path, m_home)) {
        return fail(report, tr("%1 is never deleted.").arg(path));
    }
    return true;
}

// The per-record rules of the walk back: check, act, report. A failure fills
// `report` and leaves the record unmarked, for a retry.
bool UndoJournal::reverseRecord(Record &record, FileOps::Progress &progress, QString *report) const
{
    std::error_code ec;
    switch (record.kind) {
    case Record::Kind::Trashed: {
        // The item goes back from the Trash to where it was; the first
        // phase has freed the way. Same volume by construction — the Trash
        // of a volume's files sits on that volume — and a refusal is a
        // report, never a copy behind the user's back.
        if (!existsAt(record.b)) {
            return fail(report, tr("%1 is no longer in the Trash.").arg(record.b));
        }
        if (existsAt(record.a)) {
            return fail(report, tr("%1 is in the way of %2.").arg(record.a, record.b));
        }
        fs::rename(toPath(record.b), toPath(record.a), ec);
        if (ec) {
            return fail(report, record.b, ec);
        }
        return true;
    }
    case Record::Kind::Copied: {
        // What the copy wrote is never deleted: it goes to the Trash, and
        // the record keeps where it went, for the redo to bring it back.
        if (!mayRemove(record.b, report)) {
            return false;
        }
        if (!QFile::supportsMoveToTrash()) {
            return fail(report,
                        tr("%1 could not be moved to the Trash: the Trash is not available.")
                                .arg(record.b));
        }
        QString inTrash;
        if (!QFile::moveToTrash(record.b, &inTrash)) {
            return fail(report, tr("%1 could not be moved to the Trash.").arg(record.b));
        }
        record.c = inTrash;
        return true;
    }
    case Record::Kind::Moved: {
        if (!existsAt(record.b)) {
            return fail(report, tr("%1 is not there any more.").arg(record.b));
        }
        if (existsAt(record.a)) {
            return fail(report, tr("%1 is in the way of %2.").arg(record.a, record.b));
        }
        makeParents(record.a, ec);
        if (ec) {
            return fail(report, record.a, ec);
        }
        fs::rename(toPath(record.b), toPath(record.a), ec);
        if (!ec) {
            return true;
        }
        if (ec != std::errc::cross_device_link) {
            return fail(report, record.b, ec);
        }
        // A move that was a copy across volumes goes back the same way; the
        // copy at the target is removed only after the item is back.
        if (!mayRemove(record.b, report)) {
            return false;
        }
        return moveBetweenVolumes(record.b, record.a, progress, report);
    }
    case Record::Kind::Renamed: {
        // The same call the multi-rename window's undo made; its own taken
        // check is the never-overwrite rule.
        if (!existsAt(record.a)) {
            return fail(report, tr("%1 is not there any more.").arg(record.a));
        }
        QString error;
        if (!FileOps::rename(record.a, record.b, &error)) {
            return fail(report,
                        error.isEmpty() ? tr("%1 could not be renamed back.").arg(record.a)
                                        : error);
        }
        return true;
    }
    case Record::Kind::Created: {
        // A folder the operation made holds nothing of the user's while it
        // is empty, so it is removed outright; fuller than that, it fails.
        if (!mayRemove(record.a, report)) {
            return false;
        }
        if (!fs::is_directory(fs::symlink_status(toPath(record.a), ec))) {
            return fail(report, tr("%1 is not there any more.").arg(record.a));
        }
        if (!fs::is_empty(toPath(record.a), ec)) {
            return fail(report, tr("%1 is not empty; it stays.").arg(record.a));
        }
        fs::remove(toPath(record.a), ec);
        if (ec) {
            return fail(report, record.a, ec);
        }
        return true;
    }
    case Record::Kind::NotUndoable:
        // A marked step is skipped by the caller; if this is reached all the
        // same, the step's own `why` is the report.
        return fail(report, record.a);
    }
    return false;
}

// The per-record rules of the walk forward, the mirror of the walk back: the
// way must be free, nothing is overwritten, and a redo item that cannot be
// re-applied is a report.
bool UndoJournal::reapplyRecord(Record &record, FileOps::Progress &progress, QString *report) const
{
    std::error_code ec;
    switch (record.kind) {
    case Record::Kind::Trashed: {
        // The restored item is trashed again; the record keeps the new path.
        if (!existsAt(record.a)) {
            return fail(report, tr("%1 is not there any more.").arg(record.a));
        }
        if (!QFile::supportsMoveToTrash()) {
            return fail(report,
                        tr("%1 could not be moved to the Trash: the Trash is not available.")
                                .arg(record.a));
        }
        QString inTrash;
        if (!QFile::moveToTrash(record.a, &inTrash)) {
            return fail(report, tr("%1 could not be moved to the Trash.").arg(record.a));
        }
        record.b = inTrash;
        return true;
    }
    case Record::Kind::Copied: {
        // The copy comes back from the Trash path its record carries — never
        // a re-copy from the source, which may be long gone.
        if (record.c.isEmpty()) {
            return fail(report, tr("%1 has no path in the Trash recorded.").arg(record.b));
        }
        if (!existsAt(record.c)) {
            return fail(report, tr("%1 is no longer in the Trash.").arg(record.c));
        }
        if (existsAt(record.b)) {
            return fail(report, tr("%1 is in the way of %2.").arg(record.b, record.c));
        }
        fs::rename(toPath(record.c), toPath(record.b), ec);
        if (ec) {
            return fail(report, record.c, ec);
        }
        return true;
    }
    case Record::Kind::Moved: {
        if (!existsAt(record.a)) {
            return fail(report, tr("%1 is not there any more.").arg(record.a));
        }
        if (existsAt(record.b)) {
            return fail(report, tr("%1 is in the way of %2.").arg(record.b, record.a));
        }
        makeParents(record.b, ec);
        if (ec) {
            return fail(report, record.b, ec);
        }
        fs::rename(toPath(record.a), toPath(record.b), ec);
        if (!ec) {
            return true;
        }
        if (ec != std::errc::cross_device_link) {
            return fail(report, record.a, ec);
        }
        // Across volumes, the mirror of the undo's copy-back: the same
        // never-asking prompt, the same verify-then-remove.
        if (!mayRemove(record.a, report)) {
            return false;
        }
        return moveBetweenVolumes(record.a, record.b, progress, report);
    }
    case Record::Kind::Renamed: {
        // The item is back at its old name; the rename goes forward again.
        const QString current =
                QFileInfo(record.a).absolutePath() + QLatin1Char('/') + record.b;
        if (!existsAt(current)) {
            return fail(report, tr("%1 is not there any more.").arg(current));
        }
        QString error;
        if (!FileOps::rename(current, record.c, &error)) {
            return fail(report,
                        error.isEmpty() ? tr("%1 could not be renamed.").arg(current) : error);
        }
        return true;
    }
    case Record::Kind::Created: {
        // Made again; a way that was taken since is a failed item.
        if (existsAt(record.a)) {
            return fail(report, tr("%1 is in the way.").arg(record.a));
        }
        fs::create_directory(toPath(record.a), ec);
        if (ec) {
            return fail(report, record.a, ec);
        }
        return true;
    }
    case Record::Kind::NotUndoable:
        // A marked step never reaches the redo side.
        return fail(report, record.a);
    }
    return false;
}
