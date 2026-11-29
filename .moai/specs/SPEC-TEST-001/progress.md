# SPEC-TEST-001 — Progress

## Plan-phase record

- **Tier:** M. **Route:** A (main-direct). **Mode:** tdd (Reproduction-First).
- **Interview:** skipped (clarity high; no `interview.md`).
- **Design:** skipped (no UI work; no `design-direction.md`).
- **Worktree / branch:** none created. Plan runs in the main checkout per the
  worktree rule (plan phase must execute in the main checkout; L2/L3 are opt-in).
- **Phase 1 — SKIP.** No worktree has been created and no branch has been
  created, so there is no Phase 1 environment to set up or align. The run
  phase starts from the current `main` checkout with a clean source tree
  (verified: `git status` shows no change under `tests/`, `src/`,
  `CMakeLists.txt`; `.moai/` and tooling directories are untracked).
- **Phase 4 mode selection — solo (`serial`).** One file, four small edits, one
  implementer; no fan-out, no team. Recommended invocation: `/moai run
  SPEC-TEST-001 --solo`.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md, spec-compact.md,
  progress.md.
- SPEC ID check (Bash): `SPEC-TEST-001` -> `PASS`.
- Requirements (after the mid-run revision): 9 active — REQ-TEST-001, 002, 004, 006, 007, 008, 009, 010, 011 — plus 2 deferred to the follow-up SPEC (REQ-TEST-003, REQ-TEST-005). Ceiling 16 for Tier M.
- Acceptance criteria: 14 (+3 edge cases; ceiling 16); AC-003, AC-005, AC-003a deferred. Status per AC: see the table in `spec.md` §F.
- Mid-run revision (2026-11-29): run BLOCKED at M2 — the tree test fails at
  `tests/panewidget.cpp:199` because of a product defect (the tree model
  filters out hidden-flag ancestors with hidden files off). The user narrowed
  the SPEC to test-only scope: the tree test gets a `QSKIP` naming the defect
  (REQ-TEST-011); REQ-TEST-003/005 and the production fix move to a follow-up
  SPEC (plan.md §L); expected totals 26 passed / 0 failed / 1 skipped
  (Windows 25 / 2). The AC status table under "§E Run evidence" was written
  by manager-develop at the stop and reflects the numbering before this
  revision (AC-003/AC-005 are now deferred, AC-004 now expects 1 skipped).
- Plan-audit iteration 1: FAIL (0.69). Defects D1-D4 and T1-T9 addressed in
  the same documents (duration AC-012 added; §F table regenerated;
  REQ-TEST-005 narrowed to the passing path; scope check scoped to code
  paths; full build before the suite; timing figures corrected; grep
  exit-status-safe forms; PASS-line pattern; 8000 ms bound stated; line
  references corrected).
- Review revision (2026-11-29): former optional items PROBE `qWarning` and
  stale comment promoted to REQ-TEST-009 / REQ-TEST-010. Out of scope by the
  user's decision: the CI regression guard for lost slots (plan.md §I).
- Audit: _<pending plan-auditor>_.

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- plan-audit iteration 1: FAIL (0.69) — `.moai/reports/plan-audit/SPEC-TEST-001-review-1.md`
- plan-audit iteration 2: FAIL (0.94, one blocking defect carried over) — `.moai/reports/plan-audit/SPEC-TEST-001-review-2.md`
- plan-audit iteration 3: PASS (0.94) — `.moai/reports/plan-audit/SPEC-TEST-001-review-3.md`
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): lightweight plan in plan.md §J
- plan_complete_at: 2026-11-29T16:28:01Z
- plan_status: audit-ready

## §E Run evidence

Run phase 2026-11-29, manager-develop (tdd / Reproduction-First, sub-agent),
revised (test-only) SPEC. Status: **run phase complete; M1-M4 done, nothing
committed.** HEAD `9d54c0f` throughout.

### M1 — baseline (DONE)

- `git rev-parse --short HEAD` -> `9d54c0f`
- `git status --porcelain` -> ` M .gitignore`, ` M README.md` (pre-existing,
  untouched) plus untracked tooling; nothing under `tests/`, `src/`,
  `CMakeLists.txt`.
- `cmake --build build --target test_panewidget` -> `ninja: no work to do.`, exit 0
- `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` -> exit 0:
  `PASS   : TestPaneWidget::initTestCase()`,
  `PASS   : TestPaneWidget::cleanupTestCase()`,
  `Totals: 2 passed, 0 failed, 0 skipped, 0 blacklisted, 2ms`

### M2 — slots restored, RED (DONE)

- Build exit 0, no moc error.
- `Totals: 26 passed, 1 failed, 0 skipped, 0 blacklisted, 27744ms` (27547 ms
  on the confirming rerun), exit 1. Only failure:
  `FAIL!  : TestPaneWidget::theFolderTreeFollowsAndClicksNavigate() Compared values are not the same`
  `   Actual   (tree->currentIndex().data().toString())           : ""`
  `   Expected ((QString(QtPrivate::qMakeStringPrivate(u"" "b")))): "b"`
  `   Loc: [.../tests/panewidget.cpp(199)]`
- Deterministic (6/6 runs). Probe: the tree model, rooted at `/`, held only
  `Applications, Library, System, Users` after 8 s; every path lookup below
  `/private` or `/var` invalid. Product defect (research.md §4), deferred to
  the follow-up SPEC (plan.md §L).

### M3 / M3b — skip with reason, by-path click target, PROBE removed, comment corrected (DONE)

Final `git diff -- tests/panewidget.cpp`:

```
diff --git a/tests/panewidget.cpp b/tests/panewidget.cpp
index 10e09d5..1f2556d 100644
--- a/tests/panewidget.cpp
+++ b/tests/panewidget.cpp
@@ -2,6 +2,7 @@
 #include <QDragEnterEvent>
 #include <QDropEvent>
 #include <QFileInfo>
+#include <QFileSystemModel>
 #include <QItemSelectionModel>
 #include <QLabel>
 #include <QLineEdit>
@@ -142,9 +143,6 @@ class TestPaneWidget : public QObject {
 
 private slots:
     void initTestCase();
-
-private:
-    QTemporaryDir m_settings;
     void showsTheFolder();
     void spaceMarksAFolderAndTellsHowBigItIs();
     void theFolderTreeFollowsAndClicksNavigate();
@@ -172,6 +170,9 @@ private:
     // ---- added by the reviewer ----
     void reviewNothingIsDoneToTheFolderLeftBehind();
     void reviewTheFolderShownIsRemovedByAnotherProgram();
+
+private:
+    QTemporaryDir m_settings;
 };
 
 void TestPaneWidget::initTestCase()
@@ -183,6 +184,13 @@ void TestPaneWidget::initTestCase()
 
 void TestPaneWidget::theFolderTreeFollowsAndClicksNavigate()
 {
+    // Product defect: with hidden files off, the folder tree's model filters
+    // out the hidden-flag ancestors of the fixture (/var and the like;
+    // src/panels/PaneWidget.cpp:234-235), so the tree cannot follow a folder
+    // below them. To be removed by the follow-up SPEC that fixes the filter.
+    QSKIP("the folder tree cannot follow a folder under a hidden-flag ancestor "
+          "such as /var while hidden files are off (PaneWidget.cpp:234-235); "
+          "removed again by the follow-up SPEC");
     Fixture f;
     QVERIFY(f.ready);
     QVERIFY(!f.pane.showsFolderTree());
@@ -200,9 +208,12 @@ void TestPaneWidget::theFolderTreeFollowsAndClicksNavigate()
 
     // A click on a folder of the tree goes there.
     const QString other = f.path("a");
-    const QModelIndex there = tree->model()->index(0, 0);
-    QTRY_VERIFY_WITH_TIMEOUT(tree->model()->rowCount(there.parent()) > 0, 8000);
-    emit tree->clicked(tree->model()->index(0, 0));
+    // The folder to go to, found by its path once its level of the tree is in.
+    QModelIndex folder;
+    QTRY_VERIFY_WITH_TIMEOUT(
+            (folder = qobject_cast<QFileSystemModel *>(tree->model())->index(other)).isValid(), 8000);
+    QVERIFY(folder.isValid());
+    emit tree->clicked(folder);
     QTRY_COMPARE_WITH_TIMEOUT(f.pane.directory(), other, 8000);
     f.pane.toggleFolderTree();
     QVERIFY(!tree->isVisible());
@@ -214,8 +225,6 @@ void TestPaneWidget::marksDoNotSurviveLeavingTheFolder()
     // was and nothing is marked.
     Fixture f;
     QVERIFY(f.ready);
-    qWarning() << "PROBE before Space: current" << f.pane.files()->currentIndex()
-               << "cursorPath:" << f.pane.cursorPath();
     QTest::keyClick(f.pane.files(), Qt::Key_Space);  // marks the first row
     QCOMPARE(f.pane.selectedPaths().size(), 1);
 
@@ -236,9 +245,9 @@ void TestPaneWidget::spaceMarksAFolderAndTellsHowBigItIs()
     QVERIFY(f.ready);
     const QModelIndex b = f.index("b");
     QVERIFY(b.isValid());
-    // The cursor stands on the folder unmarked; Space marks it. (The pane
-    // marks the first row of a folder on entering, so the marks are cleared
-    // first.)
+    // The cursor stands on the folder unmarked; Space marks it. (On entering
+    // a folder the pane sets the cursor alone and marks nothing, so nothing
+    // needs clearing; clearSelection() stays as a guard.)
     f.pane.files()->clearSelection();
     f.pane.files()->selectionModel()->setCurrentIndex(b, QItemSelectionModel::NoUpdate);
     QWidget *view = f.pane.files();
# SPEC-TEST-001 — Progress

## Plan-phase record

- **Tier:** M. **Route:** A (main-direct). **Mode:** tdd (Reproduction-First).
- **Interview:** skipped (clarity high; no `interview.md`).
- **Design:** skipped (no UI work; no `design-direction.md`).
- **Worktree / branch:** none created. Plan runs in the main checkout per the
  worktree rule (plan phase must execute in the main checkout; L2/L3 are opt-in).
- **Phase 1 — SKIP.** No worktree has been created and no branch has been
  created, so there is no Phase 1 environment to set up or align. The run
  phase starts from the current `main` checkout with a clean source tree
  (verified: `git status` shows no change under `tests/`, `src/`,
  `CMakeLists.txt`; `.moai/` and tooling directories are untracked).
- **Phase 4 mode selection — solo (`serial`).** One file, four small edits, one
  implementer; no fan-out, no team. Recommended invocation: `/moai run
  SPEC-TEST-001 --solo`.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md, spec-compact.md,
  progress.md.
- SPEC ID check (Bash): `SPEC-TEST-001` -> `PASS`.
- Requirements (after the mid-run revision): 9 active — REQ-TEST-001, 002, 004, 006, 007, 008, 009, 010, 011 — plus 2 deferred to the follow-up SPEC (REQ-TEST-003, REQ-TEST-005). Ceiling 16 for Tier M.
- Acceptance criteria: 14 (+3 edge cases; ceiling 16); AC-003, AC-005, AC-003a deferred. Status per AC: see the table in `spec.md` §F.
- Mid-run revision (2026-11-29): run BLOCKED at M2 — the tree test fails at
  `tests/panewidget.cpp:199` because of a product defect (the tree model
  filters out hidden-flag ancestors with hidden files off). The user narrowed
  the SPEC to test-only scope: the tree test gets a `QSKIP` naming the defect
  (REQ-TEST-011); REQ-TEST-003/005 and the production fix move to a follow-up
  SPEC (plan.md §L); expected totals 26 passed / 0 failed / 1 skipped
  (Windows 25 / 2). The AC status table under "§E Run evidence" was written
  by manager-develop at the stop and reflects the numbering before this
  revision (AC-003/AC-005 are now deferred, AC-004 now expects 1 skipped).
- Plan-audit iteration 1: FAIL (0.69). Defects D1-D4 and T1-T9 addressed in
  the same documents (duration AC-012 added; §F table regenerated;
  REQ-TEST-005 narrowed to the passing path; scope check scoped to code
  paths; full build before the suite; timing figures corrected; grep
  exit-status-safe forms; PASS-line pattern; 8000 ms bound stated; line
  references corrected).
- Review revision (2026-11-29): former optional items PROBE `qWarning` and
  stale comment promoted to REQ-TEST-009 / REQ-TEST-010. Out of scope by the
  user's decision: the CI regression guard for lost slots (plan.md §I).
- Audit: _<pending plan-auditor>_.

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- plan-audit iteration 1: FAIL (0.69) — `.moai/reports/plan-audit/SPEC-TEST-001-review-1.md`
- plan-audit iteration 2: FAIL (0.94, one blocking defect carried over) — `.moai/reports/plan-audit/SPEC-TEST-001-review-2.md`
- plan-audit iteration 3: PASS (0.94) — `.moai/reports/plan-audit/SPEC-TEST-001-review-3.md`
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): lightweight plan in plan.md §J
- plan_complete_at: 2026-11-29T16:28:01Z
- plan_status: audit-ready

## §E Run evidence

Run phase 2026-11-29, manager-develop (tdd / Reproduction-First, sub-agent),
revised (test-only) SPEC. Status: **run phase complete; M1-M4 done, nothing
committed.** HEAD `9d54c0f` throughout.

### M1 — baseline (DONE)

- `git rev-parse --short HEAD` -> `9d54c0f`
- `git status --porcelain` -> ` M .gitignore`, ` M README.md` (pre-existing,
  untouched) plus untracked tooling; nothing under `tests/`, `src/`,
  `CMakeLists.txt`.
- `cmake --build build --target test_panewidget` -> `ninja: no work to do.`, exit 0
- `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` -> exit 0:
  `PASS   : TestPaneWidget::initTestCase()`,
  `PASS   : TestPaneWidget::cleanupTestCase()`,
  `Totals: 2 passed, 0 failed, 0 skipped, 0 blacklisted, 2ms`

### M2 — slots restored, RED (DONE)

- Build exit 0, no moc error.
- `Totals: 26 passed, 1 failed, 0 skipped, 0 blacklisted, 27744ms` (27547 ms
  on the confirming rerun), exit 1. Only failure:
  `FAIL!  : TestPaneWidget::theFolderTreeFollowsAndClicksNavigate() Compared values are not the same`
  `   Actual   (tree->currentIndex().data().toString())           : ""`
  `   Expected ((QString(QtPrivate::qMakeStringPrivate(u"" "b")))): "b"`
  `   Loc: [.../tests/panewidget.cpp(199)]`
- Deterministic (6/6 runs). Probe: the tree model, rooted at `/`, held only
  `Applications, Library, System, Users` after 8 s; every path lookup below
  `/private` or `/var` invalid. Product defect (research.md §4), deferred to
  the follow-up SPEC (plan.md §L).

### M3 / M3b — skip with reason, by-path click target, PROBE removed, comment corrected (DONE)

Final `git diff -- tests/panewidget.cpp`:

```
@@ -3,6 +3,7 @@
 #include <QDropEvent>
 #include <QFileInfo>
+#include <QFileSystemModel>
 #include <QItemSelectionModel>
 #include <QLabel>
 #include <QLineEdit>
@@ -142,9 +143,6 @@ class TestPaneWidget : public QObject {
 
 private slots:
     void initTestCase();
-
-private:
-    QTemporaryDir m_settings;
     void showsTheFolder();
     void spaceMarksAFolderAndTellsHowBigItIs();
     void theFolderTreeFollowsAndClicksNavigate();
@@ -172,6 +170,9 @@ private:
     // ---- added by the reviewer ----
     void reviewNothingIsDoneToTheFolderLeftBehind();
     void reviewTheFolderShownIsRemovedByAnotherProgram();
+
+private:
+    QTemporaryDir m_settings;
 };
 
 void TestPaneWidget::initTestCase()
@@ -183,6 +184,15 @@ void TestPaneWidget::initTestCase()
 
 void TestPaneWidget::theFolderTreeFollowsAndClicksNavigate()
 {
+    // Product defect: with hidden files off, the folder tree's model filters
+    // out the hidden-flag ancestors of the fixture (/var and the like;
+    // src/panels/PaneWidget.cpp:234-235), so the tree cannot follow a folder
+    // below them. To be removed by the follow-up SPEC that fixes the filter.
+    QSKIP("the folder tree cannot follow a folder under a hidden-flag ancestor "
+          "such as /var while hidden files are off (PaneWidget.cpp:234-235); "
+          "removed again by the follow-up SPEC");
     Fixture f;
     QVERIFY(f.ready);
     QVERIFY(!f.pane.showsFolderTree());
@@ -200,9 +210,11 @@ void TestPaneWidget::theFolderTreeFollowsAndClicksNavigate()
 
     // A click on a folder of the tree goes there.
     const QString other = f.path("a");
-    const QModelIndex there = tree->model()->index(0, 0);
-    QTRY_VERIFY_WITH_TIMEOUT(tree->model()->rowCount(there.parent()) > 0, 8000);
-    emit tree->clicked(tree->model()->index(0, 0));
+    // The folder to go to, found by its path once its level of the tree is in.
+    QModelIndex folder;
+    QTRY_VERIFY_WITH_TIMEOUT(
+            (folder = qobject_cast<QFileSystemModel *>(tree->model())->index(other)).isValid(), 8000);
+    QVERIFY(folder.isValid());
+    emit tree->clicked(folder);
     QTRY_COMPARE_WITH_TIMEOUT(f.pane.directory(), other, 8000);
     f.pane.toggleFolderTree();
     QVERIFY(!tree->isVisible());
@@ -214,8 +226,6 @@ void TestPaneWidget::marksDoNotSurviveLeavingTheFolder()
     // was and nothing is marked.
     Fixture f;
     QVERIFY(f.ready);
-    qWarning() << "PROBE before Space: current" << f.pane.files()->currentIndex()
-               << "cursorPath:" << f.pane.cursorPath();
     QTest::keyClick(f.pane.files(), Qt::Key_Space);  // marks the first row
     QCOMPARE(f.pane.selectedPaths().size(), 1);
 
@@ -236,9 +246,9 @@ void TestPaneWidget::spaceMarksAFolderAndTellsHowBigItIs()
     const QModelIndex b = f.index("b");
     QVERIFY(b.isValid());
     // The cursor stands on the folder unmarked; Space marks it. (On entering
-    // a folder the pane marks the first row of a folder on entering, so the marks are cleared
-    // first.)
+    // a folder the pane sets the cursor alone and marks nothing, so nothing
+    // needs clearing; clearSelection() stays as a guard.)
     f.pane.files()->clearSelection();
     f.pane.files()->selectionModel()->setCurrentIndex(b, QItemSelectionModel::NoUpdate);
     QWidget *view = f.pane.files();
```

### M4 — Verify (DONE)

1. `cmake --build build --target test_panewidget` -> `[3/3] Linking CXX
   executable bin/test_panewidget`, exit 0.
2. `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget > /tmp/test_panewidget.log 2>&1; echo "exit: $?"`
   -> `exit: 0`; log: `Totals: 26 passed, 0 failed, 1 skipped, 0 blacklisted, 3090ms`
3. `grep -E '^SKIP +: TestPaneWidget::theFolderTreeFollowsAndClicksNavigate\(\)' /tmp/test_panewidget.log`
   -> exit 0:
   `SKIP   : TestPaneWidget::theFolderTreeFollowsAndClicksNavigate() the folder tree cannot follow a folder under a hidden-flag ancestor such as /var while hidden files are off (PaneWidget.cpp:234-235); removed again by the follow-up SPEC`
4. `ctest --test-dir build -R '^panewidget$' --output-on-failure --timeout 120`
   -> `1/1 Test #7: panewidget .......................   Passed    3.19 sec`,
   `100% tests passed, 0 tests failed out of 1`, exit 0.
5. `cmake --build build` -> `ninja: no work to do.`, exit 0 (all programs
   up to date with the sources).
6. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
   -> `100% tests passed, 0 tests failed out of 16`,
   `Total Test time (real) =  21.72 sec`, exit 0.
7. `[ "$(grep -c 'PROBE before Space' tests/panewidget.cpp)" = 0 ]` -> exit 0.
8. `! grep -q 'PROBE before Space' /tmp/test_panewidget.log` -> exit 0.
   `grep -E '^PASS +: TestPaneWidget::marksDoNotSurviveLeavingTheFolder\(\)' /tmp/test_panewidget.log`
   -> `PASS   : TestPaneWidget::marksDoNotSurviveLeavingTheFolder()`, exit 0.
9. `git diff --name-only -- tests src CMakeLists.txt .github installer scripts resources`
   -> `tests/panewidget.cpp`; same with `9d54c0f --`.
10. Duration: `ms=$(QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 | sed -n 's/.*Totals: .* \([0-9]*\)ms$/\1/p'); [ -n "$ms" ] && [ "$ms" -lt 60000 ]`
    -> `ms=2630`, exit 0.

### AC status (revised list)

| AC | Status | Evidence |
|---|---|---|
| AC-001 | PASS | M3 diff: 25 declarations under `private slots:`, only `QTemporaryDir m_settings;` after the trailing `private:` |
| AC-002 | PASS | M4.1, exit 0, no moc error |
| AC-003 | DEFERRED | follow-up SPEC (plan.md §L) |
| AC-004 | PASS | M4.2: `Totals: 26 passed, 0 failed, 1 skipped, 0 blacklisted, 3090ms`, `exit: 0` |
| AC-005 | DEFERRED | follow-up SPEC (plan.md §L) |
| AC-006 | PASS | M4.9: exactly `tests/panewidget.cpp` |
| AC-007 | PASS | M4.5 + M4.6: `100% tests passed, 0 tests failed out of 16` |
| AC-008 | PASS | M4.7, exit 0 |
| AC-009 | PASS | M4.8, both exit 0; PASS line for the test |
| AC-010 | PASS | M3 diff, comment hunk |
| AC-011 | PASS | M3 diff: the two tests change only by the removed two-line `qWarning`; both PASS |
| AC-012 | PASS | M4.10: 2630 ms (3090 ms in the logged run) |
| AC-013 | PASS | M3 diff: `QSKIP("…")` first statement; M4.3: SKIP line, exit 0 |
| AC-014 | PASS | M3 diff: `qobject_cast<QFileSystemModel *>(tree->model())->index(other)`, `QTRY_VERIFY_WITH_TIMEOUT(…, 8000)`, `QVERIFY(folder.isValid())`, no `(0, 0)`; `#include <QFileSystemModel>` added |
| AC-001a | PASS | member under the trailing `private:`; build accepted by moc |
| AC-003a | DEFERRED | follow-up SPEC |
| AC-004a | NOT RUN | Windows, CI only (expected 25 passed / 2 skipped) |
