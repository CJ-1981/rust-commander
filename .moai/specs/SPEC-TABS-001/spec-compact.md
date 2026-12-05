# SPEC-TABS-001 — Compact

Tab lock, keep open, drops and drags on tabs. Tier M, `depends_on:
SPEC-WORK-001, SPEC-SESS-001` (both on `main` before the run), and the
run waits for `SPEC-THUMB-001`. Full form: `spec.md`, `plan.md`,
`acceptance.md`.

## Requirements

- **REQ-TABS-001** — right-click on a tab: New tab, Rename…, Lock tab,
  Keep tab open, Reopen closed tab, Close tab, Close other tabs; the
  ticks show the tab's state; three items disabled where they can do
  nothing.
- **REQ-TABS-002** — a locked tab is pinned to one folder: any other
  folder opens in a new, plain tab right after it; locking cuts Back
  and Forward down to that folder; lock icon before the "×"; rename,
  reorder and close still work.
- **REQ-TABS-003** — a kept tab shows a pin instead of the "×" and is
  not closed by Close tab or Close other tabs; the pin's click unticks.
  The last tab still stays.
- **REQ-TABS-004** — Close other tabs spares the kept ones and leaves
  the current tab current; every tab the user closed is remembered ten
  deep per pane, in memory, with folder, name and ticks; Reopen closed
  tab (`Ctrl+Shift+W`) puts it back after the current one, current; a
  missing folder is no dialog; a workspace apply leaves the list.
- **REQ-TABS-005** — files dropped on a tab go into that tab's folder
  by the file list's one rule (Ctrl copy, Shift/Alt move, own drag asks,
  foreign drag copies); no tab switch, no pane switch; a folder into
  itself is refused.
- **REQ-TABS-006** — a file drag held 600 ms on a tab makes it current;
  moving to another tab restarts the wait; leaving or dropping stops it;
  the active pane does not change.
- **REQ-TABS-007** — a tab dragged out of its bar carries the tab and
  no urls; dropped on the other pane it moves there with folder, name,
  history and ticks, at the tab under the pointer or at the end; with
  Ctrl it is copied; elsewhere nothing changes; one tab is not moved.

## Acceptance criteria

AC-001 locked tab opens another folder in a new tab (002) · AC-002 lock
keeps one folder, unlock records again (002) · AC-003 kept tab refuses
to close; pin and lock buttons (003) · AC-004 the tab menu toggles lock
and keep (001/002/003) · AC-005 the tab menu greys what it cannot (001)
· AC-006 close others spares kept tabs (004) · AC-007 a closed tab comes
back with name and ticks (004) · AC-008 the closed list holds ten (004)
· AC-009 a workspace apply leaves the closed list (004) · AC-010 reopen
has its key, in the File menu (004/001) · AC-011 ticks survive a
restart (002/003) · AC-012 an old settings file has no ticks (002/003)
· AC-013 the drop rule is one function (005) · AC-014 a file drop on a
tab lands in its folder (005) · AC-015 a tab drop follows the modifiers
(005) · AC-016 a folder dropped on its own tab does nothing (005) ·
AC-017 a drag held over a tab switches to it (006) · AC-018 moving to
another tab restarts the wait (006) · AC-019 a tab dropped on the other
pane moves there (007) · AC-020 with Ctrl it is copied (007) · AC-021 the
last tab is not moved, the copy still works (007) · AC-022 the tab mime
carries no urls (007) · AC-023 a drop on its own pane or elsewhere
changes nothing (007).

## Files to modify

- `[CREATE] src/panels/TabBar.{h,cpp}` — a `QTabBar` subclass: the
  context menu, drops on a tab, the hover timer, the drag-out
- `[MODIFY] src/panels/PaneWidget.{h,cpp}` — ticks on `Tab`,
  `insertTab`, the lock branch in `showFolder`, the kept refusal, the
  closed list, the pane as a drop site, the transfer tail
- `[MODIFY] src/panels/FileView.{h,cpp}` — `dropAction` taken out of
  `dropEvent`
- `[MODIFY] src/app/Settings.{h,cpp}`, `src/app/MainWindow.{h,cpp}` —
  the ticks at restart; Reopen closed tab in the File menu
- `[MODIFY] src/app/Theme.cpp`, `resources/resources.qrc`,
  `resources/icons/{lock,pin}.svg` (new), `CMakeLists.txt`
- `[MODIFY] tests/panewidget.cpp`, `tests/mainwindow.cpp`,
  `tests/fileview.cpp`. No new test program, no new dependency.

## Exclusions

Ticks in a saved workspace; the closed list after a restart; drops on
the empty bar or the "+" button; a tab dragged out of the window; tab
names at a restart (SESS-001); a setting for the hover time; a colour
for a locked tab; a shortcut for Lock, Keep or Close others.
