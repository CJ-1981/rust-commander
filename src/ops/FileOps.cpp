#include "FileOps.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStorageInfo>

#include <filesystem>
#include <system_error>

#ifdef Q_OS_MACOS
#include <copyfile.h>
#endif

namespace fs = std::filesystem;

namespace {

constexpr qint64 kChunkSize = 1024 * 1024;          // large files are copied in pieces of this size
constexpr qint64 kFastCopyLimit = 8 * 1024 * 1024;  // up to this size a file is copied whole
constexpr int kMaxDepth = 64;                       // links to folders can't lead further than this

QString tr(const char *text)
{
    return QCoreApplication::translate("FileOps", text);
}

void clear(QString *error)
{
    if (error) {
        error->clear();
    }
}

// Records why an operation failed; an empty message means the user stopped it.
bool fail(QString *error, const QString &message)
{
    if (error) {
        *error = message;
    }
    return false;
}

bool fail(QString *error, const QString &path, const std::error_code &ec)
{
    return fail(error, QStringLiteral("%1: %2").arg(path, QString::fromStdString(ec.message())));
}

fs::path toPath(const QString &text)
{
#ifdef Q_OS_WIN
    return fs::path(text.toStdWString());
#else
    return fs::path(text.toStdString());
#endif
}

QString toQString(const fs::path &path)
{
#ifdef Q_OS_WIN
    return QString::fromStdWString(path.native());
#else
    return QString::fromStdString(path.native());
#endif
}

bool samePath(const QString &a, const QString &b)
{
#ifdef Q_OS_WIN
    return a.compare(b, Qt::CaseInsensitive) == 0;
#else
    return a == b;
#endif
}

bool tooDeep(const fs::path &path, QString *error)
{
    return fail(error, tr("%1: the folders are nested too deeply.").arg(toQString(path)));
}

#ifdef Q_OS_MACOS
// What a file has besides its bytes, Finder tags for instance, from one file
// to the other. Done explicitly: the system's own copy isn't counted on to.
void copyAttributes(const fs::path &from, const fs::path &to)
{
    const QByteArray fromName = QFile::encodeName(toQString(from));
    const QByteArray toName = QFile::encodeName(toQString(to));
    copyfile(fromName.constData(), toName.constData(), nullptr, COPYFILE_XATTR);
}
#endif

// A path with "." or ".." in it doesn't say where something ends up.
bool hasDotComponents(const QString &path)
{
    return path.contains(QRegularExpression(R"([/\]\.\.?([/\]|$))"));
}

// What there is to do for an item: its size, and how many files and folders
// it holds. Links are counted, what they point to is not.
struct Work {
    qint64 bytes = 0;
    qint64 files = 0;
    qint64 folders = 0;

    qint64 units() const { return bytes + files + folders; }
};

Work measure(const fs::path &path, int depth = 0)
{
    Work work;
    std::error_code ec;
    if (fs::is_symlink(path, ec)) {
        // Counted as a file; what it points to is not looked at.
        ++work.files;
        return work;
    }
    if (fs::is_directory(path, ec)) {
        ++work.folders;
        if (depth >= kMaxDepth) {
            return work;
        }
        std::error_code itError;
        fs::directory_iterator it(path, fs::directory_options::skip_permission_denied, itError);
        for (const fs::directory_entry &entry : it) {
            const Work inside = measure(entry.path(), depth + 1);
            work.bytes += inside.bytes;
            work.files += inside.files;
            work.folders += inside.folders;
        }
    } else {
        ++work.files;
        const auto size = fs::file_size(path, ec);
        if (!ec) {
            work.bytes = qint64(size);
        }
    }
    return work;
}

bool sameVolume(const fs::path &from, const fs::path &to)
{
    // Asked for folders that exist, since the target may not yet.
    const QStorageInfo source(toQString(from.parent_path()));
    const QStorageInfo target(toQString(to.parent_path()));
    return source.device() == target.device() && source.rootPath() == target.rootPath();
}

// Does the work for copy(), move() and remove().
class Engine {
public:
    Engine(FileOps::OverwritePrompt *prompt, FileOps::Progress &progress,
           FileOps::Recorder *recorder = nullptr)
        : m_prompt(prompt)
        , m_progress(progress)
        , m_recorder(recorder)
    {
    }

    // Whether the job can ask more than once (several items, or a folder).
    void setCanAskAgain(const QStringList &sources)
    {
        m_canAskAgain = sources.size() > 1;
        for (const QString &source : sources) {
            std::error_code ec;
            if (fs::is_directory(fs::symlink_status(toPath(source), ec))) {
                m_canAskAgain = true;
            }
        }
    }

    bool copy(const QStringList &sources, const QString &targetFolder, QString *error,
              FileOps::Totals *totals);
    bool move(const QStringList &sources, const QString &targetFolder,
              const FileOps::MoveOptions &options, QString *error, FileOps::Totals *totals);
    bool remove(const QStringList &paths, const QString &home, QString *error,
                FileOps::Totals *totals);

private:
    // Whether an item may be put onto a target path.
    enum class Placement {
        Go,      // the target is free, or something else
        Same,    // the target is the item itself: nothing to do
        Inside,  // the target lies inside a folder that is being copied
    };

    // What became of a target that was in the way.
    enum class Target {
        Free,     // it wasn't there, or it was removed: go ahead
        Skipped,  // left alone: on with the next item
        Stopped,  // the user cancelled
    };

    // What to do about a destination folder of the same name.
    enum class Folder {
        Merge,    // the contents go into what is there
        Replace,  // what is there is deleted before anything is written
        Skipped,  // both sides are left as they are
        Stopped,  // the user cancelled
    };

    bool begin(const QStringList &paths, QString *error);
    static Placement placement(const fs::path &from, const fs::path &to);
    // What to do about `target`, which exists. Keep both and Rename rewrite
    // it: the item is written under the free name beside it.
    FileOps::Answer decide(fs::path &target, QString *error);
    // Asks about `to` and, when the answer is "overwrite", makes room.
    Target clearTarget(fs::path &to, QString *error);
    // The old target first to the Trash, recorded as trashed, so that undo
    // can bring it back. False when the Trash was unavailable or refused:
    // the caller removes as before and marks the step not undoable.
    // @MX:WARN: [SPEC-UNDO-001] the old target now survives in the Trash, it is not destroyed; when the Trash is unavailable or refuses, the remove is as before and the step is marked not undoable — do not let a failed trash pass silently as a plain overwrite
    bool trashOldTarget(const fs::path &to);
    // What to do about a destination folder of the same name: the "all"
    // answers govern it, otherwise it is asked about once per job.
    Folder decideAboutFolder(const fs::path &to, QString *error);
    // `to` is by value: Keep both and Rename rewrite it before the write.
    bool copyEntry(const fs::path &from, fs::path to, int depth, QString *error);
    bool copyFile(const fs::path &from, const fs::path &to, QString *error);
    bool moveEntry(const fs::path &from, fs::path to, int depth,
                   const FileOps::MoveOptions &options, QString *error);
    // Removes `path` and what is in it, one entry at a time.
    bool removeTree(const fs::path &path, QString *error);
    bool tick(const QString &current, QString *error);
    void add(const Work &work);

    FileOps::OverwritePrompt *m_prompt;  // null when nothing can be asked
    FileOps::Progress &m_progress;
    // Where the completed writes are reported; null when nobody listens.
    // @MX:NOTE: [SPEC-UNDO-001] m_moving — copyEntry records (Created, Copied) only when it is not working for a move: moveEntry's cross-volume path calls copyEntry, and an unguarded recorder would journal one file three times (Created + Copied + Moved) instead of one Moved record
    FileOps::Recorder *m_recorder = nullptr;
    bool m_moving = false;
    bool m_skipAll = false;
    bool m_overwriteAll = false;
    // False while the job is one plain file: it can clash once, so there is
    // nothing for an "all" answer to apply to, and the question is told so.
    bool m_canAskAgain = true;
    // Destinations the folder question was answered for, and the answers,
    // in step: asked about once per destination folder and per job.
    QStringList m_askedMerge;
    QList<FileOps::Existing> m_mergeAnswers;
    qint64 m_done = 0;
    qint64 m_total = 0;
    // @MX:WARN: [AUTO] m_done stays units (bytes plus one per file and folder); m_doneBytes stays bytes. The two look alike and differ by the +1 per entry: feeding one into the other silently breaks the bar and the hold.
    // @MX:REASON: both counters move at the same places (begin, add, the fast copy, the chunk loop), so a mixed-up assignment still compiles and still counts.
    qint64 m_doneBytes = 0;
    qint64 m_totalBytes = 0;
    FileOps::Totals m_totals;
};

bool Engine::begin(const QStringList &paths, QString *error)
{
    m_total = 0;
    m_totalBytes = 0;
    for (const QString &path : paths) {
        const Work work = measure(toPath(QDir::cleanPath(path)));
        m_total += work.units();
        m_totalBytes += work.bytes;
    }
    return tick({}, error);
}

bool Engine::tick(const QString &current, QString *error)
{
    if (m_progress.tick(m_done, m_total, m_doneBytes, m_totalBytes, current)) {
        return true;
    }
    // Stopped by the user: no error to show.
    return fail(error, {});
}

void Engine::add(const Work &work)
{
    m_done += work.units();
    m_doneBytes += work.bytes;
    m_totals.bytes += work.bytes;
    m_totals.files += int(work.files);
    m_totals.folders += int(work.folders);
}

Engine::Placement Engine::placement(const fs::path &from, const fs::path &to)
{
    std::error_code ec;
    if (fs::equivalent(from, to, ec)) {
        return Placement::Same;
    }
    const QString source = toQString(from);
    const QString target = toQString(to);
    if (samePath(source, target)) {
        return Placement::Same;
    }
    // Inside the folder itself? Asked of each folder on the way up from the
    // target, as well as of the names: the same folder is reached under
    // another case of its name (APFS and NTFS ignore case) and through a
    // link, and the names don't show that. A link of the folder's own name is
    // a different matter: that is copied as what it is.
    if (!fs::is_symlink(from, ec) && fs::is_directory(from, ec)) {
        for (fs::path folder = to; !folder.empty(); folder = folder.parent_path()) {
            if (fs::equivalent(from, folder, ec)) {
                return Placement::Inside;
            }
            if (folder == folder.parent_path()) {
                break;
            }
        }
    }
    if (target.startsWith(source + QLatin1Char('/'))) {
        return Placement::Inside;
    }
    return Placement::Go;
}

FileOps::Answer Engine::decide(fs::path &target, QString *error)
{
    if (m_overwriteAll) {
        return {FileOps::Existing::Overwrite};
    }
    if (m_skipAll) {
        return {FileOps::Existing::Skip};
    }
    if (!m_prompt) {
        return {FileOps::Existing::Cancel};
    }
    FileOps::Answer answer = m_prompt->ask(toQString(target), m_canAskAgain);
    // A Rename answered with a name that is taken in the meantime is asked
    // about again; three re-asks at most, then the job fails with an error.
    int renameReasks = 0;
    while (true) {
        switch (answer.choice) {
        case FileOps::Existing::OverwriteAll:
            m_overwriteAll = true;
            return {FileOps::Existing::Overwrite};
        case FileOps::Existing::SkipAll:
            m_skipAll = true;
            return {FileOps::Existing::Skip};
        case FileOps::Existing::Cancel:
            fail(error, {});
            return answer;
        case FileOps::Existing::KeepBoth: {
            const fs::path folder = target.parent_path();
            target = folder
                     / toPath(FileOps::nextFreeName(toQString(folder),
                                                    toQString(target.filename())));
            return answer;
        }
        case FileOps::Existing::Rename: {
            const fs::path proposed = target.parent_path() / toPath(answer.name);
            std::error_code ec;
            if (!fs::exists(fs::symlink_status(proposed, ec))) {
                target = proposed;
                return answer;
            }
            if (++renameReasks > 3) {
                fail(error, tr("%1 already exists.").arg(toQString(proposed)));
                return answer;
            }
            answer = m_prompt->ask(toQString(target), m_canAskAgain);
            if (answer.choice == FileOps::Existing::Cancel) {
                fail(error, {});
                return answer;
            }
            break;  // answered otherwise: round the loop once more
        }
        case FileOps::Existing::Merge:
            // Never arrives here: the folder question is answered in the
            // folder branch of copyEntry and moveEntry.
            return answer;
        default:
            return answer;
        }
    }
}

Engine::Target Engine::clearTarget(fs::path &to, QString *error)
{
    std::error_code ec;
    if (!fs::exists(fs::symlink_status(to, ec))) {
        return Target::Free;
    }
    const FileOps::Answer answer = decide(to, error);
    switch (answer.choice) {
    case FileOps::Existing::Overwrite:
        // The old target is to be destroyed: to the Trash first, so that
        // undo can bring it back (SPEC-UNDO-001).
        // @MX:WARN: [SPEC-UNDO-001] the old target now survives in the Trash (see trashOldTarget); when the Trash is unavailable or refuses, the remove is as before and the step is marked not undoable — do not let a failed trash pass silently as a plain overwrite
        if (trashOldTarget(to)) {
            return Target::Free;
        }
        fs::remove_all(to, ec);
        if (ec) {
            fail(error, toQString(to), ec);
            return Target::Stopped;
        }
        if (m_recorder) {
            m_recorder->notUndoable(tr("%1 could not be moved to the Trash; it was removed for good.")
                                            .arg(toQString(to)));
        }
        return Target::Free;
    case FileOps::Existing::Skip:
        return Target::Skipped;
    case FileOps::Existing::KeepBoth:
    case FileOps::Existing::Rename:
        // The name was rewritten: the write goes to the free name beside it.
        return Target::Free;
    default:
        return Target::Stopped;
    }
}

bool Engine::trashOldTarget(const fs::path &to)
{
    if (!m_recorder || !QFile::supportsMoveToTrash()) {
        return false;
    }
    QString pathInTrash;
    if (!QFile::moveToTrash(toQString(to), &pathInTrash)) {
        return false;
    }
    m_recorder->trashed(toQString(to), pathInTrash);
    if (pathInTrash.isEmpty()) {
        // In the Trash, but where is not known: the step cannot be undone.
        m_recorder->notUndoable(tr("%1 was moved to the Trash, but where is not known.")
                                        .arg(toQString(to)));
    }
    return true;
}

Engine::Folder Engine::decideAboutFolder(const fs::path &to, QString *error)
{
    // The "all" answers govern every target of the job, folders included,
    // and are not asked about again.
    if (m_overwriteAll) {
        return Folder::Replace;
    }
    if (m_skipAll) {
        return Folder::Skipped;
    }
    // Asked about once per destination folder and per job; a second source
    // item that meets the same destination follows the stored answer.
    const QString key = QDir::cleanPath(toQString(to));
    const int answeredAt = m_askedMerge.indexOf(key);
    if (answeredAt >= 0) {
        return m_mergeAnswers.at(answeredAt) == FileOps::Existing::Overwrite ? Folder::Replace
               : m_mergeAnswers.at(answeredAt) == FileOps::Existing::Skip    ? Folder::Skipped
                                                                             : Folder::Merge;
    }
    if (!m_prompt) {
        return Folder::Stopped;
    }
    const FileOps::Existing answer = m_prompt->askMerge(toQString(to));
    m_askedMerge.append(key);
    m_mergeAnswers.append(answer);
    switch (answer) {
    case FileOps::Existing::Merge:
        return Folder::Merge;
    case FileOps::Existing::Overwrite:
        return Folder::Replace;
    case FileOps::Existing::Skip:
        return Folder::Skipped;
    default:
        fail(error, {});  // Cancel: stopped by the user, as everywhere
        return Folder::Stopped;
    }
}

// Copies `from` onto `to`, which must not exist yet.
bool Engine::copyFile(const fs::path &from, const fs::path &to, QString *error)
{
    std::error_code ec;
    const auto size = fs::file_size(from, ec);
    const qint64 bytes = ec ? 0 : qint64(size);

    if (bytes <= kFastCopyLimit) {
        // One call: small enough that there is nothing to show in between.
        fs::copy_file(from, to, fs::copy_options::none, ec);
        if (ec) {
            return fail(error, toQString(from), ec);
        }
        // Not every system keeps the date and the permissions with the file.
        std::error_code meta;
        fs::last_write_time(to, fs::last_write_time(from, meta), meta);
        fs::permissions(to, fs::status(from, meta).permissions(), fs::perm_options::replace, meta);
#ifdef Q_OS_MACOS
        copyAttributes(from, to);
#endif
        m_done += bytes;
        m_doneBytes += bytes;
        m_totals.bytes += bytes;
        return true;
    }

    // In pieces, so that progress can be seen and the copy stopped.
    QFile source(toQString(from));
    QFile target(toQString(to));
    if (!source.open(QIODevice::ReadOnly)) {
        return fail(error, QStringLiteral("%1: %2").arg(toQString(from), source.errorString()));
    }
    if (!target.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return fail(error, QStringLiteral("%1: %2").arg(toQString(to), target.errorString()));
    }
    QByteArray buffer(int(kChunkSize), Qt::Uninitialized);
    while (true) {
        const qint64 read = source.read(buffer.data(), buffer.size());
        if (read < 0) {
            return fail(error, QStringLiteral("%1: %2").arg(toQString(from), source.errorString()));
        }
        if (read == 0) {
            break;
        }
        if (target.write(buffer.constData(), read) != read) {
            return fail(error, QStringLiteral("%1: %2").arg(toQString(to), target.errorString()));
        }
        m_done += read;
        m_doneBytes += read;
        if (!tick(toQString(to), error)) {
            target.close();
            fs::remove(to, ec);  // not half a file
            return false;
        }
    }
    target.setPermissions(source.permissions());
    target.setFileTime(source.fileTime(QFileDevice::FileModificationTime),
                       QFileDevice::FileModificationTime);
#ifdef Q_OS_MACOS
    copyAttributes(from, to);
#endif
    m_totals.bytes += bytes;
    return true;
}

bool Engine::copyEntry(const fs::path &from, fs::path to, int depth, QString *error)
{
    if (depth > kMaxDepth) {
        return tooDeep(from, error);
    }
    std::error_code ec;
#ifdef Q_OS_UNIX
    if (fs::is_symlink(from, ec)) {
        // The link itself is copied, not what it points to.
        const fs::path linkTarget = fs::read_symlink(from, ec);
        if (ec) {
            return fail(error, toQString(from), ec);
        }
        switch (clearTarget(to, error)) {
        case Target::Free:
            break;
        case Target::Skipped:
            return true;
        case Target::Stopped:
            return false;
        }
        if (!QFile::link(toQString(linkTarget), toQString(to))) {
            return fail(error, tr("%1: the link could not be created.").arg(toQString(to)));
        }
        // Recorded where it was written to: the Keep-both rewrite in
        // clearTarget has happened by now.
        if (!m_moving && m_recorder) {
            m_recorder->copied(toQString(from), toQString(to));
        }
        add(Work{.files = 1});
        return tick(toQString(to), error);
    }
#endif
    if (fs::is_directory(from, ec)) {
        bool merge = false;
        if (fs::exists(fs::symlink_status(to, ec))) {
            if (fs::is_directory(to, ec) && !fs::is_symlink(to, ec)) {
                // A folder of that name is there already. The job's own
                // items are asked about; folders deeper inside a merged or
                // replaced folder keep merging silently.
                if (depth > 0) {
                    merge = true;
                } else {
                    switch (decideAboutFolder(to, error)) {
                    case Folder::Merge:
                        merge = true;
                        break;
                    case Folder::Replace: {
                        // @MX:WARN: [SPEC-UNDO-001] the Replace branch of a folder clash now moves the destination to the Trash before anything is written (see trashOldTarget); when the Trash is unavailable or refuses, the remove is as before and the step is marked not undoable — do not let a failed trash pass silently as a plain overwrite
                        // @MX:REASON: the old destination was destroyed outright; since SPEC-UNDO-001 it survives in the Trash and one undo press brings it back
                        std::error_code rmError;
                        if (trashOldTarget(to)) {
                            break;
                        }
                        fs::remove_all(to, rmError);
                        if (rmError) {
                            return fail(error, toQString(to), rmError);
                        }
                        if (m_recorder) {
                            m_recorder->notUndoable(
                                    tr("%1 could not be moved to the Trash; it was removed for good.")
                                            .arg(toQString(to)));
                        }
                        break;
                    }
                    case Folder::Skipped:
                        return true;  // both sides stay as they are
                    case Folder::Stopped:
                        return false;
                    }
                }
            } else {
                switch (clearTarget(to, error)) {
                case Target::Free:
                    break;
                case Target::Skipped:
                    return true;
                case Target::Stopped:
                    return false;
                }
            }
        }
        if (!merge) {
            fs::create_directory(to, ec);
            if (ec) {
                return fail(error, toQString(to), ec);
            }
            // A folder the copy made, not one it merged into; never for a
            // move, whose copyEntry calls are not its own writes.
            if (!m_moving && m_recorder) {
                m_recorder->created(toQString(to));
            }
        }
        add(Work{.folders = 1});
        if (!tick(toQString(to), error)) {
            return false;
        }
        std::error_code itError;
        fs::directory_iterator it(from, fs::directory_options::skip_permission_denied, itError);
        if (itError) {
            return fail(error, toQString(from), itError);
        }
        for (const fs::directory_entry &entry : it) {
            if (!copyEntry(entry.path(), to / entry.path().filename(), depth + 1, error)) {
                return false;
            }
        }
        // The folder's own date, last, after its contents changed it.
        std::error_code meta;
        fs::last_write_time(to, fs::last_write_time(from, meta), meta);
        return true;
    }

    // A file.
    switch (clearTarget(to, error)) {
    case Target::Free:
        break;
    case Target::Skipped:
        return true;
    case Target::Stopped:
        return false;
    }
    if (!copyFile(from, to, error)) {
        return false;
    }
    // Recorded where it was written to: the Keep-both rewrite in clearTarget
    // has happened by now. Never for a move, whose copyEntry calls are not
    // its own writes.
    if (!m_moving && m_recorder) {
        m_recorder->copied(toQString(from), toQString(to));
    }
    add(Work{.files = 1});
    return tick(toQString(to), error);
}

bool Engine::moveEntry(const fs::path &from, fs::path to, int depth,
                       const FileOps::MoveOptions &options, QString *error)
{
    if (depth > kMaxDepth) {
        return tooDeep(from, error);
    }
    std::error_code ec;
    const bool isLink = fs::is_symlink(from, ec);
    const bool isFolder = !isLink && fs::is_directory(from, ec);

    if (isFolder && fs::exists(to, ec) && fs::is_directory(to, ec) && !fs::is_symlink(to, ec)) {
        // A folder of that name is there already. (A link of that name is
        // not a folder of that name, as in a copy: what is in the way is
        // asked about below.) The job's own items are asked about; folders
        // deeper inside keep merging silently.
        if (depth > 0) {
            // Today's merge, unchanged: the contents move in.
            add(Work{.folders = 1});
            if (!tick(toQString(from), error)) {
                return false;
            }
            std::error_code itError;
            fs::directory_iterator it(from, fs::directory_options::skip_permission_denied, itError);
            if (itError) {
                return fail(error, toQString(from), itError);
            }
            for (const fs::directory_entry &entry : it) {
                if (!moveEntry(entry.path(), to / entry.path().filename(), depth + 1, options,
                               error)) {
                    return false;
                }
            }
            // What was skipped stays behind, and so does the folder then.
            fs::remove(from, ec);
            return true;
        }
        switch (decideAboutFolder(to, error)) {
        case Folder::Merge:
            // The contents move in one by one. What was skipped stays
            // behind, and so does the folder then: the bare fs::remove
            // below fails silently on the folder it could not empty.
            add(Work{.folders = 1});
            if (!tick(toQString(from), error)) {
                return false;
            }
            {
                std::error_code itError;
                fs::directory_iterator it(from, fs::directory_options::skip_permission_denied,
                                          itError);
                if (itError) {
                    return fail(error, toQString(from), itError);
                }
                for (const fs::directory_entry &entry : it) {
                    if (!moveEntry(entry.path(), to / entry.path().filename(), depth + 1, options,
                                   error)) {
                        return false;
                    }
                }
            }
            fs::remove(from, ec);
            return true;
        case Folder::Replace:
            // As in a copy (see the WARN there): what is at the destination
            // is moved to the Trash before anything is written. The source
            // then goes over whole through the whole-item path below.
            // @MX:WARN: [SPEC-UNDO-001] the Replace branch of a folder clash now moves the destination to the Trash before anything is written (see trashOldTarget); when the Trash is unavailable or refuses, the remove is as before and the step is marked not undoable — do not let a failed trash pass silently as a plain overwrite
            if (trashOldTarget(to)) {
                break;
            }
            fs::remove_all(to, ec);
            if (ec) {
                return fail(error, toQString(to), ec);
            }
            if (m_recorder) {
                m_recorder->notUndoable(
                        tr("%1 could not be moved to the Trash; it was removed for good.")
                                .arg(toQString(to)));
            }
            break;
        case Folder::Skipped:
            return true;  // without fs::remove(from): the source folder stays
        case Folder::Stopped:
            return false;
        }
    }

    switch (clearTarget(to, error)) {
    case Target::Free:
        break;
    case Target::Skipped:
        return true;
    case Target::Stopped:
        return false;
    }

    // A rename keeps a file's dates and attributes as they are.
    const Work work = measure(from);
    if (options.renameOnSameVolume) {
        const bool same = sameVolume(from, to);
        fs::rename(from, to, ec);
        if (!ec) {
            // One Moved record per moved entry, however the engine carried
            // it out — a rename here, a copy and a delete below.
            if (m_recorder) {
                m_recorder->moved(toQString(from), toQString(to));
            }
            add(work);
            return tick(toQString(to), error);
        }
        if (same) {
            return fail(error, toQString(from), ec);
        }
        // Another volume after all: fall through to copying.
    }

    // The copyEntry calls above record nothing for a move (m_moving); the
    // move itself is the one record, once the source is really gone.
    if (!copyEntry(from, to, depth, error)) {
        return false;
    }
    fs::remove_all(from, ec);
    if (ec) {
        return fail(error, toQString(from), ec);
    }
    if (m_recorder) {
        m_recorder->moved(toQString(from), toQString(to));
    }
    return true;
}

bool Engine::copy(const QStringList &sources, const QString &targetFolder, QString *error,
                  FileOps::Totals *totals)
{
    if (!begin(sources, error)) {
        return false;
    }
    const fs::path folder = toPath(QDir::cleanPath(targetFolder));
    for (const QString &source : sources) {
        const fs::path from = toPath(QDir::cleanPath(source));
        const fs::path to = folder / from.filename();
        // Said before anything in the way is touched: a selection can be out
        // of date, and what is asked to be copied may have been moved away.
        std::error_code missing;
        if (!fs::exists(fs::symlink_status(from, missing))) {
            return fail(error, source, std::make_error_code(std::errc::no_such_file_or_directory));
        }
        const Placement placement = Engine::placement(from, to);
        if (placement == Placement::Inside) {
            return fail(error, tr("%1 can't be copied into itself.").arg(source));
        }
        if (placement == Placement::Go && !copyEntry(from, to, 0, error)) {
            return false;
        }
    }
    if (totals) {
        *totals = m_totals;
    }
    return true;
}

bool Engine::move(const QStringList &sources, const QString &targetFolder,
                  const FileOps::MoveOptions &options, QString *error, FileOps::Totals *totals)
{
    // The whole job is a move: what its copying path writes is not recorded
    // as a copy's (see m_moving).
    m_moving = true;
    if (!begin(sources, error)) {
        return false;
    }
    const fs::path folder = toPath(QDir::cleanPath(targetFolder));
    for (const QString &source : sources) {
        const fs::path from = toPath(QDir::cleanPath(source));
        const fs::path to = folder / from.filename();
        // As in copy(): nothing in the way is touched for a source that is gone.
        std::error_code missing;
        if (!fs::exists(fs::symlink_status(from, missing))) {
            return fail(error, source, std::make_error_code(std::errc::no_such_file_or_directory));
        }
        const Placement placement = Engine::placement(from, to);
        if (placement == Placement::Inside) {
            return fail(error, tr("%1 can't be moved into itself.").arg(source));
        }
        if (placement == Placement::Go && !moveEntry(from, to, 0, options, error)) {
            return false;
        }
    }
    if (totals) {
        *totals = m_totals;
    }
    return true;
}

bool Engine::remove(const QStringList &paths, const QString &home, QString *error,
                    FileOps::Totals *totals)
{
    // Looked at before anything else, so that a protected folder costs no
    // time and runs no risk, whatever else goes wrong.
    for (const QString &path : paths) {
        if (FileOps::isProtected(path, home)) {
            return fail(error, tr("%1 is never deleted.").arg(path));
        }
    }
    if (!begin(paths, error)) {
        return false;
    }
    for (const QString &path : paths) {
        const fs::path target = toPath(QDir::cleanPath(path));
        // One entry at a time, so that there is something left to stop.
        if (!removeTree(target, error)) {
            return false;
        }
    }
    if (totals) {
        *totals = m_totals;
    }
    return true;
}

// Removes `path` and what is in it, reporting after each entry. Links are
// not followed. False when the user stopped it or something went wrong.
bool Engine::removeTree(const fs::path &path, QString *error)
{
    std::error_code ec;
    if (!fs::is_directory(fs::symlink_status(path, ec))) {
        // A file, a link, or something else: gone in one step.
        std::error_code sizeError;
        const auto size = fs::file_size(path, sizeError);
        fs::remove(path, ec);
        if (ec) {
            return fail(error, toQString(path), ec);
        }
        add(Work{.bytes = sizeError ? 0 : qint64(size), .files = 1});
        return tick(toQString(path), error);
    }
    std::error_code itError;
    fs::directory_iterator it(path, fs::directory_options::skip_permission_denied, itError);
    if (itError) {
        return fail(error, toQString(path), itError);
    }
    for (const fs::directory_entry &entry : it) {
        if (!removeTree(entry.path(), error)) {
            return false;
        }
    }
    fs::remove(path, ec);
    if (ec) {
        return fail(error, toQString(path), ec);
    }
    add(Work{.folders = 1});
    return tick(toQString(path), error);
}

}  // namespace

namespace FileOps {

bool copy(const QStringList &sources, const QString &targetFolder, OverwritePrompt &prompt,
          Progress &progress, QString *error, Totals *totals, Recorder *recorder)
{
    clear(error);
    Engine engine(&prompt, progress, recorder);
    engine.setCanAskAgain(sources);
    return engine.copy(sources, targetFolder, error, totals);
}

bool move(const QStringList &sources, const QString &targetFolder, OverwritePrompt &prompt,
          Progress &progress, QString *error, Totals *totals, const MoveOptions &options,
          Recorder *recorder)
{
    clear(error);
    Engine engine(&prompt, progress, recorder);
    engine.setCanAskAgain(sources);
    return engine.move(sources, targetFolder, options, error, totals);
}

// A delete for good records nothing: there is nothing to give back.
bool remove(const QStringList &paths, Progress &progress, QString *error, Totals *totals,
            const QString &home, Recorder *)
{
    clear(error);
    Engine engine(nullptr, progress);
    return engine.remove(paths, home, error, totals);
}

bool trash(const QStringList &paths, QString *error, Totals *totals, const QString &home,
           Recorder *recorder)
{
    clear(error);
    // Before anything else, as in remove().
    for (const QString &path : paths) {
        if (isProtected(path, home)) {
            return fail(error, tr("%1 is never deleted.").arg(path));
        }
    }
    Totals done;
    for (const QString &path : paths) {
        // While it is still there: whether it counts as a file or a folder.
        const bool folder = QFileInfo(path).isDir();
        // The static call's out-parameter is the path in the Trash, not an
        // error text. When it fails, the instance overload is asked for the
        // reason only — and if that succeeds where the static failed, the
        // item is in the Trash at an unknown place: recorded, but the step
        // it lands in is marked not undoable (the restore needs the path).
        QString pathInTrash;
        bool trashed = QFile::moveToTrash(path, &pathInTrash);
        if (!trashed) {
            pathInTrash.clear();
            QFile file(path);
            trashed = file.moveToTrash();
            if (!trashed) {
                const QString reason = file.errorString();
                return fail(error, reason.isEmpty()
                                       ? tr("%1 could not be moved to the Trash.").arg(path)
                                       : tr("%1 could not be moved to the Trash: %2")
                                                 .arg(path, reason));
            }
        }
        if (recorder) {
            recorder->trashed(path, pathInTrash);
            if (pathInTrash.isEmpty()) {
                recorder->notUndoable(tr("%1 is in the Trash, but where is not known; it cannot "
                                         "be brought back.")
                                              .arg(path));
            }
        }
        if (folder) {
            ++done.folders;
        } else {
            ++done.files;
        }
    }
    if (totals) {
        *totals = done;
    }
    return true;
}

bool makeFolder(const QString &path, QString *error)
{
    clear(error);
    if (hasDotComponents(path)) {
        return fail(error, tr("%1: \".\" and \"..\" can't be in a new folder's path.").arg(path));
    }
    std::error_code ec;
    if (fs::exists(fs::symlink_status(toPath(path), ec))) {
        return fail(error, tr("%1 already exists.").arg(path));
    }
    fs::create_directory(toPath(path), ec);
    if (ec) {
        return fail(error, path, ec);
    }
    return true;
}

bool makeFile(const QString &path, QString *error)
{
    clear(error);
    if (hasDotComponents(path)) {
        return fail(error, tr("%1: \".\" and \"..\" can't be in a new file's path.").arg(path));
    }
    std::error_code ec;
    if (fs::exists(fs::symlink_status(toPath(path), ec))) {
        return fail(error, tr("%1 already exists.").arg(path));
    }
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return fail(error, QStringLiteral("%1: %2").arg(path, file.errorString()));
    }
    return true;
}

bool rename(const QString &path, const QString &newName, QString *error)
{
    clear(error);
    QString reason;
    if (!isAllowedName(newName, &reason)) {
        return fail(error, reason);
    }
    const QFileInfo info(path);
    const QString target = info.dir().filePath(newName);
    std::error_code ec;
    if (fs::exists(fs::symlink_status(toPath(target), ec))
        && !fs::equivalent(toPath(info.absoluteFilePath()), toPath(target), ec)) {
        return fail(error, tr("%1 already exists.").arg(target));
    }
    fs::rename(toPath(info.absoluteFilePath()), toPath(target), ec);
    if (ec) {
        return fail(error, path, ec);
    }
    return true;
}

qint64 sizeOf(const QString &path)
{
    return measure(toPath(QDir::cleanPath(path))).bytes;
}

bool isAllowedName(const QString &name, QString *reason)
{
    const auto no = [reason](const QString &why) {
        if (reason) {
            *reason = why;
        }
        return false;
    };
    if (name.isEmpty()) {
        return no(tr("The name can't be empty."));
    }
    for (const QChar c : name) {
        if (c.unicode() < 0x20 || QStringLiteral("/\\:*?\"<>|").contains(c)) {
            return no(tr("The name can't contain / \\ : * ? \" < > | or control characters."));
        }
    }
    if (name.startsWith(QLatin1Char(' ')) || name.endsWith(QLatin1Char(' '))
        || name.endsWith(QLatin1Char('.'))) {
        return no(tr("The name can't start with a space, or end with a space or a dot."));
    }
    // Windows keeps these for devices.
    const QString base = name.section(QLatin1Char('.'), 0, 0).toUpper();
    const bool numbered = base.size() == 4 && base.at(3) >= QLatin1Char('1')
                          && base.at(3) <= QLatin1Char('9')
                          && (base.startsWith(QLatin1String("COM"))
                              || base.startsWith(QLatin1String("LPT")));
    if (numbered || base == QLatin1String("CON") || base == QLatin1String("PRN")
        || base == QLatin1String("AUX") || base == QLatin1String("NUL")) {
        return no(tr("\"%1\" is a name Windows keeps for devices.").arg(name));
    }
    if (reason) {
        reason->clear();
    }
    return true;
}

// The one place that computes "name 2". PaneWidget::unusedName deliberately
// does not split the extension — do not merge the two.
// @MX:ANCHOR: [AUTO] nextFreeName — the Keep both namer, reached by the engine and fit for the dialogs
// @MX:REASON: the "base 2" style and the extension split live here alone; a second namer would let the two drift apart
QString nextFreeName(const QString &folder, const QString &name)
{
    // Split at the last dot; a dot that starts the name is no split, so
    // ".gitignore" stays whole and ".config.json" splits as ".config" + ".json".
    QString base = name;
    QString extension;
    const int dot = name.lastIndexOf(QLatin1Char('.'));
    if (dot > 0) {
        base = name.left(dot);
        extension = name.mid(dot);
    }
    for (int n = 2;; ++n) {
        const QString candidate = base + QLatin1Char(' ') + QString::number(n) + extension;
        std::error_code ec;
        if (!fs::exists(fs::symlink_status(toPath(folder + QLatin1Char('/') + candidate), ec))) {
            return candidate;
        }
    }
}

bool isProtected(const QString &path, const QString &home)
{
    const fs::path target = toPath(QFileInfo(path).canonicalFilePath());
    if (target.empty()) {
        return false;
    }
    // The home folder, and everything above it up to the root of the volume.
    // Asked of the folders themselves (is this the same folder?), not only
    // of their names: the same folder is reached under other names, on macOS
    // through the firmlinks under /System/Volumes.
    std::error_code ec;
    for (fs::path folder = toPath(QFileInfo(home).canonicalFilePath()); !folder.empty();
         folder = folder.parent_path()) {
        if (fs::equivalent(target, folder, ec)) {
            return true;
        }
        if (folder == folder.parent_path()) {
            break;
        }
    }
    return false;
}

}  // namespace FileOps
