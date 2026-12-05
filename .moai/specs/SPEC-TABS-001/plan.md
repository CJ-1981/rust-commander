# SPEC-TABS-001 — Implementation Plan

Tier M by the owner's decision at the plan review (2026-12-05), and the
roadmap's own sizing. **The file count is over the Tier L line**: the
table of `spec-workflow.md` makes L "more than 15 files", and §L lists
eighteen files, nineteen with `README.md` (fifteen in §L proper and
three test files). The lines are not: about 450
source lines and 500 test lines, against L's 1000. Two drafts of this
paragraph counted a `{h,cpp}` pair as one file and said fourteen; plan
audit 1 (D1) counted them apart. Tier M stands as the owner's recorded
choice: the owner was told at the plan review that the count was over
the line and kept M, and is told again in the plan-phase report.

A Tier M SPEC carries at most 16 acceptance criteria; `acceptance.md`
has sixteen, over 21 tests. The Tier M pass mark of the plan audit is
0.80.

Route A (main-direct, late-branch: nothing created at plan time; the run
may be ordered into a worktree). Development mode: `tdd`
(`quality.yaml` `constitution.development_mode`), RED -> GREEN ->
REFACTOR, requirement by requirement.

Line numbers are those of `main` at `cce646d`, read on 2026-12-05.
**They are re-read at the start of the run** — see §0. §B-§F began as
recommendations; the owner confirmed them at the plan review on
2026-12-05: Tier M, §B as written, all seven requirements with the
probe (M0) first.

## §0 Precondition: which `main`, and one writer at a time

The run must not start from the `main` of today:

- **`SPEC-WORK-001`** (`WT-work-spaces`, `127ae9a`, not merged) adds
  `TabState`, `tabStates()` and a 47-line `setTabStates()` after
  `closeTab` (`PaneWidget.h:54-59`, `:116` on that branch). Every line
  number below `PaneWidget.cpp:723` moves. `setTabStates` also rebuilds
  the whole bar: the tick buttons and the kept/locked state have to be
  rebuilt by it too.
- **`SPEC-SESS-001`** (draft, planned in that worktree) sets the shape
  the two ticks are stored in (§E). It is written on top of WORK-001.
- **`SPEC-THUMB-001`** (running) rewrites `FileView::updateDropRow` and
  `startDrag`, next to the helper §G.3 extracts from `dropEvent`, and
  renames `m_lastCursorRow` at eight places in `PaneWidget.cpp`.

Before M0: the roadmap's "In progress" table shows WORK-001, SESS-001 and
THUMB-001 on `main` (their marks: `setTabStates` in `PaneWidget.h`, the
names key of SESS-001 in `Settings.cpp`, `GridProxyModel` in
`CMakeLists.txt`), `git status --porcelain` shows no `src/` or `tests/`
entry in the checkout, and the baselines of §H are re-measured.

## §A Context

See `spec.md` §A-§B and `research.md`. Two flags on `Tab`, one context
menu, one closed list per pane, one drop site and one hover timer on a
new `TabBar`, one helper taken out of `FileView::dropEvent`, two settings
lists, one File-menu item. Nothing under `src/ops`, `FileModel`,
`FileProxyModel` or the viewer changes.

## §B Decision 1 (most likely to change): what a lock does

Recommended: **a locked tab is pinned to exactly one folder.**

1. Every road to another folder goes through `showFolder`
   (`PaneWidget.cpp:766-786`), except Back and Forward (`:813-843`).
   `showFolder` is the one place to act: where the current tab is locked
   and the folder differs, it adds a new tab right after it (unlocked,
   not kept), with the file to select (`m_selectNext`) carried over, and
   returns. The new tab becomes current, as `addTab` always does.
2. Back and Forward stay on the tab's history, so they would leave the
   folder. Rather than a second rule for them, **locking cuts the history
   down to the folder shown**: `history = {path}`, `position = 0`. The
   locked tab has nothing to go back to, and the buttons grey out by the
   existing `canGoBack` / `canGoForward` (`:433-441`). Unlocking records
   again from where the tab is.
3. A locked tab can be renamed, reordered and closed. Locking is not
   keeping.

Alternatives, named and rejected:

- *Back and Forward work inside a locked tab* (what the tab's history is
  for). Rejected: the tab then shows a folder it was not locked on, and
  the user has two rules to remember.
- *A locked tab refuses to navigate* with a message. Rejected: the user
  asked for the folder and gets a dialog; one click more to open a tab.

Decided inside: the tick cuts the history at the moment it is set, also
through `setTabLocked` and the restart path (where the history is one
entry already, so nothing is lost). A locked tab's new tab goes **right
after** it, not at the end, so the pair stays together.

## §C Decision 2: how "keep open" is shown

Recommended: **the pin replaces the "×".** A kept tab has no close
button; in its place sits a 16×16 pin button that unticks Keep tab open
when clicked. The lock icon sits on the left side of the tab.

Reasons: the state is visible without colour (§E of the SPEC), the way
back is one click and does not need the menu, and `closeTab` keeps one
refusal to make. The alternative — hiding the "×" and leaving the tab
bare — gives no sign and no way back but the menu.

`closeTab` (`PaneWidget.cpp:707-726`) gains one refusal next to the
last-tab one: a kept tab is not closed, silently, by any caller. No
message: the pin on the tab says why.

## §D Decision 3: the slice to cut if the run runs long

The seven requirements split cleanly in two, and the second half carries
all the risk that is not probed (§J):

| Half | Requirements | Milestones | Risk |
|---|---|---|---|
| The menu and the ticks | REQ-001, 002, 003, 004 | M1-M3 | Low: existing code, existing test seams |
| Drags on the bar | REQ-005, 006, 007 | M0, M4-M6 | Medium: new drop site; REQ-007 rests on Qt behaviour taken from documentation |

Recommended: run all seven, in that order. **If the run has to be cut,
REQ-007 (drag a tab to the other pane) goes first**, then REQ-006; the
first half stands alone and is useful on its own. M0 (the probe) is
done before any of the second half is written, so the cut is known early.

## §E Decision 4: where the ticks and the closed list live

Recommended:

- **Restart state.** The two ticks follow the index-for-index list form
  `SPEC-SESS-001` uses for the tab names: two more lists beside
  `panes/<n>/tabs`, working names `panes/<n>/locked` and
  `panes/<n>/kept`, each entry `1` or empty. SESS-001 names its own key
  `panes/<n>/tabNames`; the three lists sit side by side. An old file has
  neither
  key and reads as nothing locked, nothing kept. **The key names are
  whatever SESS-001 ships**; they are fixed at M0, not here. SESS-001
  is a draft in the `WT-work-spaces` worktree and has no folder on
  `main` yet (plan audit 1, D9) — another reason the run waits.
- **Closed list: in memory, per pane.** `QList<ClosedTab>` in
  `PaneWidget`, newest last, cut to ten on insert. Not in `QSettings`:
  the restart opens what was open, and a list of closed tabs that
  outlives the app is a recent-folders feature under another name.
- **Workspaces** (`workspaces/items`, WORK-001) are not grown: a
  workspace keeps folder and name, and applying one drops the ticks and
  leaves the closed list alone.

Alternative named: storing the ticks inside `workspaces/items`' tab
entries (the plan of WORK-001 offers it). Rejected for this SPEC: it
changes what a saved workspace means, and the roadmap gives workspaces
no such item.

## §F Decision 5: the menu items and their keys

Recommended:

- **The tab's context menu** (right-click on a tab): New tab, Rename…,
  Lock tab (ticked), Keep tab open (ticked), Reopen closed tab, —, Close
  tab, Close other tabs. No keys of their own: `Ctrl+Shift+T` is Folder
  tree (`MainWindow.cpp:325`), and the menu is one right-click away.
- **File menu:** *Reopen closed tab* with `Ctrl+Shift+W`, right after
  Close tab (`:508`). The key is free (grep `Ctrl+Shift+W`: nothing);
  it sits beside Ctrl+W the way Ctrl+Shift+Tab sits beside Ctrl+Tab.
- No item for Lock, Keep or Close others outside the tab menu.

## §G File-by-file plan

### G.1 `[CREATE]` `src/panels/TabBar.{h,cpp}` — a `QTabBar` subclass

`PaneWidget`'s bar becomes a `TabBar`. It owns the three drag behaviours
and emits; `PaneWidget` decides.

```cpp
class TabBar : public QTabBar {
    Q_OBJECT
public:
    explicit TabBar(QWidget *parent = nullptr);

    // The wait before a drag held over a tab switches to it.
    void setHoverSwitchInterval(std::chrono::milliseconds ms);

signals:
    void tabContextMenuRequested(int index, const QPoint &globalPos);
    void filesHovered(int index, bool entered);   // -1: left the tabs
    void hoverSwitch(int index);
    void filesDropped(int index, const QMimeData *mime, Qt::KeyboardModifiers mods);
    void tabDroppedOut(int index, Qt::KeyboardModifiers mods);  // test seam

protected:
    void mousePressEvent(QMouseEvent *) override;    // remembers the pressed tab
    void mouseMoveEvent(QMouseEvent *) override;     // drag-out
    void dragEnterEvent(QDragEnterEvent *) override;
    void dragMoveEvent(QDragMoveEvent *) override;
    void dragLeaveEvent(QDragLeaveEvent *) override;
    void dropEvent(QDropEvent *) override;
    virtual void performTabDrag(int index, Qt::KeyboardModifiers mods);  // runs QDrag

private:
    int m_pressed = -1;
    QPoint m_pressPos;
    int m_hovered = -1;
    QTimer m_hover;                         // the hover-switch wait
    std::chrono::milliseconds m_hoverInterval{600};
};
```

- **Drop on a tab** (M4): `setAcceptDrops(true)`. A drag with urls over
  tab `tabAt(pos)` is accepted and the tab is marked `dropping=true`
  (a dynamic property; one rule in the style sheet, §G.5). `dragMove`
  restarts the hover clock when the tab under the pointer changes;
  `dragLeave`, `drop` and leaving the tabs clear it. The drop emits
  `filesDropped`; the rule is not decided here.
- **Hover switch** (M5): a `QTimer` on the bar (`m_hover`), single-shot
  with the interval, started when a file drag enters a tab, stopped when
  it moves to another tab (and restarted there), leaves the tabs, or is
  dropped. A timer and not a check inside `dragMoveEvent`: a drag held
  perfectly still sends no move event, and the switch has to come anyway.
  Its timeout makes the tab under the pointer current. The interval is a
  setter so tests set it to a few milliseconds.
- **Drag-out** (M6): `mousePressEvent` stores `tabAt(pos)` and the
  position, then calls the base. `mouseMoveEvent`, with the left button
  held, a stored tab and the pointer outside `rect()` by more than
  `QApplication::startDragDistance()`, calls `performTabDrag` and then
  sends itself the release the base is still waiting for, so the bar's
  own move ends. `performTabDrag` is virtual for the tests, the seam
  `FileView::performDrag` opened (`FileView.h:103-105`).
- **Context menu** (M2): `setContextMenuPolicy(Qt::CustomContextMenu)`;
  `customContextMenuRequested` → `tabAt(pos)`; a press on a tab with the
  right button also counts (the menu key is not in scope).

### G.2 `[MODIFY]` `src/panels/PaneWidget.{h,cpp}`

- **`Tab`** (`PaneWidget.h:175-180`) gains `bool locked = false; bool
  kept = false;`. `TabState` (`WORK-001`) is not grown: it is what a
  workspace stores.
- **New private state:** `struct ClosedTab {QString path, title; bool
  locked = false, kept = false;}` and `QList<ClosedTab> m_closed`.
- **`insertTab(int index, const QString &path, const QString &title,
  const QString &select = {})`**: the body of `addTab`
  (`PaneWidget.cpp:655-683`) with an index; `addTab` calls it at the
  end. It makes the tab current, as today. The lock and pin buttons are
  made here, beside the close button (`:676`).
- **`setTabLocked(int, bool)` / `setTabKept(int, bool)`** (public): set
  the flag, cut or keep the history (§B), swap the "×" and the pin, emit
  `stateChanged()`.
- **`showFolder`** (`:766-786`): the lock branch of §B. Note the
  `currentChanged` lambda (`:340-350`) clears `m_selectNext`; the file
  to select is passed into `insertTab` and set after the switch.
- **`closeTab`** (`:707-726`): refuses a kept tab; pushes a `ClosedTab`
  when it really closes; trims to ten.
- **`reopenClosedTab()`**, `canReopenClosedTab()`: `insertTab(current
  + 1, …)` with the ticks, `m_closed.removeLast()`. The folder is not
  tested for existence — the restore path does not either.
- **`closeOtherTabs()`**: from the end down to 0, `closeTab(i)` for
  `i != current` (a kept tab refuses itself).
- **The menu** (M2): a `QMenu` built on request; Rename calls the
  existing `renameTab`, New tab `addTab()`.
- **`setTabStates`** (WORK-001's function): rebuilds through
  `insertTab` and `setTabLocked/Kept`, so a bar it rebuilds carries the
  buttons. Its `TabState` has no ticks: the rebuilt tabs are plain.
- **`tabFlags()` / `setTabFlags(const QVector<...> &)`** (M3): what the
  restart reads and writes; a small `struct TabFlags {bool locked, kept;}`.
- **A pane as a drop site** (M6): `setAcceptDrops(true)` on the
  `PaneWidget` itself; `dragEnterEvent` accepts
  `application/x-rust-commander-tab` **only from the other pane** (`event->source()`
  is a `TabBar` whose `PaneWidget` is not `this`); `dropEvent` inserts
  at `tabAt` when the drop is on the bar, else at the end. The source is
  found through the drag, never through a pointer to the sibling
  (research §5).
- **`takeTab` / copy at drop** (M6): the tab is found at the far end by
  its close or pin button — captured when the drag starts, looked up
  among `m_tabs->tabButton(i, RightSide)` at the drop — because the
  bar's own move may have shifted the index on the way out. A move takes
  the whole `Tab` (history included); a copy makes a fresh one with
  path, title and ticks. A pane with one tab refuses a move, not a copy.
- **The transfer tail** (M4): the second half of `dropped`
  (`PaneWidget.cpp:1390-1428`), from the ask menu to `m_runner.move` /
  `copy`, becomes `startTransfer(paths, targetFolder, action, ask)`;
  `dropped` and the tab drop both call it. The defer stays with it.

### G.3 `[MODIFY]` `src/panels/FileView.{h,cpp}`

One helper out of `dropEvent` (`FileView.cpp:920-954`), with the
decision at `:941-944` moved, not copied:

```cpp
// What a drop of these files means under these keys. ask: the user chooses.
static Qt::DropAction dropAction(const QMimeData &mime,
                                 Qt::KeyboardModifiers mods, bool *ask);
```

`dropEvent` calls it; so does `TabBar`'s drop before it emits. Nothing
else in the file changes. **THUMB-001 is rewriting the file**: the run
re-reads it first and takes the helper out of THUMB's version.

### G.4 `[MODIFY]` `src/app/Settings.{h,cpp}`, `src/app/MainWindow.{h,cpp}`

- **`Settings`** (M3): `tabFlags(int pane)` / `setTabFlags(int pane, const
  QVector<TabFlags> &)` in the list form of §E, beside `tabPaths`
  (`Settings.cpp:91-99`). Written where the paths are
  (`MainWindow::closeEvent`, `:932-933`).
- **`MainWindow`** (M2, M3): `a.reopenTab` "Reopen closed tab"
  `Ctrl+Shift+W` next to `closeTab` (`:341`), in the File menu after it
  (`:508`); the startup applies `setTabFlags` after each `addTab`
  (`:126-131`); the close event saves the flags.

### G.5 `[MODIFY]` `src/app/Theme.cpp`, `resources/resources.qrc`, two SVGs

- `QTabBar::tab[dropping="true"]` gets the hover background (`@hover@`),
  `Theme.cpp:142-149`, the same look a folder row gets under a drag.
- Lucide `lock` and `pin` (ISC, as the other 37) as
  `resources/icons/lock.svg` and `pin.svg`, each an entry in
  `resources.qrc`. Loaded through `Icons::icon` like the rest
  (`src/app/Icons.h:10-15`). The SVG text is taken from the Lucide
  release at the run and its source written in the file header, as the
  existing icons do.

### G.6 `[MODIFY]` `CMakeLists.txt`

`TabBar` joins the `panels` sources (one line). No new test program.

## §H Test plan per requirement

Baselines measured at `cce646d` (2026-12-05): `17/17`; `test_panewidget`
44 passed, `test_mainwindow` 42, `test_fileview` 18. WORK-001's branch
adds 3 and 7 to the first two before this SPEC runs, so the run
re-measures and the "after" figures below shift by what has landed.

| REQ | Test | Program | Milestone |
|---|---|---|---|
| 002 | `aLockedTabOpensAnotherFolderInANewTab` — navigateTo on a locked tab: two tabs, the new one current, after it, unlocked | panewidget | M1 |
| 002 | `lockingKeepsTheTabOnOneFolder` — Back and Forward do nothing after locking; unlock records again | panewidget | M1 |
| 003 | `aKeptTabRefusesToClose` — `closeTab` and `closeCurrentTab` leave it; the pin shows, the "×" does not | panewidget | M1 |
| 001 | `theTabMenuTogglesLockAndKeep` — a right-click sent on a tab: the seven items in order; the ticks untick and tick | panewidget | M2 |
| 001 | `theTabMenuGreysWhatItCannot` — one tab: three items disabled | panewidget | M2 |
| 004 | `closeOthersSparesTheKeptTabs` — three tabs, one kept: the current and the kept stay | panewidget | M2 |
| 004 | `aClosedTabComesBackWithItsNameAndTicks` | panewidget | M2 |
| 004 | `theClosedListHoldsTen` — twelve closed, ten reopen, in reverse | panewidget | M2 |
| 004 | `aWorkspaceApplyLeavesTheClosedList` — `setTabStates` after a close | panewidget | M2 |
| 004 | `reopenClosedTabHasItsKey` — `Ctrl+Shift+W` | mainwindow | M2 |
| 002, 003 | `lockedAndKeptTabsSurviveARestart` — close, build a second `MainWindow` (the pattern of `tabsAndDividerAreSavedOnClosing`, `tests/mainwindow.cpp:605-639`) | mainwindow | M3 |
| 002, 003 | `anOldSettingsFileHasNoTicks` — paths only, no names key: nothing locked or kept | mainwindow | M3 |
| 005 | `theDropRuleIsOneFunction` — `FileView::dropAction`: Ctrl, Shift, none, outside source | fileview | M4 |
| 005 | `aFileDropOnATabLandsInItsFolder` — uri-list on tab 2's rect; the file is in tab 2's folder; tab 1 still current | panewidget | M4 |
| 005 | `aTabDropFollowsTheModifiers` — Shift moves; the app's own format asks (Escape the menu as `:822-847` does) | panewidget | M4 |
| 005 | `aFolderDroppedOnItsOwnTabDoesNothing` | panewidget | M4 |
| 006 | `aDragHeldOverATabSwitchesToIt` — a few milliseconds' interval, enter, then `QTRY` for the switch; leave, then the wait: nothing further | panewidget | M5 |
| 006 | `aDragMovingToAnotherTabRestartsTheWait` — tab 2 entered, then tab 3 inside the interval: only tab 3, once | panewidget | M5 |
| 007 | `aTabDroppedOnTheOtherPaneMovesThere` — two `PaneWidget`s in one widget; a `TabBar` subclass overriding `performTabDrag` to record, then a synthetic drop on the other pane | panewidget | M6 |
| 007 | `aTabDroppedWithCtrlIsCopied` | panewidget | M6 |
| 007 | `theLastTabIsNotMovedToTheOtherPane` — the copy still works | panewidget | M6 |

Expected after the run: **panewidget 44 -> 61 (+17), mainwindow 42 -> 45
(+3), fileview 18 -> 19 (+1)**, suite still 17/17 — plus whatever
WORK-001 and the others added before. `acceptance.md` §D has sixteen
criteria (the Tier M ceiling) over those 21 tests, AC-001 to AC-016. Tests per milestone: M1 3, M2 7, M3 2, M4 4,
M5 2, M6 3. Every new test is written first and seen to fail
(RED) on the reason it names, not on a missing symbol.

## §I Milestones (RED -> GREEN)

| M | Does | Ends with |
|---|---|---|
| M0 | The probe (§J-1): a throwaway check, on the run's branch, deleted before the first commit. Re-reads every line number on the new `main`; fixes the keys of §E; checks the lock button on a tab's left side (`QTabBar::LeftSide`) beside the pane's own "×" and the new pin | A yes/no for REQ-007, written into `progress.md` |
| M1 | Flags on `Tab`, `insertTab`, `setTabLocked` / `setTabKept`, the lock branch in `showFolder`, `closeTab`'s refusal, the two icons | 3 tests green |
| M2 | `TabBar` with the context menu, `closeOtherTabs`, the closed list, `reopenClosedTab`, the File-menu item | 7 tests green |
| M3 | `Settings::tabFlags`, save at quit, apply at start | 2 tests green |
| M4 | `FileView::dropAction`, the transfer tail, drops on a tab | 4 tests green |
| M5 | The hover switch | 2 tests green |
| M6 | Drag-out and the pane as a drop site | 3 tests green |
| M7 | The full suite, the counts of §H, the review list | `progress.md` §E |

M1-M3 are the first half of §D and are valuable without M4-M6.

## §J Hazards

1. **The drag-out is not probed.** A movable `QTabBar` owns the press and
   moves the tab as the pointer goes. The plan takes the drag over when
   the pointer is past the bar and sends the release afterwards. That is
   read from the Qt documentation, not tried. **M0 settles it.** If the
   takeover leaves the bar in a bad state (a stuck move, a tab that jumps
   on the next press), REQ-007 is reported to the owner with the probe's
   result; it is not worked around by a copy of the bar's internals.
2. **A tab shifted on the way out.** The bar's own move may have pushed
   the tab to the end of the bar before the drag leaves it. The drop
   finds the tab by its button (G.2), not by the index captured at the
   press. If the drag is cancelled the tab stays where the bar put it —
   the same as a reorder that ended at the edge. Accepted; not undone.
3. **`currentChanged` clears `m_selectNext`** (`PaneWidget.cpp:340-350`),
   so a file opened on a locked tab would lose the file to select. The
   select is set after the switch, inside `insertTab`.
4. **`setTabStates` rebuilds the bar** (WORK-001). If it does not go
   through `insertTab`, a workspace applied leaves tabs without the lock
   and pin buttons. Checked at M0 on the merged code.
5. **`FileView` under a tab drag.** The tab drag carries no urls. If the
   file list accepts a drag it cannot read, the drop never reaches the
   pane. `dropIsPossible` wants local urls (`FileView.cpp:243-254`), so
   it should ignore. **Verified in plan audit 1:** `dropIsPossible`
   returns false without urls (`FileView.cpp:245-248`) and the view
   calls `event->ignore()` (`:907-911`), so the drop reaches the pane.
   Closed; M0 still sends one synthetic drag as a guard.
6. **`tabAt` and the side buttons.** A press on the "×" is also inside
   the tab (`tabAt` covers the whole tab). The close and pin buttons take
   the press first as child widgets, which is what the "×" relies on
   today (`:687-705`). Checked at M0 for the new buttons.
7. **THUMB-001's rewrite of `FileView`**: merge order, §0.
8. **Offscreen platform**: a drag held over a tab is tested with
   synthesized `QDragMoveEvent`s and an interval of a few milliseconds, not with a real
   drag; a real one is checked once by hand on macOS at M7 and said so in
   `progress.md`.
9. **Mac keys**: `Ctrl+Shift+W` arrives as Cmd+Shift+W there; the test
   goes through `pressSequence` as the other key tests do
   (`tests/mainwindow.cpp`).

## §K Residual risks

- The lock cuts the history; a user who locks a tab to *come back* to
  where they were loses Back. Stated in the SPEC (§B), not hidden.
- Two `QToolButton`s per tab make a tab wider; with many tabs the bar
  scrolls sooner.
- The closed list is per pane and in memory; swap panes (Ctrl+U) moves
  the list with the pane, since the pane is re-parented whole.

## §L Files to modify

`src/panels/PaneWidget.{h,cpp}`, `src/panels/TabBar.{h,cpp}` (new),
`src/panels/FileView.{h,cpp}`, `src/app/Settings.{h,cpp}`,
`src/app/MainWindow.{h,cpp}`, `src/app/Theme.cpp`,
`resources/resources.qrc`, `resources/icons/lock.svg`,
`resources/icons/pin.svg` (both new), `CMakeLists.txt`,
`tests/panewidget.cpp`, `tests/mainwindow.cpp`, `tests/fileview.cpp`,
`README.md` (sync phase).

## §M MX tag plan

- `@MX:NOTE: [SPEC-TABS-001]` + `@MX:REASON:` on the lock branch of
  `showFolder`: why the history is cut at the lock.
- `@MX:WARN: [SPEC-TABS-001]` + `@MX:REASON:` on `TabBar::mouseMoveEvent`:
  the release sent to the base after the drag, and what breaks without it.
- `@MX:NOTE: [SPEC-TABS-001]` on the tab found by its button at the drop.
- `@MX:ANCHOR: [SPEC-TABS-001]` on `FileView::dropAction`: the one rule
  for a drop.

## §N Git environment

Nothing created at plan time. The run is a branch cut from the `main` of
§0, in a worktree by the owner's choice (`/moai run SPEC-TABS-001
--solo`; Tier M is one implementer).

## §O Exclusions

Listed in `spec.md` §F. Not here even if easy: drops on the empty bar,
ticks in workspaces, a persisted closed list, a shortcut editor entry.
