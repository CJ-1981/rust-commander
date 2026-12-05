# SPEC-ARCH-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Twelve criteria (a Tier L ceiling of 25; this SPEC carries 12), verified
by twenty-three new tests — several tests per criterion where a
behaviour has more than one face. Every test is named in its criterion's
row and in the table of `spec.md` §C.

All commands run from the repository root (the branch of `plan.md`
§P, which carries `SPEC-OPS-002` and, per `plan.md` §0, the merges of
`SPEC-THUMB-001` and `SPEC-TABS-001`), on the offscreen platform:

`RC_TEST_TRASH=1 QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure --timeout 120`

Before-counts, measured on 2026-12-05 at `main` `f36c839` by running
the binaries of `build/bin` (built that day, 15:29, matching the
tree):

- `test_fileops` `Totals: 47 passed, 0 failed, 1 skipped`
- `test_operationrunner` `Totals: 23 passed, 0 failed, 1 skipped`
- `test_mainwindow` `Totals: 52 passed, 0 failed`
- `test_panewidget` `Totals: 48 passed, 0 failed`
- `test_operationswindow` `Totals: 10 passed, 0 failed, 1 skipped`
- the suite `100% tests passed, 0 tests failed out of 18` (41.8 s)

QtTest's `Totals` counts `initTestCase()` and `cleanupTestCase()`
beyond the slots. The run re-measures the before-counts before the
first edit (SPECs landing earlier shift the base) and every total
below is judged as **before + N new**:

- `test_archives` **new**: 16 slots → `Totals: 18 passed, 0 failed, 0 skipped`
  (on Windows `17 passed, 0 failed, 1 skipped` — AC-003's link face is
  a Unix face)
- `test_operationrunner` **+2**: AC-011 (→ 25/0/1)
- `test_mainwindow` **+5**: AC-001, AC-004, AC-005, AC-006, AC-012 (→ 57/0/0)
- `test_fileops` **+0** (untouched: 47/0/1); `test_panewidget` **+0**
  (48/0/0); `test_operationswindow` **+0** (10/0/1)
- suite **19** programs, `0 tests failed`

Scope checks for this SPEC:

`git diff --name-only -- src tests CMakeLists.txt resources`

The list equals `plan.md` §N's first-party files. Nothing under
`src/ops/FileOps.*`, `src/app/Dialogs.*`, `src/app/Settings.*`,
`src/tools`, `src/viewer`, `.github/`, `installer/` or `scripts/`
appears.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `theNamingRuleNamesTheArchiveAfterTheSelection`: a folder with `report.pdf`, `sub/`, `notes.txt`, and one with `report.zip` already there. `tests/mainwindow.cpp` `compressActionsActOnTheSelectionAndSelectTheArchive`: the Fixture's left pane on `/a`, `one.txt` marked | the engine `archiveNameFor` is asked for one file, one folder, several items, and a taken name; `Compress to .zip` is triggered on the marked row | the names come back `report.zip`, `sub.zip`, `<folder shown>.zip`, `report 2.zip`; after the job, `a/one.zip` exists beside `one.txt`, is a valid zip (a roundtrip read matches), no `*.rcpart` remains, and the pane's marks or cursor rest on the `one.zip` row | REQ-ARCH-001 |
| AC-002 | `compressTarWritesATarTheSameWay`: the same folder set, `Compress to .tar`'s engine path | the engine compresses to `.tar` | `sub.tar` exists under the naming rule; reading it back yields the same tree; the suffix rule names it `Kind::Tar` | REQ-ARCH-002 |
| AC-003 | `compressZipWritesARealZipBesideTheSelection`: files and a folder with contents, compressed to `.zip`; then the same with a link added (a Unix face — `#ifndef Q_OS_UNIX` `QSKIP`, as `tests/fileops.cpp:646-648` guards; on Windows `Totals: 17 passed, 0 failed, 1 skipped`). `compressProgressReportsBytesOfASelectionMeasuredFirst`: the same, with a recording progress | the engine compresses; the archive is read back by the listing pass, which records each entry's path and type | every selected item is in the archive at its root with its contents, the folder's interior under its own path; the link is stored as a link (a symlink entry, not a copy — the same entry an extract refuses, REQ-ARCH-007, which is why the read-back is the listing pass); nothing but the selection is in it; the first report carries done = 0 and the full measured total, later reports carry input bytes that sum to it | REQ-ARCH-003 |
| AC-004 | `extractHereAsksAboutWhatIsInTheWay`: an archive with `a.txt`, `sub/x.txt`; the target holds `a.txt` and `sub/`. `keepBothAndRenameWorkOnAnExtract`: the same with scripted Keep both and Rename answers. `tests/mainwindow.cpp` `extractHereUnpacksIntoThePaneShown`: the Fixture's pane holds `note.zip` built in setup | the engine extracts with `freshFolder = false`, scripted answers Replace, then Skip, then a folder-merge answer; then the window action is triggered | Replace rewrites `a.txt` and asks once for the folder merge; Skip leaves `a.txt` as it was; the targets the dialogs were asked about are recorded in order; the triggered action unpacks into the pane's own folder, its rows appearing after the refresh | REQ-ARCH-004 |
| AC-005 | `extractToItsOwnFolderCompletesUnderATempName`: an archive `report.zip` beside a target that holds no `report/`; then one that does. `tests/mainwindow.cpp` `extractEachSelectedArchiveIntoItsOwnFolder`: two archives marked in a pane | the engine extracts with `freshFolder = true`; then the action is triggered on the two marks | the folder `report/` (then `report 2/`) appears with the contents, no `*.rcpart` remains, and no question was asked inside; two jobs produce two folders named after their archives | REQ-ARCH-005 |
| AC-006 | `tests/mainwindow.cpp` `extractToTheOtherPaneUnpacksThere`: the left pane holds an archive, the right pane's folder is empty | `Extract to the other pane` is triggered from the left pane | the archive's contents land in the right pane's folder, nothing appears beside the archive in the left folder | REQ-ARCH-006 |
| AC-007 | `pathsThatEscapeTheDestinationAreRefused`: committed ustar byte arrays whose entries carry `../evil.txt` and `/abs/evil.txt`. `aSymlinkEntryRefusesTheExtract`: one whose entry is a symlink | the engine extracts each array with `freshFolder = false` into an empty target | each job fails with an error naming the offending entry (`../evil.txt`, `/abs/evil.txt`, the symlink's path); the target is empty afterwards — nothing was written | REQ-ARCH-007 |
| AC-008 | `aNearlyFullDiskRefusesBeforeWriting`: the engine's injected `freeBytesOf` returns less than the listed total plus the margin; then returns enough before the first entry and too little after the second | the engine extracts a multi-entry archive with `freshFolder = true` | the first run refuses before anything is written; the second fails mid-job with a non-empty error and the temp folder is gone — nothing stands at the real name | REQ-ARCH-008 |
| AC-009 | `anArchiveThatUnpacksTooFarIsRefused`: a zip of about 1 KiB holding ~1 MiB of zeros (a ratio past 200), a fixture past the entry-count rule as a `Limits` argument, and the 10 GB bound as a `Limits` argument | the engine extracts the ratio fixture; the limits are asked of the summed listing | the ratio archive is refused before anything is written with an error that says the limits; the count and byte bounds refuse their inputs | REQ-ARCH-009 |
| AC-010 | `extractToItsOwnFolderAsksNothingInside`: an archive extracted with `freshFolder = true` onto a ScriptedDialogs that would fail any question | the engine extracts | the dialogs record zero questions; the extract completes | REQ-ARCH-010 |
| AC-011 | `aCompressJobRunsThroughTheQueueAndCanBeStopped`: the runner given a copy and then a compress of a large file, the compress stopped from `cancel()`. `anExtractJobStopsAndLeavesNothingBehind`: an extract of a multi-entry archive into its own folder, stopped mid-way. `aStoppedCompressLeavesNoArchive`: the engine path with a stopping progress. `aStoppedExtractHereKeepsWhatIsDone`: the engine path, extract-here, stopped after the first entries | the jobs are queued and started; the stop is set from the progress side; the ends are waited for | both jobs run through the queue with bytes on their reports; the stopped compress leaves no `.zip` and no `.rcpart`; the stopped fresh-folder extract leaves no folder and no temp; the stopped extract-here leaves the entries finished so far and no partial file | REQ-ARCH-011 |
| AC-012 | `theSuffixRuleRecognisesTheListedSuffixes`: `a.zip`, `a.tar`, `a.tar.gz`, `a.tgz`, `A.ZIP`, `a.tar.bz2`, `a.rcpart`, `a`. `gzipArchivesAreRecognisedAndExtracted`: a `.tar.gz` written in the test through libarchive's gzip filter. `tests/mainwindow.cpp` `theExtractActionsFollowTheSuffixOfTheRow`: a pane holding a `.zip` and `one.txt` | `kindOf`/`isArchive` are asked for each name; the `.tar.gz` is extracted; the cursor is moved onto each row in turn | the first five name `Kind::Zip` or `Kind::Tar` and `isArchive` true, the last three `Kind::None`/false; the `.tar.gz` extracts completely; the extract actions are enabled only while the cursor row (or the single mark) is a recognised archive, and `Extract to its own folder` also with several archives marked | REQ-ARCH-012 |

## §D.1 Edge Cases

- **AC-001** pins the taken-name case (silent numbering) separately
  from the three naming shapes — the numbering is `FileOps::
  nextFreeName`'s, so a `.tar` beside a `.zip` of the same base is a
  different name, not a clash.
- **AC-004** separates the three per-entry answers and the folder
  question, and records the *targets asked*, not only the outcomes —
  the order of questions is part of the rule.
- **AC-007's fixtures are committed byte arrays**, so the hostile
  cases are exact and tool-free; the symlink array pins the entry-type
  refusal, which no roundtrip fixture can produce honestly on all
  platforms.
- **AC-008** drives both faces of the space rule through the injected
  free-space source: the pre-write refusal and the mid-job failure
  with rollback — without a disk that is actually nearly full.
- **AC-009** uses a compressible fixture for the ratio (a real past-
  200× archive, about 1 KiB) and `Limits` arguments for the count and
  byte bounds — the 10 GB and million-entry cases are refused by the
  same comparison the end-to-end test exercises.
- **AC-011** separates the three stop behaviours: compress (no
  archive), fresh-folder extract (nothing at the real name), and
  extract-here (what is done stays — the house's stopped-copy rule).

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-004, AC-005, AC-007, AC-008, AC-009, AC-011 — the extract modes, the clash question, the safety rules, and the runner contract |
| Should | AC-001, AC-002, AC-003, AC-006, AC-010, AC-012 |

A failure in a Must row blocks the run phase; a Should row may be
reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-ARCH-001 | 001 | archives, mainwindow |
| REQ-ARCH-002 | 002 | archives |
| REQ-ARCH-003 | 003 | archives |
| REQ-ARCH-004 | 004 | archives, mainwindow |
| REQ-ARCH-005 | 005 | archives, mainwindow |
| REQ-ARCH-006 | 006 | mainwindow |
| REQ-ARCH-007 | 007 | archives |
| REQ-ARCH-008 | 008 | archives |
| REQ-ARCH-009 | 009 | archives |
| REQ-ARCH-010 | 010 | archives |
| REQ-ARCH-011 | 011 | operationrunner, archives |
| REQ-ARCH-012 | 012 | archives, mainwindow |

Every requirement has at least one criterion and every criterion maps
to one requirement or more; no criterion is unbacked.

## §D.4 Indirect Verification

- **Double-click unchanged.** AC-012's suffix rule is tested at the
  engine; that Enter still opens the archive with its application is
  `PaneWidget::openCursor` being untouched — pinned by the scope check
  (`PaneWidget.cpp` gains only the two methods of `plan.md` §G) and by
  `tests/panewidget` running unchanged (48/0/0).
- **No CI change.** The vendored libraries are compiled from the
  checkout; that neither deployer nor installer changes is pinned by
  the frozen-code check of `plan.md` §K covering `.github`,
  `installer/` and `scripts/`, and by the four packages building
  exactly as before (the packaging steps are unchanged code).
- **The rollback's completeness.** AC-008's mid-job case proves the
  fresh-folder rollback and the recorded write set of extract-here;
  the crash window (a `.rcpart` left by a killed process) is handled
  by the next job's pre-clean and is a person's check
  (`progress.md` §E.3).
- **Legacy encodings.** No test can produce a CP437-named zip
  honestly; libarchive's handling of unflagged names is a
  documentation fact and a residual risk (`plan.md` §M), not a test.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §N.
- `test_archives` `Totals: 18 passed, 0 failed, 0 skipped`;
  `test_operationrunner` before + 2; `test_mainwindow` before + 5;
  `test_fileops`, `test_panewidget`, `test_operationswindow`
  unchanged; suite 19/19.
- `test_archives`, `test_operationrunner` and `test_mainwindow` run
  five times in a row without a failure (threaded parts: every job).
- Every `@MX` tag of `plan.md` §O is present, and no tag names a line
  that no longer exists.
- `git status --porcelain` shows exactly the files of `plan.md` §N.
- The vendored trees' pinned versions and the M0 probe facts (option
  names, CRT, roundtrip) are recorded in `progress.md`.

## §D.6 Definition of Done

- [ ] All Must criteria pass; every Should failure is reported in
      `progress.md` §E with its reason.
- [ ] Totals are before + N as in the head of this file, suite 19/19.
- [ ] M0's probe results (the vendored build facts, the roundtrip, the
      re-measured baselines) are written in `progress.md`, whatever
      they were.
- [ ] The real-window hand check — a compress and an extract seen in
      the operations window on macOS and Windows, a clash question
      answered once in real life — is a person's, recorded in
      `progress.md` §E.3 or said to be missing.
- [ ] `README.md` rows (sync phase): compress and extract in the
      operations list, the recognised suffixes, the safety rules.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's "Archives" row gains
      "Compress and extract" in its Have column.
