# SPEC-SETTINGS-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Ten criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by eleven new tests — nine in `tests/mainwindow.cpp`, two in
`tests/shell.cpp`. Every test is named in its criterion's row.

All commands run from the repository root, on the offscreen platform:

```
QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow
QT_QPA_PLATFORM=offscreen ./build/bin/test_shell
```

Before-counts, measured 2026-12-05 (offscreen, binaries built 15:29
from `src` at `e900de2`): `test_mainwindow` `Totals: 52 passed, 0
failed, 0 skipped` (50 test slots plus QtTest's `initTestCase()` and
`cleanupTestCase()`); `test_shell` `Totals: 5 passed, 0 failed, 0
skipped` (3 slots). The run re-measures before the first edit —
`SPEC-PALETTE-001` adds its own nine slots to `test_mainwindow` and
`SPEC-THUMB-001` its program before this run starts (`plan.md` §0) —
and every total below is judged as **before + the delta**:
`test_mainwindow` +9 -> `Totals: 61 passed, 0 failed, 0 skipped` on
today's baseline; `test_shell` +2 -> 7. The neighbours are unchanged by
this SPEC: `test_commandline` 9, `test_dialogs` 10, as measured today.

Scope check for this SPEC (equals `plan.md` §P; nothing outside it —
`PaneWidget.cpp`'s three tooltip-follow lines are the one pane
exception):

`git diff --name-only -- src tests resources CMakeLists.txt`

Keys in the scenarios are spelled through the actions themselves (the
`tabsHaveTheirKeys` shape, `tests/mainwindow.cpp:418`) or through
`pressSequence` (`:51-55`), so the owner's choice of the dialog's key
or of any default does not touch them (`plan.md` §D).

The developer's real settings are never read: both programs point the
store at a temporary folder in `initTestCase` and clear it in `init()`
(`tests/mainwindow.cpp:241-251`; `tests/shell.cpp` gains the same two —
`plan.md` §N H-7).

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `settingsOpenFromMenuAndKeyAndLeaveThePanesAlone`: the fixture's window, the dialog's shortcut recorded, the splitter's sizes read | the shortcut is pressed through `pressSequence`; then, with the dialog open, a pane command is triggered; then Esc; then the dialog is opened again from the File menu's action; then a third open is requested | after the key: the dialog is visible, its search field has the focus and holds no text, and the splitter's sizes are the same; the pane command still worked while the dialog stood open (the window was not frozen); after Esc: the dialog is gone and the focus is on the active pane's file list; after the menu action: the dialog is visible again; after the third request: still exactly one dialog (`findChildren` counts it), raised | REQ-SETTINGS-001 |
| AC-002 | `typingFindsARowOnAnotherPageAndSaysWhenNothingMatches`: the dialog opened | "term" is typed; then "font"; then gibberish ("zzzz"); then the field is cleared | after "term": the terminal row is shown and the terminal page is the one shown; after "font": the text-size row is shown (a search word, not the label); after the gibberish: a nothing-matches note and no rows; after the clearing: every row of every page is back | REQ-SETTINGS-002 |
| AC-003 | `aDialogRowDoesWhatTheMenuCommandDoes`: the dialog opened on the fixture window, the row list noted | the theme-mode row is set to Dark; the scheme row is set to Monokai; the text-size row is stepped up; the hidden-files row is toggled; the folder-tree row is toggled; the updater row is toggled | `Settings::themeMode()` is `Dark` and the mode row's tick moved as the menu's Dark action's does (`theThemeChoiceIsRemembered`'s assertions, `tests/mainwindow.cpp:632-635`); `Settings::scheme()` is `"monokai"` and the window's palette moved (the `aNamedSchemePaintsAndIsRemembered` shape, `tests/mainwindow.cpp:501-519`); `Settings::textScale()` moved by the same factor `zoomText` steps; `a.hidden->isChecked()` flipped and the active pane's `showsHidden()` answers the other way; `Settings::folderTree()` flipped; `Settings::updatesAtStart()` flipped; the seven mirrored rows exist in the dialog's row list | REQ-SETTINGS-003 |
| AC-004 | shell · `theKnownTerminalsAreOfferedAndTheChoiceIsStored`: no choice stored. `theStoredChoiceIsUsedAndAnAbsentOneFallsBack`: a stored id | `Shell::terminalChoices()` is read; an id is stored through `Settings::setTerminalApp` and read back; then a known id is stored and `Shell::terminalCommand` is asked; then an id that matches nothing on disk is stored and it is asked again | the list is non-empty and names Terminal first (macOS) / contains Command Prompt (Windows); the stored id round-trips; with the known id: the command names that terminal (`open -b <id>` shape on macOS; the `wt.exe` branch's shape on Windows); with the absent id: the command is the platform default (`open -a Terminal` / `cmd.exe`); with nothing stored: today's command, unchanged | REQ-SETTINGS-004 |
| AC-005 | `theShortcutPageListsEveryMenuCommandWithoutAHandList`: the dialog opened on its shortcut page | the page's rows are compared against the window's gathered commands filtered to keyed ones — the test walks the menus itself, as the palette's own proof does | the two lists match: every row's text is an action's stripped text and its key label is exactly that action's `shortcuts().first().toString()`; the two Copy rows are both present with different key labels; `a.commandLine` (in no menu) is absent; no row shows a stray `&`; the rows stand in the menus' own order | REQ-SETTINGS-005 |
| AC-006 | `aChangedKeyRunsTheCommandFromTheNewKeyAndShowsEverywhere`: the dialog on its shortcut page, Rename's row picked | `Ctrl+J` is captured on the strip; then `rename->shortcut()` is triggered through `QTest::keySequence` on the window; then Shift+F6 is pressed | the action's shortcut is `Ctrl+J`; the scripted dialogs were asked for a name (the command ran, the `nameTab` shape, `tests/mainwindow.cpp:157-164`); after Shift+F6 nothing was asked (the old key is free); the function-key row's Rename button label carries `Ctrl+J`; Rename's tooltip ends `(Ctrl+J)`; the pane tool bar's Rename button tooltip carries `Ctrl+J` too; the action's text, icon and enabled state are what they were | REQ-SETTINGS-006 |
| AC-007 | `aKeyAnotherCommandCarriesIsRefusedAndNamed`: the dialog on its shortcut page, Filter's row picked | `Ctrl+U` (Swap panes') is captured; then Filter's own `Ctrl+F` is captured again | the change is refused and the script's `told` names Swap panes; Filter still carries `Ctrl+F`; Swap panes still carries `Ctrl+U`; the re-capture of Filter's own key commits as a no-op | REQ-SETTINGS-007 |
| AC-008 | `theFixedKeysAreRefusedAndTheClipboardTrioKeepsItsContext`: the dialog on its shortcut page, any row picked; the command line focused in the second half | Tab is captured; a bare letter (`g`) is captured; on macOS `Ctrl+H` is captured (the slot is `#ifdef`-split like the defaults); then Paste is changed to `Ctrl+B`, and `Ctrl+B` is pressed on the file list; `cutAndPasteTheText` (`tests/mainwindow.cpp:81-92`) runs on the command line | each fixed capture is refused with its reason and nothing changed; `Ctrl+B` on the file list pasted (the `ctrlCXAndVActOnTheActivePaneFromTheFileList` shape, `:1261`); in the command line `Ctrl+A`/`Ctrl+C`/`Ctrl+X`/`Ctrl+V` still edit the text and the focus never left the field | REQ-SETTINGS-008 |
| AC-009 | `oneDefaultComesBackAndResetAllBringsEveryOneBack`: Rename changed to `Ctrl+J` and Paste to `Ctrl+B` | Reset is asked for Rename; then Reset all | Rename's shortcuts are its born list again (`Shift+F6, F2` on this platform), the store's `shortcuts/rename` is gone, Paste still carries `Ctrl+B`; after Reset all: Paste is born again (`Ctrl+V`), and `Settings::values()` holds no `shortcuts/` key at all | REQ-SETTINGS-009 |
| AC-010 | `aChangedKeySurvivesARestartAndAnOldStoreChangesNothing`: Rename changed to `Ctrl+J` against the slot's store | a second `MainWindow` is built over the same store (a second `Fixture` in the slot); then a third window over a fresh store | the second window's `rename->shortcut()` is `Ctrl+J`, its key-row label and tooltip already carrying it, before anything else is done; the third window is born with `Shift+F6, F2` and the store holds no `shortcuts/` key | REQ-SETTINGS-010 |

## §D.1 Edge Cases

- **AC-001** pins the non-modal contract from both sides: the window
  still works while the dialog stands open, and one request more
  raises rather than duplicates.
- **AC-002** proves the search crosses pages ("term" opens the
  terminal page) and that a synonym finds a row whose label does not
  carry the word ("font"); the every-row-matches-itself pass is the
  no-dead-row check.
- **AC-003** is the "nothing about how an action works changed" proof
  for the settings half: every row is judged by the same observable
  the corresponding menu test uses — the store key, the palette
  colour, the pane's proxy — not by the dialog's own widgets.
- **AC-004** keeps the launching out of the tests (the
  `findsATerminal` shape, `tests/shell.cpp:49-61`): only the command's
  shape is judged; the real launch is the hand check of §D.4. The
  nothing-stored case pins today's behaviour byte for byte as the
  fallback floor.
- **AC-005** is the no-hand-list proof: the page's rows are held
  against a list the test gathers from the menus itself, in the
  gather's own order — the palette's proof applied to the second
  consumer. The menuless `a.commandLine` pins the boundary (menu
  commands only).
- **AC-006** is the brief's own demand: the trigger goes through the
  **new** key (`rename->shortcut()` after the change), and the old key
  is proved dead; the three refreshed surfaces are read from the
  widgets the user sees, and the action's untouched properties close
  the "nothing else changes" half.
- **AC-007** separates the two refusals: another command's key (named,
  refused, both unchanged) and the command's own key (a no-op
  commit).
- **AC-008** pins the fixed list's shape on this platform and the
  trio's context from the field side: whatever key Paste carries, the
  clipboard keys are still a text field's own.
- **AC-010** splits the restart into the two stores the brief cares
  about: a changed key comes back, an old store changes nothing.

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-003, AC-004, AC-005, AC-006, AC-007, AC-008, AC-010 — opens, mirrors, terminal, lists, changes, refuses, keeps the field's keys, remembers |
| Should | AC-002, AC-009 — the search's cross-page jump and Reset |

A failure in a Must row blocks the run phase; a Should row may be
reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-SETTINGS-001 | 001 | mainwindow |
| REQ-SETTINGS-002 | 002 | mainwindow |
| REQ-SETTINGS-003 | 003 | mainwindow |
| REQ-SETTINGS-004 | 004 | shell |
| REQ-SETTINGS-005 | 005 | mainwindow |
| REQ-SETTINGS-006 | 006 | mainwindow |
| REQ-SETTINGS-007 | 007 | mainwindow |
| REQ-SETTINGS-008 | 008 | mainwindow |
| REQ-SETTINGS-009 | 009 | mainwindow |
| REQ-SETTINGS-010 | 010 | mainwindow |

Every requirement has exactly one criterion and every criterion maps to
one requirement; no criterion is unbacked.

## §D.4 Indirect Verification

- **The menu entry's platform home.** AC-001 triggers the action from
  the File menu's children; where macOS's `PreferencesRole` places it
  in the native application menu is Qt's (**Qt fact**, `research.md`
  §10-5) — a person's check once on macOS, recorded in `progress.md`
  §E.3, as the palette's native-bar check is.
- **The terminal's real launch.** That `open -b <id>` really opens
  iTerm2 (or the chosen one) in the folder on a real Mac, and that the
  Windows `wt.exe` branch still starts in the folder, are hand checks
  recorded in `progress.md` §E.3; the tests judge only the command's
  shape, as `findsATerminal` does today.
- **The icon** `resources/icons/settings.svg`: listed in
  `resources/resources.qrc` (the build fails otherwise) and loaded
  through `Icons::setIcon`; its look is checked by review on macOS
  once, recorded with the hand checks above.
- **The dialog's look.** AC rows read no colours; the theme tokens
  reach the dialog through the existing style sheet (`Theme::apply`
  runs in `init()`, `tests/mainwindow.cpp:250`), and its look in a
  dark and a light scheme is a person's check once, recorded with the
  hand checks.
- **The gathered row count** (41 today, 43 after THUMB-001's Tiles and
  PALETTE's entry): never hardcoded — AC-005 compares the page against
  the test's own walk, so the count moves without a test edit.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §P.
- `test_mainwindow` before + 9 (`Totals: 61 passed, 0 failed, 0
  skipped` on the measured baseline of 52), `test_shell` before + 2
  (7), all others unchanged from M0's re-measurement; the suite green
  (`RC_TEST_TRASH=1 ctest`, 60 s timeout).
- `test_mainwindow` run five times in a row without a failure (it has
  timed parts: listings).
- Every `@MX` tag of `plan.md` §Q is present, and no tag names a line
  that no longer exists.
- `git status --porcelain` shows exactly the files of `plan.md` §P
  plus `progress.md`.
- `grep -n "exec()" src/app/SettingsDialog.cpp` is empty.

## §D.6 Definition of Done

- [ ] All Must criteria pass; every Should failure is reported in
      `progress.md` §E with its reason.
- [ ] Totals are before + delta as in the head of this file; the suite
      is green.
- [ ] M0's probe results (the dialog probe, the terminal table's
      confirmed bundle ids) are written in `progress.md`, whatever
      they were.
- [ ] The macOS/Windows hand checks (native menu bar re-render and
      role relocation; a changed key visible in the real menus, key
      row and tooltips; the chosen terminal really launching; the
      dialog's look in a dark and a light scheme) are recorded.
- [ ] `README.md` rows (sync phase): *Settings…* in the feature list,
      `Ctrl+,` in the keyboard reference, the terminal choice beside
      the terminal paragraph, and a line that keys can be changed in
      Settings.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's "Made to fit you" row gains
      "shortcut editor, settings search"; "Command line and terminal"
      gains "choice of terminal app".
