#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTest>

#include <optional>

#include "helpers.h"
#include "ops/FileOps.h"
#include "ops/UndoJournal.h"

namespace {

using Kind = UndoJournal::Record::Kind;
using StepKind = UndoJournal::Step::Kind;

// Counts the reports; a stop can be asked for, as the runner's Stop does.
class Progress : public FileOps::Progress {
public:
    bool tick(qint64 done, qint64 total, const QString &current) override
    {
        ++ticks;
        lastDone = done;
        lastTotal = total;
        lastCurrent = current;
        return !stopAfter || ticks < *stopAfter;
    }

    int ticks = 0;
    qint64 lastDone = -1;
    qint64 lastTotal = 0;
    QString lastCurrent;
    std::optional<int> stopAfter;
};

// The titles of the whole undo stack, newest first, taken off the same way
// the Undo action does: one read and one drop per step.
QStringList drain(UndoJournal &journal)
{
    QStringList titles;
    while (journal.canUndo()) {
        titles.append(journal.stepForUndo().title);
        journal.commitSkipped();
    }
    return titles;
}

// One step of one record, the shape every quick operation pushes.
void pushOne(UndoJournal &journal, const QString &title, StepKind kind, UndoJournal::Record record)
{
    journal.pushStep(title, kind, QList<UndoJournal::Record>{record});
}

}  // namespace

class TestUndoJournal : public QObject {
    Q_OBJECT

private slots:
    void stepsAreKeptInTheOrderTheyArePushedAndTrimmedAtTen();
    void aTrashedRecordIsRestoredByNameAndContent();
    void aMovedRecordGoesBackAsAMove();
    void anItemThatCannotBeUndoneIsReportedAndTheStepCanBeRetried();
    void aPartialUndoThenRedoReappliesBothRecords();
    void aStepThatReversesNothingIsDropped();
    void aMarkedStepIsSkippedAndSaidSo();
    void undoNeverOverwrites();
    void nothingProtectedIsRemoved();
};

// The history holds at most ten steps, oldest first out; a push clears the
// redo, and the texts name the step they would act on.
void TestUndoJournal::stepsAreKeptInTheOrderTheyArePushedAndTrimmedAtTen()
{
    UndoJournal journal;
    QVERIFY(!journal.canUndo());
    QVERIFY(!journal.canRedo());
    QCOMPARE(journal.undoText(), QStringLiteral("Undo"));
    QCOMPARE(journal.redoText(), QStringLiteral("Redo"));
    QVERIFY(!journal.topStepIsBatchRename());

    for (int i = 1; i <= 13; ++i) {
        journal.pushStep(QStringLiteral("S%1").arg(i), StepKind::Other, {});
    }
    QCOMPARE(journal.undoTopTitle(), QStringLiteral("S13"));
    QCOMPARE(journal.undoText(), QStringLiteral("Undo S13"));

    // The 14th push trims "S4" off the far end: ten steps remain.
    journal.pushStep(QStringLiteral("S14"), StepKind::Other, {});
    QCOMPARE(journal.undoText(), QStringLiteral("Undo S14"));
    QCOMPARE(drain(journal),
             (QStringList{"S14", "S13", "S12", "S11", "S10", "S9", "S8", "S7", "S6", "S5"}));
    QCOMPARE(journal.undoText(), QStringLiteral("Undo"));

    // The redo-clearing, in its own scenario: the newest step undone, the
    // redo holding it, and the next push sending it away. The push after
    // that also trims the far end again.
    UndoJournal redone;
    for (int i = 1; i <= 13; ++i) {
        redone.pushStep(QStringLiteral("S%1").arg(i), StepKind::Other, {});
    }
    redone.commitUndo(redone.stepForUndo());
    QVERIFY(redone.canRedo());
    QCOMPARE(redone.redoText(), QStringLiteral("Redo S13"));
    redone.pushStep(QStringLiteral("S14"), StepKind::Other, {});
    QVERIFY(!redone.canRedo());
    QCOMPARE(redone.redoText(), QStringLiteral("Redo"));
    redone.pushStep(QStringLiteral("S15"), StepKind::Other, {});
    QCOMPARE(drain(redone),
             (QStringList{"S15", "S14", "S12", "S11", "S10", "S9", "S8", "S7", "S6", "S5"}));
}

// A trashed item comes back from where the Trash put it, bytes and name.
void TestUndoJournal::aTrashedRecordIsRestoredByNameAndContent()
{
    QTemporaryDir root;
    const QString folder = root.path() + "/a";
    const QString trash = root.path() + "/Trash";  // a fake: an ordinary folder
    makeFolder(folder);
    makeFolder(trash);
    writeFile(folder + "/one.txt", "the original bytes");
    // The test does what the Trash does: the item is gone from the folder
    // and sits at the recorded path.
    QVERIFY(QFile::rename(folder + "/one.txt", trash + "/one.txt"));

    UndoJournal journal;
    pushOne(journal, QStringLiteral("Trash"), StepKind::Trash,
            UndoJournal::Record::trashed(folder + "/one.txt", trash + "/one.txt"));
    QCOMPARE(journal.undoText(), QStringLiteral("Undo Trash"));

    Progress progress;
    UndoJournal::Step step = journal.stepForUndo();
    const UndoJournal::Result result = journal.reverse(step, progress);
    QCOMPARE(result.reports, QStringList());
    QCOMPARE(result.reversed, 1);
    QVERIFY(!result.stopped);
    QVERIFY(step.items.at(0).undone);
    QVERIFY(QFileInfo::exists(folder + "/one.txt"));
    QCOMPARE(readFile(folder + "/one.txt"), QStringLiteral("the original bytes"));
    QVERIFY(!QFileInfo::exists(trash + "/one.txt"));

    // A full undo carries the step to the redo side.
    journal.commitUndo(step);
    QVERIFY(!journal.canUndo());
    QVERIFY(journal.canRedo());
    QCOMPARE(journal.redoText(), QStringLiteral("Redo Trash"));
}

// A moved item goes back as a move; a taken name is a report and nothing
// moves; the emptied shell of a merged move is made again for the item.
void TestUndoJournal::aMovedRecordGoesBackAsAMove()
{
    QTemporaryDir root;
    const QString a = root.path() + "/a";
    const QString b = root.path() + "/b";
    makeFolder(a);
    makeFolder(b);

    // The plain case: one rename back.
    {
        writeFile(b + "/one.txt", "moved bytes");
        UndoJournal journal;
        pushOne(journal, QStringLiteral("Move"), StepKind::Move,
                UndoJournal::Record::moved(a + "/one.txt", b + "/one.txt"));
        Progress progress;
        UndoJournal::Step step = journal.stepForUndo();
        const UndoJournal::Result result = journal.reverse(step, progress);
        QCOMPARE(result.reports, QStringList());
        QCOMPARE(result.reversed, 1);
        QCOMPARE(readFile(a + "/one.txt"), QStringLiteral("moved bytes"));
        QVERIFY(!QFileInfo::exists(b + "/one.txt"));
    }

    // The name is taken: the item is reported, nothing moves.
    {
        writeFile(b + "/one.txt", "moved bytes");
        writeFile(a + "/one.txt", "in the way");
        UndoJournal journal;
        pushOne(journal, QStringLiteral("Move"), StepKind::Move,
                UndoJournal::Record::moved(a + "/one.txt", b + "/one.txt"));
        Progress progress;
        UndoJournal::Step step = journal.stepForUndo();
        const UndoJournal::Result result = journal.reverse(step, progress);
        QCOMPARE(result.reversed, 0);
        QCOMPARE(result.reports.size(), 1);
        QVERIFY(result.reports.at(0).contains(a + "/one.txt"));
        QVERIFY(!step.items.at(0).undone);
        QCOMPARE(readFile(a + "/one.txt"), QStringLiteral("in the way"));
        QCOMPARE(readFile(b + "/one.txt"), QStringLiteral("moved bytes"));
    }

    // The original folder is gone since (a merged move's emptied shell):
    // the executor makes it, and the file comes back inside it.
    {
        writeFile(b + "/one.txt", "moved bytes");
        UndoJournal journal;
        pushOne(journal, QStringLiteral("Move"), StepKind::Move,
                UndoJournal::Record::moved(a + "/shell/one.txt", b + "/one.txt"));
        Progress progress;
        UndoJournal::Step step = journal.stepForUndo();
        const UndoJournal::Result result = journal.reverse(step, progress);
        QCOMPARE(result.reports, QStringList());
        QCOMPARE(result.reversed, 1);
        QCOMPARE(readFile(a + "/shell/one.txt"), QStringLiteral("moved bytes"));
    }
}

// A blocked item is reported, the rest of the step goes on, and the step
// keeps every record so Undo can be pressed again. In the variants: a
// trashed item gone from the Trash; the Trash refusing a copy (D5); and the
// half-undone copy step whose retry reads what is left from the records.
void TestUndoJournal::anItemThatCannotBeUndoneIsReportedAndTheStepCanBeRetried()
{
    QTemporaryDir root;
    const QString a = root.path() + "/a";
    const QString b = root.path() + "/b";
    const QString trash = root.path() + "/Trash";
    makeFolder(a);
    makeFolder(b);
    makeFolder(trash);

    // Two moves; the first one's way is taken.
    {
        writeFile(b + "/one.txt", "one");
        writeFile(b + "/two.txt", "two");
        writeFile(a + "/one.txt", "in the way");
        UndoJournal journal;
        journal.pushStep(QStringLiteral("Move"), StepKind::Move,
                         {UndoJournal::Record::moved(a + "/one.txt", b + "/one.txt"),
                          UndoJournal::Record::moved(a + "/two.txt", b + "/two.txt")});
        Progress progress;
        UndoJournal::Step step = journal.stepForUndo();
        const UndoJournal::Result result = journal.reverse(step, progress);
        // The blocked item is reported, the other is reversed and marked.
        QCOMPARE(result.reports.size(), 1);
        QVERIFY(result.reports.at(0).contains(a + "/one.txt"));
        QCOMPARE(result.reversed, 1);
        // The step keeps BOTH records; only the second is marked.
        QCOMPARE(step.items.size(), 2);
        QVERIFY(!step.items.at(0).undone);
        QVERIFY(step.items.at(1).undone);
        // A partial undo makes no redo entry.
        journal.commitUndo(step);
        QVERIFY(journal.canUndo());
        QVERIFY(!journal.canRedo());

        // The obstacle cleared, Undo finishes the step: the retry works on
        // the unmarked record alone.
        QVERIFY(QFile::remove(a + "/one.txt"));
        step = journal.stepForUndo();
        const UndoJournal::Result retry = journal.reverse(step, progress);
        QCOMPARE(retry.reports, QStringList());
        QCOMPARE(retry.reversed, 1);
        QVERIFY(step.items.at(0).undone);
        journal.commitUndo(step);
        QVERIFY(!journal.canUndo());
        QVERIFY(journal.canRedo());
    }

    // A variant: the trashed item is no longer in the Trash.
    {
        UndoJournal journal;
        pushOne(journal, QStringLiteral("Trash"), StepKind::Trash,
                UndoJournal::Record::trashed(a + "/gone.txt", trash + "/gone.txt"));
        Progress progress;
        UndoJournal::Step step = journal.stepForUndo();
        const UndoJournal::Result result = journal.reverse(step, progress);
        QCOMPARE(result.reversed, 0);
        QCOMPARE(result.reports.size(), 1);
        QVERIFY(result.reports.at(0).contains(trash + "/gone.txt"));
        QVERIFY(!step.items.at(0).undone);
    }

    // A variant, D5: the Trash refuses the copy (here: it is not there to
    // be moved), the item fails and is reported, nothing is deleted.
    {
        UndoJournal journal;
        pushOne(journal, QStringLiteral("Copying"), StepKind::Copy,
                UndoJournal::Record::copied(a + "/source.txt", b + "/not-there.txt"));
        Progress progress;
        UndoJournal::Step step = journal.stepForUndo();
        const UndoJournal::Result result = journal.reverse(step, progress);
        QCOMPARE(result.reversed, 0);
        QCOMPARE(result.reports.size(), 1);
        QVERIFY(result.reports.at(0).contains(b + "/not-there.txt"));
        QVERIFY(!step.items.at(0).undone);
        QVERIFY(step.items.at(0).c.isEmpty());
    }

    // The D5 mix: a half-undone copy step — the copy already sits in the
    // fake Trash (the record marked, `c` filled), the created folders still
    // there. The retry skips the marked record and removes the empty
    // folders, the inner one first.
    {
        writeFile(a + "/copied.txt", "the copy's bytes");
        QVERIFY(QFile::rename(a + "/copied.txt", trash + "/copied.txt"));
        makeFolder(b + "/made/inner");
        makeFolder(b + "/second");
        UndoJournal::Record copy = UndoJournal::Record::copied(a + "/copied.txt", b + "/copied.txt");
        copy.c = trash + "/copied.txt";
        copy.undone = true;
        UndoJournal journal;
        journal.pushStep(QStringLiteral("Copying"), StepKind::Copy,
                         {copy, UndoJournal::Record::created(b + "/made"),
                          UndoJournal::Record::created(b + "/made/inner"),
                          UndoJournal::Record::created(b + "/second")});
        Progress progress;
        UndoJournal::Step step = journal.stepForUndo();
        const UndoJournal::Result result = journal.reverse(step, progress);
        QCOMPARE(result.reports, QStringList());
        QCOMPARE(result.reversed, 3);
        QVERIFY(!QFileInfo::exists(b + "/made"));
        QVERIFY(!QFileInfo::exists(b + "/second"));
        // The marked record was skipped: the copy stays in the fake Trash.
        QVERIFY(QFileInfo::exists(trash + "/copied.txt"));
        QCOMPARE(readFile(trash + "/copied.txt"), QStringLiteral("the copy's bytes"));
        QVERIFY(step.items.at(0).undone);
    }
}

// A step finished by a retry is re-applied whole: Redo re-applies every
// record, not only the ones the last pass touched, and clears the marks.
void TestUndoJournal::aPartialUndoThenRedoReappliesBothRecords()
{
    QTemporaryDir root;
    const QString a = root.path() + "/a";
    const QString b = root.path() + "/b";
    makeFolder(a);
    makeFolder(b);
    writeFile(b + "/one.txt", "one");
    writeFile(b + "/two.txt", "two");
    writeFile(a + "/one.txt", "in the way");
    UndoJournal journal;
    journal.pushStep(QStringLiteral("Move"), StepKind::Move,
                     {UndoJournal::Record::moved(a + "/one.txt", b + "/one.txt"),
                      UndoJournal::Record::moved(a + "/two.txt", b + "/two.txt")});
    Progress progress;

    // The first undo marks only the second record.
    UndoJournal::Step step = journal.stepForUndo();
    UndoJournal::Result result = journal.reverse(step, progress);
    QCOMPARE(result.reversed, 1);
    journal.commitUndo(step);
    QVERIFY(journal.canUndo());
    QVERIFY(!journal.canRedo());

    // The retry finishes the step, which then moves whole to the redo side.
    QVERIFY(QFile::remove(a + "/one.txt"));
    step = journal.stepForUndo();
    result = journal.reverse(step, progress);
    QCOMPARE(result.reversed, 1);
    journal.commitUndo(step);
    QVERIFY(!journal.canUndo());
    QVERIFY(journal.canRedo());

    // Redo re-applies BOTH records and clears both marks.
    step = journal.stepForRedo();
    result = journal.reapply(step, progress);
    QCOMPARE(result.reports, QStringList());
    QCOMPARE(result.reversed, 2);
    QVERIFY(!step.items.at(0).undone);
    QVERIFY(!step.items.at(1).undone);
    QCOMPARE(readFile(b + "/one.txt"), QStringLiteral("one"));
    QCOMPARE(readFile(b + "/two.txt"), QStringLiteral("two"));
    QVERIFY(!QFileInfo::exists(a + "/one.txt"));
    QVERIFY(!QFileInfo::exists(a + "/two.txt"));
    journal.commitRedo(step);
    QVERIFY(journal.canUndo());
    QVERIFY(!journal.canRedo());
}

// A pass that reverses nothing drops the step, so the next Undo reaches the
// step under it; no redo entry is made (D8).
void TestUndoJournal::aStepThatReversesNothingIsDropped()
{
    QTemporaryDir root;
    const QString a = root.path() + "/a";
    const QString trash = root.path() + "/Trash";
    makeFolder(a);
    makeFolder(trash);
    writeFile(a + "/kept.txt", "kept");
    // The older step's item is where its record says the Trash put it.
    QVERIFY(QFile::rename(a + "/kept.txt", trash + "/kept.txt"));

    UndoJournal journal;
    pushOne(journal, QStringLiteral("Trash"), StepKind::Trash,
            UndoJournal::Record::trashed(a + "/kept.txt", trash + "/kept.txt"));
    // The newest step is dead: its item is gone from the Trash for good.
    pushOne(journal, QStringLiteral("Trash"), StepKind::Trash,
            UndoJournal::Record::trashed(a + "/gone.txt", trash + "/gone.txt"));

    Progress progress;
    UndoJournal::Step step = journal.stepForUndo();
    const UndoJournal::Result result = journal.reverse(step, progress);
    QCOMPARE(result.reversed, 0);
    QCOMPARE(result.reports.size(), 1);
    // The reports told, the step is dropped with no redo entry.
    journal.commitSkipped();
    QVERIFY(!journal.canRedo());
    // The next Undo reaches the step under it, and it undoes.
    QCOMPARE(journal.stepForUndo().title, QStringLiteral("Trash"));
    step = journal.stepForUndo();
    const UndoJournal::Result second = journal.reverse(step, progress);
    QCOMPARE(second.reports, QStringList());
    QCOMPARE(second.reversed, 1);
    QVERIFY(QFileInfo::exists(a + "/kept.txt"));
}

// A step marked not undoable is skipped, not a block: it is said so, it is
// taken off the history with no redo entry, and the next Undo reaches the
// step under it (D6).
void TestUndoJournal::aMarkedStepIsSkippedAndSaidSo()
{
    QTemporaryDir root;
    const QString a = root.path() + "/a";
    makeFolder(a);
    writeFile(a + "/one.txt", "one");

    UndoJournal journal;
    pushOne(journal, QStringLiteral("Trash"), StepKind::Trash,
            UndoJournal::Record::trashed(a + "/one.txt", root.path() + "/Trash/one.txt"));
    pushOne(journal, QStringLiteral("Delete"), StepKind::Other,
            UndoJournal::Record::notUndoable(
                    QStringLiteral("the old file could not be moved to the Trash")));
    QVERIFY(!journal.stepForUndo().undoable);
    // The text still names the step it would skip.
    QCOMPARE(journal.undoText(), QStringLiteral("Undo Delete"));

    Progress progress;
    // The skip runs no reversal: the marked step is dropped as it is.
    UndoJournal::Step step = journal.stepForUndo();
    QVERIFY(!step.undoable);
    journal.commitSkipped();
    QVERIFY(!journal.canRedo());
    // The next Undo reaches the step under it, and the item comes back.
    step = journal.stepForUndo();
    QVERIFY(step.undoable);
    makeFolder(root.path() + "/Trash");
    QVERIFY(QFile::rename(a + "/one.txt", root.path() + "/Trash/one.txt"));
    const UndoJournal::Result result = journal.reverse(step, progress);
    QCOMPARE(result.reports, QStringList());
    QCOMPARE(result.reversed, 1);
    QVERIFY(QFileInfo::exists(a + "/one.txt"));
}

// Undo never overwrites: a restore onto a taken path fails for that item,
// and the file that is there keeps its bytes.
void TestUndoJournal::undoNeverOverwrites()
{
    QTemporaryDir root;
    const QString a = root.path() + "/a";
    const QString trash = root.path() + "/Trash";
    makeFolder(a);
    makeFolder(trash);
    // The original sits in the fake Trash; a newer file took its name.
    writeFile(trash + "/one.txt", "the original bytes");
    writeFile(a + "/one.txt", "the newer bytes");

    UndoJournal journal;
    pushOne(journal, QStringLiteral("Trash"), StepKind::Trash,
            UndoJournal::Record::trashed(a + "/one.txt", trash + "/one.txt"));
    Progress progress;
    UndoJournal::Step step = journal.stepForUndo();
    const UndoJournal::Result result = journal.reverse(step, progress);
    QCOMPARE(result.reversed, 0);
    QCOMPARE(result.reports.size(), 1);
    QVERIFY(result.reports.at(0).contains(a + "/one.txt"));
    QVERIFY(!step.items.at(0).undone);
    // The newer file is untouched, and the original stays in the Trash.
    QCOMPARE(readFile(a + "/one.txt"), QStringLiteral("the newer bytes"));
    QCOMPARE(readFile(trash + "/one.txt"), QStringLiteral("the original bytes"));
    // The record is kept for a retry.
    journal.commitUndo(step);
    QVERIFY(journal.canUndo());
    QVERIFY(!journal.canRedo());
}

// Nothing protected is removed: the executor refuses with the engine's own
// words, and the item stays.
void TestUndoJournal::nothingProtectedIsRemoved()
{
    QTemporaryDir root;
    const QString home = root.path() + "/home";
    makeFolder(home);

    UndoJournal journal;
    journal.setHome(home);
    pushOne(journal, QStringLiteral("New folder"), StepKind::NewFolder,
            UndoJournal::Record::created(home));
    Progress progress;
    UndoJournal::Step step = journal.stepForUndo();
    const UndoJournal::Result result = journal.reverse(step, progress);
    QCOMPARE(result.reversed, 0);
    QCOMPARE(result.reports.size(), 1);
    QVERIFY(result.reports.at(0).contains(QStringLiteral("never deleted")));
    QVERIFY(result.reports.at(0).contains(home));
    QVERIFY(!step.items.at(0).undone);
    QVERIFY(QFileInfo::exists(home));
}

QTEST_MAIN(TestUndoJournal)
#include "undojournal.moc"
