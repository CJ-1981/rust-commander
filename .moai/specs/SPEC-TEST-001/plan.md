# SPEC-TEST-001 — Implementation Plan

Status: revised mid-run (2026-11-29) after the run was BLOCKED at M2; the
user narrowed the SPEC to test-only scope and moved the production fix to a
follow-up SPEC. Tier M. Route A (main-direct). Development mode: `tdd`
(`quality.yaml` `constitution.development_mode`), applied as
Reproduction-First.

## §A Context

See `spec.md` §A and `research.md`. One file changes: `tests/panewidget.cpp`.
Four edits: the access-specifier layout of `class TestPaneWidget` (lines
143-175; DONE in M2), a `QSKIP` at the top of
`theFolderTreeFollowsAndClicksNavigate` plus a corrected click target in its
body (lines 184-209; M3), the PROBE `qWarning` in
`marksDoNotSurviveLeavingTheFolder` (lines 217-218; M3b) and the comment in
`spaceMarksAFolderAndTellsHowBigItIs` (lines 239-241; M3b).

Why the scope changed: the tree test fails at line 199 (the "tree follows"
wait), before its click. The cause is a product defect — the folder tree's
model filters out ancestors that carry the BSD `hidden` flag (`/var`,
`/private`, `/tmp`, …) when hidden files are off, so the tree cannot follow
any folder below them — and a production change is outside REQ-TEST-006.
Evidence: `research.md` §4.

## §B Known Issues

- **Product defect (out of scope, follow-up SPEC):** `FolderTreeModel`'s
  filter drops hidden-flag ancestors (`src/panels/PaneWidget.cpp:234-235`,
  `:996-997`); `syncTree` (`:1030-1046`) gives up on an invalid index.
- **Test defect (in scope, body only):** `tests/panewidget.cpp:203-205`
  clicks positional index `(0, 0)`, the first top-level row of a tree rooted
  at `/`.
- `tests/panewidget.cpp:217-218` unconditional `qWarning() << "PROBE before Space: ..."`.
- `tests/panewidget.cpp:239-241` comment says the pane "marks the first row of
  a folder on entering". The code does not: `PaneWidget::restoreSelection`
  (`src/panels/PaneWidget.cpp:783-845`) sets the cursor with
  `QItemSelectionModel::NoUpdate` (`:823`, `:842`); see its own comment at
  `:830-832`.

## §C Pre-flight

- [x] `git status --porcelain` recorded at M1: `.gitignore`, `README.md`
      modified (pre-existing, not owned by this SPEC); no change under
      `tests/`, `src/`, `CMakeLists.txt` at that point.
- [x] Build tree configured (`build/`, Ninja).

## §D Constraints

- Only `tests/panewidget.cpp` may differ at the end among code files:
  `git diff --name-only -- tests src CMakeLists.txt .github installer scripts resources`
  must print exactly `tests/panewidget.cpp` (or `git diff --name-only 9d54c0f -- tests src CMakeLists.txt .github installer scripts resources`, against the baseline commit, when milestones have been committed). The pre-existing modifications to
  `.gitignore` and `README.md` are outside that scope and are not touched.
- No production code, no CMake, no other test file.
- No second `private slots:` block; follow `tests/mainwindow.cpp:113-155`.

## §E Milestones (Reproduction-First, RED -> GREEN)

Line numbers below are those of the source after M2 (the class-layout edit
removed three lines and added three, so nothing moved). Inserting the
`QSKIP` in M3 shifts the lines of everything after it.

### M1 — Reproduce the silent skip (baseline) — DONE

1. Recorded `git status --porcelain`: ` M .gitignore`, ` M README.md`, plus
   untracked tooling; nothing under `tests/`, `src/`, `CMakeLists.txt`.
   (`git rev-parse --short HEAD` -> `9d54c0f`.)
2. Rebuilt `test_panewidget` from the untouched source.
3. Ran `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget`:
   `Totals: 2 passed, 0 failed, 0 skipped, 0 blacklisted, 2ms`
   (`initTestCase`, `cleanupTestCase` only).
4. Evidence: `progress.md` §E.2.

### M2 — Restore the slots; observe the failing reproduction (RED) — DONE

1. Removed `private:` at line 146 and moved `QTemporaryDir m_settings;` after
   the last declaration. Build exit 0, no moc error.
2. Ran: `Totals: 26 passed, 1 failed, 0 skipped, 0 blacklisted, 27744ms`
   (27547 ms on the confirming rerun). The only failure:
   `theFolderTreeFollowsAndClicksNavigate` "Compared values are not the same"
   at **`tests/panewidget.cpp:199`** (the "tree follows" wait; actual `""`,
   expected `"b"`). The click at lines 201-206 is never reached.
3. Diagnosis (probe, 6/6 runs, deterministic): product defect, see §B and
   `research.md` §4. Not fixable within REQ-TEST-006 -> BLOCKED, scope
   narrowed by the user.
4. Evidence: `progress.md` §E.2.

### M3 — Skip the tree test with a reason; correct its click target (GREEN)

Edit `theFolderTreeFollowsAndClicksNavigate` (`tests/panewidget.cpp:184-209`):

1. **First statement of the test body, before any assertion:**
   `QSKIP("…");` with a reason that names the product defect and points at
   the follow-up SPEC (SPEC-UI-001). It must say that the tree model filters out
   hidden-flag ancestors such as `/var` when hidden files are off
   (`src/panels/PaneWidget.cpp:234-235`), so the tree cannot follow a folder
   below them, and that this skip is to be removed by the follow-up SPEC (SPEC-UI-001).
2. **Body only (not exercised while the skip is in place):** replace the
   positional index at lines 203-205 with a lookup by path of the fixture
   folder `a`:
   - `tree->model()` is a `QAbstractItemModel *`; the by-path lookup needs
     `qobject_cast<QFileSystemModel *>(tree->model())->index(f.path("a"))`
     (`FolderTreeModel` derives from `QFileSystemModel`,
     `src/panels/PaneWidget.cpp:43`). Add `#include <QFileSystemModel>` to the
     test file's include block (it is not there today, and `PaneWidget.h` only
     forward-declares the class); that include is part of this edit.
   - Wait for it with `QTRY_VERIFY_WITH_TIMEOUT(…, 8000)` — the same 8000 ms
     bound as the existing waits at `tests/panewidget.cpp:199, :204, :206` —
     and check the index is valid before emitting `tree->clicked(index)`.
   - Remove the now-unused `there` / `rowCount` wait if the new lookup
     covers it. Keep the lines 197-199 follow wait and the final
     `toggleFolderTree()` / `QVERIFY(!tree->isVisible())` unchanged; they
     are restored to duty by the follow-up SPEC (SPEC-UI-001).
   - Change no other statement of the test.
3. Rebuild. Expected: `26 passed, 0 failed, 1 skipped`.

Rejected alternatives: fixing the production filter (out of scope,
REQ-TEST-006); moving the fixture out of `$TMPDIR` (would hide the product
defect instead of naming it, and the click at `(0, 0)` would still be wrong).

### M3b — Remove the debug output and correct the comment

1. In `marksDoNotSurviveLeavingTheFolder` (`tests/panewidget.cpp:217-218`),
   delete the two lines of `qWarning() << "PROBE before Space: ..."`. Change
   nothing else in the test.
2. In `spaceMarksAFolderAndTellsHowBigItIs` (`tests/panewidget.cpp:239-241`),
   rewrite the comment so it states what happens: on entering a folder the
   pane puts the cursor on a row and marks nothing
   (`PaneWidget::restoreSelection`, `src/panels/PaneWidget.cpp:830-842`), so
   the cursor already stands on `b` unmarked. The `clearSelection()` call
   that follows stays as a guard, and the comment says so. The code is not
   changed.

Note on line references: `src/panels/PaneWidget.cpp:260` is the tab-change
lambda (it calls `rememberSelection()`), not cursor placement; cursor
placement is at `:823` and `:842` inside `restoreSelection` (`:783`).

### M4 — Verify

1. `cmake --build build --target test_panewidget` succeeds.
2. `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget > /tmp/test_panewidget.log 2>&1; echo "exit: $?"`
   — the log prints `Totals: 26 passed, 0 failed, 1 skipped` and the echoed exit
   status is 0. (No `| tee` pipe: it would hide the binary's exit status.)
3. `grep -E '^SKIP +: TestPaneWidget::theFolderTreeFollowsAndClicksNavigate\(\)' /tmp/test_panewidget.log`
   matches (Qt Test prints `SKIP   :`).
4. `ctest --test-dir build -R '^panewidget$' --output-on-failure --timeout 120` passes.
5. `cmake --build build` — all 16 test programs are rebuilt from current
   sources, so the suite does not run stale binaries.
6. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` — all pass.
7. `[ "$(grep -c 'PROBE before Space' tests/panewidget.cpp)" = 0 ]` (exit 0;
   `grep -c` alone exits 1 on zero matches).
8. `! grep -q 'PROBE before Space' /tmp/test_panewidget.log` (exit 0).
9. `git diff --name-only -- tests src CMakeLists.txt .github installer scripts resources`
   prints exactly `tests/panewidget.cpp`.
10. Duration: the `Totals:` ms figure is below 60000 (command in §F).
11. Record evidence in `progress.md` §E.2 and the §E.3 signal.

## §F Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build --target test_panewidget` | exit 0 |
| Count | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | `26 passed, 0 failed, 1 skipped` |
| Tree test skipped | `grep -E '^SKIP +: TestPaneWidget::theFolderTreeFollowsAndClicksNavigate\(\)' /tmp/test_panewidget.log` | exit 0 |
| Entry | `ctest --test-dir build -R '^panewidget$' --output-on-failure --timeout 120` | 100% tests passed |
| Suite | `cmake --build build && RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | 100% tests passed |
| Debug output gone | `[ "$(grep -c 'PROBE before Space' tests/panewidget.cpp)" = 0 ]` | exit 0 |
| No PROBE in run output | `! grep -q 'PROBE before Space' /tmp/test_panewidget.log` (file exists, non-empty) | exit 0 |
| Scope | `git diff --name-only -- tests src CMakeLists.txt .github installer scripts resources` | `tests/panewidget.cpp` |
| Duration | `ms=$(QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| sed -n 's/.*Totals: .* \([0-9]*\)ms$/\1/p'); [ -n "$ms" ] && [ "$ms" -lt 60000 ]` | exit 0 |
| Click target (by reading) | the diff of the tree test shows `qobject_cast<QFileSystemModel *>(tree->model())`, the by-path `index(...)`, a validity check and an 8000 ms bound | present |

## §G Risks

- **Windows never ran these 25 since the tree landed.** The tree is rooted at
  `/` (`src/panels/PaneWidget.cpp:240`); on Windows the root is a drive, and
  path lookups differ. `reviewTheFolderShownIsRemovedByAnotherProgram` is
  skipped on Windows (`#ifdef Q_OS_WIN` block `tests/panewidget.cpp:679-683`,
  the `QSKIP` itself at `:682`), and the tree test is now skipped everywhere,
  so Windows should report 25 passed / 2 skipped. Any Windows CI failure is
  a blocker to report, not to patch in production code.
- **Tree test slow on failure** no longer applies while it is skipped: the
  RED run's ~27 s were nearly all this one test (24651 ms run alone; its
  time is not broken down — one 8000 ms wait at line 199 plus loading the
  tree model of `/`). The GREEN run should be much faster; not yet measured. Only the 60 s bound (REQ-TEST-008, AC-012) is asserted.
- **Suite time** rises from about 2 ms for this entry to the GREEN duration
  of the other 24 tests (folder size up to 15 s, watcher debounce).
- **Timing-sensitive tests** (15 s folder size, 150 ms debounce, popup poll)
  passed on macOS offscreen; CI runners may differ.
- **A skipped test is a blind spot.** Until the follow-up SPEC (SPEC-UI-001) lands, nothing
  runs the tree's follow/click behaviour. The skip reason and plan.md §L
  carry the pointer; the follow-up SPEC (SPEC-UI-001) removes the skip.
- **State leak on failure — not covered by this SPEC.** Without a per-test
  `init()`, a failure inside the tree test used to leave `files/folderTree`
  on for the tests that follow. With the `QSKIP` first, the test toggles
  nothing, so today no leak is possible. The question moves to the follow-up
  SPEC together with REQ-TEST-005.

## §H Anti-Patterns

- Adding a second `private slots:` block instead of moving the member.
- Fixing the test by changing the production tree model (out of scope here).
- A bare `QSKIP()` without a reason, or one that does not name the defect
  and the follow-up SPEC (SPEC-UI-001).
- Leaving the click at `(0, 0)` under the skip (it would fail the moment the
  skip is removed).
- Weakening an assertion (e.g. accepting any directory).
- Running the full suite without `cmake --build build` first (stale binaries
  for the other 15 programs).
- Using bare `grep -c` (exit 1 on zero matches) in a `&&` chain.
- Changing the test's behaviour while fixing its comment (M3b edits comments
  and debug output only).

## §I Out of scope / optional

Decided at plan review and at the M2 stop (2026-11-29):

- Regression guard for lost slots: a CI step that checks each test binary's
  `Totals:` line, or a review checklist item. It would touch
  `.github/workflows/ci.yml`, which REQ-TEST-006 forbids in this SPEC.
- The production fix of the folder tree, and with it the tree test's
  follow and click assertions (REQ-TEST-003, REQ-TEST-005): see §L.

## §J Cross-References

- `spec.md`, `acceptance.md`, `research.md`, `spec-compact.md`, `progress.md`.
- Reference implementation pattern: `tests/mainwindow.cpp:113-155`.

## §J MX tag plan (Phase 14)

Depth: lightweight scan. The SPEC touches `tests/panewidget.cpp` only; no production code, no public API, no high fan-in function.

- `@MX:ANCHOR`: none required. The file has no function with fan-in >= 3.
- `@MX:WARN`: none. No new threads, timers or platform branches are introduced; the existing Windows `QSKIP` (lines 679-683 before M3) stays as it is.
- `@MX:NOTE` (optional, at the class layout once REQ-TEST-001 is done): one note above the trailing `private:` stating that every test function must sit under `private slots:` and that a data member placed before them silently turns them into non-slot member functions. Reference: `tests/mainwindow.cpp:113-155`.
- `@MX:TODO` (optional, beside the new `QSKIP`): the skip is temporary; remove it with the follow-up SPEC (SPEC-UI-001) that fixes the tree model's filter.
- Existing `@MX` tags in the file: none to preserve beyond what is there.

## §K Git environment (Phase 13)

`git-strategy.yaml` has `branch_creation.auto_enabled: false`, so this SPEC is late-branch: no branch is created at plan time, nothing is pushed, and the SPEC files stay on the current branch (`main`). A branch is switched to manually at PR time if wanted (`git switch -c fix/SPEC-TEST-001-panewidget-slots`).

## §L Follow-up (deferred to a second SPEC; ID not assigned yet)

Deferred from this SPEC at the M2 stop:

- **Production fix.** The tree model's filter must always include
  `QDir::Hidden` — at `src/panels/PaneWidget.cpp:234-235` (construction) and
  `:996-997` (`toggleHidden`) — so that hidden-flag ancestors of a folder
  (`/var`, `/private`, `/tmp`, `/etc`, `/usr`, `/opt`, `/Volumes`, or a
  dot-prefixed folder such as `~/Library`) are always in the model and
  `QFileSystemModel::index(path)` can build the whole ancestor chain. The
  user's hidden preference is then applied at display level, e.g. through a
  `QSortFilterProxyModel` in front of the tree model or an override in
  `FolderTreeModel`, keeping hidden ancestors of the current folder
  reachable. `syncTree` (`:1030-1046`) needs no change in principle.
- **Test side.** Remove the `QSKIP` from
  `theFolderTreeFollowsAndClicksNavigate`; the follow wait (line 199) and
  the by-path click (REQ-TEST-004, already in the body) become live again,
  and the deferred REQ-TEST-003 (click lands in the fixture folder) and
  REQ-TEST-005 (folder-tree setting off afterwards) are restored as
  requirements, including the failing-path question (per-test `init()`).
- **Expected totals afterwards:** macOS `27 passed, 0 failed, 0 skipped`;
  Windows `26 passed, 1 skipped`.
- **Related:** `.moai/project/tech.md` and `.moai/project/structure.md:190`
  describe the defect state and are updated in this SPEC's sync phase.
