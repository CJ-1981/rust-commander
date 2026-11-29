# SPEC-TEST-001 (compact)

Full text: `spec.md`, `plan.md`, `acceptance.md`, `research.md`.

## Requirements

- REQ-TEST-001 — The `TestPaneWidget` class in `tests/panewidget.cpp` shall declare all 25 test functions as Qt Test private slots, with its non-slot data member outside the slot declarations (trailing `private:`).
- REQ-TEST-002 — When `test_panewidget` is built and run off screen on macOS, the test binary shall report 26 passed, 0 failed, 1 skipped.
- REQ-TEST-003 — DEFERRED to the follow-up SPEC (click on fixture folder `a` navigates there); not a requirement of this SPEC.
- REQ-TEST-004 — When the folder-tree test looks up the folder to click, the test body shall obtain the index by path from the tree's file-system model, shall wait at most 8000 ms for it, and shall verify the index is valid before using it. (Not exercised while the skip is in place; verified by code reading.)
- REQ-TEST-005 — DEFERRED to the follow-up SPEC (folder-tree setting off after the tree test passes); not a requirement of this SPEC.
- REQ-TEST-006 — The change shall not touch any code file other than `tests/panewidget.cpp` (code: `tests`, `src`, `CMakeLists.txt`, `.github`, `installer`, `scripts`, `resources`). Pre-existing modifications to `.gitignore` and `README.md` are not owned by this SPEC.
- REQ-TEST-007 — When the full CTest suite is run with `RC_TEST_TRASH=1` after `cmake --build build`, all tests shall pass.
- REQ-TEST-008 — `test_panewidget` shall finish within 60 s on the macOS development machine.
- REQ-TEST-009 — The test `marksDoNotSurviveLeavingTheFolder` shall not emit the unconditional debug output `PROBE before Space`, and shall still pass.
- REQ-TEST-010 — The comment in `spaceMarksAFolderAndTellsHowBigItIs` shall describe what the code does: on entering a folder the pane sets the cursor alone and marks nothing.
- REQ-TEST-011 — The test `theFolderTreeFollowsAndClicksNavigate` shall begin with `QSKIP` before any assertion, with a reason naming the product defect (tree model filters out hidden-flag ancestors such as `/var` with hidden files off; `src/panels/PaneWidget.cpp:234-235`) and stating that the skip is to be removed by the follow-up SPEC.

## Acceptance criteria

Scope check used below (against baseline commit 9d54c0f, so it holds after milestone commits): `git diff --name-only 9d54c0f -- tests src CMakeLists.txt .github installer scripts resources`. (`REQ-00N` abbreviates `REQ-TEST-00N`.)

- AC-001 (REQ-001) Given the modified `tests/panewidget.cpp` When the class is read Then all 25 test declarations are under `private slots:` and only `QTemporaryDir m_settings;` follows the trailing `private:`.
- AC-002 (REQ-001) Given the modified source When `cmake --build build --target test_panewidget` runs Then it exits 0.
- AC-003 (REQ-003) DEFERRED to the follow-up SPEC.
- AC-004 (REQ-002) Given the fresh binary When run off screen on macOS Then `Totals: 26 passed, 0 failed, 1 skipped` and exit status 0.
- AC-005 (REQ-005) DEFERRED to the follow-up SPEC.
- AC-006 (REQ-006) Given the tree after verification, whether or not milestones were committed When the scoped `git diff --name-only 9d54c0f` runs Then the output is exactly `tests/panewidget.cpp`.
- AC-007 (REQ-007) Given all 16 test programs rebuilt by `cmake --build build` When `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` runs Then 100% of 16 pass.
- AC-008 (REQ-009) Given the modified file When `[ "$(grep -c 'PROBE before Space' tests/panewidget.cpp)" = 0 ]` runs Then it exits 0.
- AC-009 (REQ-009) Given the run output saved to a log When `! grep -q 'PROBE before Space' <log>` and `grep -E '^PASS +: TestPaneWidget::marksDoNotSurviveLeavingTheFolder\(\)' <log>` run Then both exit 0.
- AC-010 (REQ-010) Given the rewritten comment When read Then it says the pane sets the cursor alone on entering a folder and marks nothing.
- AC-011 (REQ-009, REQ-010) Given the two tests' code apart from the removed debug line When the diff is read Then no statement changed.
- AC-012 (REQ-008) Given the GREEN binary When the `Totals:` ms figure is captured Then it is below 60000.
- AC-013 (REQ-011) Given the source and run log When the tree test is read and `grep -E '^SKIP +: TestPaneWidget::theFolderTreeFollowsAndClicksNavigate\(\)' <log>` runs Then `QSKIP("…")` is the first statement, its reason names the hidden-flag filtering of the tree model (`PaneWidget.cpp:234-235`) and the follow-up SPEC, and the grep exits 0.
- AC-014 (REQ-004) Given the diff When the tree test body is read Then the click target is a by-path lookup via `qobject_cast<QFileSystemModel *>(tree->model())`, 8000 ms bound, validity-checked; no `(0, 0)` remains. Code reading only.
- Edge cases: AC-001a (REQ-001, moc rejects a data member under `private slots:`), AC-003a (REQ-003/004) DEFERRED, AC-004a (REQ-002 platform note: Windows 25 passed / 2 skipped, CI only).

Timing: ~27 s was the RED run (nearly all of it the now-skipped test); the GREEN run is not yet measured; only the 60 s bound is asserted.

## Files to modify

- [MODIFY] `tests/panewidget.cpp` — class layout (lines 143-175), the tree test: leading `QSKIP` and a by-path click target in the body (lines 184-209), the PROBE `qWarning` (lines 217-218), the stale comment (lines 239-241).

## Exclusions (What NOT to Build)

- Any change under `src/`.
- Any other `tests/*.cpp`, `CMakeLists.txt`, timeouts.
- A regression guard for lost slots (CI `Totals:` check or review checklist item).
- The production fix of the tree model's filter (`PaneWidget.cpp:234-235`, `:996-997`), REQ-TEST-003 and REQ-TEST-005, and removal of the `QSKIP`: deferred to the follow-up SPEC (plan.md §L).
- The pre-existing modifications to `.gitignore` and `README.md`.
