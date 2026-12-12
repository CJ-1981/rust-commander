# SPEC-PALETTE-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Eight criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by nine new tests, all in `tests/mainwindow.cpp`. Every test is
named in its criterion's row.

All commands run from the repository root, on the offscreen platform:

`QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow`

Before-count, re-measured 2026-12-12 (offscreen, the `build/bin`
binaries of `main` at `333f556`; the plan's earlier readings were 51 at
`fd8de03` and 58 at `1f887e8`): `test_mainwindow` `Totals: 83 passed,
0 failed, 0 skipped` (81 test slots plus QtTest's `initTestCase()` and
`cleanupTestCase()`). The run re-measures before the first edit —
other sessions may merge into this checkout before then (`plan.md` §0) —
and every total below is judged as **before + 9 new**:
`Totals: 92 passed, 0 failed, 0 skipped` on today's baseline. The
neighbours are unchanged by this SPEC: `test_commandline` 9,
`test_panewidget` 81, as measured today.

Scope check for this SPEC (equals `plan.md` §N; nothing under
`src/panels`, `src/ops`, `src/tools`, `src/viewer` appears):

`git diff --name-only -- src tests resources CMakeLists.txt`

Keys in the scenarios are spelled "the palette's shortcut": the tests
read it from the action (`actions().palette->shortcut()`, the shape of
`tabsHaveTheirKeys`, `tests/mainwindow.cpp:498`), so the owner's choice
of key does not touch them (`plan.md` §G).

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `thePaletteOpensOverTheWindowWithItsKey`: the fixture's window, the palette's shortcut recorded and the splitter's sizes read | the shortcut is pressed through `pressSequence`; then the palette's menu entry is triggered from the View menu; then Esc | after the key: the palette is the active popup (or, on the fallback of `plan.md` §C, the visible child), its field has the focus and holds no text, the list holds commands, and the splitter's sizes are the same; after the menu entry: the same; after Esc: the palette is gone and the focus is on the active pane's file list | REQ-PALETTE-001 |
| AC-002 | `thePaletteListsEveryCommandWithoutAHandList`: a store with one bookmark ("The B") and one saved workspace ("Project"), an empty right pane; the palette opened | the rows are read | the rows include, by text: Rename, Copy path, Swap panes, Check for updates… (the updater command, with its mnemonic ampersand stripped), Monokai (a theme-scheme entry, so submenu entries at depth two are gathered), "The B" (a favorites entry), "Project" (a workspace entry) and Terminal (the pane's own); no row shows a stray `&`; no row is a separator, none is a submenu title ("Theme", "Volumes", "Favorites", "Workspaces", "Copy to clipboard", "Remove" absent), and "(nothing yet)" is absent; exactly one row reads Open and exactly two read Copy, with different key labels; then a second bookmark is added through the favorites menu and the palette is opened again: the new entry is there — no code changed | REQ-PALETTE-002 |
| AC-003 | `typingShowsTheCommandsThatCarryEveryWord`: the palette opened on the fixture window | "new fo" is typed; then "COPY"; then "copy na"; then gibberish ("zzzz"); then the field is cleared | "New folder" alone after the first; both Copy rows after the second (case did not matter); the two name copies (Copy path and name, Copy name) after the third — every word in the text; an empty list after the gibberish; the whole list back after the clearing | REQ-PALETTE-003 |
| AC-004 | `theRowsShowTheShortcutAsTheKeyRowDoes`: the palette opened | the row of Rename, of Swap panes, of About Rust Commander, and the two Copy rows are read | Rename's row carries exactly `actions().rename->shortcuts().first().toString()`; Swap panes' row carries exactly its first shortcut; About's row carries no key; the two Copy rows carry different keys (F5 and Ctrl+C in some order) | REQ-PALETTE-004 |
| AC-005 | `upDownAndEscapeMoveAndClose`: the palette opened, the current row noted. `returnRunsTheChosenCommandAndClosesThePalette`: the palette opened | Down, Down, Up; then, in the second test, "swap" typed and Return pressed | the current row moves down one, down one more, up one, and nothing was triggered; in the second test the panes are swapped, the palette is closed, the focus is on the file list, and nothing was asked or told | REQ-PALETTE-005 |
| AC-006 | `returnOnNothingAndOnADisabledRowDoesNothing`: the empty right pane active, nothing on the clipboard, the palette opened | the rows for Cut, Copy and Paste are read; Return is pressed on the Paste row; then "zzzz" is typed and Return pressed again | the three rows are present but disabled; after the first Return: nothing was copied, cut or pasted (no transfer, clipboard unchanged), the palette is still open; after the second: the palette is still open and nothing happened | REQ-PALETTE-006 |
| AC-007 | `commandsRunFromThePaletteComeFirstNextTime`: the palette opened on the fixture window | Swap panes is run from it, then Filter; the palette is reopened with an empty field | the first rows are Filter, then Swap panes, then the menu's own order resumes; the settings store holds no `palette/` key after the runs | REQ-PALETTE-007 |
| AC-008 | `theClosedPaletteTakesNoKeystrokeAndFocusComesBack`: the palette not yet opened, the file list of the left pane focused | a letter is pressed on the file list; then the filter field is focused and letters are typed; then the palette is opened and closed with Esc | the letter opened the view's quick search (the view's own field), and no palette appeared; in the filter field the letters edited the text and no palette appeared; after Esc the palette is closed, no popup is active, and the focus is on the active pane's file list | REQ-PALETTE-008 |

## §D.1 Edge Cases

- **AC-002** is the no-hand-list proof in both directions: entries at
  submenu depth two (a scheme name) and entries of the fill-on-show
  submenus (a favorite, a workspace) are in the list, while separators,
  submenu titles and the "(nothing yet)" fillers are not; the second
  opening picks up a command added after the first without any code
  change.
- **AC-002's two "Copy" rows** pin the dedupe rule from both sides: the
  two same-named commands with different keys both survive, and the
  pane's Open (same text, same empty keys as the menu's) collapses into
  one row.
- **AC-003** pins the AND of words on a two-word query ("copy na" keeps
  both name copies, drops plain Copy), the case-insensitivity, and the
  empty-list and empty-field ends.
- **AC-006** uses the empty-right-pane fixture so Cut, Copy and Paste
  are genuinely disabled, and separates "row greyed" from "cannot run":
  Return on a greyed row does nothing, and Return with nothing chosen
  leaves the palette open (REQ-PALETTE-005's no-row half).
- **AC-007** also asserts the negative: no `palette/` key in the store,
  pinning the in-memory decision of REQ-PALETTE-007.
- **AC-008** pins the "never takes a keystroke while closed" rule on
  both surfaces the brief names: the file list (its quick search still
  opens) and a text field (its text still edits).

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-002, AC-003, AC-005, AC-006, AC-008 — opens, lists, narrows, runs, never runs what cannot, takes nothing while closed |
| Should | AC-004, AC-007 — the key labels and the recently-run order |

A failure in a Must row blocks the run phase; a Should row may be
reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-PALETTE-001 | 001 | mainwindow |
| REQ-PALETTE-002 | 002 | mainwindow |
| REQ-PALETTE-003 | 003 | mainwindow |
| REQ-PALETTE-004 | 004 | mainwindow |
| REQ-PALETTE-005 | 005 | mainwindow |
| REQ-PALETTE-006 | 006 | mainwindow |
| REQ-PALETTE-007 | 007 | mainwindow |
| REQ-PALETTE-008 | 008 | mainwindow |

Every requirement has exactly one criterion and every criterion maps to
one requirement; no criterion is unbacked.

## §D.4 Indirect Verification

- **The menu entry.** AC-001 triggers it from the View menu, which pins
  its presence; the separator before it is checked by review, not by a
  test (no existing test pins the View menu's shape).
- **The icon** `resources/icons/command.svg`: listed in
  `resources/resources.qrc` (the build fails otherwise) and loaded
  through `Icons::setIcon`; its look is checked by review on macOS once,
  recorded in `progress.md` §E.3 with the shortcut check of `plan.md`
  §L H-5.
- **The style-sheet block**: AC-001 does not read colours (the offscreen
  platform paints, but a colour assertion would pin nothing a user
  cares about); the rule's presence in `kStyleSheet` is checked by
  review and by the suite passing with it applied (`Theme::apply` runs
  in `init()`, `tests/mainwindow.cpp:338`).
- **The real-grab behaviour** of the popup on macOS (that a click
  outside closes it, that no key of the panes reaches an open palette
  through the window system): a person's check once, recorded in
  `progress.md` §E.3. The tests cover the closed state (AC-008) and the
  programmatic open/close; the platform's grab itself is Qt's.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §N.
- `test_mainwindow` before + 9 (`Totals: 92 passed, 0 failed, 0 skipped`
  on the re-measured baseline of 83), all others unchanged from M0's
  re-measurement; the suite green (`RC_TEST_TRASH=1 ctest`, 60 s
  timeout).
- `test_mainwindow` run five times in a row without a failure (it has
  timed parts: listings).
- Every `@MX` tag of `plan.md` §O is present, and no tag names a line
  that no longer exists.
- `git status --porcelain` shows exactly the files of `plan.md` §N
  plus `progress.md`.

## §D.6 Definition of Done

- [ ] All Must criteria pass; every Should failure is reported in
      `progress.md` §E with its reason.
- [ ] Totals are before + 9 as in the head of this file; the suite is
      green.
- [ ] M0's probe result (the popup choice) is written in
      `progress.md`, whatever it was.
- [ ] The macOS hand check (shortcut works there; palette look in a
      dark and a light scheme) is recorded.
- [ ] `README.md` rows (sync phase): the palette shortcut in the
      keyboard reference, a line under the feature list.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's "Made to fit you" row gains
      "Command palette".
