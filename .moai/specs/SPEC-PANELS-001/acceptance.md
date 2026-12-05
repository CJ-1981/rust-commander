# SPEC-PANELS-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Nine criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by fifteen new tests, all in `tests/mainwindow.cpp`. Every
test is named in its criterion's row.

All commands run from the repository root (the branch of `plan.md` §K),
on the offscreen platform:

`QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow`

Before-count, re-measured 2026-12-05 on today's `main` (`6717231`,
offscreen, the binaries of `build/bin`): `test_mainwindow`
`Totals: 58 passed, 0 failed, 0 skipped`. The counting rule
(`plan.md` §E, stated once there): `Totals` counts each executed test
function once, plus the executed `initTestCase()`, plus a
`cleanupTestCase()` that QtTest runs and counts **whether or not the
class declares it** (neither test class here declares it; the
binaries print its `PASS` line) — the per-test `init()` fixture is
never counted. This file declares 58 slots (`initTestCase`, `init`,
56 test functions), so 56 + 2 = 58. (The first draft's 52, measured at
`e900de2`, was 50 test functions + the same two; the audit's "51 + 1"
correction was itself wrong and is not followed.) The run re-measures
before the first edit — THUMB-001 appends to this program first
(`plan.md` §0) — and every total below is judged as **before + 15
new**: `Totals: 73 passed, 0 failed, 0 skipped` on today's baseline.
`test_panewidget` is unchanged by this SPEC: `Totals: 66 passed` as
measured today (declares 65: `initTestCase` + 64 test functions). The
suite stands at 18 programs today and stays 18 here (`CMakeLists.txt`
untouched).

Scope check for this SPEC (equals `plan.md` §D; nothing under
`src/panels`, `src/ops`, `src/tools`, `src/viewer`, `resources/` or
`CMakeLists.txt` appears):

`git diff --name-only -- src tests CMakeLists.txt resources`

Keys in the scenarios are spelled "the Second pane key": the tests read
it from the action (`actions().secondPane->shortcuts()`, the shape of
`compareWaitsForItsKey`, `tests/mainwindow.cpp:506-513`), so the owner's
choice of key does not touch them (`plan.md` §B-2).

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `theSecondPaneHidesAndTheActivePaneStays`: the fixture window, the right pane made active by a click, the splitter sized `{200, 900}`. `theSecondPaneHasItsKey`: the plain fixture | the Second pane command is triggered; in the second test the action's shortcut is read and pressed through `pressSequence`, and `stackPanes`' shortcuts are read | the left pane is hidden (`isVisible()` false), the right pane is shown and fills the splitter, is still the active pane with the keyboard, its folder and `tabPaths()` are unchanged, and `Settings::hiddenPane()` is already `0` while the window stands open. The key test: the first shortcut is `Ctrl+Shift+U`, the press toggles the command, and `stackPanes` carries no key | REQ-PANELS-001 |
| AC-002 | `bringingTheSecondPaneBackRestoresTheDividerItHad`: sizes `{200, 900}` set, the command triggered once (the left pane hidden) | the command is triggered again | both panes are visible again in their places, the divider is back at the `{200, 900}` ratio within the checker's 2 px tolerance, the right pane is still the active one, and `Settings::hiddenPane()` is `-1` | REQ-PANELS-002 |
| AC-003 | `theHiddenPaneKeepsItsTabsAndStillReceivesTheCopies`: the right pane with a second tab added, then hidden; then both panes moved to the same folder, the right still hidden | `F5` is pressed on a selection in the shown left pane; then `F6` on a selection moves one; then `F5` again with both panes on the same folder; then the command brings the right pane back and it settles | through the hiding, the right pane's `tabPaths()` never change; after `F5` the selected file exists in the hidden pane's folder (a copy; the original still there); the `F6` selection is gone from the shown pane and exists in the hidden pane's folder only; the same-folder `F5` copies nothing and the scripted dialogs' `told` list carries the same-folder notice (`transfer`, `MainWindow.cpp:857-859`); after bring-back and settle the right pane's shown folder lists the copy | REQ-PANELS-001, REQ-PANELS-006 |
| AC-004 | `theSinglePaneChoiceIsRememberedBetweenStarts`: the store set by hand (`Settings::setHiddenPane(0)`), tabs saved for both panes; a second `MainWindow` is built and closed. `anOldStoreStartsSideBySideWithBothPanes`: the plain fixture — a store with no layout key beyond today's | the window is built; in the first test the window is closed and the store read | the left pane is hidden, the right pane shown, and the active pane's file list **is the focus widget** (the start path of the shown-pane rule, `plan.md` §H-3); both panes' `tabPaths()` are as saved; after the close, `Settings::tabPaths(0)` and `(1)` both still carry the saved tabs (a single-panel start saves both panes at quit, as always). The old store: both panes visible, the splitter `Qt::Horizontal`, nothing asked | REQ-PANELS-003 |
| AC-005 | `stackedPutsOneUnderTheOtherAndBackKeepsThePanes`: sizes `{900, 200}`, a mark set in the active pane. `theDividerDoubleClickGivesEqualSizesStacked`: stacked, the splitter tall. `hideFlipShowFlipBackKeepsBothDividers`: sizes `{200, 900}` | `a.stackPanes` is triggered; then triggered again; in the second test `QTest::mouseDClick(splitter->handle(1), ...)`; in the third, the combined sequence — hide the right pane, flip, bring it back, drag the vertical pair to `{300, 800}`, flip back, flip stacked again | after the first trigger the orientation is `Qt::Vertical`, both panes visible one under the other, both folders, the active pane and the mark unchanged; after the second, `Qt::Horizontal` again with the `{900, 200}` ratio of before the flip (the per-orientation capture). The double-click: equal heights within 1 px. The sequence: the hidden pane stays hidden through the flip, comes back with both panes visible in vertical, and after the two further flips the horizontal ratio is `{200, 900}` and the vertical ratio `{300, 800}` — each orientation's divider is its own (within the checker's 2 px tolerance) | REQ-PANELS-004, REQ-PANELS-005 |
| AC-006 | `theStackedChoiceAndItsDividerAreRememberedBetweenStarts`: the store set to stacked by hand, a first window sizes the vertical pair and closes; a second `MainWindow` is built. `theStoreKeepsTheTwoPaneDividerWhileOnePaneIsHidden`: sizes `{300, 800}`, hide the right pane, `close()`; the probe of `tabsAndDividerAreSavedOnClosing` (`:713-727`) reads the store | the second window's layout is read; the probe restores `layout/divider` into a two-widget checker `QSplitter` | the second window starts stacked (`Qt::Vertical`), both panes visible, the vertical ratio of the first window kept. The checker: the `{300, 800}` ratio — the stored divider is the two-pane one, not the state of the hidden pair | REQ-PANELS-003, REQ-PANELS-005 |
| AC-007 | `paneCommandsActTheSameStacked`: the panes stacked, a selection in the active pane. `swappingInASinglePanelBringsTheOtherPaneIn`: the right pane hidden | in the first test `F5`, `F7`, and `a.swapPanes` are used; in the second `a.swapPanes` is triggered | stacked: `F5` copies into the other pane's folder, `F7` makes a folder in the active pane, the swap exchanges the panes (the widget order flips, each pane keeps its folder), and the function-key row's buttons still follow the active pane's enabled state. Single panel: the left pane hides, the right pane is shown with its own folder and tabs, `Settings::hiddenPane()` flipped to `1`, and **the right pane is the active pane whose file list is the focus widget** (the swap path of the shown-pane rule, `plan.md` §H-3) | REQ-PANELS-006 |
| AC-008 | `applyingAWorkspaceChangesNoLayout`: the window one panel shown — stacked with the right pane hidden — a workspace saved over both panes' tabs, both panes moved to other folders since | the workspace's menu entry is triggered | both `tabStates()` are replaced by the stored lists exactly as `applyingAWorkspaceReplacesBothPanesInOneStep` asserts today, and nothing else moved: the orientation is still `Qt::Vertical`, the right pane still hidden, the active pane and the divider member unchanged, and the store holds no workspace layout key beside the two tab lists | REQ-PANELS-007 |
| AC-009 | `tabWithOnePanelShownStaysWhereItIs`: the right pane hidden, the left pane active | Tab is pressed through the window, then Shift+Tab (the filter's forwarding road, `MainWindow.cpp:1088-1094`) | nothing moves: the left pane is still the active pane, its file list is still the focus widget, the right pane is still hidden, and `Settings::hiddenPane()` is still `0` — Tab with one panel shown does nothing (`plan.md` §C-7's rule and its reason) | REQ-PANELS-006 |

## §D.1 Edge Cases

- **AC-001** pins the "the panel being worked in stays" rule on the
  non-default active pane (the right one), so the test cannot pass by
  the constructor's left-is-active default.
- **AC-002** pins the divider with a deliberately uneven `{200, 900}`,
  not with equal halves a lazy restore would also satisfy.
- **AC-003** is the hidden-pane contract in both directions: nothing
  of the hidden pane decays, and the hidden pane is still a lawful
  target of the pane commands (the transfer is verified on disk, not
  only through the API). It pins both halves of the transfer path —
  `F5` copy and its `F6` move twin — and the same-folder guard: with
  both panes on one folder and one hidden, the command does what it
  does today (`transfer`'s notice, `MainWindow.cpp:857-859`), it is
  not suppressed for the hidden case.
- **AC-004** is the migration: a store without the two new keys starts
  exactly as today; and a single-panel start still saves *both* panes'
  tabs at quit — the hidden pane's state is never dropped from the
  restart.
- **AC-005** pins the flip-back with an uneven side-by-side divider, so
  the per-orientation capture is proven to be per-orientation; its
  third test walks hide → flip → show → flip back, which exercises the
  capture guards (a position is captured only while both panes are
  shown — the flip with a pane hidden captures nothing) and proves
  each orientation's member comes back its own through the combined
  sequence (`plan.md` §C-3, §C-4).
- **AC-006** is the quit-in-single case: the stored divider is read
  through the same probe window the existing divider test uses, so the
  format is proven unchanged, and a two-pane start lands where two
  panes were.
- **AC-007**, second test, pins the recommended decision of `plan.md`
  §B-1 **and** the swap path of the shown-pane rule (the incoming pane
  active with the focus widget); if the owner takes the alternative,
  this one row changes and nothing else.
- **AC-009** pins the Tab path of the shown-pane rule: Tab with one
  panel shown does nothing (`plan.md` §C-7 records why this and not
  "bring the hidden pane in"); if the owner prefers the alternative,
  this one row changes and nothing else.
- **Stated, not tested** — two states the suite cannot reach offscreen:
  a drag and drop released over the hidden pane has no target there (a
  hidden pane has no area; the drop lands on the shown pane or the
  window's dead space — `plan.md` §H-10); and the stacked layout's
  higher minimum height with a small window meeting a stored divider,
  which the M0 probe observes once (`plan.md` §H-11, Qt fact 6).

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-002, AC-003, AC-004, AC-006, AC-009 — the hide, the bring-back, the hidden pane's integrity, both restarts, the Tab path of the shown-pane rule |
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
| REQ-PANELS-006 | 003, 007, 009 | mainwindow |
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
- `test_mainwindow` before + 15 (`Totals: 73 passed, 0 failed,
  0 skipped` on the measured baseline of 58; the absolute re-measured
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
- [ ] Totals are before + 15 as in the head of this file; the suite is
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
