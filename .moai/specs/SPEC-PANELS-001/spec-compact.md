# SPEC-PANELS-001 — Compact (for the run phase)

Single panel and stacked layout. Tier M, `depends_on: SPEC-THUMB-001,
SPEC-TABS-001, SPEC-COLS-001` — TABS-001 and COLS-001 are merged, so
THUMB-001's merge is the one gate; the run re-reads every cited line
first (plan.md §0, §H-2) and re-measures the baselines. M0 probes the
six Qt facts before any edit (plan.md §F, research.md §10). Full form:
`spec.md`, `plan.md`, `acceptance.md`.

## Requirements

- **REQ-PANELS-001** — the Second pane command hides the pane that is
  *not* active and keeps the worked-in pane as it is; the hidden pane
  keeps its tabs, folder and marks; the choice is written to the store
  at once.
- **REQ-PANELS-002** — the same command brings the hidden pane back
  where it was with the divider of the layout then in force; the
  worked-in pane stays active; written at once.
- **REQ-PANELS-003** — which pane (if any) is hidden is remembered
  between starts; a start in single-panel mode shows the saved pair
  with that one hidden and makes the shown pane active with the
  keyboard, and still saves both panes' tabs at quit; a store without
  the key starts with both panes.
- **REQ-PANELS-004** — the One under the other command lays the panes
  out vertically and back, keeping both panes' state, the active pane
  and every mark; each orientation gets back the divider it had;
  written at once.
- **REQ-PANELS-005** — the divider works the same in both layouts:
  draggable, and a double-click gives equal room in either; each
  orientation keeps its own divider position, captured only while
  both panes are shown; the divider of the layout quit in is
  remembered; while a pane is hidden the stored divider stays the
  two-pane one.
- **REQ-PANELS-006** — every pane command acts the same in every
  layout: F5/F6 fill the other pane even hidden; the key row, the
  shortcuts and the active-pane rule unchanged. One rule everywhere:
  the active pane is always a shown pane — Tab with one panel shown
  does nothing, and Swap in a single panel brings the hidden pane in
  as the active pane (`plan.md` §B-1, §C-7, the recommended
  decisions).
- **REQ-PANELS-007** — applying a workspace changes no layout, and a
  workspace stores no layout (`plan.md` §B-4).

## Acceptance criteria

Nine, Given-When-Then in `acceptance.md` §D; `plan.md` §E maps each
to its slots and milestone.

| AC | Requirement | Test (mainwindow) |
|---|---|---|
| AC-001 | 001 | `theSecondPaneHidesAndTheActivePaneStays`, `theSecondPaneHasItsKey` |
| AC-002 | 002 | `bringingTheSecondPaneBackRestoresTheDividerItHad` |
| AC-003 | 001, 006 | `theHiddenPaneKeepsItsTabsAndStillReceivesTheCopies` |
| AC-004 | 003 | `theSinglePaneChoiceIsRememberedBetweenStarts`, `anOldStoreStartsSideBySideWithBothPanes` |
| AC-005 | 004, 005 | `stackedPutsOneUnderTheOtherAndBackKeepsThePanes`, `theDividerDoubleClickGivesEqualSizesStacked`, `hideFlipShowFlipBackKeepsBothDividers` |
| AC-006 | 003, 005 | `theStackedChoiceAndItsDividerAreRememberedBetweenStarts`, `theStoreKeepsTheTwoPaneDividerWhileOnePaneIsHidden` |
| AC-007 | 006 | `paneCommandsActTheSameStacked`, `swappingInASinglePanelBringsTheOtherPaneIn` |
| AC-008 | 007 | `applyingAWorkspaceChangesNoLayout` |
| AC-009 | 006 | `tabWithOnePanelShownStaysWhereItIs` |

Expected totals (the delta is the claim; absolutes re-measured at M0):
`test_mainwindow` +15 test functions → `Totals: 73 passed, 0 failed,
0 skipped` (measured before on 2026-12-05 on today's `main`: 58);
`test_panewidget` 66 unchanged; the suite 18 of 18 (no new program).
Counting rule: `Totals` = test functions + `initTestCase()` + the
framework's `cleanupTestCase()` (counted whether declared or not); the
per-test `init()` is never counted (`plan.md` §E).

## Files to modify

- `[MODIFY] src/app/Settings.h`, `src/app/Settings.cpp` —
  `stackedLayout()` / `hiddenPane()` accessor pairs beside
  `saveLayout`/`restoreLayout`.
- `[MODIFY] src/app/MainWindow.h`, `src/app/MainWindow.cpp` — two
  checkable View-menu commands (no icons, the `a.operations` way), the
  two handlers, the per-orientation divider captures, the
  constructor's layout restore, the swap by pane identity, the
  `closeEvent` divider guard.
- `[MODIFY] tests/mainwindow.cpp` — fifteen test functions.
- `README.md` in the sync phase. No new file, no new test program, no
  icon, no `CMakeLists.txt` change, **no `PaneWidget` change**.

## Decisions taken on recommended defaults (owner may overrule)

- Swap in a single panel brings the hidden pane in as the active pane
  (`plan.md` §B-1, §C-6); alternative: the visually-neutral reorder.
- Tab with one panel shown does nothing (`plan.md` §C-7); alternative:
  it brings the hidden pane in.
- Second pane key `Ctrl+Shift+U`; alternatives `F12` or none
  (`plan.md` §B-2). One under the other: no key; alternative
  `Ctrl+Shift+B` (`plan.md` §B-3). Tests read the key from the action.
- Workspaces stay tabs-only: applying one changes no layout, and
  `Workspace` gains no layout fields (`plan.md` §B-4).
- The brief's header drag is out of this SPEC — it belongs beside
  `SPEC-TABS-001`'s drag machinery (`plan.md` §B-5).

## Exclusions

The header drag; a third pane (the splitter is left preview-ready:
panes by name, never by index — `research.md` §7); layout presets;
per-workspace layout; remembering both dividers across a restart; key
row buttons; hiding the active pane; the panes' insides (their own
tree splitter, tabs, columns, view switches); everything of TABS-001,
THUMB-001, COLS-001 and PREVIEW-001.
