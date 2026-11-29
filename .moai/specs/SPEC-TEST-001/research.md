# SPEC-TEST-001 — Research

Date: 2026-11-29. All line numbers are from the working tree at commit `9d54c0f`
plus the M2 edit (unless stated). Claims marked (re-verified) were checked in
code while writing this document; the rest come from the orchestrator's and
manager-develop's experiments and are marked (experiment / probe).

Revised at the M2 stop: §3 and §4 carry the real root cause of the tree
test's failure, which is a product defect outside this SPEC.

## 1. The defect: 25 declarations that are not slots

`tests/panewidget.cpp:140-175` as committed (re-verified):

```
140 class TestPaneWidget : public QObject {
141     Q_OBJECT
143 private slots:
144     void initTestCase();
146 private:
147     QTemporaryDir m_settings;
148     void showsTheFolder();
...      (25 declarations, lines 148-174)
175 };
```

The 25 functions are defined later in the file (`void TestPaneWidget::…`), so
the program compiles and links; moc simply does not register them. Introduced by
commit `9ca2344` ("A tree of folders beside the list, and marks that wait at the
door"), the last commit that touched the file (`git log -- tests/panewidget.cpp`).

Fixed in M2 (re-verified in the working tree): `QTemporaryDir m_settings;`
now sits after the last declaration under a trailing `private:`.

The project documents still record the defect: `.moai/project/structure.md:190`
and `.moai/project/tech.md` ("236 declared test functions, of which 211 are
registered slots"). The sync phase updates both.

## 2. Reference pattern

`tests/mainwindow.cpp:113-155` (re-verified): every test declaration, including
the reviewer-added ones, is under `private slots:`; `private:` appears once,
after the last slot (`tests/mainwindow.cpp:153`), and holds only
`QTemporaryDir m_settings;`.

Why not a second `private slots:` block: moc rejects a data member under
`private slots:` ("Not a signal or slot declaration") — verified by the
orchestrator's experiment.

## 3. Baseline and runs

1. **Baseline (source as committed).** Observed in M1:
   `Totals: 2 passed, 0 failed, 0 skipped, 0 blacklisted, 2ms`
   (`initTestCase`, `cleanupTestCase` only).
2. **RED run (slots reopened, tree test untouched).** Observed in M2:
   `Totals: 26 passed, 1 failed, 0 skipped, 0 blacklisted, 27744ms`
   (27547 ms on the rerun). The one failure is at
   `tests/panewidget.cpp:199`. Run alone the test took 24651 ms; its time is
   not broken down (one 8000 ms wait at line 199 plus loading the tree model
   of `/`). This is not the duration of a passing run.
3. **GREEN run (expected, not yet observed).** `26 passed, 0 failed, 1
   skipped`; the tree test is skipped before its waits, so the run should be
   much faster than the RED run. Only the 60 s bound (REQ-TEST-008, AC-012)
   is asserted.

`build/` may hold a binary older than the sources; M1 and M4 rebuild first.

## 4. The failing test — and why it fails

`tests/panewidget.cpp:184-209` (re-verified). The relevant lines:

```
197     f.pane.navigateTo(f.path("a/b"));
199     QTRY_COMPARE_WITH_TIMEOUT(tree->currentIndex().data().toString(), QStringLiteral("b"), 8000);
202     const QString other = f.path("a");
203     const QModelIndex there = tree->model()->index(0, 0);
204     QTRY_VERIFY_WITH_TIMEOUT(tree->model()->rowCount(there.parent()) > 0, 8000);
205     emit tree->clicked(tree->model()->index(0, 0));
206     QTRY_COMPARE_WITH_TIMEOUT(f.pane.directory(), other, 8000);
207     f.pane.toggleFolderTree();
208     QVERIFY(!tree->isVisible());
```

### Where it fails

At **line 199** — the "tree follows the folder shown" wait — never at the
click (M2 evidence: `Actual ""`, `Expected "b"`, `Loc: …panewidget.cpp(199)`).
An earlier reading of this document took the macro's closing line (201) for
the click check; that was wrong. The run alone fails the same way, 6/6 runs.

### Root cause (product defect, deterministic; probes by the orchestrator)

Production side (re-verified):

- `src/panels/PaneWidget.cpp:43` — `class FolderTreeModel : public QFileSystemModel`.
- `src/panels/PaneWidget.cpp:232-235` — root path `QDir::rootPath()`; the
  model filter is
  `QDir::AllDirs | QDir::NoDotAndDotDot | (Settings::showHidden() ? QDir::Hidden : QDir::Filters())`.
- `src/panels/PaneWidget.cpp:996-997` — `toggleHidden()` sets the same
  filter from `m_proxy->showHidden()`.
- `src/app/Settings.cpp:31-34` — `files/showHidden` defaults to `false`.
- `src/panels/PaneWidget.cpp:1030-1046` — `syncTree` calls
  `m_treeModel->index(folder)` once and returns when the index is invalid.

On macOS 27.2.1, `/usr`, `/var`, `/private`, `/tmp`, `/etc`, `/opt`,
`/Volumes`, `/bin`, `/sbin`, `/dev` carry the BSD `hidden` file flag
(`ls -lO /var /tmp` shows `restricted,hidden`; `/private` carries `hidden` too, while `/private/var` itself has only `sunlnk` — the hidden ancestor on that chain is `/private`), so
`QFileInfo::isHidden()` is true for them. The filter above is a **model**
filter: with hidden files off, those folders are not in the tree model at
all, and neither is anything below them, nor a dot-prefixed folder such as
`~/Library`.

Probe results (orchestrator):

| Probe | Result |
|---|---|
| Plain filter (hidden off), root rows | `Applications, Library, System, Users` (4) |
| `index(target)` under `$TMPDIR` (`/var/folders/…`) | invalid |
| `index(canonical /private/var/folders/…)` | invalid |
| Filter with `QDir::Hidden` | 20 root rows; `index(target)` valid with the full chain |
| A fixture under `~/Documents/…`, plain filter | `index(target)` valid |

The test fixture lives under `$TMPDIR` (`/var/folders/…`), so `syncTree`
finds no index and line 199 fails every time. `QFileSystemModel::index(path)`
itself builds the whole ancestor chain in one call when no ancestor is
filtered out; the lazy-loading sync logic is sound. The defect is the
filter, not timing.

This is out of scope for SPEC-TEST-001 (REQ-TEST-006: only
`tests/panewidget.cpp`). Handling: a `QSKIP` with this reason at the top of
the test (REQ-TEST-011); the fix is deferred to a follow-up SPEC (plan.md §L).

### The click target (second defect, in the test, never reached)

Even once the tree follows, `index(0, 0)` at lines 203-205 is the first
top-level row of a tree rooted at `/` (`/Applications`), not the fixture's
`a`. `QTreeView::clicked` calls `navigateTo(m_treeModel->filePath(index))`
(`src/panels/PaneWidget.cpp:122-124`). The body is corrected by path lookup
(REQ-TEST-004), but not exercised while the skip is in place.
`tree->model()` is a `QAbstractItemModel *`; the path overload needs
`qobject_cast<QFileSystemModel *>(tree->model())`.

The tree root at `/` is intentional since commit `c16b403` ("Screenshots in
the README", 2026-11-28), which added `m_tree->setRootIndex(...)` at
`PaneWidget.cpp:240`.

Side effect of the failure in the RED run: the test returned at line 199
before `toggleFolderTree()` (207), so `files/folderTree` stayed on for the
remaining tests (no per-test `init()`; only `initTestCase` exists). The
other 24 passed anyway. With the `QSKIP` first, the test toggles nothing.

## 5. The 25 functions

Definition lines in `tests/panewidget.cpp` as committed (spot-checked: 184,
211, 231, 254, 650, 677 re-verified):

showsTheFolder (254), spaceMarksAFolderAndTellsHowBigItIs (231),
theFolderTreeFollowsAndClicksNavigate (184),
marksDoNotSurviveLeavingTheFolder (211), keepsAHistory (274),
goingUpPutsTheCursorOnTheFolderItCameFrom (315),
aFilePathShowsItsFolderWithTheFileSelected (337),
tabsCanBeAddedSwitchedAndClosed (355),
theSameFolderIsNotTwiceInTheHistory (376), aMissingFolderIsRefused (391),
aFilterNarrowsTheList (400), hiddenFilesCanBeShown (416),
aNewFolderIsAskedFor (431), renamingIsAskedFor (456), deletingAsksFirst (483),
copyingAndMovingIntoAFolder (505), copyingToTheOtherPaneIsAskedFor (529),
openingACursorOnAFolderGoesIn (549),
aRefreshKeepsTheSelectionAndFindsNewFiles (558),
changesShowUpByThemselves (570), aDropFromOutsideCopies (580),
aDropFromTheOtherPaneAsksFirst (597), aClickMakesThePaneTheActiveOne (624),
reviewNothingIsDoneToTheFolderLeftBehind (650),
reviewTheFolderShownIsRemovedByAnotherProgram (677).

API they use: present in `src/panels/PaneWidget.h` (re-verified for
`showsFolderTree` :84, `toggleFolderTree` :86, `setShowsFolderTree` :89,
`syncTree` :91). The 24 non-tree tests passed on macOS in M2.

## 6. Build and run

`CMakeLists.txt:139-146` (re-verified): `add_executable(test_${test}
tests/${test}.cpp)`, links `app_core` + `Qt6::Test`, `add_test`, environment
`QT_QPA_PLATFORM=offscreen`. `panewidget` is in `APP_TESTS`.

- Build: `cmake --build build --target test_panewidget`
- Run: `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget`
- One entry: `ctest --test-dir build -R '^panewidget$' --output-on-failure --timeout 120`
- Full: `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
  (after `cmake --build build`)
- CI: `.github/workflows/ci.yml:75` and `:320` run the full command on macOS and Windows (re-verified). No step counts tests.

## 7. Risks

| Risk | Evidence | Handling |
|---|---|---|
| Windows has never run these 25 since the tree landed | commit `9ca2344`; CI ran the 2-function binary | `reviewTheFolderShownIsRemovedByAnotherProgram` has a Windows `QSKIP` (`#ifdef Q_OS_WIN` block `tests/panewidget.cpp:679-683`, the `QSKIP` at `:682`, re-verified); the tree test is skipped on all platforms; Windows is expected to report 25 passed / 2 skipped. Any Windows-only failure returns as a blocker. |
| The tree's follow/click behaviour is not tested while the skip is in place | REQ-TEST-011 | the skip reason names the defect; follow-up SPEC (plan.md §L) removes it |
| Suite time | ~2 ms -> GREEN duration of 24 tests (RED ~27 s was mostly the skipped test's 8000 ms wait) | 120 s CI timeout; only the 60 s bound is asserted |
| Timing-sensitive tests | folder size 15 s, popup poll 20 ms + `qWait(150)`, 150 ms watcher debounce, `qWait(300)` | observed passing on macOS; may flake on CI runners |
| `build/` may hold a binary older than the sources | M1 rebuilt | rebuild before the full suite |

## 8. Extras (in scope: REQ-TEST-009, REQ-TEST-010)

- `tests/panewidget.cpp:217-218` (re-verified): unconditional
  `qWarning() << "PROBE before Space: ..."` in `marksDoNotSurviveLeavingTheFolder`.
- `tests/panewidget.cpp:239-241` (re-verified): the comment says "The pane
  marks the first row of a folder on entering, so the marks are cleared
  first". The code does not mark anything on entering: `PaneWidget::restoreSelection`
  (`src/panels/PaneWidget.cpp:783`) sets the cursor only, with
  `QItemSelectionModel::NoUpdate` (`:823` for a remembered selection, `:842`
  for a folder seen for the first time), and says so at `:830-832`: "The cursor
  alone: nothing is marked until it is marked." (`src/panels/PaneWidget.cpp:260`
  is the tab-change lambda, which calls `rememberSelection()`; it is not
  cursor placement.)

## 9. Not verified

- The Windows run of the 25 functions.
- The full list of root folders carrying the `hidden` flag (only `/var`,
  `/tmp` and `/private/var` were re-verified with `ls -lO` here; the rest is
  from the orchestrator's `ls -ldO /`).
- The display-level design of the follow-up fix (plan.md §L states options,
  not a decision).
- Line numbers of the test definitions other than those spot-checked.
