# SPEC-TABS-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: the first item of
  `.moai/plans/roadmap.md` with neither a SPEC folder nor an "In
  progress" row (stage A merged or in run; every stage B item taken;
  WORK-001 committed). The row was added and committed first (`cce646d`).
- **Tier:** M — the roadmap's own sizing and the owner's decision at
  the plan review. **The file count is over the Tier L line** (the table
  of `spec-workflow.md`: L is more than 15 files): `plan.md` §L lists
  eighteen files, nineteen with `README.md` (fifteen in `plan.md` §L
  proper and three test files). The line count is not
  (about 450 source lines against L's 1000). Two drafts of these
  documents said "fourteen files" and then "Tier M by the rule", and a
  third said sixteen: all three counted a `{h,cpp}` pair as one file
  (plan audit 1, D1) or left the test files out (audit 2, N-1). The
  owner keeps M as a recorded choice, and is told so.
- **Route:** A (main-direct, late-branch). Nothing created at plan time.
- **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by requirement).
- **Interview:** skipped. Clarity 8/10 — the brief names the behaviours
  and the files (`plan/context-discovery.md`, "Skip conditions": five or
  more technical keywords). Consequence: **every decision in `spec.md`
  and `plan.md` is the orchestrator's recommendation, put to the owner
  for the first time at the plan review.** No `interview.md`.
- **Design direction:** skipped. No `.moai/design/system.md` exists; the
  look is the style sheet in `src/app/Theme.cpp`. One new visual state
  (a tab under a drag) reuses the hover colour; two Lucide icons join the
  37 shipped.
- **Research:** one read-only `Explore` pass (61 tool calls), written to
  `research.md` by the orchestrator. Read at `main` `cce646d`.
- **Baseline** (measured 2026-12-05 at `cce646d`, `cmake --build build`
  then `ctest --test-dir build --timeout 120`, offscreen): `17/17` in
  20.5 s; `test_panewidget` `Totals: 44 passed, 0 failed`;
  `test_mainwindow` `42 passed, 0 failed`; `test_fileview`
  `18 passed, 0 failed`. Expected after the run: 61 / 45 / 19 (+17, +3,
  +1; sixteen criteria over 21 tests, AC-001 to AC-016), suite 17/17 — re-measured at
  the start of the run, because the branches below add tests first.
- **Other SPECs in flight, and why the run waits**
  (`plan.md` §0, `research.md` §8):
  - `SPEC-WORK-001` is committed on `WT-work-spaces` (`127ae9a`), not
    merged to `main`. It adds `TabState`, `tabStates()` and
    `setTabStates()` to `PaneWidget` — the API this SPEC builds beside.
  - `SPEC-SESS-001` is a draft in that worktree. It sets the stored shape
    the two ticks follow (`plan.md` §E).
  - `SPEC-THUMB-001` is running on `WT-thumb-images`, uncommitted. It
    rewrites `FileView::updateDropRow` and `startDrag`, next to the
    helper this SPEC extracts (`plan.md` §G.3).
- **Phase 1 — SKIP.** No worktree, no branch.
- **Phase 4 mode selection — solo (`serial`).** One implementer, M0 to
  M7 (`plan.md` §I). Recommended invocation: `/moai run SPEC-TABS-001
  --solo`, from a `main` that has the three SPECs above.
- **Naming:** `SPEC-TABS-001`, the roadmap's proposed ID. Requirements
  `REQ-TABS-001..007` (the `REQ-TABS-` prefix is unused: no other SPEC
  folder carries it).
- **Artifact set:** `spec.md` (0.2.0), `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (skipped), no `tasks.md` (written by the run).
- **`[NEEDS CLARIFICATION]` markers:** none in the documents. One topic
  is open by design and is settled by a probe, not by a question: the
  drag-out of a movable `QTabBar` that REQ-007 rests on (`plan.md` §J-1,
  M0).
- **Harness in this session:** the MoAI agent types (`manager-spec`,
  `plan-auditor`) are not available to this ZCode session; the
  orchestrator wrote the documents itself from one `Explore` research
  pass. The plan audit (Phase 11) runs as a `general-purpose` agent with
  the audit brief, or is reported as not run.
- **Plan review (Decision Point 1), 2026-12-05:** the owner chose
  *Proceed*, and confirmed as recommended: Tier M against the file
  count, a locked tab pinned to one folder (Back and Forward cut at the
  lock), all seven requirements with the probe (M0) before the drag
  work. The draft was committed before the review (`cfefec4`).
- **Phase 4 mode selection, re-stated:** solo. Tier L by file count was
  not chosen, so `manager-lead` is not the route; the milestones of
  `plan.md` §I are run by one implementer.
- **Corrections made by reading the tier table** (`spec-workflow.md`)
  before the audit, all the orchestrator's own: (1) the plan review's
  tier question told the owner that three milestones and ten files make
  a Tier L; the table says L is more than 15 files, and this SPEC has
  eighteen, so the owner's "keep M" is a choice against the file count,
  not in agreement with the table (the Tier bullet above says so);
  (2) the draft's plan named 0.75 as the pass mark; Tier M
  is **0.80**; (3) a Tier M SPEC carries **at most 16 acceptance
  criteria** — the draft had one per test, 23; they were grouped into
  sixteen over the same 21 tests, and no test was dropped.
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-TABS-001-review-1.md`, at HEAD `8185475`): **FAIL**, 0.94
  against the 0.80 a Tier M SPEC needs. The score clears the threshold;
  three findings carry the verdict. Run by a `general-purpose` agent
  from the `plan-auditor` definition (that agent type is not available
  in this session), so it is independent of the author but not the
  catalog's own auditor.
  - **D1 (major) — the file count.** Applied: plan, progress, `spec.md`
    HISTORY say eighteen files and that the count is over the L line
    (audit 2, N-1 found sixteen written there first).
  - **D2 (major) — the baseline "cannot be reproduced".** **Rebutted,
    not applied.** The auditor counted test functions and found
    `test_fileview` at 16; QtTest's `Totals` also counts
    `initTestCase()` and `cleanupTestCase()`, which the binary prints as
    PASS lines (checked after the audit: 16 + 2 = 18, 42 + 2 = 44,
    40 + 2 = 42). The figures are the measured ones.
  - **D3 (major) — `spec.md` §F had no `### Out of Scope — <topic>`
    headings.** Applied: four sub-headings.
  - **Minor, applied:** the Tabs gap row has six items, not five
    (`acceptance.md` §D.6); `Theme.cpp` is `:142-149` and
    `#paneMark[active]` is `:148`; Qt 6.5 is the minimum at
    `CMakeLists.txt:17` and 6.10.3 the tested version at
    `README.md:217`; the mainwindow `Fixture` is at `:92`; the hover
    tests use an interval of a few milliseconds (plan §J-8 said 0);
    SESS-001's key is `panes/<n>/tabNames` and it has no folder on
    `main` (D9), recorded in `plan.md` §E.
  - **Held under the audit:** every citation of `research.md`, §B and
    §G; the 7 / 16 / 21 counts and the traceability; the roadmap brief
    fully covered. The audit found `FileView` ignores a drag without
    urls (`dropIsPossible` `:245-248`, `event->ignore()` `:907-911`), so
    hazard J-5 is closed as verified, and that `setTabStates` adds to
    the bar directly, so the `insertTab` rework of §G.2 is required.
  - Applied on 2026-12-05 by the orchestrator and not re-audited yet.
  - **Commit note.** The findings went in over three commits because a
    script stopped twice on a mismatched line: `64656ce` carries only
    `spec.md` (D1 in HISTORY, D3), `6bb686e` only `plan.md` and
    `research.md` (D1, D5-D8, D9), and the third
    `acceptance.md` and this file (D2's rebut, D4).
- **Plan audit, iteration 2** (`.moai/reports/plan-audit/`\
  `SPEC-TABS-001-review-2.md`, at HEAD `b0cee6e`, delta-scoped):
  **FAIL**, 0.94. **D2 withdrawn** by the auditor: the three binaries
  print `initTestCase()` and `cleanupTestCase()` as PASS lines, and the
  measured 44 / 42 / 18 are right. D4-D9 and J-5 resolved. Three left,
  applied afterwards and not re-audited at the time of this line:
  - **N-1** — the documents said sixteen files; it is eighteen,
    nineteen with `README.md`.
  - **N-2** — a bullet of this file still said, in the present tense,
    that the SPEC "has fourteen" and "is Tier M by the rule". Rewritten.
  - **N-3** — `spec.md` §F had the four sub-headings as prose; now each
    has `-` bullets, the house form.
- **Plan audit, iteration 3** (`.moai/reports/plan-audit/`\
  `SPEC-TABS-001-review-3.md`, at HEAD `f7925be`, scoped to N-1 to N-3):
  **PASS**, 1.0 against the 0.80 a Tier M SPEC needs. N-1, N-2 and N-3
  resolved; D2 withdrawn; D4-D9 and J-5 resolved. Two optional findings
  stay open with no verdict weight: **D10** — code identifiers in the
  requirement layer of `spec.md` (a house-style point, left as written,
  because the requirements name the functions the tests call);
  **D11** — taken: M0's row in `plan.md` §I now names the left-side
  button layout.
- **Plan complete.** Three audit iterations; the auditor was a
  `general-purpose` agent working from the `plan-auditor` definition,
  not the catalog's own agent type. Reports 1 to 3 are in
  `.moai/reports/plan-audit/`.
- plan_complete_at: 2026-12-05T11:18:18Z
- plan_status: audit-ready

## E. Run-phase record

- **Baseline, re-measured 2026-12-05 in the `WT-tab-menus` worktree**
  (`cmake --build build`: no work to do; the binaries match the tree):
  suite **17/17**; `test_panewidget` **Totals: 48 passed, 0 failed**;
  `test_mainwindow` **51 passed, 0 failed**; `test_fileview` **18
  passed, 0 failed**. That is the 44 + 3 (WORK-001) and 42 + 7 + 2
  (WORK-001 + SESS-001) the plan expected; fileview unchanged at 18.
  Expected after M1-M3 of this SPEC: panewidget 48 -> 57 (+9),
  mainwindow 51 -> 54 (+3), fileview 18 unchanged, suite 17/17.

### M0 — the probe (2026-12-05)

A throwaway QtTest program outside the repo (`/tmp/rc-tabs-m0-probe/`),
13 checks, all passing, run on the offscreen platform against Qt 6.10.3.
Deleted after the record; nothing of it is committed.

**M0 probe for REQ-TABS-007: GO — the takeover from `mouseMoveEvent`
works and the bar stays healthy, provided the pressed tab is remembered
in `mousePressEvent` (`tabAt` answers -1 once the pointer is outside the
bar), and provided the release is sent to the bar after the drag. A real
`QDrag::exec` on the offscreen platform returns immediately (result 0,
IgnoreAction) — it does not hang, and it does not leave the bar stuck.**

- **(a) The takeover.** A movable `QTabBar` with three tabs: press on a
  tab, move the pointer outside the bar's rect, start the "drag" from
  `mouseMoveEvent` (the real `QDrag::exec` in one run, a recorded call in
  the others), then send the bar the `QMouseEvent` release. Findings:
  - `QTabBar::tabAt()` returns **-1** for a position outside the bar, so
    the drag-out has to carry the index remembered at `mousePressEvent`
    (the plan's `m_pressed` — confirmed necessary, not optional).
  - After the takeover — accepted shape, cancelled shape (leave through
    the bottom, nothing dropped), and two drags in a row — the bar is
    healthy: a following plain click still switches tabs, a following
    press-and-move still reorders, the tab count never changed, and no
    tab was left in a half-moved state beyond what the base itself did.
  - **The base does shift the dragged tab**: sweeping the pointer across
    the bar (tab 1 through tab 3) moved the dragged tab to the end
    (`beta, gamma, alpha`), and that order persisted after the release
    outside. Plan §J-2 stands: the drop has to find the tab by its
    button, and a cancelled drag leaves the tab where the bar put it.
  - The real `QDrag::exec(Qt::CopyAction | Qt::MoveAction)` called
    inside `mouseMoveEvent` on the offscreen platform **returned
    immediately** with `IgnoreAction` — no nested-loop hang, no stuck
    pressed state; click and reorder still worked after.
  - Not established offscreen: what a real drop on a real target does to
    the drag's own source (the offscreen platform has no native drag);
    the mouse-capture feel of the takeover (whether the cursor shows the
    drag pixmap). The plan's M7 hand check on macOS still owes that.
- **(b) FileView with a no-url mime: ignored.** A synthetic
  `QDragEnterEvent`, `QDragMoveEvent` and `QDropEvent` carrying a text
  mime plus the app's own source format but **no urls**, sent to a
  `FileView`'s viewport, came back **not accepted** in all three —
  `dropIsPossible` refuses, the view calls `event->ignore()`, and a drop
  that is ignored propagates to the parent. A tab drag (no urls) over
  the file list will reach `PaneWidget`. Plan §J-5 confirmed by
  experiment.
- **(c) Side buttons.** With the pane's own close button on
  `RightSide` (where `addTab` puts it today, `PaneWidget.cpp:688`) and a
  16×16 `QToolButton` set on `LeftSide` of the same tab: **both buttons
  sit inside the tab rect** (lock at the tab's left edge, close at the
  right edge; `tabRect().contains(button->geometry().center())` for
  both). `tabAt()` returns the tab's index for a press on either button;
  in a real pass the press goes to the **child widget** (`childAt()`
  answers the button), which is what the "×" relies on today. The
  `RightSide` scan of `closeButton()`'s clicked lambda still finds the
  right tab, including after a move of the tab (followed 1 -> 0).
- **(d) The storage shape (read from code).**
  `Settings::tabNames(int)` / `setTabNames` live under key
  **`panes/<n>/tabNames`**, a plain QStringList index-for-index beside
  `panes/<n>/tabs` (`Settings.cpp:139-147`, the SSOT anchor at `:134`).
  `MainWindow` restores per tab: a loop over `startFolders(pane)` calling
  `addTab(path)` per path and then `setTabTitle(index, names.at(index))`
  when a name exists (`MainWindow.cpp:162-179`); the close event writes
  `setTabPaths` and `setTabNames` (`MainWindow.cpp:1080-1083`).
  **`setTabStates` does NOT go through `addTab`**: it rebuilds
  `m_tabList` wholesale and then, under a `QSignalBlocker`, removes every
  bar tab and adds them back with direct `m_tabs->addTab(tabTitle(i))` +
  `setTabToolTip` + `setTabButton(i, RightSide, closeButton())`
  (`PaneWidget.cpp:768-776`). Plan §G.2's rework through `insertTab` is
  therefore **required, confirmed** (hazard §J-4).
- **Tick key names fixed at M0**: `panes/<n>/locked` and
  `panes/<n>/kept` — the matching convention beside `tabs` and
  `tabNames` (short, per-pane, index-for-index lists; each entry `1` or
  empty). SESS-001 shipped `tabNames` as the names key, so no better
  name suggests itself; the working names stand.
- **Line drift** (read at `cce646d` by the plan, present at the run's
  start after WORK-001 + SESS-001 merged at `e0bd1f5`): PaneWidget.h —
  `Tab` 175-180 -> 186-191, `m_tabs` 242 -> 253, `m_tabList` 250 -> 261,
  `TabState` 54-59 -> 54-57, `setTabStates` decl 116 -> 116 (unchanged).
  PaneWidget.cpp — `addTab` 655-683 -> 667-695, the `setTabButton` call
  676 -> 688, `closeButton` 687-705 -> 699-717, `closeTab` 707-726 ->
  719-738 (the refusal 710 -> 722), `setTabStates` body -> 743-785,
  `renameTab` 728-742 -> 787-798, `navigateTo` 744-764 -> 814-834,
  `showFolder` 766-786 -> 836-856, `loadTab` 788-811 -> 858-881,
  `goBack`/`goForward` 813-843 -> 883-913, `goUp` 845-857 -> 915-927,
  `dropped` 1390-1428 -> 1460-1498, `showContextMenu` 1430-1435 ->
  1500-1505, `tab()` 630-642 -> 642-654, `tabTitle` 644-653 -> 656-665,
  `canGoBack`/`canGoForward` 433-441 -> 445-453, `nextTab`/`previousTab`
  572-586 -> 584-598, `setActive` -> 605, `eventFilter` 619-628 ->
  631-640. Settings.cpp — `tabPaths` 91-99 -> 124-132, `storeIn` 6-12 ->
  39-45. MainWindow.cpp — the startup loop 126-131 -> 162-179, `addPane`
  connects 152-155 -> 200-207, `Ctrl+Shift+T` 325 -> 373, `newTab` 329 ->
  377, `closeTab` action 341 -> 389, the File-menu entry 508 -> 559, the
  View-menu entries 543-546 -> 597-600, `setActivePane` 711-727 ->
  765-781, favorites 805-825 -> 859-890, the close save 932-933 ->
  1080-1083. FileView — `performDrag` decl FileView.h 103-105 -> 105,
  `dropIsPossible` 243-254 -> 243-255, `dropEvent` 920-954 -> 920-954
  (unchanged). Theme.cpp tab rules 142-149 -> 142-146+148. Tests —
  `tabsCanBeAddedSwitchedAndClosed` 580-599 -> 607-626,
  `aDropFromOutsideCopies` 805-820 -> 832-847,
  `aDropFromTheOtherPaneAsksFirst` 822-847 -> 849-874,
  `tabsAndDividerAreSavedOnClosing` 605-639 -> 630-672, the mainwindow
  `Fixture` 92 -> 93, `tabsHaveTheirKeys` 333-343 -> 358-380.
  THUMB-001 has not merged: `FileView::updateDropRow` and `startDrag`
  are still the old ones, so §G.3 is untouched by this milestone range.

### M1 — flags on Tab, insertTab, the setters, the lock branch, the icons (2026-12-05)

- **RED.** The three tests of `plan.md` §H for REQ-TABS-002/003 added to
  `tests/panewidget.cpp` first. First build:
  `error: no member named 'setTabLocked' in 'PaneWidget'` (and
  `isTabLocked`, `isTabKept`) — the missing-symbol RED, recorded as the
  plan's §H format allows, then GREEN below and an assertion-level pass.
  A test bug was fixed on the way: the `goUp` half of
  `aLockedTabOpensAnotherFolderInANewTab` first expected 4 tabs where the
  move by AC-001 makes 5 (one gained per move).
- **GREEN.** `Totals: 51 passed, 0 failed` (`48 + 3`); suite **17/17**;
  `test_mainwindow` 51 and `test_fileview` 18 unchanged.
- **What went in** (plan §G.2, §G.5): `locked`/`kept` on `Tab`;
  `insertTab(int index, path, title = {}, select = {})` with `addTab`
  delegating; a private `createTab` core (the list and bar entry of a tab,
  buttons included) that `insertTab` loads from and `setTabStates`
  rebuilds through, so a workspace apply carries the buttons while its
  one-`loadTab()` contract (the WORK-001 note) holds; the public
  `setTabLocked`/`setTabKept` and the test seam `isTabLocked`/`isTabKept`;
  the lock branch in `showFolder` (a locked tab stays, the folder opens in
  a plain tab right after it, `m_selectNext` handed over); `closeTab`
  refuses a kept tab; Lucide `lock.svg` and `pin.svg` (downloaded
  unmodified from the Lucide repo into a scratch dir, checked plain and
  tiny) listed in `resources.qrc`; the `@MX:NOTE` + `@MX:REASON` pair on
  the lock branch (plan §M).
- **Deviations from plan.md, recorded:**
  - `isTabLocked`/`isTabKept` are not named in §G.2 (only the setters
    are), but AC-001/AC-003 assert "neither locked nor kept" — the two
    const getters are the seam for that.
  - §G.2 says `setTabStates` rebuilds "through `insertTab`"; it rebuilds
    through the `createTab` core of `insertTab` instead, because a full
    `insertTab` per state would reload and emit per tab and break
    WORK-001's pinned one-apply-one-load behaviour (its test counts 3
    emissions).
  - Probed at M0 and confirmed: `QTabBar::setTabButton` does **not**
    delete the widget it replaces on Qt 6.10.3, so `setTabLocked` /
    `setTabKept` `deleteLater()` the replaced button themselves.
  - plan §G.5 says the icon source is "written in the file header, as the
    existing icons do" — the existing icons carry no per-file header; the
    source is documented in `resources/icons/README.md`, which is out of
    this run's file list, so the note went into `resources.qrc` beside
    the two entries instead.
- **Commit:** see the next line of this file.

### M2 — the tab's menu, close others, reopen a closed tab (2026-12-05)

- **RED.** The six panewidget tests and the one mainwindow test of plan
  §H added first. Build:
  `error: no member named 'closeOtherTabs' in 'PaneWidget'` (and
  `reopenClosedTab`, `canReopenClosedTab`; the mainwindow build stops on
  `reopenTab` not being an `Actions` member) — the missing-symbol RED.
- **GREEN.** `test_panewidget` `Totals: 57 passed, 0 failed` (`48 + 9`);
  `test_mainwindow` `Totals: 52 passed, 0 failed` (`51 + 1`); suite
  **17/17**; `test_fileview` 18 unchanged. All seven went green on the
  first run of the built implementation, including the ten-deep list and
  the workspace apply.
- **What went in** (plan §G.1, §G.2, §F): `src/panels/TabBar.{h,cpp}` —
  a `QTabBar` subclass with `Qt::CustomContextMenu` and the
  `tabContextMenuRequested(int, QPoint)` signal only (the drops and the
  drag-out are M4-M6 and are not stubbed); PaneWidget's bar is a `TabBar`;
  `fillTabMenu`/`showTabMenu` with the seven commands — New tab, Rename…,
  Lock tab (ticked), Keep tab open (ticked), Reopen closed tab, a
  separator, Close tab, Close other tabs (plan §F's "—") — the closing
  commands disabled under two tabs and Reopen disabled when the pane's
  list is empty; `closeOtherTabs()` from the top down;
  `ClosedTab`/`m_closed` in memory, newest last, trimmed to ten in
  `closeTab`; `reopenClosedTab()`/`canReopenClosedTab()` inserting right
  after the current tab with its ticks; `MainWindow`'s `reopenTab`
  "Reopen closed tab" `Ctrl+Shift+W`, in the File menu right after Close
  tab.
- **Deviations from plan.md / acceptance.md, recorded:**
  - The menu is `popup()`ed, not `exec()`ed (heap `QMenu` with
    `WA_DeleteOnClose`), so AC-004's read-and-trigger test does not have
    to fight a nested event loop; the pane's file-list context menu keeps
    its `exec()`.
  - A right-click beside the tabs (`tabAt` -1) opens nothing; REQ-TABS-001
    only speaks of a right-click on a tab.
  - AC-006's parenthetical "`/t11` down to `/t2`" cannot hold with twelve
    closes and the oldest dropped: naming the twelve `/t2../t13`, the ten
    held are `/t4../t13` and they reopen `/t13` down to `/t4`. The test
    pins the requirement's own words (newest ten held, reverse order of
    closing, then nothing and `canReopenClosedTab()` false); the
    parenthetical names look drifted from an earlier count.
  - The reopen action's icon is `refresh-cw` (an existing icon); the plan
    names none.
- **Commit:** see the next line of this file.

### M3 — the ticks survive a restart (2026-12-05)

- **RED.** The two mainwindow tests of plan §H added first. Build:
  `error: no member named 'tabFlags' in 'Settings'` (and `TabFlags`) —
  the missing-symbol RED.
- **GREEN.** `test_mainwindow` `Totals: 54 passed, 0 failed` (`51 + 3`);
  suite **17/17**; `test_panewidget` 57 and `test_fileview` 18 unchanged.
- **What went in** (plan §E, §G.2, §G.4): `Settings::TabFlags` (locked,
  kept) and `tabFlags(pane)`/`setTabFlags(pane, …)` under **`panes/<n>/locked`**
  and **`panes/<n>/kept`** — the key names fixed at M0, each entry `1` or
  empty, index for index beside `tabs` and `tabNames`, written where the
  paths are written (`MainWindow::closeEvent`) and applied at startup
  after the tabs are made; `PaneWidget::TabFlags` and
  `tabFlags()`/`setTabFlags()`, in the two-types pattern WORK-001 set for
  `TabState`/`WorkspaceTab`. A store without the keys reads as an empty
  vector: nothing locked, nothing kept, nothing asked.
- **No deviation** from plan.md beyond the two-types conversion (the plan
  leaves the struct's home to the run; the `TabState` precedent decided
  it).
- **Commit:** see the next line of this file.

### The run so far (M0-M3)

- Commits: `48acdbf` (M1), `e6135d0` (M2), and the M3 commit after this
  record. M0 is recorded here and in no commit of its own.
- Totals: `test_panewidget` 48 -> **57** (+9, AC-001..006),
  `test_mainwindow` 51 -> **54** (+3, AC-007, AC-008), `test_fileview`
  **18** unchanged; suite **17/17**.
- Stability: `test_panewidget` and `test_mainwindow`, five runs each after
  M3 — all five exit 0.
- Warnings: the two the tree already had (a nodiscard in `Updater.cpp`,
  a multi-character constant in `tests/mainwindow.cpp`); none new in the
  files touched.
- M4-M6 (drops on a tab, the hover switch, the drag to the other pane) and
  M7 are the second half of the run; the record continues below.

### M4 — files dropped on a tab (2026-12-05)

- **RED.** `theDropRuleIsOneFunction` added to `tests/fileview.cpp` and the
  three panewidget tests (`aFileDropOnATabLandsInItsFolder`,
  `aTabDropFollowsTheModifiers`, `aFolderDroppedOnItsOwnTabDoesNothing`)
  added first. The fileview build stops on
  `error: no member named 'dropAction' in 'FileView'` — the missing-symbol
  RED, as in M1-M3. The panewidget binary builds and all three fail on the
  reason they name:
  `'dropOnTab(f, mime, 1)' returned FALSE` — the drag over the tab is not
  accepted (the bar has no drag handling yet). One test bug on the way,
  fixed in the test: `aFileDropOnATabLandsInItsFolder` first forgot that
  `addTab` makes the new tab current, and had to switch back to tab 0
  before the drop, as AC-010 has it ("tab 1 on /a current").
- **GREEN.** `test_panewidget` `Totals: 60 passed, 0 failed` (57 + 3);
  `test_fileview` `Totals: 19 passed, 0 failed` (18 + 1);
  `test_mainwindow` 54 unchanged; suite **17/17**.
- **What went in** (plan §G.3, §G.1, §G.2, §G.5): `FileView::dropAction`
  — the decision taken out of `dropEvent` (`FileView.cpp` 934-945 old),
  which now calls it; the `@MX:ANCHOR` on the helper (plan §M).
  `TabBar`: `setAcceptDrops(true)`, drag enter/move/leave/drop — a drag
  with urls is taken over any tab and the tab it sits on is marked with
  the bar's dynamic property `dropping` (cleared on leaving the tabs, on
  leaving the bar and at the drop); the drop asks `dropAction` for the
  event's action and emits `filesDropped(index, mime, mods)`. A drag
  without urls is ignored, so a tab drag (M6) will reach the pane.
  `PaneWidget`: the tail of `dropped` (the ask menu through to
  `m_runner.move`/`copy`, with its queued defer) is now
  `startTransfer(paths, targetFolder, action, ask)`, called by `dropped`
  and by the new `droppedOnTab` — which refuses what `dropIsPossible`
  refuses before anything is asked or run. `Theme.cpp`: the rule
  `QTabBar::tab[dropping="true"] { background: @hover@; }` beside the
  hover rule.
- **Deviations from plan.md / acceptance.md, recorded:**
  - §G.3 says "`dropEvent` calls it; so does `TabBar`'s drop before it
    emits" — both call sites are there, but `TabBar` only sets the
    action on the event with the answer; the transfer follows from
    `PaneWidget::droppedOnTab` asking `dropAction` again, because §G.1
    says "the drop emits `filesDropped`; the rule is not decided here"
    and the signal carries only mime and modifiers. The rule itself is
    still written once.
  - The `dropping` property is set on the **bar**, not per tab: a
    `QTabBar` has no per-tab widget to carry a dynamic property, and a
    style-sheet property selector matches the widget, so
    `QTabBar::tab[dropping="true"]` styles the bar's tabs while the drag
    sits on one of them. AC-013 reads the property off the bar; the look
    (one tab against the whole bar under the highlight) is a hand check
    on macOS, as §D.4 already says.
- **Commit:** see the next line of this file.

### M5 — a drag held over a tab switches to it (2026-12-05)

- **RED.** `aDragHeldOverATabSwitchesToIt` and
  `aDragMovingToAnotherTabRestartsTheWait` added to `tests/panewidget.cpp`
  first. Build:
  `error: no member named 'setHoverSwitchInterval' in 'TabBar'` — the
  missing-symbol RED, as in M1-M3. One test bug on the way, fixed in the
  tests: as in M4, `addTab` makes the new tab current, so both tests switch
  back to tab 0 before the drag, as AC-013 has it ("tab 1 current").
- **GREEN.** `test_panewidget` `Totals: 62 passed, 0 failed` (60 + 2);
  suite **17/17**; `test_mainwindow` 54 and `test_fileview` 19 unchanged.
- **What went in** (plan §G.1): `TabBar` owns a single-shot `QTimer`
  (`m_hover`, 600 ms default) and `setHoverSwitchInterval`; `hoverOver`
  starts it when a file drag enters a tab, restarts it when the drag moves
  to another tab (staying on one tab does not restart it), and stops it off
  the tabs and at the drop; the timeout emits `hoverSwitch(index)`, and
  `PaneWidget` connects it to the bar's `setCurrentIndex`. The dropping
  mark behaves as M4 built it (on for the tab the drag sits on, off after a
  leave or a drop).
- **Deviations from plan.md / acceptance.md, recorded:**
  - The interval of the restart test is 200 ms, not the 5 ms AC-013's
    "as that, fresh" carries: a move *inside* a 5 ms wait cannot be timed
    deterministically, and without the move inside the wait the test cannot
    tell a restart from a first start. 200 ms with a move at 100 ms pins
    the same behaviour (tab 1 skipped, tab 2 switched to, once) without
    the race; plan §J-8's "a few milliseconds" named the first test only.
  - The plan sketch's `filesHovered(int, bool)` signal was not added:
    nothing consumes it — the mark and the clock are the bar's own, and
    the pane hears only `hoverSwitch` and `filesDropped`.
- **Commit:** see the next line of this file.

### M6 — a tab dragged to the other pane (2026-12-05)

- **RED.** The three panewidget tests added first, with a `PairFixture`
  (two panes in one window) and a `RecordingTabBar` overriding
  `performTabDrag` to record. Build errors:
  `only virtual member functions can be marked 'override'` (no
  `performTabDrag` in TabBar yet), `use of undeclared identifier
  'tabDragFormat'`, and `no matching constructor for initialization of
  'PaneWidget'` — the missing-symbol RED. One test-side gap on the way
  (PairFixture had no `settle()`), fixed in the test.
- **GREEN.** `test_panewidget` `Totals: 65 passed, 0 failed` (62 + 3) —
  the total the run expected; suite **17/17**; `test_mainwindow` 54 and
  `test_fileview` 19 unchanged.
- **What went in** (plan §G.1, §G.2): `TabBar::mousePressEvent` remembers
  the pressed tab and its close/pin button; `mouseMoveEvent`, with the
  button held and the pointer past the bar's edge by more than
  `QApplication::startDragDistance()`, rebuilds the current index by that
  button (the bar's own move may have shifted the tab while the pointer
  was still inside), builds the mime — the one format
  `application/x-rust-commander-tab`, its data the button as a number,
  no urls — and calls the virtual `performTabDrag(index, mods, mime)`,
  whose base runs `QDrag::exec(Copy | Move)`, Move proposed, Copy with
  Ctrl. After the drag the bar is sent the `QMouseEvent` release the base
  still waits for (the `@MX:WARN`, plan §M). `PaneWidget` becomes a drop
  site: `dragEnterEvent`/`dropEvent` take only a tab drag from ANOTHER
  pane — the source pane found through `event->source()`'s bar and its
  parent when there is one — and resolve the tab by the button the mime
  names, validated against the widgets of this application before use.
  The move hands the whole tab over (`handOverTab` removes it, refusing
  the last tab of a pane; a copy is always allowed) and `receiveTab`
  inserts it through `insertTab` with the handed ticks and history,
  current, at the tab under the pointer when the drop is on the bar,
  else at the end. `PaneWidget`'s constructor takes an optional bar, so
  the test can hand the pane a recording one.
- **Deviations from plan.md / acceptance.md, recorded:**
  - `performTabDrag` takes the mime as a parameter; the plan's sketch
    named only `(int index, Qt::KeyboardModifiers)`. AC-014 asserts the
    *recorded* mime's formats, and the FileView::performDrag precedent
    hands the mime to the seam — the sketch was abbreviated.
  - `event->source()` is **always null for a delivered-by-hand event**:
    it reads the drag manager's running-drag state, not the event
    (probed: null even with a live `QDrag`). The documents' check ("the
    drag's source is a TabBar of another pane") is implemented first,
    and a delivered-by-hand event — a test's, the only kind that carries
    no source — falls back to the pane named through the button the mime
    carries, after that pointer is validated against
    `QApplication::allWidgets()`. A real foreign drag has no valid
    pointer of ours, so the fallback cannot accept one.
  - The plan sketch's `tabDroppedOut(int, Qt::KeyboardModifiers)` test
    seam was not added: the ACs deliver the drop at the far end
    themselves, and nothing consumes the signal.
  - Two of the probe's facts, honoured and now covered by tests: the
    takeover sends the release to the base, and the drop finds the tab
    by its button. A cancelled drag (the override records, nothing is
    dropped) is the AC-016 "drop that changes nothing" path; the source
    tab stays where the bar's own move put it — not undone, as §J-2
    accepts.
- **Test findings on the way (both fixed in the tests, no product
  change):** a bare widget member in the fixture struct that a layout
  reparents is destroyed twice (as the pane's child, then as the
  member) — SIGABRT in `QObjectPrivate::deleteChildren` at test end; the
  bar is now heap-allocated and owned by the pane. And Qt delivers a
  `QDropEvent` to a plain QWidget only after an accepted
  `QDragEnterEvent` (probed; real drags always send the enter first), so
  `deliverTabDrop` sends the enter, exactly as the file-list drop helper
  does.
- **Commit:** see the next line of this file.

### M7 — the final checks (2026-12-05)

All commands run in the `WT-tab-menus` worktree, offscreen, at HEAD
`fd4e211` (the M6 commit).

- **Clean build, no new warnings.** The tree was deleted and reconfigured
  (`rm -rf build`, fresh `cmake -B build`), then `cmake --build build`:
  three warnings, all pre-existing and in files this SPEC's second half
  did not touch — the `nodiscard` in `src/app/Updater.cpp:243`, the
  multi-character constant in `tests/mainwindow.cpp:532`, and a
  deprecated `qWarn` in `tests/compare.cpp:33` (in the tree before the
  run; not one of the two the M0-M3 record names, and equally not mine).
  Nothing in `TabBar.{h,cpp}`, `PaneWidget.{h,cpp}`, `FileView.{h,cpp}`,
  `Theme.cpp` or `tests/panewidget.cpp`.
- **Suite.** `ctest --test-dir build --output-on-failure --timeout 120`:
  **17/17** (33.3 s).
- **Totals at the end of the run:** `test_panewidget`
  `Totals: 65 passed, 0 failed` (57 + 8: M4 3, M5 2, M6 3);
  `test_mainwindow` `Totals: 54 passed, 0 failed` (unchanged);
  `test_fileview` `Totals: 19 passed, 0 failed` (18 + 1) — the counts
  the run was given.
- **Stability.** Five runs in a row each, all exit 0:
  `test_panewidget` 65 passed ×5, `test_mainwindow` 54 passed ×5.
- **Working tree.** `git status --porcelain`: only
  `.moai/state/config-cache.json` (runtime telemetry, not committed) —
  everything else is in the four commits below.
- **MX tags.** The four of plan §M for this half are in place: the
  `@MX:WARN` on `TabBar::mouseMoveEvent` (the release to the base),
  the `@MX:NOTE` on the button-named tab in `handOverTab`, the
  `@MX:ANCHOR` on `FileView::dropAction` (the header carries it beside
  the declaration, the .cpp beside the definition), and M1's lock-branch
  note is untouched.

### Drifted citations

The plan and the acceptance file were read at `cce646d`; M0's record
carries the drift to the run's start. These are the ones this half met:

- plan §G.3, `FileView.cpp:920-954` (`dropEvent`) with the decision at
  `:941-944`: at M4's start the decision block stood at `:934-945`; after
  the extraction `dropAction` is `FileView.cpp:259-278` and `dropEvent`
  `:940`.
- plan §G.2, `dropped` at `PaneWidget.cpp:1390-1428` → `1460-1498` at the
  run's start (M0 recorded): after the M4 split `dropped` is `:1848`,
  `startTransfer` `:1863`, `droppedOnTab` `:1897`.
- plan §G.1, `FileView.h:103-105` (`performDrag`) → `:105` at the run's
  start (M0 recorded) → `:112` now (`dropAction`'s declaration went in at
  `:63-66`).
- plan §G.5 / audit, `Theme.cpp:142-149`: the tab rules now `:142-147`,
  the new `dropping` rule at `:146`.
- acceptance §D.1 (AC-011), `tests/panewidget.cpp:822-847`
  (`aDropFromTheOtherPaneAsksFirst`) → `849-874` at the run's start →
  the definition is at `:1052` now (the M4 drop helpers went in above
  it). Its timed-Escape pattern is unchanged and reused as the AC asks.
- acceptance §D.1 (AC-008), `tests/mainwindow.cpp:605-639`: M0 recorded
  `630-672`; this half did not touch that file, and nothing drifted
  further.

### Review list — likely problem spots, edges without a test, assumptions

- **The dropping highlight is per-bar.** The `dropping` property lives on
  the `QTabBar` (no per-tab widget exists for one), so the style rule
  answers for the bar's tabs while a file drag sits on one of them. AC-013
  reads the property off the bar; the look is a hand check (below). A
  one-tab highlight would need painting in `TabBar::paintEvent`, not a
  style rule — left out of this run on purpose.
- **The moved tab's "history" is small by design.** AC-014's moved tab is
  locked, and the lock cut its history to the one folder (§B), so the test
  asserts `canGoBack()` false. `handOverTab` copies `entry.history`
  whatever it holds; a move of an unlocked tab with a long history has no
  test.
- **A kept tab's copy is kept too** (`receiveTab` sets the tick the same
  way); AC-015 asserts the lock only, not the pin. A kept tab's MOVE also
  works (`handOverTab` does not refuse kept tabs — a move is not a
  close); untested.
- **A moved-away tab is not on the closed list** — `handOverTab` does not
  push a `ClosedTab`, so Reopen closed tab cannot bring it back. Intended
  (a move is not a close); no test pins it.
- **Two tabs showing the same folder:** the button names the exact tab, so
  the right one moves; no test builds that setup.
- **A tab drag dropped on the source pane's file list** rides on M0's
  probe (b) (FileView ignores no-url mimes, the event propagates to the
  pane) and on `draggedFrom` refusing the pane itself; AC-016 covers the
  pane-direct delivery, not the propagation.
- **The proposed action of the real drag** (Move; Copy with Ctrl) is set
  in the base `performTabDrag` and is not observable offscreen —
  `QDrag::exec` returns `IgnoreAction` at once there (M0). Hand check.
- **No drag pixmap is set** for a tab drag; the platform shows its default
  drag cursor. Hand check.
- **Assumption:** `m_pressButton` is never null in production (every tab
  gets a close or pin in `createTab`). A null would put "0" in the mime,
  find no tab at the far end, and the drop would be refused — safe by
  construction, and the tests never hit it.
- **Assumption:** `QApplication::allWidgets()` validation is enough to
  make the mime's pointer safe; a foreign process cannot know our
  addresses, so a forged format finds no widget and is refused.

### What the offscreen platform cannot show — hand checks owed on macOS

1. **A real file drag onto a tab** (AC-010's shape): the highlighted tab's
   look — remembering the per-bar caveat above — the copy landing in that
   tab's folder, and the current tab not changing.
2. **A real tab drag-out** (AC-014..016's shape, §D.4, §J-1): the takeover
   past the bar's edge, the bar healthy right after (a plain click
   switches, a press-and-move reorders), the drop landing in the other
   pane, and a **cancelled** drag (Escape mid-drag): the tab stays where
   the bar's own move put it — §J-2's accepted behaviour — and nothing
   arrives in the other pane.
3. **The hover switch** under a real, perfectly still drag (600 ms).
4. **The proposed action**: a plain drag proposes Move, Ctrl proposes
   Copy — what the receiving side negotiates.

### The run, closed

- Commits of the second half: `25508c6` (M4), `7f1d9c2` (M5), `fd4e211`
  (M6), and this record. M7 needed no code fix, so it has none.
- Totals: `test_panewidget` 57 -> **65** (+8, AC-009..016 over 8 tests),
  `test_mainwindow` **54** unchanged, `test_fileview` 18 -> **19** (+1,
  AC-009); suite **17/17**.
- The hand checks above are owed by the owner on macOS; nothing in the
  tests claims them.

### Orchestrator's review: the drop highlight was never drawn (2026-12-05)

- **Finding.** After M6, in a review of the diff: `plan.md` §G.5's rule
  `QTabBar::tab[dropping="true"]` looks for the property on a tab, and the
  code of M4 set it on the bar (`TabBar::markDropping`). A `QTabBar::tab`
  selector reads the bar's properties only, so the rule could not match:
  nothing was highlighted, against REQ-TABS-005. The test of AC-013
  passed because it read the property, not the pixels.
- **RED.** A new test, `aFileDragHighlightsTheTabUnderIt`
  (`tests/panewidget.cpp`), reads pixels off a `grab()` of the bar: tab 2's
  background against tab 3's. First run: `FAIL! 'tabDuring != tabBefore'
  returned FALSE` — the tab under the drag did not change. The same line
  failed again after the fix was written, with the painting switched off,
  so the test passes for the reason it names.
- **GREEN.** `TabBar::paintEvent` fills the tab under a drag with
  `Theme::hover()` in the tab's shape and then lets the bar paint over it.
  The dead rule is removed from `Theme.cpp`. A selected tab's own
  background covers the wash, so it shows no second highlight.
- **Two things learnt on the way.** Drawing the tab "as hovered" through
  the style showed nothing: that needs the sheet's `:hover` rule, and the
  pane test program applies no theme. And a plain fill showed nothing
  either, for the same reason: without the sheet the platform style paints
  every unselected tab opaque. The test now applies `Theme::apply(Light)`
  first, as the window does, so it looks at what users see.
- **Coupling left in place:** the wash rounds the top corners by 6, the
  number the sheet gives `QTabBar::tab` (`Theme.cpp`). Changing one means
  changing the other.
- **Who wrote it.** The implementer agent wrote the test and stopped on the
  account's usage limit before the fix; the orchestrator wrote the fix.
  Not an independent pair of hands for this one.
- **After the fix:** suite `17/17`; `test_panewidget` `Totals: 66 passed, 0
  failed` (+18 against the run's baseline, one over the planned +17: the
  pixel test), `test_mainwindow` `54 passed, 0 failed`, `test_fileview`
  `19 passed, 0 failed`; five runs each of the pane and window programs,
  none failing. Commit `135b469`.

## F. The run as it stands (M0-M7)

- **Branch:** `WT-tab-menus`, cut from `main` at `a8dfc2c`. Commits:
  `48acdbf` (M1), `e6135d0` (M2), `85f2cd1` (M3), `25508c6` (M4),
  `7f1d9c2` (M5), `fd4e211` (M6), `03fec72` (record), `135b469` (the
  highlight fix). Not merged, not pushed.
- **Criteria:** AC-001 to AC-016 each have a passing test; the totals
  above are the evidence. AC-013's look is the pixel test.
- **Not verified by any test, to be checked by hand on macOS before the
  merge** (the offscreen platform cannot show them):
  - a real tab dragged out of its bar and dropped on the other pane, and
    a cancelled one (the bar's health, the tab left where the bar's own
    move put it);
  - the drag's cursor: no drag image is set for a tab drag;
  - the hover switch on a drag held perfectly still;
  - tab widths with two side buttons when the bar is full, and the lock
    and pin icons at 16 px in the light and the dark theme;
  - the tab menu, which is popped up rather than run as a nested loop
    (the file list's menu is run as one).
- **Not merged because of SPEC-THUMB-001:** it edits `addTab`, `closeTab`
  and `showFolder` in `PaneWidget.cpp` and rewrites `FileView`'s drag code
  in its own worktree. Whichever of the two lands second takes a small
  rebase.

## G. Sync phase (2026-12-05)

- **Hand check, by the owner, on macOS:** after a list of what to try (the
  tab menu, both ticks, Close other tabs, Reopen, drops on a tab with and
  without keys, the hover switch, a tab dragged to the other pane, with
  Ctrl, and cancelled, the restart), the owner's words were "works fine".
  The five items of §F are closed by that. Not asked for and not said:
  the drag's cursor and the tab widths on a full bar.
- **Sync artifacts:** `README.md` gains one bullet for the tab menu and its
  commands, one for drops on a tab and the hover switch, one for a tab
  dragged to the other pane, and the row `Ctrl+Shift+W`;
  `.moai/project/product.md` gains the tab commands in the file-management
  bullet; `.moai/project/structure.md` gains a row for `TabBar.{h,cpp}`,
  the two flags on `Tab`, and the two keys `panes/<n>/locked` and
  `panes/<n>/kept`. Checked against the code: the key names
  (`Settings.cpp`), the API names (`tabFlags` / `setTabFlags`), the seven
  `@MX` tags of plan §M in the files.
- **Written by the orchestrator**, because the implementer agents of this
  session had stopped on the account's usage limit.
- **Sync audit, iteration 1** (`.moai/reports/sync-audit/`\
  `SPEC-TABS-001-review-1.md`, at HEAD `147cadd`): **PASS**, 94/100
  (Functionality 97, Security 95, Craft 88, Consistency 90). Run by a
  `general-purpose` agent from the `sync-auditor` definition. No major
  finding; every claim about the new tab behaviour held against code and
  tests. Minor, applied afterwards and not re-audited: the README's
  "remembered between starts" line names the two ticks; the `FileView`
  row of `structure.md` names the shared drop rule; a stale count of the
  test programs is corrected.
- **Commit note.** `6000302` is titled as applying three findings but
  carries two (a script of the orchestrator's stopped part-way and the
  commit ran anyway); the third and this record are in the merge commit.

## H. Merge (2026-12-05)

- **`main` had moved** since the branch was cut at `a8dfc2c`: SPEC-OPS-002
  (the operations window) landed and edits `MainWindow.cpp` where this
  SPEC does. `main` was merged into `WT-tab-menus` first; two conflicts,
  resolved by hand: in `MainWindow.cpp`, OPS-002's connections to the
  Window-menu action stand above this SPEC's start-up comment (both
  kept); in this file, `main` had nothing new beside this SPEC's
  sections (this SPEC's kept).
- **On the merged tree:** suite **18/18**; `test_panewidget` `Totals: 66
  passed, 0 failed`; `test_mainwindow` `55 passed, 0 failed` (this SPEC's
  +3 and OPS-002's +1); `test_fileview` `19 passed, 0 failed`;
  `test_operationswindow` `10 passed, 0 failed, 1 skipped` (not this
  SPEC's). Five runs each of the pane and window programs, none failing.
  The warnings are the tree's own; none new.
- **A stale count not of this SPEC:** OPS-002 added an eighteenth test
  program; the README's list, `structure.md` and `product.md` were
  corrected here (eighteen).
- **Still true of SPEC-THUMB-001:** it has finished its run on
  `WT-thumb-images` and is not merged; it edits `addTab`, `closeTab` and
  `showFolder` in `PaneWidget.cpp` and `FileView`'s drag code, so it
  rebases over this SPEC.
