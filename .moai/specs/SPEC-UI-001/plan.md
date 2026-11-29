# SPEC-UI-001 — Implementation Plan

Tier S. Route A (main-direct, late-branch: no branch at plan time).
Development mode: `tdd` (`quality.yaml` `constitution.development_mode`),
applied as Reproduction-First: the restored tree test is the failing
reproduction. Line numbers are those of the working tree on 2026-11-29
(HEAD `9d54c0f` plus SPEC-TEST-001's uncommitted change to
`tests/panewidget.cpp`).

## §A Context

Three files change. The tree (`QTreeView *m_tree`) sits directly on
`FolderTreeModel` (`src/panels/PaneWidget.cpp:43-52`), whose filter drops
hidden folders while hidden files are off (`:234-235`, `:996-997`), so
`syncTree` (`:1030-1046`) gets an invalid index for anything below a hidden
folder. See `spec.md` §1-§2.

## §B Decision 1 (most likely to change): what the tree shows

Binding owner decision, option B:

| Hidden files | A hidden folder gets a row when |
|---|---|
| off | it is the folder shown, or an ancestor of it; otherwise no row |
| on | always (as today) |

Nothing else changes in the look of the tree. Rejected: option A (reparent
visible descendants over a hidden folder) and option C (always show all);
see `spec.md` §7 and `progress.md`.

## §C Decision 2: where the preference is applied

A `QSortFilterProxyModel` subclass sits between `m_tree` and
`FolderTreeModel`. The source model's filter always includes
`QDir::Hidden`; the proxy decides per row.

```cpp
// anonymous namespace of PaneWidget.cpp, beside FolderTreeModel
class FolderTreeProxy : public QSortFilterProxyModel {
public:
    void setCurrentFolder(const QString &folder);   // refilters when it changes
    void setShowHidden(bool show);                  // refilters when it changes
protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;
private:
    void refilter();
    bool m_showHidden = false;
    QString m_current;
};
```

- `filterAcceptsRow`: `m_showHidden` -> true. Else `p` = source row's file
  path; reject a row whose folder is hidden unless `m_current == p` or
  `m_current.startsWith(p + '/')`. A row that is not hidden is always
  accepted.
- Hiddenness of a row: prefer the source model's cached node info
  (`qobject_cast<QFileSystemModel *>(sourceModel())->fileInfo(idx).isHidden()`).
  HAZARD, see §H-3.
- Refilter: copy the guarded pattern of
  `src/panels/FileProxyModel.cpp:32-41` (`beginFilterChange()` /
  `endFilterChange()` only under `QT_VERSION >= 6.10.0`, otherwise
  `invalidateFilter()`), because the project minimum is Qt 6.5.
- `PaneWidget.h`: do NOT name `FolderTreeProxy` — the class stays in
  `PaneWidget.cpp`'s anonymous namespace (as `FolderTreeModel` does), and a
  global forward declaration cannot see it (build error, verified in the run
  phase). Follow the existing precedent instead: forward-declare
  `class QSortFilterProxyModel;` next to `class QFileSystemModel;` (`:14`)
  and add `QSortFilterProxyModel *m_treeProxy = nullptr;` after `m_treeModel`
  (`:203`), exactly as `m_treeModel` is declared as the base type
  `QFileSystemModel *` while the real object is a `FolderTreeModel`. Inside
  `PaneWidget.cpp` the member is assigned from a `new FolderTreeProxy(m_tree)`
  and the proxy-specific calls (`setCurrentFolder`, `setShowHidden`) go
  through a `static_cast<FolderTreeProxy *>(m_treeProxy)` or on the local
  pointer right after creation. The include of `<QSortFilterProxyModel>`
  goes into `PaneWidget.cpp`'s include block (between `<QPainter>` and
  `<QStyle>`, `:28-29`).

## §D Rewiring (file:line, before the edit)

| Site | Today | After |
|---|---|---|
| `PaneWidget.cpp:234-235` | filter with `Settings::showHidden()` | `QDir::AllDirs \| QDir::NoDotAndDotDot \| QDir::Hidden`, unconditional |
| `:236` | `m_tree->setModel(m_treeModel)` | create `m_treeProxy = new FolderTreeProxy(m_tree)`, `setSourceModel(m_treeModel)`, `setShowHidden(Settings::showHidden())`, `m_tree->setModel(m_treeProxy)` |
| `:240` | root index `m_treeModel->index("/")` | `m_treeProxy->mapFromSource(m_treeModel->index(QDir::rootPath()))` |
| `:122-124` | `navigateTo(m_treeModel->filePath(index))` | `navigateTo(m_treeModel->filePath(m_treeProxy->mapToSource(index)))` |
| `:127-131` | `directoryLoaded` re-sync | unchanged, plus a second connection, see §E M3 |
| `:996-997` | `setFilter(...)` in `toggleHidden()` | `m_treeProxy->setShowHidden(x)` then `syncTree(m_treeSyncPath)` |
| `:1030-1046` | `syncTree` | see below |
| `:1019` | `syncTree(m_model->path())` on showing the tree | unchanged |

`syncTree(folder)`, new order:

1. return when `!m_folderTree`;
2. `m_treeSyncPath = folder`;
3. `m_treeProxy->setCurrentFolder(folder)` FIRST — rows of newly accepted
   hidden ancestors do not exist in the proxy until the refilter;
4. `idx = m_treeProxy->mapFromSource(m_treeModel->index(folder))`; return
   when invalid (a level not loaded yet; the `directoryLoaded` re-sync
   comes round again);
5. `setCurrentIndex(idx)`, `scrollTo(idx, EnsureVisible)`, expand the
   ancestors, expand `idx` — as today, all within this one call.

## §E Dependencies

- **SPEC-TEST-001** (uncommitted in the working tree, `tests/panewidget.cpp`
  +20/-11 versus HEAD). This SPEC builds on it: the 25 restored slots, the
  by-path click target and its `#include <QFileSystemModel>`
  (`tests/panewidget.cpp:5`) are assumed present. Its deferred
  REQ-TEST-003 and REQ-TEST-005 are restored here as REQ-UI-003 and
  REQ-UI-005; its `QSKIP` (REQ-TEST-011) is removed here.
- If SPEC-TEST-001's change is reverted or changes shape, stop and report;
  do not re-create it inside this SPEC.

Criterion mapping: AC-001 (a), AC-002 (b), AC-003 (c), AC-004 (d) are the
four new tests of M4; AC-005 and AC-006 are the restored tree test
(M1, M2); AC-007 and AC-008 are the checks of M5. Requirements: REQ-UI-001
to 007 (`spec.md` §3).

## §F Milestones (Reproduction-First)

### M1 — Restore the tree test and watch it fail (RED)

1. `git status --porcelain` recorded: ` M .gitignore`, ` M README.md`,
   ` M tests/panewidget.cpp` (SPEC-TEST-001), tooling untracked.
2. In `tests/panewidget.cpp:185-220`: delete the comment (`:187-190`) and
   the `QSKIP` (`:191-193`). Change the by-path lookup at `:213-214` to go
   through the proxy: `qobject_cast<QAbstractProxyModel *>(tree->model())`
   is not available yet in M1 (the model is still the source), so in M1
   only the skip goes; keep the source-model lookup for the RED run.
3. Build and run. Expected failure: `theFolderTreeFollowsAndClicksNavigate`
  at the follow wait (`:207`, actual `""`, expected `"b"`), as in
   SPEC-TEST-001's M2. Any other outcome is a blocker to report.
4. Evidence: `progress.md` §E.2 (by manager-develop).

### M2 — Proxy, permanent filter, rewiring (GREEN)

1. `PaneWidget.h`: forward declaration and the `m_treeProxy` member.
2. `PaneWidget.cpp`: `FolderTreeProxy` (§C), the edits of §D.
3. `tests/panewidget.cpp:213-214`: the lookup goes through the proxy —
   ```cpp
   auto *treeFiles = qobject_cast<QFileSystemModel *>(proxy->sourceModel());
   folder = proxy->mapFromSource(treeFiles->index(other));
   ```
   with `proxy = qobject_cast<QAbstractProxyModel *>(tree->model())`,
   `QVERIFY(proxy)`; the 8000 ms bound and the validity check stay. Add
   `#include <QAbstractProxyModel>`.
4. Build, run. Expected: `27 passed, 0 failed, 0 skipped`.

### M3 — `layoutChanged` re-sync and `toggleHidden()`

1. Connect `m_treeProxy`'s `layoutChanged` (all arguments defaulted) to a
   QUEUED re-sync of `m_treeSyncPath` under the same guard as the
   `directoryLoaded` lambda (`m_folderTree && !m_treeSyncPath.isEmpty()`).
   The lambda takes no index; `syncTree` re-derives it from the path.
2. `toggleHidden()`: replace `setFilter` by
   `m_treeProxy->setShowHidden(m_proxy->showHidden());` followed by
   `syncTree(m_treeSyncPath)` when `m_folderTree`.
3. Build, run; `tests/mainwindow.cpp::theFolderTreeSwitchShowsInBothPanes`
   (`:766-779`) must pass.

### M4 — New tests

Add to `tests/panewidget.cpp` (declarations in `private slots:` before the
trailing `private:`; helper functions in the anonymous namespace):

| Test function | Case | Assertions |
|---|---|---|
| `theTreeBringsTheFolderShownIntoView` | (a), AC-001 | tree on; `navigateTo(a/b)`; `QTRY_COMPARE_WITH_TIMEOUT(current row data, "b", 8000)`; then, with the index looked up again by path, `QTRY_VERIFY_WITH_TIMEOUT(tree->viewport()->rect().contains(tree->visualRect(row)), 8000)` |
| `hiddenFoldersHaveNoRowWhileHiddenFilesAreOff` | (b), AC-002 | tree on; `navigateTo(a/b)`; current is `b`; source index of `a/.dotc` valid, its tree index invalid; under `#ifdef Q_OS_MACOS`: source index of `/var` valid and its tree index VALID (an ancestor of the folder shown, so REQ-UI-002 gives it a row), source index of `/usr` valid and its tree index invalid (hidden flag, not an ancestor) |
| `theTreeShowsAHiddenFolderOnlyWhileItIsShown` | (c) | tree on; `navigateTo(a/.dotc/y)`; `QTRY` proxy row for `.dotc` valid and current row `y`; `navigateTo(a/b)`; `QTRY` proxy row for `.dotc` invalid |
| `showingHiddenFilesAddsTheirFoldersToTheTree` | (d) | tree on; `navigateTo(a/b)`; `toggleHidden()`; `QTRY` proxy row for `a/.dotc` valid; `toggleHidden()`; `QTRY` row invalid and current row `b` |

Rules for the tests:

- `makeFolder(f.path("a/.dotc/y"))` and `writeFile(f.path("a/.secret"), "s")`
  at the start of each test that needs them (the fixture does not have
  them). The setting for hidden files is off before and after every test
  (each test toggles twice or not at all).
- By-path lookup in the tests:
  `proxy->mapFromSource(qobject_cast<QFileSystemModel *>(proxy->sourceModel())->index(path))`.
- A row under `a` exists only once `a` is expanded and loaded; wait with
  `QTRY_*_WITH_TIMEOUT(…, 8000)`, never a fixed sleep.
- Never keep a proxy index across a `QTRY` wait or a `navigateTo`; look it
  up again by path.
- (a) pins the `layoutChanged` re-sync: without M3-1 the row of `b` ends
  far below the viewport (probe: y = 6855 in a 698 px viewport, 3/3 runs).
  To make the check honest, the tree must be taller than the viewport:
  the fixture path on macOS has enough levels below `/var`; on a platform
  where the chain is short the assertion is still correct (row in view).
- End every test with the tree off (`toggleFolderTree()`), so the setting
  `files/folderTree` is off for the tests that follow (REQ-UI-005).

After M4 the file has 29 test functions. Expected totals:
**macOS `31 passed, 0 failed, 0 skipped`; Windows `30 passed, 0 failed,
1 skipped`** (the Windows-only `QSKIP` at `tests/panewidget.cpp:688-691`).

### M5 — Verify

1. `cmake --build build --target test_panewidget` — exit 0.
2. `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget > /tmp/test_panewidget.log 2>&1; echo "exit: $?"`
   — `exit: 0`; `grep -E '^Totals: ' /tmp/test_panewidget.log` prints
   `Totals: 31 passed, 0 failed, 0 skipped, …`.
3. `! grep -qE '^SKIP ' /tmp/test_panewidget.log` — exit 0 (macOS).
4. `for i in 1 2 3 4 5; do QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget >/dev/null 2>&1; echo "run $i exit: $?"; done`
   — five times `exit: 0`.
5. `cmake --build build` — all 16 test programs rebuilt.
6. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
   — `100% tests passed, 0 tests failed out of 16`.
7. `git diff --name-only -- src tests CMakeLists.txt` — exactly
   `src/panels/PaneWidget.cpp`, `src/panels/PaneWidget.h`,
   `tests/panewidget.cpp`.
8. `git diff HEAD -- tests/panewidget.cpp | grep -c 'PROBE before Space'`
   prints 0, and the declarations of the 25 test functions of SPEC-TEST-001
   are still under `private slots:` (the 23 before the `// ---- added by the
   reviewer ----` comment plus the 2 after it; `initTestCase` is counted
   separately and `cleanupTestCase` is not declared).
9. Qt 6.5 guard (AC-008):
   `grep -n 'beginFilterChange\|endFilterChange\|invalidateFilter' src/panels/PaneWidget.cpp`
   — every hit inside the `#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)`
   block of `FolderTreeProxy::refilter()` or its `#else`; and
   `grep -rn 'beginFilterChange\|endFilterChange\|invalidateFilter' src --include='*.cpp' --include='*.h'`
   prints hits only in `FileProxyModel.cpp` and `PaneWidget.cpp`.
10. Record evidence in `progress.md` §E.2 and the §E.3 signal.

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build --target test_panewidget` | exit 0 |
| Count | `grep -E '^Totals: ' /tmp/test_panewidget.log` | `31 passed, 0 failed, 0 skipped` |
| No skip | `! grep -qE '^SKIP ' /tmp/test_panewidget.log` | exit 0 |
| Stability | 5 runs (M5-4) | `exit: 0` five times |
| Suite | M5-5 + M5-6 | `100% tests passed, 0 tests failed out of 16` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt` | the three files |
| No new Qt 6.10-only API (AC-008) | the two greps of M5-9 | every `PaneWidget.cpp` hit inside the 6.10 guard (with `invalidateFilter()` in its `#else`); no hit in any other file but `FileProxyModel.cpp` |
| Hidden in the model | `grep -n 'setFilter' src/panels/PaneWidget.cpp` | one call, with `\| QDir::Hidden` and no `Settings::showHidden()` |

## §H Hazards and their handling

- **H-1 Stale proxy index (3 crashes in 12 probe runs).** A proxy index
  kept across an event-loop turn or a refilter may dangle. Rule: no member
  or lambda capture holds a tree index; every sync derives it from
  `m_treeSyncPath` (a string). The `layoutChanged` lambda therefore takes
  no arguments. The 5x run (M5-4) pins this.
- **H-2 Scroll undone by late `layoutChanged` (3/3 probe runs).** The
  source emits `layoutAboutToBeChanged`/`layoutChanged` about three times
  per sync into a not-yet-listed chain, and the proxy relays them after
  the last `directoryLoaded`, which undoes the earlier `scrollTo`. Handling:
  the QUEUED `layoutChanged` re-sync (M3-1). It must be queued: a direct
  call from inside `layoutChanged` touches a model that is signalling.
- **H-3 Wrong hiddenness from the cache.** `src/panels/FileModel.cpp:137-138`
  records that on macOS a `QFileInfo` from a listing reports "not hidden"
  once `isSymLink()` was asked of it (Qt 6.10). The implementer must
  verify `fileInfo(idx).isHidden()` on a dot-named folder AND on a folder
  with `chflags hidden` before relying on it; when the value is wrong,
  fall back to `QFileInfo(path).isHidden()` (one `stat` per call) and note
  the cost in an `@MX:WARN`.
- **H-4 Refilter order in `syncTree`.** Setting the proxy's current folder
  after `mapFromSource` leaves newly accepted ancestors without rows and
  the sync gives up. Order is fixed in §D step 3-4.
- **H-5 Symlinked root entries.** `/var` and `/tmp` are symbolic links to
  `/private/var` and `/private/tmp`. The model keeps the path the pane
  gives (`QDir::cleanPath(QFileInfo(path).absoluteFilePath())`,
  `src/panels/FileModel.cpp:65` — not canonicalized), so the prefix
  comparison sees `/var/…` on both sides. Not probed with a canonical
  `/private/var/…` path: if a test fails with an invalid index for the
  fixture, compare additionally against the canonical path of the current
  folder (computed once in `setCurrentFolder`) and report it.

## §I Residual risks (not fixed here, recorded)

- `m_treeSyncPath` is never cleared after a successful sync, so every
  `directoryLoaded` — including one caused by the user expanding an
  unrelated folder — re-runs `scrollTo(current)`; the view may jump back
  to the current folder. With the `layoutChanged` re-sync of H-2 this
  re-sync also fires on layout changes of unrelated expansions (it only
  re-scrolls to the current folder; it does not change rows).
- With hidden files on, expanding `/home` (an autofs trigger) may stall
  the GUI thread. Unchanged by this SPEC.
- The Windows case (hidden-attribute folders such as `AppData`,
  `ProgramData`) is inferred from the code, not probed.

## §J Files to modify

- `[MODIFY] src/panels/PaneWidget.cpp` — `FolderTreeProxy` in the
  anonymous namespace (`:38-97`); click handler (`:122-124`); the
  `layoutChanged` connection (after `:127-131`); filter, proxy, root index
  (`:232-240`); `toggleHidden()` (`:993-1000`); `syncTree()`
  (`:1030-1046`); include `<QSortFilterProxyModel>`.
- `[MODIFY] src/panels/PaneWidget.h` — forward declaration (`:14` area),
  member `m_treeProxy` (`:203` area).
- `[MODIFY] tests/panewidget.cpp` — the tree test (`:185-220`), four new
  slots (`:144-176`), helper(s) in the anonymous namespace, include
  `<QAbstractProxyModel>`.

## §K MX tag plan

Depth: standard (one production class new, two existing functions change
significantly).

- `@MX:WARN` above `FolderTreeProxy::filterAcceptsRow`: rows are accepted
  or rejected per call on the GUI thread; no disk scan of children here.
- `@MX:NOTE` above `FolderTreeProxy::refilter`: `beginFilterChange` /
  `endFilterChange` exist from Qt 6.10 only; the project minimum is 6.5
  (same guard as `FileProxyModel.cpp:33-41`).
- `@MX:WARN` above `PaneWidget::syncTree`: never keep a proxy index across
  an event-loop turn or a refilter; derive it from `m_treeSyncPath` on
  every sync (H-1); current folder before `mapFromSource` (H-4).
- `@MX:NOTE` at the `layoutChanged` connection: why the re-sync is queued
  (H-2).
- `@MX:TODO` at `syncTree` (optional): `m_treeSyncPath` is not cleared
  after a successful sync; every `directoryLoaded` re-scrolls.

## §L Exclusions ("What NOT to build")

- Option A (reparenting) and option C (always show everything).
- A custom tree model, or an override inside `FolderTreeModel` that hides
  rows (a `QFileSystemModel` override cannot hide a row without breaking
  the index chain; the proxy is the tested route).
- Clearing `m_treeSyncPath`; the autofs stall.
- Any `README.md` edit (optional follow-up: one sentence that the folder
  tree follows into hidden folders).
- Windows-specific code; changes to `CMakeLists.txt`, other tests,
  `.moai/project/*`, or the documents of SPEC-TEST-001.
- Anti-patterns: keeping a tree index in a member; calling `setFilter`
  anywhere but construction; a fixed `QTest::qWait` in the new tests; a
  test that leaves the tree or hidden files on.
