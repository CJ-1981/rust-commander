#include <QtTest>

#include "helpers.h"
#include "ops/Archives.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <archive.h>
#include <archive_entry.h>

#include <cstring>
#include <vector>

namespace {

struct ScriptedPrompt : FileOps::OverwritePrompt {
    QList<FileOps::Answer> answers;
    QList<FileOps::Existing> mergeAnswers;
    QStringList askedTargets;
    QStringList askedFolders;

    FileOps::Answer ask(const QString &target) override
    {
        askedTargets.append(target);
        if (answers.isEmpty())
            return FileOps::Existing::Cancel;
        return answers.takeFirst();
    }

    FileOps::Existing askMerge(const QString &folder) override
    {
        askedFolders.append(folder);
        if (mergeAnswers.isEmpty())
            return FileOps::Existing::Cancel;
        return mergeAnswers.takeFirst();
    }
};

struct RecordingProgress : FileOps::Progress {
    struct Tick {
        qint64 done;
        qint64 total;
        qint64 bytesDone;
        qint64 bytesTotal;
        QString current;
    };
    QList<Tick> ticks;
    int stopAfter = -1;  // if >= 0, return false on tick index == stopAfter

    bool tick(qint64 done, qint64 total, const QString &current) override
    {
        return tick(done, total, 0, 0, current);
    }

    bool tick(qint64 done, qint64 total, qint64 bytesDone, qint64 bytesTotal,
              const QString &current) override
    {
        const int idx = ticks.size();
        ticks.append({done, total, bytesDone, bytesTotal, current});
        if (stopAfter >= 0 && idx >= stopAfter)
            return false;
        return true;
    }
};

void writeFileBytes(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    QCOMPARE(f.write(data), data.size());
}

QByteArray readFileBytes(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return f.readAll();
}

// Builds a minimal ustar 512-byte header + optional payload, padded to 512-byte blocks + 1024-byte EOF.
QByteArray makeUstarArchive(const QList<std::tuple<QByteArray, char, QByteArray, QByteArray>> &entries)
{
    QByteArray out;
    for (const auto &[name, typeflag, linkname, content] : entries) {
        QByteArray hdr(512, '\0');
        std::memcpy(hdr.data() + 0, name.constData(), std::min<int>(name.size(), 100));
        std::memcpy(hdr.data() + 100, "0000644\0", 8);
        std::memcpy(hdr.data() + 108, "0000000\0", 8);
        std::memcpy(hdr.data() + 116, "0000000\0", 8);
        const QByteArray sz = QByteArray::number(content.size(), 8).rightJustified(11, '0');
        std::memcpy(hdr.data() + 124, sz.constData(), 11);
        std::memcpy(hdr.data() + 136, "00000000000\0", 12);
        std::memset(hdr.data() + 148, ' ', 8);
        hdr[156] = typeflag;
        if (!linkname.isEmpty())
            std::memcpy(hdr.data() + 157, linkname.constData(), std::min<int>(linkname.size(), 100));
        std::memcpy(hdr.data() + 257, "ustar\0", 6);
        std::memcpy(hdr.data() + 263, "00", 2);

        unsigned int sum = 0;
        for (int i = 0; i < 512; ++i)
            sum += static_cast<unsigned char>(hdr[i]);
        const QByteArray csum = QByteArray::number(sum, 8).rightJustified(6, '0');
        std::memcpy(hdr.data() + 148, csum.constData(), 6);
        hdr[154] = '\0';
        hdr[155] = ' ';

        out.append(hdr);
        if (!content.isEmpty()) {
            out.append(content);
            const int rem = content.size() % 512;
            if (rem != 0)
                out.append(QByteArray(512 - rem, '\0'));
        }
    }
    out.append(QByteArray(1024, '\0'));
    return out;
}

void putLe16(QByteArray &b, int off, quint16 v)
{
    b[off] = static_cast<char>(v & 0xFF);
    b[off + 1] = static_cast<char>((v >> 8) & 0xFF);
}

void putLe32(QByteArray &b, int off, quint32 v)
{
    b[off] = static_cast<char>(v & 0xFF);
    b[off + 1] = static_cast<char>((v >> 8) & 0xFF);
    b[off + 2] = static_cast<char>((v >> 16) & 0xFF);
    b[off + 3] = static_cast<char>((v >> 24) & 0xFF);
}

// Builds a minimal stored ZIP archive with one entry (optionally encrypted flag).
QByteArray makeSingleEntryZip(const QByteArray &name, const QByteArray &content, quint16 flags = 0)
{
    QByteArray out;
    // Local file header (30 bytes + name)
    QByteArray lfh(30, '\0');
    putLe32(lfh, 0, 0x04034B50);
    putLe16(lfh, 4, 20);
    putLe16(lfh, 6, flags);
    putLe16(lfh, 8, 0);  // stored
    putLe32(lfh, 18, static_cast<quint32>(content.size()));
    putLe32(lfh, 22, static_cast<quint32>(content.size()));
    putLe16(lfh, 26, static_cast<quint16>(name.size()));
    out.append(lfh);
    out.append(name);
    out.append(content);

    const quint32 cdOffset = static_cast<quint32>(out.size());
    // Central directory header (46 bytes + name)
    QByteArray cd(46, '\0');
    putLe32(cd, 0, 0x02014B50);
    putLe16(cd, 4, 20);
    putLe16(cd, 6, 20);
    putLe16(cd, 8, flags);
    putLe16(cd, 10, 0);
    putLe32(cd, 20, static_cast<quint32>(content.size()));
    putLe32(cd, 24, static_cast<quint32>(content.size()));
    putLe16(cd, 28, static_cast<quint16>(name.size()));
    putLe32(cd, 42, 0);  // local header offset
    out.append(cd);
    out.append(name);

    const quint32 cdSize = static_cast<quint32>(out.size()) - cdOffset;
    // End of central directory (22 bytes)
    QByteArray eocd(22, '\0');
    putLe32(eocd, 0, 0x06054B50);
    putLe16(eocd, 8, 1);
    putLe16(eocd, 10, 1);
    putLe32(eocd, 12, cdSize);
    putLe32(eocd, 16, cdOffset);
    out.append(eocd);
    return out;
}

}  // namespace

class TestArchives : public QObject {
    Q_OBJECT

private slots:
    void theNamingRuleNamesTheArchiveAfterTheSelection()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString folder = dir.path();
        writeFileBytes(folder + QStringLiteral("/report.pdf"), "pdf");
        QDir(folder).mkdir(QStringLiteral("sub"));
        writeFileBytes(folder + QStringLiteral("/notes.txt"), "notes");

        QCOMPARE(Archives::archiveNameFor({folder + QStringLiteral("/report.pdf")}, folder, Archives::Format::Zip),
                 folder + QStringLiteral("/report.zip"));
        QCOMPARE(Archives::archiveNameFor({folder + QStringLiteral("/sub")}, folder, Archives::Format::Zip),
                 folder + QStringLiteral("/sub.zip"));
        const QString folderName = QDir(folder).dirName();
        QCOMPARE(Archives::archiveNameFor({folder + QStringLiteral("/report.pdf"), folder + QStringLiteral("/notes.txt")},
                                          folder, Archives::Format::Zip),
                 folder + QStringLiteral("/%1.zip").arg(folderName));

        writeFileBytes(folder + QStringLiteral("/report.zip"), "taken");
        QCOMPARE(Archives::archiveNameFor({folder + QStringLiteral("/report.pdf")}, folder, Archives::Format::Zip),
                 folder + QStringLiteral("/report 2.zip"));
    }

    void compressZipWritesARealZipBesideTheSelection()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString folder = dir.path();
        writeFileBytes(folder + QStringLiteral("/a.txt"), "hello");
        writeFileBytes(folder + QStringLiteral("/sub/b.txt"), "world");

#ifdef Q_OS_UNIX
        QFile::link(QStringLiteral("a.txt"), folder + QStringLiteral("/link.txt"));
        const QStringList sources = {
            folder + QStringLiteral("/a.txt"),
            folder + QStringLiteral("/sub"),
            folder + QStringLiteral("/link.txt")
        };
#else
        const QStringList sources = {
            folder + QStringLiteral("/a.txt"),
            folder + QStringLiteral("/sub")
        };
#endif

        const QString zipPath = folder + QStringLiteral("/out.zip");
        RecordingProgress prog;
        QString err;
        QVERIFY2(Archives::compress(sources, zipPath, prog, &err), qPrintable(err));
        QVERIFY(QFileInfo::exists(zipPath));
        QVERIFY(!QFileInfo::exists(zipPath + QStringLiteral(".rcpart")));

        struct archive *a = archive_read_new();
        archive_read_support_format_all(a);
        QCOMPARE(archive_read_open_filename(a, QFile::encodeName(zipPath).constData(), 65536), ARCHIVE_OK);
        QStringList names;
        bool sawLink = false;
        struct archive_entry *entry = nullptr;
        while (archive_read_next_header(a, &entry) == ARCHIVE_OK) {
            names << QString::fromUtf8(archive_entry_pathname_utf8(entry));
            if (archive_entry_filetype(entry) == AE_IFLNK)
                sawLink = true;
            archive_read_data_skip(a);
        }
        archive_read_free(a);

        QVERIFY(names.contains(QStringLiteral("a.txt")));
        QVERIFY(names.contains(QStringLiteral("sub/b.txt")));
#ifdef Q_OS_UNIX
        QVERIFY(names.contains(QStringLiteral("link.txt")));
        QVERIFY(sawLink);
#else
        QSKIP("Symlink compression face is Unix-only");
#endif
    }

    void compressTarWritesATarTheSameWay()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString folder = dir.path();
        writeFileBytes(folder + QStringLiteral("/sub/x.txt"), "tar-data");

        const QString tarPath = Archives::archiveNameFor({folder + QStringLiteral("/sub")}, folder, Archives::Format::Tar);
        QCOMPARE(tarPath, folder + QStringLiteral("/sub.tar"));
        QCOMPARE(Archives::kindOf(tarPath), Archives::Kind::Tar);

        RecordingProgress prog;
        QString err;
        QVERIFY2(Archives::compress({folder + QStringLiteral("/sub")}, tarPath, prog, &err), qPrintable(err));
        QVERIFY(QFileInfo::exists(tarPath));

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        QVERIFY2(Archives::extract(tarPath, dest.path(), false, nullptr, prog, &err), qPrintable(err));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/sub/x.txt")), QByteArray("tar-data"));
    }

    void compressProgressReportsBytesOfASelectionMeasuredFirst()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString folder = dir.path();
        writeFileBytes(folder + QStringLiteral("/f1.bin"), QByteArray(100, 'a'));
        writeFileBytes(folder + QStringLiteral("/f2.bin"), QByteArray(200, 'b'));

        RecordingProgress prog;
        QString err;
        QVERIFY2(Archives::compress({folder + QStringLiteral("/f1.bin"), folder + QStringLiteral("/f2.bin")},
                                    folder + QStringLiteral("/out.zip"), prog, &err),
                 qPrintable(err));
        QVERIFY(!prog.ticks.isEmpty());
        QCOMPARE(prog.ticks.first().done, 0);
        QCOMPARE(prog.ticks.first().bytesTotal, 300);
        QCOMPARE(prog.ticks.last().bytesDone, 300);
    }

    void aStoppedCompressLeavesNoArchive()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString folder = dir.path();
        writeFileBytes(folder + QStringLiteral("/big.bin"), QByteArray(1024 * 1024 + 10, 'z'));

        const QString zipPath = folder + QStringLiteral("/big.zip");
        RecordingProgress prog;
        prog.stopAfter = 1;
        QString err;
        QVERIFY(!Archives::compress({folder + QStringLiteral("/big.bin")}, zipPath, prog, &err));
        QVERIFY(err.isEmpty());
        QVERIFY(!QFileInfo::exists(zipPath));
        QVERIFY(!QFileInfo::exists(zipPath + QStringLiteral(".rcpart")));
    }

    void theSuffixRuleRecognisesTheListedSuffixes()
    {
        QCOMPARE(Archives::kindOf(QStringLiteral("a.zip")), Archives::Kind::Zip);
        QCOMPARE(Archives::kindOf(QStringLiteral("a.tar")), Archives::Kind::Tar);
        QCOMPARE(Archives::kindOf(QStringLiteral("a.tar.gz")), Archives::Kind::Tar);
        QCOMPARE(Archives::kindOf(QStringLiteral("a.tgz")), Archives::Kind::Tar);
        QCOMPARE(Archives::kindOf(QStringLiteral("A.ZIP")), Archives::Kind::Zip);
        QCOMPARE(Archives::kindOf(QStringLiteral("a.tar.bz2")), Archives::Kind::None);
        QCOMPARE(Archives::kindOf(QStringLiteral("a.rcpart")), Archives::Kind::None);
        QCOMPARE(Archives::kindOf(QStringLiteral("a")), Archives::Kind::None);
        QVERIFY(Archives::isArchive(QStringLiteral("a.zip")));
        QVERIFY(!Archives::isArchive(QStringLiteral("a.rcpart")));
    }

    void extractToItsOwnFolderCompletesUnderATempName()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString folder = dir.path();
        writeFileBytes(folder + QStringLiteral("/src/hello.txt"), "hi");
        const QString zipPath = folder + QStringLiteral("/report.zip");
        RecordingProgress prog;
        QString err;
        QVERIFY(Archives::compress({folder + QStringLiteral("/src/hello.txt")}, zipPath, prog, &err));

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        QVERIFY2(Archives::extract(zipPath, dest.path(), true, nullptr, prog, &err), qPrintable(err));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/report/hello.txt")), QByteArray("hi"));
        QVERIFY(!QFileInfo::exists(dest.path() + QStringLiteral("/report.rcpart")));

        QVERIFY2(Archives::extract(zipPath, dest.path(), true, nullptr, prog, &err), qPrintable(err));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/report 2/hello.txt")), QByteArray("hi"));
    }

    void extractToItsOwnFolderAsksNothingInside()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeFileBytes(dir.path() + QStringLiteral("/a.txt"), "1");
        const QString zipPath = dir.path() + QStringLiteral("/a.zip");
        RecordingProgress prog;
        QString err;
        QVERIFY(Archives::compress({dir.path() + QStringLiteral("/a.txt")}, zipPath, prog, &err));

        ScriptedPrompt dialogs;
        QVERIFY2(Archives::extract(zipPath, dir.path(), true, &dialogs, prog, &err), qPrintable(err));
        QVERIFY(dialogs.askedTargets.isEmpty());
        QVERIFY(dialogs.askedFolders.isEmpty());
    }

    void anArchiveThatUnpacksTooFarIsRefused()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString bigRaw = dir.path() + QStringLiteral("/zeros.bin");
        writeFileBytes(bigRaw, QByteArray(1024 * 1024, '\0'));
        const QString zipPath = dir.path() + QStringLiteral("/bomb.zip");
        RecordingProgress prog;
        QString err;
        QVERIFY(Archives::compress({bigRaw}, zipPath, prog, &err));

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        QVERIFY(!Archives::extract(zipPath, dest.path(), true, nullptr, prog, &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(QDir(dest.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());

        Archives::Limits tinyEntries;
        tinyEntries.maxEntries = 0;
        QVERIFY(!Archives::extract(zipPath, dest.path(), true, nullptr, prog, &err, nullptr, tinyEntries));

        Archives::Limits tinyBytes;
        tinyBytes.maxBytes = 100;
        QVERIFY(!Archives::extract(zipPath, dest.path(), true, nullptr, prog, &err, nullptr, tinyBytes));
    }

    void aNearlyFullDiskRefusesBeforeWriting()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeFileBytes(dir.path() + QStringLiteral("/a.txt"), "aaa");
        writeFileBytes(dir.path() + QStringLiteral("/b.txt"), "bbb");
        const QString zipPath = dir.path() + QStringLiteral("/multi.zip");
        RecordingProgress prog;
        QString err;
        QVERIFY(Archives::compress({dir.path() + QStringLiteral("/a.txt"), dir.path() + QStringLiteral("/b.txt")},
                                   zipPath, prog, &err));

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        Archives::Limits lowSpace;
        lowSpace.freeBytesOf = [](const QString &) -> qint64 { return 1024; };
        QVERIFY(!Archives::extract(zipPath, dest.path(), true, nullptr, prog, &err, nullptr, lowSpace));
        QVERIFY(!err.isEmpty());
        QVERIFY(QDir(dest.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());

        int calls = 0;
        Archives::Limits runsOut;
        runsOut.freeBytesOf = [&calls](const QString &) -> qint64 {
            ++calls;
            return (calls <= 2) ? (512LL << 20) : 1024;
        };
        QVERIFY(!Archives::extract(zipPath, dest.path(), true, nullptr, prog, &err, nullptr, runsOut));
        QVERIFY(!err.isEmpty());
        QVERIFY(QDir(dest.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());
    }

    void gzipArchivesAreRecognisedAndExtracted()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString tgzPath = dir.path() + QStringLiteral("/pkg.tar.gz");
        QCOMPARE(Archives::kindOf(tgzPath), Archives::Kind::Tar);

        struct archive *a = archive_write_new();
        archive_write_add_filter_gzip(a);
        archive_write_set_format_pax_restricted(a);
        QCOMPARE(archive_write_open_filename(a, QFile::encodeName(tgzPath).constData()), ARCHIVE_OK);
        struct archive_entry *e = archive_entry_new();
        archive_entry_set_pathname(e, "hello.txt");
        archive_entry_set_filetype(e, AE_IFREG);
        archive_entry_set_perm(e, 0644);
        archive_entry_set_size(e, 5);
        QCOMPARE(archive_write_header(a, e), ARCHIVE_OK);
        QCOMPARE(archive_write_data(a, "gzip!", 5), 5);
        archive_entry_free(e);
        archive_write_close(a);
        archive_write_free(a);

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        RecordingProgress prog;
        QString err;
        QVERIFY2(Archives::extract(tgzPath, dest.path(), false, nullptr, prog, &err), qPrintable(err));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/hello.txt")), QByteArray("gzip!"));
    }

    void extractHereAsksAboutWhatIsInTheWay()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeFileBytes(dir.path() + QStringLiteral("/src/a.txt"), "new-a");
        writeFileBytes(dir.path() + QStringLiteral("/src/sub/x.txt"), "new-x");
        const QString zipPath = dir.path() + QStringLiteral("/pack.zip");
        RecordingProgress prog;
        QString err;
        QVERIFY(Archives::compress({dir.path() + QStringLiteral("/src/a.txt"), dir.path() + QStringLiteral("/src/sub")},
                                   zipPath, prog, &err));

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        writeFileBytes(dest.path() + QStringLiteral("/a.txt"), "old-a");
        QDir(dest.path()).mkdir(QStringLiteral("sub"));

        ScriptedPrompt dialogs;
        dialogs.answers.append(FileOps::Existing::Overwrite);
        dialogs.mergeAnswers.append(FileOps::Existing::Merge);
        QVERIFY2(Archives::extract(zipPath, dest.path(), false, &dialogs, prog, &err), qPrintable(err));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/a.txt")), QByteArray("new-a"));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/sub/x.txt")), QByteArray("new-x"));
        QCOMPARE(dialogs.askedTargets.size(), 1);
        QCOMPARE(dialogs.askedFolders.size(), 1);

        // Case-insensitive collision row
        const QString caseZip = dir.path() + QStringLiteral("/case.zip");
        writeFileBytes(caseZip, makeSingleEntryZip("EVIL.TXT", "upper"));
        QTemporaryDir caseDest;
        QVERIFY(caseDest.isValid());
        writeFileBytes(caseDest.path() + QStringLiteral("/evil.txt"), "lower");

        ScriptedPrompt caseDialogs;
        caseDialogs.answers.append(FileOps::Existing::Skip);
        QVERIFY2(Archives::extract(caseZip, caseDest.path(), false, &caseDialogs, prog, &err), qPrintable(err));
#if defined(Q_OS_MAC) || defined(Q_OS_WIN)
        QCOMPARE(caseDialogs.askedTargets.size(), 1);
        QCOMPARE(readFileBytes(caseDest.path() + QStringLiteral("/evil.txt")), QByteArray("lower"));
#else
        QCOMPARE(caseDialogs.askedTargets.size(), 0);
#endif
    }

    void keepBothAndRenameWorkOnAnExtract()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeFileBytes(dir.path() + QStringLiteral("/a.txt"), "from-zip");
        const QString zipPath = dir.path() + QStringLiteral("/k.zip");
        RecordingProgress prog;
        QString err;
        QVERIFY(Archives::compress({dir.path() + QStringLiteral("/a.txt")}, zipPath, prog, &err));

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        writeFileBytes(dest.path() + QStringLiteral("/a.txt"), "orig");

        ScriptedPrompt keepDialogs;
        keepDialogs.answers.append(FileOps::Existing::KeepBoth);
        QVERIFY2(Archives::extract(zipPath, dest.path(), false, &keepDialogs, prog, &err), qPrintable(err));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/a.txt")), QByteArray("orig"));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/a 2.txt")), QByteArray("from-zip"));

        ScriptedPrompt renameDialogs;
        renameDialogs.answers.append(FileOps::Answer(FileOps::Existing::Rename, QStringLiteral("custom.txt")));
        QVERIFY2(Archives::extract(zipPath, dest.path(), false, &renameDialogs, prog, &err), qPrintable(err));
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/custom.txt")), QByteArray("from-zip"));
    }

    void pathsThatEscapeTheDestinationAreRefused_data()
    {
        QTest::addColumn<QByteArray>("archiveBytes");
        QTest::newRow("ustar-dotdot") << makeUstarArchive({{"../evil.txt", '0', "", "x"}});
        QTest::newRow("ustar-abs") << makeUstarArchive({{"/abs/evil.txt", '0', "", "x"}});
        QTest::newRow("zip-backslash-dotdot") << makeSingleEntryZip("..\\evil.txt", "x");
        QTest::newRow("zip-leading-backslash") << makeSingleEntryZip("\\evil.txt", "x");
        QTest::newRow("zip-drive-abs") << makeSingleEntryZip("C:\\evil.txt", "x");
        QTest::newRow("zip-drive-rel") << makeSingleEntryZip("C:evil.txt", "x");
        QTest::newRow("zip-unc") << makeSingleEntryZip("\\\\server\\share\\evil.txt", "x");
        QTest::newRow("zip-trailing-space") << makeSingleEntryZip("evil.txt ", "x");
        QTest::newRow("zip-trailing-dot") << makeSingleEntryZip("evil.txt.", "x");
        QTest::newRow("zip-nul") << makeSingleEntryZip("NUL", "x");
        QTest::newRow("zip-con-txt") << makeSingleEntryZip("CON.txt", "x");
        QTest::newRow("zip-com1") << makeSingleEntryZip("COM1", "x");
    }

    void pathsThatEscapeTheDestinationAreRefused()
    {
        QFETCH(QByteArray, archiveBytes);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString arcPath = dir.path() + QStringLiteral("/bad.arc");
        writeFileBytes(arcPath, archiveBytes);

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        RecordingProgress prog;
        QString err;
        QVERIFY(!Archives::extract(arcPath, dest.path(), false, nullptr, prog, &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(QDir(dest.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());
    }

    void aSymlinkEntryRefusesTheExtract_data()
    {
        QTest::addColumn<QByteArray>("archiveBytes");
        QTest::newRow("symlink") << makeUstarArchive({{"lnk", '2', "../../outside.txt", ""}});
        QTest::newRow("hardlink") << makeUstarArchive({{"hrd", '1', "target.txt", ""}});
        QTest::newRow("symlink-then-file") << makeUstarArchive({
            {"lnk", '2', "../../outside.txt", ""},
            {"lnk/evil.txt", '0', "", "boom"}
        });
    }

    void aSymlinkEntryRefusesTheExtract()
    {
        QFETCH(QByteArray, archiveBytes);
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString tarPath = dir.path() + QStringLiteral("/link.tar");
        writeFileBytes(tarPath, archiveBytes);

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        RecordingProgress prog;
        QString err;
        QVERIFY(!Archives::extract(tarPath, dest.path(), false, nullptr, prog, &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(QDir(dest.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());
    }

    void anEncryptedEntryRefusesTheExtract()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString zipPath = dir.path() + QStringLiteral("/enc.zip");
        writeFileBytes(zipPath, makeSingleEntryZip("secret.txt", "1234", 0x0001));

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        RecordingProgress prog;
        QString err;
        QVERIFY(!Archives::extract(zipPath, dest.path(), false, nullptr, prog, &err));
        QVERIFY(!err.isEmpty());
        QVERIFY(QDir(dest.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).isEmpty());
    }

    void aStoppedExtractHereKeepsWhatIsDone()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        writeFileBytes(dir.path() + QStringLiteral("/first.txt"), "one");
        writeFileBytes(dir.path() + QStringLiteral("/second.txt"), "two");
        const QString zipPath = dir.path() + QStringLiteral("/two.zip");
        RecordingProgress prep;
        QString err;
        QVERIFY(Archives::compress({dir.path() + QStringLiteral("/first.txt"), dir.path() + QStringLiteral("/second.txt")},
                                   zipPath, prep, &err));

        QTemporaryDir dest;
        QVERIFY(dest.isValid());
        RecordingProgress stopProg;
        stopProg.stopAfter = 1;  // stop right after first.txt completes
        QVERIFY(!Archives::extract(zipPath, dest.path(), false, nullptr, stopProg, &err));
        QVERIFY(err.isEmpty());
        QCOMPARE(readFileBytes(dest.path() + QStringLiteral("/first.txt")), QByteArray("one"));
        QVERIFY(!QFileInfo::exists(dest.path() + QStringLiteral("/second.txt")));
    }
};

QTEST_MAIN(TestArchives)
#include "archives.moc"
