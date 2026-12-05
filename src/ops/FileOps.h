#pragma once

#include <QDir>
#include <QString>
#include <QStringList>

// Copying, moving, renaming and deleting files and folders, without any user
// interface. These block while they work; long ones run on a worker thread
// (see OperationRunner) and report through `Progress` and ask about
// overwrites through `OverwritePrompt`, which the caller provides.
namespace FileOps {

// What to do with a target that already exists.
enum class Existing {
    Cancel,
    Skip,
    Overwrite,
    SkipAll,
    OverwriteAll,
    KeepBoth,  // write beside it, under the next free numbered name
    Rename,    // write under a name the answer carries
    Merge,     // fold into the folder that is there; only the folder question returns it
};

// The answer to a question about a target that exists: the choice, and for
// a Rename the name to write under. An Existing converts, so a script of
// plain choices reads as answers without a name.
struct Answer {
    Existing choice = Existing::Cancel;
    QString name;
    Answer() = default;
    Answer(Existing choice, QString name = {})
        : choice(choice)
        , name(std::move(name))
    {
    }
};

// How a move is carried out.
struct MoveOptions {
    // Rename when source and target are on the same volume, which keeps a
    // file's dates and attributes as they are. Off, everything is copied and
    // the source deleted, as a move onto another volume has to be anyway.
    bool renameOnSameVolume = true;
};

// Reports as the work proceeds.
class Progress {
public:
    virtual ~Progress() = default;

    // Work done so far out of the work there is (bytes, plus one per file
    // and folder), and what is being worked on. Returns false to stop.
    virtual bool tick(qint64 done, qint64 total, const QString &current) = 0;

    // The same report, with the raw bytes done and the bytes there are to do
    // beside the mixed count. Every report carries both counts; a progress
    // that needs no bytes overrides only the one above.
    virtual bool tick(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
                      const QString &current)
    {
        return tick(done, total, current);
    }
};

// Decides what happens to targets that already exist.
class OverwritePrompt {
public:
    virtual ~OverwritePrompt() = default;

    virtual Answer ask(const QString &target) = 0;
    // `canAskAgain` is false when the job is one plain file, which can clash
    // once, so Replace all and Skip all have nothing to apply to. Asks as
    // above by default.
    virtual Answer ask(const QString &target, bool canAskAgain)
    {
        Q_UNUSED(canAskAgain)
        return ask(target);
    }
    // A folder meeting a folder of the same name: Merge, Overwrite (Replace),
    // Skip or Cancel.
    virtual Existing askMerge(const QString &folder) = 0;
};

// Reports every completed write of an operation, as it happens, so that a
// step of the undo history can be built from them (see UndoJournal). The
// bulk functions take a recorder beside Progress and OverwritePrompt, null
// by default: a caller that passes none changes nothing.
class Recorder {
public:
    virtual ~Recorder() = default;

    // An item was moved to the Trash: where it was, and the path it has
    // there now (empty when it is not known).
    virtual void trashed(const QString &original, const QString &inTrash) = 0;
    // A link or a file was written, under the name it actually carries — a
    // Keep-both or Rename answer rewrites the target before the write.
    virtual void copied(const QString &from, const QString &to) = 0;
    // An item arrived at its target as a move.
    virtual void moved(const QString &from, const QString &to) = 0;
    virtual void renamed(const QString &path, const QString &oldName,
                         const QString &newName) = 0;
    // A folder was made.
    virtual void created(const QString &path) = 0;
    // A write happened that undo cannot give back; the step it lands in is
    // marked not undoable, with this as the why.
    virtual void notUndoable(const QString &why) = 0;
};

// How much was done.
struct Totals {
    int files = 0;
    int folders = 0;
    qint64 bytes = 0;
};

// Everything below clears `error` when called and sets it when it failed or
// was stopped. It stays empty when the user stopped it.
// @MX:NOTE: [AUTO] the empty-error contract — an empty `*error` from copy() and move() means the user stopped it; both Cancel paths (the file question and the folder question) keep it, and every failure sets a non-empty one
//
// A folder of the job meeting a folder of the same name at the target is
// asked about (Merge, Replace, Skip or Cancel), once per destination folder
// and per job; folders deeper inside merge silently, and each file that
// already exists is asked about, unless "all" was chosen before.

bool copy(const QStringList &sources, const QString &targetFolder, OverwritePrompt &prompt,
          Progress &progress, QString *error, Totals *totals = nullptr,
          Recorder *recorder = nullptr);
bool move(const QStringList &sources, const QString &targetFolder, OverwritePrompt &prompt,
          Progress &progress, QString *error, Totals *totals = nullptr,
          const MoveOptions &options = MoveOptions(), Recorder *recorder = nullptr);

// Deletes for good. `home` is never deleted, nor is any folder above it up to
// the root of its volume; that is decided before anything else is done.
bool remove(const QStringList &paths, Progress &progress, QString *error, Totals *totals = nullptr,
            const QString &home = QDir::homePath(), Recorder *recorder = nullptr);
bool trash(const QStringList &paths, QString *error, Totals *totals = nullptr,
           const QString &home = QDir::homePath(), Recorder *recorder = nullptr);

// Quick operations, fine to call on the GUI thread.
bool makeFolder(const QString &path, QString *error);
bool makeFile(const QString &path, QString *error);
// `newName` is a plain name, in the same folder.
bool rename(const QString &path, const QString &newName, QString *error);

// Size of a file, or of everything in a folder (links are not followed).
qint64 sizeOf(const QString &path);

// Whether `name` can be given to a new file or folder, or used in a rename.
// The rules are the strictest of the systems the app runs on, so that files
// made on one stay valid on the others. If not, `reason` says why not.
bool isAllowedName(const QString &name, QString *reason = nullptr);

// The first free numbered name for `name` in `folder`: "report 2.pdf" beside
// "report.pdf", then "report 3.pdf", a dotfile numbered whole (".gitignore 2"),
// the number before the last extension otherwise. Taken is what the file
// system says, so a name that differs only by case counts as taken there.
// Nothing is created; the name only is computed.
QString nextFreeName(const QString &folder, const QString &name);

// What remove() and trash() refuse: `home`, any folder above it up to the
// root of its volume, and that root.
bool isProtected(const QString &path, const QString &home = QDir::homePath());

}  // namespace FileOps
