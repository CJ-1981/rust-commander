# SPEC-PALETTE-001 — Compact (for the run phase)

Full text: `spec.md`, `plan.md`. Nothing is waited for (THUMB-001 is
merged); re-read every cited line on the run's `main` first (plan.md §0,
§L H-1); M0 probes the popup before any edit (plan.md §C).

## Requirements

- **REQ-PALETTE-001** — When the user presses the palette's shortcut or chooses its menu entry, the window shall show the palette over itself — a field holding the keyboard, and the list of commands under it — without moving the panes; the list is gathered afresh at every opening; on close (Esc or a run) the keyboard goes back to the file list of the active pane.
- **REQ-PALETTE-002** — While the palette is opened, the window shall fill it with every command it has, gathered by walking the menus themselves — menu bar and submenus at any depth, and the active pane's context menu — with no hand-kept list; separators and submenu titles are not listed; dedupe on (text, shortcuts): same text and same keys once, same text and different keys both; fill-on-show submenus (Volumes, Favorites, Workspaces) filled the menu's own way, enabled entries only, no "(nothing yet)".
- **REQ-PALETTE-003** — While text is typed, the list narrows to the commands whose text carries every word typed, each as a case-insensitive substring; no match: empty list; field emptied: the whole list back.
- **REQ-PALETTE-004** — Every row shows the command's first shortcut as the function-key row writes it (`shortcuts().first().toString()`); a command with no shortcut shows no key; same-text commands are told apart by their keys.
- **REQ-PALETTE-005** — The field keeps the typing keys; Up and Down move the choice (first row at the start); Return runs the chosen command and closes; Esc closes and runs nothing; Return with no row chosen runs nothing and stays open.
- **REQ-PALETTE-006** — Commands that cannot run now are shown greyed among the matches, and Return on one does nothing; only a command enabled at the moment of Return runs.
- **REQ-PALETTE-007** — A command run from the palette stands first among its ties at every later opening, newest first, the rest in menu order; the recently-run order lives in memory for the window's life, never on disk.
- **REQ-PALETTE-008** — While the palette is closed, no keystroke of the file list or of a text field reaches it; it holds no shortcut but its own opening one.

## Acceptance criteria

Eight, Given-When-Then in `acceptance.md` §D; plan.md §I maps each to
its slot and milestone.

| AC | Requirement | Test (mainwindow) |
|---|---|---|
| AC-001 | REQ-PALETTE-001 | `thePaletteOpensOverTheWindowWithItsKey` |
| AC-002 | REQ-PALETTE-002 | `thePaletteListsEveryCommandWithoutAHandList` |
| AC-003 | REQ-PALETTE-003 | `typingShowsTheCommandsThatCarryEveryWord` |
| AC-004 | REQ-PALETTE-004 | `theRowsShowTheShortcutAsTheKeyRowDoes` |
| AC-005 | REQ-PALETTE-005 | `upDownAndEscapeMoveAndClose`, `returnRunsTheChosenCommandAndClosesThePalette` |
| AC-006 | REQ-PALETTE-006 | `returnOnNothingAndOnADisabledRowDoesNothing` |
| AC-007 | REQ-PALETTE-007 | `commandsRunFromThePaletteComeFirstNextTime` |
| AC-008 | REQ-PALETTE-008 | `theClosedPaletteTakesNoKeystrokeAndFocusComesBack` |

Expected totals (the delta is the claim; absolutes re-measured at M0):
`test_mainwindow` +9 slots -> `Totals: 92 passed, 0 failed, 0 skipped`
(re-measured before on 2026-12-12, on `main` at `333f556`: 83; earlier
readings 51 and 58); `test_commandline` 9 and `test_panewidget` 81
unchanged by this SPEC; suite 25 programs, none added.

## Files to modify

- `[CREATE] src/app/CommandPalette.h`
- `[CREATE] src/app/CommandPalette.cpp`
- `[CREATE] resources/icons/command.svg`
- `[MODIFY] resources/resources.qrc`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] src/app/Theme.cpp`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] tests/mainwindow.cpp`

Not modified: `PaneWidget.{h,cpp}`, `FileView.{h,cpp}`,
`Settings.{h,cpp}`, `src/ops`, `src/tools`, `src/viewer`, `README.md`
(sync phase).

## Decisions taken on recommended defaults (owner may overrule)

- Matching: plain case-insensitive AND-of-substrings; no fuzzy
  (`plan.md` §D).
- Disabled commands shown greyed, never run; not hidden (`plan.md` §E).
- Recently-run order in memory, per session, cap 10; not stored
  (`plan.md` §F).
- Shortcut `Ctrl+Shift+P`; menu entry in the View menu after the text
  sizes; Lucide `command` icon (`plan.md` §G).
- The widget is a `Qt::Popup` frame; fallback a raised child frame if
  the M0 probe fails (`plan.md` §C).

## Exclusions

- Fuzzy matching, scoring, highlighting; anything matched but the
  command's text; alphabetical re-sorting.
- Persistence of the recent order; a settings page; command hiding or
  renaming (SETTINGS-001).
- Commands of tool windows, the viewer and editor; a per-pane palette;
  a recent-files list; arguments or a shell fallback (the command line
  exists); icons on rows.
