# SPEC-TEST-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Revised after plan-audit iteration 1 and again at the M2 stop (2026-11-29):
test-only scope; the tree test is skipped with a reason; REQ-TEST-003 and
REQ-TEST-005 are deferred to a follow-up SPEC.

All commands run from the repository root. `git diff` scope for this SPEC:
`tests src CMakeLists.txt .github installer scripts resources`.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `tests/panewidget.cpp` as modified | the class `TestPaneWidget` is read | all 25 test declarations are under `private slots:`, and the only member after the trailing `private:` is `QTemporaryDir m_settings;` | REQ-TEST-001 |
| AC-002 | the modified source | `cmake --build build --target test_panewidget` runs | it exits 0 with no moc error | REQ-TEST-001 |
| AC-003 | **DEFERRED to the follow-up SPEC** (not verifiable while AC-013's skip is in place) | — | — | REQ-TEST-003 |
| AC-004 | the freshly built binary | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` runs on macOS | the output contains `Totals: 26 passed, 0 failed, 1 skipped` and the exit status is 0 | REQ-TEST-002 |
| AC-005 | **DEFERRED to the follow-up SPEC** (the tree test is skipped, so it toggles nothing) | — | — | REQ-TEST-005 |
| AC-006 | the tree after M4, whether or not milestones were committed | `git diff --name-only 9d54c0f -- tests src CMakeLists.txt .github installer scripts resources` runs (baseline commit `9d54c0f`, see plan.md §D) | the output is exactly `tests/panewidget.cpp` | REQ-TEST-006 |
| AC-007 | all 16 test programs rebuilt from current sources by `cmake --build build` (M4 step 5) | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` runs | `100% tests passed, 0 tests failed` out of 16 | REQ-TEST-007 |
| AC-008 | the modified `tests/panewidget.cpp` (file exists) | `[ "$(grep -c 'PROBE before Space' tests/panewidget.cpp)" = 0 ]` runs | it exits 0 | REQ-TEST-009 |
| AC-009 | the run output of M4 step 2 saved to /tmp/test_panewidget.log (the log exists and is non-empty) | `! grep -q 'PROBE before Space' /tmp/test_panewidget.log` runs, then `grep -E '^PASS +: TestPaneWidget::marksDoNotSurviveLeavingTheFolder\(\)' /tmp/test_panewidget.log` runs | both exit 0 (no PROBE line; the test passed) | REQ-TEST-009 |
| AC-010 | the comment above the `clearSelection()` call in `spaceMarksAFolderAndTellsHowBigItIs` | it is read | it says the pane sets the cursor alone on entering a folder and marks nothing; it no longer says the pane marks the first row | REQ-TEST-010 |
| AC-011 | the test code of `spaceMarksAFolderAndTellsHowBigItIs` and `marksDoNotSurviveLeavingTheFolder` apart from the removed debug line | the diff of `tests/panewidget.cpp` is read | no statement changed; both tests pass | REQ-TEST-009, REQ-TEST-010 |
| AC-013 | the source and the run output of the GREEN binary | the tree test is read, and `grep -E '^SKIP +: TestPaneWidget::theFolderTreeFollowsAndClicksNavigate\(\)' /tmp/test_panewidget.log` runs | the first statement of the test body is `QSKIP("…");`, before any assertion; its reason mentions the hidden-flag filtering of the tree model with hidden files off (`src/panels/PaneWidget.cpp:234-235` or the folders it affects, e.g. `/var`) and says the skip is to be removed by the follow-up SPEC; the grep exits 0 | REQ-TEST-011 |
| AC-014 | the diff of the tree test body and the include block (it must add `#include <QFileSystemModel>`) | it is read (no run exercises it while the skip is in place) | the click target is looked up by path through `qobject_cast<QFileSystemModel *>(tree->model())->index(…)`, waited for with an 8000 ms bound, and checked with `QVERIFY(index.isValid())` (or an equivalent validity check) before `tree->clicked(index)`; no `(0, 0)` positional index remains | REQ-TEST-004 |
| AC-012 | the GREEN binary built in M4 | the ms figure of the `Totals:` line is captured by `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| sed -n 's/.*Totals: .* \([0-9]*\)ms$/\1/p'` | a number is printed and is below 60000; check `ms=$(…sed as above…); [ -n "$ms" ] && [ "$ms" -lt 60000 ]` exits 0, otherwise FAIL | REQ-TEST-008 |

## §D.1 Edge Cases

- **AC-001a** (REQ-TEST-001) Given a data member placed under `private slots:`
  When the target is built Then moc fails ("Not a signal or slot declaration")
  — the build failure is the detection; the fix is the trailing `private:`.
- **AC-003a** **DEFERRED to the follow-up SPEC** (REQ-TEST-003,
  REQ-TEST-004). When the skip is removed: given the tree level for the
  fixture not yet loaded, when the lookup by path runs, then the test waits
  with an 8000 ms bound — the same as the existing waits at
  `tests/panewidget.cpp:199, :206` — for a valid index rather than clicking
  an invalid index. The body part is verified by reading under AC-014.
- **AC-004a** (REQ-TEST-002, platform note) Given a run on Windows Then the
  tree-removal test is skipped by its existing `QSKIP`
  (`tests/panewidget.cpp:679-683`, statement at `:682`) and the binary is
  expected to report 25 passed / 2 skipped (the tree test is skipped
  everywhere, AC-013). Expected, not part of local macOS
  verification; verified by CI only.

## §D.2 Severity

- AC-004, AC-006: Critical (the purpose of the SPEC and its scope guard).
- AC-001, AC-002, AC-007: High. (AC-003, AC-005: deferred.)
- AC-008, AC-009, AC-010, AC-011, AC-012, AC-013, AC-014: Medium.

## §D.3 Traceability

- REQ-TEST-001: AC-001, AC-002 (edge AC-001a).
- REQ-TEST-002: AC-004 (edge AC-004a).
- REQ-TEST-003: DEFERRED to the follow-up SPEC (AC-003, AC-003a).
- REQ-TEST-004: AC-014 (code reading only; the run part, AC-003a, is deferred).
- REQ-TEST-006: AC-006.
- REQ-TEST-007: AC-007.
- REQ-TEST-008: AC-012.
- REQ-TEST-009: AC-008, AC-009, AC-011.
- REQ-TEST-010: AC-010, AC-011.
- REQ-TEST-011: AC-013 (run: the SKIP line; reading: the reason text).

Timing note: the observed ~27 s figure is from the RED run, nearly all of it
the one test that is now skipped before its waits. The GREEN run is expected well under
that and is not yet measured; AC-012 asserts only the 60 s bound.

## §D.4 Indirect Verification

- Windows behaviour (AC-004a) is verified by CI only, after push.
- The tree's follow/click behaviour (AC-003, AC-005, AC-003a) is not
  verified by this SPEC: the test is skipped (AC-013) and its body is only
  read (AC-014). The follow-up SPEC restores them.
- The pre-existing modifications to `.gitignore` and `README.md` are recorded
  at M1 step 1 and are outside the AC-006 scope check.

## §D.5 Quality Gate

- Build: exit 0. No lint/format toolchain exists in this repository.
- Test: `test_panewidget` 26 passed / 0 failed / 1 skipped in under 60 s; full CTest (after
  `cmake --build build`) green.

## §D.6 Definition of Done

- [ ] AC-001, AC-002, AC-004, AC-006..AC-014 pass with recorded evidence in
      `progress.md` §E.2 (AC-003, AC-005 and AC-003a are deferred, not due).
- [ ] `git status --porcelain` recorded at M1 shows the pre-existing modified
      files (`.gitignore`, `README.md`) and they are unchanged afterwards.
- [ ] `git diff --name-only 9d54c0f -- tests src CMakeLists.txt .github installer scripts resources`
      prints exactly `tests/panewidget.cpp`.
- [ ] Post-implementation review delivered (potential issues, suggested tests,
      limitations).
- [ ] The CI regression guard for lost slots is tracked outside this SPEC
      (out of scope by the user's decision at plan review).
- [ ] A follow-up SPEC is opened for the deferred production fix
      (plan.md §L); it removes the `QSKIP`.
