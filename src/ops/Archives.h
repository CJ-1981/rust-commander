#pragma once

#include "ops/FileOps.h"
#include "ops/Shell.h"

#include <QDateTime>
#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

// Creating and extracting .zip, .tar, and .tar.gz/.tgz archives, without any
// user interface. Long jobs run on a worker thread (see OperationRunner) and
// report through FileOps::Progress and ask about clashes through
// FileOps::OverwritePrompt.
namespace Archives {

enum class Format { Zip, Tar };
enum class Kind { None, Zip, Tar };

enum class ExtractMode { Here, OwnFolder, OtherPane };
using enum ExtractMode;

struct Limits {
    double maxRatio = 200.0;
    qint64 maxBytes = 10LL << 30;       // 10 GB
    qint64 maxEntries = 1000000;        // 1,000,000 entries
    qint64 spaceMargin = 64LL << 20;    // 64 MiB headroom
    std::function<qint64(const QString &)> freeBytesOf = Shell::freeBytes;
};

// Recognises .zip, .tar, .tar.gz, .tgz (case-insensitive).
Kind kindOf(const QString &path);
bool isArchive(const QString &path);

// Recognises .zip, .tar, .tar.gz, .tgz, .tar.bz2, .tar.xz, .7z, .rar (case-insensitive).
bool isBrowsableArchive(const QString &path);
// Recognises writable archive formats (.zip, .tar, .tar.gz, .tgz, .7z).
bool isWritableArchive(const QString &path);

// Virtual path inside an archive using the explicit "::/" delimiter:
// e.g. "/path/to/archive.zip::/" (root) or "/path/to/archive.zip::/sub/dir".
struct ArchivePath {
    static constexpr QLatin1StringView delimiter{"::/"};

    QString archiveFile;
    QString innerPath;  // normalized: no leading or trailing '/'

    bool isValid() const { return !archiveFile.isEmpty(); }
    QString toString() const;

    static bool isArchivePath(const QString &path);
    static ArchivePath parse(const QString &path);
    static QString join(const QString &archiveFile, const QString &innerPath = {});
    static QString parentOf(const QString &virtualPath);
};

struct ArchiveEntry {
    QString name;
    QString innerPath;
    qint64 size = 0;
    QDateTime modified;
    bool isDir = false;
    bool isSymLink = false;
};

// Lists immediate children at `innerPath` (empty = archive root) of `archiveFile`.
// Synthesizes missing intermediate directory entries.
bool listEntries(const QString &archiveFile, const QString &innerPath,
                 QList<ArchiveEntry> *out, QString *error);

// Extracts only `innerPaths` (recursively for directories) from `archivePath`
// into `targetFolder`, enforcing safety limits and OverwritePrompt clashes.
bool extractEntries(const QString &archivePath, const QStringList &innerPaths,
                    const QString &targetFolder, FileOps::OverwritePrompt *prompt,
                    FileOps::Progress &progress, QString *error,
                    FileOps::Totals *totals = nullptr,
                    const Limits &limits = Limits());

// Inserts `sourcePaths` into `archivePath` under `innerDestDir` (empty = root),
// rebuilding atomically via a sibling `.rcpart` temp file.
// Refuses read-only archive formats (.rar, etc.).
bool insertEntries(const QString &archivePath, const QString &innerDestDir,
                   const QStringList &sourcePaths,
                   FileOps::Progress &progress, QString *error,
                   FileOps::Totals *totals = nullptr);

// One item: its base name (a file without its last extension, a folder by its
// name); several items: the folder shown's name. Taken names are numbered via
// FileOps::nextFreeName.
QString archiveNameFor(const QStringList &sources, const QString &folder, Format format);

// Compresses `sources` into `archivePath` (written to `<archivePath>.rcpart`
// first and renamed on success). A stopped compress removes the temp file.
bool compress(const QStringList &sources, const QString &archivePath,
              FileOps::Progress &progress, QString *error,
              FileOps::Totals *totals = nullptr);

// @MX:ANCHOR: [SPEC-ARCH-001]
// @MX:REASON: ARCH-002's archive reading (7-Zip/RAR browsing) starts from this signature and its listing pass rather than from a new reader.
bool extract(const QString &archivePath, const QString &targetFolder,
             bool freshFolder, FileOps::OverwritePrompt *prompt,
             FileOps::Progress &progress, QString *error,
             FileOps::Totals *totals = nullptr,
             const Limits &limits = Limits());

}  // namespace Archives
