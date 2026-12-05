# SPEC-TABS-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion has
been run yet.**

All commands run from the repository root (the branch of `plan.md` §N),
on the offscreen platform:

`QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure --timeout 120`

Before-counts, measured at `main` `cce646d` on 2026-12-05:
`test_panewidget` `Totals: 44 passed, 0 failed`, `test_mainwindow`
`42 passed, 0 failed`, `test_fileview` `18 passed, 0 failed`, the suite
`17/17`. The run re-measures them before the first edit (WORK-001,
SESS-001 and THUMB-001 add tests first, `plan.md` §0) and every total
below is judged as **before + N new**: panewidget +17 (AC-001 to 009 and
AC-014 to 021), mainwindow +3 (AC-010 to 012), fileview +1 (AC-013).
AC-022 and AC-023 are assertions inside the tests of AC-019 and AC-021
and add no test of their own.

Scope checks for this SPEC:

`git diff --name-only -- src tests resources CMakeLists.txt`

The list equals `plan.md` §L. Nothing under `src/ops`, `src/tools`,
`src/viewer`, `FileModel` or `FileProxyModel` appears.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `tests/panewidget.cpp` `aLockedTabOpensAnotherFolderInANewTab`: two tabs, tab 1 on `/a` locked | `navigateTo("/b")` on it; then `goUp()` from a third, locked on `/a/sub` | after each: the locked tab still shows its folder and is not current; a new tab sits right after it, is current, shows the other folder, and is neither locked nor kept; the pane gained one tab per move | REQ-TABS-002 |
| AC-002 | `lockingKeepsTheTabOnOneFolder`: a tab that went `/a` -> `/b` | it is locked; Back, then Forward | history is one entry: `canGoBack()` and `canGoForward()` are false, the folder does not change, no tab is added; after unlocking, a move to `/c` records again and Back returns to `/b` | REQ-TABS-002 |
| AC-003 | `aKeptTabRefusesToClose`: three tabs, tab 2 kept | `closeTab(1)` and `closeCurrentTab()` on it; the tab's buttons are read | still three tabs; the kept tab shows a pin button and no "×"; the lock icon is not shown on an unlocked tab; the pin's click unticks: the "×" is back and `closeTab` closes it | REQ-TABS-003 |
| AC-004 | `theTabMenuTogglesLockAndKeep`: two tabs; a right-click is sent on tab 1 | the menu is read; Lock tab and Keep tab open are triggered | it offers New tab, Rename…, Lock tab, Keep tab open, Reopen closed tab, Close tab, Close other tabs, in that order, for the tab under the pointer; the two ticks are unticked, Close other tabs is enabled; after the triggers both are ticked and the tab is locked and kept; a second round unticks both | REQ-TABS-001, REQ-TABS-002, REQ-TABS-003 |
| AC-005 | `theTabMenuGreysWhatItCannot`: one tab | the menu is read | Reopen closed tab, Close tab and Close other tabs are disabled; New tab, Rename… and the two ticks are enabled | REQ-TABS-001 |
| AC-006 | `closeOthersSparesTheKeptTabs`: four tabs, tab 2 kept, tab 3 current | Close other tabs | tabs 1 and 4 are gone; tab 2 (kept) and tab 3 stay, in that order; tab 3 is still current | REQ-TABS-004 |
| AC-007 | `aClosedTabComesBackWithItsNameAndTicks`: tabs `/a` (named "Project", locked) and `/b`; `/a` closed | Reopen closed tab | the new tab is right after the current one and is current; it shows `/a`, "Project", the lock icon; it is not kept; the closed list is empty afterwards and the menu's Reopen is disabled | REQ-TABS-004 |
| AC-008 | `theClosedListHoldsTen`: one base tab; twelve more added and closed one by one | Reopen closed tab, twelve times | the first ten reopen in reverse order of closing (`/t11` down to `/t2`); the eleventh and the twelfth add nothing: `canReopenClosedTab()` is false and the tab count does not change | REQ-TABS-004 |
| AC-009 | `aWorkspaceApplyLeavesTheClosedList`: one closed tab in the list | `setTabStates({{"/x"}})` | the list still holds the closed tab; `canReopenClosedTab()` is true; the applied tab is neither locked nor kept | REQ-TABS-004 |
| AC-010 | `tests/mainwindow.cpp` `reopenClosedTabHasItsKey`: a `MainWindow` with one pane tab and one closed in that pane | `Ctrl+Shift+W` through `pressSequence`; the File menu is read | the tab is back; the File menu lists "Reopen closed tab" right after "Close tab", with that key | REQ-TABS-004, REQ-TABS-001 |
| AC-011 | `lockedAndKeptTabsSurviveARestart`: tabs `/a` (locked, named "A") and `/b` (kept); the window is closed | a second `MainWindow` is built | pane 0 shows `/a` locked with the name "A" and `/b` kept; the store holds both lists beside the paths | REQ-TABS-002, REQ-TABS-003, SESS-001 |
| AC-012 | `anOldSettingsFileHasNoTicks`: the store written by `setTabPaths` only — paths, no names key, no tick keys | a `MainWindow` is built | both tabs come back; neither is locked nor kept; nothing is asked | REQ-TABS-002, REQ-TABS-003 |
| AC-013 | `tests/fileview.cpp` `theDropRuleIsOneFunction`: a uri-list mime, with and without the app's own source format | `FileView::dropAction` is called with no key, Ctrl, Shift, Alt | no key: Copy and `ask` false for a foreign mime, Copy and `ask` true for the app's own; Ctrl: Copy, `ask` false; Shift or Alt: Move, `ask` false — the rows of `dropChoosesCopyOrMove` still pass on the same answers | REQ-TABS-005 |
| AC-014 | `tests/panewidget.cpp` `aFileDropOnATabLandsInItsFolder`: tab 1 on `/a` current, tab 2 on `/b`; a `QDragEnterEvent` and a `QDropEvent` with the uri-list of `/src/file.txt` are sent to the bar at tab 2's rect | the deferred transfer runs | `/b/file.txt` exists; `/src/file.txt` still exists (a copy); tab 1 is still current; `isActive()` of the pane did not change and `activated` was not emitted | REQ-TABS-005 |
| AC-015 | `aTabDropFollowsTheModifiers`: as AC-014, then again with the app's own source format in the mime | Shift held at the drop; then no key | with Shift: `/b/file.txt` exists and `/src/file.txt` is gone (a move), no menu; with no key: the Copy here / Move here menu comes up (closed by a timed Escape, as `aDropFromTheOtherPaneAsksFirst` does) and nothing was transferred | REQ-TABS-005 |
| AC-016 | `aFolderDroppedOnItsOwnTabDoesNothing`: the pane's only other tab shows `/src`'s parent, the mime carries `/src` and the app's own source format | dropped on that tab | nothing is copied or moved; the ask menu did not come up | REQ-TABS-005 |
| AC-017 | `aDragHeldOverATabSwitchesToIt`: interval set to 5 ms; tab 1 current | a `QDragEnterEvent` with urls on tab 2's rect; then `QTRY` | tab 2 is current; tab 2 has the `dropping` property while the drag is on it; a `QDragLeaveEvent` followed by the wait switches nothing further | REQ-TABS-006 |
| AC-018 | `aDragMovingToAnotherTabRestartsTheWait`: as AC-017, fresh | the drag enters tab 2 and moves to tab 3 inside the interval | only tab 3 becomes current, once | REQ-TABS-006 |
| AC-019 | `aTabDroppedOnTheOtherPaneMovesThere`: two `PaneWidget`s in one widget, the left one with tabs `/a`, `/b`; the test's `TabBar` subclass overrides `performTabDrag` to record and sends a `QDropEvent` with the tab mime to the right pane | the drop lands on the right bar | the left pane has one tab; the right pane gained `/b` with its name and ticks, current, at the tab under the pointer; `activated` was not emitted by either pane | REQ-TABS-007 |
| AC-020 | `aTabDroppedWithCtrlIsCopied`: as AC-019 | the drop's proposed action is `CopyAction` | the left pane still has both tabs; the right pane gained a tab with `/b`'s folder, name and ticks | REQ-TABS-007 |
| AC-021 | `theLastTabIsNotMovedToTheOtherPane`: the left pane with one tab | a move drop on the right pane; then a copy drop | the move: both panes unchanged; the copy: the right pane gained the tab | REQ-TABS-007 |
| AC-022 | inside `aTabDroppedOnTheOtherPaneMovesThere`: the mime the recorded drag carried | its formats are read | exactly `application/x-rust-commander-tab`: no urls, so no file list and no other program takes it | REQ-TABS-007 |
| AC-023 | inside `theLastTabIsNotMovedToTheOtherPane`: the same tab drag dropped on its **own** pane, and on a widget that is neither pane | each drop | no tab count changes anywhere | REQ-TABS-007 |

## §D.1 Edge Cases

- **AC-001** uses two roads — `navigateTo` (the funnel's front door) and
  `goUp` (which also sets a file to select) — because `goUp` is the road
  that loses `m_selectNext` if the new tab is opened carelessly
  (`plan.md` §J-3). The `goUp` half checks that the folder left is
  selected in the new tab.
- **AC-002** pins the cut, and the recovery: after an unlock the history
  starts again from the folder shown, not from the old entries.
- **AC-008** pins the bound at exactly ten; the eleventh reopen is a
  no-op, not a crash.
- **AC-012** is the migration: a settings file older than SESS-001.
- **AC-015**'s ask half reuses the timed-Escape pattern of
  `tests/panewidget.cpp:822-847`, so the test does not hang on a menu.
- **AC-018**: the timer is restarted on the move, so tab 2 is skipped.
- **AC-021** distinguishes move from copy at the one-tab boundary.

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, 002, 003, 005, 006, 007, 011, 012, 014, 015, 019, 020, 021, 22, 23 — data placement, the last-tab rule, restart |
| Should | AC-004, 008, 009, 10, 013, 016, 017 |
| May | AC-018 |

A failure in a Must row blocks the run phase; a Should row may be
reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-TABS-001 | 004, 005, 010 | panewidget, mainwindow |
| REQ-TABS-002 | 001, 002, 004, 011, 012 | panewidget, mainwindow |
| REQ-TABS-003 | 003, 004, 011, 012 | panewidget, mainwindow |
| REQ-TABS-004 | 006, 007, 008, 009, 010 | panewidget, mainwindow |
| REQ-TABS-005 | 013, 014, 015, 016 | fileview, panewidget |
| REQ-TABS-006 | 017, 018 | panewidget |
| REQ-TABS-007 | 019, 020, 021, 022, 023 | panewidget |

Every requirement has at least one criterion and every criterion maps to
one requirement or more; no criterion is unbacked.

## §D.4 Indirect Verification

- **The icons.** `resources/icons/lock.svg` and `pin.svg` are listed in
  `resources/resources.qrc` and load through `Icons::icon` with non-null
  pixmaps. AC-003 reads the buttons, so the lock icon is pinned there
  too; the qrc entries are checked by the build.
- **The style rule.** `QTabBar::tab[dropping="true"]` is in the style
  sheet of `src/app/Theme.cpp` — asserted by a string find in the
  existing theme test of `tests/mainwindow.cpp` if one reads the sheet;
  otherwise by review, and said so in `progress.md`.
- **The release sent to the bar after the drag-out** (`plan.md` §J-1):
  a real drag on macOS, by hand, at M7. Written into `progress.md` with
  what was seen; not claimed from an offscreen test.
- **What `performTabDrag` does inside** (the real `QDrag::exec`) is
  replaced in every test; it is covered only by that hand check.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §L.
- `test_panewidget` before +17, `test_mainwindow` before +3,
  `test_fileview` before +1, all `0 failed`; suite `17/17`.
- Each of `test_panewidget` and `test_mainwindow` run five times in a
  row without a failure (both have timed parts: the ask menu, the hover).
- Every `@MX` tag of `plan.md` §M is present, and no tag names a line
  that no longer exists.
- `git status --porcelain` shows exactly the files of `plan.md` §L.

## §D.6 Definition of Done

- [ ] All Must criteria pass; every Should failure is reported in
      `progress.md` §E with its reason.
- [ ] Totals are before + N as in the head of this file, suite 17/17.
- [ ] M0's probe result is written in `progress.md`, whatever it was.
- [ ] The hand check of the drag-out is recorded.
- [ ] `README.md` rows (sync phase): lock, keep open, the tab menu, drops
      on a tab, the drag to the other pane, `Ctrl+Shift+W`.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the "Have" column of the gap table's Tabs row gains
      the five items.
