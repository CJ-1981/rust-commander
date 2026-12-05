# SPEC-ARCH-001 — Research

Read on `main` at `f36c839` on 2026-12-05, in the main checkout. Every
`file:line` below was read in this session. One session-mate merged a
branch to `main` while this plan was being written (`SPEC-OPS-002`,
`5316d24`): the OPS-002 code is IN this tree and the citations carry its
shapes; the run re-reads every citation anyway (plan §0). Library and
platform facts are from the public documentation listed at the foot;
whatever that pass could not settle is listed as what M0 must confirm.

Brief (`.moai/plans/roadmap.md`, "ARCH-001 — Compress and extract (M)"):
compress the selection to ZIP and TAR; extract here, to a new folder, to
the other panel; stop when the disk is nearly full or an archive unpacks
far beyond its size. **Where:** a new module in `src/ops/`, jobs through
`OperationRunner`. **Depends on:** OPS-001 — merged and superseded by
`SPEC-OPS-002`, whose rules a compress or extract job must now follow
(§4). **Decide first:** a library and its licence (§6) — this document's
main job.

## §1 The operations path a new job goes through

- `OperationRunner` (`src/ops/OperationRunner.{h,cpp}`) queues jobs and
  runs one at a time on `QtConcurrent::run` (`OperationRunner.cpp:400`).
  A job is a title, a `std::function<bool(FileOps::Progress &,
  FileOps::OverwritePrompt &, QString *error)>` and a `Done` callback
  (`OperationRunner.h:78-85`, `:36`). `copy` and `move` are enqueued
  exactly this way (`OperationRunner.cpp:132-150`); a compress or
  extract job is two more methods of the same shape. The worker's
  return: `false` with a non-empty `*error` fails the job; `false` with
  an empty error is a stop; `true` (or `false` with an error cleared)
  ends it clean — the `FileOps` contract (`FileOps.h:90-96`, the
  empty-error note).
- The job's `Done` runs on the GUI thread inside the watcher's finished
  handler (`OperationRunner.cpp:363-398`, `job.done(error)` at `:384`),
  after `jobEnded` has retired the row and before `finished` is emitted.
  It can safely touch the panes: the connection dies with the runner,
  and the runner (a child of `MainWindow`, `MainWindow.cpp:140` on
  today's `main`) dies
  with the window and its panes — a `Done` that captures a pane can only
  run while that pane is alive.
- `MainWindow` refreshes **both** panes on every `finished`
  (`MainWindow.cpp:177-181`), so an archive that appeared while the job
  ran is listed without any new code; the only pane work a compress
  needs afterwards is to put the mark on it (`PaneWidget::m_selectNext`,
  set by `newFolder` at `PaneWidget.cpp:1477`, consumed by
  `restoreSelection` at `:1350-1366`).
- The hold (Pause, OPS-001) is applied in `holdIfHeld` at every report
  (`OperationRunner.cpp:255-303`); Stop sets `m_cancelled`, which the
  worker sees at its next report (`OperationRunner.cpp:44-50`). A new
  engine that reports through `FileOps::Progress` gets Pause, Stop, the
  queue and the operations window for free — that is why the jobs must
  go through the runner.
- Questions cross to the GUI thread through `askGuiThreadQuestion`
  (`OperationRunner.cpp:435-465`); the `Bridge` is both a
  `FileOps::Progress` and a `FileOps::OverwritePrompt`
  (`OperationRunner.cpp:28`). An extract that takes the Bridge as its
  prompt asks its clash questions exactly where the copy path asks
  them.

## §2 The clash question, ready to be reused

- `FileOps::Existing` carries Cancel, Skip, Overwrite, SkipAll,
  OverwriteAll, **KeepBoth** ("write beside it, under the next free
  numbered name"), **Rename** (the answer carries the name) and **Merge**
  (`FileOps.h:14-23`); the answer is an `Answer` with a name for Rename
  (`:28-37`). `OverwritePrompt` asks per target and once per
  folder-of-the-same-name (`FileOps.h:67-82`). `GuiDialogs::askOverwrite`
  puts up Replace / Skip / Keep both / Rename… / Replace all / Skip all
  (`Dialogs.cpp:87-140`), `askMerge` Merge / Overwrite / Skip / Cancel
  (`Dialogs.cpp:174`).
- The rules that turn answers into names live in `Engine::decide`
  (`FileOps.cpp:303-362`): KeepBoth rewrites the target through
  `FileOps::nextFreeName` ("report 2.pdf" beside "report.pdf",
  dotfiles numbered whole, `FileOps.h:133`, `FileOps.cpp:993-1011`),
  Rename re-asks at most three times when the typed name is taken in
  the meantime. An extract engine that owns clash questions follows the
  same shapes and calls the same public `nextFreeName`; it does not
  reach into the `Engine`.
- The test seam: `ScriptedDialogs` in `tests/helpers.h:90-132` answers
  `askOverwrite` from a script and remembers the targets;
  `tests/operationrunner.cpp:25-62` has its own with a `whenAsked` hook.

## §3 Progress, bytes and the house shapes for a long job

- `FileOps::Progress` has the unit report
  `tick(done, total, current)` (`FileOps.h:54`) and, since OPS-002, the
  bytes report `tick(done, total, bytesDone, bytesTotal, current)`
  beside it (`FileOps.h:59-63`); `FileOps`' Engine sends both counts at
  every report (`FileOps.cpp:255`). The operations window's speed line
  reads the bytes (`OperationsWindow.h:36-38`, the estimate samples);
  REQ-OPS2-008 — every report carries both. A compress or extract
  engine overrides the bytes overload and reports real bytes: input
  bytes read for compress, uncompressed bytes written for extract.
- The house copies big files in 1 MiB chunks (`kChunkSize`,
  `FileOps.cpp:21`), reports after each chunk and, on a stop, removes
  the partial file ("not half a file", `FileOps.cpp:477-481`) — the
  precedent for our temp-name-and-remove rule. Small files go whole
  (`kFastCopyLimit`, `FileOps.cpp:22`).
- The measure-then-work shape is `Engine::begin` + `measure`
  (`FileOps.cpp:110-140`, `:241-251`): the whole walk is measured
  before anything is written, so the bar has a total from the first
  report and the empty-disk rule can be checked before writing.
  `FileOps::sizeOf` is the public byte-only form (`FileOps.h:121`).
- A job that reports nothing (trash) gets no window and cannot pause
  (`FileOps.cpp:864-891`; OPS-001 REQ-OPS-008) — our jobs report, so
  the whole machinery applies to them.

## §4 What SPEC-OPS-002 (merged, `5316d24`) requires of a new job

Its rules that bind a compress or extract job, as its `spec.md` §C
states them:

- **REQ-OPS2-001/005** — jobs open the one non-modal operations window;
  Stop and the Pause controls sit there. Nothing of the per-job dialog
  returns. Our jobs do nothing about windows; the runner does it.
- **REQ-OPS2-008** — every report of a copy, move or removal carries
  bytes beside the units. Our jobs are new operations, not copies, but
  the window's speed line (`OperationsWindow.h:36-38`) only works when
  they report bytes too — the plan makes it a rule for them.
- **REQ-OPS2-003/004** — closing the window keeps the work going; the
  last job's end closes it. Nothing for us to do.
- **REQ-OPS2-006** — a waiting job can be dropped before it starts
  (`cancelQueued`, `OperationRunner.cpp:320-339`): reported like a
  stopped job. A queued compress dropped this way must therefore have
  written nothing — true, because it never ran.
- **REQ-OPS2-010** — no estimate while held or before bytes have
  gathered. Free.
- The window tests changed with the window (`waitPaused`,
  `tests/operationrunner.cpp:110-147`); new runner tests follow the
  current fixtures, not the ones the OPS-002 plan describes.

## §5 Where the commands hang: panes, menus, actions

- The panes' context menu is filled from the window's action list:
  `MainWindow::createActions` builds `menuActions` and hands it to both
  panes (`MainWindow.cpp:548-556` on today's `main`);
  `PaneWidget::setMenuActions` stores
  it (`PaneWidget.cpp:633-636`) and `fillContextMenu` appends every one
  of them after Open (`PaneWidget.cpp:650-657`). There is one menu for
  a row and for empty space alike; a new action appears in both panes'
  context menus and in the File menu (the File menu adds them by hand,
  `MainWindow.cpp:590-611` — the tools rows `:604-609`).
- Actions are made with `make(&a.x, "icon", tr("…"), {keys}, handler)`
  (`MainWindow.cpp:263`); the tool actions sit at
  `MainWindow.cpp:344-374`. `refreshActions` decides what is enabled
  per active pane (`MainWindow.cpp:868-903`) — where the extract
  actions' suffix rule goes.
- What the selection is: `selectedPaths()`, with the row under the
  cursor standing in when nothing is marked — the pattern of
  `deleteSelected` (`PaneWidget.cpp:1528-1548`) and `copyToOtherPane`
  (`:1659-1669`). Operations are started pane-side (`copyTo`,
  `PaneWidget.cpp:1641-1648` calls `m_runner.copy`).
- "The other pane" is `from == m_left ? m_right : m_left`
  (`MainWindow::transfer`, `MainWindow.cpp:850-866`), with the
  both-panes-same-folder tell at `:858-861`.
- Double-click opens with the application: `openCursor` →
  `Shell::open` (`PaneWidget.cpp:1415-1436`); nothing today treats an
  archive specially (grepped `compress|extract|archive` over `src/`,
  `tests/`, `CMakeLists.txt`: only the Updater, below). `ARCH-002`
  (browse as folders) is a later SPEC; this one must keep Enter opening
  the archive with its application.
- Free space on the target volume: `Shell::freeBytes(path)`
  (`src/ops/Shell.h:34`), -1 when it cannot be told; the status line
  already shows it (`PaneWidget.cpp:1982-1985`).

## §6 The library: what Qt has, and the candidates

Nothing exists in the app today (§5's grep). The decision shapes
everything else.

### Qt 6 itself

- `qCompress`/`qUncompress` (documented with `QByteArray`) compress
  with zlib and prefix a 4-byte big-endian uncompressed size. That
  container is Qt's own; no other tool reads it, and it is not a ZIP
  file. **Documentation fact** (Qt docs, `doc.qt.io/qt-6/qbytearray.html`
  §qCompress); M0 confirms with one written probe before anything
  builds on it.
- **No public ZIP reader or writer exists in qtbase.** `QZipReader` and
  `QZipWriter` are private headers (`qzipreader_p.h`/`qzipwriter_p.h`,
  "not part of the Qt API", moved between QtGui and QtCore across
  versions); a 2026 thread on the qt-development list discusses making
  them public. Sources: codebrowser.dev/qt5 `qzipreader_p.h`,
  lists.qt-project.org May 2026 thread. The smallest honest first step
  with Qt alone is therefore `qCompress` — which is not an archive — so
  Qt alone cannot close even the ZIP half of the brief. **Marked as a
  documentation fact to confirm at M0** (check the installed 6.10.3
  headers for any public zip class).

### libarchive

- Reads (README's own list): old V7/ustar/GNU/pax tar, ZIP (store,
  deflate, encrypted), ZIPX, 7-Zip, **RAR and RAR 5.0 (read, with
  limitations)**, cpio, ISO9660, mtree, ar, LHA, CAB, XAR, WARC, plus
  the gzip/bzip2/xz/zstd/… filters. Writes: ustar/pax/GNU/V7 tar, ZIP
  (store/deflate), ZIPX, 7-Zip, cpio, shar, mtree, ISO9660, ar, WARC,
  XAR, with the same filters — so ZIP+TAR read/write now, and the
  7-Zip/RAR reading of `ARCH-002` from the same library later. Source:
  github.com/libarchive/libarchive README (fetched).
- Licence: **BSD 2-clause** overall ("libarchive is distributed under a
  2-clause BSD-style licence", COPYING), with a handful of file-level
  exceptions (three files UC Regents 3-clause, one public domain, the
  four blake2 files triple-licensed CC0/OpenSSL/Apache). A notice text
  for the About box's licence list (`resources/licenses/`,
  `resources.qrc:49-53` on today's `main`) covers it.
- Getting it: no system headers on macOS — verified locally:
  `archive.h` is in neither `/usr/include` nor the CommandLineTools
  SDK, so the libarchive that brew installs (keg-only, single-arch)
  cannot serve the **universal** macOS build the CI makes
  (`ci.yml:69`, `CMAKE_OSX_ARCHITECTURES="arm64;x86_64"`). The only
  clean route on macOS is to compile it from source as part of the
  build (vendored tree or CMake `FetchContent`) — which then serves
  Windows too (no system libarchive there at all) and costs CI nothing
  but configure time. It needs zlib for ZIP deflate; macOS ships
  libz (`/usr/lib/libz.1.2.12.dylib`, verified), Windows has none, so
  the zlib source comes along in the same vendored tree (zlib
  licence). The two `install-qt-action` steps (`ci.yml:51`, `:293`)
  stay as they are.

### minizip-ng, miniz, QuaZip, KArchive

- **minizip-ng**: ZIP only (create/extract/append, ZIP64, AES),
  compression backends zlib/zstd/lzma/bzip2/ppmd/Apple libcompression,
  CMake, **zlib licence**. No tar. Source: github.com/zlib-ng/minizip-ng
  (fetched).
- **miniz**: an independent zlib-API replacement (RFC 1950/1951) that
  also reads, writes and appends ZIP archives; ships as one amalgamated
  `miniz.c`/`miniz.h` pair; **MIT**; no encrypted-archive support.
  Source: github.com/richgel999/miniz (fetched). ZIP only — TAR would
  have to be hand-written (a ustar reader/writer is writable, but it
  duplicates what libarchive already does and ARCH-002 would need
  libarchive anyway for 7-Zip/RAR).
- **QuaZip**: LGPL, wraps minizip, ZIP only, "looking for additional
  maintainers" (github.com/stachenov/quazip, fetched). LGPL rules out
  comfortable static linking for an MIT app; ZIP only besides.
- **KArchive** (KDE): not evaluated in this session (unverified here);
  LGPL and a KDE Frameworks dependency — the licence and the
  dependency both weigh against it for this project.

### The system tools

- **macOS** (verified on this machine, read-only): `/usr/bin/tar` IS
  bsdtar — `tar --version` says "bsdtar 3.5.3 - libarchive 3.7.4
  zlib/1.2.12 liblzma/5.4.3 bz2lib/1.0.8"; `/usr/bin/bsdtar`,
  `/usr/bin/zip` (Info-ZIP), `/usr/bin/unzip`, `/usr/bin/ditto`,
  `/bin/pax` all exist; no `7z`. A written probe (in a temp folder
  outside the repository) confirmed bsdtar writes `.tar.gz` and,
  with `-caf`, a ZIP that Info-ZIP `unzip -l` lists correctly.
- **Windows**: `tar.exe` ships at `C:\Windows\System32\tar.exe`, based
  on libarchive's bsdtar; Microsoft's page documents create, list and
  extract of `.tar`, `.tar.gz`, `.zip` (and `.7z` per the current
  page). It entered Windows 10 in version 1803 (Insider build 17063,
  libarchive 3.3.2 then). Sources: learn.microsoft.com/en-us/windows/tar
  (fetched), the Microsoft announcement and coverage listed at the
  foot. **Not verified on a real Windows machine in this session** —
  no Windows host here; CI's Windows job is where it would be probed.
- **PowerShell** `Compress-Archive`/`Expand-Archive`: ZIP only;
  `Compress-Archive` uses `System.IO.Compression.ZipArchive`, "The API
  limits the maximum file size to 2GB", and it "ignores hidden files
  and folders"; names are UTF-8. Source: Microsoft Learn cmdlet page
  (fetched, quotes verbatim).

### Comparison

| Candidate | Reads | Writes | Licence | Into the four packages (DMG, NSIS, 2 zips) | CI cost | Risk |
|---|---|---|---|---|---|---|
| Qt alone (`qCompress`) | nothing usable | a Qt-only zlib blob | — | — | — | cannot close the brief at all |
| **libarchive, compiled from source (vendored/FetchContent) + zlib** | zip, tar (+gz/xz/zstd filters), 7z, rar5, … | zip, tar (+filters), 7z, … | BSD-2 (+file notices) | compiled into `app_core`; static — macdeployqt/windeployqt/NSIS staging pick nothing extra up | none beyond configure/build time (works off a clean runner, no package installs) | a C third-party tree in the build; M0 pins version, options and flags |
| minizip-ng | zip | zip | zlib | compiled in, as above | none | no TAR — the brief's second format needs a second mechanism |
| miniz | zip | zip | MIT | compiled in (one .c/.h) | none | no TAR; hand-written tar on top |
| QuaZip | zip | zip | LGPL | compiled in | none | LGPL + zip only + thin maintenance |
| system `bsdtar`/`tar.exe` via `QProcess` | zip, tar(+gz), (Windows: 7z per MS page) | zip, tar(+gz) | none of ours | nothing to ship | none | per-entry safety rules (path escapes, symlinks), byte progress, clash questions and version drift (libarchive 3.3.2 on Win10 1803 vs 3.7.4 on this Mac) would rest on parsing a tool's stdout; entry names with newlines and console encodings are the classic holes |
| PowerShell `Compress-Archive`/`Expand-Archive` | zip | zip | none of ours | nothing to ship | none | zip only, 2 GB API limit, hidden files skipped (both quoted above) |

### The call, and what it lost to

**Recommendation: libarchive, compiled from source into the build
(vendored tree preferred, `FetchContent` the alternative), writing ZIP
(deflate) and TAR, reading ZIP and TAR (+`.tar.gz`); 7-Zip and RAR
reading left to `ARCH-002`.** The reasons, in order of weight:

1. **The safety rules want per-entry inspection.** "An entry whose path
   escapes the destination is refused" and the bomb limits are
   requirements the app must own and test. libarchive exposes each
   entry's path, type and size before anything is written
   (`archive_read_next_header`), so the checks are in-process and
   testable; over a system tool they would rest on its stdout and on
   whichever libarchive version the user's Windows ships.
2. **Byte progress** — REQ-OPS2-008's speed line — comes from the same
   read loop; a tool gives entry names at best.
3. **One dependency serves `ARCH-002`** (7-Zip/RAR reading) without a
   second decision.
4. It costs the packaging nothing: static into `app_core`, the four
   packages, both deployers and the NSIS staging are untouched; CI
   installs no new package.

Closest alternative, and why it lost: **the system bsdtar route** —
genuinely cheaper in lines and zero dependency weight (and the same
engine under both platforms' tools), but it cannot give us owned,
deterministic path-escape refusal, byte progress or clash questions,
and its Windows floor (1803, libarchive 3.3.2) is outside our control.
Second: **miniz (+ hand-written tar)** — small and MIT, but the
hand-rolled tar is exactly the code libarchive already is, and
ARCH-002 would still bring libarchive in. Marked
`[NEEDS CLARIFICATION: library choice]` in `plan.md` §B with this
recommendation and the bsdtar alternative.

## §7 Tests: the programs, the fixtures, the baselines

- 18 programs today (`CMakeLists.txt:149-150` — `operationswindow`
  joined with OPS-002), each run offscreen (`:156`); a new engine
  program is one more `APP_TESTS` line and one executable.
- Fixtures without a system tool, as the plan demands: roundtrip
  fixtures are **built by the code under test** (compress writes the
  archive, extract reads it back); the hostile fixtures are
  **committed byte arrays** — the ustar headers of the draft (a `..`
  entry, an absolute-path entry, a symlink entry; a ustar header is
  512 bytes and its fields are plain octal text) now joined, at the
  plan-audit revision, by zip-format arrays for the Windows name
  forms (backslash separators, drive letters absolute and relative, a
  UNC head, trailing space/dot, reserved device names), a two-entry
  ustar array (a symlink followed by a file stored through it), and a
  zip array with the encrypted general-purpose flag set — each a
  small, exact, tool-free fixture. No test spawns a tool.
- `tests/archives.cpp` will follow `tests/fileops.cpp`'s shape
  (engine slots first; `QTemporaryDir` per test; `ScriptedDialogs` for
  the clash questions), `tests/operationrunner.cpp` its `Fixture`
  (`:65-102`) and `waitPaused` (`:118-147`), `tests/mainwindow.cpp` its
  `Fixture` (`:95-152`, left `/a` with `one.txt`, `two.txt`, `sub/`,
  right `/b` with `note.txt`) and action triggering.
- **Baselines, measured 2026-12-05** on the `build/bin` binaries
  (built 15:29 today, matching this tree; not built by this session),
  offscreen: `test_fileops` `Totals: 47 passed, 0 failed, 1 skipped`;
  `test_operationrunner` `23 passed, 0 failed, 1 skipped`;
  `test_mainwindow` `52 passed, 0 failed`; `test_panewidget`
  `48 passed, 0 failed`; `test_operationswindow` `10 passed, 0
  failed, 1 skipped`; the suite `RC_TEST_TRASH=1 ctest … --timeout
  120` → `100% tests passed, 0 tests failed out of 18` (41.8 s).
- **Baselines re-measured 2026-12-05 (plan-audit revision)** on the
  same binaries after the TABS `efb7a99` and COLS `7e5cc5d` merges
  landed on `main` at `9bdc7f4` — the numbers the plan and the
  acceptance head now carry: `test_fileops` 47/0/1 and
  `test_operationrunner` 23/0/1 and `test_operationswindow` 10/0/1
  unchanged; `test_mainwindow` **58/0/0** (was 52) and
  `test_panewidget` **66/0/0** (was 48); the suite again
  `100% tests passed, 0 tests failed out of 18` (70.1 s). THUMB-001's
  merge will shift them again; the deltas are the claim, absolutes
  re-measured at M0.

## §8 Branches and SPECs in flight (what moves under this plan)

- **`SPEC-OPS-002`** — merged into `main` at `5316d24` (frontmatter
  `status: implemented`, sync evidence committed `cdb74de`; the
  roadmap's "In progress" row still shows the run — the roadmap text
  predates the merge). Its code is what §1-§4 describe.
  `depends_on: [SPEC-OPS-002]`: the job/queue/bytes rules of this SPEC
  are written on its merged shapes. Note for the run gate: the strict
  pre-flight reads `implemented` as unfulfilled — it waits for the
  sync commit that flips `completed`, or the owner overrides with a
  logged rationale. Nothing of substance is missing from `main`.
- **`SPEC-THUMB-001`** (`WT-thumb-images`) and **`SPEC-TABS-001`**
  (`WT-tab-menus`) are being run in worktrees, unmerged; both change
  `PaneWidget.{h,cpp}` and `MainWindow.{h,cpp}`, which this SPEC also
  touches — `PaneWidget` adds two methods, `MainWindow` adds actions to
  two lists and rules to `refreshActions`. They are **not** in
  `depends_on` (nothing here stands on their APIs; the edits are
  textual), but the run waits for their merges anyway, and M0 re-reads
  the touched regions (plan §0, hazard H-1). `SPEC-COLS-001`
  (`WT-cols-columns`) touches `FileView`/`FileModel`, not this SPEC's
  regions.
- Plans written in parallel by other sessions (SORT, PANELS, EDIT)
  write only under `.moai/specs/`; no `src/` conflict exists at plan
  time.
- **Update, 2026-12-05 (plan-audit revision).** `SPEC-TABS-001`
  merged at `efb7a99` and `SPEC-COLS-001` at `7e5cc5d` — their waits
  are satisfied and this document's `f36c839` citations for
  `MainWindow`, `PaneWidget`, `CMakeLists.txt`, `resources.qrc` and
  `tests/mainwindow.cpp` were re-pinned to `main` at `9bdc7f4` in the
  plan. `SPEC-THUMB-001` is now the one unmerged SPEC, in its sync
  phase on `WT-thumb-images`; its branch diff (read on the branch)
  adds `src/ops/Thumbnails.{h,cpp}`,
  `src/panels/GridProxyModel.{h,cpp}`,
  `src/viewer/ImageViewerWindow.{h,cpp}`, `tests/thumbnails.cpp`,
  `tests/imageviewer.cpp` and touches exactly this SPEC's shared
  surfaces: `MainWindow.{h,cpp}`, `PaneWidget.{h,cpp}`,
  `CMakeLists.txt`, `resources/resources.qrc`,
  `tests/mainwindow.cpp`, plus `.github/workflows/ci.yml`. Still not
  a `depends_on` — nothing here stands on its APIs.

## §9 Conventions observed

- Frontmatter: the 12 canonical fields, `tier`, `depends_on`;
  `status: planned` as `SPEC-DIRCMP-001` carries; `phase` a release
  target — the newest planned sibling carries `"v0.5.0 target"`, this
  one takes the same (`CMakeLists.txt:10` says the project is at
  0.3.1).
- Sections HISTORY, §A…§H; requirements `REQ-ARCH-NNN` in GEARS under
  "§C Requirements (GEARS)" with delta markers; the acceptance summary
  table in `spec.md` §F, Given-When-Then in `acceptance.md` §D;
  `### Out of Scope — <topic>` headings with `-` bullets; progress.md
  with §E.1-§E.4.

## §10 What M0 must confirm (documentation facts and probes)

1. **libarchive vendored build**: the pinned release configures and
   builds as a static library with only what this SPEC needs (static
   runtime on MSVC, no OpenSSL/nettle/iconv, zlib pointed at the
   vendored zlib; the exact CMake option names are the probe's
   output), and links into `app_core` on both platforms, universal on
   macOS. The exact option names are documentation, not probed.
2. **A written roundtrip probe**: one tiny zip written and read back,
   one tiny tar likewise, in the test program's build — before M1
   builds on the API shapes.
3. **Qt's own offer**: the installed Qt 6.10.3 headers hold no public
   ZIP class, and `qCompress`'s container is not a ZIP (written
   probe). Only the negative result matters — it closes the "Qt
   alone" row.
4. **Windows `tar.exe`**: never probed here (no Windows host). It
   matters only if the owner overrides the library choice toward the
   system-tool route; then the Windows CI job probes it first.
5. **The baselines of §7** are re-measured at M0 before the first
   edit; other SPECs landing first shift them (they already did once —
   TABS/COLS moved `test_mainwindow` to 58 and `test_panewidget` to
   66; THUMB-001 will move them again).
6. **Encrypted-entry reporting** (added at the plan-audit revision):
   on the pinned libarchive, that `archive_entry_is_encrypted` and
   `archive_read_has_encrypted_entries` report what this SPEC's
   refusal needs for zip — the test fixture sets the zip
   general-purpose encryption flag bit, and the listing pass must see
   it; `archive.h` documents the reader-level call ("Returns 1 if the
   archive contains at least one encrypted entry") and the
   `ARCHIVE_READ_FORMAT_ENCRYPTION_*` constants. The per-format facts
   are documentation until this probe runs.

## Sources (opened in this session)

- https://doc.qt.io/qt-6/qbytearray.html — `qCompress`/`qUncompress`
  (zlib + 4-byte big-endian size prefix; not a ZIP).
- https://codebrowser.dev/qt5/qtbase/src/gui/text/qzipreader_p.h.html —
  the private `QZipReader` header ("not part of the Qt API").
- https://lists.qt-project.org/pipermail/development/2026-May/047181.html —
  "Either remove or make QZip{Reader,Writer} official".
- https://github.com/libarchive/libarchive (README) — format lists.
- https://raw.githubusercontent.com/libarchive/libarchive/master/COPYING —
  the BSD-2-clause statement and file-level exceptions.
- https://raw.githubusercontent.com/libarchive/libarchive/v3.7.7/CMakeLists.txt
  — read for the plan-audit revision: the option defaults the M0
  configure must answer (`ENABLE_LZ4`/`ENABLE_LIBXML2`/`ENABLE_EXPAT`/
  `ENABLE_ACL` and the rest default ON; the tool programs, `ENABLE_TEST`,
  `ENABLE_INSTALL`, `BUILD_SHARED_LIBS`; no docs option exists).
- https://raw.githubusercontent.com/libarchive/libarchive/v3.7.7/libarchive/archive.h
  — read for the plan-audit revision: `archive_read_has_encrypted_entries`,
  the passphrase API, the `ARCHIVE_READ_FORMAT_ENCRYPTION_*` constants
  (the m-7 refusal's API surface; `archive_entry_is_encrypted` lives in
  `archive_entry.h`).
- https://github.com/zlib-ng/minizip-ng — ZIP-only, zlib licence,
  backends, CMake.
- https://github.com/richgel999/miniz — MIT, single-file, ZIP
  read/write/append, no encryption.
- https://github.com/stachenov/quazip — LGPL, wraps minizip, ZIP only.
- https://learn.microsoft.com/en-us/windows/tar — tar.exe shipped with
  Windows, bsdtar/libarchive-based, tar/tar.gz/zip/7z.
- https://learn.microsoft.com/en-us/powershell/module/microsoft.powershell.archive/compress-archive
  — ZipArchive 2 GB limit, hidden files ignored, UTF-8 names.
- https://techcommunity.microsoft.com/blog/containers/tar-and-curl-come-to-windows/382409
  — tar.exe's arrival (build 17063; stable 1803).
- Local, read-only (this Mac): `tar --version`, `which zip unzip bsdtar
  ditto pax`, the CommandLineTools SDK's missing `archive.h`,
  `/usr/lib/libz.1.2.12.dylib`, and a bsdtar write/read probe in a
  temp folder outside the repository.
