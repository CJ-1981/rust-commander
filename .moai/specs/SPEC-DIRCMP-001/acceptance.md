# SPEC-DIRCMP-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Eight criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by fourteen new tests — several tests per criterion where a
behaviour has more than one face. Every test is named in its
criterion's row and in the table of `spec.md` §C.

All commands run from the repository root (the branch of `plan.md`
§P, which carries `SPEC-THUMB-001`), on the offscreen platform:

`QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure --timeout 120`

Before-counts, measured on 2026-12-05 at `main` `46cf3fd` by running
the binaries of `build/bin` (built that day, matching the tree):

- `test_compare` `Totals: 14 passed, 0 failed`
- `test_mainwindow` `Totals: 51 passed, 0 failed`
- `test_panewidget` `Totals: 48 passed, 0 failed`
- the suite `100% tests passed, 0 tests failed out of 17` (23.4 s)

QtTest's `Totals` counts `initTestCase()` and `cleanupTestCase()`
beyond the slots. The run re-measures the before-counts before the
first edit (SPECs landing earlier shift the base) and every total
below is judged as **before + N new**:

- `test_foldercompare` **new**: 9 slots -> `Totals: 11 passed, 0 failed, 0 skipped`
- `test_mainwindow` **+4**: AC-001, AC-005, AC-007
- `test_panewidget` **+1**: AC-008
- `test_compare` **+0** (untouched: 14)
- suite **18** programs, `0 tests failed`

Scope checks for this SPEC:

`git diff --name-only -- src tests CMakeLists.txt resources`

The list equals `plan.md` §N. Nothing under `src/ops`, `src/viewer`,
`Settings`, `FileModel`, `FileProxyModel`, `FileView` or `resources/`
appears.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `tests/foldercompare.cpp` `theWindowComparesTheFoldersInItsTwoFields`: a temp left folder (a file, a folder, an extra file) and a right folder (two files, one shared by name). `tests/mainwindow.cpp` `compareFoldersOpensWithBothPaneFolders`: the Fixture's two panes, left on `/a`, right on `/b` | the window's Compare is pressed on the two fields; the menu item `a.compareFolders` is triggered | the rows tell the shared file identical and the rest by side; the status line counts them; the opened window shows the active pane's folder in the left field and the other pane's folder in the right field, is visible, and a second press of Compare re-runs without error | REQ-DIRCMP-001 |
| AC-002 | `pairsEntriesByNameAndKind`: left holds file `same.txt`, folder `sub` (with `inside.txt` within), file `left.txt`, and a link to `sub`; right holds file `same.txt`, folder `sub` (with a differing `inside.txt`), file `right.txt` | the engine `compare`s the two folders | `same.txt` pairs as a file, `sub` is reported exactly once with the folders-on-both-sides verdict, and `inside.txt` is nowhere in the result; `left.txt` and `right.txt` carry their one side; the link to a folder reads as that folder and pairs with the right side's `sub` | REQ-DIRCMP-002 |
| AC-003 | `entriesOnOneSideAreReportedSo`: entries present on one side only. `verdictsFollowSizeAndDate`: pairs with equal sizes and mtimes 1000 ms apart, equal sizes and mtimes 2500 ms apart, sizes differing by one byte. `theDateToleranceIsTwoSeconds`: pairs at exactly 2000 ms and at 2001 ms, and a pair whose mtimes carry different zone offsets but the same instant | the engine `compare`s with content off | one-side entries get `OnlyLeft`/`OnlyRight`; equal sizes at 1000 ms read `Identical`, at 2500 ms the later side `NewerLeft`/`NewerRight`, differing sizes `SizeDiffers`; 2000 ms reads `Identical`, 2001 ms reads newer, the same-instant pair reads `Identical` | REQ-DIRCMP-003 |
| AC-004 | `contentCompareMakesEqualBytesIdentical`: same-size pairs with equal bytes and mtimes 1 hour apart, and with equal bytes and equal dates. `contentCompareFindsDifferentBytesWithoutReadingOtherSizes`: a same-size pair differing at the third byte; a different-size pair; the same sets compared again with content off | the engine `compare`s, first with content on, then off | with content on: equal bytes read `Identical` whatever the dates; bytes differing at byte 3 read `ContentDiffers`; the different-size pair reads `SizeDiffers` and its files were not opened (a byte counter in the test's report stays at the pairs actually read). With content off: the hour-apart pair reads newer, and no file content is read at all | REQ-DIRCMP-004 |
| AC-005 | `tests/foldercompare.cpp` `aStoppedCompareKeepsWhatItFound`: a folder with enough entries that the walk reports more than once; the test's `Report` sets the shared atomic after the first report. `tests/mainwindow.cpp` `theWindowStaysUsableWhileComparing`: the window opened over the Fixture's folders, a compare started | the compare runs until the flag; the window's Stop is pressed and the fields, buttons and status are read while the compare runs | the engine returns soon with `stopped` set and every entry found by then on the list; the window stays responsive — the status shows progress, then the stopped state with the rows kept; closing the window mid-compare does not crash and the destructor's wait returns | REQ-DIRCMP-005 |
| AC-006 | `theSummaryCountsTheVerdicts`: a folder set whose compare yields every verdict at least once, and a second set whose folders match exactly | the engine `compare`s and the summary is read; the window shows the same result | the summary names each kind with its count ("2 only on the left, 1 only on the right, 1 newer on the left, …", the folders on both sides counted); the matching pair reads "the folders match"; the list orders the differences before the identical entries and by name within that, and each row shows the size and mtime of every side that has the entry | REQ-DIRCMP-006 |
| AC-007 | `tests/mainwindow.cpp` `applyingTheCompareMarksBothPanes`: the Fixture built with a fresh right folder that holds only `newer.txt` with a day-old mtime, while left `/a` holds `one.txt`, `two.txt`, `sub/` and `newer.txt` with mtime now; the window is opened over both and compared. `theMarkedFilesCopyToTheOtherPaneWithF5`: the same marks left in place, `dialogs.overwrite` set to answer Replace once | `Mark in panes` is triggered; then the left pane is activated and F5 (`a.copy`) fires; the transfer is waited for | left marks are exactly `one.txt`, `two.txt`, `sub`, `newer.txt` — everything not identical and not a folder on both sides — and right marks are exactly `newer.txt`; each pane's cursor rests on its first mark; after F5 the right folder holds the copied `one.txt`, `two.txt`, `sub` and a `newer.txt` with the new (Replace-answered) content, and the window is still open | REQ-DIRCMP-007 |
| AC-008 | `tests/panewidget.cpp` `selectPathsMarksTheNamedPathsAndSetsTheCursor`: the Fixture's pane showing `one.txt`, `two.txt`, `b/`, one row pre-marked | `selectPaths` is called with `two.txt`, `b`, a name the pane does not list, then with an empty list | after the first call the marks are exactly the two named entries, the cursor is on the first, and the unknown name left nothing behind; after the empty call nothing is marked and the pane is unchanged otherwise | REQ-DIRCMP-008 |

## §D.1 Edge Cases

- **AC-002** pins the not-descended rule with a *differing* file
  inside the shared folder — the case that would tempt a recursion.
- **AC-003** pins the tolerance at both edges (2000/2001 ms) and
  across zone offsets, the two ways a "same file" can read as
  different (`plan.md` §B, H-2).
- **AC-004** proves "not read" with a counter, not an absence: the
  report's byte total is zero for the pairs the rule skips.
- **AC-005**'s stop is set from the engine's own report callback, so
  the test is deterministic; the window half runs against the real
  worker and waits on `compareFinished`.
- **AC-007** uses a day-old mtime on the right, so the left side is
  unambiguously newer and F5's copy direction is the natural one.
- **AC-008** separates the unknown-name case from the empty case:
  one passes over, the other clears.

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-002, AC-003, AC-005, AC-007, AC-008 — the comparison's truth, the marks that make it useful, and the thread contract |
| Should | AC-004 (content compare), AC-006 (summary wording) |

A failure in a Must row blocks the run phase; a Should row may be
reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-DIRCMP-001 | 001 | foldercompare, mainwindow |
| REQ-DIRCMP-002 | 002 | foldercompare |
| REQ-DIRCMP-003 | 003 | foldercompare |
| REQ-DIRCMP-004 | 004 | foldercompare |
| REQ-DIRCMP-005 | 005 | foldercompare, mainwindow |
| REQ-DIRCMP-006 | 006 | foldercompare |
| REQ-DIRCMP-007 | 007 | mainwindow |
| REQ-DIRCMP-008 | 008 | panewidget |

Every requirement has at least one criterion and every criterion maps
to one requirement or more; no criterion is unbacked.

## §D.4 Indirect Verification

- **The action and its icon.** `a.compareFolders` carries the shipped
  `arrow-left-right.svg` through the existing `make(...)`; the icon
  load is the same code path as every other action, and the File-menu
  row is asserted by AC-001's mainwindow test reading the action's
  presence and text.
- **The byte loop's chunking.** Every engine test uses files far
  smaller than a chunk; the chunk path is exercised only by the stop
  test's larger set and, beyond that, by review. A multi-megabyte
  pair test would dominate the suite's runtime for no extra pin —
  the loop's shape (chunk, memcmp, stop check) is reviewed at M2.
- **The real-FAT 2-second step.** No test can produce a volume that
  stores mtimes in 2-second steps; the tolerance is pinned by written
  dates instead (AC-003), and a hand check on a USB stick — two copies
  of one file reading identical — is a person's, recorded in
  `progress.md` §E.3.
- **The queued reports after close.** The destructor's wait is
  asserted by AC-005's close-mid-compare clause not crashing; the
  dropped-report path is the `DuplicatesWindow`-proven mechanism
  (`research.md` §7), unchanged.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §N.
- `test_foldercompare` `Totals: 11 passed, 0 failed, 0 skipped`;
  `test_mainwindow` before + 4; `test_panewidget` before + 1;
  `test_compare` 14; suite 18/18.
- `test_foldercompare` and `test_mainwindow` run five times in a row
  without a failure (both have threaded parts).
- Every `@MX` tag of `plan.md` §O is present, and no tag names a line
  that no longer exists.
- `git status --porcelain` shows exactly the files of `plan.md` §N.

## §D.6 Definition of Done

- [ ] All Must criteria pass; every Should failure is reported in
      `progress.md` §E with its reason.
- [ ] Totals are before + N as in the head of this file, suite 18/18.
- [ ] M0's probe results (the date facts, the iterator's hidden
      entries, the re-measured baselines) are written in
      `progress.md`, whatever they were.
- [ ] The hand check on a real USB volume (2-second steps) is
      recorded, or its absence is said so.
- [ ] `README.md` rows (sync phase): Compare folders in the tools
      list, the marking behaviour, compare by content, Stop.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's "Compare files and folders" row
      gains "folder compare" in its Have column.
