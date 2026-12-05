# SPEC-DIRCMP-001 — Implementation Plan

Tier M — the roadmap's own sizing. By the table of `spec-workflow.md`:
twelve files (`plan.md` §N), inside M's 5–15; about 550–650 source
lines plus about 450–550 test lines, at M's 300–1000 line rather than
under it — the honest reading is stated in §Q. Requirements 8,
acceptance criteria 8, both under M's ceiling of 16. The Tier M pass
mark of the plan audit is 0.80.

Route A (main-direct, late-branch: nothing created at plan time).
Development mode: `tdd` (`quality.yaml` `constitution.development_mode`),
RED -> GREEN -> REFACTOR, test by test.

Line numbers are those of `main` at `46cf3fd`, read on 2026-12-05.
**They are re-read at the start of the run** (§0): `SPEC-THUMB-001`
moves the `PaneWidget` lines this plan cites before this SPEC runs.

## §0 Precondition: which `main`, and one writer at a time

The run **waits for `SPEC-THUMB-001`** to merge. It is being run on
`WT-thumb-images` right now, and its diff (read in this session,
`research.md` §8) does three things this SPEC stands on:

- `FileView` gains `setMarkedPaths(const QStringList &)`,
  `setCurrentPath(const QString &)`, `scrollToPath(const QString &)`
  and the signals `cursorChanged()` / `selectionChanged()` — the
  path-based selection APIs REQ-DIRCMP-008's seam is written on.
- `PaneWidget::restoreSelection` is rewritten onto those APIs;
  `m_lastCursorPath` joins `m_lastCursorRow`. The method this SPEC
  adds (`selectPaths`, §G) sits beside it and calls the same three
  view methods — no selection-model arithmetic anywhere.
- `CMakeLists.txt` gains `GridProxyModel`, `Thumbnails` and a
  `thumbnails` test in `APP_TESTS`. This SPEC's additions to the same
  file (§H) are separate lines; a merge is mechanical.

THUMB-001 does **not** touch `MainWindow.{h,cpp}`, `Settings`, or
`src/tools/` — the tools block of `MainWindow.cpp:301-326` and the
File menu `:549-553` this SPEC edits are untouched by it. `SPEC-UNDO-001`
(planned by another session) edits `MainWindow.cpp`'s **Edit** menu and
`src/ops/` — different regions; its `spec.md` was read to confirm no
overlap. The four plans written in parallel (CLIPHIST, FLAT, PALETTE,
DIRCMP) write only under `.moai/specs/`; no `src/` conflict exists at
plan time. Before M0: `git status --porcelain` shows no `src/` or
`tests/` entry, and the baselines of §I are re-measured (other merged
SPECs add tests to these very programs).

## §A Context

See `spec.md` §A-§B and `research.md`. One engine namespace and one
window, a menu item with a factory call, one method on `PaneWidget`,
one connection in `MainWindow`. Nothing under `src/ops`, `src/panels`
beyond that one method, `src/viewer`, `Settings` or the resources
changes; the copy path (F5/F6) is not touched.

## §B Decision 1 (most likely to change): the verdict taxonomy and the date rule

Eight verdicts, one `enum class Verdict` in `FolderCompare`:
`OnlyLeft`, `OnlyRight`, `Identical`, `NewerLeft`, `NewerRight`,
`SizeDiffers`, `ContentDiffers`, `BothFolders`.

Rules, in the order the engine applies them:

1. No namesake -> `OnlyLeft` / `OnlyRight`. Files and folders alike:
   a folder only on the left is `OnlyLeft` — the brief wants it marked
   so F5 copies the whole folder over.
2. A folder with a namesake -> `BothFolders`; nothing inside is read
   or listed. A link to a folder counts as a folder (and is never
   descended into, so no cycle is possible); a link to a file counts
   as a file, as `QFileInfo` tells it.
3. Two files, sizes differ -> `SizeDiffers` without reading either
   (content compare changes nothing here: different sizes cannot have
   equal bytes).
4. Two files, sizes equal:
   - content compare **off**: |left.msecsTo(right)| <= 2000 ->
     `Identical`; otherwise the later side wins -> `NewerLeft` /
     `NewerRight`.
   - content compare **on**: bytes equal -> `Identical` whatever the
     dates (a copy that kept its size but was touched reads identical
     — the reason the checkbox exists); bytes differ -> `ContentDiffers`
     (the list still shows both dates, so which side is newer stays
     visible).

The **2-second tolerance is inclusive** (`<= 2000` ms): two writes in
one FAT time step are identical. `msecsTo` compares instants, so a
file copied across time zones does not read as newer — **Qt fact**,
to be confirmed at M0 with a written date pair before anything builds
on it; if it surprises, the engine compares
`toMSecsSinceEpoch()` values instead (same shape, explicit UTC).

Why a flat taxonomy and not a per-row flag set: the list, the summary
and the marking rule (REQ-DIRCMP-007) all read the same one enum —
`mark == verdict is not Identical and not BothFolders` — and every
test asserts on one value.

Rejected: a `SameSizeDifferentDate` verdict merged into `SizeDiffers`
(hides the newer side, which is the brief's whole point); treating
folder-on-both-sides as `Identical` (the summary could not say how
many folders were skipped unread).

## §C Decision 2: the byte loop

One static function in `FolderCompare`:

```cpp
// The first index at which the two files' bytes differ, or -1 when the
// files are equal. Reads in chunks of kChunkBytes, checks `stop`
// between chunks, reports bytes through `report`. False when stopped.
bool sameBytes(const QString &left, const QString &right,
               qint64 size, const std::atomic<bool> &stop,
               const Report &report);
```

Both files are opened, read chunk by chunk (1 MiB, the house chunk
size `kChunkSize` of `DuplicateFinder.cpp:20`) and compared with
`std::memcmp` on the filled spans; the first differing byte ends the
pair. The stop check sits between chunks — a Stop interrupts a
multi-gigabyte pair within a chunk's work. Nothing streams into
memory beyond two chunks. The `Report` carries bytes read so far, the
shape `DuplicatesWindow` shows as its determinate bar.

Rejected: hashing both and comparing digests (proves sameness only
probabilistically and reads everything even when byte 3 differs);
`QFile::map` (a Windows mapping of a file being written can fail;
chunks are what the house already does).

## §D Decision 3: pairing

One `QHash<QString, int>` of the right folder's names -> row index,
built once per comparison, keyed by the name **as the platform spells
paths** (on Windows the key is the name lowered with
`QLocalFile::nameFilters`-style `toLower` — an engine-local
`kNameCase` constant with the same `#ifdef Q_OS_WIN` rule as
`FileView.cpp:41-44`; the engine cannot reach into the view's
anonymous namespace). The left listing is then walked once: lookup,
classify, append a record. The record carries the **first-listed
spelling** of the name, so the list shows what the disk shows. Names
differing only in case inside one folder cannot both exist on
Windows or on the default macOS volume; on a case-sensitive volume
they are two entries and each pairs with its own spelling — correct
by construction, nothing to handle.

Listing: `std::filesystem::directory_iterator` per side with an
`error_code`, attributes from `QFileInfo(path)` (name, isDir, size,
lastModified) — the exact shape of `DuplicateFinder.cpp:292-295` and
`FileSearch.cpp:390-402`. Hidden entries arrive in the iterator
naturally and are compared; there is no filter option (spec §G).

## §E Decision 4: the worker, the stop and the reports

Exactly the `DuplicatesWindow` machinery, named for this window:

- `std::shared_ptr<std::atomic<bool>> m_stopFlag`, replaced at every
  Compare (`DuplicatesWindow.cpp:1162`).
- `QFutureWatcher<FolderCompare::Result>` + `QtConcurrent::run`
  (`:1163-1178`), `finished` lambda takes the result and deletes the
  watcher.
- The engine's `Report` lambda hops to the GUI thread with
  `QMetaObject::invokeMethod(this, …, Qt::QueuedConnection)`
  (`:1171-1175`); the slot ignores reports that arrive after the
  compare ended (`:1214-1219` guard).
- `stopButton` sets the flag; the destructor sets it and
  `waitForFinished()`s the watcher before the window dies
  (`:943-956`) — REQ-DIRCMP-005's close-while-running clause.
- Progress: the walk reports entries so far (indeterminate bar, "… N
  entries"); the content reads report bytes of the pair being read
  (determinate bar against the pair's size), as `showProgress`
  switches modes (`DuplicatesWindow.cpp:1214-1233`).

`Result` carries the records, `stopped`, and the counts the summary
needs; the engine computes nothing per-verdict on demand that the
summary would have to re-walk.

## §F Decision 5: the window, its entry, and its key

`FolderCompareWindow`, a `QDialog`, `WA_DeleteOnClose`, static
`open(const QString &left, const QString &right, Dialogs &, QWidget
*parent)` — the `CompareWindow::open` shape
(`CompareWindow.cpp:247-260`), whose accessors-for-tests convention
this window follows (public const getters for the fields, the
checkbox, the buttons, the table, the status label).

Layout, top to bottom: left field + Browse, right field + Browse (the
`CompareWindow.cpp:273-305` grid), a `Compare by content` checkbox
(starts off), a row of `Compare` (default) / `Stop` / `Mark in
panes`, the table, the status line (objectName `folderCompareStatus`,
the `CompareWindow.cpp:376-378` seam). Table columns: Name, Verdict,
Left size, Left modified, Right size, Right modified; differences
first, then by name — a fixed model order, no user sorting (out of
scope, spec §G).

Entry point: `a.compareFolders = make(nullptr, "arrow-left-right",
tr("Compare folders"), {}, [this, pane] { FolderCompareWindow::open(
pane()->directory(), otherPane()->directory(), *m_dialogs, this); })`
after `a.compare` (`MainWindow.cpp:323-326`), added to the File menu
after `:553`. `otherPane()` is `pane() == m_left ? m_right : m_left`
— the `transfer` rule (`:736`), inlined at the call site.

**[NEEDS CLARIFICATION: a shortcut key]** — Recommended: no key, as
Checksums has none (`MainWindow.cpp:314`); the menu item is one click
and the tool is occasional. Alternative: a key beside Compare files'
`Ctrl+Shift+C` (nothing is allocated there today); the owner can name
one without touching the plan's structure.

Marking: `Mark in panes` is enabled once a comparison has finished
(stopped counts as finished — the partial result is what was found);
it emits `applyRequested(const QStringList &leftPaths, const
QStringList &rightPaths)` and the **window deletes nothing and marks
nothing itself**. The paths are the full paths of the records the
marking rule picks, per side.

## §G Decision 6: the pane seam, and the connection

`PaneWidget` gains one public method:

```cpp
// Marks the named entries of the folder shown; the marks that were
// there give way. The cursor comes to the first mark. Names the pane
// does not list are passed over.
void selectPaths(const QStringList &paths);
```

Implementation, on the merged THUMB-001 APIs: collect the paths that
have a row (`m_proxy->indexForPath`), `m_view->setMarkedPaths(found)`,
then `setCurrentPath(found.first())` + `scrollToPath(...)` when
`found` is not empty — the exact calls of THUMB's rewritten
`restoreSelection` (`research.md` §8), with the same empty-list
outcome as `restoreSelection`'s tail (nothing marked, cursor as it
is). On a pre-THUMB `main` this shape does not compile, which is why
§0 pins the merge order. Unknown paths are dropped by the
`indexForPath` check — REQ-DIRCMP-008's clause — so a folder that
changed between the compare and the click cannot mark what is not
there.

`MainWindow` connects the window's `applyRequested` when the window is
opened, in the `open` call's lambda: left paths ->
`m_left->selectPaths(...)`, right paths -> `m_right->selectPaths(...)`.
The connection dies with the window (the lambda holds a
`QPointer<FolderCompareWindow>`-free plain connect on the window
instance — `connect(window, &FolderCompareWindow::applyRequested, …)`
with the window as sender object is cleaned up when the
`WA_DeleteOnClose` window is destroyed).

The panes are **not** activated, focused or refreshed by a mark:
whatever pane is active stays active, and the marks are already
correct for the listings shown — a listing that arrives later applies
its own restore, as today. (The compare just read the disk; a listing
older than that is the watcher's business, `PaneWidget.cpp:209-217`.)

## §H File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/tools/FolderCompare.h` [ADD] | new | the `FolderCompare` namespace: `Verdict`, `Entry`, `Progress`, `Result`, `Report`, `compare(options, stop, report)`, `sameBytes(...)`, `summaryText(result)`, `pathsToMark(result, side)` — the last two so the window and the tests read the rules and never re-derive them |
| `src/tools/FolderCompare.cpp` [ADD] | new | the listing/pairing walk (§D), the verdict rules (§B), the byte loop (§C), the summary string, ~260 lines |
| `src/tools/FolderCompareWindow.h` [ADD] | new | the dialog class: `open`, accessors, `applyRequested`, `compareFinished`, private worker members (§E) |
| `src/tools/FolderCompareWindow.cpp` [ADD] | new | layout, the worker wiring of §E, the table model, the summary line, ~330 lines |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:67` | `QAction *compareFolders = nullptr;` after `compare` |
| `src/app/MainWindow.cpp` [MODIFY] | tools block `:301-326` | the `make(...)` of §F after `a.compare` `:323` |
| | File menu `:549-553` | `file->addAction(a.compareFolders);` after `:553` |
| `src/panels/PaneWidget.h` [MODIFY] | public block, beside `selectAll()` `:136` | `void selectPaths(const QStringList &paths);` |
| `src/panels/PaneWidget.cpp` [MODIFY] | beside `restoreSelection` `:962` | the method of §G |
| `CMakeLists.txt` [MODIFY] | `app_core` sources `:70-73` | the two tool file pairs |
| | `APP_TESTS` `:145-146` | `foldercompare` in the list |
| `tests/foldercompare.cpp` [ADD] | new | 8 slots (§I) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:170-234` | 3 new slots (§I) |
| `tests/panewidget.cpp` [MODIFY] | slots `:231-` | 1 new slot (§I) |

Not modified: `Settings.{h,cpp}`, `FileModel.{h,cpp}`,
`FileProxyModel.{h,cpp}`, `FileView.{h,cpp}` (the seam calls THUMB's
existing APIs), `Theme.cpp`, resources, `README.md` (sync phase),
`FileOps`/`OperationRunner`, the context-menu list
(`MainWindow.cpp:493-496`) and the pane button row (`:502-524`).

## §I The tests (RED -> GREEN) and the expected totals

Fourteen new slots. Fixtures as today: `tests/foldercompare.cpp` works
on a `QTemporaryDir` with `writeFile` / `makeFolder` /
`setModified` (`tests/helpers.h:22`, `:28`, `:33`) and drives the
window through its accessors, `std::unique_ptr`, as
`tests/compare.cpp:270` does — nothing ever `exec`s. The stop test
sets the atomic from the engine's `Report` callback after the first
report, so the stop is deterministic and fast. The mainwindow slots
use its `Fixture` (`tests/mainwindow.cpp:92-131`) and trigger the
action or click the window's buttons; no menu of the new window is
ever `exec`ed.

| Milestone | AC | Slot (program) |
|---|---|---|
| M1 | AC-002 | `pairsEntriesByNameAndKind` (foldercompare) |
| M1 | AC-003 | `entriesOnOneSideAreReportedSo` (foldercompare) |
| M1 | AC-003 | `verdictsFollowSizeAndDate` (foldercompare) |
| M1 | AC-003 | `theDateToleranceIsTwoSeconds` (foldercompare) |
| M2 | AC-004 | `contentCompareMakesEqualBytesIdentical` (foldercompare) |
| M2 | AC-004 | `contentCompareFindsDifferentBytesWithoutReadingOtherSizes` (foldercompare) |
| M2 | AC-005 | `aStoppedCompareKeepsWhatItFound` (foldercompare) |
| M3 | AC-006 | `theSummaryCountsTheVerdicts` (foldercompare) |
| M3 | AC-001 | `theWindowComparesTheFoldersInItsTwoFields` (foldercompare) |
| M4 | AC-008 | `selectPathsMarksTheNamedPathsAndSetsTheCursor` (panewidget) |
| M4 | AC-001 | `compareFoldersOpensWithBothPaneFolders` (mainwindow) |
| M4 | AC-005, AC-007 | `applyingTheCompareMarksBothPanes` (mainwindow) |
| M4 | AC-007 | `theMarkedFilesCopyToTheOtherPaneWithF5` (mainwindow) |
| M4 | AC-005 | `theWindowStaysUsableWhileComparing` (mainwindow) |

That is 9 slots in the new program, 4 in `test_mainwindow`, 1 in
`test_panewidget` — fourteen tests over eight criteria, because
several tests carry two ACs (the table above names them per row).

**Baselines, measured 2026-12-05** on the binaries of `build/bin`
(built today, matching this tree; `cmake` was not run by this
session), offscreen: `test_compare` `Totals: 14 passed, 0 failed`;
`test_mainwindow` `Totals: 51 passed, 0 failed`; `test_panewidget`
`Totals: 48 passed, 0 failed`; the suite
`ctest --test-dir build --output-on-failure --timeout 120` →
`100% tests passed, 0 tests failed out of 17` in 23.4 s. QtTest's
`Totals` counts `initTestCase` and `cleanupTestCase` beyond the slots
(the correction SPEC-OPS-001 measured and TABS-001's audit confirmed).

Expected after the run, as **before + delta** (the absolutes are
re-measured at M0; other SPECs land tests in the same programs
first):

- `test_foldercompare` (new): 9 slots -> `Totals: 11 passed, 0
  failed, 0 skipped`.
- `test_mainwindow` +4 slots -> `Totals: 55 passed, 0 failed, 0
  skipped` (from the measured 51; THUMB adds `thumbnails`, not
  mainwindow slots — but any SPEC merged before this run shifts the
  base, so the delta is the claim).
- `test_panewidget` +1 slot -> `Totals: 49 passed, 0 failed, 0
  skipped` (from 48).
- `test_compare` unchanged (14) — the file compare is not touched.
- Suite: `0 tests failed out of 18` (the new program joins `APP_TESTS`).

RED per slot: written against the new API, the build fails on the
missing members for the window/pane slots; for the engine slots the
files exist first (M1 opens with the namespace), and the first run
fails on the assertion the slot names. GREEN per §H.

## §J Milestones (RED -> GREEN)

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit: re-read every cited line of §H on the run's `main` (THUMB-001 landed); the Qt facts of §B confirmed — a written pair of mtimes 1000 ms apart reads identical, 2500 ms apart reads newer, across a zone-offset pair too (`msecsTo` vs `toMSecsSinceEpoch()`); the baselines of §I re-measured; one throwaway check that `std::filesystem::directory_iterator` lists a dot-file on macOS (research §10-1's premise) | §H line numbers and §I totals confirmed or corrected; the facts written into `progress.md` |
| M1 | The engine's pairing and size/date verdicts: `FolderCompare.{h,cpp}` with the walk, the pairing hash of §D, the rules of §B; no content, no stop | 4 foldercompare slots green |
| M2 | The byte loop (§C) and the stop flag through `compare` | 3 foldercompare slots green (7 total) |
| M3 | `summaryText`, `pathsToMark`, the window with its worker wiring (§E, §F) | 2 foldercompare slots green (9 total) |
| M4 | `PaneWidget::selectPaths` (§G), the action, the menu item, the connection; the full suite and the counts of §I; the scope and frozen-code checks of §K | 4 mainwindow slots + 1 panewidget slot green; `progress.md` §E |

M1-M2 are the engine and stand alone (a SYNC-001 could start there);
M3 is the window; M4 is the marks that make the tool useful.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| New program | `QT_QPA_PLATFORM=offscreen ./build/bin/test_foldercompare 2>&1 \| grep Totals` | `11 passed, 0 failed, 0 skipped` |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | before + 4, `0 failed` |
| panewidget | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | before + 1, `0 failed` |
| compare (untouched) | `QT_QPA_PLATFORM=offscreen ./build/bin/test_compare 2>&1 \| grep Totals` | `14 passed, 0 failed, 0 skipped` |
| Suite | `QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 18` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N |
| Frozen code | `git diff --stat -- src/ops src/viewer src/app/Settings.cpp src/panels/FileModel.cpp src/panels/FileProxyModel.cpp src/panels/FileView.cpp resources` | empty |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** THUMB-001 rewrites
  `restoreSelection` and `FileView` before this run starts, and its
  merge may renumber `PaneWidget.cpp` wholesale. M0 re-reads every
  citation; the seam of §G is written on THUMB's APIs, so the run
  cannot start before the merge (§0) — the dependency is in the
  frontmatter.
- **H-2 The date facts are documentation, not probes.** `msecsTo`
  across zone offsets, and FAT-style 2-second steps (a *written*
  test pair, not a FAT volume), are confirmed at M0 before §B's rules
  are trusted. If `msecsTo` surprises, the epoch-values comparison
  replaces it — one line, same tests.
- **H-3 A menu item that opens a dialog while a compare runs.** The
  window owns the worker; `MainWindow` only constructs it. A second
  open of the menu item makes a second window with its own worker —
  harmless (two reads), like two Compare files windows today.
  Accepted; no singleton machinery.
- **H-4 Marks stale by a hair.** Between the compare and the click, a
  folder can change; `selectPaths` passes over names that are no
  longer listed (§G), and the pane's own watcher refresh is the
  source of truth afterwards. The summary says what was compared,
  not what is — stated in the window's status line after marking
  ("N marked in the panes").
- **H-5 Big folders.** A hundred thousand entries make a hundred
  thousand rows; `QTableView` over a plain model handles that, and
  the walk reports per 64 entries so the bar moves. No virtualisation
  beyond Qt's own; a slower path is `SYNC-001`'s problem too, and
  better solved there.
- **H-6 The tests must not hang.** The 60 s CTest timeout
  (`CMakeLists.txt:142`) and a deterministic stop (the test sets the
  atomic from the first report, §I) keep every slot fast; no slot
  waits on a real long compare, and no window menu is ever `exec`ed
  offscreen.
- **H-7 `init()` of `test_mainwindow` clears the store** before every
  slot (`tests/mainwindow.cpp:245-249`); the new slots build their
  folders under the Fixture's temp root and write nothing to
  `Settings` — this SPEC adds no settings keys (spec §G), so nothing
  to clean.
- **H-8 Baselines drift.** Other SPECs add slots to `test_mainwindow`
  and `test_panewidget` before this run (§0); the deltas of §I
  (+4, +1, new 11) are the claim, not the absolutes. M0 re-measures.

## §M Residual risks (not fixed here)

- A pair with equal bytes but far-apart dates reads identical only
  when compare-by-content is on; off, it reads newer — the checkbox
  is the user's say-so, and the summary names the mode it used.
- The list's order is fixed (differences first, then name); a user
  who wants name-only order waits for a sort option nobody asked for.
- Folders only on one side are marked and copy whole; a folder that
  exists on both sides is skipped entirely even when its interior
  differs completely — visible in the summary as "on both sides",
  and the reason `SYNC-001` exists.

## §N Files to modify

- `[ADD] src/tools/FolderCompare.h`
- `[ADD] src/tools/FolderCompare.cpp`
- `[ADD] src/tools/FolderCompareWindow.h`
- `[ADD] src/tools/FolderCompareWindow.cpp`
- `[ADD] tests/foldercompare.cpp`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] src/panels/PaneWidget.h`
- `[MODIFY] src/panels/PaneWidget.cpp`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] tests/mainwindow.cpp`
- `[MODIFY] tests/panewidget.cpp`
- Not modified: `Settings.{h,cpp}`, `FileView.{h,cpp}`,
  `FileModel.{h,cpp}`, `FileProxyModel.{h,cpp}`, `Theme.cpp`,
  resources, `README.md` (sync phase), anything under `src/ops`.

## §O MX tag plan

Depth: lightweight (one engine, one window, one pane method).

- `// @MX:NOTE: [SPEC-DIRCMP-001]` above `compare()` — `// @MX:REASON:`
  runs on a worker thread; nothing here may touch a widget, and the
  stop flag is the only signal it listens to.
- `// @MX:WARN: [SPEC-DIRCMP-001]` above `sameBytes` —
  `// @MX:REASON:` reads in chunks and checks `stop` between them; a
  whole-file `readAll()` here would hang multi-gigabyte pairs and
  make Stop useless.
- `// @MX:NOTE: [SPEC-DIRCMP-001]` above the destructor's
  `waitForFinished()` — `// @MX:REASON:` the window must not die
  under a reporting worker; the queued reports drop themselves once
  the receiver is gone, but the worker needs the wait.
- `// @MX:ANCHOR: [SPEC-DIRCMP-001]` on `PaneWidget::selectPaths` —
  `// @MX:REASON:` the one seam by which code marks a pane; the
  compare window, and later SYNC-001, go through it rather than
  touching the selection model.

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false` —
late-branch, nothing is created at plan time. The SPEC documents and
the roadmap row are committed on `main` at the end of this phase; the
run pushes its commits straight to `main` (Route A), starting only
after `SPEC-THUMB-001` has merged (§0).

## §Q Tier fit

Twelve files, inside M's 5–15 band. The lines sit **at** M's line,
not under it: ~550–650 source lines (engine ~260, window ~330,
wiring ~60) and ~450–550 test lines — about 1000–1200 total against
the table's 300–1000 guidance, which reads on product code the way
TABS-001's plan read its own count. The requirements (8) and criteria
(8) are well under M's 16/16. Nothing in the brief can be cut
without losing a goal: the verdicts, the content compare, the marks,
the summary and the stop are the brief. Tier M stands; if the
auditor reads the table as counting tests, the honest answer is a
tier-up to L with no other change — no scope was shaped to fit.

## §R Exclusions ("What NOT to build")

Listed in `spec.md` §G. Not here even if easy: recursion into shared
folders; a sync or copy button; a byte compare of two chosen files;
sort keys and remembered options; a settings page; navigating the
panes from the list; a tool-bar button; a shortcut key
(`[NEEDS CLARIFICATION]`, §F — recommended: none).
Anti-patterns: any file read on the GUI thread; a whole-file
`readAll()` in the byte loop; marks applied without the user's ask; a
second name-equality rule beside the platform rule; a test that
`exec`s a menu or waits on a real long compare.
