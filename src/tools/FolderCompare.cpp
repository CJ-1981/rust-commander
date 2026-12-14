#include "FolderCompare.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <system_error>
#include <vector>

namespace FolderCompare {

namespace {

constexpr qint64 kChunkBytes = 1024 * 1024;
constexpr int kEntriesPerReport = 64;
constexpr qint64 kDateToleranceMs = 2000;

#ifdef Q_OS_WIN
constexpr Qt::CaseSensitivity kNameCase = Qt::CaseInsensitive;
#else
constexpr Qt::CaseSensitivity kNameCase = Qt::CaseSensitive;
#endif

struct DiskEntry {
    QString name;
    QString path;
    bool isFolder = false;
    qint64 size = 0;
    QDateTime modified;
};

QString pairKey(const QString &name, bool isFolder)
{
    const QString norm = (kNameCase == Qt::CaseInsensitive) ? name.toLower() : name;
    return (isFolder ? QStringLiteral("D:") : QStringLiteral("F:")) + norm;
}

std::vector<DiskEntry> listFolder(const QString &folder, const std::atomic<bool> &stop,
                                  int &scanned, const Report &report, bool &stopped)
{
    std::vector<DiskEntry> out;
    if (folder.isEmpty()) {
        return out;
    }

    std::error_code ec;
    const std::filesystem::path root(folder.toStdString());
    std::filesystem::directory_iterator it(root, ec);
    if (ec) {
        return out;
    }

    for (const auto &dirEntry : it) {
        if (stop.load(std::memory_order_relaxed)) {
            stopped = true;
            break;
        }
        const QString path = QString::fromStdString(dirEntry.path().string());
        const QFileInfo info(path);
        DiskEntry entry;
        entry.name = info.fileName();
        entry.path = path;
        entry.isFolder = info.isDir();
        entry.size = entry.isFolder ? 0 : info.size();
        entry.modified = info.lastModified();
        out.push_back(std::move(entry));

        ++scanned;
        if (report && (scanned % kEntriesPerReport) == 0) {
            Progress p;
            p.entriesScanned = scanned;
            p.currentName = out.back().name;
            report(p);
        }
    }
    return out;
}

void incrementCount(Counts &c, Verdict v)
{
    switch (v) {
    case Verdict::OnlyLeft:
        ++c.onlyLeft;
        break;
    case Verdict::OnlyRight:
        ++c.onlyRight;
        break;
    case Verdict::Identical:
        ++c.identical;
        break;
    case Verdict::NewerLeft:
        ++c.newerLeft;
        break;
    case Verdict::NewerRight:
        ++c.newerRight;
        break;
    case Verdict::SizeDiffers:
        ++c.sizeDiffers;
        break;
    case Verdict::ContentDiffers:
        ++c.contentDiffers;
        break;
    case Verdict::BothFolders:
        ++c.bothFolders;
        break;
    }
}

bool isDifference(Verdict v)
{
    return v != Verdict::Identical && v != Verdict::BothFolders;
}

} // namespace

bool sameBytes(const QString &left, const QString &right, qint64 size, const std::atomic<bool> &stop,
               const Report &report)
{
    if (size == 0) {
        return true;
    }

    QFile lf(left);
    QFile rf(right);
    if (!lf.open(QIODevice::ReadOnly) || !rf.open(QIODevice::ReadOnly)) {
        return false;
    }

    std::vector<char> bufL(static_cast<size_t>(kChunkBytes));
    std::vector<char> bufR(static_cast<size_t>(kChunkBytes));
    qint64 bytesRead = 0;

    while (bytesRead < size) {
        if (stop.load(std::memory_order_relaxed)) {
            return false;
        }
        const qint64 toRead = std::min(kChunkBytes, size - bytesRead);
        const qint64 nL = lf.read(bufL.data(), toRead);
        const qint64 nR = rf.read(bufR.data(), toRead);
        if (nL != nR || nL <= 0) {
            return false;
        }
        if (std::memcmp(bufL.data(), bufR.data(), static_cast<size_t>(nL)) != 0) {
            return false;
        }
        bytesRead += nL;
        if (report) {
            Progress p;
            p.comparingBytes = true;
            p.bytesRead = bytesRead;
            p.bytesTotal = size;
            report(p);
        }
    }
    return true;
}

Result compare(const Options &options, const std::atomic<bool> &stop, const Report &report)
{
    Result result;
    result.compareContent = options.compareContent;

    int scanned = 0;
    bool stopped = false;

    const std::vector<DiskEntry> rightList = listFolder(options.rightFolder, stop, scanned, report, stopped);
    if (stopped) {
        result.stopped = true;
        return result;
    }

    QHash<QString, int> rightIndex;
    rightIndex.reserve(static_cast<int>(rightList.size()));
    for (int i = 0; i < static_cast<int>(rightList.size()); ++i) {
        rightIndex.insert(pairKey(rightList[static_cast<size_t>(i)].name,
                                  rightList[static_cast<size_t>(i)].isFolder),
                          i);
    }

    std::vector<bool> rightMatched(rightList.size(), false);

    const std::vector<DiskEntry> leftList = listFolder(options.leftFolder, stop, scanned, report, stopped);

    for (const DiskEntry &le : leftList) {
        if (!stopped && stop.load(std::memory_order_relaxed)) {
            stopped = true;
            break;
        }

        const QString key = pairKey(le.name, le.isFolder);
        const auto it = rightIndex.constFind(key);

        Entry row;
        row.name = le.name;
        row.isFolder = le.isFolder;
        row.hasLeft = true;
        row.leftSize = le.size;
        row.leftModified = le.modified;
        row.leftPath = le.path;

        if (it == rightIndex.constEnd()) {
            row.verdict = Verdict::OnlyLeft;
        } else {
            const int rIdx = it.value();
            rightMatched[static_cast<size_t>(rIdx)] = true;
            const DiskEntry &re = rightList[static_cast<size_t>(rIdx)];

            row.hasRight = true;
            row.rightSize = re.size;
            row.rightModified = re.modified;
            row.rightPath = re.path;

            if (le.isFolder) {
                row.verdict = Verdict::BothFolders;
            } else if (le.size != re.size) {
                row.verdict = Verdict::SizeDiffers;
            } else if (options.compareContent) {
                if (sameBytes(le.path, re.path, le.size, stop, report)) {
                    row.verdict = Verdict::Identical;
                } else if (stop.load(std::memory_order_relaxed)) {
                    stopped = true;
                    break;
                } else {
                    row.verdict = Verdict::ContentDiffers;
                }
            } else {
                const qint64 diffMs = le.modified.msecsTo(re.modified);
                if (std::abs(diffMs) <= kDateToleranceMs) {
                    row.verdict = Verdict::Identical;
                } else if (diffMs < 0) {
                    row.verdict = Verdict::NewerLeft;
                } else {
                    row.verdict = Verdict::NewerRight;
                }
            }
        }

        incrementCount(result.counts, row.verdict);
        result.entries.append(std::move(row));
    }

    if (!stopped) {
        for (size_t i = 0; i < rightList.size(); ++i) {
            if (stop.load(std::memory_order_relaxed)) {
                stopped = true;
                break;
            }
            if (rightMatched[i]) {
                continue;
            }
            const DiskEntry &re = rightList[i];
            Entry row;
            row.name = re.name;
            row.isFolder = re.isFolder;
            row.verdict = Verdict::OnlyRight;
            row.hasRight = true;
            row.rightSize = re.size;
            row.rightModified = re.modified;
            row.rightPath = re.path;

            incrementCount(result.counts, row.verdict);
            result.entries.append(std::move(row));
        }
    }

    result.stopped = stopped;

    std::sort(result.entries.begin(), result.entries.end(), [](const Entry &a, const Entry &b) {
        const bool diffA = isDifference(a.verdict);
        const bool diffB = isDifference(b.verdict);
        if (diffA != diffB) {
            return diffA > diffB;
        }
        return QString::compare(a.name, b.name, Qt::CaseInsensitive) < 0;
    });

    return result;
}

QString verdictText(Verdict verdict)
{
    switch (verdict) {
    case Verdict::OnlyLeft:
        return QCoreApplication::translate("FolderCompare", "Only on left");
    case Verdict::OnlyRight:
        return QCoreApplication::translate("FolderCompare", "Only on right");
    case Verdict::Identical:
        return QCoreApplication::translate("FolderCompare", "Identical");
    case Verdict::NewerLeft:
        return QCoreApplication::translate("FolderCompare", "Newer on left");
    case Verdict::NewerRight:
        return QCoreApplication::translate("FolderCompare", "Newer on right");
    case Verdict::SizeDiffers:
        return QCoreApplication::translate("FolderCompare", "Different size");
    case Verdict::ContentDiffers:
        return QCoreApplication::translate("FolderCompare", "Different content");
    case Verdict::BothFolders:
        return QCoreApplication::translate("FolderCompare", "Folders on both sides");
    }
    return {};
}

QString summaryText(const Result &result)
{
    const Counts &c = result.counts;
    const int diffs = c.onlyLeft + c.onlyRight + c.newerLeft + c.newerRight + c.sizeDiffers + c.contentDiffers;
    if (diffs == 0 && !result.stopped) {
        if (c.bothFolders > 0) {
            return QCoreApplication::translate("FolderCompare",
                                               "The folders match (%1 folders on both sides)")
                .arg(c.bothFolders);
        }
        return QCoreApplication::translate("FolderCompare", "The folders match");
    }

    QStringList parts;
    if (c.onlyLeft > 0) {
        parts << QCoreApplication::translate("FolderCompare", "%1 only on the left").arg(c.onlyLeft);
    }
    if (c.onlyRight > 0) {
        parts << QCoreApplication::translate("FolderCompare", "%1 only on the right").arg(c.onlyRight);
    }
    if (c.newerLeft > 0) {
        parts << QCoreApplication::translate("FolderCompare", "%1 newer on the left").arg(c.newerLeft);
    }
    if (c.newerRight > 0) {
        parts << QCoreApplication::translate("FolderCompare", "%1 newer on the right").arg(c.newerRight);
    }
    if (c.sizeDiffers > 0) {
        parts << QCoreApplication::translate("FolderCompare", "%1 different size").arg(c.sizeDiffers);
    }
    if (c.contentDiffers > 0) {
        parts << QCoreApplication::translate("FolderCompare", "%1 different content").arg(c.contentDiffers);
    }
    if (c.identical > 0) {
        parts << QCoreApplication::translate("FolderCompare", "%1 identical").arg(c.identical);
    }
    if (c.bothFolders > 0) {
        parts << QCoreApplication::translate("FolderCompare", "%1 folders on both sides").arg(c.bothFolders);
    }

    QString text = parts.join(QStringLiteral(", "));
    if (result.stopped) {
        text = QCoreApplication::translate("FolderCompare", "Stopped — %1").arg(text);
    }
    return text;
}

QStringList pathsToMark(const Result &result, Side side)
{
    QStringList paths;
    for (const Entry &e : result.entries) {
        if (!isDifference(e.verdict)) {
            continue;
        }
        if (side == Side::Left) {
            if (e.hasLeft && e.verdict != Verdict::NewerRight) {
                paths.append(e.leftPath);
            }
        } else {
            if (e.hasRight && e.verdict != Verdict::NewerLeft) {
                paths.append(e.rightPath);
            }
        }
    }
    return paths;
}

} // namespace FolderCompare
