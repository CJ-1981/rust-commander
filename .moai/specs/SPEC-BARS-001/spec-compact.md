# SPEC-BARS-001 — Compact (for the run phase)

Tool bar and context menu customization. Tier M,
`depends_on: [SPEC-THUMB-001, SPEC-TABS-001]` — the run starts only
after both have merged; re-read every cited line on the run's `main`
first (plan.md §0, §J H-1) and re-count the inventories (THUMB adds
`win.thumbnails` at the toolbar's end). M0 probes the Qt facts of
`research.md` §8 before any edit.

## Requirements

- **REQ-BARS-001** — two default inventories under stable ids
  (`research.md` §2: toolbar, 26 entries; §3: menu, 18 entries);
  nothing stored = exactly these, both panes alike.
- **REQ-BARS-002** — the tool bar shows the stored entries in the
  stored order, both panes; an unknown stored id is dropped without an
  error; a never-seen entry lands after its default predecessor (or
  first when nothing before it is shown).
- **REQ-BARS-003** — right-click on a tool bar offers "Customize tool
  bar…": a small dialog (shown list in order, hidden list beside,
  Up/Down, take out/put back, Restore defaults, OK/Cancel); OK applies
  to both panes at once and stores; Cancel changes nothing.
- **REQ-BARS-004** — "Restore defaults" clears both stored choices and
  the defaults come back everywhere.
- **REQ-BARS-005** — a hidden button's command still works from the
  menu bar, the key row and its shortcut, and keeps following the
  active pane's state.
- **REQ-BARS-006** — the context menu (rows and empty space alike)
  shows the stored entries in the stored order; "Copy to clipboard"
  moves and hides as one entry, its three text copies unchanged; the
  unknown/never-seen rules apply as to the tool bar.
- **REQ-BARS-007** — `fillContextMenu` stays the complete 18-entry
  default filler whatever is stored (the palette's gathering source);
  a hidden menu command still runs from the menu bar and its key.
- **REQ-BARS-008** — the resolved menu ends with a separator and
  "Customize context menu…" (chrome: named by no inventory, stored in
  no choice, absent from the complete filler); it opens the dialog for
  the menu.
- **REQ-BARS-009** — the choices are remembered between starts; a
  store without the keys is the defaults; nothing asks or warns.
- **REQ-BARS-010** — a View-menu checkable "Function-key row" hides
  and shows the row's eight buttons as one group, remembered; the
  command line and the version label keep their places; the buttons
  are not customized one by one.

## Acceptance criteria

Eleven, Given-When-Then in `acceptance.md` §D; plan.md §H maps each to
its slot and milestone.

| AC | Requirement | Test (program) |
|---|---|---|
| AC-001 | 001 | `theDefaultsMatchTheInventory` (mainwindow) |
| AC-002 | 002 | `theToolBarFollowsTheStoredChoice` (panewidget), `theRealToolBarFollowsTheStoredChoice` (mainwindow) |
| AC-003 | 002 | `anUnknownStoredIdIsIgnoredWithoutAnError`, `aNeverSeenEntryJoinsAfterItsDefaultNeighbour` (panewidget) |
| AC-004 | 003 | `theToolBarMenuOffersCustomize` (panewidget), `theCustomizeDialogEditsTheChoiceAndStoresIt` (mainwindow) |
| AC-005 | 004 | `restoreDefaultsBringsTheDefaultSetBack` (mainwindow) |
| AC-006 | 005 | `aHiddenButtonStillWorksFromTheMenuAndItsKey` (mainwindow) |
| AC-007 | 006 | `theShownMenuFollowsTheStoredChoice` (panewidget), `theRealContextMenuFollowsTheStoredChoice` (mainwindow) |
| AC-008 | 007 | `theCompleteMenuIgnoresTheStoredChoice` (panewidget), `aHiddenMenuCommandStillWorksAndTheCompleteMenuIsWhole` (mainwindow) |
| AC-009 | 008 | `theShownMenuEndsWithItsCustomizeEntry` (panewidget) |
| AC-010 | 009 | `theChoicesSurviveARestartAndAnOldStoreReadsAsDefaults` (mainwindow) |
| AC-011 | 010 | `theFunctionKeyRowCanBeHiddenAndIsRemembered` (mainwindow) |

Expected totals (the deltas are the claim; absolutes re-measured at
M0 on the merged `main`): `test_panewidget` +7 slots (Totals 48 -> 55
on the baseline measured 2026-12-05), `test_mainwindow` +9 slots
(Totals 52 -> 61); the suite green, no other program changed by this
SPEC.

## Files to modify

- `[CREATE] src/app/CustomizeDialog.{h,cpp}` — the two-list dialog
  (shown/hidden, Up/Down, take out/put back, Restore defaults,
  OK/Cancel)
- `[MODIFY] src/panels/PaneWidget.{h,cpp}` — `Item` (id + kind),
  `resolveOrder` (the one rule), the toolbar assembly by ids, the
  `barId` seam, `fillShownContextMenu`, `fillToolBarMenu`, the pinned
  door entry
- `[MODIFY] src/app/MainWindow.{h,cpp}` — the two inventories, the
  dialog's ownership and wiring, the View-menu key-row entry
- `[MODIFY] src/app/Settings.{h,cpp}` — `toolbar/buttons`,
  `contextmenu/items`, `keyrow/visible`
- `[MODIFY] CMakeLists.txt`, `tests/panewidget.cpp`,
  `tests/mainwindow.cpp`

Not modified: `FileView.{h,cpp}`, `Theme.cpp`, `resources/` (no new
icon), `src/ops`, `src/tools`, `src/viewer`, `README.md` (sync phase).

## Decisions taken on recommended defaults (owner may overrule)

- One stored toolbar choice for both panes; the empty space shares the
  file list's menu (`plan.md` §C).
- The dialog opens from a right-click on the tool bar and from the
  context menu's pinned last entry; no drag-to-reorder — buttons move
  entries (`plan.md` §D).
- A never-seen entry is placed after its default predecessor, not
  appended at the end (`plan.md` §D).
- Keys written at OK / at Restore defaults, not at quit; a missing key
  is the defaults (`plan.md` §E).
- The key row is in this SPEC as hide-or-show of the eight buttons
  only (`plan.md` §F).

## Exclusions

The key row's buttons one by one; hiding a whole tool bar; the menu
bar's own entries and shortcuts (SETTINGS-001); the tab bar
(TABS-001); the submenu's three entries one by one; the palette and
what it lists; drag-to-reorder; per-pane choices; a separate
empty-space menu; importing and exporting a layout.
