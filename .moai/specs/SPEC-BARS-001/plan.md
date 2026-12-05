# SPEC-BARS-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md`, re-estimated here from
the roadmap's M: eleven files change or are created (§L), the rough
size is about 450 product lines (the dialog ~200, the pane ~120, the
window ~90, `Settings` ~40) and about 450 test lines — both inside M's
bands (5–15 files, 300–1000 LOC); Tier S's "fewer than 5 files, under
300 LOC" is exceeded by both counts. Requirements 10 and acceptance
criteria 11 against M's ceilings of 16/16. Route A (main-direct,
late-branch: nothing created at plan time). Development mode: `tdd`
(`quality.yaml` `constitution.development_mode`), RED -> GREEN ->
REFACTOR, requirement by requirement.

Line numbers are those of `main` at `b5fdc0b`, read on 2026-12-05.
**They are re-read at the start of the run** — see §0: both
`depends_on` branches change these files. Every citation was read in
the source this session; what rests on Qt documentation or memory is
marked "Qt fact" in `research.md` §8 and is confirmed at M0 before any
edit.

## §0 Precondition: which `main`, and the SPECs in flight

- **`SPEC-THUMB-001`** (run complete, unmerged, `depends_on`) appends
  the 27th toolbar entry — `{a.thumbnails, &PaneWidget::showsThumbnails}`
  (`MainWindow.cpp:467` on `WT-thumb-images`) — inside the row literal
  this SPEC replaces with the id-carrying inventory. **Semantic
  overlap: the run starts only after the merge**, and the inventory of
  `research.md` §2 is re-counted on the merged tree (`win.thumbnails`
  joins the defaults at the end of the views group).
- **`SPEC-TABS-001`** (running, `depends_on`) reworks `PaneWidget`'s
  tab half and adds `a.reopenTab` to `MainWindow`/`createMenus`. No
  hunk of its diff intersects the tool bar, the file-list menu or the
  key row (`research.md` §5) — **file-level overlap, not semantic**;
  it is in `depends_on` because `PaneWidget.{h,cpp}` is this SPEC's
  main file and the second merger resolves the hunks. The run waits
  for it all the same: plan lines are read on the merged `main`.
- `SPEC-PALETTE-001` and `SPEC-SETTINGS-001` (planned): no shared file
  is edited (the palette creates its own widget and only *reads*
  `fillContextMenu`; this SPEC keeps that filler whole, REQ-BARS-007).
  Nothing to order against.
- Before M0: the roadmap's "In progress" row for this SPEC exists
  (added 2026-12-05); `git status --porcelain` shows no `src/` or
  `tests/` entry; the §H baselines are re-measured on the run's `main`.

## §A Context

See `spec.md` §A-§B and `research.md`. Two inventories with stable ids,
one resolve rule, two assembly paths that follow stored lists, one
dialog, three settings keys, one View-menu entry and two menu entries
of chrome. Nothing under `src/ops`, `src/tools`, `src/viewer`,
`FileModel`, `FileProxyModel` or `FileView` changes; no command moves
and no enable rule changes.

## §B Decision 1 (most likely to change): where the ids live, and who resolves

**Recommended: the inventories are built once in `MainWindow`, carried
as (id, action, kind, ready) items, and `PaneWidget` resolves the
stored order against them.**

- `PaneWidget::Button` (`PaneWidget.h:76-79`) grows into

  ```cpp
  struct Item {                       // one entry of a default inventory
      QString id;                     // stable, untranslated, never shown
      QAction *action = nullptr;      // null for the theme entry and separators
      Ready ready = nullptr;
      enum Kind { Button, ThemeMenu, Separator } kind = Button;
  };
  ```

  and `setActions` takes `const QList<Item> &defaults`. The pane's own
  two and the theme entry are *in* the inventory (ids `pane.open`,
  `pane.terminal`, `pane.theme`) with `action == nullptr` for the
  theme entry; `setActions` maps those two ids to the pane's
  `m_openAction` / `m_terminalAction` members and to `addThemeButton`
  — the pane keeps owning its own two, the window only names them.
  Window entries keep today's mirror mechanism unchanged
  (`ownAction`, `PaneWidget.cpp:516-533`).
- The context menu's inventory is carried the same way:
  `setMenuActions` (`:557-560`) becomes `setMenuItems(const
  QList<Item> &)`; the pane prepends its own `ctx.open` and appends
  `ctx.terminal` / `ctx.sep` in its own default table.
- The stored choice is a `QStringList` of ids. One static function
  resolves it:

  ```cpp
  static QVector<QString> resolveOrder(const QVector<QString> &defaults,
                                       const QStringList &stored);
  ```

  (declared beside `PaneWidget`, used by both areas — the one rule of
  the SPEC's §E): drop unknown ids; then walk the *defaults* and insert
  each id missing from the stored list right after the last id already
  placed that precedes it in the defaults, or at the front when none
  does; the placed order is otherwise the stored order.
- `addButton` (`PaneWidget.cpp:504-514`) sets the id as a dynamic
  property ("barId") on the placed action after the mirror is made —
  the tests' and the dialog's lookup seam, and the anchor the tests
  read the bar with.
- Why `MainWindow` builds the inventories: every action except the
  pane's own two is a window member (`MainWindow.cpp:514-539` is
  already the one place the row is named), and the dialog — owned by
  the window — needs the same table for its labels and icons.

Rejected: ids derived from `action->text()` (two commands are named
"Copy", `MainWindow.cpp:246`, `:258`, and five texts carry mnemonic
`&`, `:426-440`); a registry each action registers into (a second hand
list the inventories already are); resolving in `MainWindow` and
passing ready-built lists (the pane would re-resolve nothing and the
stored choice would have to be re-read per pane).

## §C Decision 2: one choice for both panes; one menu for rows and empty space

**Recommended: one stored toolbar choice for both panes, and the file
list's empty space sharing the file list's menu choice.** The two tool
bars are twins today (`MainWindow.cpp:540-541` hands one list to both);
a per-pane choice doubles the keys, the dialog and the tests for no
use the brief names. The empty space has no menu of its own —
`FileView::contextMenuEvent` emits the same request with an invalid
index (`FileView.cpp:434-445`) — so one list governs what both show.

**[NEEDS CLARIFICATION: shared vs per-pane]**
Alternative: per-pane stored choices
(`toolbar/left`, `toolbar/right`) and a pane selector in the dialog.
Rejected as the default: the panes are indistinguishable but for which
is active, and no requirement names a difference.

**[NEEDS CLARIFICATION: separate empty-space menu]**
Alternative: a second stored list and a second filler, chosen by the
validity of the index under the pointer. Rejected as the default: it
splits one menu into two without a command difference, and the brief
speaks of "the context menu", one.

## §D Decision 3: the dialog and its two doors

**Recommended: one `CustomizeDialog` (`src/app/CustomizeDialog.{h,cpp}`)
for both areas — a shown `QListWidget` in order, a hidden
`QListWidget` beside it, Take out / Put back, Up / Down, Restore
defaults, OK, Cancel — opened from two doors**: a right-click on a
pane's tool bar (a small menu with "Customize tool bar…", built on
request beside `showContextMenu` and never `exec`ed by tests — the
filler seam `fillToolBarMenu(QMenu *)` mirrors `fillContextMenu`),
and the resolved context menu's pinned last entry "Customize context
menu…" (REQ-BARS-008). Ferry customizes its tool bar through the
platform's own dialog; the house has dialogs
(`SelectGroupDialog.{h,cpp}`, `AboutDialog`) and **no drag-to-reorder
list anywhere**, so the order is edited with buttons.

- The dialog is constructed by `MainWindow` once and reused; it is
  fed the inventory (ids, labels, icons, separator rows) and the
  stored ids, and emits `applied(QStringList)` on OK — `MainWindow`
  stores and re-applies to both panes. Cancel is a close, no signal.
- The dialog never `exec`s in tests: it is constructed directly, or
  driven through the house's `QTimer::singleShot` +
  `QApplication::activeModalWidget()` pattern
  (`tests/mainwindow.cpp:947-951`).
- The toolbar's right-click: the pane sets
  `setContextMenuPolicy(Qt::CustomContextMenu)` on the tool bar
  (**Qt fact** to probe at M0 that a `QToolBar` outside a `QMainWindow`
  shows nothing of its own today — `research.md` §8-1) and emits a
  `toolBarMenuRequested` to whoever opens the small menu; the menu's
  one entry signals `MainWindow` to open the dialog.

**[NEEDS CLARIFICATION: the menu's door]** Alternative: no entry in
the context menu — one View-menu entry "Customize tool bars and
menus…" for both areas. Rejected as the default: the door sits best on
the thing it customizes, where the hand already is; a View-menu entry
is kept as the fallback if the owner dislikes chrome in the menu.

**[NEEDS CLARIFICATION: where the never-seen entry lands]** The rule
of REQ-BARS-002 places a never-seen entry after its default
predecessor (the end of its default place). Alternative: always append
at the very end of the shown list. Rejected as the default: a button
added between Back and Forward would land after the view switches,
visibly not "where it belongs"; the predecessor rule puts it back in
its group. Both rules pass a user who never customized (empty stored
list = defaults either way).

## §E Decision 4: what is stored, and when

**Recommended: three keys in the house's plain-list shape
(`research.md` §4)**, written when OK is pressed and when Restore
defaults is pressed (removing the keys), read at every assembly:

- `toolbar/buttons` — the shown toolbar ids, in order (separators
  included: they are items of the inventory and hiding or moving one is
  legitimate).
- `contextmenu/items` — the shown menu ids, in order.
- `keyrow/visible` — `true` by default (REQ-BARS-010).

A store without the keys is the defaults (the `tabNames` precedent,
`Settings.cpp:139-147`); unknown ids are dropped at resolve, never
reported; a later version's removed id is simply an unknown one and
disappears the same way. Nothing is written at quit — the choice is
written when it is made, like `files/folderTree`
(`Settings.cpp:99-102`), not like the tab paths
(`MainWindow.cpp:1097-1100`).

Alternative named: storing the full resolved order including
never-seen ids at OK. Rejected: it would freeze the defaults of the
moment and defeat the never-seen rule this SPEC exists to keep.

## §F Decision 5: the function-key row

**Recommended: in this SPEC, hide-or-show only** — a hand-made
checkable action "Function-key row" in the View menu (after "Normal
size", `MainWindow.cpp:621`; made without `make` because it has no
icon, like the updater actions `:437-445`), toggling the eight
buttons as one group, stored under `keyrow/visible`. The command line
and the version label keep their places: they are children of
`m_keyRow` beside the buttons (`MainWindow.cpp:664-667`), so the
buttons move into a small container widget of their own and it is that
container which is shown and hidden. **The whole-row alternative hides
the command line with the row — a trap, since Ctrl+K would target a
hidden widget**; the shortcut is left out of this SPEC entirely
(`spec.md` §F).

**[NEEDS CLARIFICATION: the key row in this SPEC at all]**
Alternatives: (a) the whole row — buttons, command line, version —
hides as one, and `a.commandLine`'s handler re-shows it first
(one guard line); (b) the key row stays out of this SPEC and joins a
later layout SPEC. Recommended: as above — the brief puts the key row
in `MainWindow` under this SPEC's where, hide-or-show is the smallest
honest reading, and the command line keeps working untouched.

## §G File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/panels/PaneWidget.h` [MODIFY] | `Button` `:76-79` | grows into `Item` (§B): `id`, `kind`; `setActions(const QList<Item> &)` `:83`; `setMenuActions` `:85` becomes `setMenuItems(const QList<Item> &)`; new: `static QVector<QString> resolveOrder(defaults, stored)`, `fillShownContextMenu(QMenu *)`, `fillToolBarMenu(QMenu *)`, signal `toolBarMenuRequested(QPoint)` — names at the run |
| `src/panels/PaneWidget.cpp` [MODIFY] | `buildUi` `:267-275` | the tool bar gains `setContextMenuPolicy(Qt::CustomContextMenu)`; `customContextMenuRequested` → `toolBarMenuRequested` |
| | `setActions` `:478-502` | walks the *resolved* inventory (resolve the stored choice against `defaults`): own-two mapping by id, `addThemeButton` for `pane.theme`, separators via the inventory's kind, mirrors for window actions as today; `addButton` `:504-514` sets the `barId` property |
| | `setMenuActions` `:557-560` | stores the menu inventory by id |
| | `fillContextMenu` `:574-582` | unchanged in behaviour: the complete 18-entry filler (REQ-BARS-007), now reading the inventory |
| | new `fillShownContextMenu` | the resolved filler: the stored choice resolved against the inventory, then the pinned separator + "Customize context menu…" |
| | `showContextMenu` `:1500-1505` | fills through `fillShownContextMenu` and `exec`s as today |
| `src/app/MainWindow.h` [MODIFY] | members `:127-153` | the two default inventories (`QVector<PaneWidget::Item>`), the dialog pointer, `openBarDialog(area)` |
| `src/app/MainWindow.cpp` [MODIFY] | `createActions` `:514-541` | the row literal becomes the toolbar inventory (same entries + ids + kinds; THUMB's `win.thumbnails` joins at the end after the merge, §0); the `menuActions` list `:506-510` becomes the menu inventory with ids |
| | `createMenus` `:602-621` | the View menu gains the checkable "Function-key row" after "Normal size" (`:621`) — made by hand like the updater actions `:437-445` (no icon) |
| | new | the dialog ownership, the OK → store → re-apply-to-both-panes wiring, the toolbar-menu and menu-door triggers, the key-row toggle handler |
| `src/app/CustomizeDialog.{h,cpp}` [CREATE] | — | the dialog of §D: two `QListWidget`s, Take out / Put back / Up / Down, Restore defaults, OK / Cancel; `applied(QStringList)`; labels from the inventory (mnemonic `&` stripped, `research.md` §8-4), separators shown as "Separator" |
| `src/app/Settings.{h,cpp}` [MODIFY] | beside `tabNames` `:139-147` | `toolBarButtons() / setToolBarButtons(QStringList)` (`toolbar/buttons`), `contextMenuItems() / setContextMenuItems(...)` (`contextmenu/items`), `keyRowVisible() / setKeyRowVisible(bool)` (`keyrow/visible`); missing key reads as the default |
| `CMakeLists.txt` [MODIFY] | `app_core` `:21-86` | the two `CustomizeDialog` lines, alphabetical beside `CommandLine` (`:28-29`) |
| `tests/panewidget.cpp` [MODIFY] | slots `:231-290` | seven new slots (§H) + the hand-made inventory helper |
| `tests/mainwindow.cpp` [MODIFY] | slots `:171-235` | nine new slots (§H); include for `CustomizeDialog` |

Not modified: `FileView.{h,cpp}` (the menu request already carries
enough: the pane fills and shows), `FileModel`, `FileProxyModel`,
`Theme.cpp` (no new visual state; the dialog takes the app's default
`QDialog` look), `Dialogs.{h,cpp}`, everything under `src/ops`,
`src/tools`, `src/viewer`, `resources/` (no new icon), `main.cpp`,
`README.md` (sync phase).

## §H The tests (RED -> GREEN) and the expected totals

Baselines **measured 2026-12-05, offscreen**, on the existing
`build/bin` binaries built from `src` at `b5fdc0b` (nothing in
`src`/`tests` has moved since): `test_panewidget` `Totals: 48 passed,
0 failed, 0 skipped`; `test_mainwindow` `Totals: 52 passed, 0 failed,
0 skipped`; the suite 17 programs. QtTest's `Totals` counts
`initTestCase()` and `cleanupTestCase()` beyond the slots (the
correction `SPEC-OPS-001` first recorded by measurement). **Both
`depends_on` branches add slots to both programs first** (§0), so the
run re-measures before the first edit and every total below is judged
as **before + N new**.

The pane-level slots drive the real `setActions` / `setMenuItems` /
fillers with hand-made inventories (the `Fixture` pane of
`tests/panewidget.cpp:79-139` has no `MainWindow`, `research.md` §6);
the window-level slots write the settings keys before the `Fixture`
(`tests/mainwindow.cpp:94-153`), read the bar through the `barId`
property and the menus through local `QMenu`s
(`:1212-1224`), and drive the dialog directly or through the
`singleShot` + `activeModalWidget` pattern (`:947-951`).

| M | AC | Slot (program) |
|---|---|---|
| M1 | AC-001 | `theDefaultsMatchTheInventory` (mainwindow) — empty store: the left bar's `actions()` carry the 26 ids of `research.md` §2 in order (separators as `isSeparator()` actions), the right bar identical; the complete filler holds the 18 entries of §3 in order |
| M1 | AC-002 | `theToolBarFollowsTheStoredChoice` (panewidget) — a hand inventory of six, a stored order shuffled and trimmed: the bar shows exactly that, separators included, and nothing else |
| M1 | AC-002 | `theRealToolBarFollowsTheStoredChoice` (mainwindow) — `toolbar/buttons` written before the `Fixture`: both panes' bars match it (e.g. `win.folderSizes` absent), the mirrors still work (`buttonFor`) |
| M1 | AC-003 | `anUnknownStoredIdIsIgnoredWithoutAnError` (panewidget) — the stored list carries `ghost`: dropped, the rest stands, nothing told |
| M1 | AC-003 | `aNeverSeenEntryJoinsAfterItsDefaultNeighbour` (panewidget) — the stored list lacks a middle default entry: it comes back right after its default predecessor, the stored order otherwise untouched |
| M2 | AC-007 | `theShownMenuFollowsTheStoredChoice` (panewidget) — a stored menu order trimmed and shuffled: `fillShownContextMenu` shows exactly it; the submenu entry moves as one item with its three inside |
| M2 | AC-008 | `theCompleteMenuIgnoresTheStoredChoice` (panewidget) — with a stored trim in force, `fillContextMenu` still holds all 18 default entries in the default order |
| M2 | AC-009 | `theShownMenuEndsWithItsCustomizeEntry` (panewidget) — the resolved filler ends separator + "Customize context menu…" after the last chosen entry; the complete filler does not carry the entry |
| M3 | AC-004 | `theToolBarMenuOffersCustomize` (panewidget) — `fillToolBarMenu` on a local menu holds "Customize tool bar…" |
| M3 | AC-004 | `theCustomizeDialogEditsTheChoiceAndStoresIt` (mainwindow) — the dialog constructed in toolbar mode, an entry taken out and another moved down, OK: the settings key holds the new order and `applied` carried it; the panes' bars follow (re-applied); Cancel in a second round stores nothing |
| M3 | AC-005 | `restoreDefaultsBringsTheDefaultSetBack` (mainwindow) — after a trim, Restore defaults: both keys gone from the store, the bars and the menu are the defaults again |
| M4 | AC-006 | `aHiddenButtonStillWorksFromTheMenuAndItsKey` (mainwindow) — `win.folderSizes` hidden from the bars: the View menu still holds it, `Ctrl+L` still toggles through `pressSequence`, its checked state still follows the pane |
| M4 | AC-007 | `theRealContextMenuFollowsTheStoredChoice` (mainwindow) — `contextmenu/items` written before the `Fixture`: the pane's resolved filler matches it; the pane's own Terminal entry first, `ctx.erase` absent |
| M4 | AC-008 | `aHiddenMenuCommandStillWorksAndTheCompleteMenuIsWhole` (mainwindow) — with `ctx.erase` hidden: the File menu still holds "Delete for good", `Shift+F8` still asks, and the complete filler carries all 18 |
| M5 | AC-010 | `theChoicesSurviveARestartAndAnOldStoreReadsAsDefaults` (mainwindow) — choices stored, a second `MainWindow` built (the pattern of `tabsAndDividerAreSavedOnClosing`, `:605-639`): both bars and the menu follow them; then a store cleared of the three keys: everything default, nothing asked |
| M6 | AC-011 | `theFunctionKeyRowCanBeHiddenAndIsRemembered` (mainwindow) — the View entry toggled: the eight buttons vanish, the command line and the version label stay; a second `MainWindow` respects the stored `keyrow/visible`; the entry re-ticked brings the buttons back |

Expected after the run: **panewidget +7 slots (Totals 48 -> 55),
mainwindow +9 slots (Totals 52 -> 61)** — eleven criteria over 16
tests, AC-001 to AC-011; 7 of the tests are panewidget's, 9
mainwindow's. Tests per milestone: M1 5, M2 3, M3 3, M4 3, M5 1, M6 1.
Every new test is written first and seen to fail (RED) on the reason
it names, not on a missing symbol. (QtTest's `Totals` already counts
the framework's two functions, so the delta in slots is the delta in
`Totals`; the absolutes are re-measured at M0.)

## §I Milestones (RED -> GREEN)

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit: on the run's merged `main`, re-read every cited line of §G; re-count the two inventories (`win.thumbnails` in; TABS's `a.reopenTab` beside); re-measure the §H baselines; probe the Qt facts of `research.md` §8 (the tool bar's context-menu policy, the separators as movable actions, `widgetForAction` of a separator) | §G lines and §H totals confirmed or corrected; the separator mechanism chosen (action-based or `addSeparator` walk), written into `progress.md` |
| M1 | `Item` and the inventories, `resolveOrder`, the toolbar assembly by ids, the `barId` seam, the three settings keys | 5 tests green (3 panewidget, 2 mainwindow) |
| M2 | the menu inventory, `fillShownContextMenu`, the pinned door entry, `showContextMenu` switched over | 3 panewidget tests green |
| M3 | `CustomizeDialog`, `fillToolBarMenu`, the trigger wiring, OK/Cancel/Restore, re-apply to both panes | 3 tests green (1 panewidget, 2 mainwindow) |
| M4 | the hidden-but-working wiring (no new code expected — the tests pin it), the real-key and real-menu paths | 3 mainwindow tests green |
| M5 | the restart and the old store | 1 mainwindow test green |
| M6 | the key-row toggle and its container | 1 mainwindow test green |
| M7 | the full suite, the counts of §H, the scope and frozen-code checks (§K), the macOS hand check of the dialog | `progress.md` §E |

M1 alone already delivers order and membership for the tool bar; M2
the same for the menu; M3 is the editing surface. A run that has to be
cut keeps everything up to where it stops — each milestone stands on
the stored defaults when no choice exists.

## §J Hazards and their handling

- **H-1 The tree moves under the plan.** Both `depends_on` branches
  rework the files this SPEC edits (§0). M0 re-reads every §G
  citation and re-counts the inventories on the merged `main`; the
  deltas (+5, +9) are the claim, not the absolutes.
- **H-2 Toolbar separators.** Whether a separator `QAction` can be
  inserted by `insertAction` and what `widgetForAction` yields for one
  is documentation knowledge (**Qt fact**, `research.md` §8-2). M0
  probes it; the fallback — separators added by `addSeparator` in the
  walk, carried in the inventory by kind — is chosen in advance and
  changes no requirement.
- **H-3 The theme button is not an action.** Its inventory entry is a
  `Kind::ThemeMenu` with a null action; `setActions` already re-makes
  it per rebuild (`PaneWidget.cpp:490`). If the owner hides it, the
  pane loses its theme door until a bar rebuild — accepted: the View
  menu holds the same choices (`MainWindow.cpp:615`).
- **H-4 The pane's own two are members, not inventory actions.** The
  inventory names them by id with a null action; `setActions` maps the
  ids to `m_openAction` / `m_terminalAction` (`:277-283`). A mistake
  here would double-make them; the AC-001 default test pins the bar at
  exactly one Open and one Terminal per pane.
- **H-5 The mirrors are recreated per rebuild** (`:481-485`), so the
  `barId` property is set in `addButton` after the mirror exists
  (`research.md` §8-3) — never on the window's own action.
- **H-6 Two commands named Copy.** The dialog's labels are the
  inventory's tooltips (which carry the keys, `MainWindow.cpp:227-229`)
  with the mnemonic `&` stripped, so "Copy (F5)" and "Copy (Ctrl+C)"
  are told apart; the labels are never matched against.
- **H-7 The key row hides the command line** if the whole `m_keyRow`
  went — the reason §F hides only the buttons' container, and the trap
  is named in the SPEC (§F).
- **H-8 `fillContextMenu`'s contract.** The palette gathers through it
  (`research.md` §5); the AC-008 test pins the complete filler against
  a stored trim, and the `@MX:NOTE` of §M says why it must stay whole.
- **H-9 The dialog offscreen.** `exec()` is avoided in tests by
  constructing the dialog directly; the one end-to-end trigger uses the
  house's `singleShot` + `activeModalWidget` pattern
  (`tests/mainwindow.cpp:947-951`, three uses today). The macOS look
  and modal behaviour are a person's check at M7, said in
  `progress.md`, not claimed from an offscreen test.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| panewidget | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | `55 passed, 0 failed, 0 skipped` (before 48 + 7 slots; re-measured at M0) |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `61 passed, 0 failed, 0 skipped` (before 52 + 9 slots; re-measured at M0) |
| Suite | `ctest --test-dir build --output-on-failure --timeout 60` | 17/17 programs (or the count the merged `main` carries) |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §L |
| Frozen code | `git diff --stat -- src/ops src/tools src/viewer src/panels/FileView.cpp src/panels/FileModel.cpp` | empty |

## §L Files to modify

- `[CREATE] src/app/CustomizeDialog.h`
- `[CREATE] src/app/CustomizeDialog.cpp`
- `[MODIFY] src/panels/PaneWidget.h`
- `[MODIFY] src/panels/PaneWidget.cpp`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] src/app/Settings.h`
- `[MODIFY] src/app/Settings.cpp`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] tests/panewidget.cpp`
- `[MODIFY] tests/mainwindow.cpp`
- Not modified: `FileView.{h,cpp}`, `Theme.cpp`, `resources/` (no new
  icon), `src/ops`, `src/tools`, `src/viewer`, `README.md` (sync
  phase).

## §M MX tag plan

- `// @MX:ANCHOR: [SPEC-BARS-001]` + `// @MX:REASON:` on
  `resolveOrder` — the one rule both areas resolve through: unknown ids
  dropped, never-seen after its default predecessor; a change here is
  a change to every bar and menu.
- `// @MX:NOTE: [SPEC-BARS-001]` on `fillContextMenu` — the complete
  filler is `SPEC-PALETTE-001`'s gathering source and every later
  reader's: it must not grow the resolved view, the pinned door, or
  any stored order.
- `// @MX:NOTE: [SPEC-BARS-001]` on the `barId` property — the tests'
  and dialog's lookup seam; mirrors are recreated per rebuild, the
  property lives on the mirror, never on the window's action.
- `// @MX:WARN: [SPEC-BARS-001]` on the key-row container — hiding
  `m_keyRow` itself hides the command line; only the buttons'
  container is shown and hidden.

## §N Git environment

Nothing created at plan time (`git-strategy.yaml`
`branch_creation.auto_enabled: false`). The SPEC documents are
committed on `main` at the end of this phase; the run pushes its
commits straight to `main` (Route A) after both `depends_on` branches
have merged (§0). Recommended invocation: `/moai run SPEC-BARS-001
--solo` (Tier M is one implementer, M0-M7).

## §O Exclusions

Listed in `spec.md` §F. Not here even if easy: customizing the key
row's buttons one by one; hiding a whole tool bar; per-pane choices; a
separate empty-space menu; drag-to-reorder in the dialog; menu-bar
customization; submenu-group explosion; importing and exporting a
layout. Anti-patterns: ids derived from action texts; a second hand
registry beside the inventories; resolving inside `fillContextMenu`;
storing the resolved order (it would freeze the never-seen rule out);
an `exec()` in a test.

## §P Tier fit

Requirements 10 and criteria 11 sit under M's 16/16 ceilings without
grouping strain: one requirement per behaviour the brief names (the
inventories; the toolbar's order, doors, restore, hidden-works; the
menu's order, filler contract, door; persistence; the key row). The
file count (eleven, §L) and the size (about 450 product + 450 test
lines) are inside M's bands. The roadmap said M; **M is the honest
classification by the table**, taken without an owner round-trip
because nothing has to be cut to fit it.
