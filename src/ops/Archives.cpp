#include "ops/Archives.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <archive.h>
#include <archive_entry.h>

#include <algorithm>
#include <array>
#include <filesystem>
#include <vector>

namespace fs = std::filesystem;

namespace Archives {

namespace {

constexpr qint64 kChunkSize = 1024 * 1024;  // 1 MiB, matching FileOps::kChunkSize

fs::path toFsPath(const QString &qpath)
{
#ifdef Q_OS_WIN
    return fs::path(qpath.toStdWString());
#else
    return fs::path(QFile::encodeName(qpath).constData());
#endif
}

QString fromFsPath(const fs::path &p)
{
#ifdef Q_OS_WIN
    return QString::fromStdWString(p.wstring());
#else
    return QFile::decodeName(p.c_str());
#endif
}

QString stripArchiveExtension(const QString &fileName)
{
    const QString lower = fileName.toLower();
    if (lower.endsWith(QStringLiteral(".tar.gz")))
        return fileName.chopped(7);
    if (lower.endsWith(QStringLiteral(".tgz")))
        return fileName.chopped(4);
    if (lower.endsWith(QStringLiteral(".tar")))
        return fileName.chopped(4);
    if (lower.endsWith(QStringLiteral(".zip")))
        return fileName.chopped(4);
    return fileName;
}

bool openArchiveWrite(struct archive *a, const QString &path)
{
#ifdef Q_OS_WIN
    return archive_write_open_filename_w(a, path.toStdWString().c_str()) == ARCHIVE_OK;
#else
    return archive_write_open_filename(a, QFile::encodeName(path).constData()) == ARCHIVE_OK;
#endif
}

bool openArchiveRead(struct archive *a, const QString &path)
{
#ifdef Q_OS_WIN
    return archive_read_open_filename_w(a, path.toStdWString().c_str(), 65536) == ARCHIVE_OK;
#else
    return archive_read_open_filename(a, QFile::encodeName(path).constData(), 65536) == ARCHIVE_OK;
#endif
}

QString archiveErrorString(struct archive *a, const QString &fallback)
{
    const char *msg = archive_error_string(a);
    if (msg && *msg)
        return QString::fromUtf8(msg);
    return fallback;
}

// Validates an archive entry's path by splitting on both '/' and '\' on every
// platform, stripping one trailing separator, and checking every component
// against FileOps::isAllowedName.
bool validateEntryPath(const QString &rawPath, QStringList *componentsOut, QString *reason)
{
    QString normalized = rawPath;
    normalized.replace(QLatin1Char('\\'), QLatin1Char('/'));
    if (normalized.endsWith(QLatin1Char('/')))
        normalized.chop(1);
    if (normalized.isEmpty()) {
        if (reason)
            *reason = QStringLiteral("empty path");
        return false;
    }

    const QStringList parts = normalized.split(QLatin1Char('/'), Qt::KeepEmptyParts);
    for (const QString &part : parts) {
        if (part.isEmpty()) {
            if (reason)
                *reason = QStringLiteral("empty path component");
            return false;
        }
        QString why;
        if (!FileOps::isAllowedName(part, &why)) {
            if (reason)
                *reason = why;
            return false;
        }
    }
    if (componentsOut)
        *componentsOut = parts;
    return true;
}

struct MeasureResult {
    int files = 0;
    int folders = 0;
    qint64 bytes = 0;
};

bool measureSelection(const QStringList &sources, const QString &skipA, const QString &skipB,
                      MeasureResult *out, QString *error)
{
    std::error_code ec;
    const fs::path skipPathA = toFsPath(skipA);
    const fs::path skipPathB = toFsPath(skipB);

    for (const QString &src : sources) {
        const fs::path p = toFsPath(src);
        const fs::file_status st = fs::symlink_status(p, ec);
        if (ec || !fs::exists(st)) {
            if (error)
                *error = QStringLiteral("Source not found: %1").arg(src);
            return false;
        }
        if (p == skipPathA || p == skipPathB)
            continue;

        if (fs::is_symlink(st)) {
            out->files += 1;
        } else if (fs::is_directory(st)) {
            out->folders += 1;
            fs::recursive_directory_iterator it(p, fs::directory_options::skip_permission_denied, ec);
            fs::recursive_directory_iterator end;
            for (; it != end; it.increment(ec)) {
                if (ec) {
                    ec.clear();
                    continue;
                }
                const fs::path &ep = it->path();
                if (ep == skipPathA || ep == skipPathB)
                    continue;
                const fs::file_status est = it->symlink_status(ec);
                if (ec) {
                    ec.clear();
                    continue;
                }
                if (fs::is_symlink(est)) {
                    out->files += 1;
                } else if (fs::is_directory(est)) {
                    out->folders += 1;
                } else if (fs::is_regular_file(est)) {
                    out->files += 1;
                    out->bytes += static_cast<qint64>(fs::file_size(ep, ec));
                    if (ec)
                        ec.clear();
                }
            }
        } else if (fs::is_regular_file(st)) {
            out->files += 1;
            out->bytes += static_cast<qint64>(fs::file_size(p, ec));
            if (ec)
                ec.clear();
        }
    }
    return true;
}

bool writeEntryToArchive(struct archive *a, const fs::path &diskPath, const QString &arcName,
                         const fs::file_status &st, qint64 &doneUnits, qint64 totalUnits,
                         qint64 &bytesDone, qint64 bytesTotal, FileOps::Progress &progress,
                         QString *error, bool *stopped)
{
    struct archive_entry *entry = archive_entry_new();
    if (!entry) {
        if (error)
            *error = QStringLiteral("Out of memory creating archive entry");
        return false;
    }

    const QByteArray utf8Name = arcName.toUtf8();
    archive_entry_set_pathname_utf8(entry, utf8Name.constData());

    std::error_code ec;
    if (fs::is_symlink(st)) {
        const fs::path target = fs::read_symlink(diskPath, ec);
        archive_entry_set_filetype(entry, AE_IFLNK);
        archive_entry_set_perm(entry, 0777);
        archive_entry_set_symlink_utf8(entry, fromFsPath(target).toUtf8().constData());
        if (archive_write_header(a, entry) != ARCHIVE_OK) {
            if (error)
                *error = archiveErrorString(a, QStringLiteral("Failed to write symlink header"));
            archive_entry_free(entry);
            return false;
        }
        archive_entry_free(entry);
        doneUnits += 1;
        if (!progress.tick(doneUnits, totalUnits, bytesDone, bytesTotal, arcName)) {
            *stopped = true;
            return false;
        }
        return true;
    }

    if (fs::is_directory(st)) {
        archive_entry_set_filetype(entry, AE_IFDIR);
        archive_entry_set_perm(entry, 0755);
        if (archive_write_header(a, entry) != ARCHIVE_OK) {
            if (error)
                *error = archiveErrorString(a, QStringLiteral("Failed to write directory header"));
            archive_entry_free(entry);
            return false;
        }
        archive_entry_free(entry);
        doneUnits += 1;
        if (!progress.tick(doneUnits, totalUnits, bytesDone, bytesTotal, arcName)) {
            *stopped = true;
            return false;
        }
        return true;
    }

    if (fs::is_regular_file(st)) {
        const qint64 fileSize = static_cast<qint64>(fs::file_size(diskPath, ec));
        archive_entry_set_filetype(entry, AE_IFREG);
        archive_entry_set_perm(entry, 0644);
        archive_entry_set_size(entry, fileSize);
        if (archive_write_header(a, entry) != ARCHIVE_OK) {
            if (error)
                *error = archiveErrorString(a, QStringLiteral("Failed to write file header"));
            archive_entry_free(entry);
            return false;
        }
        archive_entry_free(entry);

        QFile f(fromFsPath(diskPath));
        if (!f.open(QIODevice::ReadOnly)) {
            if (error)
                *error = QStringLiteral("Cannot open %1: %2").arg(fromFsPath(diskPath), f.errorString());
            return false;
        }

        std::vector<char> buf(static_cast<size_t>(kChunkSize));
        while (!f.atEnd()) {
            const qint64 n = f.read(buf.data(), kChunkSize);
            if (n < 0) {
                if (error)
                    *error = QStringLiteral("Read error on %1: %2").arg(fromFsPath(diskPath), f.errorString());
                return false;
            }
            if (n > 0) {
                const la_ssize_t written = archive_write_data(a, buf.data(), static_cast<size_t>(n));
                if (written < 0) {
                    if (error)
                        *error = archiveErrorString(a, QStringLiteral("Failed to write archive data"));
                    return false;
                }
                bytesDone += n;
                doneUnits += n;
                if (!progress.tick(doneUnits, totalUnits, bytesDone, bytesTotal, arcName)) {
                    *stopped = true;
                    return false;
                }
            }
        }
        doneUnits += 1;
        if (!progress.tick(doneUnits, totalUnits, bytesDone, bytesTotal, arcName)) {
            *stopped = true;
            return false;
        }
        return true;
    }

    archive_entry_free(entry);
    return true;
}

void rollbackExtractHere(const std::vector<fs::path> &writtenPaths)
{
    std::error_code ec;
    for (auto it = writtenPaths.rbegin(); it != writtenPaths.rend(); ++it) {
        const fs::file_status st = fs::symlink_status(*it, ec);
        if (ec) {
            ec.clear();
            continue;
        }
        if (fs::is_directory(st)) {
            if (fs::is_empty(*it, ec))
                fs::remove(*it, ec);
        } else {
            fs::remove(*it, ec);
        }
        ec.clear();
    }
}

}  // namespace

Kind kindOf(const QString &path)
{
    const QString lower = QFileInfo(path).fileName().toLower();
    if (lower.endsWith(QStringLiteral(".zip")))
        return Kind::Zip;
    if (lower.endsWith(QStringLiteral(".tar.gz")) || lower.endsWith(QStringLiteral(".tgz"))
        || lower.endsWith(QStringLiteral(".tar")))
        return Kind::Tar;
    return Kind::None;
}

bool isArchive(const QString &path)
{
    return kindOf(path) != Kind::None;
}

QString archiveNameFor(const QStringList &sources, const QString &folder, Format format)
{
    const QString ext = (format == Format::Zip) ? QStringLiteral(".zip") : QStringLiteral(".tar");
    QString base;
    if (sources.size() == 1) {
        const QFileInfo fi(sources.first());
        if (fi.isDir()) {
            base = fi.fileName();
        } else {
            base = fi.completeBaseName();
            if (base.isEmpty())
                base = fi.fileName();
        }
    } else {
        base = QDir(folder).dirName();
        if (base.isEmpty())
            base = QStringLiteral("archive");
    }
    const QString candidate = base + ext;
    const QString fullPath = QDir(folder).filePath(candidate);
    std::error_code ec;
    if (!fs::exists(fs::symlink_status(toFsPath(fullPath), ec)))
        return fullPath;
    return QDir(folder).filePath(FileOps::nextFreeName(folder, candidate));
}

bool compress(const QStringList &sources, const QString &archivePath,
              FileOps::Progress &progress, QString *error,
              FileOps::Totals *totals)
{
    if (error)
        error->clear();

    if (sources.isEmpty()) {
        if (error)
            *error = QStringLiteral("Nothing selected to compress");
        return false;
    }

    const QString tempPath = archivePath + QStringLiteral(".rcpart");
    MeasureResult measured;
    if (!measureSelection(sources, archivePath, tempPath, &measured, error))
        return false;

    const qint64 totalUnits = measured.bytes + measured.files + measured.folders;
    if (!progress.tick(0, totalUnits, 0, measured.bytes, QString()))
        return false;

    std::error_code ec;
    fs::remove(toFsPath(tempPath), ec);
    ec.clear();

    struct archive *a = archive_write_new();
    if (!a) {
        if (error)
            *error = QStringLiteral("Out of memory creating archive writer");
        return false;
    }

    const bool isZip = archivePath.toLower().endsWith(QStringLiteral(".zip"));
    if (isZip)
        archive_write_set_format_zip(a);
    else
        archive_write_set_format_pax_restricted(a);

    if (!openArchiveWrite(a, tempPath)) {
        if (error)
            *error = archiveErrorString(a, QStringLiteral("Cannot open %1 for writing").arg(tempPath));
        archive_write_free(a);
        fs::remove(toFsPath(tempPath), ec);
        return false;
    }

    qint64 doneUnits = 0;
    qint64 bytesDone = 0;
    bool stopped = false;
    bool ok = true;

    const fs::path skipA = toFsPath(archivePath);
    const fs::path skipB = toFsPath(tempPath);

    for (const QString &src : sources) {
        const fs::path rootPath = toFsPath(src);
        if (rootPath == skipA || rootPath == skipB)
            continue;

        const fs::file_status st = fs::symlink_status(rootPath, ec);
        if (ec) {
            if (error)
                *error = QStringLiteral("Cannot stat %1").arg(src);
            ok = false;
            break;
        }

        const QString rootName = QFileInfo(src).fileName();
        if (!writeEntryToArchive(a, rootPath, rootName, st, doneUnits, totalUnits,
                                 bytesDone, measured.bytes, progress, error, &stopped)) {
            ok = false;
            break;
        }

        if (fs::is_directory(st) && !fs::is_symlink(st)) {
            fs::recursive_directory_iterator it(rootPath, fs::directory_options::skip_permission_denied, ec);
            fs::recursive_directory_iterator end;
            for (; it != end; it.increment(ec)) {
                if (ec) {
                    ec.clear();
                    continue;
                }
                const fs::path &ep = it->path();
                if (ep == skipA || ep == skipB)
                    continue;
                const fs::file_status est = it->symlink_status(ec);
                if (ec) {
                    ec.clear();
                    continue;
                }
                const fs::path rel = fs::relative(ep, rootPath, ec);
                if (ec) {
                    ec.clear();
                    continue;
                }
                const QString arcName = rootName + QLatin1Char('/') + fromFsPath(rel).replace(QLatin1Char('\\'), QLatin1Char('/'));
                if (!writeEntryToArchive(a, ep, arcName, est, doneUnits, totalUnits,
                                         bytesDone, measured.bytes, progress, error, &stopped)) {
                    ok = false;
                    break;
                }
            }
            if (!ok)
                break;
        }
    }

    if (ok && archive_write_close(a) != ARCHIVE_OK) {
        if (error)
            *error = archiveErrorString(a, QStringLiteral("Failed to finalize archive"));
        ok = false;
    }
    archive_write_free(a);

    if (!ok || stopped) {
        fs::remove(toFsPath(tempPath), ec);
        if (stopped && error)
            error->clear();
        return false;
    }

    // @MX:NOTE: [SPEC-ARCH-001]
    // @MX:REASON: the real name appears only when the job is complete; that invariant is what makes "leaves nothing behind" true.
    fs::rename(toFsPath(tempPath), toFsPath(archivePath), ec);
    if (ec) {
        if (error)
            *error = QStringLiteral("Failed to rename %1 to %2").arg(tempPath, archivePath);
        fs::remove(toFsPath(tempPath), ec);
        return false;
    }

    if (totals) {
        totals->files = measured.files;
        totals->folders = measured.folders;
        totals->bytes = measured.bytes;
    }
    return true;
}

bool extract(const QString &archivePath, const QString &targetFolder,
             bool freshFolder, FileOps::OverwritePrompt *prompt,
             FileOps::Progress &progress, QString *error,
             FileOps::Totals *totals, const Limits &limits)
{
    if (error)
        error->clear();

    const QFileInfo arcInfo(archivePath);
    if (!arcInfo.exists()) {
        if (error)
            *error = QStringLiteral("Archive not found: %1").arg(archivePath);
        return false;
    }
    const qint64 archiveSize = arcInfo.size();

    // @MX:WARN: [SPEC-ARCH-001]
    // @MX:REASON: nothing may be written before every entry's path and type has passed REQ-ARCH-007's checks; a new entry kind or path shape must be a validation change, not a writer's afterthought.
    qint64 listedEntries = 0;
    qint64 listedBytes = 0;
    {
        struct archive *a = archive_read_new();
        if (!a) {
            if (error)
                *error = QStringLiteral("Out of memory creating archive reader");
            return false;
        }
        archive_read_support_format_all(a);
        archive_read_support_filter_all(a);

        if (!openArchiveRead(a, archivePath)) {
            if (error)
                *error = archiveErrorString(a, QStringLiteral("Cannot open archive %1").arg(archivePath));
            archive_read_free(a);
            return false;
        }

        struct archive_entry *entry = nullptr;
        int r = ARCHIVE_OK;
        while ((r = archive_read_next_header(a, &entry)) == ARCHIVE_OK) {
            const char *raw = archive_entry_pathname_utf8(entry);
            if (!raw)
                raw = archive_entry_pathname(entry);
            const QString entryPath = raw ? QString::fromUtf8(raw) : QString();

            if (archive_entry_is_encrypted(entry) || archive_read_has_encrypted_entries(a) == 1) {
                if (error)
                    *error = QStringLiteral("Encrypted entry refused: %1").arg(entryPath);
                archive_read_free(a);
                return false;
            }

            if (archive_entry_hardlink(entry) != nullptr) {
                if (error)
                    *error = QStringLiteral("Hardlink entry refused: %1").arg(entryPath);
                archive_read_free(a);
                return false;
            }

            const mode_t ftype = archive_entry_filetype(entry);
            if (ftype != AE_IFREG && ftype != AE_IFDIR) {
                if (error)
                    *error = QStringLiteral("Unsupported entry type (symlink/special) refused: %1").arg(entryPath);
                archive_read_free(a);
                return false;
            }

            QStringList comps;
            QString why;
            if (!validateEntryPath(entryPath, &comps, &why)) {
                if (error)
                    *error = QStringLiteral("Unsafe entry path refused (%1): %2").arg(why, entryPath);
                archive_read_free(a);
                return false;
            }

            listedEntries += 1;
            if (listedEntries > limits.maxEntries) {
                if (error)
                    *error = QStringLiteral("Archive exceeds maximum entry count (%1)").arg(limits.maxEntries);
                archive_read_free(a);
                return false;
            }

            if (archive_entry_size_is_set(entry)) {
                const qint64 sz = archive_entry_size(entry);
                if (sz > 0)
                    listedBytes += sz;
            }

            if (listedBytes >= limits.maxBytes) {
                if (error)
                    *error = QStringLiteral("Archive exceeds maximum uncompressed size (%1 bytes)").arg(limits.maxBytes);
                archive_read_free(a);
                return false;
            }

            if (archiveSize > 0 && static_cast<double>(listedBytes) > static_cast<double>(archiveSize) * limits.maxRatio) {
                if (error)
                    *error = QStringLiteral("Archive exceeds maximum compression ratio (%1x)").arg(limits.maxRatio);
                archive_read_free(a);
                return false;
            }

            archive_read_data_skip(a);
        }

        if (r != ARCHIVE_EOF) {
            if (error)
                *error = archiveErrorString(a, QStringLiteral("Error reading archive %1").arg(archivePath));
            archive_read_free(a);
            return false;
        }
        archive_read_free(a);
    }

    if (limits.freeBytesOf) {
        const qint64 freeBytes = limits.freeBytesOf(targetFolder);
        if (freeBytes >= 0 && freeBytes < listedBytes + limits.spaceMargin) {
            if (error)
                *error = QStringLiteral("Not enough free disk space in %1").arg(targetFolder);
            return false;
        }
    }

    const qint64 totalUnits = listedBytes + listedEntries;
    if (!progress.tick(0, totalUnits, 0, listedBytes, QString()))
        return false;

    std::error_code ec;
    QString realFolder;
    QString workRoot;
    if (freshFolder) {
        const QString baseName = stripArchiveExtension(arcInfo.fileName());
        const QString direct = QDir(targetFolder).filePath(baseName);
        if (!fs::exists(fs::symlink_status(toFsPath(direct), ec)))
            realFolder = direct;
        else
            realFolder = QDir(targetFolder).filePath(FileOps::nextFreeName(targetFolder, baseName));
        ec.clear();
        workRoot = realFolder + QStringLiteral(".rcpart");
        fs::remove_all(toFsPath(workRoot), ec);
        ec.clear();
        fs::create_directories(toFsPath(workRoot), ec);
        if (ec) {
            if (error)
                *error = QStringLiteral("Cannot create temporary folder %1").arg(workRoot);
            return false;
        }
    } else {
        workRoot = targetFolder;
        fs::create_directories(toFsPath(workRoot), ec);
        ec.clear();
    }

    struct archive *a = archive_read_new();
    if (!a) {
        if (freshFolder)
            fs::remove_all(toFsPath(workRoot), ec);
        if (error)
            *error = QStringLiteral("Out of memory creating archive reader");
        return false;
    }
    archive_read_support_format_all(a);
    archive_read_support_filter_all(a);

    if (!openArchiveRead(a, archivePath)) {
        if (error)
            *error = archiveErrorString(a, QStringLiteral("Cannot open archive %1").arg(archivePath));
        archive_read_free(a);
        if (freshFolder)
            fs::remove_all(toFsPath(workRoot), ec);
        return false;
    }

    qint64 doneUnits = 0;
    qint64 bytesDone = 0;
    qint64 writtenEntries = 0;
    int filesOut = 0;
    int foldersOut = 0;
    bool stopped = false;
    bool failed = false;

    std::vector<fs::path> writtenPaths;
    QStringList askedFolders;
    FileOps::Existing allChoice = FileOps::Existing::Cancel;
    bool hasAllChoice = false;

    struct archive_entry *entry = nullptr;
    int r = ARCHIVE_OK;
    // @MX:WARN: [SPEC-ARCH-001]
    // @MX:REASON: the stop check sits between chunks and the failure path must run the rollback of §E.4; a whole-entry read here would hang big entries and drop Stop.
    while ((r = archive_read_next_header(a, &entry)) == ARCHIVE_OK) {
        if (limits.freeBytesOf) {
            const qint64 freeBytes = limits.freeBytesOf(targetFolder);
            if (freeBytes >= 0 && freeBytes < limits.spaceMargin) {
                if (error)
                    *error = QStringLiteral("Disk space ran out during extraction");
                failed = true;
                break;
            }
        }

        writtenEntries += 1;
        if (writtenEntries > limits.maxEntries) {
            if (error)
                *error = QStringLiteral("Archive exceeds maximum entry count (%1)").arg(limits.maxEntries);
            failed = true;
            break;
        }

        const char *raw = archive_entry_pathname_utf8(entry);
        if (!raw)
            raw = archive_entry_pathname(entry);
        const QString entryPath = raw ? QString::fromUtf8(raw) : QString();

        QStringList comps;
        if (!validateEntryPath(entryPath, &comps, nullptr)) {
            if (error)
                *error = QStringLiteral("Unsafe entry path refused: %1").arg(entryPath);
            failed = true;
            break;
        }

        const mode_t ftype = archive_entry_filetype(entry);
        const QString relPath = comps.join(QLatin1Char('/'));
        QString destQPath = QDir(workRoot).filePath(relPath);
        fs::path destPath = toFsPath(destQPath);

        if (ftype == AE_IFDIR) {
            if (!freshFolder) {
                const fs::file_status dstSt = fs::symlink_status(destPath, ec);
                ec.clear();
                if (fs::exists(dstSt)) {
                    if (fs::is_directory(dstSt)) {
                        // @MX:NOTE: [SPEC-ARCH-001]
                        // @MX:REASON: these rules mirror Engine::decide and Engine::decideAboutFolder (FileOps.cpp:303-426) on purpose; a change there is a change here, or the extract's answers drift from the copy's.
                        if (!askedFolders.contains(destQPath)) {
                            askedFolders.append(destQPath);
                            const FileOps::Existing ans = prompt ? prompt->askMerge(destQPath) : FileOps::Existing::Merge;
                            if (ans == FileOps::Existing::Cancel) {
                                stopped = true;
                                break;
                            }
                            if (ans == FileOps::Existing::Skip) {
                                doneUnits += 1;
                                if (!progress.tick(doneUnits, totalUnits, bytesDone, listedBytes, relPath)) {
                                    stopped = true;
                                    break;
                                }
                                continue;
                            }
                            if (ans == FileOps::Existing::Overwrite) {
                                fs::remove_all(destPath, ec);
                                ec.clear();
                            }
                        }
                    } else {
                        FileOps::Existing choice = hasAllChoice ? allChoice : FileOps::Existing::Cancel;
                        if (!hasAllChoice) {
                            const FileOps::Answer ans = prompt ? prompt->ask(destQPath, true) : FileOps::Answer(FileOps::Existing::Overwrite);
                            choice = ans.choice;
                            if (choice == FileOps::Existing::OverwriteAll || choice == FileOps::Existing::SkipAll) {
                                hasAllChoice = true;
                                allChoice = choice;
                            }
                        }
                        if (choice == FileOps::Existing::Cancel) {
                            stopped = true;
                            break;
                        }
                        if (choice == FileOps::Existing::Skip || choice == FileOps::Existing::SkipAll) {
                            doneUnits += 1;
                            if (!progress.tick(doneUnits, totalUnits, bytesDone, listedBytes, relPath)) {
                                stopped = true;
                                break;
                            }
                            continue;
                        }
                        fs::remove_all(destPath, ec);
                        ec.clear();
                    }
                }
            }

            if (!fs::exists(fs::symlink_status(destPath, ec))) {
                fs::create_directories(destPath, ec);
                if (ec) {
                    if (error)
                        *error = QStringLiteral("Cannot create folder %1").arg(destQPath);
                    failed = true;
                    break;
                }
                writtenPaths.push_back(destPath);
                foldersOut += 1;
            }
            ec.clear();
            doneUnits += 1;
            if (!progress.tick(doneUnits, totalUnits, bytesDone, listedBytes, relPath)) {
                stopped = true;
                break;
            }
            continue;
        }

        // Regular file
        const fs::path parentDir = destPath.parent_path();
        if (!parentDir.empty() && !fs::exists(fs::symlink_status(parentDir, ec))) {
            fs::create_directories(parentDir, ec);
            if (ec) {
                if (error)
                    *error = QStringLiteral("Cannot create parent folder for %1").arg(destQPath);
                failed = true;
                break;
            }
        }
        ec.clear();

        if (!freshFolder) {
            const fs::file_status dstSt = fs::symlink_status(destPath, ec);
            ec.clear();
            if (fs::exists(dstSt)) {
                FileOps::Answer ans;
                if (hasAllChoice) {
                    ans.choice = allChoice;
                } else if (prompt) {
                    ans = prompt->ask(destQPath, true);
                    if (ans.choice == FileOps::Existing::OverwriteAll || ans.choice == FileOps::Existing::SkipAll) {
                        hasAllChoice = true;
                        allChoice = ans.choice;
                    }
                } else {
                    ans.choice = FileOps::Existing::Overwrite;
                }

                if (ans.choice == FileOps::Existing::Cancel) {
                    stopped = true;
                    break;
                }
                if (ans.choice == FileOps::Existing::Skip || ans.choice == FileOps::Existing::SkipAll) {
                    archive_read_data_skip(a);
                    doneUnits += 1;
                    if (!progress.tick(doneUnits, totalUnits, bytesDone, listedBytes, relPath)) {
                        stopped = true;
                        break;
                    }
                    continue;
                }
                if (ans.choice == FileOps::Existing::Overwrite || ans.choice == FileOps::Existing::OverwriteAll) {
                    fs::remove_all(destPath, ec);
                    ec.clear();
                } else if (ans.choice == FileOps::Existing::KeepBoth) {
                    const QString parentQ = fromFsPath(parentDir);
                    const QString freeName = FileOps::nextFreeName(parentQ, QFileInfo(destQPath).fileName());
                    destQPath = QDir(parentQ).filePath(freeName);
                    destPath = toFsPath(destQPath);
                } else if (ans.choice == FileOps::Existing::Rename) {
                    const QString parentQ = fromFsPath(parentDir);
                    QString candidate = ans.name;
                    for (int tries = 0; tries < 3; ++tries) {
                        const QString candPath = QDir(parentQ).filePath(candidate);
                        if (!fs::exists(fs::symlink_status(toFsPath(candPath), ec))) {
                            destQPath = candPath;
                            destPath = toFsPath(destQPath);
                            break;
                        }
                        ec.clear();
                        if (prompt && tries < 2) {
                            const FileOps::Answer retry = prompt->ask(candPath, true);
                            if (retry.choice == FileOps::Existing::Cancel) {
                                stopped = true;
                                break;
                            }
                            candidate = retry.name;
                        }
                    }
                    if (stopped)
                        break;
                }
            }
        }

        QFile outFile(destQPath);
        if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            if (error)
                *error = QStringLiteral("Cannot write %1: %2").arg(destQPath, outFile.errorString());
            failed = true;
            break;
        }

        std::array<char, 65536> buf{};
        la_ssize_t n = 0;
        qint64 sinceTick = 0;
        while ((n = archive_read_data(a, buf.data(), buf.size())) > 0) {
            if (outFile.write(buf.data(), n) != n) {
                if (error)
                    *error = QStringLiteral("Write error on %1: %2").arg(destQPath, outFile.errorString());
                failed = true;
                break;
            }
            bytesDone += n;
            doneUnits += n;
            sinceTick += n;

            if (bytesDone >= limits.maxBytes) {
                if (error)
                    *error = QStringLiteral("Archive exceeds maximum uncompressed size (%1 bytes)").arg(limits.maxBytes);
                failed = true;
                break;
            }
            if (archiveSize > 0 && static_cast<double>(bytesDone) > static_cast<double>(archiveSize) * limits.maxRatio) {
                if (error)
                    *error = QStringLiteral("Archive exceeds maximum compression ratio (%1x)").arg(limits.maxRatio);
                failed = true;
                break;
            }

            if (sinceTick >= kChunkSize) {
                sinceTick = 0;
                if (!progress.tick(doneUnits, totalUnits, bytesDone, listedBytes, relPath)) {
                    stopped = true;
                    break;
                }
            }
        }

        outFile.close();
        if (n < 0 && !failed && !stopped) {
            if (error)
                *error = archiveErrorString(a, QStringLiteral("Error decompressing %1").arg(relPath));
            failed = true;
        }

        if (stopped) {
            fs::remove(destPath, ec);
            ec.clear();
            break;
        }
        if (failed) {
            fs::remove(destPath, ec);
            ec.clear();
            break;
        }

        writtenPaths.push_back(destPath);
        filesOut += 1;
        doneUnits += 1;
        if (!progress.tick(doneUnits, totalUnits, bytesDone, listedBytes, relPath)) {
            stopped = true;
            break;
        }
    }

    if (r != ARCHIVE_EOF && !stopped && !failed) {
        if (error)
            *error = archiveErrorString(a, QStringLiteral("Error reading archive %1").arg(archivePath));
        failed = true;
    }

    archive_read_free(a);

    if (stopped) {
        if (freshFolder)
            fs::remove_all(toFsPath(workRoot), ec);
        if (error)
            error->clear();
        return false;
    }

    if (failed) {
        if (freshFolder)
            fs::remove_all(toFsPath(workRoot), ec);
        else
            rollbackExtractHere(writtenPaths);
        return false;
    }

    if (freshFolder) {
        // @MX:NOTE: [SPEC-ARCH-001]
        // @MX:REASON: the real name appears only when the job is complete; that invariant is what makes "leaves nothing behind" true.
        fs::rename(toFsPath(workRoot), toFsPath(realFolder), ec);
        if (ec) {
            if (error)
                *error = QStringLiteral("Failed to rename %1 to %2").arg(workRoot, realFolder);
            fs::remove_all(toFsPath(workRoot), ec);
            return false;
        }
    }

    if (totals) {
        totals->files = filesOut;
        totals->folders = foldersOut;
        totals->bytes = bytesDone;
    }
    return true;
}

namespace {

QString normalizeInnerPath(QString p)
{
    p.replace(QLatin1Char('\\'), QLatin1Char('/'));
    while (p.startsWith(QLatin1StringView("./")))
        p.remove(0, 2);
    while (p.startsWith(QLatin1Char('/')))
        p.remove(0, 1);
    while (p.endsWith(QLatin1Char('/')))
        p.chop(1);
    return p;
}

}  // namespace

bool isBrowsableArchive(const QString &path)
{
    const QString lower = path.toLower();
    return lower.endsWith(QLatin1StringView(".zip"))
        || lower.endsWith(QLatin1StringView(".tar"))
        || lower.endsWith(QLatin1StringView(".tar.gz"))
        || lower.endsWith(QLatin1StringView(".tgz"))
        || lower.endsWith(QLatin1StringView(".tar.bz2"))
        || lower.endsWith(QLatin1StringView(".tar.xz"))
        || lower.endsWith(QLatin1StringView(".7z"))
        || lower.endsWith(QLatin1StringView(".rar"));
}

bool isWritableArchive(const QString &path)
{
    const QString lower = path.toLower();
    return lower.endsWith(QLatin1StringView(".zip"))
        || lower.endsWith(QLatin1StringView(".tar"))
        || lower.endsWith(QLatin1StringView(".tar.gz"))
        || lower.endsWith(QLatin1StringView(".tgz"))
        || lower.endsWith(QLatin1StringView(".7z"));
}

QString ArchivePath::toString() const
{
    if (archiveFile.isEmpty())
        return {};
    if (innerPath.isEmpty())
        return archiveFile + delimiter;
    return archiveFile + delimiter + innerPath;
}

bool ArchivePath::isArchivePath(const QString &path)
{
    return path.contains(delimiter);
}

ArchivePath ArchivePath::parse(const QString &path)
{
    const qsizetype idx = path.indexOf(delimiter);
    if (idx < 0)
        return {};
    ArchivePath result;
    result.archiveFile = path.left(idx);
    result.innerPath = normalizeInnerPath(path.mid(idx + delimiter.size()));
    return result;
}

QString ArchivePath::join(const QString &archiveFile, const QString &innerPath)
{
    if (archiveFile.isEmpty())
        return {};
    const QString norm = normalizeInnerPath(innerPath);
    if (norm.isEmpty())
        return archiveFile + delimiter;
    return archiveFile + delimiter + norm;
}

QString ArchivePath::parentOf(const QString &virtualPath)
{
    const ArchivePath parsed = parse(virtualPath);
    if (!parsed.isValid())
        return {};
    if (parsed.innerPath.isEmpty())
        return QFileInfo(parsed.archiveFile).path();
    const qsizetype lastSlash = parsed.innerPath.lastIndexOf(QLatin1Char('/'));
    if (lastSlash < 0)
        return join(parsed.archiveFile);
    return join(parsed.archiveFile, parsed.innerPath.left(lastSlash));
}

bool listEntries(const QString &archiveFile, const QString &innerPath,
                 QList<ArchiveEntry> *out, QString *error)
{
    if (out)
        out->clear();
    if (error)
        error->clear();

    if (!QFileInfo::exists(archiveFile)) {
        if (error)
            *error = QStringLiteral("Archive does not exist: %1").arg(archiveFile);
        return false;
    }

    struct archive *a = archive_read_new();
    if (!a) {
        if (error)
            *error = QStringLiteral("Failed to allocate archive reader");
        return false;
    }
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);

    const QByteArray encoded = QFile::encodeName(archiveFile);
    if (archive_read_open_filename(a, encoded.constData(), 65536) != ARCHIVE_OK) {
        if (error)
            *error = archiveErrorString(a, QStringLiteral("Cannot open archive %1").arg(archiveFile));
        archive_read_free(a);
        return false;
    }

    const QString normTarget = normalizeInnerPath(innerPath);
    const QString prefix = normTarget.isEmpty() ? QString() : normTarget + QLatin1Char('/');

    QHash<QString, ArchiveEntry> byName;
    struct archive_entry *entry = nullptr;
    int r = ARCHIVE_OK;
    bool failed = false;

    while ((r = archive_read_next_header(a, &entry)) == ARCHIVE_OK) {
        if (archive_entry_is_encrypted(entry)) {
            if (error)
                *error = QStringLiteral("Archive is password-protected");
            failed = true;
            break;
        }

        const char *rawPath = archive_entry_pathname_utf8(entry);
        if (!rawPath)
            rawPath = archive_entry_pathname(entry);
        if (!rawPath) {
            archive_read_data_skip(a);
            continue;
        }

        const QString rawQ = QString::fromUtf8(rawPath);
        const bool rawIsDir = (archive_entry_filetype(entry) == AE_IFDIR)
            || rawQ.endsWith(QLatin1Char('/'));
        const QString entryPath = normalizeInnerPath(rawQ);
        if (entryPath.isEmpty() || entryPath == QLatin1StringView(".")) {
            archive_read_data_skip(a);
            continue;
        }

        QString rest;
        if (prefix.isEmpty()) {
            rest = entryPath;
        } else {
            if (!entryPath.startsWith(prefix)) {
                archive_read_data_skip(a);
                continue;
            }
            rest = entryPath.mid(prefix.size());
        }

        if (rest.isEmpty()) {
            archive_read_data_skip(a);
            continue;
        }

        const qsizetype slashIdx = rest.indexOf(QLatin1Char('/'));
        if (slashIdx >= 0) {
            const QString childName = rest.left(slashIdx);
            if (!byName.contains(childName)) {
                ArchiveEntry synth;
                synth.name = childName;
                synth.innerPath = prefix.isEmpty() ? childName : prefix + childName;
                synth.isDir = true;
                byName.insert(childName, synth);
            }
        } else {
            ArchiveEntry item;
            item.name = rest;
            item.innerPath = entryPath;
            item.isDir = rawIsDir;
            item.isSymLink = (archive_entry_filetype(entry) == AE_IFLNK);
            item.size = item.isDir ? 0 : static_cast<qint64>(archive_entry_size(entry));
            if (archive_entry_mtime_is_set(entry))
                item.modified = QDateTime::fromSecsSinceEpoch(archive_entry_mtime(entry));
            byName.insert(rest, item);
        }

        archive_read_data_skip(a);
    }

    if (r != ARCHIVE_EOF && !failed) {
        if (error)
            *error = archiveErrorString(a, QStringLiteral("Error reading archive %1").arg(archiveFile));
        failed = true;
    }

    archive_read_free(a);

    if (failed)
        return false;

    if (out)
        *out = byName.values();
    return true;
}

bool extractEntries(const QString &archivePath, const QStringList &innerPaths,
                    const QString &targetFolder, FileOps::OverwritePrompt *prompt,
                    FileOps::Progress &progress, QString *error,
                    FileOps::Totals *totals, const Limits &limits)
{
    if (error)
        error->clear();
    if (innerPaths.isEmpty())
        return true;

    QStringList normTargets;
    normTargets.reserve(innerPaths.size());
    for (const QString &p : innerPaths) {
        const QString n = normalizeInnerPath(p);
        if (!n.isEmpty())
            normTargets.append(n);
    }
    if (normTargets.isEmpty())
        return true;

    auto matchTarget = [&](const QString &entryPath, QString *relOut) -> bool {
        for (const QString &t : normTargets) {
            if (entryPath == t || entryPath.startsWith(t + QLatin1Char('/'))) {
                const qsizetype slash = t.lastIndexOf(QLatin1Char('/'));
                const QString parentPrefix = slash >= 0 ? t.left(slash + 1) : QString();
                *relOut = parentPrefix.isEmpty() ? entryPath : entryPath.mid(parentPrefix.size());
                return true;
            }
        }
        return false;
    };

    const QFileInfo archInfo(archivePath);
    if (!archInfo.exists() || !archInfo.isFile()) {
        if (error)
            *error = QStringLiteral("Archive does not exist: %1").arg(archivePath);
        return false;
    }

    struct archive *a = archive_read_new();
    if (!a) {
        if (error)
            *error = QStringLiteral("Failed to allocate archive reader");
        return false;
    }
    archive_read_support_filter_all(a);
    archive_read_support_format_all(a);
    if (archive_read_open_filename(a, QFile::encodeName(archivePath).constData(), 65536) != ARCHIVE_OK) {
        if (error)
            *error = archiveErrorString(a, QStringLiteral("Cannot open archive %1").arg(archivePath));
        archive_read_free(a);
        return false;
    }

    std::error_code ec;
    fs::create_directories(toFsPath(targetFolder), ec);
    if (ec) {
        if (error)
            *error = QStringLiteral("Cannot create target folder %1").arg(targetFolder);
        archive_read_free(a);
        return false;
    }

    const qint64 archiveSize = archInfo.size();
    qint64 filesOut = 0;
    qint64 foldersOut = 0;
    qint64 bytesDone = 0;
    qint64 entryCount = 0;
    bool stopped = false;
    bool failed = false;
    bool skipAll = false;
    bool overwriteAll = false;

    struct archive_entry *entry = nullptr;
    int r = ARCHIVE_OK;
    while ((r = archive_read_next_header(a, &entry)) == ARCHIVE_OK) {
        if (archive_entry_is_encrypted(entry)) {
            if (error)
                *error = QStringLiteral("Archive is password-protected");
            failed = true;
            break;
        }
        const int ftype = archive_entry_filetype(entry);
        if (ftype == AE_IFLNK || archive_entry_hardlink(entry) != nullptr) {
            if (error)
                *error = QStringLiteral("Archive contains unsupported symlink or hardlink");
            failed = true;
            break;
        }

        const char *rawPath = archive_entry_pathname_utf8(entry);
        if (!rawPath)
            rawPath = archive_entry_pathname(entry);
        if (!rawPath) {
            archive_read_data_skip(a);
            continue;
        }
        const QString rawQ = QString::fromUtf8(rawPath);
        const QString entryPath = normalizeInnerPath(rawQ);
        QString relPath;
        if (!matchTarget(entryPath, &relPath) || relPath.isEmpty()) {
            archive_read_data_skip(a);
            continue;
        }

        // Basic path traversal check
        if (relPath.startsWith(QLatin1Char('/')) || relPath.contains(QLatin1StringView(".."))) {
            if (error)
                *error = QStringLiteral("Unsafe path in archive: %1").arg(relPath);
            failed = true;
            break;
        }

        if (++entryCount > limits.maxEntries) {
            if (error)
                *error = QStringLiteral("Archive exceeds maximum entry count");
            failed = true;
            break;
        }

        const QString destQ = targetFolder + QLatin1Char('/') + relPath;
        const fs::path destPath = toFsPath(destQ);
        const bool isDir = (ftype == AE_IFDIR) || rawQ.endsWith(QLatin1Char('/'));

        if (isDir) {
            fs::create_directories(destPath, ec);
            if (ec) {
                if (error)
                    *error = QStringLiteral("Failed to create directory %1").arg(destQ);
                failed = true;
                break;
            }
            foldersOut += 1;
            archive_read_data_skip(a);
            continue;
        }

        fs::create_directories(destPath.parent_path(), ec);
        ec.clear();

        if (QFileInfo::exists(destQ)) {
            if (skipAll) {
                archive_read_data_skip(a);
                continue;
            }
            if (!overwriteAll && prompt) {
                const FileOps::Answer ans = prompt->ask(destQ);
                if (ans.choice == FileOps::Existing::Cancel) {
                    stopped = true;
                    break;
                }
                if (ans.choice == FileOps::Existing::Skip) {
                    archive_read_data_skip(a);
                    continue;
                }
                if (ans.choice == FileOps::Existing::SkipAll) {
                    skipAll = true;
                    archive_read_data_skip(a);
                    continue;
                }
                if (ans.choice == FileOps::Existing::OverwriteAll) {
                    overwriteAll = true;
                }
            }
        }

        QFile outFile(destQ);
        if (!outFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
            if (error)
                *error = QStringLiteral("Cannot write %1").arg(destQ);
            failed = true;
            break;
        }

        const void *buff = nullptr;
        size_t size = 0;
        la_int64_t offset = 0;
        int dr = ARCHIVE_OK;
        while ((dr = archive_read_data_block(a, &buff, &size, &offset)) == ARCHIVE_OK) {
            if (size > 0) {
                if (outFile.write(static_cast<const char *>(buff), static_cast<qint64>(size)) != static_cast<qint64>(size)) {
                    if (error)
                        *error = QStringLiteral("Write error on %1").arg(destQ);
                    failed = true;
                    break;
                }
                bytesDone += static_cast<qint64>(size);
                if (bytesDone > limits.maxBytes ||
                    (archiveSize > 0 && static_cast<double>(bytesDone) > static_cast<double>(archiveSize) * limits.maxRatio)) {
                    if (error)
                        *error = QStringLiteral("Archive exceeds safety size/ratio limits");
                    failed = true;
                    break;
                }
            }
            if (!progress.tick(filesOut, 0, bytesDone, 0, relPath)) {
                stopped = true;
                break;
            }
        }
        outFile.close();
        if (dr != ARCHIVE_EOF && !failed && !stopped) {
            if (error)
                *error = archiveErrorString(a, QStringLiteral("Error decompressing %1").arg(relPath));
            failed = true;
        }
        if (failed || stopped) {
            fs::remove(destPath, ec);
            break;
        }
        filesOut += 1;
        if (!progress.tick(filesOut, 0, bytesDone, 0, relPath)) {
            stopped = true;
            break;
        }
    }

    if (r != ARCHIVE_EOF && !stopped && !failed) {
        if (error)
            *error = archiveErrorString(a, QStringLiteral("Error reading archive %1").arg(archivePath));
        failed = true;
    }

    archive_read_free(a);
    if (stopped || failed)
        return false;

    if (totals) {
        totals->files = filesOut;
        totals->folders = foldersOut;
        totals->bytes = bytesDone;
    }
    return true;
}

bool insertEntries(const QString &archivePath, const QString &innerDestDir,
                   const QStringList &sourcePaths,
                   FileOps::Progress &progress, QString *error,
                   FileOps::Totals *totals)
{
    if (error)
        error->clear();
    if (!isWritableArchive(archivePath)) {
        if (error)
            *error = QStringLiteral("Archive format is read-only: %1").arg(archivePath);
        return false;
    }
    if (sourcePaths.isEmpty())
        return true;

    const QString normDest = normalizeInnerPath(innerDestDir);
    const QString destPrefix = normDest.isEmpty() ? QString() : normDest + QLatin1Char('/');

    struct NewItem {
        QString fsPath;
        QString innerPath;
        bool isDir = false;
        qint64 size = 0;
    };
    QList<NewItem> newItems;
    QSet<QString> replacedPaths;

    std::function<void(const QString &, const QString &)> collectSource =
        [&](const QString &fsPath, const QString &inner) {
            const QFileInfo info(fsPath);
            if (!info.exists())
                return;
            NewItem item;
            item.fsPath = fsPath;
            item.innerPath = inner;
            item.isDir = info.isDir();
            item.size = info.isDir() ? 0 : info.size();
            newItems.append(item);
            replacedPaths.insert(inner);
            if (info.isDir()) {
                QDir d(fsPath);
                for (const QFileInfo &child : d.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden)) {
                    collectSource(child.absoluteFilePath(), inner + QLatin1Char('/') + child.fileName());
                }
            }
        };

    for (const QString &src : sourcePaths) {
        const QFileInfo info(src);
        if (!info.exists()) {
            if (error)
                *error = QStringLiteral("Source does not exist: %1").arg(src);
            return false;
        }
        collectSource(src, destPrefix + info.fileName());
    }

    const QString tempPath = archivePath + QStringLiteral(".rcpart");
    std::error_code ec;
    fs::remove(toFsPath(tempPath), ec);
    ec.clear();

    struct archive *out = archive_write_new();
    if (!out) {
        if (error)
            *error = QStringLiteral("Failed to allocate archive writer");
        return false;
    }
    const QString lower = archivePath.toLower();
    if (lower.endsWith(QLatin1StringView(".zip"))) {
        archive_write_set_format_zip(out);
    } else if (lower.endsWith(QLatin1StringView(".7z"))) {
        archive_write_set_format_7zip(out);
    } else if (lower.endsWith(QLatin1StringView(".tar.gz")) || lower.endsWith(QLatin1StringView(".tgz"))) {
        archive_write_set_format_pax_restricted(out);
        archive_write_add_filter_gzip(out);
    } else {
        archive_write_set_format_pax_restricted(out);
    }

    if (archive_write_open_filename(out, QFile::encodeName(tempPath).constData()) != ARCHIVE_OK) {
        if (error)
            *error = archiveErrorString(out, QStringLiteral("Cannot open temp archive %1").arg(tempPath));
        archive_write_free(out);
        fs::remove(toFsPath(tempPath), ec);
        return false;
    }

    bool stopped = false;
    bool failed = false;
    qint64 filesOut = 0;
    qint64 foldersOut = 0;
    qint64 bytesDone = 0;

    // 1. Copy existing entries that are not replaced
    if (QFileInfo::exists(archivePath)) {
        struct archive *in = archive_read_new();
        archive_read_support_filter_all(in);
        archive_read_support_format_all(in);
        if (archive_read_open_filename(in, QFile::encodeName(archivePath).constData(), 65536) != ARCHIVE_OK) {
            if (error)
                *error = archiveErrorString(in, QStringLiteral("Cannot read existing archive %1").arg(archivePath));
            archive_read_free(in);
            archive_write_free(out);
            fs::remove(toFsPath(tempPath), ec);
            return false;
        }
        struct archive_entry *entry = nullptr;
        int r = ARCHIVE_OK;
        while ((r = archive_read_next_header(in, &entry)) == ARCHIVE_OK) {
            const char *rawPath = archive_entry_pathname_utf8(entry);
            if (!rawPath)
                rawPath = archive_entry_pathname(entry);
            const QString entryPath = rawPath ? normalizeInnerPath(QString::fromUtf8(rawPath)) : QString();
            if (entryPath.isEmpty() || replacedPaths.contains(entryPath)) {
                archive_read_data_skip(in);
                continue;
            }
            if (archive_write_header(out, entry) != ARCHIVE_OK) {
                if (error)
                    *error = archiveErrorString(out, QStringLiteral("Failed writing header for %1").arg(entryPath));
                failed = true;
                break;
            }
            const void *buff = nullptr;
            size_t size = 0;
            la_int64_t offset = 0;
            int dr = ARCHIVE_OK;
            while ((dr = archive_read_data_block(in, &buff, &size, &offset)) == ARCHIVE_OK) {
                if (size > 0 && archive_write_data(out, buff, size) < 0) {
                    if (error)
                        *error = archiveErrorString(out, QStringLiteral("Failed writing data for %1").arg(entryPath));
                    failed = true;
                    break;
                }
                if (!progress.tick(filesOut, newItems.size(), bytesDone, 0, entryPath)) {
                    stopped = true;
                    break;
                }
            }
            if (failed || stopped)
                break;
        }
        if (r != ARCHIVE_EOF && !failed && !stopped) {
            if (error)
                *error = archiveErrorString(in, QStringLiteral("Error reading %1").arg(archivePath));
            failed = true;
        }
        archive_read_free(in);
    }

    // 2. Write new entries
    if (!failed && !stopped) {
        std::vector<char> buf(65536);
        for (const NewItem &item : newItems) {
            struct archive_entry *e = archive_entry_new();
            const QByteArray innerUtf8 = item.innerPath.toUtf8();
            archive_entry_set_pathname(e, innerUtf8.constData());
            if (item.isDir) {
                archive_entry_set_filetype(e, AE_IFDIR);
                archive_entry_set_perm(e, 0755);
                archive_entry_set_size(e, 0);
                if (archive_write_header(out, e) != ARCHIVE_OK) {
                    if (error)
                        *error = archiveErrorString(out, QStringLiteral("Failed writing dir %1").arg(item.innerPath));
                    failed = true;
                }
                archive_entry_free(e);
                if (failed)
                    break;
                foldersOut += 1;
            } else {
                archive_entry_set_filetype(e, AE_IFREG);
                archive_entry_set_perm(e, 0644);
                archive_entry_set_size(e, static_cast<la_int64_t>(item.size));
                if (archive_write_header(out, e) != ARCHIVE_OK) {
                    if (error)
                        *error = archiveErrorString(out, QStringLiteral("Failed writing file %1").arg(item.innerPath));
                    archive_entry_free(e);
                    failed = true;
                    break;
                }
                archive_entry_free(e);

                QFile f(item.fsPath);
                if (!f.open(QIODevice::ReadOnly)) {
                    if (error)
                        *error = QStringLiteral("Cannot read %1").arg(item.fsPath);
                    failed = true;
                    break;
                }
                while (!f.atEnd()) {
                    const qint64 n = f.read(buf.data(), static_cast<qint64>(buf.size()));
                    if (n < 0) {
                        if (error)
                            *error = QStringLiteral("Read error on %1").arg(item.fsPath);
                        failed = true;
                        break;
                    }
                    if (n > 0 && archive_write_data(out, buf.data(), static_cast<size_t>(n)) < 0) {
                        if (error)
                            *error = archiveErrorString(out, QStringLiteral("Write error for %1").arg(item.innerPath));
                        failed = true;
                        break;
                    }
                    bytesDone += n;
                    if (!progress.tick(filesOut, newItems.size(), bytesDone, 0, item.innerPath)) {
                        stopped = true;
                        break;
                    }
                }
                if (failed || stopped)
                    break;
                filesOut += 1;
            }
            if (!progress.tick(filesOut + foldersOut, newItems.size(), bytesDone, 0, item.innerPath)) {
                stopped = true;
                break;
            }
        }
    }

    if (failed || stopped) {
        archive_write_free(out);
        fs::remove(toFsPath(tempPath), ec);
        return false;
    }

    if (archive_write_close(out) != ARCHIVE_OK) {
        if (error)
            *error = archiveErrorString(out, QStringLiteral("Failed finalizing archive %1").arg(tempPath));
        archive_write_free(out);
        fs::remove(toFsPath(tempPath), ec);
        return false;
    }
    archive_write_free(out);

    fs::rename(toFsPath(tempPath), toFsPath(archivePath), ec);
    if (ec) {
        if (error)
            *error = QStringLiteral("Failed to replace %1").arg(archivePath);
        fs::remove(toFsPath(tempPath), ec);
        return false;
    }

    if (totals) {
        totals->files = filesOut;
        totals->folders = foldersOut;
        totals->bytes = bytesDone;
    }
    return true;
}

}  // namespace Archives
