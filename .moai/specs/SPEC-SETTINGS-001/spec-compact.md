# SPEC-SETTINGS-001 — Compact (for the run phase)

Full text: `spec.md`, `plan.md`. Runs only after SPEC-PALETTE-001 has
merged (which itself waits for SPEC-THUMB-001); re-read every cited
line on the run's `main` first, PALETTE's merged `gatherCommands` API
included (plan.md §0, §N H-1); M0 probes the dialog offscreen and
confirms the terminal table before any edit (plan.md §C, §L M0).

## Requirements

- **REQ-SETTINGS-001** — Settings… in the File menu (the application
  menu on macOS by its role) or `Ctrl+,` opens the dialog over the
  window — search field plus pages — without moving the panes or
  changing anything; the window keeps working; a second request raises
  the one dialog; on close the keyboard goes back where it was.
- **REQ-SETTINGS-002** — While text is typed, the rows of every page
  narrow to those whose name or search words carry every word
  (case-insensitive substrings); a match on another page opens that
  page; nothing matching says so; an empty field restores all.
- **REQ-SETTINGS-003** — The dialog holds today's spread settings —
  theme mode and scheme, text size, hidden files, folder sizes, folder
  tree, the updater's startup check — each row showing the current
  value and applying changes at once through the same code the menu
  command runs; hidden files and folder sizes act on the active pane,
  as every View-menu switch does.
- **REQ-SETTINGS-004** — The terminal page offers Terminal plus the
  known-list terminals found on disk (macOS), Windows Terminal when
  installed plus Command Prompt (Windows); the choice is remembered;
  `Shell` starts it, falling back to the platform default when the
  chosen one is gone.
- **REQ-SETTINGS-005** — The shortcut page lists every command a menu
  reaches that carries a shortcut — the palette's gather, no hand
  list — each row with the stripped name and the keys as the
  function-key row spells them, in menu order; keyless commands are
  not listed, and neither is a keyed command that is in no menu.
- **REQ-SETTINGS-006** — Picking a command and pressing a combination
  gives it to the command's action; the change stands at once in the
  menus, tool tips and key row; the command runs from the new key, not
  the old; nothing else about it changes. The capture replaces the
  whole key list.
- **REQ-SETTINGS-007** — A combination another command of the window
  carries, in a menu or not, is refused, named, and both commands stay
  as they were; every shortcut and every key of a multi-key command
  counts, whatever the shortcut contexts.
- **REQ-SETTINGS-008** — Fixed keys are refused as new keys: Tab and
  Shift+Tab, the file list's own keys, modifier-less letters and
  digits, the system keys (`Ctrl+H`, `Ctrl+Tab`, `Ctrl+Shift+Tab`,
  `Ctrl+Space` on macOS; `Alt+F4` and `F10` on Windows); Cut/Copy/Paste keep their file-list-only context
  whatever key they carry.
- **REQ-SETTINGS-009** — Reset one gives a command back every born key
  of this platform, kept aside before any remembered key is applied; Reset all does it for all and empties the
  overrides.
- **REQ-SETTINGS-010** — Changed keys are remembered between starts,
  stored per command id and applied when the window is built, after
  each command's own keys were kept aside as its defaults; a store
  without overrides, or with an id the window no longer knows, leaves
  every command exactly as born.

## Acceptance criteria

Ten, Given-When-Then in `acceptance.md` §D; plan.md §K maps each to
its slot and milestone.

| AC | Requirement | Test |
|---|---|---|
| AC-001 | REQ-SETTINGS-001 | mainwindow · `settingsOpenFromMenuAndKeyAndLeaveThePanesAlone` |
| AC-002 | REQ-SETTINGS-002 | mainwindow · `typingFindsARowOnAnotherPageAndSaysWhenNothingMatches` |
| AC-003 | REQ-SETTINGS-003 | mainwindow · `aDialogRowDoesWhatTheMenuCommandDoes` |
| AC-004 | REQ-SETTINGS-004 | shell · `theKnownTerminalsAreOfferedAndTheChoiceIsStored`, `theStoredChoiceIsUsedAndAnAbsentOneFallsBack` |
| AC-005 | REQ-SETTINGS-005 | mainwindow · `theShortcutPageListsEveryMenuCommandWithoutAHandList` |
| AC-006 | REQ-SETTINGS-006 | mainwindow · `aChangedKeyRunsTheCommandFromTheNewKeyAndShowsEverywhere`, `noToolTipOrPlaceholderKeepsAnOldKey` |
| AC-007 | REQ-SETTINGS-007 | mainwindow · `aKeyAnotherCommandCarriesIsRefusedAndNamed` |
| AC-008 | REQ-SETTINGS-008 | mainwindow · `theFixedKeysAreRefusedAndTheClipboardTrioKeepsItsContext` |
| AC-009 | REQ-SETTINGS-009 | mainwindow · `oneDefaultComesBackAndResetAllBringsEveryOneBack` |
| AC-010 | REQ-SETTINGS-010 | mainwindow · `aChangedKeySurvivesARestartAndAnOldStoreChangesNothing`, `aWindowBuiltOverAStoreStillKnowsTheBornKeysAndResetsToThem` |

Expected totals (the deltas are the claim; absolutes re-measured at
M0): `test_mainwindow` +11 slots -> `Totals: 94 passed, 0 failed, 0
skipped` (measured before on 2026-12-12: 83); `test_shell` +2 slots ->
7 (measured: 5); `test_commandline` 9 and `test_dialogs` 10 unchanged.

## Files to modify

- `[CREATE] src/app/SettingsDialog.h`
- `[CREATE] src/app/SettingsDialog.cpp`
- `[CREATE] resources/icons/settings.svg`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] src/app/Settings.h`
- `[MODIFY] src/app/Settings.cpp`
- `[MODIFY] src/ops/Shell.h`
- `[MODIFY] src/ops/Shell.cpp`
- `[MODIFY] src/panels/PaneWidget.cpp`
- `[MODIFY] resources/resources.qrc`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] tests/mainwindow.cpp`
- `[MODIFY] tests/shell.cpp`

Not modified: `CommandPalette.{h,cpp}`, `FileView.{h,cpp}`,
`PaneWidget.h`, `Theme.{h,cpp}`, `Dialogs.{h,cpp}`, the rest of
`src/ops`, `src/tools`, `src/viewer`, `main.cpp`, `README.md` (sync
phase).

## Decisions taken on recommended defaults (owner may overrule)

- The dialog's key `Ctrl+,` on both platforms; File-menu entry with
  `PreferencesRole` (`plan.md` §D).
- Non-modal dialog, shown not exec'd, one per window (`plan.md` §C).
- Search: the palette's plain AND-of-substrings rule plus per-row
  search words; no fuzzy (`plan.md` §D).
- Shortcut overrides stored per stable objectName id set at each
  action's creation (`make()` grows the id parameter); a later SPEC
  adds the id at its command's birth (`plan.md` §E).
- Capture replaces a command's whole key list with the captured one;
  Reset restores the born list (`plan.md` §E).
- Hidden files and folder sizes rows act on the active pane, mirroring
  the View menu; no new stored keys for them (`plan.md` §B).
- The macOS terminal list is a known bundle-id table checked on disk,
  Terminal always first (`plan.md` §J).

## Exclusions

- The clipboard history's switches (CLIPHIST-001's own window); the
  thumbnails/tiles switch and tile edge (THUMB-001); the two sort
  switches (SORT-001); per-pane state the app does not store.
- The file list's raw keys and the Tab pane-switch: not actions, not
  listed, not editable.
- Viewer/tool-window keys (`Ctrl+S` and friends).
- Stored keys for hidden files and folder sizes (SORT-001 leaves the
  repairs unclaimed; so does this SPEC); a command-line-history page;
  favorites/workspaces/tabs/layout pages; export/import; sync; undo
  for settings; tool-bar customization (BARS-001).
