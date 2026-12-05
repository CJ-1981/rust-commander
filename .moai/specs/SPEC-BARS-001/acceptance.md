# SPEC-BARS-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.** Revised the same day when plan-audit iteration 1's
findings were applied (the toolbar inventory re-count, AC-012, the
extended AC-003/006/009).

Twelve criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by 17 new tests — 7 in `tests/panewidget.cpp`, 10 in
`tests/mainwindow.cpp`. Every test is named in its criterion's row.

All commands run from the repository root, on the offscreen platform:

`QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget`
`QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow`

Before-counts, **re-measured 2026-12-05 offscreen** on the current
`build/bin` binaries, built from today's merged `main` (TABS-001
`efb7a99` and COLS-001 `7e5cc5d` in; the `b5fdc0b` binaries the first
draft measured — 48 and 52 — no longer exist):
`test_panewidget` `Totals: 66 passed, 0 failed, 0 skipped`;
`test_mainwindow` `Totals: 58 passed, 0 failed, 0 skipped`. The suite
is **18** programs (`CMakeLists.txt:149-151`). QtTest's `Totals`
counts `initTestCase()` and `cleanupTestCase()` beyond the slots (the
correction `SPEC-OPS-001` first recorded by measurement). The run
re-measures before the first edit — `SPEC-THUMB-001` still adds slots
to both programs first, and its merge brings the suite to 20 programs
(`thumbnails`, `imageviewer`; `plan.md` §0) — and every total below is
judged as **before + N new**: panewidget **+7** (Totals 73 on
today's baseline), mainwindow **+10** (Totals 68 on today's baseline).
The other 16 programs are unchanged by this SPEC; the suite stays
green.

Scope check for this SPEC (equals `plan.md` §L; nothing under
`src/ops`, `src/tools`, `src/viewer`, `src/panels/FileView.*`,
`src/panels/FileModel.*` or `resources/` appears):

`git diff --name-only -- src tests CMakeLists.txt resources`

Ids in the scenarios are the stable ids of `research.md` §2-§3; the
tests read them from the `barId` property `plan.md` §B puts on every
placed action, never from button texts (two commands are named
"Copy"; the id is the inventory's, so same-text actions cannot
collide). The inventories themselves are spelled in `research.md`
§2 (toolbar, 27 entries) and §3 (menu, 18 entries).

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `theDefaultsMatchTheInventory`: the fixture's window over an empty store | the left bar's `actions()` are read by `barId`; the right bar's; the complete filler is filled into a local menu and compared whole | the left bar carries the 27 toolbar entries of `research.md` §2 in that order (separators as separator actions, today's adjacent pair `sep.theme` + `sep.tools` both present at positions 4 and 5); the right bar is the same list and nothing extra; the bar's Open action is the pane's own and not the window's `a.open` though both are named "Open"; the complete menu carries the 18 entries of §3 in that order and no others, ending separator, `ctx.terminal` | REQ-BARS-001 |
| AC-002 | `tests/panewidget.cpp` `theToolBarFollowsTheStoredChoice`: a hand inventory of six entries (two buttons, a separator, the pane's own, a theme-kind entry, a mirror), a stored order that shuffles it and hides one. `tests/mainwindow.cpp` `theRealToolBarFollowsTheStoredChoice`: `toolbar/buttons` written before the `Fixture` without `win.folderSizes` and with `win.paste` moved first | the pane is built with the inventory and the stored list; the window is built on the stored choice | the bar shows exactly the stored entries in the stored order and nothing else — the hidden one absent, the separator where the order puts it; in the window both panes' bars carry the stored order, `win.folderSizes` is in neither, and `buttonFor(paste)` still finds the moved button | REQ-BARS-002 |
| AC-003 | `anUnknownStoredIdIsIgnoredWithoutAnError`: a stored list that names `ghost` beside real ids and names one real id twice. `aNeverSeenEntryJoinsAfterItsDefaultNeighbour`: a stored list that lacks two middle entries of the defaults and stores the rest fully reordered | the pane is assembled from the inventory and each stored list | the ghost appears nowhere, the twice-named id stands once at its first occurrence, and nothing was told or asked; the two missing default entries stand right after their default predecessor in the default relative order, with the stored order otherwise untouched, and placing them moved no other entry | REQ-BARS-002 |
| AC-004 | `tests/panewidget.cpp` `theToolBarMenuOffersCustomize`: the pane's toolbar-menu filler filled into a local menu. `tests/mainwindow.cpp` `theCustomizeDialogEditsTheChoiceAndStoresIt`: the dialog constructed in toolbar mode over a stored choice; then the same choice re-fed and Cancelled | the menu is read; in the dialog an entry is taken out of the shown list and another moved down, and OK is applied; in the second dialog Cancel is pressed | the menu holds "Customize tool bar…"; after OK the `toolbar/buttons` key holds the edited order, `applied` carried it, and both panes' bars were rebuilt to it; after Cancel the stored key is unchanged | REQ-BARS-003 |
| AC-005 | `restoreDefaultsBringsTheDefaultSetBack`: a stored toolbar trim and a stored menu trim in force | "Restore defaults" is applied in the dialog | both stored keys are gone from the store; both panes' bars and the resolved menu are the default inventories again, in the default order | REQ-BARS-004 |
| AC-006 | `aHiddenButtonStillWorksFromTheMenuAndItsKey`: `toolbar/buttons` stored without `win.folderSizes` and without `win.copy` — the second being the same window action the menu carries as `ctx.copy` | the View menu is read; the context menu is read; `Ctrl+L` and `F5` are pressed through `pressSequence`; the pane's folder-sizes state is changed and `refreshActions` runs | the View menu still holds "Show folder sizes"; the press still toggles the pane's folder sizes and the action's checked state still follows the pane, hidden button or not; the context menu still holds the Copy entry (`ctx.copy`) and the F5 press still copies to the other pane — hiding the bar's placement removed neither the menu's nor the key's way | REQ-BARS-005 |
| AC-007 | `tests/panewidget.cpp` `theShownMenuFollowsTheStoredChoice`: a stored menu order trimmed and shuffled, the submenu entry moved. `tests/mainwindow.cpp` `theRealContextMenuFollowsTheStoredChoice`: `contextmenu/items` stored with `ctx.terminal` first and `ctx.erase` left out | the resolved filler fills a local menu in the pane test; in the window test the pane's resolved filler is read | the resolved menu holds exactly the stored entries in the stored order; the "Copy to clipboard" submenu moved as one entry and still holds its three text copies inside; in the window, Terminal stands first and "Delete for good" is absent; the same filler serves a row and the empty space — it takes no index at all (`FileView.cpp:645-656` emits the same request) | REQ-BARS-006 |
| AC-008 | `tests/panewidget.cpp` `theCompleteMenuIgnoresTheStoredChoice`: a stored trim in force. `tests/mainwindow.cpp` `aHiddenMenuCommandStillWorksAndTheCompleteMenuIsWhole`: `ctx.erase` hidden | the complete filler fills a local menu; the File menu is read and `Shift+F8` is pressed with something selected | the complete menu carries all 18 default entries in the default order whatever is stored; the File menu still holds "Delete for good" and the key still asks the scripted question — nothing disabled, nothing moved | REQ-BARS-007 |
| AC-009 | `theShownMenuEndsWithItsCustomizeEntry`: a resolved filler over any stored choice — a trimmed one and the empty one — and the complete filler beside it | the two fillers' tails are read | the resolved menu ends separator + "Customize context menu…" after its last chosen entry — over an empty choice, where it is the menu's only entry, as over a trimmed one; the complete filler carries no such entry at its end or anywhere | REQ-BARS-008 |
| AC-010 | `theChoicesSurviveARestartAndAnOldStoreReadsAsDefaults`: both choices stored and a window closed; then a store cleared of the three keys | a second `MainWindow` is built over the stored choices (the pattern of `tabsAndDividerAreSavedOnClosing`, `tests/mainwindow.cpp:696-738`); then a third over the cleared store | the second window's bars and menu follow the stored choices exactly as the first did; the third window's bars and menu are the defaults, and nothing was asked or told | REQ-BARS-009 |
| AC-011 | `theFunctionKeyRowCanBeHiddenAndIsRemembered`: the fixture's window, the key row's eight buttons found | the View menu's "Function-key row" entry is unticked; the row is re-read; a second `MainWindow` is built over the store; the entry is ticked again | the eight buttons are hidden and the command line and the version label are still visible in the row; the second window starts with the buttons hidden and its menu entry unticked; the re-tick brings the eight buttons back and the store says so | REQ-BARS-010 |
| AC-012 | `anEmptyStoredChoiceKeepsEverythingHidden`: `toolbar/buttons` and `contextmenu/items` stored as **present but empty** lists; beside it, a store with the keys removed | a second `MainWindow` is built over the empty choices (the restart pattern); then a third over the removed keys | the second window's two bars hold no button at all and stay so (the hidden-everything choice survived the restart — an empty choice is not the defaults); its resolved menu holds nothing but the pinned separator + "Customize context menu…"; both doors still answer — the toolbar-menu filler offers "Customize tool bar…" and the menu's door entry is present — and the menu bar is untouched; the third window's bars and menu are the defaults | REQ-BARS-002 |

## §D.1 Edge Cases

- **AC-002's panewidget half** builds its own six-entry inventory: the
  assembly rule is tested against hand-made actions, so it does not
  depend on the window's inventory staying 27 entries long.
- **AC-003's ghost** is the migration case in both directions: an id
  this build does not know — today's stand-in for a **removed id** (a
  store that named what a later version deleted) — is dropped in
  silence, and the next build's new id (THUMB-001's `win.thumbnails`
  after the merge, or any later addition) is the never-seen one the
  predecessor rule receives. Its **duplicate** half is the hand-edit
  case the dialog cannot produce: a repeated id collapses to its
  first occurrence, the `columns()` precedent. Its **reordered** half
  is "everything moved": the predecessor rule stays deterministic
  under any stored order.
- **AC-004** exercises both ends of the dialog: OK stores and
  re-applies to both panes at once, Cancel leaves the store byte-for-
  byte alone.
- **AC-006's second half** is the shared-action case: one window
  action (`a.copy`) carries two ids by placement — `win.copy` on the
  bar, `ctx.copy` in the menu — and hiding the bar's placement leaves
  the menu's and the key's untouched. **AC-001** pins the other
  same-text trap: the pane's Open and the window's `a.open` share
  their text, and the bar carries the pane's own — two same-text
  actions never collide because ids are inventory constants, not
  texts.
- **AC-007's submenu half** pins "as one entry" from both sides: it
  moves with the stored order and its three entries are still the
  three text copies. Its last clause pins the row-only case: an entry
  that means something on a row and little on empty space
  (`ctx.properties`) is *shown or hidden* by the choice but is never
  second-guessed by position — the one filler serves both shows, and
  enablement stays the actions' own business.
- **AC-009** pins the door from the negative side too: the complete
  filler — the palette's gathering source — carries no "Customize
  context menu…" for a gatherer to trip over.
- **AC-010** is two migration directions in one slot: a store this
  SPEC wrote, and a store from before this SPEC (the keys simply
  absent — the defaults).
- **AC-012** is the third state beside AC-010's two: the keys present
  but **empty**. It separates "hide everything, kept over a restart"
  from "no key yet, the defaults", and proves the dialog stays
  reachable with every button and every menu entry hidden (both doors
  are chrome; REQ-BARS-008's entry cannot be stored away).

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-002, AC-003, AC-005, AC-006, AC-007, AC-010, AC-012 — the inventories, the order and membership rule (the empty choice included), the defaults, hidden-still-works, persistence |
| Should | AC-004, AC-008, AC-009, AC-011 — the doors, the filler contract, the key row |

A failure in a Must row blocks the run phase; a Should row may be
reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-BARS-001 | 001 | mainwindow |
| REQ-BARS-002 | 002, 003, 012 | panewidget, mainwindow |
| REQ-BARS-003 | 004 | panewidget, mainwindow |
| REQ-BARS-004 | 005 | mainwindow |
| REQ-BARS-005 | 006 | mainwindow |
| REQ-BARS-006 | 007 | panewidget, mainwindow |
| REQ-BARS-007 | 008 | panewidget, mainwindow |
| REQ-BARS-008 | 009 | panewidget |
| REQ-BARS-009 | 010 | mainwindow |
| REQ-BARS-010 | 011 | mainwindow |

Every requirement has at least one criterion and every criterion maps
to one requirement; no criterion is unbacked. AC-012 is REQ-BARS-002's
criterion (the empty choice is the resolve rule's edge); its restart
half rides the same mechanics REQ-BARS-009's AC-010 proves.

## §D.4 Indirect Verification

- **The dialog's look.** No test reads colours or geometry: the dialog
  takes the app's default `QDialog` look and the theme's text scale
  applies as to any dialog. Its look is checked once by hand on macOS
  at M7 and recorded in `progress.md` §E.3 (the house's way for
  platform-only looks).
- **The right-click itself.** The tests read the toolbar-menu filler
  and trigger the dialog's door directly; that a physical right-click
  on the bar opens the menu rests on
  `setContextMenuPolicy(Qt::CustomContextMenu)` + the
  `customContextMenuRequested` wiring (**Qt fact**, `research.md`
  §8-1, probed at M0). A person's check on macOS is recorded with the
  dialog's.
- **The separator mechanics.** Whether separators ride `insertAction`
  or `addSeparator` is settled at M0 (`plan.md` §J-2); AC-001 and
  AC-002 read them from the bar, whichever mechanism placed them.
- **The empty space.** The menu shown over empty space is the same
  resolved filler by construction (`FileView::contextMenuEvent` emits
  the same request with an invalid index, `FileView.cpp:645-656`);
  `showContextMenu` `exec`s and is never called by the tests. AC-007's
  resolved-filler read is the verification; the exec path is covered
  by the suite passing with it wired.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §L.
- `test_panewidget` before + 7 (`Totals: 73 passed, 0 failed, 0
  skipped` on the measured baseline of 66), `test_mainwindow` before +
  10 (`Totals: 68 passed, 0 failed, 0 skipped` on 58), all re-measured
  at M0 on the merged `main`; the suite green (18 programs on
  today's `main`, 20 after THUMB-001's merge).
- `test_mainwindow` run five times in a row without a failure (it has
  a dialog and popups in the new paths).
- **The inventory pins move with the inventory.** AC-001's "27" and
  AC-008's "18" pin this version's defaults; the SPEC that later
  grows an inventory (DIRCMP-001 and ARCH-001 both plan context-menu
  items) updates the pins of the criteria it touches in the same run —
  REQ-BARS-001/007's requirement text already says the inventories are
  "as this version defines it", so a grown inventory is a pin update,
  never a silent failure inherited by a later SPEC.
- Every `@MX` tag of `plan.md` §M is present, and no tag names a line
  that no longer exists.
- `git status --porcelain` shows exactly the files of `plan.md` §L
  plus `progress.md`.

## §D.6 Definition of Done

- [ ] All Must criteria pass; every Should failure is reported in
      `progress.md` §E with its reason.
- [ ] Totals are before + N as in the head of this file; the suite is
      green.
- [ ] M0's probe results (the separator mechanism, the toolbar
      context-menu policy) are written in `progress.md`, whatever they
      were.
- [ ] The macOS hand check (the dialog's look and modality; the
      toolbar's right-click) is recorded.
- [ ] `README.md` rows (sync phase): the customize doors and the
      key-row switch under the feature list; the three settings keys
      are not user documentation.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's "Made to fit you" row gains
      "tool bar and context menu customization"; the "Window and
      panels" row's "hide or customize tool bars" is half-closed
      (customize) with the hide half still open.
