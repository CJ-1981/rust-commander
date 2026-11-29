---
id: SPEC-UI-001
title: "Folder tree follows into hidden folders: the preference for hidden files is applied at display level"
version: "0.2.0"
status: draft
created: 2026-11-29
updated: 2026-11-29
author: MoAI (manager-spec)
priority: P1
phase: "v0.3.1 target"
module: "src/panels/PaneWidget.cpp"
lifecycle: spec-anchored
tags: "ui, panewidget, folder-tree, hidden-files, bugfix"
tier: S
depends_on: [SPEC-TEST-001]
---

# SPEC-UI-001 — The folder tree follows into hidden folders

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-11-29 | MoAI (manager-spec) | Initial draft (plan-phase, Tier S) |
| 2026-11-29 | MoAI (manager-spec) | Revision after plan-audit iteration 1 (FAIL, 0.69): requirements consolidated 13 -> 7 and criteria 10 -> 8 (Tier S ceiling); the macOS clause of AC-002 corrected (`/var` is an ancestor of the fixture, `/usr` is the hidden folder that is not); file-list requirement reworded; `~/Library` example replaced; test count in the plan corrected; compact uses full IDs; settled bound and Qt 6.5 check added |

## §1 Overview

The folder tree of a pane (`PaneWidget`) cannot show a folder that lies
below a hidden one. With hidden files off (the default), the tree's model
drops every hidden folder. On macOS two kinds of folder are hidden: those
that carry the BSD `hidden` flag (`/var`, `/private`, `/tmp`, `/usr`, …)
and dot-named ones such as `~/.config`. The chain from the root to such a
folder is then broken, the tree does not follow the folder shown, and the
folder cannot be clicked in the tree. The temporary directory of the test
fixture lies below `/var`, so the tree test
`theFolderTreeFollowsAndClicksNavigate` is skipped since SPEC-TEST-001.

The cause: the preference for hidden files is applied in the model's filter
(`src/panels/PaneWidget.cpp:234-235`, re-applied in `toggleHidden()`,
`:996-997`), so hidden folders are not in the model at all.

The fix: every folder stays in the tree's model, and the preference decides
which rows the tree shows.

### Problem statement

As the user, I want the folder tree to follow the folder shown even when it
lies below a hidden folder, so that I can see where I am and click folders
around it.

### Goals

- The tree follows and outlines any folder that exists, hidden ancestors
  included, whatever the hidden-files preference is.
- With hidden files off, the tree does not show hidden folders, except for
  the chain from the root to the folder shown.
- With hidden files on, the tree shows every folder, as today.
- The skipped tree test runs again and passes; SPEC-TEST-001's deferred
  behaviours (REQ-TEST-003, REQ-TEST-005) are restored here.

## §2 Background

- Defect: `src/panels/PaneWidget.cpp:234-235` (filter), `:996-997`
  (`toggleHidden`), `:1030-1046` (`syncTree`, gives up on an invalid
  index). The tree is a `QTreeView` over `FolderTreeModel`
  (`:43-51`), rooted at `/` (`:233`, `:240`).
- Default preference: `Settings::showHidden()` is false
  (`src/app/Settings.cpp:31-34`).
- Precedent: the file list already keeps hidden entries in its model and
  hides them in its proxy (`src/panels/FileModel.cpp:131`, `:139`;
  `src/panels/FileProxyModel.cpp:24-30`, `:89-99`).
- Skipped test: `tests/panewidget.cpp:185-220` (`QSKIP` at `:191-193`).
- Design decisions and rejected options: `progress.md` (interview answers)
  and `plan.md`.

## §3 Requirements and acceptance criteria (GEARS)

Delta markers: this SPEC is `[MODIFY]` on three existing files. Seven
requirements and eight criteria, within the Tier S ceiling (8 each).

### Requirements

- **REQ-UI-001** — The folder tree's model shall hold every folder of the
  file system, whatever the preference for hidden files is; while hidden
  files are on, the folder tree shall show every folder.
- **REQ-UI-002** — When the pane shows a folder that lies below one or more
  hidden folders, the folder tree shall outline that folder and bring its
  row into view; while hidden files are off, the folder tree shall show no
  row for a hidden folder, except for a hidden folder that is the folder
  shown or one of its ancestors.
- **REQ-UI-003** — When the user clicks a folder in the tree, the pane shall
  show that folder; when the folder shown stops to lie in a hidden folder's
  subtree, the folder tree shall drop that hidden folder's row again.
  (Restores SPEC-TEST-001 REQ-TEST-003.)
- **REQ-UI-004** — When the user switches hidden files on or off, the folder
  tree shall apply the new preference, the row of the folder shown shall
  stay the current row and stay in view, and the list of files shall show
  or hide hidden entries exactly as it did before this change.
- **REQ-UI-005** — The test `theFolderTreeFollowsAndClicksNavigate` shall
  run without a skip, shall look the folder to click up by its path through
  the tree's model, and shall leave the folder-tree setting off afterwards.
  (Restores SPEC-TEST-001 REQ-TEST-004 and REQ-TEST-005.)
- **REQ-UI-006** — When `test_panewidget` is built and run off screen on
  macOS, it shall report 31 passed, 0 failed, 0 skipped (29 test functions
  plus `initTestCase` and `cleanupTestCase`; 4 new test functions); when
  the full CTest suite is run after a full build, all 16 tests shall pass;
  when `test_panewidget` is run five times in a row, each run shall exit 0.
- **REQ-UI-007** — The change shall not touch any code file other than
  `src/panels/PaneWidget.cpp`, `src/panels/PaneWidget.h` and
  `tests/panewidget.cpp`, and shall not use any Qt API that does not exist
  in Qt 6.5 (the project's minimum; tested on 6.10.3).

### Acceptance criteria (inline, Given / When / Then)

- **AC-001** (REQ-UI-002) Given the app with hidden files off and the
  folder tree shown, when the pane shows a folder below a hidden-flag
  ancestor (the test fixture lives below `/var` on macOS), then the tree's
  current row carries that folder's name within 8000 ms, and within
  8000 ms more the row lies inside the tree's viewport.
- **AC-002** (REQ-UI-001, REQ-UI-002) Given hidden files off and the pane
  at `<home>/a/b`, when the rows under `a` and under the root are read,
  then there is no tree row for `<home>/a/.dotc` although the source model
  has an index for it; on macOS there is a tree row for `/var` (an
  ancestor of the folder shown) and none for `/usr` (hidden flag, not an
  ancestor), although the source model has an index for both.
- **AC-003** (REQ-UI-002) Given hidden files off, when the pane shows
  `<home>/a/.dotc/y`, then the tree has a row for `.dotc` and its current
  row is `y` within 8000 ms; when the pane goes back to `<home>/a/b`, then
  `.dotc` has no row within 8000 ms.
- **AC-004** (REQ-UI-001, REQ-UI-004) Given hidden files off and the pane
  at `<home>/a/b`, when `toggleHidden()` is called, then within 8000 ms
  the tree has a row for `<home>/a/.dotc` and the file list names
  `.secret` (as it does today with hidden files on); when `toggleHidden()`
  is called again, then within 8000 ms the row is gone, the current tree
  row is still `b` and lies in the viewport, and the file list does not
  name `.secret`.
- **AC-005** (REQ-UI-003, REQ-UI-005) Given the tree shown and the pane at
  `<home>/a/b`, when `clicked` is emitted with the tree's row for
  `<home>/a`, looked up by path through the tree's model, then the pane
  shows `<home>/a` within 8000 ms, and at the end of the test the tree is
  hidden.
- **AC-006** (REQ-UI-005) Given the source of `tests/panewidget.cpp`, when
  it is read, then `theFolderTreeFollowsAndClicksNavigate` has no `QSKIP`
  and no comment on the old defect, and the tree test ends with
  `toggleFolderTree()` and a check that the tree is hidden.
- **AC-007** (REQ-UI-006) Given the build, when `test_panewidget` runs off
  screen, then the log ends with `Totals: 31 passed, 0 failed, 0 skipped`
  and the exit status is 0; when it runs five times in a row, then every
  run prints exit status 0; when the CTest suite runs after
  `cmake --build build`, then it reports `100% tests passed, 0 tests failed
  out of 16`. (On Windows the totals line is `30 passed, 0 failed,
  1 skipped`, CI only.)
- **AC-008** (REQ-UI-007) Given the working tree after the change, when
  `git diff --name-only -- src tests CMakeLists.txt` runs, then the output
  is exactly `src/panels/PaneWidget.cpp`, `src/panels/PaneWidget.h`,
  `tests/panewidget.cpp`, and the diff of `tests/panewidget.cpp` against
  `HEAD` still carries SPEC-TEST-001's changes (all 25 test functions of
  that SPEC under `private slots:` in that file, no `PROBE before Space`);
  when `src/panels/PaneWidget.cpp` is searched, then every
  `beginFilterChange` and `endFilterChange` call lies inside a
  `QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)` block that has an
  `invalidateFilter()` in its `#else` (the pattern of
  `src/panels/FileProxyModel.cpp:33-41`), and no `invalidateFilter()`,
  `beginFilterChange()` or `endFilterChange()` call is added to any other
  file under `src/`.

### Commands

```sh
cmake --build build --target test_panewidget                       # exit 0
QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget > /tmp/test_panewidget.log 2>&1; echo "exit: $?"
grep -E '^Totals: ' /tmp/test_panewidget.log                       # 31 passed, 0 failed, 0 skipped
for i in 1 2 3 4 5; do QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget >/dev/null 2>&1; echo "run $i exit: $?"; done
cmake --build build
RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120
git diff --name-only -- src tests CMakeLists.txt
grep -n 'beginFilterChange\|endFilterChange\|invalidateFilter' src/panels/PaneWidget.cpp
grep -rn 'beginFilterChange\|endFilterChange\|invalidateFilter' src --include='*.cpp' --include='*.h'
```

### Traceability

| AC | Requirement(s) |
|---|---|
| AC-001 | REQ-UI-002 |
| AC-002 | REQ-UI-001, REQ-UI-002 |
| AC-003 | REQ-UI-002 |
| AC-004 | REQ-UI-001, REQ-UI-004 |
| AC-005 | REQ-UI-003, REQ-UI-005 |
| AC-006 | REQ-UI-005 |
| AC-007 | REQ-UI-006 |
| AC-008 | REQ-UI-007 |

Every requirement is covered: REQ-UI-001 by AC-002 and AC-004, REQ-UI-002
by AC-001 to AC-003, REQ-UI-003 by AC-005, REQ-UI-004 by AC-004,
REQ-UI-005 by AC-005 and AC-006, REQ-UI-006 by AC-007, REQ-UI-007 by AC-008.

## §4 Constraints

- Minimum Qt 6.5, tested on 6.10.3. No API that exists only from Qt 6.10.
- Three files change (REQ-UI-007); the proxy class lives in
  `src/panels/PaneWidget.cpp`, where `FolderTreeModel` is.
- No new thread, no disk scan of a folder's children to decide a row
  (that froze the GUI thread in probes: `/home` is an autofs trigger).
- Windows and Linux must build and pass; the new tests use a dot-named
  folder so that they hold on Linux, where no hidden flag exists.
- `README.md` already has unrelated uncommitted edits and is not touched.

## §5 Non-functional requirements

- Deciding whether a row is shown must not cost a `stat` call per row on
  the GUI thread where the model already knows (1879 calls were counted for
  one sync through a 770-entry directory with `QFileInfo(path).isHidden()`).
- No index of the tree's proxy may be kept across an event-loop turn or a
  refilter (3 crashes in 12 probe runs without that rule; 0 in 28 with it).

## §6 Risks and known residual limits (out of scope)

- `m_treeSyncPath` is never cleared after a successful sync, so every
  `directoryLoaded` — also one caused by the user expanding an unrelated
  folder — scrolls the tree back to the current folder.
- Expanding `/home` (an autofs trigger) with hidden files on may stall the
  GUI thread.

## §7 Out of Scope

### Out of Scope — other display options

- Option A: skip hidden folders and show their visible descendants under
  the nearest visible ancestor (a proxy cannot reparent rows; finding out
  which hidden folders have visible descendants froze the GUI thread in
  probes).
- Option C: always show every folder, hidden or not (about 20 rows at the
  root instead of 4).

### Out of Scope — model and platform code

- A custom tree model in place of `QFileSystemModel`.
- Any Windows-specific code (the Windows case is covered by the same
  mechanism; it is inferred, not probed).

### Out of Scope — residual defects

- Clearing `m_treeSyncPath` after a successful sync (see §6).
- The autofs stall on `/home`.

### Out of Scope — documentation

- The `README.md` edit (unrelated uncommitted edits are in the file). A
  sentence for the README is an optional follow-up.
- The documents of SPEC-TEST-001 (they name "the follow-up SPEC"; updating
  that pointer belongs to its own sync phase).

## §8 References

- `plan.md` — approach, milestones, hazards, MX tag plan.
- `spec-compact.md`, `progress.md`.
- `tests/mainwindow.cpp:766-779` — the folder-tree switch test that must
  keep passing.
