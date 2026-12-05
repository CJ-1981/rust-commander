# SPEC-FLAT-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live
in `spec.md` §C. Draft of 2026-12-05; no criterion has been run yet.

All commands run from the repository root. The scope check for this
SPEC:

`git diff --name-only -- src tests CMakeLists.txt resources`

Tests run on the offscreen platform. Folders and files are made by the
tests (`makeFolder`/`writeFile`, `tests/helpers.h:22-31`); the walk is
waited on with liveness bounds (`QTRY_*`, a 15 s listing deadline),
never with a wall-clock figure. The pane fixtures are those of
`tests/panewidget.cpp:84-144` and `tests/mainwindow.cpp:95-153`; the
big-files ask is scripted through `ScriptedDialogs`
(`tests/helpers.h:90-132`) and no menu is ever `exec`ed. The run
starts only after SPEC-THUMB-001 has merged (plan §0), so the
path-based restore trio is available; where a criterion leans on it,
the folder-shape equivalent is stated anyway.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `theGoMenuAndTheContextMenuOfferFlatAndBigFiles`: a `MainWindow` whose active pane shows a folder; the same pane with an **empty** folder (a fresh empty directory); the Go menu's actions; the pane's context-menu action list (`fillContextMenu`) | the Go menu is opened (its actions read); the context menu is built (`fillContextMenu` into a `QMenu`); *Flat view* is triggered; then *Find big files* is triggered with a scripted size answer | the Go menu holds *Flat view* (`Ctrl+B`) and *Find big files* after *Type a path*; the context menu of the normal list **and of the empty list** holds both, enabled; triggering *Flat view* turns the pane flat (`showsFlat()` true, the list holds the tree's files); triggering *Find big files* while flat leaves exactly the big-files mode (`showsFlat()` false, `showsBigFiles()` true) | REQ-FLAT-001 |
| AC-002 | `theFlatListHoldsEveryFileUnderTheFolder`: a root with files at depths 0-3, an empty subfolder, and one subfolder itself; a `FlatModel` told `setPath(root)` and drained (`waitListed`-shaped liveness) | the rows are read; each row's `PathRole` and `IsDirRole` are read | every file under the root is listed exactly once — no folder rows, none missing, no duplicates — and each row's path is its file's absolute path with `IsDirRole` false; the empty subfolder contributes nothing | REQ-FLAT-002 |
| AC-003 | `theWalkSkipsWhatBundlesHold` (filesearch): a query with `skipBundles = true` over a root holding `<root>/Player.app/Contents/MacOS/player` (a file) and `<root>/top.txt`; `bundlesAreNotLookedInto` (flatmodel): the same tree, `FlatModel::setPath` | the search is run and drained; the flat list is drained | on macOS: neither the results nor the flat list contains the file inside the bundle, and both contain `top.txt`; the summary says the walk did not end at the cap or stopped early; on Windows (`Q_OS_WIN` branch) the same walk **does** list the bundle's file — asserted, not skipped — and the criterion notes the platform difference | REQ-FLAT-003 |
| AC-004 | `resultsArriveWhileTheWalkGoes`: a root whose walk cannot finish at once — many folders, each holding files; the model told `setPath(root)`; a spy on the model's rows-inserted signal | `rowCount()` and `isLoading()` are sampled while the walk runs (`QTRY` until `isLoading()` is false, bound 15 s) | at least one sample showed rows **and** `isLoading()` true (arrival while walking); the final count equals AC-002's for the same tree; the GUI thread stayed live throughout — a `QTest::qWait`-driven slot processed events during the walk (the test's own timer fired) | REQ-FLAT-004 |
| AC-005 | `escAndNavigationEndTheFlatList` and `aRefreshRewalksTheFlatList`: a pane fixture (folder `a` holding `b/c`, `one.txt`, `two.txt`, `b/three.md`) shown flat; then, in the second slot, the flat list drained | `Esc` is sent to the pane's list; then `navigateTo(home/a)` and Back are exercised in the first slot; in the second slot a new file is written into `b` and `Ctrl+R` (the pane's `refresh()`) is invoked; `waitListed`-shaped liveness | after `Esc`: the pane shows the folder's own rows again (`showsFlat()` false, the rows are `b`, `one.txt`, `two.txt`, three rows), the walk is over (`isLoading()` false), and the cursor is on a real row; after `navigateTo` elsewhere and Back: the pane is not flat; `Ctrl+R` while flat: the new file appears in the flat list, the files that vanished are gone, and the cursor and the marks come back to the same paths where those files are still listed | REQ-FLAT-005, REQ-FLAT-009 |
| AC-006 | `theInFolderColumnSaysWhereEachFileIs` (flatmodel): a root with `top.txt`, `b/mid.txt`, `b/c/deep.txt`; `aFiveColumnSourceMarksAndOutlinesWholeRows` (fileview): a local five-column stub model under a real `FileView`; `aFolderListNeverShowsTheLocationColumn` (fileview): a real `FileView` over a folder's `FileModel` through the proxy, the location flag off | the flat rows' column-4 `DisplayRole`, `ToolTipRole` and the header title are read; in the first view slot, `Space` is pressed on a row and the selection range and the painted outline rect are read; in the second view slot the view is resized wide and narrow and the column's hidden state and the chooser menu's entries are read | the header reads "In folder"; `top.txt`'s cell is empty, `mid.txt`'s reads `b`, `deep.txt`'s reads `b/c`; every tooltip's first line is the file's absolute folder; sorting by the column orders `b`, `b/c`, empty last-or-first consistently regardless of case; in the first view slot the mark spans **all five columns** (the selection range covers column 4), the outline rect spans the row's full painted width, and a four-column source shows the same behaviour with four — no row of the stub is left unmarked at its last column; in the second view slot the folder's list keeps the location column hidden through every resize and the chooser offers no In-folder entry, and with the flag on a wide pane shows it while a narrow pane sheds it before any folder column | REQ-FLAT-006 |
| AC-007 | `theFlatListSelectsMarksFiltersAndQuickSearches`: the pane flat over its tree; marks on two rows; the filter field; the quick search | clicks, Ctrl+click, a sweep, `Insert`, the arrows and `Home`/`End` are driven on the flat list; the filter field is set to a word; then cleared; a letter is typed for the quick search; the show-hidden action is toggled over a tree holding `.hidden.txt` | every gesture marks or walks exactly as the same gesture does in the folder's list (the pane's `selectedPaths()`/`cursorPath()` read the same files); the filter narrows the flat list to the matching rows and clearing shows all; the quick search lands on the file it lands on in folder mode; with hidden files off, `.hidden.txt` has no row, and toggling hidden adds and removes it **live, without a re-walk** (the walk is long over: `isLoading()` false throughout) | REQ-FLAT-007 |
| AC-008 | `theFlatResultsOpenCopyDragAndTakeTheMenu`: the pane flat; marks on `b/three.md` and `one.txt`; a second pane over another folder; the `RecordingView` drag seam | `Enter` on `one.txt` (the scripted `openRequested` path); copy-to-other-pane (the pane's `transferRequested` spy); a recorded drag of the marks (its `QMimeData`); the context menu built over a flat row | `Enter` opens `one.txt` with its application (the `openRequested`/`Shell::open` seam sees that exact path); the transfer spy receives both marked paths; the drag's urls are the marked files' and its source-format data is the pane's folder; the context menu holds the window's actions, and *Properties* (the scripted dialog path) receives the marked paths — each behaving as the same act does in folder mode | REQ-FLAT-008 |
| AC-009 | `trashingAFlatRowUpdatesTheListAndKeepsTheMarks`: the pane flat over its tree; `one.txt` under the cursor; `b/three.md` marked; the dialogs scripted to answer Yes | the pane's `deleteSelected(false)` (trash) is invoked; the runner's `finished` is awaited (the fixture's spy, `tests/panewidget.cpp:91`); the flat list is re-drained | the question names one item; `one.txt` is gone from disk and from the flat list; `b/three.md` is still marked and the cursor stands on a real row; a second trash of the same now-gone row's path (a stale hand-made selection) reports through the dialogs without touching the other rows, and the list ends truthful; a file whose subfolder is not the pane's folder (`b/three.md` itself) trashes the same way — the work went to its absolute path | REQ-FLAT-009 |
| AC-010 | `bigFilesListsTheBiggestFirst`: a root with files of 10 bytes, 2 KiB, 3 MiB, 200 MiB (sparse or pattern-filled as the platform allows) and folders; the pane in big-files mode with a scripted answer of `1M` | the pane's flat list is drained and read | every file of at least 1 MiB is listed and nothing smaller is; the rows stand biggest first (the sizes read through `SortRole` descend); the *In folder* column and the list behaviours of AC-007/AC-008 hold in the same mode | REQ-FLAT-010, REQ-FLAT-013 |
| AC-011 | `bigFilesAsksForTheSizeAndRemembersIt`: the pane on a folder; `ScriptedDialogs` with a canned answer; the settings redirected (`Settings::storeIn`, `init()`'s clean state) | *Find big files* is triggered with the answer `2M`; then again with `nonsense`; then a cancel; then a fresh `MainWindow` after the first accept, triggered once more | the ask offered `100 MB` the first time (nothing stored yet); `2M` entered the mode with `minSize` 2 MiB and the value landed in the store **at once**; `nonsense` was told about (`ScriptedDialogs.told` non-empty) and left the mode unchanged; a cancel entered nothing and stored nothing; the fresh window's ask offered `2 MB` | REQ-FLAT-011 |
| AC-012 | `aFreshPaneShowsAFolderAndThePanesDecideSeparately`: a `MainWindow`; then a second pane driven flat while the first stays alone | the window is built; both panes' rows, path bars and status lines are read; the right pane enters flat; both panes are read again | a fresh pane shows its folder's rows with **four** columns visible-wise as today — the location column absent — and a status line as today; with the right pane flat, the left pane's rows, status and actions are untouched, and the right pane's path bar and tabs still name its folder | REQ-FLAT-012, REQ-FLAT-015 |
| AC-013 | `theFlatListSortsByNameWhileItFills`: the pane entering flat over a tree whose walk yields folders out of name order (created deliberately out of order) | rows are sampled mid-walk and after the drain | at every sample and at the end the shown rows are in natural, case-blind name order (the proxy's standing sort, `FileProxyModel.cpp:16`), and no sample shows a row out of order | REQ-FLAT-013 |
| AC-014 | `theStatusLineTellsWhatTheFlatListIs`: the pane flat over a tree big enough to sample mid-walk; then drained; then the cap simulated by a `FlatModel` built with the cap reached (a query `maxResults` at the cap, or a stubbed summary — whichever M0 makes testable) | the pane's status text is read at the three moments | while walking the status names the flat list and its growing count and says the walk is going; when through it says the count of files and the root; when capped it says the list stopped at the limit of 20,000; the "N of M shown" filter clause, with the filter set, quotes the flat model's count, not the folder's | REQ-FLAT-014 |
| AC-015 | `theFolderFurnitureStaysWhileFlat`: the pane flat, its folder tree shown (`setShowsFolderTree(true)`), tabs named | the path bar's crumbs, the tabs' titles and tooltips, the tree's outlined folder, and a paste of a scripted clipboard item are each read | the crumbs and the tabs still name the pane's folder; the tree still outlines that folder; a paste of a cut file lands in **the folder shown** (the file appears at the root of the tree, not beside its source); the other pane's rows and status are untouched | REQ-FLAT-015 |

## §D.1 Edge Cases

- **AC-002a** (REQ-FLAT-002, the cap): a tree with more rows than the
  cap is not built (20,000 files is too slow for a test); the cap's
  machinery is pinned by AC-014's capped sample and by the engine's
  own `maxResults` behaviour, which `tests/filesearch.cpp` already
  exercises; the full-cap walk is verified by hand on a real tree and
  recorded in `progress.md` §E.3.
- **AC-003a** (REQ-FLAT-003, links): a symlinked folder inside the
  tree is not followed by the walk (the engine's standing rule);
  the flat list holds no file from it twice.
- **AC-005a** (REQ-FLAT-005, the walk left running): entering flat and
  immediately leaving (Esc while the walk runs) stops the walk —
  `isLoading()` returns true-then-false without new rows arriving
  after the leave, no row of the abandoned walk lands in the
  folder's list afterwards, and the folder's cursor and marks are not
  overwritten by the abandoned walk's end signal (the flat snapshot is
  guarded off once the pane is no longer flat — `plan.md` §D).
- **AC-006a** (REQ-FLAT-006, deep names): a file five folders deep
  shows `a/b/c/d/e`-shaped text, elided by the view's standing rules;
  the tooltip carries the absolute path.
- **AC-008a** (REQ-FLAT-008, rename from flat): renaming a flat row
  puts the new name in the list after the re-walk, the cursor on it
  (the `m_selectNext` path resolves in the flat list).
- **AC-009a** (REQ-FLAT-009, the other pane's operation): a copy
  started by the **other** pane (its `finished` arrives) also re-walks
  this pane's flat list — the hook is the runner's, not the pane's
  own operation.
- **AC-010a** (REQ-FLAT-010, the floor of zero): an answer of `0`
  (or `0 bytes`) lists every file, biggest first — the mode degenerates
  to a size-ordered flat view without error.
- **AC-012a** (REQ-FLAT-012, restore at start): a pane that was flat
  when it quit (not storable) comes back as a folder; the settings
  file holds no key for the modes — asserted on the redirected store.
- **AC-013a** (REQ-FLAT-013, the header): clicking the Name header
  after big-files flips the order ascending; clicking Size flips the
  direction — the proxy's sort, not a frozen one.

## §D.2 Severity

- AC-005, AC-009 (closing): Critical — a mode that will not end, or
  a delete that hits the wrong file or leaves the list lying, is lost
  work or a trap.
- AC-002, AC-004, AC-006, AC-007, AC-008, AC-010, AC-011: High — the
  feature's own promises (the right files, arrived alive, saying
  where, working like files).
- AC-001, AC-003, AC-012, AC-013, AC-014, AC-015: Medium — entries,
  platform differences, and the furniture that must not change.

## §D.3 Traceability

- REQ-FLAT-001: AC-001.
- REQ-FLAT-002: AC-002 (edge AC-002a).
- REQ-FLAT-003: AC-003 (edge AC-003a).
- REQ-FLAT-004: AC-004.
- REQ-FLAT-005: AC-005 (edge AC-005a).
- REQ-FLAT-006: AC-006 (edge AC-006a).
- REQ-FLAT-007: AC-007.
- REQ-FLAT-008: AC-008 (edge AC-008a).
- REQ-FLAT-009: AC-009, AC-005 (the by-path restore), (edge AC-009a).
- REQ-FLAT-010: AC-010 (edge AC-010a).
- REQ-FLAT-011: AC-011.
- REQ-FLAT-012: AC-012 (edge AC-012a).
- REQ-FLAT-013: AC-013, AC-010 (the biggest-first half)
  (edge AC-013a).
- REQ-FLAT-014: AC-014 (edge AC-002a's capped half).
- REQ-FLAT-015: AC-015.

Every REQ has at least one AC; every AC traces to a REQ.

## §D.4 Indirect Verification

- The feel of a 20,000-row flat list (arrival pace, repaint cost) is
  not a criterion: AC-004 pins the liveness, AC-002a's hand check on
  a real tree is recorded in `progress.md` §E.3, and the review
  looks at a big folder on macOS.
- `Ctrl+B` on macOS (Command+B): the offscreen test sends the key
  event; whether the system lets it through is checked by hand in the
  review (the THUMB-001 precedent for `Ctrl+1`).
- The bundle skip on a real `.app` (with its Info.plist and binary) is
  exercised by hand on macOS in the review; the test builds the
  folder shape only.
- That the walk is off the GUI thread is read from the design (its
  own pool; the `SearchWindow` pattern) and from AC-004's live-GUI
  sampling, not from a thread name.
- Paste-into-flat's target folder is read from the pane's
  `pasteTarget()` logic as much as from AC-015's scripted paste; the
  real drag-between-panes on macOS belongs to the review.
- Timing: no number is a criterion. The 15 s drain bound and the
  `QTRY` windows are liveness bounds; measured times are recorded in
  `progress.md`.

## §D.5 Quality Gate

- Build: `cmake --build build`, exit 0. No lint/format toolchain
  exists in this repository; the LSP gates of `quality.yaml` apply at
  the run phase (zero errors/type-errors/lint-errors against the
  plan-phase baseline).
- Tests: `test_flatmodel` new (expected `Totals: 8 passed, 0 failed,
  0 skipped`); `test_filesearch` 14, `test_fileview` 27,
  `test_panewidget` 77, `test_mainwindow` 60, `test_filemodel` 13
  unchanged — all offscreen, deltas per `plan.md` §I, absolutes
  re-measured at M0.
- Suite: `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure
  --timeout 120` — `0 tests failed out of 19`.
- Scope: the `git diff --name-only` above lists the files of
  `plan.md` §N and nothing else.
- `src/ops/**`, `src/viewer/**`, `PathBar.{h,cpp}` are not among the
  changed files.

## §D.6 Definition of Done

- Every AC above green, its edge cases either green or explicitly
  `QSKIP`ped with the recorded reason (the Windows bundle branch is
  an assertion, not a skip).
- The M0 findings (insertion order, the swap seam, the re-read of §0)
  recorded in `progress.md` §E.2 before the work that leans on them.
- The two remaining `[NEEDS CLARIFICATION]` markers of `plan.md`
  (refresh while flat, the default big-file size) resolved by
  the owner or taken as the recommended defaults, recorded in
  `progress.md`; the third marked topic of the first draft (the
  In-folder column's text) was decided at the revision — the
  requirement's own answer (relative path, absolute tooltip) stands,
  `plan.md` §F.
- The hand checks of §D.4 (a real `.app`, a real big tree, `Ctrl+B`
  on macOS) done in the review and recorded.
- `progress.md` §E.2/§E.3 carry the evidence; the sync phase updates
  `README.md` (the Go menu, the two features) and the project notes.
