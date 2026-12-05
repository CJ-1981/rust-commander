# SPEC-ARCH-001 — Implementation Plan

**Tier L** — re-estimated honestly from the roadmap's M. Sixteen
first-party files (`plan.md` §N: 16, over the 15 of M's band and in
L's ">15"), about 900-1,100 product lines (engine ~600, runner ~40,
UI wiring ~180, glue/resources ~80) plus about 800-900 test lines —
over 1,000 in total, L's line either way — and two vendored third-party
trees on top. The requirements (12) and acceptance criteria (12) sit
inside even M's 16/16 budget, but the file and line counts are what
they are: Tier L, the same reading FLAT-001's plan made. The Tier L
plan-audit pass mark is 0.85. Artifact set: the six files this house
writes — no `design.md` (`SPEC-FLAT-001`, Tier L, carries none either;
the UI here is five menu actions on existing surfaces, no new screen
to design).

Route A (main-direct, late-branch: nothing created at plan time).
Development mode: `tdd` (`quality.yaml` `constitution.development_mode`),
RED -> GREEN -> REFACTOR, test by test.

Line numbers are those of `main` at `f36c839`, read on 2026-12-05;
`SPEC-OPS-002` had just merged (`5316d24`) while this plan was written,
and its shapes are what §C-§F cite. The run re-reads every citation
(§0): `SPEC-THUMB-001` and `SPEC-TABS-001` are still unmerged in their
worktrees and touch files this SPEC touches.

## §0 Precondition: which `main`, and one writer at a time

The run **waits for `SPEC-THUMB-001` and `SPEC-TABS-001`** to merge.
They are being run on `WT-thumb-images` and `WT-tab-menus`, and both
edit `src/panels/PaneWidget.{h,cpp}` and `src/app/MainWindow.{h,cpp}`,
which this SPEC edits too (two pane methods; the `Actions` struct, the
tools block, the File menu and `refreshActions`). They are not in
`depends_on` — nothing here stands on their APIs — but two
write-capable runs must not share these files. `SPEC-COLS-001`
(`WT-cols-columns`) touches `FileView`/`FileModel`, not these regions.
Before M0: `git status --porcelain` shows no `src/` or `tests/` entry,
and the baselines of §I are re-measured.

`SPEC-OPS-002` is the one `depends_on`. It is on `main` (`5316d24`,
frontmatter `status: implemented`, sync evidence committed) — the
strict pre-flight reads `implemented` as unfulfilled, so the run waits
for the sync commit that flips it to `completed` or the owner
overrides with a logged rationale. Nothing of substance is missing:
the shapes this SPEC stands on are all in the tree.

## §A Context

See `spec.md` §A-§B and `research.md`. One new engine namespace in
`src/ops/Archives`, two enqueue methods on `OperationRunner`, five
actions in `MainWindow`, two pane methods in `PaneWidget`, third-party
glue in `CMakeLists.txt`, one new test program. Nothing under
`src/panels` beyond the two methods, nothing under `src/tools`,
`src/viewer`, `Settings`, `Dialogs` or `FileOps` changes; the CI
workflow, both deployers and the NSIS installer change nothing
(`research.md` §6).

## §B Decision 1 (most likely to change): the library, and how it arrives

**libarchive, compiled from source as part of the build, plus zlib
beside it.** The full comparison and its public sources are
`research.md` §6; the deciding argument, in one line: the safety
requirements (path-escape refusal, bomb limits) need per-entry
inspection *before* anything is written, and only an in-process
library gives that owned and testable — a system `bsdtar`/`tar.exe`
would put it on parsing stdout, across libarchive versions neither of
us picks (Windows 10 1803 ships 3.3.2; this Mac has 3.7.4).

Acquisition, recommended: **vendored source trees** under
`third_party/zlib/` and `third_party/libarchive/`, pinned release
versions (zlib 1.3.1; libarchive the newest 3.7.x release, pinned at
M0), built by `add_subdirectory` as static libraries with everything
not needed switched off. Alternative: CMake `FetchContent` with a
pinned URL + SHA-256 — no repo weight, but configure-time needs the
network and a clean runner must download before it can build offline.

**[NEEDS CLARIFICATION: library choice]** — recommended: libarchive +
zlib vendored as above; alternative: the system tools (`tar.exe` on
Windows, `bsdtar` on macOS) through `QProcess`, which costs no
dependency at all but gives up owned path-escape refusal, byte
progress and version-pin safety. A second alternative for a smaller
first step: miniz (MIT, one .c/.h) for ZIP only, TAR deferred —
rejected because the brief names TAR as a written format.

The libarchive build options are the run's first probe (M0): static
build, TAR + ZIP (+ 7-Zip and RAR readers compiled but unused here),
gzip filter via zlib, no OpenSSL/nettle/iconv/bzip2/lzma/zstd, no
libarchive tests/docs, no shared library. The exact option names in
the pinned version's CMake are documentation until probed. On MSVC the
third-party targets must keep the **shared CRT** the app already uses
(the CI stages the VC redist DLLs next to the exe, `ci.yml:388-393`) —
a `/MT` switch in the vendored trees is the trap to check for (CMP0091
defaults; H-2).

What this SPEC writes and reads: compress to `.zip` (deflate) and
`.tar` (restricted pax: ustar unless long names need pax); extract
`.zip`, `.tar`, `.tar.gz`, `.tgz` (auto-detected format, gzip filter).
7-Zip and RAR: readers compiled in, commands out of scope — `ARCH-002`.

## §C Decision 2: the engine, `src/ops/Archives`

A namespace of plain functions over `Options`/`Result` shapes, no UI —
the `FileOps`/`DuplicateFinder` house pattern:

```cpp
namespace Archives {
enum class Format { Zip, Tar };
enum class Kind { None, Zip, Tar };      // what a suffix recognises

struct Limits {
    double maxRatio = 200.0;             // uncompressed : archive size
    qint64 maxBytes = 10LL << 30;        // 10 GB
    qint64 maxEntries = 1000000;         // a million entries
    qint64 spaceMargin = 64LL << 20;     // 64 MiB headroom
    std::function<qint64(const QString &)> freeBytesOf = Shell::freeBytes;
};

Kind kindOf(const QString &path);        // suffix, case-insensitive
bool isArchive(const QString &path);
// One item: its base name (a file without its last extension); several:
// the folder shown's name. Taken -> FileOps::nextFreeName.
QString archiveNameFor(const QStringList &sources, const QString &folder,
                       Format format);

bool compress(const QStringList &sources, const QString &archivePath,
              FileOps::Progress &progress, QString *error,
              FileOps::Totals *totals = nullptr);

// `freshFolder`: unpack into `targetFolder` under a temp folder renamed
// when complete (no questions inside). Otherwise: extract-here
// semantics — clash questions through `prompt`, rollback on failure.
bool extract(const QString &archivePath, const QString &targetFolder,
             bool freshFolder, FileOps::OverwritePrompt *prompt,
             FileOps::Progress &progress, QString *error,
             FileOps::Totals *totals = nullptr,
             const Limits &limits = Limits());
}
```

Reasons, briefly:

- `Progress` and `OverwritePrompt` are `FileOps`' interfaces, so the
  runner's `Bridge` (which is both, `OperationRunner.cpp:28`) plugs in
  unchanged, and the empty-error contract of `FileOps.h:90-96` governs
  (empty error = stopped; non-empty = failed).
- The names rule lives in the engine (`archiveNameFor`), not the pane,
  so the tests pin it without a window.
- `Limits` carries the injected `freeBytesOf` — the seam the
  nearly-full-disk test uses (a fake free-space source, first
  generous then exhausted, drives both the before-writing refusal and
  the mid-job failure).
- Rejected: a window-class inside the engine (no `ArchiveWindow` —
  the operations window is the progress surface); an `ArchiveEntry`
  public model (nothing outside needs one in this SPEC).

## §D Decision 3: compress — naming, temp name, progress, selection

1. **Measure first.** One walk of the selection
   (`std::filesystem::recursive_directory_iterator`, links not
   followed — `symlink_status` first, as `FileOps::measure` does,
   `FileOps.cpp:110-140`) counts files, folders and bytes before the
   first byte is written. The first report carries done=0 with that
   total. Bytes reported are **input bytes read**; units are
   bytes + files + folders, so the operations window's bar and speed
   line have both counts (REQ-OPS2-008).
2. **Temp name.** The archive is written to `<real name>.rcpart` in
   the folder shown; a leftover of the same name is removed first;
   on success it is renamed to the real name (same volume, one
   `fs::rename`). Nothing exists at the real name before the job ends
   (REQ-ARCH-001). A stopped compress removes the `.rcpart` — no
   archive is left (REQ-ARCH-011).
3. **What is read.** Each source at the archive root; folders walked
   with their relative paths preserved; symlink entries stored as
   links (the link, not the target). The walk skips the archive's own
   path and its `.rcpart` explicitly (belt and braces; they are not
   inside any selected item, but the guard costs one comparison).
   A source that vanished between selection and job is reported as a
   missing source, the way `Engine::copy` refuses one
   (`FileOps.cpp:727-730`), before anything is written.
4. **Chunked write.** File contents go through libarchive's
   `archive_write_data` in 1 MiB chunks (`kChunkSize`,
   `FileOps.cpp:21`), a tick between chunks — Stop and Pause take
   hold within one chunk, as in a copy.
5. **Selection when ready.** The runner's `Done` fires on the GUI
   thread before `finished` is emitted (`OperationRunner.cpp:383-386`),
   and `MainWindow` refreshes both panes on `finished`
   (`MainWindow.cpp:155-158`). So the pane method's `Done` only sets
   `m_selectNext = archivePath` — guarded by "the pane still shows
   the folder the archive was written to" — and the refresh that
   follows makes `restoreSelection` consume it
   (`PaneWidget.cpp:969-980`). The capture is pane-safe: `Done` can
   only run while the runner is alive, and the runner dies with the
   window and its panes (§1 of `research.md`).

## §E Decision 4: extract — modes, temp folder, clash questions, stop

1. **Two passes.** Pass one (the listing) opens the archive, walks
   every header, validates paths (§F), sums entries and uncompressed
   sizes, `archive_read_data_skip`s the content, closes. Every refusal
   of REQ-ARCH-007/008/009 happens here, before anything is written;
   the error names the offending entry. Pass two re-opens and writes.
   Re-opening a local file is cheap and keeps the passes independent;
   the listing's per-entry records are not carried across.
2. **Fresh-folder mode** (`freshFolder = true`, REQ-ARCH-005): the
   real folder name is `FileOps::nextFreeName` of the archive's base
   name in the target folder (a taken name is numbered, no question —
   the same answer compress gives); the job writes into
   `<real name>.rcpart/`, and renames it when the last entry is
   written. The prompt is never called — nothing inside can be in the
   way. A stop or a failure removes the temp tree entirely.
3. **Extract-here mode** (`freshFolder = false`, REQ-ARCH-004):
   entries go into the target folder directly, and everything already
   there is asked about, with the `FileOps::Existing` answers:
   - a file over a file (or over a folder, or a folder over a file):
     `prompt->ask` — Overwrite `fs::remove_all`s what is in the way,
     Skip passes, KeepBoth rewrites the target through
     `FileOps::nextFreeName`, Rename re-asks at most three times when
     the typed name is taken (`Engine::decide`'s rule,
     `FileOps.cpp:336-353`), the "all" answers latch for the job;
   - a folder over a folder: `prompt->askMerge` once per destination
     folder per job (`Engine::decideAboutFolder`'s memory of asked
     folders, `FileOps.cpp:390-426`), Merge folds in (deeper clashes
     asked per entry), Replace removes first, Skip leaves both sides.
   The rules mirror the copy path faithfully but are this engine's
   own code — `FileOps`' `Engine` is not touched.
4. **Stop and failure (REQ-ARCH-011).** The engine records every path
   it wrote. A **stop** (tick returned false): completed entries stay,
   the entry being written is removed — exactly what a stopped copy
   does ("not half a file", `FileOps.cpp:477-481`); in fresh-folder
   mode the whole temp tree goes instead (nothing at the real name).
   A **failure** mid-job (space, limits, I/O): fresh-folder mode
   removes the temp tree; extract-here removes the recorded write set,
   so the destination is left as the job found it. Why the
   difference: Stop is the user's own halt and the house keeps what
   is done on Stop; a failure is the job's, and the user cannot tell
   a half-written output from a whole one — so none of it stays.
5. **Progress.** Bytes reported are **uncompressed bytes written**
   against the listing's total (or the running total when sizes are
   unknown), plus one unit per entry; a tick between write chunks.

## §F Decision 5: the safety rules, mechanically

- **Path validation** (REQ-ARCH-007), per entry, in the listing pass
  and again before each write: the path must be relative (no leading
  `/`, no drive letter or UNC head), no component may be `..` or `.`,
  and the entry type must be a plain file, a folder — or, in an
  archive being compressed… no: this is extract-only — a symlink or
  hardlink entry (anything else: devices, fifos) refuses the job with
  the entry's path in the error. Nothing has been written yet when
  the listing pass refuses.
- **Space** (REQ-ARCH-008): before the first write,
  `limits.freeBytesOf(target volume)` must be at least the listed
  total + `spaceMargin`; unknown (-1) passes the pre-check and leans
  on the running checks. During the write pass the check repeats per
  entry (a `statvfs` per entry is nothing against a file write); a
  failing check or a failing write ends the job as a failure with the
  rollback of §E.4.
- **Limits** (REQ-ARCH-009): from the listing's sums —
  `total > archiveSize * maxRatio`, `total >= maxBytes`,
  `entries > maxEntries` refuse; when sizes are unknown the same
  bounds run on the accumulated written bytes and entry count during
  the write pass, with the same rollback. A compressible fixture
  (1 MiB of zeros compresses to about 1 KiB — a 1000× ratio) drives
  the end-to-end refusal test without any giant file.
- All three rules live in the engine, testable without a window and
  without a disk that is actually nearly full.

## §G Decision 6: the five actions, where they hang, what enables them

`MainWindow::Actions` gains five members, all made in the tools block
after `a.compare` (`MainWindow.cpp:329-332`), with the new
`file-archive` Lucide icon for the two compress actions and the
shipped `folder-open` / `folder-plus` / `folder-input` for the extract
trio:

| Action | Text | Handler | Keys |
|---|---|---|---|
| `a.compressZip` | Compress to .zip | `pane()->compressSelected(Archives::Format::Zip)` | none |
| `a.compressTar` | Compress to .tar | `pane()->compressSelected(Archives::Format::Tar)` | none |
| `a.extractHere` | Extract here | `pane()->extractSelected(Archives::Here)` | none |
| `a.extractOwnFolder` | Extract to its own folder | `pane()->extractSelected(Archives::OwnFolder)` | none |
| `a.extractOtherPane` | Extract to the other pane | `pane()->extractSelected(Archives::OtherPane, otherPane()->directory())` | none |

`otherPane()` is `pane() == m_left ? m_right : m_left` — `transfer`'s
rule (`MainWindow.cpp:808`), inlined at the call site as DIRCMP's plan
did. No keys: nothing is free that would not collide, and the context
menu is the entry (`[NEEDS CLARIFICATION: shortcut keys]` —
recommended: none, as Checksums has none, `MainWindow.cpp:320-326`;
alternative: one key for the pair of compress actions).

They join the panes' context-menu list (`menuActions`,
`MainWindow.cpp:506-512`) and the File menu after `a.erase` under a
separator (`:556-560` region). `refreshActions` (`:824-852`) gains:

- compress actions: enabled on `work` (marks, or the cursor row);
- `a.extractHere` / `a.extractOtherPane`: enabled when the effective
  selection is **one** recognised archive (`Archives::isArchive`),
  and `a.extractOtherPane` additionally when the other pane shows a
  different folder (`:813-816`'s rule);
- `a.extractOwnFolder`: enabled when **every** effective item is a
  recognised archive (one or more).

`PaneWidget` gains two public methods beside `copyTo`/`moveTo`
(`PaneWidget.cpp:1253-1269`):

```cpp
void compressSelected(Archives::Format format);
void extractSelected(Archives::ExtractMode mode,
                     const QString &targetFolder = {});
```

The selection is read with the house pattern (marks, else the cursor
row, `PaneWidget.cpp:1144-1147`). `compressSelected` computes the name
(`Archives::archiveNameFor`), calls `m_runner.compress(paths, path,
done)` with the `Done` of §D.5. `extractSelected` maps the mode:
Here -> `m_runner.extract(archive, directory(), false, …)` per archive;
OwnFolder -> one job per archive into `directory()` (`freshFolder`);
OtherPane -> one job into `targetFolder`. Each archive is its own job,
so the queue lists them and any one can be dropped before it starts
(REQ-OPS2-006 costs nothing: a dropped extract never wrote).

## §H File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `third_party/zlib/` [ADD] | new | pinned zlib release, built static by the glue |
| `third_party/libarchive/` [ADD] | new | pinned libarchive release, readers/writers per §B |
| `src/ops/Archives.h` [ADD] | new | the namespace of §C: `Format`, `Kind`, `Limits`, `kindOf`, `isArchive`, `archiveNameFor`, `compress`, `extract`, `ExtractMode` (Here/OwnFolder/OtherPane — the pane-facing enum) |
| `src/ops/Archives.cpp` [ADD] | new | the measure walk, the compress writer, the listing/validation pass, the extract writer, the clash rules of §E.3, the rollback of §E.4, ~600 lines |
| `src/ops/OperationRunner.h` [MODIFY] | beside `copy`/`move` `:43-44` | `void compress(...)` / `void extract(...)` with `Done`, per §G |
| `src/ops/OperationRunner.cpp` [MODIFY] | beside `:132-150` | the two enqueue methods (titles "Compressing"/"Extracting", the Bridge handed to the work lambda) |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:25-75` | the five members after `compare` `:67` |
| `src/app/MainWindow.cpp` [MODIFY] | tools block `:307-332` | the five `make(...)` calls |
| | `menuActions` `:506-512` | the five added to the context-menu list |
| | File menu `:547-574` | the five after `a.erase` under a separator |
| | `refreshActions` `:824-852` | the enable rules of §G |
| `src/panels/PaneWidget.h` [MODIFY] | beside `copyTo` `:167` | `compressSelected`, `extractSelected` |
| `src/panels/PaneWidget.cpp` [MODIFY] | beside `:1253-1269` | the two methods of §G |
| `CMakeLists.txt` [MODIFY] | `app_core` `:21-86` | `src/ops/Archives.cpp` |
| | after `:18` | the third-party glue of §B |
| | `target_link_libraries` `:87` | the static libarchive/zlib targets |
| | `APP_TESTS` `:147-149` | `archives` in the list |
| `resources/icons/file-archive.svg` [ADD] | new | the Lucide `file-archive` icon |
| `resources/licenses/libarchive.txt`, `zlib.txt` [ADD] | new | the licence texts |
| `resources/resources.qrc` [MODIFY] | `:44-48` | the two licence entries; the icon is found by name through `Icons::setIcon` |
| `tests/archives.cpp` [ADD] | new | 16 slots (§I) |
| `tests/operationrunner.cpp` [MODIFY] | slots `:149-` | 2 new slots (§I) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:170-` | 5 new slots (§I) |

Not modified: `FileOps.{h,cpp}`, `Dialogs.{h,cpp}`, `Settings.{h,cpp}`,
`FileModel`, `FileProxyModel`, `FileView`, `Theme`, `Shell`, the
Updater, `.github/workflows/ci.yml`, `installer/windows.nsi`,
`scripts/`, `README.md` (sync phase), `resources/icons/` beyond the
one added file. **No CI change**: the vendored libraries compile on
the runners from the checkout; both deployers and the NSIS staging
pick up nothing (statically linked into `app_core` — `research.md`
§6).

## §I The tests (RED -> GREEN) and the expected totals

Twenty-three new slots over twelve criteria. `tests/archives.cpp`
(engine slots first, `QTemporaryDir` per test, `ScriptedDialogs` for
the clash questions — `tests/helpers.h:90-132`); the roundtrip
fixtures are written by `Archives::compress` itself; the hostile
entries are committed byte arrays (ustar headers, `research.md` §7);
the `.tar.gz` fixture is written in the test through libarchive's own
write API with the gzip filter (the test links what the app links).
No slot uses a system tool; the stop tests set the flag from the
engine's progress callback after the first report, deterministically.

| Milestone | AC | Slot (program) |
|---|---|---|
| M1 | AC-001 | `theNamingRuleNamesTheArchiveAfterTheSelection` (archives) |
| M1 | AC-003 | `compressZipWritesARealZipBesideTheSelection` (archives) |
| M1 | AC-002 | `compressTarWritesATarTheSameWay` (archives) |
| M1 | AC-003 | `compressProgressReportsBytesOfASelectionMeasuredFirst` (archives) |
| M1 | AC-011 | `aStoppedCompressLeavesNoArchive` (archives) |
| M2 | AC-005 | `extractToItsOwnFolderCompletesUnderATempName` (archives) |
| M2 | AC-010 | `extractToItsOwnFolderAsksNothingInside` (archives) |
| M2 | AC-009 | `anArchiveThatUnpacksTooFarIsRefused` (archives) |
| M2 | AC-008 | `aNearlyFullDiskRefusesBeforeWriting` (archives) |
| M2 | AC-012 | `gzipArchivesAreRecognisedAndExtracted` (archives) |
| M3 | AC-004 | `extractHereAsksAboutWhatIsInTheWay` (archives) |
| M3 | AC-004 | `keepBothAndRenameWorkOnAnExtract` (archives) |
| M3 | AC-007 | `pathsThatEscapeTheDestinationAreRefused` (archives) |
| M3 | AC-007 | `aSymlinkEntryRefusesTheExtract` (archives) |
| M3 | AC-011 | `aStoppedExtractHereKeepsWhatIsDone` (archives) |
| M1 | AC-012 | `theSuffixRuleRecognisesTheListedSuffixes` (archives) |
| M4 | AC-011 | `aCompressJobRunsThroughTheQueueAndCanBeStopped` (operationrunner) |
| M4 | AC-011 | `anExtractJobStopsAndLeavesNothingBehind` (operationrunner) |
| M5 | AC-001 | `compressActionsActOnTheSelectionAndSelectTheArchive` (mainwindow) |
| M5 | AC-012 | `theExtractActionsFollowTheSuffixOfTheRow` (mainwindow) |
| M5 | AC-004 | `extractHereUnpacksIntoThePaneShown` (mainwindow) |
| M5 | AC-005 | `extractEachSelectedArchiveIntoItsOwnFolder` (mainwindow) |
| M5 | AC-006 | `extractToTheOtherPaneUnpacksThere` (mainwindow) |

**Baselines, measured 2026-12-05** on the `build/bin` binaries (built
15:29 that day, matching this tree; `cmake` was not run by this
session), offscreen: `test_fileops` `47 passed, 0 failed, 1 skipped`;
`test_operationrunner` `23 passed, 0 failed, 1 skipped`;
`test_mainwindow` `52 passed, 0 failed`; `test_panewidget`
`48 passed, 0 failed`; `test_operationswindow` `10 passed, 0 failed,
1 skipped`; the suite `RC_TEST_TRASH=1 ctest --test-dir build
--output-on-failure --timeout 120` → `100% tests passed, 0 tests
failed out of 18` (41.8 s).

Expected after the run, as **before + delta** (absolutes re-measured
at M0; QtTest's `Totals` counts `initTestCase`/`cleanupTestCase`
beyond the slots — the correction SPEC-OPS-001 measured):

- `test_archives` (new): 16 slots → `Totals: 18 passed, 0 failed, 0
  skipped` on macOS and Linux; on Windows the link face of AC-003
  skips (`#ifndef Q_OS_UNIX` `QSKIP`, the guard
  `tests/fileops.cpp:646-648` uses) → `17 passed, 0 failed, 1 skipped`.
- `test_operationrunner` +2 slots → `Totals: 25 passed, 0 failed,
  1 skipped` (from the measured 23; the skip is the trash test's).
- `test_mainwindow` +5 slots → `Totals: 57 passed, 0 failed` (from 52).
- `test_fileops` unchanged (47/0/1), `test_panewidget` unchanged
  (48/0/0), `test_operationswindow` unchanged (10/0/1).
- Suite: `0 tests failed out of 19`.

RED per slot: the header with empty bodies lands first (M1 opens with
`Archives.h`), so the build stays green and the assertions fail —
OPS-001's RED 2 shape. The runner and window slots fail on the
missing members until M4/M5 add them.

## §J Milestones (RED -> GREEN)

| M | Does | Ends with |
|---|---|---|
| M0 | The probe: re-read every cited line on the run's `main` (OPS-002 in, THUMB/TABS awaited per §0); add the vendored trees + CMake glue; one throwaway roundtrip probe (a zip and a tar written and read in a scratch binary, both architectures as built); the baselines of §I re-measured; the option names of §B pinned and written into `progress.md` | §H lines and §I totals confirmed or corrected; the probe facts recorded |
| M1 | `Archives.{h,cpp}`: `kindOf`/`isArchive`/`archiveNameFor`, the measure walk, the compress writer with the temp name and the stop-removes rule | 6 archives slots green |
| M2 | The extract core: the listing/validation pass, the limits and the space check, fresh-folder mode, the gzip filter read | 5 more archives slots green (11 total) |
| M3 | Extract-here mode: the clash rules, KeepBoth/Rename, the rollback, stop-keeps | 5 more archives slots green (16 total) |
| M4 | `OperationRunner::compress`/`extract` | 2 operationrunner slots green |
| M5 | The five actions, the icon, the menus, `refreshActions` rules, the pane methods; the full suite and the counts of §I; the scope and frozen-code checks of §K | 5 mainwindow slots green; `progress.md` §E.2 |

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| New program | `QT_QPA_PLATFORM=offscreen ./build/bin/test_archives 2>&1 \| grep Totals` | `18 passed, 0 failed, 0 skipped` |
| Runner | `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner 2>&1 \| grep Totals` | before + 2 = `25 passed, 0 failed, 1 skipped` |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | before + 5, `0 failed` |
| fileops (untouched) | `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileops 2>&1 \| grep Totals` | `47 passed, 0 failed, 1 skipped` |
| Suite | `RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 19` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N (plus `third_party/`, untracked new trees listed in §N) |
| Frozen code | `git diff --stat -- src/ops/FileOps.cpp src/ops/FileOps.h src/app/Dialogs.cpp src/app/Settings.cpp src/tools src/viewer .github installer scripts` | empty |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** THUMB-001 and TABS-001 are
  unmerged and touch `PaneWidget`/`MainWindow`; OPS-002 landed while
  this plan was written. M0 re-reads every citation; §0 pins the
  wait-for-merge.
- **H-2 The vendored build misbehaves.** Option names, the MSVC CRT
  default (must stay shared, `/MD` — the redist DLLs the CI stages
  are the app's runtime), and universal-macOS per-arch builds are
  documentation until probed. M0 probes all three before M1 builds on
  them; if libarchive's CMake resists, fall back to compiling its
  source file list directly into a static target of our own CMake —
  the fallback is stated here, not invented mid-run.
- **H-3 Entry-name encodings.** Legacy ZIP names that are not
  UTF-8-flagged may mojibake (libarchive reads the flag; CP437
  fallback varies). Cosmetic, not safety; recorded as a residual
  risk, not handled here.
- **H-4 A question storm.** An extract onto a matching folder asks
  per entry; the "all" answers exist (as in a copy), and
  fresh-folder mode — the default way to unpack — asks nothing. Same
  posture as the copy path; no throttle invented.
- **H-5 Leftover `.rcpart`.** A crash mid-job leaves a temp; the next
  job of the same name removes it first (§D.2), and nothing reads a
  `.rcpart` by suffix (`kindOf` ignores it — `.zip.rcpart` is not a
  recognised archive). A crash during the final rename is the one
  window where the real name does not exist and the temp does — the
  next run of the same command recovers it; not handled further.
- **H-6 The tests must not hang.** The `--timeout 120` bound, tiny
  fixtures, and stops set from progress callbacks keep every slot
  fast; no menu is ever `exec`ed offscreen.
- **H-7 The baselines drift.** Other SPECs land tests in
  `test_operationrunner`/`test_mainwindow` before this run; the
  deltas of §I are the claim, absolutes re-measured at M0.
- **H-8 `Done` and the panes.** §D.5's safety argument (Done runs
  while the runner is alive; the runner dies with the window) is
  pinned by `OperationRunner.cpp:363-398` today; if OPS-002's
  successors move the callback, M0's re-read catches it.
- **H-9 Windows behaviour.** Nothing in this SPEC was probed on
  Windows; the CI job's run of the suite is the first Windows fact.
  The Windows-specific traps found in research (CRT, no system zlib)
  are handled by building everything from source with the shared CRT.

## §M Residual risks (not fixed here)

- Legacy-encoding entry names (H-3) may read wrong characters.
- Symlinks inside a written ZIP rely on libarchive's storage of them;
  TAR stores them natively and is the format to pick when links
  matter.
- A million-entry extract asks nothing per entry in fresh-folder mode
  but produces a million rows in the pane's listing afterwards — the
  panes' listing performance is not this SPEC's ground.
- `README.md` and `.moai/project/product.md` are updated in the sync
  phase, not here.

## §N Files to modify

- `[ADD] third_party/zlib/` (pinned release; new tree)
- `[ADD] third_party/libarchive/` (pinned release; new tree)
- `[ADD] src/ops/Archives.h`
- `[ADD] src/ops/Archives.cpp`
- `[ADD] tests/archives.cpp`
- `[ADD] resources/icons/file-archive.svg`
- `[ADD] resources/licenses/libarchive.txt`
- `[ADD] resources/licenses/zlib.txt`
- `[MODIFY] src/ops/OperationRunner.h`
- `[MODIFY] src/ops/OperationRunner.cpp`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] src/panels/PaneWidget.h`
- `[MODIFY] src/panels/PaneWidget.cpp`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] resources/resources.qrc`
- `[MODIFY] tests/operationrunner.cpp`
- `[MODIFY] tests/mainwindow.cpp`

Sixteen first-party files plus the two vendored trees — the count
§Q reads. Not modified: `FileOps.{h,cpp}`, `Dialogs.{h,cpp}`,
`Settings.{h,cpp}`, `FileModel`/`FileProxyModel`/`FileView`, `Theme`,
`Shell`, the Updater, `.github/workflows/ci.yml`,
`installer/windows.nsi`, `scripts/`, `README.md` (sync phase).

## §O MX tag plan

Depth: moderate (one new engine with safety-critical paths).

- `// @MX:WARN: [SPEC-ARCH-001]` above the listing/validation pass —
  `// @MX:REASON:` nothing may be written before every entry's path
  and type has passed REQ-ARCH-007's checks; a new entry kind or path
  shape must be a validation change, not a writer's afterthought.
- `// @MX:WARN: [SPEC-ARCH-001]` above the extract write loop —
  `// @MX:REASON:` the stop check sits between chunks and the failure
  path must run the rollback of §E.4; a whole-entry read here would
  hang big entries and drop Stop.
- `// @MX:NOTE: [SPEC-ARCH-001]` above the temp-name rename in
  compress and fresh-folder extract — `// @MX:REASON:` the real name
  appears only when the job is complete; that invariant is what makes
  "leaves nothing behind" true.
- `// @MX:ANCHOR: [SPEC-ARCH-001]` on `Archives::extract` —
  `// @MX:REASON:` ARCH-002's archive reading (7-Zip/RAR browsing)
  starts from this signature and its listing pass rather than from a
  new reader.

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false` —
late-branch, nothing is created at plan time. The SPEC documents and
the roadmap row are committed on `main` at the end of this phase (by
the orchestrator; this background session may not commit). The run
pushes its commits straight to `main` (Route A), starting only after
THUMB-001 and TABS-001 have merged (§0) — vendored trees land in the
first run commit so the checkout stays buildable.

## §Q Tier fit

Sixteen first-party files plus two vendored third-party trees: over
M's 5-15 band, in L's ">15". The lines: ~900-1,100 product and ~800-900
test lines, over 1,000 total — L's line either way. The requirements
(12) and criteria (12) fit inside even M's 16/16 budget, and the
safety rules in the brief cannot be cut without losing the brief:
the formats, the three extract modes, the naming, the temp-name rule,
the three safety rules and the runner integration are the brief.
Honest estimate: **Tier L**. The two vendored trees carry no authored
lines; nothing was shaped to fit a smaller tier, and nothing is
deferred that the brief names.

## §R Exclusions ("What NOT to build")

Listed in `spec.md` §G. Not here even if easy: writing `.tar.gz`,
7-Zip or RAR anything; archives as folders or in-pane browsing
(ARCH-002); password-protected archives; an options dialog, a
compression-level setting, settings keys; undo; an extract preview;
a per-entry log; encodings beyond libarchive's own handling;
navigation keys for the new actions (context menu only). Anti-patterns:
any entry written before the listing pass has validated every path;
the real name used as the working name; archive content held in
memory beyond one chunk; a system tool spawned for archive work; a
test that needs `tar`/`zip` on the machine; questions asked from the
worker thread.
