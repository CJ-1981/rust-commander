#pragma once

#include "ops/FileOps.h"
#include "ops/Shell.h"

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
