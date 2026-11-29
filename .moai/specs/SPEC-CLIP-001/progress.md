# SPEC-CLIP-001 — Progress

## Plan-phase record

- **Tier:** M. **Route:** A (main-direct). **Mode:** tdd (RED -> GREEN ->
  REFACTOR, requirement by requirement).
- **Interview:** skipped. The owner's decisions D1-D4 were given as
  binding; no open question needed an interview (see §E.1).
- **Design:** skipped (no new screen; two Lucide icons, a menu, a button).
- **Worktree / branch:** none created. Plan runs in the main checkout per
  the worktree rule (plan phase must execute in the main checkout).
- **Phase 1 — SKIP.** No worktree, no branch. The run phase starts from
  `main` at HEAD `7f22461` with a clean source tree (`git status
  --porcelain` shows only an untracked routing file under `.moai/state/`).
- **Phase 4 mode selection — solo (`serial`).** One implementer: the
  pieces depend on each other (clipboard -> pane -> window). Recommended
  invocation: `/moai run SPEC-CLIP-001 --solo`.
- **Line numbers:** verified by reading each cited line at HEAD
  `7f22461`. Where the brief and the code disagreed, the code won:
  `research.md` §8 (Esc in `FileView` only acts while the quick search is
  open; the cut and paste icons do not exist in `resources/icons/`).
- **Probe:** the offscreen clipboard was probed with a throw-away Qt
  program outside the repository (deleted afterwards); `research.md` §6.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check (Bash): `SPEC-CLIP-001` -> `PASS` (directory
  `.moai/specs/SPEC-CLIP-001/`, unique).
- Requirements: 15 (REQ-CLIP-001..015); ceiling 16 for Tier M.
- Acceptance criteria: 16 (+3 edge cases: AC-002a, AC-006a, AC-008a);
  ceiling 16.
- `[NEEDS CLARIFICATION]` markers: none. One candidate is recorded as a
  hazard instead, because it cannot be settled offscreen: plan.md §H-4
  (Qt's macOS menu-role heuristic with two actions named "Copy").
- Audit: _<pending plan-auditor>_.

## §E.2 Run-phase Evidence

Run on 2026-11-29 in the main checkout (HEAD `ab70298`, one commit after the
plan's `7f22461`: a release commit that touched only `CMakeLists.txt:10` and
two `.moai/project` files; none of the lines the plan cites moved). Mode:
TDD, RED -> GREEN per milestone. Nothing was committed, branched or stashed.
Baseline before any change: `test_panewidget` 31 passed, `test_mainwindow`
31 passed, `cmake --build build` exit 0.

### M1 — `FileClipboard`

- **RED:** `tests/clipboard.cpp` (2 tests) + `CMakeLists.txt` entries, then
  `cmake --build build --target test_clipboard` -> exit 1: `CMake Error at
  CMakeLists.txt:21 (add_library): Cannot find source file:
  src/ops/Clipboard.cpp`.
- **GREEN:** `src/ops/Clipboard.{h,cpp}` written.
  `QT_QPA_PLATFORM=offscreen ./build/bin/test_clipboard` -> exit 0,
  `Totals: 4 passed, 0 failed, 0 skipped, 0 blacklisted, 2ms` (AC-015,
  AC-016).

### M2 — `FileView` / `FileModel` primitives (no test of their own)

`FileView::samePath` and `FileView::isAtOrInside` public static (the second
cleans both paths), `FileView::escapePressed` for a bare `Esc` after the
quick search, `FileModel::setCutPaths` with the icon painted at 40%.
`test_fileview` 18 passed, `test_filemodel` 13 passed, 0 failed (their
totals before the SPEC; unchanged).

### M3 — `PaneWidget`

- **RED:** the nine tests added to `tests/panewidget.cpp`, then
  `cmake --build build --target test_panewidget` -> exit 1, first error
  `tests/panewidget.cpp:931:12: error: no member named 'setFileClipboard' in
  'PaneWidget'` (then `copySelected`, `cutSelected`, `paste`,
  `pasteTarget`).
- **GREEN (first run):** `Totals: 39 passed, 1 failed` —
  `escapeClearsACutButNotACopy` at `panewidget.cpp(1209)`: `QVERIFY(search)`
  failed because the quick-search label is made only when the search first
  opens. The test was corrected (the letter is pressed first, then the label
  is looked up); no product code was involved.
- **GREEN:** `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` ->
  exit 0, `Totals: 40 passed, 0 failed, 0 skipped, 0 blacklisted, 4698ms`
  (AC-001..008, AC-002a, AC-006a, AC-008a). The alpha sums measured: the
  icon of a cut file and of a cut folder at 0.3-0.5 of a plain one; after
  the paste `two.txt` at 100% again.

### M4 — `MainWindow` (the two icons fetched first, as the plan allows)

Icons: `scissors.svg` and `clipboard-paste.svg` fetched with curl from
`raw.githubusercontent.com/lucide-icons/lucide/9cb3934c/icons/<name>.svg`
(HTTP success, exit 0 each); `cmp` against the downloads: identical
(unmodified).

- **RED:** the six tests added to `tests/mainwindow.cpp`, then
  `cmake --build build --target test_mainwindow` -> exit 1, first error
  `tests/mainwindow.cpp:1016:57: error: no member named 'cut' in
  'MainWindow::Actions'` (then `copyToClipboard`, `fileClipboard`, `paste`).
- **RED, assertions:** with only the declarations in place (`Actions`
  members, `fileClipboard()`, the clipboard handed to the panes; no action
  made), `test_mainwindow` -> exit 139, SIGSEGV in
  `withNothingToWorkOnCopyCutAndPasteAreDisabled` on the null
  `actions().cut->isEnabled()`. The run stops there, so AC-013 and AC-014
  could not be seen failing on an assertion of their own before the body
  was written (their bodies in `PaneWidget` were already there from M3).
- **GREEN (first run):** exit 2, `Totals: 35 passed, 2 failed` —
  `thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs`: 9 buttons instead
  of 8 (the command line's own button was counted; the lookup is now for
  the key row's direct children), and
  `ctrlCXAndVEditTheTextOfAFieldAndPasteNoFiles`: the listing is folders
  first (`sub`, `one.txt`, `two.txt`); the expected order was corrected.
  Both are test mistakes; no product code was involved.
- **GREEN:** `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` ->
  exit 0, `Totals: 37 passed, 0 failed, 0 skipped, 0 blacklisted, 2215ms`
  (AC-009..014).

### M5 — Verification (plan §G)

| Check | Command | Result |
|---|---|---|
| Build | `cmake --build build` | exit 0; the only warning is the pre-existing `'qWarn' is deprecated` in `tests/compare.cpp` and the pre-existing multi-character constant in `tests/mainwindow.cpp` (`QChar(' \| ')`, in HEAD) |
| Clipboard | `test_clipboard 2>&1 \| grep Totals` | `Totals: 4 passed, 0 failed, 0 skipped, 0 blacklisted` |
| Pane | `test_panewidget 2>&1 \| grep Totals` | `Totals: 40 passed, 0 failed, 0 skipped, 0 blacklisted` |
| Window | `test_mainwindow 2>&1 \| grep Totals` | `Totals: 37 passed, 0 failed, 0 skipped, 0 blacklisted` |
| Stability | the 5x run | `run 1..5 exit: 0` (twice: after M4 and after the last change) |
| Suite | `cmake --build build && RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | exit 0, `100% tests passed, 0 tests failed out of 17`, `Total Test time (real) = 23.08 sec` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | 12 modified: `CMakeLists.txt`, `resources/resources.qrc`, `src/app/MainWindow.{cpp,h}`, `src/panels/FileModel.{cpp,h}`, `src/panels/FileView.{cpp,h}`, `src/panels/PaneWidget.{cpp,h}`, `tests/mainwindow.cpp`, `tests/panewidget.cpp`; new (untracked, so not in `git diff`): `src/ops/Clipboard.{cpp,h}`, `tests/clipboard.cpp`, `resources/icons/scissors.svg`, `resources/icons/clipboard-paste.svg` — exactly the files of §J |
| Frozen code | `git diff -- src/ops/FileOps.* src/ops/OperationRunner.*` | empty |
| Key row | `git diff -- src/app/MainWindow.cpp \| grep -c -i keyrow` | 0 |

### Follow-up — path spelling and macOS menu roles (run phase)

Both come from the post-implementation review: the string rules of a paste
against `/private/var` for `/var` (as Finder spells it), and H-4.

- **Fix 1 (REQ-CLIP-016, AC-017) — RED:** new
  `test_panewidget` `pathsAreToldApartByWhatTheyAreNotByHowTheyAreSpelled`
  (a real link `home/link` to `home/a`, `QFile::link` as in AC-006a,
  `QSKIP` on Windows). Before the change:
  `FAIL! : TestPaneWidget::pathsAreToldApartByWhatTheyAreNotByHowTheyAreSpelled() Compared values are not the same`
  `Actual (f.dialogs.told.size()): 0` `Expected (1): 1`
  `Loc: [.../tests/panewidget.cpp(1134)]` — the paste through the link was
  queued as a copy of two files onto themselves.
- **Fix 1 — change:** `FileView::realPath(path)` (public static, beside
  `samePath` / `isAtOrInside`): `QFileInfo::canonicalFilePath()` where it
  resolves, else `QDir::cleanPath`. `PaneWidget::paste` compares real
  paths in both rules (`isAtOrInside` on real target and source;
  `samePath` on the real parent folder and the real target); the
  case-insensitive `samePath` of Windows is used as it is. The drag
  callers, `FileOps.*` and `OperationRunner.*` are untouched.
- **Fix 2 (AC-018) — RED:** new `test_mainwindow`
  `noneOfCopyCutPasteAndF5HasAMenuRole`. Before the change:
  `Actual (action->menuRole()): TextHeuristicRole` `Expected (QAction::NoRole): NoRole`
  `Loc: [.../tests/mainwindow.cpp(1038)]`.
- **Fix 2 — change:** `setMenuRole(QAction::NoRole)` on `a.cut`,
  `a.copyToClipboard`, `a.paste` and `a.copy` in `MainWindow::createActions`,
  with one `@MX:NOTE` saying why. H-4 is thereby resolved by code; the
  look at the native menu bar is still a person's (see §E.3).
- **GREEN:** `QT_QPA_PLATFORM=offscreen ./build/bin/test_clipboard` ->
  `Totals: 4 passed, 0 failed, 0 skipped, 0 blacklisted`;
  `test_panewidget` -> `Totals: 41 passed, 0 failed, 0 skipped, 0 blacklisted`
  (`aFolderIsNotPastedIntoItself` and `whatIsAlreadyInTheFolderIsLeftOut`
  still pass, AC-006a not skipped); `test_mainwindow` ->
  `Totals: 38 passed, 0 failed, 0 skipped, 0 blacklisted`; `test_fileview`
  -> `18 passed, 0 failed`; `test_filemodel` -> `13 passed, 0 failed`.
  Five runs of `test_mainwindow`: exit 0 each.
  `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
  -> `100% tests passed, 0 tests failed out of 17`.
- **Records:** `spec.md` §C REQ-CLIP-016, §F AC-017 and AC-018,
  HISTORY row; `acceptance.md` §D, §D.3. No existing requirement is
  reworded. The totals of §E.3 and the DoD of `acceptance.md` §D.6 name
  the figures before this follow-up (40 and 37); the figures now are 41
  and 38.

### Deviations from plan.md

1. `FileView::samePath` is public static as well as `isAtOrInside` (§E
   names only the second; §E.1-6 wants "i.e. `samePath`", which was in the
   anonymous namespace). The three drag callers behave as before; cleaning
   the paths in `isAtOrInside` makes a `folder` given with a trailing slash
   be recognised, where before it was not.
2. `FileClipboard` keeps the system clipboard's URLs from its last
   `dataChanged` (`knownSystemUrls()`); `hasSomethingToPaste()` reads that,
   `pasteSources()` reads the platform once per paste. §D reads the platform
   in `hasSomethingToPaste()` too, which runs on every selection change of
   both panes through `canPaste()` and is against §E of the SPEC ("not on
   every repaint").
3. `@MX:TODO` at `a.copy` (§K, optional) is not written: the open point
   is H-4, recorded here instead.
4. H-4 is not resolved: no `setMenuRole(QAction::NoRole)` is set anywhere,
   _superseded by the follow-up above, which sets it on the four actions_
   as the plan says to do only after a manual look on macOS.

## §E.3 Run-phase Audit-Ready Signal

- **AC:** AC-001..AC-016 pass, plus the edge cases AC-002a, AC-006a (run,
  not skipped, on macOS) and AC-008a; the Status column of `spec.md` §F is
  set to pass for each.
- **Totals (macOS, offscreen):** `test_clipboard` 4/0/0, `test_panewidget`
  41/0/0, `test_mainwindow` 38/0/0 (passed/failed/skipped).
- **Suite:** `100% tests passed, 0 tests failed out of 17`, exit 0.
- **Follow-up:** AC-017 and AC-018 pass as well; the totals above are those after the follow-up of §E.2.
- **Scope:** the files of §J only. `FileOps.*`, `OperationRunner.*`,
  `createKeyRow()` and `README.md` are untouched.
- **MX tags (§K):** `@MX:WARN` + `@MX:REASON` on
  `FileClipboard::systemClipboardChanged`, on `FileModel::setCutPaths` and
  on `PaneWidget::paste`; `@MX:NOTE` on `FileClipboard::publish()` and at
  the three actions in `MainWindow::createActions()`.
- **Not verified (needs a person):** the native macOS menu bar (H-4: "Cut",
  "Copy", "Paste" get the system menu roles from Qt's text heuristic, and
  the `F5` action is also called "Copy"; whether the context menu of a file
  list still shows the three on macOS); `dataChanged` on Cocoa and Windows
  (H-1); a real Finder / Explorer round trip; the dimmed icon on a HiDPI
  screen; Windows, where AC-006a is skipped.
- **Post-implementation review:** delivered in the report of the run
  (macOS menu roles; path spelling from Finder (`/private/var` against
  `/var`) in the string rules; tests worth adding later).

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- plan-audit iteration 1: _<pending>_
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): standard plan in plan.md §K
