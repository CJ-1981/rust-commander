# SPEC-PATH-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written 2026-11-29; all seven criteria were run and passed on 2026-12-05
(`progress.md` §E.2).

All commands run from the repository root. This SPEC shares its files
with SPEC-CLIP-001, whose work is uncommitted, so a scope check by file
names cannot tell the two apart. Scope check for this SPEC: the hunks of
`plan.md` §E, read in `git diff -- src tests`.

All tests run on the offscreen platform, where the system clipboard is
kept inside the test process (SPEC-CLIP-001 `research.md` §6). Every test
below clears the system clipboard first and last
(`clearSystemClipboard()` in `tests/mainwindow.cpp:56`,
`clearClipboard()` in `tests/panewidget.cpp:147`).

A window starts with its left pane active. Where a criterion needs the
right pane active, the test clicks the empty part of its file list at
`(5, 5)`, as `withNothingToWorkOnCopyCutAndPasteAreDisabled` does, and
checks `activePane()`.

Written for the recommended shape of `plan.md` §B (flat in the Edit menu,
a submenu in the context menu). Should the owner choose the three flat in
the context menu too, AC-006 changes as its last paragraph says; no other
criterion mentions the shape.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `tests/panewidget.cpp` `copyPathsPutsThePathsOfTheMarkedRowsOnTheClipboard`: a pane on `a`, the system clipboard cleared, `two.txt` marked first and `one.txt` after it | `copyPaths()` runs; the system clipboard's text is read; then only the folder `b` is marked and `copyPaths()` runs again | the text is `<a>/one.txt\n<a>/two.txt` (the order of the rows, not of the marking), with no trailing `\n` and no `\r`; the system clipboard has no URLs; the second text is exactly `<a>/b`, the folder's own path | REQ-PATH-001 |
| AC-002 | `theRowUnderTheCursorStandsInForTheMarks`: a pane on `a`, `two.txt` under the cursor, nothing marked | `copyPaths()` runs; then `copyNames()` runs | the text is `<a>/two.txt`, then `two.txt` | REQ-PATH-001, REQ-PATH-002 |
| AC-003 | `copyNamesPutsOnlyTheNamesOnTheClipboard`: a pane on `a`, `one.txt` and the folder `b` marked; in a second step a file named `my file.txt` is made and marked alone (the pane is refreshed and has settled) | `copyNames()` runs, twice | the text is `b\none.txt` (the folder `b` is listed first); then `my file.txt`, with no quotes around it | REQ-PATH-002 |
| AC-004 | `tests/mainwindow.cpp` `copyPathPutsTheFolderShownInTheActivePaneOnTheClipboard`: a window whose right pane shows an empty folder, made the active pane by a click | `actions().copyPath` is triggered; `one.txt` is then clicked in the left pane and `actions().copyPath` is triggered again | the text is the path of the empty folder, then `a` (no trailing separator) | REQ-PATH-003 |
| AC-005 | `withNothingToWorkOnTheTextCopiesAreDisabledButCopyPathIsNot`: the window of AC-004, the right pane active, nothing marked (`QTRY` on `hasWork()` being false) | the three actions are read; `one.txt` is clicked in the left pane and they are read again; then the right pane is made active again and `copyPathAndName` is triggered by hand | `copyPathAndName` and `copyName` are disabled and `copyPath` is enabled; after the click all three are enabled; with nothing to work on in the active pane, the trigger leaves the clipboard's text empty | REQ-PATH-004 |
| AC-006 | `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons`: a window | the actions of the Edit menu are read; a local `QMenu` is filled by a pane (`fillContextMenu`) and its actions are read; `shortcut()`, `icon()`, `toolTip()`, `menuRole()` and `buttonFor()` of the three are read; the buttons of the widget named `keyRow` are read | the Edit menu holds `cut`, `copyToClipboard`, `paste`, a separator, then `copyPathAndName`, `copyName`, `copyPath`, in that order and nothing after them; the context menu holds, right after `paste`, the action of a menu titled "Copy to clipboard" whose actions are the three in that order; each of the three has an empty shortcut, a null icon, a tool tip equal to its text, the menu role `NoRole` and no button in either pane; the key row has eight buttons; the texts are "Copy path and name", "Copy name", "Copy path" | REQ-PATH-006 |
| AC-007 | `aCopyOnTheFileClipboardIsDroppedByTheTextAndACutStays`: a window, an empty clipboard, `one.txt` clicked in the left pane | `copyToClipboard` is triggered, then `copyPathAndName`; `fileClipboard()->paths()`, `paste->isEnabled()`, the system clipboard's URLs and text are read (`QTRY`); then `cut` is triggered and `copyName` is triggered, the same are read; the right pane is made the active pane and `paste` is triggered | after the copy: `paths()` is empty, `paste` is disabled, the system clipboard has no URLs and its text is `<a>/one.txt`; after the cut: `paths()` is `{<a>/one.txt}`, `isCut()` is true, `paste` is enabled, the text is `one.txt`; the paste moves `one.txt` into `b` and `a` no longer has it | REQ-PATH-005 |

If the owner chooses the three flat in the context menu (`plan.md` §B),
the context-menu half of AC-006 reads instead: the context menu holds
`copyPathAndName`, `copyName`, `copyPath` right after `paste`. The Edit
menu half does not change.

## §D.1 Edge Cases

- **AC-001a** (REQ-PATH-001) inside AC-001: given `one.txt` and
  `two.txt` marked in the order `two`, `one`, when `copyPaths()` runs,
  then the order in the text is that of the rows (the first row of AC-001
  is this case).
- **AC-005a** (REQ-PATH-004) inside AC-005: given the active pane with
  nothing to work on, when `copyPathAndName` is triggered by hand, then
  nothing is written (the text stays empty) and no path of the left
  pane's rows is taken.
- **AC-007a** (REQ-PATH-005) inside AC-007: given a cut on the clipboard
  and "Copy name" after it, when Paste runs in the other pane, then the
  cut is moved: the text did not end the cut.

## §D.2 Severity

- AC-005, AC-007: High (a wrong enabled state or a cut that is lost
  costs the user work).
- AC-001, AC-002, AC-003, AC-004, AC-006: Medium.

## §D.3 Traceability

- REQ-PATH-001: AC-001 (edge AC-001a), AC-002.
- REQ-PATH-002: AC-002, AC-003.
- REQ-PATH-003: AC-004.
- REQ-PATH-004: AC-005 (edge AC-005a).
- REQ-PATH-005: AC-007 (edge AC-007a).
- REQ-PATH-006: AC-006.

## §D.4 Indirect Verification

- The second half of REQ-PATH-004 (the stale listing: the pane has gone
  to another folder and its rows are not there yet) has no test of its
  own. `selectedPaths()` and `cursorPath()` are empty then
  (`src/panels/PaneWidget.cpp:407-420`), which is what `hasWork()` is
  built on and what disables the two actions, and the pane functions
  return without writing in that state by construction. No listing can
  be held back deterministically offscreen. Accepted as indirect.
- The native macOS menu bar (menu roles, hazard H-2 of `plan.md`): a
  manual look after the run.
- A paste into a real program (Terminal, an editor): a manual look after
  the run.
- Windows (path spelling, line ends): no machine in the run; the tests
  are written to pass there with the paths the model gives.

## §D.5 Quality Gate

- Build: exit 0. No lint/format toolchain exists in this repository.
- Test: `test_panewidget` and `test_mainwindow` with their new totals;
  the full CTest suite green after `cmake --build build` (17 programs,
  no new one).
- Scope: the hunks of `plan.md` §E and nothing else; `src/ops/*` and
  `tests/clipboard.cpp` unchanged since the run began (`shasum` check,
  `plan.md` §F M3-5).

## §D.6 Definition of Done

- [ ] AC-001..AC-007 pass with recorded evidence in `progress.md` §E.2.
- [ ] Expected totals hold on macOS: `test_panewidget` 44 passed,
  `test_mainwindow` 42 passed, both with 0 failed, 0 skipped (the figures
  before this SPEC, run in the plan phase at 20:06: 41 and 38). The
  figures are read again when the run starts (the tree was still being
  changed by another session during the plan phase).
- [ ] `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
  reports `100% tests passed, 0 tests failed out of 17`.
- [ ] Post-implementation review delivered (potential issues, suggested
  tests, limitations).
- [ ] The sync phase updates `README.md` (the Edit menu, the context
  menu) and `.moai/project/product.md`.
