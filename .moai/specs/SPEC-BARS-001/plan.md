# SPEC-BARS-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md`, re-estimated here from
the roadmap's M: eleven files change or are created (§L), the rough
size is about 450 product lines (the dialog ~200, the pane ~120, the
window ~90, `Settings` ~40) and about 450 test lines — both inside M's
bands (5–15 files, 300–1000 LOC); Tier S's "fewer than 5 files, under
300 LOC" is exceeded by both counts. Requirements 10 and acceptance
criteria 12 against M's ceilings of 16/16. Route A (main-direct,
late-branch: nothing created at plan time). Development mode: `tdd`
(`quality.yaml` `constitution.development_mode`), RED -> GREEN ->
REFACTOR, requirement by requirement.

Line numbers are those of **today's `main`**, re-pinned at the
plan-audit-1 revision on 2026-12-05 — after `SPEC-TABS-001` merged
(`efb7a99`) and `SPEC-COLS-001` merged (`7e5cc5d`), both of which moved
`PaneWidget` and `MainWindow`; the first draft pinned `b5fdc0b`.
`SPEC-THUMB-001`'s lines are read on `WT-thumb-images` and marked so —
they are not `main`'s. **They are re-read at the start of the run** —
see §0. Every citation was read in the source this session; what rests
on Qt documentation or memory is marked "Qt fact" in `research.md` §8
and is confirmed at M0 before any edit.

## §0 Precondition: which `main`, and the SPECs in flight

- **`SPEC-THUMB-001`** (run complete, in its sync phase, unmerged,
  `depends_on`) appends the toolbar's 28th entry —
  `{a.thumbnails, &PaneWidget::showsThumbnails}` (row literal
  `MainWindow.cpp:445-469`, entry `:468` on `WT-thumb-images`) — inside
  the row literal this SPEC replaces with the id-carrying inventory.
  **Semantic overlap: the run starts only after the merge**, and the
  inventory of `research.md` §2 is re-counted on the merged tree
  (`win.thumbnails` joins the defaults at the end of the views group as
  #28; today's `main` stands at 27). The merge also brings **two** new
  test programs (`thumbnails`, `imageviewer`): the suite is 20 after
  it, not 19.
- **`SPEC-TABS-001`** — **merged at `efb7a99`, on `main` since before
  this revision.** It reworked `PaneWidget`'s tab half and added
  `a.reopenTab` to `MainWindow`; no hunk intersected the tool bar, the
  file-list menu or the key row (`research.md` §5, §7). The
  file-level overlap it posed is resolved on today's `main` — every
  §G line below is already the merged tree's — so it is **dropped from
  `depends_on`** (frontmatter): a merged SPEC gates nothing. The run
  waits only for THUMB-001.
- `SPEC-PALETTE-001` and `SPEC-SETTINGS-001` (planned): no shared file
  is edited (the palette creates its own widget and only *reads*
  `fillContextMenu`; this SPEC keeps that filler whole, REQ-BARS-007).
  Nothing to order against. The contract is the function — public,
  complete, default-ordered — so it holds once this SPEC and any later
  planned SPEC have added items; PALETTE re-pins its own line numbers
  at its own run (its plan still cites the pre-TABS `:574-582`).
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

- `PaneWidget::Button` (`PaneWidget.h:93-99`) grows into

  ```cpp
  struct Item {                       // one entry of a default inventory
      QString id;                     // stable, untranslated, never shown
      QAction *action = nullptr;      // null for the theme entry and separators
      Ready ready = nullptr;
      enum Kind { Button, ThemeMenu, Separator } kind = Button;
  };
  ```

  and `setActions` (declared `PaneWidget.h:100`) takes
  `const QList<Item> &defaults`. The pane's own
  two and the theme entry are *in* the inventory (ids `pane.open`,
  `pane.terminal`, `pane.theme`) with `action == nullptr` for the
  theme entry; `setActions` maps those two ids to the pane's
  `m_openAction` / `m_terminalAction` members and to `addThemeButton`
  — the pane keeps owning its own two, the window only names them.
  Window entries keep today's mirror mechanism unchanged
  (`ownAction`, `PaneWidget.cpp:592-609`).
- The context menu's inventory is carried the same way:
  `setMenuActions` (`PaneWidget.h:102`, `PaneWidget.cpp:633-636`)
  becomes `setMenuItems(const QList<Item> &)`; the pane prepends its
  own `ctx.open` and appends `ctx.terminal` / `ctx.sep` in its own
  default table.
- The stored choice is a `QStringList` of ids. One static function
  resolves it:

  ```cpp
  static QVector<QString> resolveOrder(const QVector<QString> &defaults,
                                       const QStringList &stored);
  ```

  (declared beside `PaneWidget`, used by both areas — the one rule of
  the SPEC's §E), in this order:

  1. **Empty means empty.** A stored list that is present but empty
     resolves to nothing at all — "hide every entry" — and never
     falls back to the defaults; only a **missing key** is the
     defaults, which the readers of the keys decide before the
     resolver runs (`Settings::columns()` cannot be copied verbatim:
     it reads an empty list as defaults, `Settings.cpp:156-158`,
     because a column-less file list is unusable — a button-less bar
     is a legitimate choice).
  2. **Duplicates collapse.** A known id named more than once keeps
     its first occurrence and drops the rest — the `columns()`
     precedent, `!chosen.contains(id)` (`Settings.cpp:161`; the
     dialog cannot produce a duplicate, so this is the hand-edited
     list only).
  3. **Unknown ids drop.** An id in no inventory is ignored without
     an error — this covers a later version's removed id, which is
     simply unknown to a store that named it.
  4. **Never-seen joins.** Walk the *defaults* and insert each id
     missing from the stored list right after the last id already
     placed that precedes it in the defaults, or at the front when
     none does; the placed order is otherwise the stored order. This
     step runs only when the stored list is non-empty — step 1 has
     already returned "nothing shown" for the empty one.
- `addButton` (`PaneWidget.cpp:580-590`) sets the id as a dynamic
  property ("barId") on the placed action after the mirror is made —
  the tests' and the dialog's lookup seam, and the anchor the tests
  read the bar with.
- Why `MainWindow` builds the inventories: every action except the
  pane's own two is a window member (`MainWindow.cpp:559-582` is
  already the one place the row is named), and the dialog — owned by
  the window — needs the same table for its labels and icons.

Rejected: ids derived from `action->text()` (two commands are named
"Copy", `MainWindow.cpp:287`, `:299`, and five texts carry mnemonic
`&`, `:469-483`; the pane's Open shares its text with the window's
`a.open`, `:280`, which is in no inventory — two same-text actions can
never collide because the id is the inventory's, not the text's); a
registry each action registers into (a second hand
list the inventories already are); resolving in `MainWindow` and
passing ready-built lists (the pane would re-resolve nothing and the
stored choice would have to be re-read per pane).

## §C Decision 2: one choice for both panes; one menu for rows and empty space

**Recommended: one stored toolbar choice for both panes, and the file
list's empty space sharing the file list's menu choice.** The two tool
bars are twins today (`MainWindow.cpp:583-584` hands one list to both);
a per-pane choice doubles the keys, the dialog and the tests for no
use the brief names. The empty space has no menu of its own —
`FileView::contextMenuEvent` emits the same request with an invalid
index (`FileView.cpp:645-656`) — so one list governs what both show.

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
  (`tests/mainwindow.cpp:1057-1062`).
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
its group. Both rules pass a user who never customized (no key stored
= the defaults either way; a present-but-empty key is the
hidden-everything choice under either — §B, §E).

## §E Decision 4: what is stored, and when

**Recommended: three keys in the house's plain-list shape
(`research.md` §4)**, written when OK is pressed and when Restore
defaults is pressed (removing the keys), read at every assembly:

- `toolbar/buttons` — the shown toolbar ids, in order (separators
  included: they are items of the inventory and hiding or moving one is
  legitimate). **An empty string list stored under this key is the
  "hide every button" choice**, written by an OK on an emptied shown
  list — it is read back as nothing shown (REQ-BARS-002), never as the
  defaults.
- `contextmenu/items` — the shown menu ids, in order; empty means the
  same: every entry hidden, the pinned door entry remaining.
- `keyrow/visible` — `true` by default (REQ-BARS-010).

A store **without** the keys is the defaults (the `tabNames` precedent,
`Settings.cpp:141-149`); that is the only reading that produces the
defaults — a present-but-empty list is the hidden-everything state,
decided differently from `columns()` on purpose (`research.md` §4).
Unknown ids are dropped at resolve, never
reported; duplicates collapse to the first occurrence (`Settings.cpp:161`,
the `columns()` precedent); a later version's removed id is simply an
unknown one and disappears the same way. Nothing is written at quit —
the choice is written when it is made, like `files/folderTree`
(`Settings.cpp:101-104`), not like the tab paths
(`MainWindow.cpp:1141-1146`). Normalizing the default to a single
separator instead of today's adjacent pair (`sep.theme` + `sep.tools`)
was considered and rejected: it is a visible change of the default UI,
and this SPEC's requirement is "exactly today's tool bar" — the owner
can ask for that normalization at the review, but it is not taken
silently.

Alternative named: storing the full resolved order including
never-seen ids at OK. Rejected: it would freeze the defaults of the
moment and defeat the never-seen rule this SPEC exists to keep.

## §F Decision 5: the function-key row

**Recommended: in this SPEC, hide-or-show only** — a hand-made
checkable action "Function-key row" in the View menu (after "Normal
size", added at `MainWindow.cpp:665`; made without `make` because it
has no icon, like the updater actions `:480-488`), toggling the eight
buttons as one group, stored under `keyrow/visible`. The command line
and the version label keep their places: they are children of
`m_keyRow` beside the buttons (`MainWindow.cpp:708-711`), so the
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
| `src/panels/PaneWidget.h` [MODIFY] | `Button` `:93-99` | grows into `Item` (§B): `id`, `kind`; `setActions(const QList<Item> &)` `:100`; `setMenuActions` `:102` becomes `setMenuItems(const QList<Item> &)`; new: `static QVector<QString> resolveOrder(defaults, stored)`, `fillShownContextMenu(QMenu *)`, `fillToolBarMenu(QMenu *)`, signal `toolBarMenuRequested(QPoint)` — names at the run |
| `src/panels/PaneWidget.cpp` [MODIFY] | `buildUi` `:317-325` | the tool bar gains `setContextMenuPolicy(Qt::CustomContextMenu)`; `customContextMenuRequested` → `toolBarMenuRequested` |
| | `setActions` `:554-578` | walks the *resolved* inventory (resolve the stored choice against `defaults`): own-two mapping by id, `addThemeButton` for `pane.theme`, separators via the inventory's kind, mirrors for window actions as today; `addButton` `:580-590` sets the `barId` property |
| | `setMenuActions` `:633-636` | stores the menu inventory by id |
| | `fillContextMenu` `:650-658` | unchanged in behaviour: the complete 18-entry filler (REQ-BARS-007), now reading the inventory |
| | new `fillShownContextMenu` | the resolved filler: the stored choice resolved against the inventory, then the pinned separator + "Customize context menu…" |
| | `showContextMenu` `:1919-1924` | fills through `fillShownContextMenu` and `exec`s as today |
| `src/app/MainWindow.h` [MODIFY] | members `:130-157` | the two default inventories (`QVector<PaneWidget::Item>`), the dialog pointer, `openBarDialog(area)` |
| `src/app/MainWindow.cpp` [MODIFY] | `createActions` `:258-585` | the row literal `:559-582` becomes the toolbar inventory (same entries + ids + kinds; THUMB's `win.thumbnails` joins at the end after the merge, §0); the `menuActions` list `:549-553` becomes the menu inventory with ids |
| | `createMenus` `:587-678` | the View menu gains the checkable "Function-key row" after "Normal size" (`:665`) — made by hand like the updater actions `:480-488` (no icon) |
| | new | the dialog ownership, the OK → store → re-apply-to-both-panes wiring, the toolbar-menu and menu-door triggers, the key-row toggle handler |
| `src/app/CustomizeDialog.{h,cpp}` [CREATE] | — | the dialog of §D: two `QListWidget`s, Take out / Put back / Up / Down, Restore defaults, OK / Cancel; `applied(QStringList)`; labels from the inventory (mnemonic `&` stripped, `research.md` §8-4), separators shown as "Separator" |
| `src/app/Settings.{h,cpp}` [MODIFY] | beside `tabNames` `:141-149` | `toolBarButtons() / setToolBarButtons(QStringList)` (`toolbar/buttons`), `contextMenuItems() / setContextMenuItems(...)` (`contextmenu/items`), `keyRowVisible() / setKeyRowVisible(bool)` (`keyrow/visible`); missing key reads as the default, a present-but-empty list is stored and read back as the hidden-everything choice (§E) |
| `CMakeLists.txt` [MODIFY] | `app_core` `:21-88` | the two `CustomizeDialog` lines, alphabetical beside `CommandLine` (`:28-29`) |
| `tests/panewidget.cpp` [MODIFY] | slots `:408-501` | seven new slots (§H) + the hand-made inventory helper |
| `tests/mainwindow.cpp` [MODIFY] | slots `:172-253` | ten new slots (§H); include for `CustomizeDialog` |

Not modified: `FileView.{h,cpp}` (the menu request already carries
enough: the pane fills and shows), `FileModel`, `FileProxyModel`,
`Theme.cpp` (no new visual state; the dialog takes the app's default
`QDialog` look), `Dialogs.{h,cpp}`, everything under `src/ops`,
`src/tools`, `src/viewer`, `resources/` (no new icon), `main.cpp`,
`README.md` (sync phase).

## §H The tests (RED -> GREEN) and the expected totals

Baselines **measured 2026-12-05, offscreen**, on the current
`build/bin` binaries, built from today's merged `main` (TABS-001
`efb7a99` and COLS-001 `7e5cc5d` in; the `b5fdc0b` binaries of the
first draft no longer exist): `test_panewidget` `Totals: 66 passed,
0 failed, 0 skipped`; `test_mainwindow` `Totals: 58 passed, 0 failed,
0 skipped`; the suite **18** programs (`CMakeLists.txt:149-151`).
QtTest's `Totals` counts `initTestCase()` and `cleanupTestCase()`
beyond the slots (the correction `SPEC-OPS-001` first recorded by
measurement). **`SPEC-THUMB-001` still adds slots to both programs
first** — its merge also brings the suite to **20** programs
(`thumbnails`, `imageviewer`) — so the run re-measures before the
first edit and every total below is judged as **before + N new**.

The pane-level slots drive the real `setActions` / `setMenuItems` /
fillers with hand-made inventories (the `Fixture` pane of
`tests/panewidget.cpp:84-137` has no `MainWindow`, `research.md` §6);
the window-level slots write the settings keys before the `Fixture`
(`tests/mainwindow.cpp:95-154`), read the bar through the `barId`
property and the menus through local `QMenu`s
(`:1322-1334`), and drive the dialog directly or through the
`singleShot` + `activeModalWidget` pattern (`:1057-1062`). **Isolation
from the developer's real settings**: both programs redirect the store
in `initTestCase` (`:255-259`, `:258`; `tests/panewidget.cpp:503-507`)
and mainwindow's `init()` clears the values before every slot
(`:261-264`), so each new slot starts from an empty store whatever the
previous one wrote. **Existing tests that pin an order** —
`theContextMenuOffersCutCopyAndPaste` (`:1322-1334`) and
`theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons`
(`:1891-1937`) read the *complete* filler, which REQ-BARS-007 keeps
whole, and the bar tests (`:559-596`, `:1338-1366`) read the defaults,
which every slot sees because `init()` cleared the store — none of
them breaks (the full list: `research.md` §6).

| M | AC | Slot (program) |
|---|---|---|
| M1 | AC-001 | `theDefaultsMatchTheInventory` (mainwindow) — empty store: the left bar's `actions()` carry the 27 ids of `research.md` §2 in order, the adjacent pair `sep.theme` + `sep.tools` among them (separators as `isSeparator()` actions), the right bar identical, nothing extra; the bar's Open action is the pane's own, not the window's `a.open` though both are named "Open"; the complete filler is compared whole against the 18 entries of §3 in order |
| M1 | AC-002 | `theToolBarFollowsTheStoredChoice` (panewidget) — a hand inventory of six, a stored order shuffled and trimmed: the bar shows exactly that, separators included, and nothing else |
| M1 | AC-002 | `theRealToolBarFollowsTheStoredChoice` (mainwindow) — `toolbar/buttons` written before the `Fixture`: both panes' bars match it (e.g. `win.folderSizes` absent), the mirrors still work (`buttonFor`) |
| M1 | AC-003 | `anUnknownStoredIdIsIgnoredWithoutAnError` (panewidget) — the stored list carries `ghost` and names one known id twice: the ghost dropped, the duplicate collapsed to its first occurrence, the rest stands, nothing told |
| M1 | AC-003 | `aNeverSeenEntryJoinsAfterItsDefaultNeighbour` (panewidget) — the stored list lacks two middle default entries and stores the rest fully reordered: both come back in the default relative order right after their default predecessor, and placing them moved no other entry |
| M2 | AC-007 | `theShownMenuFollowsTheStoredChoice` (panewidget) — a stored menu order trimmed and shuffled: `fillShownContextMenu` shows exactly it; the submenu entry moves as one item with its three inside |
| M2 | AC-008 | `theCompleteMenuIgnoresTheStoredChoice` (panewidget) — with a stored trim in force, `fillContextMenu` still holds all 18 default entries in the default order |
| M2 | AC-009 | `theShownMenuEndsWithItsCustomizeEntry` (panewidget) — the resolved filler ends separator + "Customize context menu…" after the last chosen entry, over any stored choice, the empty one included; the complete filler does not carry the entry |
| M3 | AC-004 | `theToolBarMenuOffersCustomize` (panewidget) — `fillToolBarMenu` on a local menu holds "Customize tool bar…" |
| M3 | AC-004 | `theCustomizeDialogEditsTheChoiceAndStoresIt` (mainwindow) — the dialog constructed in toolbar mode, an entry taken out and another moved down, OK: the settings key holds the new order and `applied` carried it; the panes' bars follow (re-applied); Cancel in a second round stores nothing |
| M3 | AC-005 | `restoreDefaultsBringsTheDefaultSetBack` (mainwindow) — after a trim, Restore defaults: both keys gone from the store, the bars and the menu are the defaults again |
| M4 | AC-006 | `aHiddenButtonStillWorksFromTheMenuAndItsKey` (mainwindow) — `win.folderSizes` and `win.copy` hidden from the bars: the View menu still holds "Show folder sizes", `Ctrl+L` still toggles through `pressSequence`, the checked state still follows the pane; and the Copy command — one window action on the bar (`win.copy`) and in the menu (`ctx.copy`) — still runs by F5 with the menu's Copy entry present: hiding the bar's placement hid neither the menu's nor the key |
| M4 | AC-007 | `theRealContextMenuFollowsTheStoredChoice` (mainwindow) — `contextmenu/items` written before the `Fixture`: the pane's resolved filler matches it; the pane's own Terminal entry first, `ctx.erase` absent |
| M4 | AC-008 | `aHiddenMenuCommandStillWorksAndTheCompleteMenuIsWhole` (mainwindow) — with `ctx.erase` hidden: the File menu still holds "Delete for good", `Shift+F8` still asks, and the complete filler carries all 18 |
| M5 | AC-010 | `theChoicesSurviveARestartAndAnOldStoreReadsAsDefaults` (mainwindow) — choices stored, a second `MainWindow` built (the pattern of `tabsAndDividerAreSavedOnClosing`, `:696-738`): both bars and the menu follow them; then a store cleared of the three keys: everything default, nothing asked |
| M5 | AC-012 | `anEmptyStoredChoiceKeepsEverythingHidden` (mainwindow) — `toolbar/buttons` and `contextmenu/items` stored as **empty** lists; a second `MainWindow` built over them (the restart pattern): both panes' bars hold no button at all and the resolved menu holds nothing but its pinned door — and both doors still answer, `fillToolBarMenu` offering "Customize tool bar…" (m-4's empty-bar case) and the menu ending with its door entry; the menu bar is untouched throughout; beside it, the keys removed entirely read as the defaults |
| M6 | AC-011 | `theFunctionKeyRowCanBeHiddenAndIsRemembered` (mainwindow) — the View entry toggled: the eight buttons vanish, the command line and the version label stay; a second `MainWindow` respects the stored `keyrow/visible`; the entry re-ticked brings the buttons back |

Expected after the run: **panewidget +7 slots (Totals 66 -> 73),
mainwindow +10 slots (Totals 58 -> 68)** — twelve criteria over 17
tests, AC-001 to AC-012; 7 of the tests are panewidget's, 10
mainwindow's. Tests per milestone: M1 5, M2 3, M3 3, M4 3, M5 2, M6 1.
Every new test is written first and seen to fail (RED) on the reason
it names, not on a missing symbol. (QtTest's `Totals` already counts
the framework's two functions, so the delta in slots is the delta in
`Totals`; the absolutes are re-measured at M0.)

## §I Milestones (RED -> GREEN)

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit: on the run's merged `main`, re-read every cited line of §G; re-count the two inventories (`win.thumbnails` in as the bar's 28th entry; the menu unchanged at 18); re-measure the §H baselines; probe the Qt facts of `research.md` §8 (the tool bar's context-menu policy, the separators as movable actions, `widgetForAction` of a separator, how the adjacent `sep.theme`+`sep.tools` pair paints) | §G lines and §H totals confirmed or corrected; the separator mechanism chosen (action-based or `addSeparator` walk), written into `progress.md` |
| M1 | `Item` and the inventories, `resolveOrder`, the toolbar assembly by ids, the `barId` seam, the three settings keys | 5 tests green (3 panewidget, 2 mainwindow) |
| M2 | the menu inventory, `fillShownContextMenu`, the pinned door entry, `showContextMenu` switched over | 3 panewidget tests green |
| M3 | `CustomizeDialog`, `fillToolBarMenu`, the trigger wiring, OK/Cancel/Restore, re-apply to both panes | 3 tests green (1 panewidget, 2 mainwindow) |
| M4 | the hidden-but-working wiring (no new code expected — the tests pin it), the real-key and real-menu paths | 3 mainwindow tests green |
| M5 | the restart, the old store and the empty choice | 2 mainwindow tests green |
| M6 | the key-row toggle and its container | 1 mainwindow test green |
| M7 | the full suite, the counts of §H, the scope and frozen-code checks (§K), the macOS hand check of the dialog | `progress.md` §E |

M1 alone already delivers order and membership for the tool bar; M2
the same for the menu; M3 is the editing surface. A run that has to be
cut keeps everything up to where it stops — each milestone stands on
the stored defaults when no choice exists.

## §J Hazards and their handling

- **H-1 The tree moves under the plan.** THUMB-001 still reworks the
  files this SPEC edits and is still unmerged (§0); TABS-001's move
  already happened and is absorbed — this plan's lines were re-pinned
  to the merged `main` at the audit-1 revision. M0 re-reads every §G
  citation and re-counts the inventories on the run's merged `main`;
  the deltas (+7, +10) are the claim, not the absolutes.
- **H-2 Toolbar separators.** Whether a separator `QAction` can be
  inserted by `insertAction` and what `widgetForAction` yields for one
  is documentation knowledge (**Qt fact**, `research.md` §8-2). M0
  probes it; the fallback — separators added by `addSeparator` in the
  walk, carried in the inventory by kind — is chosen in advance and
  changes no requirement. The default carries both of today's adjacent
  separators (`sep.theme`, `sep.tools`), whatever the pair paints as
  (`research.md` §8-6).
- **H-3 The theme button is not an action.** Its inventory entry is a
  `Kind::ThemeMenu` with a null action; `setActions` already re-makes
  it per rebuild (`PaneWidget.cpp:566`). If the owner hides it, the
  pane loses its theme door until a bar rebuild — accepted: the View
  menu holds the same choices (`MainWindow.cpp:659`), and REQ-BARS-005
  says so per entry.
- **H-4 The pane's own two are members, not inventory actions.** The
  inventory names them by id with a null action; `setActions` maps the
  ids to `m_openAction` / `m_terminalAction` (`:327-333`, re-placed
  `:564-565`). A mistake here would double-make them; the AC-001
  default test pins the bar at exactly one Open and one Terminal per
  pane, and that the bar's Open is the pane's own action, not the
  window's same-named `a.open`.
- **H-5 The mirrors are recreated per rebuild** (`:556-561`), so the
  `barId` property is set in `addButton` after the mirror exists
  (`research.md` §8-3) — never on the window's own action.
- **H-6 Two commands named Copy.** The dialog's labels are the
  inventory's tooltips (which carry the keys, `MainWindow.cpp:268-270`)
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
  (`tests/mainwindow.cpp:1057-1062`, five uses today). The macOS look
  and modal behaviour are a person's check at M7, said in
  `progress.md`, not claimed from an offscreen test.
- **H-10 The empty bar hides its own right-click.** With every button
  hidden, an empty `QToolBar` can shrink to a sliver and a right-click
  on it becomes impractical — nothing is lost, because the resolved
  context menu's pinned "Customize context menu…" door survives every
  choice (REQ-BARS-008; it is chrome and cannot be hidden) and the menu
  bar is not customized at all. AC-012 exercises exactly this: the
  empty stored choice keeps both doors answering.
- **H-11 The doubled separator is a quirk the dialog will show.** The
  default inventory carries today's adjacent `sep.theme` + `sep.tools`
  pair, so the dialog lists two "Separator" rows beside each other and
  each can be hidden or moved on its own. Accepted: the requirement is
  the bar as the code builds it today; normalizing to one separator is
  a visible default change only the owner can order (§E).

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| panewidget | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | `73 passed, 0 failed, 0 skipped` (before 66 + 7 slots; re-measured at M0) |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `68 passed, 0 failed, 0 skipped` (before 58 + 10 slots; re-measured at M0) |
| Suite | `ctest --test-dir build --output-on-failure --timeout 60` | 18/18 programs on today's `main`; 20/20 once THUMB-001's merge has landed |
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
  `resolveOrder` — the one rule both areas resolve through: an empty
  stored list means nothing shown, unknown ids dropped, duplicates
  collapsed, never-seen after its default predecessor; a change here
  is a change to every bar and menu.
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
commits straight to `main` (Route A) after `SPEC-THUMB-001` has merged
(§0) — `SPEC-TABS-001` merged at `efb7a99` before this revision and
gates nothing. Recommended invocation: `/moai run SPEC-BARS-001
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

Requirements 10 and criteria 12 sit under M's 16/16 ceilings without
grouping strain: one requirement per behaviour the brief names (the
inventories; the toolbar's order, doors, restore, hidden-works; the
menu's order, filler contract, door; persistence; the key row), plus
AC-012 for the empty-choice edge the audit's iteration 1 required. The
file count (eleven, §L) and the size (about 450 product + 450 test
lines) are inside M's bands. The roadmap said M; **M is the honest
classification by the table**, taken without an owner round-trip
because nothing has to be cut to fit it.
