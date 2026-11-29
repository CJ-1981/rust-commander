# SPEC-CLIP-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Draft of 2026-11-29; no criterion has been run yet.

All commands run from the repository root. The scope check for this SPEC:

`git diff --name-only -- src tests CMakeLists.txt resources`

All tests run on the offscreen platform, where the system clipboard is kept
inside the test process (`research.md` §6). "Clipboard empty" below means:
a fresh `FileClipboard` **and** `QGuiApplication::clipboard()->clear()`, done
by a small helper at the start of each test that touches the clipboard.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `tests/panewidget.cpp` `aCopiedItemIsPastedAsACopyAndCanBePastedAgain`: a pane on `a`, `one.txt` and `two.txt` marked, an empty clipboard | `copySelected()`, then the pane goes to `other` and `paste()` runs; then the pane goes to `a/b` and `paste()` runs a second time | after the first paste `other/one.txt` and `other/two.txt` exist and `a/one.txt` still does; after the second `a/b/one.txt` exists; `operations.count()` grew by 2; `told` is empty; the clipboard still holds the two paths and `isCut()` is false | REQ-CLIP-004, REQ-CLIP-012 |
| AC-002 | `aCutItemIsMovedAndTheCutIsOver`: a pane on `a`, `one.txt` and the folder `b` marked | `cutSelected()`; the icons of `one.txt`, `two.txt` and `b` are read; the pane goes to `other`, `paste()` runs; the pane goes back to `a` and the icon of `two.txt` is read again | while cut, the icons of `one.txt` and `b` have 30-50% of the alpha of `two.txt`'s; after the paste `other/one.txt` and `other/b/three.md` exist, `a/one.txt` and `a/b` do not; `operations.count()` grew by 1; the clipboard is empty; the icon of `two.txt` is back to 100% | REQ-CLIP-005, REQ-CLIP-012 |
| AC-003 | `pasteGoesToTheFolderUnderTheCursorWhenItIsTheOnlyOneSelected`: a pane on `a`; the system clipboard holds the URL of `other/note.txt`; the clipboard's own part is empty | `paste()` with only `b` selected; then with `b` and `one.txt` selected; then with only `one.txt` (a file) selected, the pane being back on `a` | first paste: `a/b/note.txt` exists, `a/note.txt` does not; second and third: `a/note.txt` exists; `pasteTarget()` equals `a/b`, `a`, `a` | REQ-CLIP-007 |
| AC-004 | `aFolderIsNotPastedIntoItself`: a pane on `a` with only `b` selected | the system clipboard is given the URL of `a` and `paste()` runs; then the URL of `a/b` (the target itself) | `told` grew by one entry each time that contains "itself"; `operations.count()` did not change; no `a/b/a` and no `a/b/b` exists | REQ-CLIP-010 |
| AC-005 | `whatIsAlreadyInTheFolderIsLeftOut`: a pane on `a` | the system clipboard is given the URLs of `a/one.txt` and `other/note.txt`, `paste()` runs; then, in a fresh fixture, the URLs of `a/one.txt` and `a/two.txt` | first: `a/note.txt` exists, `a/one.txt` is untouched, one operation ran, `told` grew by one entry with "1"; second: no operation ran, `told` grew by one entry containing "already" | REQ-CLIP-011 |
| AC-006 | `aSourceThatIsGoneIsSkippedAndReported`: a pane on `a` | the system clipboard is given the URLs of `other/note.txt` and `other/gone.txt` (which was never made), `paste()` runs; then, in a fresh fixture, only the URL of `other/gone.txt` | first: `a/note.txt` exists, one operation ran, `told` grew by one entry with "1"; second: no operation ran, `told` grew by one entry | REQ-CLIP-009 |
| AC-007 | `filesFromTheSystemClipboardArePastedWhenOurOwnIsEmpty`: a pane on `other` (empty), an empty clipboard | `canPaste()` is read; the system clipboard is given the URL of `a/one.txt`; `canPaste()` is read again; `paste()` runs | `canPaste()` is false, then true; `other/one.txt` exists and `a/one.txt` still does; the clipboard's own part is still empty | REQ-CLIP-008 |
| AC-008 | `escapeClearsACutButNotACopy`: a pane on `a`, `one.txt` selected | `cutSelected()`, then `Esc` is pressed on the file list; `copySelected()`, then `Esc` is pressed again | after the first `Esc` the clipboard is empty and the icon of `one.txt` is not dimmed; after the second `Esc` the clipboard still holds `a/one.txt` and `isCut()` is false | REQ-CLIP-006 |
| AC-009 | `test_mainwindow.cpp` `withNothingToWorkOnCopyCutAndPasteAreDisabled`: a window whose right pane shows an empty folder and is the active pane, with nothing marked | `refreshActions` has run after the listing (`QTRY` on `hasWork()` being false); the three actions are read | `actions().cut`, `actions().copyToClipboard` and `actions().paste` are all disabled; after a Copy in the left pane, `paste` is enabled and the other two follow the left pane's selection | REQ-CLIP-003, REQ-CLIP-008 |
| AC-010 | `theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane`: a window | the titles of `menuBar()->actions()` and the actions of the Edit menu are read; the texts, shortcuts and tool tips of `actions().copy` and `actions().copyToClipboard` are read | the titles are `&File`, `&Edit`, `&Go`, … in that order; the Edit menu holds exactly `cut`, `copyToClipboard`, `paste` (the same pointers); `copy` has the text "Copy" and the shortcut `F5`; `copyToClipboard` has the text "Copy" and the shortcut `Ctrl+C`; the tool tip of `copy` says "other pane", that of `copyToClipboard` says "clipboard" and contains "Ctrl+C" | REQ-CLIP-014, REQ-CLIP-015 |
| AC-011 | `theContextMenuOffersCutCopyAndPaste`: a window | a local `QMenu` is filled by the pane (`fillContextMenu`) and its actions are read | the menu's actions include `actions().cut`, `actions().copyToClipboard` and `actions().paste`, in that order | REQ-CLIP-014 |
| AC-012 | `thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs`: a window with an empty clipboard | `buttonFor(actions().paste)` is read in both panes; a Copy is made in the left pane; the button is read again; the buttons of the widget named `keyRow` are read | both panes have a Paste button, disabled before the Copy and enabled after it; the key row has eight buttons and none of their texts contains "Paste" | REQ-CLIP-014 |
| AC-013 | `ctrlCXAndVActOnTheActivePaneFromTheFileList`: a window on `a` (left) and `b` (right), an empty clipboard | `one.txt` is clicked in the left pane, nothing marked, `Ctrl+C` is pressed with the focus in the left file list; `note.txt` is clicked in the right pane and `Ctrl+V` is pressed; then, with the focus in the right file list, `Ctrl+X` is pressed; `one.txt` is clicked in the left pane and `Ctrl+V` is pressed | `b/one.txt` exists and `a/one.txt` still does; then `a/note.txt` exists and `b/note.txt` does not | REQ-CLIP-001 |
| AC-014 | `ctrlCXAndVEditTheTextOfAFieldAndPasteNoFiles`: a window, an empty clipboard, `b` holding only `note.txt` | in the filter, the command line, the path field and an editor opened on `a/one.txt`: a text is typed, `Ctrl+A`, `Ctrl+C`, `Ctrl+X`, `Ctrl+V` are pressed on the field | after `Ctrl+X` the field is empty; after `Ctrl+V` the field holds the text again; the focus is still in the field; the system clipboard has no URLs and the window's clipboard is empty; `b` still holds only `note.txt`; the listing of `a` is unchanged | REQ-CLIP-002 |
| AC-015 | `tests/clipboard.cpp` `aCopyIsPutOnTheSystemClipboardAndACutIsNot`: a `FileClipboard`, the system clipboard cleared | `copy({p})` runs; the system clipboard is cleared again; `cut({q})` runs; `copy({p})` runs a third time | after `copy` the system clipboard's URLs are `file://p`, `paths()` is `{p}`, `isCut()` is false, `changed` was emitted; after `cut` the system clipboard has no URLs, `paths()` is `{q}`, `isCut()` is true, `changed` was emitted | REQ-CLIP-004, REQ-CLIP-005 |
| AC-016 | `aCopyReplacedByAnotherProgramIsDroppedButACutStays`: a `FileClipboard` | `copy({p})`; the system clipboard is given other URLs (as another program would); `cut({q})`; the system clipboard is given other URLs again; `copy({p})`; then `dataChanged` is emitted by hand with the published data still on the clipboard | after the first replacement the clipboard is empty and `changed` was emitted; after the second `paths()` is still `{q}` and `isCut()` is true; after the signal by hand the clipboard still holds `{p}` | REQ-CLIP-013 |
| AC-017 | `pathsAreToldApartByWhatTheyAreNotByHowTheyAreSpelled`: a pane on `a`; the link `link` points at `a` (skipped on Windows, where a link needs a privilege) | the system clipboard is given the URLs of `link/one.txt` and `link/two.txt`, `paste()` runs; then the pane goes to `link` and the clipboard is given the URL of `a`, `paste()` runs | first: no operation ran, `told` has one entry containing "already"; second: no operation ran, `told` has two entries, the last containing "itself" | REQ-CLIP-016 |
| AC-018 | `noneOfCopyCutPasteAndF5HasAMenuRole`: a window | `menuRole()` of `actions().cut`, `actions().copyToClipboard`, `actions().paste` and `actions().copy` is read | all four are `QAction::NoRole` | REQ-CLIP-014, REQ-CLIP-015 |

## §D.1 Edge Cases

- **AC-002a** (REQ-CLIP-012) `aCutIsOverWhenItsPasteIsStopped`: given
  `one.txt` cut and a paste into `other` just queued, when the runner is
  stopped (`runner.cancel()`) and the operation ends, then the clipboard is
  empty (the cut is over whatever the outcome) and no second paste can
  move the same file again.
- **AC-006a** (REQ-CLIP-009) inside `aSourceThatIsGoneIsSkippedAndReported`:
  given a dangling symbolic link `a/dangling` next to `other/note.txt` on
  the system clipboard, when `paste()` runs, then nothing is reported as
  gone and the link is copied (it is a link at the destination too).
  `QSKIP` on Windows, where making a link needs a privilege.
- **AC-008a** (REQ-CLIP-006, REQ-CLIP-002) inside
  `escapeClearsACutButNotACopy`: given `one.txt` cut and the quick search
  open, when `Esc` is pressed, then the quick search closes and the cut
  stays; the second `Esc` clears it.

## §D.2 Severity

- AC-002, AC-004, AC-006, AC-013, AC-014: Critical (files are moved; a
  wrong target or a key that leaks out of a text field loses work).
- AC-001, AC-003, AC-005, AC-008, AC-009, AC-012, AC-016: High.
- AC-007, AC-010, AC-011, AC-015: Medium.

## §D.3 Traceability

- REQ-CLIP-001: AC-013.
- REQ-CLIP-002: AC-014 (edge AC-008a).
- REQ-CLIP-003: AC-009.
- REQ-CLIP-004: AC-001, AC-015.
- REQ-CLIP-005: AC-002, AC-015.
- REQ-CLIP-006: AC-008 (edge AC-008a).
- REQ-CLIP-007: AC-003.
- REQ-CLIP-008: AC-007, AC-009.
- REQ-CLIP-009: AC-006 (edge AC-006a).
- REQ-CLIP-010: AC-004.
- REQ-CLIP-011: AC-005.
- REQ-CLIP-012: AC-001, AC-002 (edge AC-002a).
- REQ-CLIP-013: AC-016.
- REQ-CLIP-014: AC-010, AC-011, AC-012, AC-018.
- REQ-CLIP-015: AC-010, AC-018.
- REQ-CLIP-016: AC-017.

## §D.4 Indirect Verification

- The native macOS menu bar (where Qt may merge "Copy" of `F5` into Edit
  by its text heuristic) is not visible offscreen; AC-010 checks the
  `QMenuBar` widget only. Manual look on macOS after the run.
- `Ctrl` as Command on macOS: AC-013 and AC-014 press portable sequences
  through `pressSequence()` (`tests/mainwindow.cpp:44-48`), as the existing
  tests do.
- The real Finder/Explorer round trip (paste into Finder, paste from
  Finder) is covered only as far as "local-file URLs on the system
  clipboard" (AC-007, AC-015); the manual check belongs to the review.

## §D.5 Quality Gate

- Build: exit 0. No lint/format toolchain exists in this repository.
- Test: `test_clipboard`, `test_panewidget` and `test_mainwindow` with
  their new totals; the full CTest suite green after `cmake --build build`
  (17 programs once `clipboard` is registered).
- Scope: `git diff --name-only -- src tests CMakeLists.txt resources`
  lists only the files of `plan.md` §J; `src/ops/FileOps.*`,
  `src/ops/OperationRunner.*` and `createKeyRow()` are not among the
  changed lines.

## §D.6 Definition of Done

- [ ] AC-001..AC-018 pass with recorded evidence in `progress.md` §E.2
  (AC-006a and AC-017 are skipped on Windows, where `test_panewidget` is
  expected to report 39 passed, 2 skipped).
- [ ] Expected totals hold on macOS: `test_panewidget` 41 passed,
  `test_mainwindow` 38 passed, `test_clipboard` 4 passed, all with
  0 failed, 0 skipped (the figures before this SPEC, read from the source
  and not run in the plan phase: 31 and 31).
- [ ] `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
  reports `100% tests passed, 0 tests failed out of 17`.
- [ ] Post-implementation review delivered (potential issues, suggested
  tests, limitations).
- [ ] The sync phase updates `README.md` (the keys table, the Edit menu,
  the test count) and `.moai/project/product.md`.
