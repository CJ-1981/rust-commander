# SPEC-UI-001 (compact)

Full text: `spec.md`, `plan.md`.

## Requirements (7; Tier S ceiling 8)

- REQ-UI-001 — The tree's model shall hold every folder, whatever the preference for hidden files is; while hidden files are on, the tree shall show every folder.
- REQ-UI-002 — When the pane shows a folder below hidden folders, the tree shall outline it and bring its row into view; while hidden files are off, a hidden folder shall have a row only when it is the folder shown or one of its ancestors.
- REQ-UI-003 — When the user clicks a folder in the tree, the pane shall show it; when the folder shown leaves a hidden folder's subtree, the tree shall drop that folder's row.
- REQ-UI-004 — When the user switches hidden files on or off, the tree shall apply it, the row of the folder shown shall stay current and in view, and the file list shall show or hide hidden entries exactly as before this change.
- REQ-UI-005 — `theFolderTreeFollowsAndClicksNavigate` shall run without a skip, look the click target up by path through the tree's model, and leave the folder-tree setting off.
- REQ-UI-006 — `test_panewidget` shall report 31 passed, 0 failed, 0 skipped off screen on macOS (29 test functions + `initTestCase` + `cleanupTestCase`); all 16 CTest tests shall pass after a full build; five runs of `test_panewidget` in a row shall each exit 0.
- REQ-UI-007 — Only `src/panels/PaneWidget.cpp`, `src/panels/PaneWidget.h`, `tests/panewidget.cpp` change; no Qt API that does not exist in Qt 6.5.

## Acceptance criteria (8; spec.md §3)

- AC-001 (REQ-UI-002) Given hidden files off and the tree shown, when the pane shows a folder below a hidden-flag ancestor, then within 8000 ms the current tree row is that folder, and within 8000 ms more the row lies in the viewport.
- AC-002 (REQ-UI-001, REQ-UI-002) Given hidden files off and the pane at `a/b`, when the rows are read, then there is no tree row for `a/.dotc` although the source model has an index; on macOS a tree row for `/var` (ancestor of the folder shown) exists and none for `/usr` (hidden flag, not an ancestor), the source model having an index for both.
- AC-003 (REQ-UI-002) Given hidden files off, when the pane shows `a/.dotc/y`, then within 8000 ms `.dotc` has a row and `y` is current; back at `a/b`, then within 8000 ms `.dotc` has no row.
- AC-004 (REQ-UI-001, REQ-UI-004) Given hidden files off at `a/b`, when `toggleHidden()` runs, then within 8000 ms `.dotc` has a row and the list names `.secret` (as today with hidden files on); again, then within 8000 ms the row is gone, `b` is still current and in the viewport, and the list does not name `.secret`.
- AC-005 (REQ-UI-003, REQ-UI-005) Given the tree shown at `a/b`, when `clicked` is emitted with the by-path row for `a` (through the tree's model), then the pane shows `a` within 8000 ms, and the tree is hidden at the end.
- AC-006 (REQ-UI-005) Given the test source, when read, then the tree test has no `QSKIP` and no comment on the old defect, and ends with `toggleFolderTree()` and a check that the tree is hidden.
- AC-007 (REQ-UI-006) Given the build, when run off screen, then `Totals: 31 passed, 0 failed, 0 skipped`, exit 0 (Windows: `30 passed, 0 failed, 1 skipped`, CI only); five runs each exit 0; the CTest suite reports `100% tests passed, 0 tests failed out of 16`.
- AC-008 (REQ-UI-007) Given the working tree, when `git diff --name-only -- src tests CMakeLists.txt` runs, then the output is exactly the three files, and `tests/panewidget.cpp` versus `HEAD` still carries SPEC-TEST-001's changes (25 test functions under `private slots:`, no `PROBE before Space`); in `PaneWidget.cpp` every `beginFilterChange`/`endFilterChange` call lies inside the Qt 6.10 guard with `invalidateFilter()` in its `#else`, and no such call is added to any other file under `src/`.

Traceability: AC-001 -> REQ-UI-002; AC-002 -> REQ-UI-001, 002; AC-003 -> REQ-UI-002; AC-004 -> REQ-UI-001, 004; AC-005 -> REQ-UI-003, 005; AC-006 -> REQ-UI-005; AC-007 -> REQ-UI-006; AC-008 -> REQ-UI-007. Every REQ-UI-001 … 007 is covered.

## Files to modify

- [MODIFY] `src/panels/PaneWidget.cpp` — proxy class, click handler, `layoutChanged` re-sync, permanent `QDir::Hidden`, `toggleHidden()`, `syncTree()`.
- [MODIFY] `src/panels/PaneWidget.h` — forward declaration, `m_treeProxy` member.
- [MODIFY] `tests/panewidget.cpp` — remove the `QSKIP`, proxy-aware click target, four new tests.

## Exclusions (What NOT to build)

- Option A (reparent over hidden folders) and option C (always show everything).
- A custom tree model; hiding rows inside `FolderTreeModel`.
- Clearing `m_treeSyncPath`; the autofs stall on `/home`.
- Any `README.md` edit (optional follow-up sentence).
- Windows-specific code; `CMakeLists.txt`; other tests; SPEC-TEST-001's documents.
