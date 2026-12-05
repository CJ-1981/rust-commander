# SPEC-ARCH-001 — Implementation Plan

**Tier L** — re-estimated honestly from the roadmap's M. Eighteen
first-party files (`plan.md` §N: 18 — the count the plan-phase audit's
M-2 raised to 16 by wiring the licence texts into the About box — over
the 15 of M's band and in L's ">15"), about 900-1,100 product lines
(engine ~600, runner ~40, UI wiring ~180, glue/resources ~80) plus
about 800-900 test lines — over 1,000 in total, L's line either way —
and two vendored third-party trees on top. The requirements (12) and
acceptance criteria (12) sit inside even M's 16/16 budget, but the
file and line counts are what they are: Tier L, the same reading
FLAT-001's plan made. The Tier L plan-audit pass mark is 0.85.
Artifact set: the six files this house writes — no `design.md`
(`SPEC-FLAT-001`, Tier L, carries none either; the UI here is five
menu actions on existing surfaces, no new screen to design).

Route A (main-direct, late-branch: nothing created at plan time).
Development mode: `tdd` (`quality.yaml` `constitution.development_mode`),
RED -> GREEN -> REFACTOR, test by test.

Line numbers were first pinned to `main` at `f36c839` on 2026-12-05
and **re-pinned the same day to `main` at `9bdc7f4`** (the
`SPEC-TABS-001` `efb7a99` and `SPEC-COLS-001` `7e5cc5d` merges had
moved `MainWindow`, `PaneWidget`, `CMakeLists.txt`,
`resources.qrc` and `tests/mainwindow.cpp`). `SPEC-OPS-002` had just
merged (`5316d24`) while this plan was written, and its shapes are
what §C-§F cite — its files did not move. `SPEC-THUMB-001`
(`WT-thumb-images`) is still unmerged and in its sync phase; nothing
cited here comes from it, and §0 names what its merge will move. The
run re-reads every citation (§0).

## §0 Precondition: which `main`, and one writer at a time

The run **waits for `SPEC-THUMB-001`** — the one wait left. While this
plan was under its first audit, `SPEC-TABS-001` merged (`efb7a99`,
2026-12-05) and `SPEC-COLS-001` merged (`7e5cc5d`), so their waits are
satisfied. THUMB-001 is in its sync phase on `WT-thumb-images`; the
roadmap's "In progress" row for it tells other sessions not to start
SPECs that touch its files until the row closes. Its branch diff
(read on `WT-thumb-images`, not on `main`) touches, beyond its own new
files (`src/ops/Thumbnails.{h,cpp}`, `src/panels/GridProxyModel.{h,cpp}`,
`src/viewer/ImageViewerWindow.{h,cpp}`, `tests/thumbnails.cpp`,
`tests/imageviewer.cpp`), exactly the surfaces this SPEC edits:
`src/app/MainWindow.{h,cpp}`, `src/panels/PaneWidget.{h,cpp}`,
`CMakeLists.txt`, `resources/resources.qrc`, `tests/mainwindow.cpp` —
and `.github/workflows/ci.yml`, which this SPEC does not edit but
whose staging region (`ci.yml:388-393`) M0's re-read must then take
from the merged tree. They are **not** in `depends_on` — nothing here
stands on THUMB-001's APIs; the edits are textual, but two
write-capable runs must not share seven files. M0's re-read list is
therefore, at minimum: every cited line of those seven files plus
`ci.yml`. Before M0: `git status --porcelain` shows no `src/` or
`tests/` entry, and the baselines of §I are re-measured (THUMB-001
carries its own test shifts: two new test programs and new slots in
`test_mainwindow`/`test_panewidget`/`test_fileview`).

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

The libarchive build options are the run's first probe (M0), and the
off-list must be **complete**, because libarchive's CMake defaults
several optional dependencies ON and a configure that finds one links
it silently. Against libarchive v3.7.7's `CMakeLists.txt` (read for
this revision; `research.md` §6 sources), the options set for this
build: `BUILD_SHARED_LIBS=OFF` (static library only), `ENABLE_ZLIB=ON`
pointed at the vendored zlib (the gzip filter and ZIP deflate), and
explicitly **OFF**: the optional codecs `ENABLE_BZip2`, `ENABLE_LZMA`,
`ENABLE_ZSTD`, **`ENABLE_LZ4`**, `ENABLE_LZO` (already OFF),
`ENABLE_LIBB2`; the crypto backends `ENABLE_OPENSSL`, `ENABLE_NETTLE`
(already OFF), `ENABLE_MBEDTLS` (already OFF), `ENABLE_CNG`; the XML
and regex stack `ENABLE_ICONV`, **`ENABLE_LIBXML2`**, **`ENABLE_EXPAT`**,
`ENABLE_PCREPOSIX`, `ENABLE_PCRE2POSIX`; the platform-metadata support
**`ENABLE_ACL`**, `ENABLE_XATTR`; the bundled tool programs
`ENABLE_TAR`, `ENABLE_CPIO`, `ENABLE_CAT`, `ENABLE_UNZIP` (the
bsdtar/bsdcpio/bsdcat/bsdunzip executables); `ENABLE_TEST` (libarchive's
own unit and regression tests — there is no docs option in its CMake,
so nothing to switch there); `ENABLE_INSTALL` (nothing is installed
from the subdirectory); `ENABLE_WERROR` OFF for the Debug default.
The format readers have no per-format disable options — ZIP, 7-Zip and
RAR read support is compiled in and simply unused here. The vendored
trees are the unmodified pinned release archives (checksum-verified at
vendor time), so their doc and test sources stay on disk unbuilt; they
are not pruned, which keeps the pin verifiable. The exact option names
in the pinned version's CMake are still the probe's output to confirm.
On MSVC the third-party targets must keep the **shared CRT** the app
already uses (the CI stages the VC redist DLLs next to the exe,
`ci.yml:388-393`) — a `/MT` switch in the vendored trees is the trap
to check for (CMP0091 defaults; H-2).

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
   (`MainWindow.cpp:177-181`). So the pane method's `Done` only sets
   `m_selectNext = archivePath` — guarded by "the pane still shows
   the folder the archive was written to" — and the refresh that
   follows makes `restoreSelection` consume it
   (`PaneWidget.cpp:1350-1366`). The capture is pane-safe: `Done` can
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
   "Already there" is the platform's own existence check
   (`fs::exists` over a `symlink_status`, as `FileOps::nextFreeName`
   uses — `FileOps.h:128-133`), so on macOS and Windows a name that
   differs only by case lands on what is there and asks (AC-004 pins
   the case-insensitive row); on a case-sensitive file system it is
   written beside.
   The rules mirror the copy path faithfully but are this engine's
   own code — `FileOps`' `Engine` is not touched. §O adds an
   `@MX:NOTE` on the clash rules naming `FileOps.cpp:303-426`
   (`Engine::decide`, `Engine::decideAboutFolder`) as the mirror
   source, so the two cannot drift silently.
4. **Stop and failure (REQ-ARCH-011).** The engine records every path
   it wrote. A **stop** (tick returned false): completed entries stay,
   the entry being written is removed — exactly what a stopped copy
   does ("not half a file", `FileOps.cpp:477-481`); in fresh-folder
   mode the whole temp tree goes instead (nothing at the real name).
   A **failure** mid-job (space, limits, I/O): fresh-folder mode
   removes the temp tree; extract-here removes the recorded write set,
   so nothing the job wrote remains. An original that a Replace answer
   removed before the write is **not** restored — the copy engine
   deletes it first the same way (`FileOps.cpp:372-378`) — which is
   why the requirement says "nothing the job wrote remains", not "the
   destination is left as the job found it". Why the
   difference: Stop is the user's own halt and the house keeps what
   is done on Stop; a failure is the job's, and the user cannot tell
   a half-written output from a whole one — so none of it stays.
5. **Progress.** Bytes reported are **uncompressed bytes written**
   against the listing's total (or the running total when sizes are
   unknown), plus one unit per entry; a tick between write chunks.

## §F Decision 5: the safety rules, mechanically

- **Path validation** (REQ-ARCH-007), per entry, in the listing pass
  and again before each write. The mechanism, pinned: the engine does
  **its own split, on both separators, on every platform** — a `\` is
  rewritten to `/` first (ZIP requires forward slashes per APPNOTE,
  but Windows tools emit backslash names — a documented ecosystem
  hazard, libarchive issue 2307, the .NET `ZipArchiveEntry` mitigation;
  `fs::path`'s component split is NOT used, because it is
  platform-dependent: on POSIX it would not see the `\` at all) —,
  one trailing separator is stripped first (the folder marker the
  formats carry, so `sub/` stays a legal folder entry), and every
  component must pass `FileOps::isAllowedName` (`FileOps.h:126`) with
  no component left empty. That single mechanism catches, at minimum:
  a `..` component with either separator (`..` ends in a dot, which
  `isAllowedName` refuses); an absolute path — a leading `/` or `\`
  leaves an empty first component; a drive-letter head, absolute or
  drive-relative (`C:` and `C:evil` hold the `:` `isAllowedName`
  refuses); a UNC head (`\\server\share` — leading empty components);
  a trailing space or dot; a reserved device name under its own name
  or before an extension (`NUL`, `CON.txt`, `COM1` — the device check
  reads the base before the first dot); and the characters Windows
  forbids in any component (`* ? " < > |`, control characters). The
  entry type must be a plain file or a folder: a symlink or hardlink
  entry (anything else — devices, fifos) refuses the job, which by
  construction also forecloses the two follow-on cases, a link whose
  target points outside and a later file written through an earlier
  link — the refusal happens before anything is written. An entry the
  archive marks **encrypted** refuses the job the same way
  (`archive_entry_is_encrypted` on the entry,
  `archive_read_has_encrypted_entries` on the reader; libarchive
  cannot decrypt zip, so without this the job would die mid-write —
  the exact per-format reporting is an M0 confirmation, §B/§10 of
  `research.md`). Every refusal names the entry's path in the error.
  Nothing has been written yet when the listing pass refuses.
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
after `a.compare` (`MainWindow.cpp:370-374`), with the new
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
rule (`MainWindow.cpp:851`), inlined at the call site as DIRCMP's plan
did. No keys: nothing is free that would not collide, and the context
menu is the entry (`[NEEDS CLARIFICATION: shortcut keys]` —
recommended: none, as Checksums has none, `MainWindow.cpp:361`;
alternative: one key for the pair of compress actions).

They join the panes' context-menu list (`menuActions`,
`MainWindow.cpp:548-556`) and the File menu after `a.erase` under a
separator (`a.erase` at `:602`, the separators around it). 
`refreshActions` (`:868-903`) gains:

- compress actions: enabled on `work` (marks, or the cursor row);
- `a.extractHere` / `a.extractOtherPane`: enabled when the effective
  selection is **one** recognised archive (`Archives::isArchive`),
  and `a.extractOtherPane` additionally when the other pane shows a
  different folder (`:858-861`'s rule);
- `a.extractOwnFolder`: enabled when **every** effective item is a
  recognised archive (one or more).

`PaneWidget` gains two public methods beside `copyTo`/`moveTo`
(`PaneWidget.cpp:1641-1657`):

```cpp
void compressSelected(Archives::Format format);
void extractSelected(Archives::ExtractMode mode,
                     const QString &targetFolder = {});
```

The selection is read with the house pattern (marks, else the cursor
row, `PaneWidget.cpp:1531-1535`). `compressSelected` computes the name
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
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:25-76` | the five members after `compare` `:68` |
| `src/app/MainWindow.cpp` [MODIFY] | tools block `:344-374` | the five `make(...)` calls |
| | `menuActions` `:548-556` | the five added to the context-menu list |
| | File menu `:590-611` | the five after `a.erase` (`:602`) under a separator |
| | `refreshActions` `:868-903` | the enable rules of §G |
| `src/app/AboutDialog.cpp` [MODIFY] | `components()` `:36-45` | two component rows, one per library — libarchive (BSD-2) and zlib (zlib licence) — so the qrc'd texts of `resources/licenses/` have their consumer (audit M-2; the header stands unless a member is needed) |
| `src/panels/PaneWidget.h` [MODIFY] | beside `copyTo` `:227` | `compressSelected`, `extractSelected` |
| `src/panels/PaneWidget.cpp` [MODIFY] | beside `:1641-1657` | the two methods of §G |
| `CMakeLists.txt` [MODIFY] | `app_core` `:21-88` | `src/ops/Archives.cpp` |
| | after `:18` | the third-party glue of §B |
| | `target_link_libraries` `:89` | the static libarchive/zlib targets |
| | `APP_TESTS` `:149-150` | `archives` in the list |
| `resources/icons/file-archive.svg` [ADD] | new | the Lucide `file-archive` icon |
| `resources/licenses/libarchive.txt`, `zlib.txt` [ADD] | new | the licence texts |
| `resources/resources.qrc` [MODIFY] | `:49-53` | the two licence entries; the icon is found by name through `Icons::setIcon` |
| `tests/archives.cpp` [ADD] | new | 17 slots (§I) |
| `tests/operationrunner.cpp` [MODIFY] | slots `:149-` | 2 new slots (§I) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:172-` | 5 new slots (§I) |

Not modified: `FileOps.{h,cpp}`, `Dialogs.{h,cpp}`, `Settings.{h,cpp}`,
`FileModel`, `FileProxyModel`, `FileView`, `Theme`, `Shell`, the
Updater, `.github/workflows/ci.yml`, `installer/windows.nsi`,
`scripts/`, `README.md` (sync phase), `resources/icons/` beyond the
one added file. **No CI change**: the vendored libraries compile on
the runners from the checkout; both deployers and the NSIS staging
pick up nothing (statically linked into `app_core` — `research.md`
§6).

## §I The tests (RED -> GREEN) and the expected totals

Twenty-four new slots over twelve criteria. `tests/archives.cpp`
(engine slots first, `QTemporaryDir` per test, `ScriptedDialogs` for
the clash questions — `tests/helpers.h:90-132`); the roundtrip
fixtures are written by `Archives::compress` itself; the hostile
entries are committed byte arrays — the ustar headers of the plan-phase
draft, now joined by zip-format arrays for the backslash, drive-letter,
UNC, trailing-space/dot and device-name forms (validation must be
format-agnostic, audit m-4/M-1; a stored zip entry is a local header,
the name bytes and a data descriptor — small, exact, tool-free) —
`research.md` §7; the `.tar.gz` fixture is written in the test through
libarchive's own write API with the gzip filter (the test links what
the app links). `pathsThatEscapeTheDestinationAreRefused` and
`aSymlinkEntryRefusesTheExtract` are data-driven slots, one row per
hostile fixture; `extractHereAsksAboutWhatIsInTheWay` carries the
case-insensitive collision row (`EVIL.TXT` over an existing
`evil.txt`, asserted per the platform's own case rule).
No slot uses a system tool. The stop mechanism is stated **per
program** (audit m-2): the four archives stop slots drive the engine
directly, with a progress stub whose `tick` returns false after a
chosen report — deterministic, no runner involved; the two
operationrunner slots stop through the runner's `cancel()` from the
GUI side — the Bridge is runner-internal (the work lambda receives
`Bridge bridge(this)` it cannot swap, `OperationRunner.cpp:400-407`),
which is what AC-011's own wording already says.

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
| M3 | AC-007 | `anEncryptedEntryRefusesTheExtract` (archives) |
| M3 | AC-011 | `aStoppedExtractHereKeepsWhatIsDone` (archives) |
| M1 | AC-012 | `theSuffixRuleRecognisesTheListedSuffixes` (archives) |
| M4 | AC-011 | `aCompressJobRunsThroughTheQueueAndCanBeStopped` (operationrunner) |
| M4 | AC-011 | `anExtractJobStopsAndLeavesNothingBehind` (operationrunner) |
| M5 | AC-001 | `compressActionsActOnTheSelectionAndSelectTheArchive` (mainwindow) |
| M5 | AC-012 | `theExtractActionsFollowTheSuffixOfTheRow` (mainwindow) |
| M5 | AC-004 | `extractHereUnpacksIntoThePaneShown` (mainwindow) |
| M5 | AC-005 | `extractEachSelectedArchiveIntoItsOwnFolder` (mainwindow) |
| M5 | AC-006 | `extractToTheOtherPaneUnpacksThere` (mainwindow) |

**Baselines, measured 2026-12-05 and re-measured the same day on
`main` at `9bdc7f4`** (the plan-phase numbers at `f36c839` —
mainwindow 52, panewidget 48 — moved with the TABS `efb7a99` and COLS
`7e5cc5d` merges; audit m-6), offscreen: `test_fileops` `47 passed,
0 failed, 1 skipped`; `test_operationrunner` `23 passed, 0 failed,
1 skipped`; `test_mainwindow` `58 passed, 0 failed`; `test_panewidget`
`66 passed, 0 failed`; `test_operationswindow` `10 passed, 0 failed,
1 skipped`; the suite `RC_TEST_TRASH=1 ctest --test-dir build
--output-on-failure --timeout 120` → `100% tests passed, 0 tests
failed out of 18` (70.1 s). These absolutes move again when
THUMB-001 merges (§0: its branch adds slots to `test_mainwindow`,
`test_panewidget` and `test_fileview` and two new programs); the
**deltas are the claim**, absolutes re-measured at M0.

Expected after the run, as **before + delta** (absolutes re-measured
at M0; QtTest's `Totals` counts `initTestCase`/`cleanupTestCase`
beyond the slots — the correction SPEC-OPS-001 measured):

- `test_archives` (new): 17 slots → `Totals: 19 passed, 0 failed, 0
  skipped` on macOS and Linux; on Windows the link face of AC-003
  skips (`#ifndef Q_OS_UNIX` `QSKIP`, the guard
  `tests/fileops.cpp:646-648` uses) → `18 passed, 0 failed, 1 skipped`.
- `test_operationrunner` +2 slots → `Totals: 25 passed, 0 failed,
  1 skipped` (from the measured 23; the skip is the trash test's).
- `test_mainwindow` +5 slots → `Totals: 63 passed, 0 failed` (from the
  measured 58; THUMB-001's merge shifts the absolute first — M0
  re-measures, the +5 is the claim).
- `test_fileops` unchanged (47/0/1), `test_panewidget` unchanged
  (66/0/0), `test_operationswindow` unchanged (10/0/1).
- Suite: `0 tests failed out of` the M0-measured program count **+ 1**
  (`test_archives` is a new program; 18 programs measured at
  `9bdc7f4`, and THUMB-001's merge adds `test_thumbnails` and
  `test_imageviewer` before this run starts).

RED per slot: the header with empty bodies lands first (M1 opens with
`Archives.h`), so the build stays green and the assertions fail —
OPS-001's RED 2 shape. The runner and window slots fail on the
missing members until M4/M5 add them.

## §J Milestones (RED -> GREEN)

| M | Does | Ends with |
|---|---|---|
| M0 | The probe: re-read every cited line on the run's `main` (OPS-002 in; THUMB-001 awaited per §0, TABS `efb7a99`/COLS `7e5cc5d` merged mid-plan); add the vendored trees + CMake glue; one throwaway roundtrip probe (a zip and a tar written and read in a scratch binary, both architectures as built); the baselines of §I re-measured; the option names of §B and the per-format encrypted-entry reporting of §F pinned and written into `progress.md` | §H lines and §I totals confirmed or corrected; the probe facts recorded |
| M1 | `Archives.{h,cpp}`: `kindOf`/`isArchive`/`archiveNameFor`, the measure walk, the compress writer with the temp name and the stop-removes rule | 6 archives slots green |
| M2 | The extract core: the listing/validation pass, the limits and the space check, fresh-folder mode, the gzip filter read | 5 more archives slots green (11 total) |
| M3 | Extract-here mode: the clash rules, KeepBoth/Rename, the rollback, stop-keeps | 6 more archives slots green (17 total) |
| M4 | `OperationRunner::compress`/`extract` | 2 operationrunner slots green |
| M5 | The five actions, the icon, the menus, the About box's two licence rows, `refreshActions` rules, the pane methods; the full suite and the counts of §I; the scope and frozen-code checks of §K | 5 mainwindow slots green; `progress.md` §E.2 |

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| New program | `QT_QPA_PLATFORM=offscreen ./build/bin/test_archives 2>&1 \| grep Totals` | `19 passed, 0 failed, 0 skipped` |
| Runner | `QT_QPA_PLATFORM=offscreen ./build/bin/test_operationrunner 2>&1 \| grep Totals` | before + 2 = `25 passed, 0 failed, 1 skipped` |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | before + 5, `0 failed` |
| fileops (untouched) | `QT_QPA_PLATFORM=offscreen ./build/bin/test_fileops 2>&1 \| grep Totals` | `47 passed, 0 failed, 1 skipped` |
| Suite | `RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of` the M0-measured program count + 1 |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N (plus `third_party/`, untracked new trees listed in §N; a §N pair whose header needs no edit may be absent from the diff, no file outside §N may appear) |
| Frozen code | `git diff --stat -- src/ops/FileOps.cpp src/ops/FileOps.h src/app/Dialogs.cpp src/app/Settings.cpp src/tools src/viewer .github installer scripts` | empty |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** THUMB-001 is the one unmerged
  SPEC (its sync is in flight); TABS-001 (`efb7a99`) and COLS-001
  (`7e5cc5d`) landed while this plan was under audit — the plan's
  citations were re-pinned to `9bdc7f4` in the revision, and THUMB's
  merge will move the same seven files again. OPS-002 landed while
  this plan was written. M0 re-reads every citation; §0 pins the
  wait-for-merge and names the shared files.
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
  `test_operationrunner`/`test_mainwindow` before this run — it
  already happened once between the plan-phase draft and the revision
  (mainwindow 52 → 58, panewidget 48 → 66 with the TABS/COLS merges),
  and THUMB-001 moves them again; the deltas of §I are the claim,
  absolutes re-measured at M0.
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
- `[MODIFY] src/app/AboutDialog.{h,cpp}` (the About box shows the two
  licence texts — audit M-2)
- `[MODIFY] src/panels/PaneWidget.h`
- `[MODIFY] src/panels/PaneWidget.cpp`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] resources/resources.qrc`
- `[MODIFY] tests/operationrunner.cpp`
- `[MODIFY] tests/mainwindow.cpp`

Eighteen first-party files plus the two vendored trees — the count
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
- `// @MX:NOTE: [SPEC-ARCH-001]` above the clash rules of §E.3 —
  `// @MX:REASON:` these rules mirror `Engine::decide` and
  `Engine::decideAboutFolder` (`FileOps.cpp:303-426`) on purpose; a
  change there is a change here, or the extract's answers drift from
  the copy's (audit m-8).

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false` —
late-branch, nothing is created at plan time. The SPEC documents and
the roadmap row are committed on `main` at the end of this phase (by
the orchestrator; this background session may not commit). The run
pushes its commits straight to `main` (Route A), starting only after
THUMB-001 and TABS-001 have merged (§0) — vendored trees land in the
first run commit so the checkout stays buildable.

## §Q Tier fit

Eighteen first-party files plus two vendored third-party trees: over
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
