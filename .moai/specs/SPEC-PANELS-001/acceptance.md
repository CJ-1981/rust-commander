# SPEC-PANELS-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Eight criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by thirteen new tests, all in `tests/mainwindow.cpp`. Every
test is named in its criterion's row.

All commands run from the repository root (the branch of `plan.md` §K),
on the offscreen platform:

`QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow`

Before-count, measured 2026-12-05 (offscreen, binaries built 15:29 from
`src` at `e900de2`, the tree of HEAD `5316d24`): `test_mainwindow`
`Totals: 52 passed, 0 failed, 0 skipped` (50 test slots plus QtTest's
`initTestCase()` and `cleanupTestCase()`). The run re-measures before
the first edit — `SPEC-THUMB-001`, `SPEC-TABS-001` and `SPEC-COLS-001`
add slots to this program first (`plan.md` §0) — and every total below
is judged as **before + 13 new**: `Totals: 65 passed, 0 failed,
0 skipped` on today's baseline. `test_panewidget` is unchanged by this
SPEC: `Totals: 48 passed` as measured today. The suite stands at 18
programs today and stays 18 here (`CMakeLists.txt` untouched).

Scope check for this SPEC (equals `plan.md` §D; nothing under
`src/panels`, `src/ops`, `src/tools`, `src/viewer`, `resources/` or
`CMakeLists.txt` appears):

`git diff --name-only -- src tests CMakeLists.txt resources`

Keys in the scenarios are spelled "the Second pane key": the tests read
it from the action (`actions().secondPane->shortcuts()`, the shape of
`compareWaitsForItsKey`, `tests/mainwindow.cpp:492-499`), so the owner's
choice of key does not touch them (`plan.md` §B-2).

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `theSecondPaneHidesAndTheActivePaneStays`: the fixture window, the right pane made active by a click, the splitter sized `{200, 900}`. `theSecondPaneHasItsKey`: the plain fixture | the Second pane command is triggered; in the second test the action's shortcut is read and pressed through `pressSequence`, and `stackPanes`' shortcuts are read | the left pane is hidden (`isVisible()` false), the right pane is shown and fills the splitter, is still the active pane with the keyboard, its folder and `tabPaths()` are unchanged, and `Settings::hiddenPane()` is already `0` while the window stands open. The key test: the first shortcut is `Ctrl+Shift+U`, the press toggles the command, and `stackPanes` carries no key | REQ-PANELS-001 |
| AC-002 | `bringingTheSecondPaneBackRestoresTheDividerItHad`: sizes `{200, 900}` set, the command triggered once (the left pane hidden) | the command is triggered again | both panes are visible again in their places, the divider is back at the `{200, 900}` ratio within the checker's 2 px tolerance, the right pane is still the active one, and `Settings::hiddenPane()` is `-1` | REQ-PANELS-002 |
| AC-003 | `theHiddenPaneKeepsItsTabsAndStillReceivesTheCopies`: the right pane with a second tab added, then hidden | `F5` is pressed on a selection in the shown left pane; then the command brings the right pane back and it settles | through the hiding, the right pane's `tabPaths()` never change; after `F5` the selected file exists in the hidden pane's folder (a copy; the original still there); after bring-back and settle the right pane's shown folder lists the copy | REQ-PANELS-001, REQ-PANELS-006 |
| AC-004 | `theSinglePaneChoiceIsRememberedBetweenStarts`: the store set by hand (`Settings::setHiddenPane(0)`), tabs saved for both panes; a second `MainWindow` is built and closed. `anOldStoreStartsSideBySideWithBothPanes`: the plain fixture — a store with no layout key beyond today's | the window is built; in the first test the window is closed and the store read | the left pane is hidden, the right pane shown and the active one with the keyboard; both panes' `tabPaths()` are as saved; after the close, `Settings::tabPaths(0)` and `(1)` both still carry the saved tabs (a single-panel start saves both panes at quit, as always). The old store: both panes visible, the splitter `Qt::Horizontal`, nothing asked | REQ-PANELS-003 |
| AC-005 | `stackedPutsOneUnderTheOtherAndBackKeepsThePanes`: sizes `{900, 200}`, a mark set in the active pane. `theDividerDoubleClickGivesEqualSizesStacked`: stacked, the splitter tall | `a.stackPanes` is triggered; then triggered again; in the second test `QTest::mouseDClick(splitter->handle(1), ...)` | after the first trigger the orientation is `Qt::Vertical`, both panes visible one under the other, both folders, the active pane and the mark unchanged; after the second, `Qt::Horizontal` again with the `{900, 200}` ratio of before the flip (the per-orientation capture). The double-click: equal heights within 1 px | REQ-PANELS-004, REQ-PANELS-005 |
| AC-006 | `theStackedChoiceAndItsDividerAreRememberedBetweenStarts`: the store set to stacked by hand, a first window sizes the vertical pair and closes; a second `MainWindow` is built. `theStoreKeepsTheTwoPaneDividerWhileOnePaneIsHidden`: sizes `{300, 800}`, hide the right pane, `close()`; the probe of `tabsAndDividerAreSavedOnClosing` (`:699-710`) reads the store | the second window's layout is read; the probe restores `layout/divider` into a two-widget checker `QSplitter` | the second window starts stacked (`Qt::Vertical`), both panes visible, the vertical ratio of the first window kept. The checker: the `{300, 800}` ratio — the stored divider is the two-pane one, not the state of the hidden pair | REQ-PANELS-003, REQ-PANELS-005 |
| AC-007 | `paneCommandsActTheSameStacked`: the panes stacked, a selection in the active pane. `swappingInASinglePanelBringsTheOtherPaneIn`: the right pane hidden | in the first test `F5`, `F7`, and `a.swapPanes` are used; in the second `a.swapPanes` is triggered | stacked: `F5` copies into the other pane's folder, `F7` makes a folder in the active pane, the swap exchanges the panes (the widget order flips, each pane keeps its folder), and the function-key row's buttons still follow the active pane's enabled state. Single panel: the left pane hides, the right pane is shown with its own folder and tabs, and `Settings::hiddenPane()` flipped to `1` | REQ-PANELS-006 |
| AC-008 | `applyingAWorkspaceChangesNoLayout`: the window stacked with the right pane hidden, a workspace saved over both panes' tabs, both panes moved to other folders since | the workspace's menu entry is triggered | both `tabStates()` are replaced by the stored lists exactly as `applyingAWorkspaceReplacesBothPanesInOneStep` asserts today, and nothing else moved: the orientation is still `Qt::Vertical`, the right pane still hidden, the divider member unchanged, and the store holds no workspace layout key beside the two tab lists | REQ-PANELS-007 |

## §D.1 Edge Cases

- **AC-001** pins the "the panel being worked in stays" rule on the
  non-default active pane (the right one), so the test cannot pass by
  the constructor's left-is-active default.
- **AC-002** pins the divider with a deliberately uneven `{200, 900}`,
  not with equal halves a lazy restore would also satisfy.
- **AC-003** is the hidden-pane contract in both directions: nothing
  of the hidden pane decays, and the hidden pane is still a lawful
  target of the pane commands (the transfer is verified on disk, not
  only through the API).
- **AC-004** is the migration: a store without the two new keys starts
  exactly as today; and a single-panel start still saves *both* panes'
  tabs at quit — the hidden pane's state is never dropped from the
  restart.
- **AC-005** pins the flip-back with an uneven side-by-side divider, so
  the per-orientation capture is proven to be per-orientation.
- **AC-006** is the quit-in-single case: the stored divider is read
  through the same probe window the existing divider test uses, so the
  format is proven unchanged, and a two-pane start lands where two
  panes were.
- **AC-007**, second test, pins the recommended decision of `plan.md`
  §B-1; if the owner takes the alternative, this one row changes and
  nothing else.

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-002, AC-003, AC-004, AC-006 — the hide, the bring-back, the hidden pane's integrity, both restarts |
| Should | AC-005, AC-007, AC-008 — the stacked layout's equaliser, the same-behaviour guarantee, the workspace boundary |

A failure in a Must row blocks the run phase; a Should row may be
reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-PANELS-001 | 001, 003 | mainwindow |
| REQ-PANELS-002 | 002 | mainwindow |
| REQ-PANELS-003 | 004, 006 | mainwindow |
| REQ-PANELS-004 | 005 | mainwindow |
| REQ-PANELS-005 | 005, 006 | mainwindow |
| REQ-PANELS-006 | 003, 007 | mainwindow |
| REQ-PANELS-007 | 008 | mainwindow |

Every requirement has at least one criterion and every criterion maps
to one requirement or more; no criterion is unbacked.

## §D.4 Indirect Verification

- **The View-menu entries.** AC-001 and AC-005 trigger the actions
  through the `Actions` struct; the menu placement (after Swap panes,
  before the Theme submenu, `plan.md` §D) is checked by review and by
  the suite passing with the menu built — no existing test pins the
  View menu's shape, so none is added.
- **The `Ctrl+Shift+U` key on macOS** arrives as Cmd+Shift+U there;
  the test presses through `pressSequence` as every key test does, and
  the person's one look on macOS at M4 confirms the menu bar shows it
  (recorded in `progress.md` §E.3, as the house does for
  platform-only looks).
- **The real drag of the vertical divider** (smoothness, the handle's
  look in each scheme): a person drags it once on macOS at M4; the
  tests cover the double-click and the stored sizes, which is what the
  app owns — the drag itself is `QSplitter`'s.
- **`README.md` rows** (sync phase): the two-panes sentence grows the
  single panel and the stacked layout, and the keyboard reference
  gains `Ctrl+Shift+U`.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §D.
- `test_mainwindow` before + 13 (`Totals: 65 passed, 0 failed,
  0 skipped` on the measured baseline of 52; the absolute re-measured
  at M0), `test_panewidget` unchanged from M0's re-measurement, the
  suite green (`RC_TEST_TRASH=1 ctest`, 120 s timeout).
- `test_mainwindow` run five times in a row without a failure (it has
  waits: listings, settles).
- Every `@MX` tag of `plan.md` §J is present, and no tag names a line
  that no longer exists.
- `git status --porcelain` shows exactly the files of `plan.md` §D
  plus `progress.md`; `git diff --stat -- src/panels` is empty
  (`PaneWidget` untouched is a claim this SPEC can prove).

## §D.6 Definition of Done

- [ ] All Must criteria pass; every Should failure is reported in
      `progress.md` §E with its reason.
- [ ] Totals are before + 13 as in the head of this file; the suite is
      green; `test_panewidget` unchanged.
- [ ] M0's probe results (the five Qt facts, the restore order) are
      written in `progress.md`, whatever they were.
- [ ] The macOS hand look (the menu bar's two entries, the key, the
      vertical divider dragged once) is recorded.
- [ ] `README.md` rows (sync phase): the layout sentence and the
      keyboard reference.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's "Window and panels" row gains
      "single-panel layout, stacked layout" (the header drag stays a
      gap — `plan.md` §B-5).
