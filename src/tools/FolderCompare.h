#pragma once

#include <QDateTime>
#include <QString>
#include <QStringList>
#include <QVector>

#include <atomic>
#include <functional>

namespace FolderCompare {

enum class Verdict {
    OnlyLeft,
    OnlyRight,
    Identical,
    NewerLeft,
    NewerRight,
    SizeDiffers,
    ContentDiffers,
    BothFolders,
};

enum class Side {
    Left,
    Right,
};

struct Entry {
    QString name;
    bool isFolder = false;
    Verdict verdict = Verdict::Identical;

    bool hasLeft = false;
    qint64 leftSize = 0;
    QDateTime leftModified;
    QString leftPath;

    bool hasRight = false;
    qint64 rightSize = 0;
    QDateTime rightModified;
    QString rightPath;
};

struct Options {
    QString leftFolder;
    QString rightFolder;
    bool compareContent = false;
};

struct Progress {
    int entriesScanned = 0;
    bool comparingBytes = false;
    qint64 bytesRead = 0;
    qint64 bytesTotal = 0;
    QString currentName;
};

struct Counts {
    int onlyLeft = 0;
    int onlyRight = 0;
    int identical = 0;
    int newerLeft = 0;
    int newerRight = 0;
    int sizeDiffers = 0;
    int contentDiffers = 0;
    int bothFolders = 0;
};

struct Result {
    QVector<Entry> entries;
    Counts counts;
    bool stopped = false;
    bool compareContent = false;
};

using Report = std::function<void(const Progress &)>;

// @MX:NOTE: [SPEC-DIRCMP-001]
// @MX:REASON: runs on a worker thread; nothing here may touch a widget, and the stop flag is the only signal it listens to.
Result compare(const Options &options, const std::atomic<bool> &stop, const Report &report = {});

// @MX:WARN: [SPEC-DIRCMP-001]
// @MX:REASON: reads in chunks and checks stop between them; a whole-file readAll() here would hang multi-gigabyte pairs and make Stop useless.
bool sameBytes(const QString &left, const QString &right, qint64 size, const std::atomic<bool> &stop,
               const Report &report = {});

QString verdictText(Verdict verdict);
QString summaryText(const Result &result);
QStringList pathsToMark(const Result &result, Side side);

} // namespace FolderCompare
