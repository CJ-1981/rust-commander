#include <QDateTime>
#include <QDirIterator>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTest>

#include <optional>

#include "helpers.h"
#include "ops/FileOps.h"
#include "ops/UndoJournal.h"

#include <algorithm>
#include <filesystem>
#ifdef Q_OS_MACOS
#include <sys/xattr.h>
#endif

namespace {

// Answers overwrite questions from a script, and keeps count. A plain
// Existing in the script converts to an answer without a name.
class Answers : public FileOps::OverwritePrompt {
public:
    FileOps::Answer ask(const QString &target) override
    {
        ++asked;
        targets.append(target);
        if (script.isEmpty()) {
            return FileOps::Existing::Cancel;
        }
        return script.takeFirst();
    }
    // Whether the job can ask again, as the engine said at each question.
    FileOps::Answer ask(const QString &target, bool canAskAgain) override
    {
        askedAgain.append(canAskAgain);
        return ask(target);
    }
    QList<bool> askedAgain;
    FileOps::Existing askMerge(const QString &folder) override
    {
        mergeTargets.append(folder);
        return merge.isEmpty() ? FileOps::Existing::Cancel : merge.takeFirst();
    }

    QList<FileOps::Answer> script;
    QList<FileOps::Existing> merge;
    QStringList targets;
    QStringList mergeTargets;
    int asked = 0;
};

// Records progress; can be told to stop after a number of reports.
class Recorder : public FileOps::Progress {
public:
    bool tick(qint64 done, qint64 total, const QString &current) override
    {
        ++ticks;
        neverWentBack = neverWentBack && done >= lastDone;
        lastDone = done;
        lastTotal = total;
        lastCurrent = current;
        return !stopAfter || ticks < *stopAfter;
    }

    // The same report with the raw bytes, recorded beside the units.
    bool tick(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
              const QString &current) override
    {
        bytesNeverWentBack = bytesNeverWentBack && bytesDone >= lastBytesDone;
        if (firstBytes) {
            firstBytesDone = bytesDone;
            firstBytes = false;
        }
        lastBytesDone = bytesDone;
        lastBytesTotal = bytesTotal;
        return tick(done, total, current);
    }

    int ticks = 0;
    qint64 lastDone = -1;
    qint64 lastTotal = 0;
    QString lastCurrent;
    bool neverWentBack = true;
    std::optional<int> stopAfter;

    qint64 firstBytesDone = -1;
    qint64 lastBytesDone = -1;
    qint64 lastBytesTotal = -1;
    bool bytesNeverWentBack = true;
    bool firstBytes = true;
};

// A source folder with a.txt (3 bytes), sub/b.txt (4) and sub/deep/c.txt (5),
// next to an empty destination folder. 17 units of work in all: 12 bytes,
// 3 files and 2 folders.
struct Folders {
    explicit Folders(const QTemporaryDir &root)
        : source(root.path() + "/src")
        , target(root.path() + "/dst")
    {
        makeFolder(source + "/sub/deep");
        makeFolder(target);
        writeFile(source + "/a.txt", "aaa");
        writeFile(source + "/sub/b.txt", "bbbb");
        writeFile(source + "/sub/deep/c.txt", "ccccc");
    }

    QString source;
    QString target;
};

constexpr qint64 kWork = 17;

// The undo pass reports once per record and never stops.
class UndoProgress : public FileOps::Progress {
    bool tick(qint64, qint64, const QString &) override { return true; }
};

// The recorder the undo tests attach: it keeps every record in the order the
// work did them, and the step they make is pushed into a journal for undo.
class JournalRecorder : public FileOps::Recorder {
public:
    void trashed(const QString &original, const QString &inTrash) override
    {
        records.append(UndoJournal::Record::trashed(original, inTrash));
    }
    void copied(const QString &from, const QString &to) override
    {
        records.append(UndoJournal::Record::copied(from, to));
    }
    void moved(const QString &from, const QString &to) override
    {
        records.append(UndoJournal::Record::moved(from, to));
    }
    void renamed(const QString &path, const QString &oldName, const QString &newName) override
    {
        records.append(UndoJournal::Record::renamed(path, oldName, newName));
    }
    void created(const QString &path) override
    {
        records.append(UndoJournal::Record::created(path));
    }
    void notUndoable(const QString &why) override
    {
        records.append(UndoJournal::Record::notUndoable(why));
    }

    QList<UndoJournal::Record> records;
};

// One undo press, the way the window drives it: the records pushed as one
// step, reversed, the outcome committed to the history.
struct UndoOnce {
    UndoJournal::Result result;
    UndoJournal::Step step;  // the marks and the trash paths the pass left
};

UndoOnce undoOnce(QList<UndoJournal::Record> records, UndoJournal::Step::Kind kind,
                  UndoJournal &journal)
{
    journal.pushStep(QStringLiteral("Test"), kind, std::move(records));
    UndoOnce once;
    once.step = journal.stepForUndo();
    UndoProgress progress;
    once.result = journal.reverse(once.step, progress);
    journal.commitUndo(once.step);
    return once;
}

// The copies a test sent to the Trash come back out of it: nothing named
// like a test file stays there. False when the Trash refused a removal.
bool takeOutOfTheTrash(const QList<UndoJournal::Record> &records)
{
    bool all = true;
    for (const UndoJournal::Record &record : records) {
        if (!record.c.isEmpty() && QFileInfo::exists(record.c)) {
            all = QFile::remove(record.c) && all;
        }
    }
    return all;
}

}  // namespace

class TestFileOps : public QObject {
    Q_OBJECT

private slots:
    void copiesFilesAndFolders();
    void mergesIntoAFolderOfTheSameName();
    void overwriteChoices();
    void aFolderIsNotCopiedIntoItself();
    void movingOnTheSameVolumeIsARename();
    void movingOntoAnotherVolumeCopies();
    void movingIntoAFolderOfTheSameName();
    void removeDeletesForGood();
    void someFoldersAreNeverDeleted();
    void trash();
    void quickOperations();
    void namesAreChecked();
    void largeFilesAreCopiedInPiecesAndCanBeStopped();
    void tickCarriesTheBytesAlongsideTheUnits();
    void sizes();
    void linksAreCopiedAsLinks();

    // ---- added by the reviewer; each asserts the behaviour a user expects ----
    void reviewCrossVolumeMoveKeepsWhatWasSkipped();
    void reviewStopKeepsSomethingOfAFolderBeingRemoved();
    void reviewGuardSeesTheHomeFolderThroughAFirmlink();
    void reviewAFolderIsNotCopiedIntoItselfThroughAnAlias();
    void reviewAFolderIsNotCopiedIntoItselfThroughAnotherCase();
    void reviewMoveOntoASymlinkedFolderAsksLikeCopy();
    void reviewAMissingSourceDoesNotRemoveItsTarget();
    void reviewBothCopyWaysKeepWhatAFileHasBesidesItsBytes();

    // ---- SPEC-CLASH-001: the Keep both answer and the name it writes ----
    void keepBothWritesTheNextFreeName();
    void keepBothPutsAFolderBesideAFileOfTheSameName();
    void keepBothNamesADotfileWhole();
    void aCaseOnlyDifferenceCountsAsTaken();
    void keepBothSkipsNumbersThatAreTaken();
    void replaceAllStillOverwritesAfterItIsChosen();

    // ---- SPEC-CLASH-001: the Rename answer and the name it carries ----
    void renameWritesTheTypedName();
    void aCancelAfterARenameWritesNothing();
    void theEngineReasksWhenTheNameIsTakenInBetween();
    void theEngineFailsAfterThreeReasks();

    // ---- SPEC-CLASH-001: the folder question ----
    void mergeOnCopyIsAskedOnceAndMerges();
    void mergeOnMoveLeavesSkippedFilesBehind();
    void replaceOnCopyRemovesTheDestinationFirst();
    void replaceOnMoveMovesTheFolderInWhole();
    void skipLeavesBothSidesAlone();
    void cancelInTheFolderQuestionStopsTheJob();
    void deeperFoldersMergeSilently();
    void aSymlinkAtTheNameIsAskedTheOldWay();
    void anAllAnswerReplacesOrSkipsTheFolderWithoutAsking();
    // ---- a single plain file is not offered the "all" answers ----
    void aSingleFileIsAskedWithoutAll();
    void severalFilesAreAskedWithAll();
    void aSingleFolderIsAskedWithAll();

    // ---- SPEC-UNDO-001: the recorder, the Trash-first replace, the trash fix ----
    void theRecorderSeesEveryItemAndTheNameActuallyWritten();
    void undoOfACopySendsTheCopiesToTheTrashAndNothingElse();
    void undoOfACopiedFolderSendsOnlyWhatTheCopyMadeToTheTrash();
    void aReplacedFileIsBackAfterOneUndoPress();
    void aReplacedFolderIsBackAfterOneUndoPress();
    void undoOfATrashPutsTheFilesBack();
    void aCrossVolumeMoveRecordsOneMovedRecord();
};

void TestFileOps::copiesFilesAndFolders()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;
    FileOps::Totals totals;

    // A date to see whether it is kept.
    const QDateTime stamp(QDate(2021, 5, 6), QTime(7, 8, 9));
    setModified(f.source + "/sub/deep/c.txt", stamp);
    setModified(f.source + "/a.txt", stamp);

    QVERIFY(FileOps::copy({f.source + "/a.txt", f.source + "/sub"}, f.target, answers, progress,
                          &error, &totals));
    QCOMPARE(error, QString());
    QCOMPARE(answers.asked, 0);

    QCOMPARE(readFile(f.target + "/a.txt"), QString("aaa"));
    QCOMPARE(readFile(f.target + "/sub/b.txt"), QString("bbbb"));
    QCOMPARE(readFile(f.target + "/sub/deep/c.txt"), QString("ccccc"));
    // The sources stay.
    QCOMPARE(readFile(f.source + "/a.txt"), QString("aaa"));
    QVERIFY(QFileInfo::exists(f.source + "/sub/deep/c.txt"));

    QCOMPARE(totals.files, 3);
    QCOMPARE(totals.folders, 2);
    QCOMPARE(totals.bytes, 12);
    QCOMPARE(progress.lastTotal, kWork);
    QCOMPARE(progress.lastDone, kWork);
    QVERIFY(progress.neverWentBack);
    QVERIFY(progress.ticks >= 6);

    QCOMPARE(QFileInfo(f.target + "/sub/deep/c.txt").lastModified(), stamp);
    QCOMPARE(QFileInfo(f.target + "/a.txt").lastModified(), stamp);
}

void TestFileOps::mergesIntoAFolderOfTheSameName()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;
    makeFolder(f.target + "/sub");
    writeFile(f.target + "/sub/b.txt", "different");
    writeFile(f.target + "/sub/d.txt", "keep");

    // b.txt exists already: skipped, so it stays as it is. The folder itself
    // is answered Merge: the question for the job's own items.
    answers.merge = {FileOps::Existing::Merge};
    answers.script = {FileOps::Existing::Skip};
    QVERIFY(FileOps::copy({f.source + "/sub"}, f.target, answers, progress, &error));
    QCOMPARE(answers.asked, 1);
    // The question names the file as the system writes paths there.
    QCOMPARE(answers.targets.size(), 1);
    QCOMPARE(QDir::fromNativeSeparators(answers.targets.value(0)),
             f.target + "/sub/b.txt");
    QCOMPARE(readFile(f.target + "/sub/b.txt"), QString("different"));
    QCOMPARE(readFile(f.target + "/sub/d.txt"), QString("keep"));
    QCOMPARE(readFile(f.target + "/sub/deep/c.txt"), QString("ccccc"));

    // Overwritten: replaced by the source. c.txt is asked about as well now.
    writeFile(f.source + "/sub/b.txt", "the new one");
    answers = Answers();
    answers.merge = {FileOps::Existing::Merge};
    answers.script = {FileOps::Existing::Overwrite, FileOps::Existing::Overwrite};
    QVERIFY(FileOps::copy({f.source + "/sub"}, f.target, answers, progress, &error));
    QCOMPARE(answers.asked, 2);
    QCOMPARE(error, QString());
    QCOMPARE(readFile(f.target + "/sub/b.txt"), QString("the new one"));
    QCOMPARE(readFile(f.target + "/sub/d.txt"), QString("keep"));
    // The names come back as the system writes paths there.
    const bool bWasAskedAbout = std::any_of(answers.targets.cbegin(), answers.targets.cend(),
                                            [&](const QString &asked) {
                                                return QDir::fromNativeSeparators(asked)
                                                       == f.target + "/sub/b.txt";
                                            });
    QVERIFY(bWasAskedAbout);
}

void TestFileOps::overwriteChoices()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;
    for (const QString &name : {"f1", "f2", "f3"}) {
        writeFile(f.source + "/" + name, "new");
        writeFile(f.target + "/" + name, "old");
    }
    const QStringList all = {f.source + "/f1", f.source + "/f2", f.source + "/f3"};

    // Asked once, then "all" applies to the rest.
    answers.script = {FileOps::Existing::OverwriteAll};
    QVERIFY(FileOps::copy(all, f.target, answers, progress, &error));
    QCOMPARE(answers.asked, 1);
    for (const QString &name : {"f1", "f2", "f3"}) {
        QCOMPARE(readFile(f.target + "/" + name), QString("new"));
    }

    answers = Answers();
    answers.script = {FileOps::Existing::SkipAll};
    QVERIFY(FileOps::copy(all, f.target, answers, progress, &error));
    QCOMPARE(answers.asked, 1);

    // Cancel stops the work; what was done stays done, the rest is untouched.
    writeFile(f.source + "/f3", "latest");
    answers = Answers();
    answers.script = {FileOps::Existing::Cancel};
    QVERIFY(!FileOps::copy(all, f.target, answers, progress, &error));
    QCOMPARE(answers.asked, 1);
    QCOMPARE(error, QString());
    QCOMPARE(readFile(f.target + "/f3"), QString("new"));

    // A file in place of a folder is asked about too.
    answers = Answers();
    writeFile(f.target + "/sub", "in the way");
    answers.script = {FileOps::Existing::Overwrite};
    QVERIFY(FileOps::copy({f.source + "/sub"}, f.target, answers, progress, &error));
    QVERIFY(QFileInfo(f.target + "/sub").isDir());
}

void TestFileOps::aFolderIsNotCopiedIntoItself()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;

    QVERIFY(!FileOps::copy({f.source + "/sub"}, f.source + "/sub", answers, progress, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!QFileInfo::exists(f.source + "/sub/sub"));

    // Onto itself: there is nothing to do, which is not an error.
    QVERIFY(FileOps::copy({f.source + "/a.txt"}, f.source, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(readFile(f.source + "/a.txt"), QString("aaa"));
    QVERIFY(!FileOps::move({f.source + "/sub"}, f.source + "/sub", answers, progress, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(QFileInfo::exists(f.source + "/sub/b.txt"));
}

void TestFileOps::movingOnTheSameVolumeIsARename()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;
    FileOps::Totals totals;
    const QDateTime stamp(QDate(2019, 12, 31), QTime(23, 59, 58));
    setModified(f.source + "/a.txt", stamp);

    QVERIFY(FileOps::move({f.source + "/a.txt", f.source + "/sub"}, f.target, answers, progress,
                          &error, &totals));
    QCOMPARE(error, QString());
    QCOMPARE(answers.asked, 0);

    QVERIFY(!QFileInfo::exists(f.source + "/a.txt"));
    QVERIFY(!QFileInfo::exists(f.source + "/sub"));
    QCOMPARE(readFile(f.target + "/a.txt"), QString("aaa"));
    QCOMPARE(readFile(f.target + "/sub/deep/c.txt"), QString("ccccc"));
    // A rename keeps the file's date.
    QCOMPARE(QFileInfo(f.target + "/a.txt").lastModified(), stamp);
    // a.txt, b.txt and deep/c.txt; sub and deep.
    QCOMPARE(totals.files, 3);
    QCOMPARE(totals.folders, 2);
    QCOMPARE(totals.bytes, 12);
    QCOMPARE(progress.lastDone, kWork);
    QCOMPARE(progress.lastTotal, kWork);
}

void TestFileOps::movingOntoAnotherVolumeCopies()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;
    const QDateTime stamp(QDate(2018, 2, 3), QTime(4, 5, 6));
    setModified(f.source + "/sub/deep/c.txt", stamp);

    // Without renaming, the way a move onto another volume has to be done.
    QVERIFY(FileOps::move({f.source + "/a.txt", f.source + "/sub"}, f.target, answers, progress,
                          &error, nullptr, FileOps::MoveOptions{.renameOnSameVolume = false}));
    QCOMPARE(error, QString());
    QVERIFY(!QFileInfo::exists(f.source + "/a.txt"));
    QVERIFY(!QFileInfo::exists(f.source + "/sub"));
    QCOMPARE(readFile(f.target + "/a.txt"), QString("aaa"));
    QCOMPARE(readFile(f.target + "/sub/b.txt"), QString("bbbb"));
    QCOMPARE(readFile(f.target + "/sub/deep/c.txt"), QString("ccccc"));
    QCOMPARE(QFileInfo(f.target + "/sub/deep/c.txt").lastModified(), stamp);
    QCOMPARE(progress.lastDone, kWork);
}

void TestFileOps::movingIntoAFolderOfTheSameName()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;
    makeFolder(f.target + "/sub");
    writeFile(f.target + "/sub/b.txt", "stays");

    // b.txt is skipped: it and the folder it is in stay where they are. The
    // folder itself is answered Merge, as in the copy.
    answers.merge = {FileOps::Existing::Merge};
    answers.script = {FileOps::Existing::Skip};
    QVERIFY(FileOps::move({f.source + "/sub"}, f.target, answers, progress, &error));
    QCOMPARE(answers.asked, 1);
    QVERIFY(QFileInfo::exists(f.source + "/sub/b.txt"));
    QVERIFY(QFileInfo::exists(f.source + "/sub"));
    QVERIFY(!QFileInfo::exists(f.source + "/sub/deep"));
    QCOMPARE(readFile(f.target + "/sub/b.txt"), QString("stays"));
    QCOMPARE(readFile(f.target + "/sub/deep/c.txt"), QString("ccccc"));

    // Overwritten: the folder is moved whole, and the source is gone.
    answers = Answers();
    // The folder question is answered Merge: the folder is moved over as the
    // contents go in, as it was before the question existed.
    answers.merge = {FileOps::Existing::Merge};
    answers.script = {FileOps::Existing::Overwrite};
    QVERIFY(FileOps::move({f.source + "/sub"}, f.target, answers, progress, &error));
    QVERIFY(!QFileInfo::exists(f.source + "/sub"));
    QCOMPARE(readFile(f.target + "/sub/b.txt"), QString("bbbb"));
}

void TestFileOps::removeDeletesForGood()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    QString error;
    FileOps::Totals totals;

    QVERIFY(FileOps::remove({f.source + "/a.txt", f.source + "/sub"}, progress, &error, &totals));
    QCOMPARE(error, QString());
    QVERIFY(!QFileInfo::exists(f.source + "/a.txt"));
    QVERIFY(!QFileInfo::exists(f.source + "/sub"));
    QVERIFY(QFileInfo::exists(f.target));
    QCOMPARE(totals.files, 3);
    QCOMPARE(totals.folders, 2);
    QCOMPARE(progress.lastDone, kWork);

    // Stopped before anything happened.
    progress = Recorder();
    progress.stopAfter = 1;
    writeFile(f.target + "/keep", "k");
    QVERIFY(!FileOps::remove({f.target + "/keep"}, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(readFile(f.target + "/keep"), QString("k"));
}

void TestFileOps::someFoldersAreNeverDeleted()
{
    // A folder stands in for the home folder, so that nothing real is ever at
    // risk if the guard should fail.
    QTemporaryDir root;
    const QString home = root.path() + "/home";
    const QString elsewhere = root.path() + "/elsewhere";
    QVERIFY(makeFolder(home + "/Documents"));
    QVERIFY(writeFile(home + "/Documents/letter.txt", "dear"));
    QVERIFY(makeFolder(elsewhere));

    // The home folder, the folders above it and the root of the volume.
    QVERIFY(FileOps::isProtected(home, home));
    QVERIFY(FileOps::isProtected(home + "/Documents/..", home));
    QVERIFY(FileOps::isProtected(root.path(), home));
    QVERIFY(FileOps::isProtected(QDir::rootPath(), home));
    // Inside the home folder is fine, and so is anywhere else.
    QVERIFY(!FileOps::isProtected(home + "/Documents", home));
    QVERIFY(!FileOps::isProtected(elsewhere, home));
    QVERIFY(!FileOps::isProtected(home + "/no-such-folder", home));
    // The real ones too; that is only a question, nothing is done to them.
    QVERIFY(FileOps::isProtected(QDir::homePath()));
    QVERIFY(FileOps::isProtected(QDir::rootPath()));

    Recorder progress;
    QString error;
    QVERIFY(!FileOps::remove({home}, progress, &error, nullptr, home));
    QVERIFY(!error.isEmpty());
    QVERIFY(!FileOps::remove({elsewhere, home + "/Documents"}, progress, &error, nullptr,
                             home + "/Documents"));
    QVERIFY(!error.isEmpty());
    QVERIFY(!FileOps::trash({home}, &error, nullptr, home));
    QVERIFY(!error.isEmpty());
    // Refused before any work was done.
    QCOMPARE(progress.ticks, 0);
    QCOMPARE(readFile(home + "/Documents/letter.txt"), QString("dear"));

    // The guard is all that keeps it: with another folder as the home, the
    // same call deletes it like anything else.
    QVERIFY(FileOps::remove({home}, progress, &error, nullptr, elsewhere));
    QVERIFY(!QFileInfo::exists(home));
}

void TestFileOps::trash()
{
    // This puts test files into the real Trash, so it only runs where that is
    // welcome; CI asks for it. The refusal to trash a protected folder is
    // tested in someFoldersAreNeverDeleted() without touching the Trash.
    if (qEnvironmentVariableIntValue("RC_TEST_TRASH") != 1) {
        QSKIP("set RC_TEST_TRASH=1 to put test files into the real Trash");
    }
    QTemporaryDir root;
    Folders f(root);
    FileOps::Totals totals;
    QString error;
    QVERIFY(FileOps::trash({f.source + "/a.txt", f.source + "/sub"}, &error, &totals));
    QCOMPARE(error, QString());
    QVERIFY(!QFileInfo::exists(f.source + "/a.txt"));
    QVERIFY(!QFileInfo::exists(f.source + "/sub"));
    QCOMPARE(totals.files, 1);
    QCOMPARE(totals.folders, 1);
    QCOMPARE(totals.bytes, 0);

    // What isn't there can't be trashed.
    QVERIFY(!FileOps::trash({f.source + "/a.txt"}, &error));
    QVERIFY(!error.isEmpty());
}

void TestFileOps::quickOperations()
{
    QTemporaryDir root;
    const QString dir = root.path();
    QString error;

    QVERIFY(FileOps::makeFolder(dir + "/new", &error));
    QVERIFY(QFileInfo(dir + "/new").isDir());
    QVERIFY(!FileOps::makeFolder(dir + "/new", &error));
    QVERIFY(!error.isEmpty());

    QVERIFY(FileOps::makeFile(dir + "/new/file.txt", &error));
    QCOMPARE(readFile(dir + "/new/file.txt"), QString());
    QVERIFY(!FileOps::makeFile(dir + "/new/file.txt", &error));

    QVERIFY(FileOps::rename(dir + "/new/file.txt", "renamed.md", &error));
    QVERIFY(QFileInfo::exists(dir + "/new/renamed.md"));
    QVERIFY(!QFileInfo::exists(dir + "/new/file.txt"));

    // Not onto a name that is taken, and not to a name that can't be used.
    writeFile(dir + "/new/taken", "t");
    QVERIFY(!FileOps::rename(dir + "/new/renamed.md", "taken", &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(!FileOps::rename(dir + "/new/renamed.md", "a/b", &error));
    QVERIFY(QFileInfo::exists(dir + "/new/renamed.md"));

    // Only the case of the name changes.
    writeFile(dir + "/new/Case.txt", "c");
    QVERIFY(FileOps::rename(dir + "/new/Case.txt", "CASE.TXT", &error));
    QVERIFY(QFileInfo::exists(dir + "/new/CASE.TXT"));
    QVERIFY(!FileOps::rename(dir + "/nope", "x", &error));
}

void TestFileOps::namesAreChecked()
{
    QString reason;
    QVERIFY(FileOps::isAllowedName("notes.txt", &reason));
    QCOMPARE(reason, QString());
    QVERIFY(FileOps::isAllowedName(QString::fromUtf8("한국어 파일.txt"), &reason));
    QVERIFY(FileOps::isAllowedName("auxiliary", &reason));  // not the AUX device
    QVERIFY(FileOps::isAllowedName("com10", &reason));
    QVERIFY(FileOps::isAllowedName("a.b.c", &reason));
    QVERIFY(FileOps::isAllowedName(".hidden", &reason));

    for (const QString &bad : {QString(), QString("."), QString(".."), QString("a/b"),
                               QString("a\\b"), QString("a:b"), QString("a?b"), QString("a*b"),
                               QString("a\"b"), QString("a<b"), QString("a|b"), QString("name."),
                               QString("name "), QString(" name"), QString("CON"),
                               QString("nul.txt"), QString("com1"), QString("LPT9.log")}) {
        QVERIFY2(!FileOps::isAllowedName(bad, &reason), qPrintable(bad));
        QVERIFY2(!reason.isEmpty(), qPrintable(bad));
    }
}

void TestFileOps::largeFilesAreCopiedInPiecesAndCanBeStopped()
{
    QTemporaryDir root;
    Folders f(root);
    QString error;
    Recorder progress;
    Answers answers;

    // Bigger than what is copied in one go.
    QByteArray data(9 * 1024 * 1024, Qt::Uninitialized);
    for (int i = 0; i < data.size(); ++i) {
        data[i] = char((i * 31 + (i >> 16)) & 0xff);
    }
    QVERIFY(writeFile(f.source + "/big.bin", data));

    // Stopped after a few reports: no half file is left behind.
    progress.stopAfter = 5;
    QVERIFY(!FileOps::copy({f.source + "/big.bin"}, f.target, answers, progress, &error));
    QCOMPARE(error, QString());
    QVERIFY(!QFileInfo::exists(f.target + "/big.bin"));
    QCOMPARE(QFileInfo(f.source + "/big.bin").size(), qint64(data.size()));

    // Through to the end: the same bytes, reported piece by piece.
    progress = Recorder();
    QVERIFY(FileOps::copy({f.source + "/big.bin"}, f.target, answers, progress, &error));
    QFile copy(f.target + "/big.bin");
    QVERIFY(copy.open(QIODevice::ReadOnly));
    QCOMPARE(copy.readAll(), data);
    QVERIFY(progress.ticks > 5);
    QVERIFY(progress.neverWentBack);
    QCOMPARE(progress.lastDone, qint64(data.size()) + 1);
    QCOMPARE(progress.lastTotal, qint64(data.size()) + 1);
}

// Every report carries the raw bytes beside the mixed unit count: they are
// what a speed and a time left can be computed from (SPEC-OPS-002). The
// mixed count keeps its meaning for the bar, the hold and the stop.
void TestFileOps::tickCarriesTheBytesAlongsideTheUnits()
{
    QTemporaryDir root;
    Folders f(root);
    QString error;
    Recorder progress;
    Answers answers;

    // One 32 MiB file: bigger than what is copied in one go, so its bytes
    // arrive in pieces. Sparse: the copy reads zeros.
    QFile source(f.source + "/big.bin");
    QVERIFY(source.open(QIODevice::WriteOnly));
    QVERIFY(source.resize(32 * 1024 * 1024));
    source.close();

    // A stopped copy reports the same way and leaves no partial file behind.
    Recorder stopped;
    stopped.stopAfter = 5;
    QVERIFY(!FileOps::copy({f.source + "/big.bin"}, f.target, answers, stopped, &error));
    QCOMPARE(error, QString());
    QVERIFY(!QFileInfo::exists(f.target + "/big.bin"));
    QVERIFY(stopped.lastBytesDone > 0);
    QVERIFY(stopped.lastBytesDone < qint64(32 * 1024 * 1024));
    QCOMPARE(stopped.lastBytesTotal, qint64(32 * 1024 * 1024));

    QVERIFY(FileOps::copy({f.source + "/big.bin"}, f.target, answers, progress, &error));
    QCOMPARE(error, QString());
    QVERIFY(progress.ticks > 1);
    // The bytes: the total is the file's size, and what is done rises to it.
    QCOMPARE(progress.firstBytesDone, 0);
    QCOMPARE(progress.lastBytesDone, qint64(32 * 1024 * 1024));
    QCOMPARE(progress.lastBytesTotal, qint64(32 * 1024 * 1024));
    QVERIFY(progress.bytesNeverWentBack);
    // The mixed count: the same size plus one unit for the file itself.
    QCOMPARE(progress.lastDone, qint64(32 * 1024 * 1024) + 1);
    QCOMPARE(progress.lastTotal, qint64(32 * 1024 * 1024) + 1);
}

void TestFileOps::sizes()
{
    QTemporaryDir root;
    Folders f(root);
    QCOMPARE(FileOps::sizeOf(f.source + "/a.txt"), 3);
    QCOMPARE(FileOps::sizeOf(f.source + "/sub"), 9);
    QCOMPARE(FileOps::sizeOf(f.source), 12);
    QCOMPARE(FileOps::sizeOf(f.source + "/nope"), 0);
}

void TestFileOps::linksAreCopiedAsLinks()
{
#ifndef Q_OS_UNIX
    QSKIP("links are not created the same way here");
#else
    QTemporaryDir root;
    Folders f(root);
    QString error;
    Recorder progress;
    Answers answers;
    QVERIFY(QFile::link(f.source + "/a.txt", f.source + "/link"));

    QVERIFY(FileOps::copy({f.source + "/link"}, f.target, answers, progress, &error));
    const QFileInfo copied(f.target + "/link");
    QVERIFY(copied.isSymLink());
    QCOMPARE(copied.symLinkTarget(), QFileInfo(f.source + "/link").symLinkTarget());
    // Not followed: the link has no size of its own, and what it points to doesn't count.
    QCOMPARE(FileOps::sizeOf(f.source + "/link"), 0);
    QCOMPARE(FileOps::sizeOf(f.source), 12);
#endif
}

// ---------------------------------------------------------------------------
// Reviewer's tests. They assert what a user would expect; a failure is the bug.
// ---------------------------------------------------------------------------

void TestFileOps::reviewCrossVolumeMoveKeepsWhatWasSkipped()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;
    makeFolder(f.target + "/sub");
    writeFile(f.target + "/sub/b.txt", "stays");

    // The move onto another volume: copy, then the source removed. The
    // folder question is answered Merge, so the move happens at all.
    answers.merge = {FileOps::Existing::Merge};
    answers.script = {FileOps::Existing::Skip};
    const bool ok = FileOps::move({f.source + "/sub"}, f.target, answers, progress, &error, nullptr,
                                  FileOps::MoveOptions{.renameOnSameVolume = false});
    qInfo() << "moved:" << ok << "error:" << error << "asked:" << answers.asked;
    // b.txt was skipped, as in the test with a rename: it must still be here.
    QVERIFY2(QFileInfo::exists(f.source + "/sub/b.txt"),
             "the file the user skipped is gone from the source");
    QCOMPARE(readFile(f.target + "/sub/b.txt"), QString("stays"));
}

void TestFileOps::reviewStopKeepsSomethingOfAFolderBeingRemoved()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    QString error;
    // The first report (before the work) goes through, the next one says stop.
    progress.stopAfter = 2;
    const bool ok = FileOps::remove({f.source + "/sub"}, progress, &error);
    qInfo() << "removed:" << ok << "error:" << error << "ticks:" << progress.ticks
            << "c.txt still there:" << QFileInfo::exists(f.source + "/sub/deep/c.txt");
    // Reported as stopped by the user (false, no error), so something must be left.
    QVERIFY2(QFileInfo::exists(f.source + "/sub"), "Stop was honoured on paper, but all is gone");
}

void TestFileOps::reviewGuardSeesTheHomeFolderThroughAFirmlink()
{
#ifndef Q_OS_MACOS
    QSKIP("firmlinks exist on macOS only");
#else
    // The Data volume is also reachable under /System/Volumes/Data; that is
    // where the home folder really is.
    const QString alias = QStringLiteral("/System/Volumes/Data") + QDir::homePath();
    if (!QFileInfo::exists(alias)) {
        QSKIP("no firmlink to the Data volume here");
    }
    std::error_code ec;
    const bool same = std::filesystem::equivalent(alias.toStdString(), QDir::homePath().toStdString(), ec);
    qInfo().noquote() << "canonical:" << QFileInfo(alias).canonicalFilePath()
                      << "| same folder as home:" << same << "| protected:" << FileOps::isProtected(alias);

    // That files can be removed through the firmlink, with a scratch file in a
    // temp folder (the temp folder is on the same volume).
    QTemporaryDir scratch;
    QVERIFY(scratch.isValid());
    const QString real = QFileInfo(scratch.path()).canonicalFilePath();
    const QString through = QStringLiteral("/System/Volumes/Data") + real + "/victim.txt";
    QVERIFY(writeFile(scratch.path() + "/victim.txt", "v"));
    QVERIFY(QFileInfo::exists(through));
    Recorder progress;
    QString error;
    QVERIFY(FileOps::remove({through}, progress, &error));
    QVERIFY(!QFileInfo::exists(scratch.path() + "/victim.txt"));

    // The home folder through the firmlink is the home folder.
    QVERIFY2(FileOps::isProtected(alias), qPrintable(QFileInfo(alias).canonicalFilePath()));
#endif
}

void TestFileOps::reviewAFolderIsNotCopiedIntoItselfThroughAnAlias()
{
#ifndef Q_OS_UNIX
    QSKIP("needs symbolic links");
#else
    auto count = [](const QString &folder) {
        int files = 0;
        QDirIterator it(folder, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext()) {
            it.next();
            ++files;
        }
        return files;
    };
    Recorder progress;
    Answers answers;
    QString error;

    // 1. The target folder is reached through a link to a folder inside the source.
    {
        QTemporaryDir root;
        const QString real = root.path() + "/real";
        QVERIFY(makeFolder(real + "/backup"));
        QVERIFY(makeFolder(real + "/projects/one"));
        QVERIFY(writeFile(real + "/projects/one/a.txt", "a"));
        QVERIFY(writeFile(real + "/b.txt", "b"));
        QVERIFY(QFile::link(real, root.path() + "/alias"));
        const bool ok = FileOps::copy({real}, root.path() + "/alias/backup", answers, progress, &error);
        qInfo() << "through a link: copied:" << ok << "error:" << error
                << "| files in the source tree before: 2, after:" << count(real);
        QVERIFY2(!ok && error.contains("into itself"), qPrintable(error));
        QCOMPARE(count(real), 2);
    }
#endif
}

static int reviewCountFiles(const QString &folder)
{
    int files = 0;
    QDirIterator it(folder, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        ++files;
    }
    return files;
}

void TestFileOps::reviewAFolderIsNotCopiedIntoItselfThroughAnotherCase()
{
    // The same, with the name in another case on a volume that ignores case
    // (the usual APFS volume, and every NTFS volume on Windows).
    Recorder progress;
    Answers answers;
    QString error;
    QTemporaryDir root;
    const QString real = root.path() + "/Docs";
    QVERIFY(makeFolder(real + "/backup"));
    QVERIFY(makeFolder(real + "/p1"));
    QVERIFY(makeFolder(real + "/p2"));
    QVERIFY(writeFile(real + "/backup/old.txt", "o"));
    QVERIFY(writeFile(real + "/p1/a.txt", "a"));
    QVERIFY(writeFile(real + "/p2/b.txt", "b"));
    QVERIFY(writeFile(real + "/c.txt", "c"));
    if (!QFileInfo::exists(root.path() + "/DOCS")) {
        QSKIP("the temp volume tells cases apart");
    }
    const int before = reviewCountFiles(real);
    const bool ok = FileOps::copy({real}, root.path() + "/DOCS/backup", answers, progress, &error);
    qInfo() << "through the case: copied:" << ok << "| error:" << error.left(120)
            << "| files in the source tree before:" << before << "after:" << reviewCountFiles(real);
    QVERIFY2(!ok && error.contains("into itself"), qPrintable(error.left(200)));
    QCOMPARE(reviewCountFiles(real), before);
}

void TestFileOps::reviewMoveOntoASymlinkedFolderAsksLikeCopy()
{
#ifndef Q_OS_UNIX
    QSKIP("needs symbolic links");
#else
    QTemporaryDir root;
    Folders f(root);
    const QString elsewhere = root.path() + "/elsewhere";
    QVERIFY(makeFolder(elsewhere));
    QVERIFY(QFile::link(elsewhere, f.target + "/sub"));  // dst/sub leads to elsewhere

    Recorder progress;
    Answers answers;
    QString error;
    // Copy: asks about dst/sub, as it is not a plain folder.
    const bool copied = FileOps::copy({f.source + "/sub"}, f.target, answers, progress, &error);
    qInfo() << "copy: asked" << answers.asked << "target" << answers.targets << "| done:" << copied
            << "| in elsewhere:" << QFileInfo::exists(elsewhere + "/deep");

    // Move: does it ask too?
    answers = Answers();
    progress = Recorder();
    const bool moved = FileOps::move({f.source + "/sub"}, f.target, answers, progress, &error);
    qInfo() << "move: asked" << answers.asked << "| done:" << moved << error
            << "| in elsewhere:" << QFileInfo::exists(elsewhere + "/deep")
            << "| source gone:" << !QFileInfo::exists(f.source + "/sub");
    // Nothing may end up behind a link without a word.
    QVERIFY2(!QFileInfo::exists(elsewhere + "/deep"), "the folder was moved through the link");
#endif
}

void TestFileOps::reviewAMissingSourceDoesNotRemoveItsTarget()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;

    // A selection from a listing that is out of date: a.txt was moved away
    // already (say by the job before it), and the target has it.
    QVERIFY(FileOps::move({f.source + "/a.txt"}, f.target, answers, progress, &error));
    QVERIFY(!QFileInfo::exists(f.source + "/a.txt"));

    // Asked about the target, "Replace" is answered.
    answers = Answers();
    progress = Recorder();
    answers.script = {FileOps::Existing::Overwrite};
    const bool moved = FileOps::move({f.source + "/a.txt"}, f.target, answers, progress, &error);
    qInfo() << "move of what isn't there: asked" << answers.asked << "| done:" << moved << "| error:"
            << error << "| target still there:" << QFileInfo::exists(f.target + "/a.txt");
    QVERIFY2(QFileInfo::exists(f.target + "/a.txt"),
             "the only copy of the file was deleted for good");

    // The same with a folder, and a copy.
    QVERIFY(FileOps::copy({f.source + "/sub"}, f.target, answers, progress, &error));
    QVERIFY(FileOps::remove({f.source + "/sub"}, progress, &error));
    answers = Answers();
    answers.script = {FileOps::Existing::Overwrite};
    FileOps::copy({f.source + "/sub"}, f.target, answers, progress, &error);
    qInfo() << "copy of what isn't there: asked" << answers.asked << "| c.txt in the target still there:"
            << QFileInfo::exists(f.target + "/sub/deep/c.txt");
    QVERIFY2(QFileInfo::exists(f.target + "/sub/deep/c.txt"),
             "the only copy of the folder was deleted for good");
}

// A file on macOS has more than its bytes: tags, Finder information, the
// quarantine mark. Kept by the copy in one go, and by the copy in pieces?
void TestFileOps::reviewBothCopyWaysKeepWhatAFileHasBesidesItsBytes()
{
#ifdef Q_OS_MACOS
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    QString error;
    QVERIFY(writeFile(f.source + "/small.bin", QByteArray(1000, 's')));
    QVERIFY(writeFile(f.source + "/big.bin", QByteArray(9 * 1024 * 1024, 'b')));
    const char *name = "com.example.review-tag";
    const QByteArray value("a tag");
    for (const char *file : {"/small.bin", "/big.bin"}) {
        const QByteArray path = (f.source + file).toLatin1();
        QVERIFY(setxattr(path.constData(), name, value.constData(), value.size(), 0, 0) == 0);
    }
    QVERIFY(FileOps::copy({f.source + "/small.bin", f.source + "/big.bin"}, f.target, answers, progress,
                          &error));
    char buffer[64];
    const auto tag = [&](const QString &path) -> int {
        return getxattr(path.toLatin1().constData(), name, buffer, sizeof(buffer), 0, 0);
    };
    QCOMPARE(tag(f.target + "/small.bin"), tag(f.source + "/small.bin"));
    QCOMPARE(tag(f.target + "/big.bin"), tag(f.source + "/big.bin"));
#endif
}

// ---------------------------------------------------------------------------
// SPEC-CLASH-001. Keep both: the new item is written under the next free
// numbered name in the target folder, nothing already there is touched, and
// no "all" answer is set.
// ---------------------------------------------------------------------------

// Two clashes in one job: the first Keep both writes "report 2.pdf", the
// second numbers up to "report 3.pdf", and a third clash is still asked
// about, since Keep both sets no "all" answer. The original is untouched.
void TestFileOps::keepBothWritesTheNextFreeName()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source + "/one");
    makeFolder(source + "/two");
    makeFolder(source + "/three");
    makeFolder(target);
    writeFile(source + "/one/report.pdf", "first");
    writeFile(source + "/two/report.pdf", "second");
    writeFile(source + "/three/report.pdf", "third");
    writeFile(target + "/report.pdf", "original");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::KeepBoth, FileOps::Existing::KeepBoth,
                      FileOps::Existing::KeepBoth};
    QVERIFY(FileOps::copy({source + "/one/report.pdf", source + "/two/report.pdf",
                           source + "/three/report.pdf"},
                          target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.asked, 3);
    // One target path per ask was recorded.
    QCOMPARE(answers.targets.size(), 3);
    QCOMPARE(readFile(target + "/report.pdf"), QString("original"));
    QCOMPARE(readFile(target + "/report 2.pdf"), QString("first"));
    QCOMPARE(readFile(target + "/report 3.pdf"), QString("second"));
    QCOMPARE(readFile(target + "/report 4.pdf"), QString("third"));
}

// A folder of the copy meets a FILE of the same name at the target: Keep
// both writes the folder beside the file, as "photos 2".
void TestFileOps::keepBothPutsAFolderBesideAFileOfTheSameName()
{
    QTemporaryDir root;
    const QString source = root.path() + "/photos";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/p1.txt", "one");
    writeFile(source + "/p2.txt", "two");
    writeFile(target + "/photos", "a file");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::KeepBoth};
    QVERIFY(FileOps::copy({source}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(readFile(target + "/photos"), QString("a file"));
    QCOMPARE(readFile(target + "/photos 2/p1.txt"), QString("one"));
    QCOMPARE(readFile(target + "/photos 2/p2.txt"), QString("two"));
}

// A name that starts with a dot and has no other dot has no extension to
// split: ".gitignore" is numbered whole, as ".gitignore 2".
void TestFileOps::keepBothNamesADotfileWhole()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/.gitignore", "new");
    writeFile(target + "/.gitignore", "old");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::KeepBoth};
    QVERIFY(FileOps::copy({source + "/.gitignore"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(readFile(target + "/.gitignore"), QString("old"));
    QCOMPARE(readFile(target + "/.gitignore 2"), QString("new"));
}

// Where the file system ignores case, REPORT.TXT clashes with report.txt:
// the question comes up, and Keep both writes "REPORT 2.TXT" beside it. On a
// file system that tells cases apart there is no clash and nothing to ask.
void TestFileOps::aCaseOnlyDifferenceCountsAsTaken()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/REPORT.TXT", "new");
    writeFile(target + "/report.txt", "old");
    if (!QFileInfo::exists(target + "/REPORT.TXT")) {
        QSKIP("the volume tells cases apart: a case-only difference is no clash here");
    }

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::KeepBoth};
    QVERIFY(FileOps::copy({source + "/REPORT.TXT"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(readFile(target + "/report.txt"), QString("old"));
    QCOMPARE(readFile(target + "/REPORT 2.TXT"), QString("new"));
}

// The first free number wins: "report 2.txt" is taken already, so the new
// file becomes "report 3.txt" and what is there stays as it is.
void TestFileOps::keepBothSkipsNumbersThatAreTaken()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/report.txt", "new");
    writeFile(target + "/report.txt", "old");
    writeFile(target + "/report 2.txt", "two");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::KeepBoth};
    QVERIFY(FileOps::copy({source + "/report.txt"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(readFile(target + "/report.txt"), QString("old"));
    QCOMPARE(readFile(target + "/report 2.txt"), QString("two"));
    QCOMPARE(readFile(target + "/report 3.txt"), QString("new"));
}

// Replace all, once chosen, is not interrupted: one ask, both targets hold
// the sources' bytes, and the Keep both answers behind it are never reached.
void TestFileOps::replaceAllStillOverwritesAfterItIsChosen()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/f1", "one");
    writeFile(source + "/f2", "two");
    writeFile(target + "/f1", "old one");
    writeFile(target + "/f2", "old two");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::OverwriteAll, FileOps::Existing::KeepBoth,
                      FileOps::Existing::KeepBoth};
    QVERIFY(FileOps::copy({source + "/f1", source + "/f2"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.asked, 1);
    QCOMPARE(answers.targets.size(), 1);
    QCOMPARE(readFile(target + "/f1"), QString("one"));
    QCOMPARE(readFile(target + "/f2"), QString("two"));
}

// ---------------------------------------------------------------------------
// SPEC-CLASH-001. Rename: the item is written under the name the answer
// carries. The engine re-checks the name at the write, asks again when it
// was taken in the meantime — three re-asks at most — and a Cancel in the
// chain stops the job with an empty error.
// ---------------------------------------------------------------------------

// The typed name is what the item is written under; nothing else moves.
void TestFileOps::renameWritesTheTypedName()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/report.pdf", "new");
    writeFile(target + "/report.pdf", "original");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("moved.txt")}};
    QVERIFY(FileOps::copy({source + "/report.pdf"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.asked, 1);
    QCOMPARE(readFile(target + "/report.pdf"), QString("original"));
    QCOMPARE(readFile(target + "/moved.txt"), QString("new"));
}

// The typed name is taken already and the user then cancels: the job stops
// with an empty error and the target folder is exactly as before.
void TestFileOps::aCancelAfterARenameWritesNothing()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/report.pdf", "new");
    writeFile(target + "/report.pdf", "original");
    writeFile(target + "/there.txt", "there");
    const QStringList namesBefore = QDir(target).entryList(QDir::AllEntries | QDir::Hidden
                                                           | QDir::NoDotAndDotDot);

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("there.txt")},
                      FileOps::Existing::Cancel};
    QVERIFY(!FileOps::copy({source + "/report.pdf"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.asked, 2);
    QCOMPARE(QDir(target).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot),
             namesBefore);
    QCOMPARE(readFile(target + "/report.pdf"), QString("original"));
    QCOMPARE(readFile(target + "/there.txt"), QString("there"));
}

// The name is taken in between: the engine asks again, and the second typed
// name, which is free, is what the item is written under.
void TestFileOps::theEngineReasksWhenTheNameIsTakenInBetween()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/report.pdf", "new");
    writeFile(target + "/report.pdf", "original");
    writeFile(target + "/there.txt", "there");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("there.txt")},
                      FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("free.txt")}};
    QVERIFY(FileOps::copy({source + "/report.pdf"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.asked, 2);
    QCOMPARE(readFile(target + "/report.pdf"), QString("original"));
    QCOMPARE(readFile(target + "/there.txt"), QString("there"));
    QCOMPARE(readFile(target + "/free.txt"), QString("new"));
}

// Four taken names in a row — the first ask and three re-asks — and the job
// fails with an error to show, nothing having been written or touched.
void TestFileOps::theEngineFailsAfterThreeReasks()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/report.pdf", "new");
    writeFile(target + "/report.pdf", "original");
    writeFile(target + "/there.txt", "there");
    const QStringList namesBefore = QDir(target).entryList(QDir::AllEntries | QDir::Hidden
                                                           | QDir::NoDotAndDotDot);

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("there.txt")},
                      FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("there.txt")},
                      FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("there.txt")},
                      FileOps::Answer{FileOps::Existing::Rename, QStringLiteral("there.txt")}};
    QVERIFY(!FileOps::copy({source + "/report.pdf"}, target, answers, progress, &error));
    QVERIFY(!error.isEmpty());
    QCOMPARE(answers.asked, 4);
    QCOMPARE(QDir(target).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot),
             namesBefore);
}

// ---------------------------------------------------------------------------
// SPEC-CLASH-001. A folder of the job meeting a folder of the same name at
// the target is asked about — Merge, Replace, Skip or Cancel — once per
// destination folder and per job; folders deeper inside keep merging
// silently, and the "all" answers govern the folder without a question.
// ---------------------------------------------------------------------------

// Two clashing folder items, both answered Merge: the folder question was
// asked once per folder (never per folder inside), each fresh file went in,
// each file that was there already was asked about and lands per its
// answer.
void TestFileOps::mergeOnCopyIsAskedOnceAndMerges()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source + "/one");
    makeFolder(source + "/two");
    makeFolder(target + "/one");
    makeFolder(target + "/two");
    writeFile(source + "/one/fresh.txt", "fresh one");
    writeFile(source + "/one/clash.txt", "new one");
    writeFile(target + "/one/clash.txt", "old one");
    writeFile(target + "/one/keep.txt", "keep one");
    writeFile(source + "/two/fresh.txt", "fresh two");
    writeFile(source + "/two/clash.txt", "new two");
    writeFile(target + "/two/clash.txt", "old two");

    Recorder progress;
    Answers answers;
    QString error;
    answers.merge = {FileOps::Existing::Merge, FileOps::Existing::Merge};
    answers.script = {FileOps::Existing::Skip, FileOps::Existing::Skip};
    QVERIFY(FileOps::copy({source + "/one", source + "/two"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.mergeTargets.size(), 2);
    QCOMPARE(answers.asked, 2);  // one file question per existing inner file, none for the folders
    QCOMPARE(readFile(target + "/one/fresh.txt"), QString("fresh one"));
    QCOMPARE(readFile(target + "/one/clash.txt"), QString("old one"));  // skipped
    QCOMPARE(readFile(target + "/one/keep.txt"), QString("keep one"));
    QCOMPARE(readFile(target + "/two/fresh.txt"), QString("fresh two"));
    QCOMPARE(readFile(target + "/two/clash.txt"), QString("old two"));  // skipped
}

// A clashing move whose inner file is answered Skip: the skipped file is on
// both sides, and the source folder is still there with it — the folder is
// gone only when nothing in it was skipped.
void TestFileOps::mergeOnMoveLeavesSkippedFilesBehind()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src/one";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target + "/one");
    writeFile(source + "/a.txt", "a");
    writeFile(source + "/b.txt", "new b");
    writeFile(target + "/one/b.txt", "old b");

    Recorder progress;
    Answers answers;
    QString error;
    answers.merge = {FileOps::Existing::Merge};
    answers.script = {FileOps::Existing::Skip};
    QVERIFY(FileOps::move({source}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.mergeTargets.size(), 1);
    // The skipped file is on both sides, as it was.
    QCOMPARE(readFile(source + "/b.txt"), QString("new b"));
    QCOMPARE(readFile(target + "/one/b.txt"), QString("old b"));
    // What was not skipped has moved; the folder stayed for what was skipped.
    QVERIFY(QFileInfo::exists(target + "/one/a.txt"));
    QVERIFY(!QFileInfo::exists(source + "/a.txt"));
    QVERIFY(QFileInfo::exists(source + "/b.txt"));
}

// Replace on a copy: what is at the destination is deleted before anything
// is written — the marker is gone and the source's contents are there; the
// source folder is still in place.
void TestFileOps::replaceOnCopyRemovesTheDestinationFirst()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src/one";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target + "/one");
    writeFile(source + "/s1.txt", "one");
    writeFile(source + "/s2.txt", "two");
    writeFile(target + "/one/marker.txt", "the old contents");

    Recorder progress;
    Answers answers;
    QString error;
    answers.merge = {FileOps::Existing::Overwrite};
    QVERIFY(FileOps::copy({source}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.mergeTargets.size(), 1);
    QVERIFY(!QFileInfo::exists(target + "/one/marker.txt"));
    QCOMPARE(readFile(target + "/one/s1.txt"), QString("one"));
    QCOMPARE(readFile(target + "/one/s2.txt"), QString("two"));
    QVERIFY(QFileInfo::exists(source + "/s1.txt"));  // a copy: the source stays
}

// Replace on a move: the destination holds the source's contents and
// nothing of the old ones, and the source is gone.
void TestFileOps::replaceOnMoveMovesTheFolderInWhole()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src/one";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target + "/one");
    writeFile(source + "/s1.txt", "one");
    writeFile(source + "/s2.txt", "two");
    writeFile(target + "/one/marker.txt", "the old contents");

    Recorder progress;
    Answers answers;
    QString error;
    answers.merge = {FileOps::Existing::Overwrite};
    QVERIFY(FileOps::move({source}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.mergeTargets.size(), 1);
    QVERIFY(!QFileInfo::exists(target + "/one/marker.txt"));
    QCOMPARE(readFile(target + "/one/s1.txt"), QString("one"));
    QCOMPARE(readFile(target + "/one/s2.txt"), QString("two"));
    QVERIFY(!QFileInfo::exists(source));
}

// Skip: both sides stay as they are — on the copy as on the move, whose
// source folder is not removed either. Both jobs end without an error.
void TestFileOps::skipLeavesBothSidesAlone()
{
    QTemporaryDir root;
    Recorder progress;
    QString error;

    // The copy.
    const QString copySource = root.path() + "/src/one";
    const QString copyTarget = root.path() + "/dst";
    makeFolder(copySource + "/inside");
    makeFolder(copyTarget + "/one");
    writeFile(copySource + "/a.txt", "a");
    writeFile(copySource + "/inside/b.txt", "b");
    writeFile(copyTarget + "/one/marker.txt", "marker");
    {
        Answers answers;
        answers.merge = {FileOps::Existing::Skip};
        QVERIFY(FileOps::copy({copySource}, copyTarget, answers, progress, &error));
        QCOMPARE(error, QString());
        QCOMPARE(answers.mergeTargets.size(), 1);
        QCOMPARE(answers.asked, 0);
        QCOMPARE(QDir(copyTarget + "/one").entryList(QDir::AllEntries | QDir::Hidden
                                                     | QDir::NoDotAndDotDot),
                 QStringList({QStringLiteral("marker.txt")}));
        QCOMPARE(QDir(copySource).entryList(QDir::AllEntries | QDir::Hidden
                                            | QDir::NoDotAndDotDot),
                 (QStringList({QStringLiteral("a.txt"), QStringLiteral("inside")})));
    }

    // The move, fresh.
    const QString moveSource = root.path() + "/src/two";
    makeFolder(moveSource);
    makeFolder(copyTarget + "/two");
    writeFile(moveSource + "/a.txt", "a");
    writeFile(copyTarget + "/two/marker.txt", "marker");
    {
        Answers answers;
        answers.merge = {FileOps::Existing::Skip};
        QVERIFY(FileOps::move({moveSource}, copyTarget, answers, progress, &error));
        QCOMPARE(error, QString());
        QCOMPARE(answers.mergeTargets.size(), 1);
        QCOMPARE(answers.asked, 0);
        QVERIFY(QFileInfo::exists(moveSource + "/a.txt"));  // not removed
        QCOMPARE(QDir(copyTarget + "/two").entryList(QDir::AllEntries | QDir::Hidden
                                                     | QDir::NoDotAndDotDot),
                 QStringList({QStringLiteral("marker.txt")}));
    }
}

// Cancel in the folder question stops the job: nothing written or deleted,
// an empty error, and the second folder was never asked about.
void TestFileOps::cancelInTheFolderQuestionStopsTheJob()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source + "/one");
    makeFolder(source + "/two");
    makeFolder(target + "/one");
    makeFolder(target + "/two");
    writeFile(source + "/one/a.txt", "a");
    writeFile(source + "/two/a.txt", "a");
    writeFile(target + "/one/marker.txt", "one");
    writeFile(target + "/two/marker.txt", "two");
    const QStringList targetBefore = QDir(target).entryList(QDir::AllEntries | QDir::Hidden
                                                            | QDir::NoDotAndDotDot);

    Recorder progress;
    Answers answers;
    QString error;
    answers.merge = {FileOps::Existing::Cancel};
    QVERIFY(!FileOps::copy({source + "/one", source + "/two"}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.mergeTargets.size(), 1);  // the second folder was never asked about
    QCOMPARE(answers.asked, 0);
    QCOMPARE(QDir(target).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot),
             targetBefore);
    QCOMPARE(readFile(target + "/one/marker.txt"), QString("one"));
    QCOMPARE(readFile(target + "/two/marker.txt"), QString("two"));
}

// The question is for the job's own items only: a `sub` inside both sides
// is not asked about, and merges silently like today.
void TestFileOps::deeperFoldersMergeSilently()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src/one";
    const QString target = root.path() + "/dst";
    makeFolder(source + "/sub");
    makeFolder(target + "/one/sub");
    writeFile(source + "/fresh.txt", "fresh");
    writeFile(source + "/b.txt", "new top");
    writeFile(source + "/sub/b.txt", "new sub");
    writeFile(target + "/one/b.txt", "old top");
    writeFile(target + "/one/sub/b.txt", "old sub");

    Recorder progress;
    Answers answers;
    QString error;
    answers.merge = {FileOps::Existing::Merge};  // one entry: `sub` was not asked about
    answers.script = {FileOps::Existing::Overwrite, FileOps::Existing::Overwrite};
    QVERIFY(FileOps::copy({source}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.mergeTargets.size(), 1);
    QCOMPARE(answers.asked, 2);  // the two existing inner files, one by one
    QCOMPARE(readFile(target + "/one/fresh.txt"), QString("fresh"));
    QCOMPARE(readFile(target + "/one/b.txt"), QString("new top"));
    QCOMPARE(readFile(target + "/one/sub/b.txt"), QString("new sub"));
}

// A symlink sits at the folder's target name: asked the old way, with the
// file question; Overwrite removes the link and the folder is copied in,
// and what the link pointed at is untouched.
void TestFileOps::aSymlinkAtTheNameIsAskedTheOldWay()
{
#ifndef Q_OS_UNIX
    QSKIP("on Windows a link needs a privilege");
#else
    QTemporaryDir root;
    const QString source = root.path() + "/src/one";
    const QString elsewhere = root.path() + "/elsewhere";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(elsewhere);
    makeFolder(target);
    writeFile(source + "/s1.txt", "one");
    writeFile(elsewhere + "/keep.txt", "keep");
    QVERIFY(QFile::link(elsewhere, target + "/one"));  // the link at the folder's name

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::Overwrite};  // the file question, not the folder question
    QVERIFY(FileOps::copy({source}, target, answers, progress, &error));
    QCOMPARE(error, QString());
    QCOMPARE(answers.asked, 1);
    QCOMPARE(answers.mergeTargets.size(), 0);  // the folder question never came up
    QVERIFY(!QFileInfo(target + "/one").isSymLink());
    QCOMPARE(readFile(target + "/one/s1.txt"), QString("one"));
    QCOMPARE(readFile(elsewhere + "/keep.txt"), QString("keep"));  // untouched behind the link
#endif
}

// The "all" answers govern the folder without a question. The flag is set
// on a clashing file before the folder comes up (the folder question has no
// "all" answers of its own): OverwriteAll replaces the folder and everything
// later in the job follows the flag; SkipAll leaves the folder and its
// sides alone. Neither records a folder ask. Each branch gets its own fresh
// target: the first job's work must not colour the second's.
void TestFileOps::anAllAnswerReplacesOrSkipsTheFolderWithoutAsking()
{
    QTemporaryDir root;
    Recorder progress;
    QString error;
    const QString source = root.path() + "/src";
    makeFolder(source + "/one");
    writeFile(source + "/one/a.txt", "a");
    writeFile(source + "/one/b.txt", "new b");
    writeFile(source + "/x.txt", "new x");
    writeFile(source + "/y.txt", "new y");
    const QStringList items = {source + "/x.txt", source + "/one", source + "/y.txt"};

    // What both branches clash with: b.txt and the marker inside the folder,
    // x.txt before it and y.txt after it.
    const auto makeTarget = [&](const QString &target) {
        makeFolder(target + "/one");
        writeFile(target + "/one/b.txt", "old b");
        writeFile(target + "/one/marker.txt", "the old contents");
        writeFile(target + "/x.txt", "old x");
        writeFile(target + "/y.txt", "old y");
    };

    // OverwriteAll, chosen on the first file: the folder is replaced without
    // a folder ask, its inner file and the later plain file follow the flag.
    {
        const QString target = root.path() + "/dst-overwrite";
        makeTarget(target);
        Answers answers;
        answers.script = {FileOps::Existing::OverwriteAll};
        QVERIFY(FileOps::copy(items, target, answers, progress, &error));
        QCOMPARE(error, QString());
        QCOMPARE(answers.mergeTargets.size(), 0);
        QCOMPARE(answers.asked, 1);  // the first file only; the flag does the rest
        QVERIFY(!QFileInfo::exists(target + "/one/marker.txt"));
        QCOMPARE(readFile(target + "/one/a.txt"), QString("a"));
        QCOMPARE(readFile(target + "/one/b.txt"), QString("new b"));
        QCOMPARE(readFile(target + "/x.txt"), QString("new x"));
        QCOMPARE(readFile(target + "/y.txt"), QString("new y"));
    }

    // SkipAll, fresh: the folder and the later plain file are skipped, both
    // sides untouched.
    {
        const QString target = root.path() + "/dst-skip";
        makeTarget(target);
        Answers answers;
        answers.script = {FileOps::Existing::SkipAll};
        QVERIFY(FileOps::copy(items, target, answers, progress, &error));
        QCOMPARE(error, QString());
        QCOMPARE(answers.mergeTargets.size(), 0);
        QCOMPARE(answers.asked, 1);
        QCOMPARE(readFile(target + "/one/b.txt"), QString("old b"));
        QCOMPARE(readFile(target + "/one/marker.txt"), QString("the old contents"));
        QCOMPARE(readFile(target + "/x.txt"), QString("old x"));
        QCOMPARE(readFile(target + "/y.txt"), QString("old y"));
    }
}

// ---- a single plain file is not offered the "all" answers ----

// One plain file to copy or move can clash once, so there is nothing for
// Replace all or Skip all to apply to: the engine says so with the question.
void TestFileOps::aSingleFileIsAskedWithoutAll()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/report.txt", "new");
    writeFile(target + "/report.txt", "old");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::Skip};
    QVERIFY(FileOps::copy({source + "/report.txt"}, target, answers, progress, &error));
    QCOMPARE(answers.askedAgain, QList<bool>{false});

    answers.askedAgain.clear();
    answers.script = {FileOps::Existing::Skip};
    QVERIFY(FileOps::move({source + "/report.txt"}, target, answers, progress, &error));
    QCOMPARE(answers.askedAgain, QList<bool>{false});
}

// Several files can clash one after the other: the "all" answers apply.
void TestFileOps::severalFilesAreAskedWithAll()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/a.txt", "new a");
    writeFile(source + "/b.txt", "new b");
    writeFile(target + "/a.txt", "old a");
    writeFile(target + "/b.txt", "old b");

    Recorder progress;
    Answers answers;
    QString error;
    answers.script = {FileOps::Existing::Skip, FileOps::Existing::Skip};
    QVERIFY(FileOps::copy({source + "/a.txt", source + "/b.txt"}, target, answers, progress,
                          &error));
    QCOMPARE(answers.askedAgain, (QList<bool>{true, true}));
}

// One folder holds many files, each of which can clash: the "all" answers
// apply to a single folder too.
void TestFileOps::aSingleFolderIsAskedWithAll()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source + "/one");
    makeFolder(target + "/one");
    writeFile(source + "/one/a.txt", "new a");
    writeFile(target + "/one/a.txt", "old a");

    Recorder progress;
    Answers answers;
    QString error;
    answers.merge = {FileOps::Existing::Merge};
    answers.script = {FileOps::Existing::Skip};
    QVERIFY(FileOps::copy({source + "/one"}, target, answers, progress, &error));
    QCOMPARE(answers.askedAgain, QList<bool>{true});
}

// ---------------------------------------------------------------------------
// SPEC-UNDO-001. The engine reports every completed write to the recorder:
// one record per entry, per kind of write, carrying the path that was
// actually written — the Keep both and Rename answers rewrite the target
// before the write, so the record holds the rewritten name. The trash call
// reports where in the Trash the item went. The step the records make is
// undone here the way the window drives it: pushed, reversed, committed.
// ---------------------------------------------------------------------------

// A copy of two files, the second clashing and answered Keep both: the
// recorder holds two Copied records, the second under the free name that was
// actually written — "report 2.pdf", not the asked-for "report.pdf" — and
// the first under the plain name it was asked about.
void TestFileOps::theRecorderSeesEveryItemAndTheNameActuallyWritten()
{
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source + "/one");
    makeFolder(source + "/two");
    makeFolder(target);
    writeFile(source + "/one/a.txt", "first");
    writeFile(source + "/two/report.pdf", "second");
    writeFile(target + "/report.pdf", "original");

    Recorder progress;
    Answers answers;
    JournalRecorder journal;
    QString error;
    answers.script = {FileOps::Existing::KeepBoth};
    QVERIFY(FileOps::copy({source + "/one/a.txt", source + "/two/report.pdf"}, target, answers,
                          progress, &error, nullptr, &journal));
    QCOMPARE(error, QString());
    QCOMPARE(journal.records.size(), 2);
    const UndoJournal::Record &first = journal.records.at(0);
    const UndoJournal::Record &second = journal.records.at(1);
    QCOMPARE(first.kind, UndoJournal::Record::Kind::Copied);
    QCOMPARE(second.kind, UndoJournal::Record::Kind::Copied);
    QCOMPARE(first.a, source + "/one/a.txt");
    QCOMPARE(QDir::fromNativeSeparators(first.b), target + "/a.txt");
    QCOMPARE(second.a, source + "/two/report.pdf");
    QCOMPARE(QDir::fromNativeSeparators(second.b), target + "/report 2.pdf");
    QCOMPARE(readFile(target + "/a.txt"), QString("first"));
    QCOMPARE(readFile(target + "/report.pdf"), QString("original"));
    QCOMPARE(readFile(target + "/report 2.pdf"), QString("second"));
}

// Undoing a copy is a Trash operation (D5): both copies go to the Trash,
// where each record says; nothing is deleted, the older file and the target
// folder are untouched, and the sources are still there.
void TestFileOps::undoOfACopySendsTheCopiesToTheTrashAndNothingElse()
{
    if (qEnvironmentVariableIntValue("RC_TEST_TRASH") != 1) {
        QSKIP("set RC_TEST_TRASH=1 to put test files into the real Trash");
    }
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/a.txt", "new a");
    writeFile(source + "/b.txt", "new b");
    writeFile(target + "/keep.txt", "older");

    Recorder progress;
    Answers answers;
    JournalRecorder journal;
    QString error;
    QVERIFY(FileOps::copy({source + "/a.txt", source + "/b.txt"}, target, answers, progress,
                          &error, nullptr, &journal));
    QCOMPARE(error, QString());

    UndoJournal history;
    const UndoOnce once = undoOnce(journal.records, UndoJournal::Step::Kind::Copy, history);
    QVERIFY(once.result.reports.isEmpty());
    QCOMPARE(once.result.reversed, 2);
    // Both copies are gone from the target, and in the Trash where their
    // records say, with the bytes they carried.
    QVERIFY(!QFileInfo::exists(target + "/a.txt"));
    QVERIFY(!QFileInfo::exists(target + "/b.txt"));
    for (const UndoJournal::Record &record : once.step.items) {
        QCOMPARE(record.kind, UndoJournal::Record::Kind::Copied);
        QVERIFY2(!record.c.isEmpty(), qPrintable(record.b));
        QVERIFY2(QFileInfo::exists(record.c), qPrintable(record.c));
    }
    // Nothing that was there before the copy was touched.
    QCOMPARE(readFile(target + "/keep.txt"), QString("older"));
    QCOMPARE(readFile(source + "/a.txt"), QString("new a"));
    QCOMPARE(readFile(source + "/b.txt"), QString("new b"));
    QVERIFY(QFileInfo::exists(target));

    QVERIFY2(takeOutOfTheTrash(once.step.items), "the copies could not be brought out of the Trash");
}

// A copied folder's tree goes to the Trash as exactly what the copy made —
// the folders the copy created are removed while empty — and a copy that
// merged over an existing folder is undone in one press: the overwritten
// file comes back from the Trash, the added entries go there, and the folder
// and the rest of the original contents stay.
void TestFileOps::undoOfACopiedFolderSendsOnlyWhatTheCopyMadeToTheTrash()
{
    if (qEnvironmentVariableIntValue("RC_TEST_TRASH") != 1) {
        QSKIP("set RC_TEST_TRASH=1 to put test files into the real Trash");
    }
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";

    // A plain copy of a folder tree into an empty target.
    {
        const QString tree = source + "/tree";
        makeFolder(tree + "/inner");
        writeFile(tree + "/f1.txt", "one");
        writeFile(tree + "/inner/g.txt", "two");
        makeFolder(target);

        Recorder progress;
        Answers answers;
        JournalRecorder journal;
        QString error;
        QVERIFY(FileOps::copy({tree}, target, answers, progress, &error, nullptr, &journal));
        QCOMPARE(error, QString());
        // The folder the copy made, the folder inside it, and the two files.
        QCOMPARE(journal.records.size(), 4);

        UndoJournal history;
        const UndoOnce once = undoOnce(journal.records, UndoJournal::Step::Kind::Copy, history);
        QVERIFY(once.result.reports.isEmpty());
        // The whole tree is gone, and every copy is in the Trash where its
        // record says. Nothing else in the target changed, the shell folders
        // were removed, and the source tree is still there.
        QVERIFY(!QFileInfo::exists(target + "/tree"));
        QCOMPARE(QDir(target).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot),
                 QStringList());
        int copies = 0;
        QStringList trashedBytes;
        for (const UndoJournal::Record &record : once.step.items) {
            if (record.kind == UndoJournal::Record::Kind::Copied) {
                ++copies;
                QVERIFY2(!record.c.isEmpty(), qPrintable(record.b));
                QVERIFY2(QFileInfo::exists(record.c), qPrintable(record.c));
                trashedBytes.append(readFile(record.c));
            }
        }
        QCOMPARE(copies, 2);
        // Both copies are in the Trash with the bytes they carried; the
        // name they have there is the Trash's own business.
        trashedBytes.sort();
        QCOMPARE(trashedBytes, QStringList({QStringLiteral("one"), QStringLiteral("two")}));
        QCOMPARE(readFile(tree + "/f1.txt"), QString("one"));
        QCOMPARE(readFile(tree + "/inner/g.txt"), QString("two"));

        QVERIFY2(takeOutOfTheTrash(once.step.items), "the copies could not be brought out of the Trash");
    }

    // A fresh merge: the copied folder meets a folder of the same name that
    // holds a file of its own, and the clashing file is answered Overwrite.
    {
        makeFolder(source + "/one");
        makeFolder(target + "/one");
        writeFile(source + "/one/clash.txt", "new");
        writeFile(source + "/one/added.txt", "added");
        writeFile(target + "/one/clash.txt", "old");
        writeFile(target + "/one/keep.txt", "keep");

        Recorder progress;
        Answers answers;
        JournalRecorder journal;
        QString error;
        answers.merge = {FileOps::Existing::Merge};
        answers.script = {FileOps::Existing::Overwrite};
        QVERIFY(FileOps::copy({source + "/one"}, target, answers, progress, &error, nullptr,
                              &journal));
        QCOMPARE(error, QString());
        // The overwritten file was trashed first, the two files were written.
        int trashed = 0;
        for (const UndoJournal::Record &record : journal.records) {
            if (record.kind == UndoJournal::Record::Kind::Trashed) {
                ++trashed;
                QCOMPARE(record.a, target + "/one/clash.txt");
            }
        }
        QCOMPARE(trashed, 1);
        QCOMPARE(journal.records.size(), 3);

        // One press: the replacement files are in the Trash, the overwritten
        // file is back, the folder and the untouched file never moved.
        UndoJournal history;
        const UndoOnce once = undoOnce(journal.records, UndoJournal::Step::Kind::Copy, history);
        QVERIFY(once.result.reports.isEmpty());
        QCOMPARE(readFile(target + "/one/clash.txt"), QString("old"));
        QCOMPARE(readFile(target + "/one/keep.txt"), QString("keep"));
        QVERIFY(!QFileInfo::exists(target + "/one/added.txt"));
        int copies = 0;
        for (const UndoJournal::Record &record : once.step.items) {
            if (record.kind == UndoJournal::Record::Kind::Copied) {
                ++copies;
                QVERIFY2(!record.c.isEmpty(), qPrintable(record.b));
                QVERIFY2(QFileInfo::exists(record.c), qPrintable(record.c));
            }
            if (record.kind == UndoJournal::Record::Kind::Trashed) {
                // The old file came out of the Trash in the same press.
                QVERIFY2(!QFileInfo::exists(record.b), qPrintable(record.b));
            }
        }
        QCOMPARE(copies, 2);

        QVERIFY2(takeOutOfTheTrash(once.step.items), "the copies could not be brought out of the Trash");
    }
}

// A clashing copy answered Overwrite: the old file went to the Trash during
// the step (its record says where), and one undo press brings the old bytes
// back to the name and sends the replacement to the Trash — no second press.
void TestFileOps::aReplacedFileIsBackAfterOneUndoPress()
{
    if (qEnvironmentVariableIntValue("RC_TEST_TRASH") != 1) {
        QSKIP("set RC_TEST_TRASH=1 to put test files into the real Trash");
    }
    QTemporaryDir root;
    const QString source = root.path() + "/src";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target);
    writeFile(source + "/report.pdf", "new bytes");
    writeFile(target + "/report.pdf", "original bytes");

    Recorder progress;
    Answers answers;
    JournalRecorder journal;
    QString error;
    answers.script = {FileOps::Existing::Overwrite};
    QVERIFY(FileOps::copy({source + "/report.pdf"}, target, answers, progress, &error, nullptr,
                          &journal));
    QCOMPARE(error, QString());
    QCOMPARE(journal.records.size(), 2);
    QCOMPARE(journal.records.at(0).kind, UndoJournal::Record::Kind::Trashed);
    QCOMPARE(journal.records.at(0).a, target + "/report.pdf");
    QVERIFY(!journal.records.at(0).b.isEmpty());

    UndoJournal history;
    const UndoOnce once = undoOnce(journal.records, UndoJournal::Step::Kind::Copy, history);
    QVERIFY(once.result.reports.isEmpty());
    // The old bytes are at the name again, the replacement is in the Trash,
    // and the old file's place in the Trash is empty.
    QCOMPARE(readFile(target + "/report.pdf"), QString("original bytes"));
    QCOMPARE(once.step.items.at(1).kind, UndoJournal::Record::Kind::Copied);
    QVERIFY2(!once.step.items.at(1).c.isEmpty(), "the replacement's record holds its Trash path");
    QVERIFY2(QFileInfo::exists(once.step.items.at(1).c),
             qPrintable(once.step.items.at(1).c));
    QVERIFY(!QFileInfo::exists(journal.records.at(0).b));

    QVERIFY2(takeOutOfTheTrash(once.step.items), "the copies could not be brought out of the Trash");
}

// SPEC-CLASH-001's folder Replace, answered Overwrite: the old folder went
// to the Trash whole, and one undo press brings the folder and every file
// that was in it back, with the replacement tree in the Trash.
void TestFileOps::aReplacedFolderIsBackAfterOneUndoPress()
{
    if (qEnvironmentVariableIntValue("RC_TEST_TRASH") != 1) {
        QSKIP("set RC_TEST_TRASH=1 to put test files into the real Trash");
    }
    QTemporaryDir root;
    const QString source = root.path() + "/src/one";
    const QString target = root.path() + "/dst";
    makeFolder(source);
    makeFolder(target + "/one");
    writeFile(source + "/s1.txt", "one");
    writeFile(source + "/s2.txt", "two");
    writeFile(target + "/one/marker.txt", "the old contents");

    Recorder progress;
    Answers answers;
    JournalRecorder journal;
    QString error;
    answers.merge = {FileOps::Existing::Overwrite};
    QVERIFY(FileOps::copy({source}, target, answers, progress, &error, nullptr, &journal));
    QCOMPARE(error, QString());
    // The old folder trashed whole, then what the copy wrote: the folder and
    // its two files.
    QCOMPARE(journal.records.size(), 4);
    QCOMPARE(journal.records.at(0).kind, UndoJournal::Record::Kind::Trashed);
    QCOMPARE(journal.records.at(0).a, target + "/one");

    UndoJournal history;
    const UndoOnce once = undoOnce(journal.records, UndoJournal::Step::Kind::Copy, history);
    QVERIFY(once.result.reports.isEmpty());
    // The old folder and its contents are back; the replacement's files are
    // in the Trash; the old folder's place in the Trash is empty.
    QCOMPARE(readFile(target + "/one/marker.txt"), QString("the old contents"));
    QVERIFY(!QFileInfo::exists(target + "/one/s1.txt"));
    QVERIFY(!QFileInfo::exists(target + "/one/s2.txt"));
    int copies = 0;
    for (const UndoJournal::Record &record : once.step.items) {
        if (record.kind == UndoJournal::Record::Kind::Copied) {
            ++copies;
            QVERIFY2(!record.c.isEmpty(), qPrintable(record.b));
            QVERIFY2(QFileInfo::exists(record.c), qPrintable(record.c));
        }
        if (record.kind == UndoJournal::Record::Kind::Trashed) {
            QVERIFY2(!QFileInfo::exists(record.b), qPrintable(record.b));
        }
    }
    QCOMPARE(copies, 2);

    QVERIFY2(takeOutOfTheTrash(once.step.items), "the copies could not be brought out of the Trash");
}

// The existing trash test's shape, plus the restore: the records hold where
// in the Trash the file and the folder went, undo puts both back with their
// contents, they are no longer in the Trash, and the journal's redo holds
// the step.
void TestFileOps::undoOfATrashPutsTheFilesBack()
{
    if (qEnvironmentVariableIntValue("RC_TEST_TRASH") != 1) {
        QSKIP("set RC_TEST_TRASH=1 to put test files into the real Trash");
    }
    QTemporaryDir root;
    Folders f(root);
    JournalRecorder journal;
    QString error;
    FileOps::Totals totals;
    QVERIFY(FileOps::trash({f.source + "/a.txt", f.source + "/sub"}, &error, &totals,
                           QDir::homePath(), &journal));
    QCOMPARE(error, QString());
    QCOMPARE(totals.files, 1);
    QCOMPARE(totals.folders, 1);
    QVERIFY(!QFileInfo::exists(f.source + "/a.txt"));
    QVERIFY(!QFileInfo::exists(f.source + "/sub"));

    // One Trashed record per item, each holding the path in the Trash.
    QCOMPARE(journal.records.size(), 2);
    QCOMPARE(journal.records.at(0).kind, UndoJournal::Record::Kind::Trashed);
    QCOMPARE(journal.records.at(0).a, f.source + "/a.txt");
    QCOMPARE(journal.records.at(1).kind, UndoJournal::Record::Kind::Trashed);
    QCOMPARE(journal.records.at(1).a, f.source + "/sub");
    for (const UndoJournal::Record &record : journal.records) {
        QVERIFY2(!record.b.isEmpty(), qPrintable(record.a));
        QVERIFY2(QFileInfo::exists(record.b), qPrintable(record.b));
    }

    UndoJournal history;
    const UndoOnce once = undoOnce(journal.records, UndoJournal::Step::Kind::Trash, history);
    QVERIFY(once.result.reports.isEmpty());
    QCOMPARE(once.result.reversed, 2);
    // Both are back at their original paths with their contents.
    QCOMPARE(readFile(f.source + "/a.txt"), QString("aaa"));
    QCOMPARE(readFile(f.source + "/sub/b.txt"), QString("bbbb"));
    QCOMPARE(readFile(f.source + "/sub/deep/c.txt"), QString("ccccc"));
    // They are no longer in the Trash.
    for (const UndoJournal::Record &record : journal.records) {
        QVERIFY2(!QFileInfo::exists(record.b), qPrintable(record.b));
    }
    // A full undo carries the step to the redo stack.
    QVERIFY(history.canRedo());
    QVERIFY(!history.canUndo());
}

// A move with renaming off — the copy + delete way — records exactly one
// Moved record per moved entry, no Created and no Copied beside it, though
// the engine ran its copying path; undo puts the files back at the source
// and clears the copies at the target.
void TestFileOps::aCrossVolumeMoveRecordsOneMovedRecord()
{
    QTemporaryDir root;
    Folders f(root);
    Recorder progress;
    Answers answers;
    JournalRecorder journal;
    QString error;
    QVERIFY(FileOps::move({f.source + "/a.txt", f.source + "/sub"}, f.target, answers, progress,
                          &error, nullptr, FileOps::MoveOptions{.renameOnSameVolume = false},
                          &journal));
    QCOMPARE(error, QString());
    QVERIFY(!QFileInfo::exists(f.source + "/a.txt"));
    QVERIFY(!QFileInfo::exists(f.source + "/sub"));
    QCOMPARE(readFile(f.target + "/a.txt"), QString("aaa"));
    QCOMPARE(readFile(f.target + "/sub/b.txt"), QString("bbbb"));

    QCOMPARE(journal.records.size(), 2);
    QCOMPARE(journal.records.at(0).kind, UndoJournal::Record::Kind::Moved);
    QCOMPARE(journal.records.at(0).a, f.source + "/a.txt");
    QCOMPARE(QDir::fromNativeSeparators(journal.records.at(0).b), f.target + "/a.txt");
    QCOMPARE(journal.records.at(1).kind, UndoJournal::Record::Kind::Moved);
    QCOMPARE(journal.records.at(1).a, f.source + "/sub");
    QCOMPARE(QDir::fromNativeSeparators(journal.records.at(1).b), f.target + "/sub");

    UndoJournal history;
    const UndoOnce once = undoOnce(journal.records, UndoJournal::Step::Kind::Move, history);
    QVERIFY(once.result.reports.isEmpty());
    QCOMPARE(once.result.reversed, 2);
    // Back at the source with their bytes, gone from the target.
    QCOMPARE(readFile(f.source + "/a.txt"), QString("aaa"));
    QCOMPARE(readFile(f.source + "/sub/b.txt"), QString("bbbb"));
    QCOMPARE(readFile(f.source + "/sub/deep/c.txt"), QString("ccccc"));
    QVERIFY(!QFileInfo::exists(f.target + "/a.txt"));
    QVERIFY(!QFileInfo::exists(f.target + "/sub"));
}

QTEST_MAIN(TestFileOps)
#include "fileops.moc"
