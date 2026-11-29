# SPEC-UI-001 — Progress

## Plan-phase record

- **Tier:** S (owner's decision, kept after audit iteration 1). **Route:**
  A (main-direct). **Mode:** tdd (Reproduction-First).
- **Interview:** not skipped; the answers came from the owner with the
  request (below). No separate `interview.md`.
- **Design:** skipped (no visual design work; behaviour only).
- **Artifacts:** spec.md, plan.md (Tier S set) + spec-compact.md, progress.md.
  Acceptance criteria are inline in `spec.md` §3.

### Interview answers (owner, binding)

1. **Display behaviour with hidden files off** — option B: a hidden folder
   has no row of its own, except when it is an ancestor of, or equal to,
   the folder currently shown; that chain is shown so the current folder is
   highlighted and reachable. With hidden files on, every folder is shown
   as today.
2. **Rejected** — option A ("skip hidden folders over", reparenting visible
   descendants): not achievable with a proxy (`QSortFilterProxyModel`
   cannot reparent), and deciding which hidden folders have visible
   descendants needs a disk scan per row, which froze the GUI thread in
   probes (`/home` is an autofs trigger; blocked in `open`, 4/4 runs).
   Option C (always show everything): 20 root rows instead of 4.
3. **Scope** — three files; the proxy lives in `PaneWidget.cpp`.

### Phase 1 — SKIP

No branch is created (late-branch) and no worktree is used, so there is no
Phase 1 environment to set up or align. The run phase starts in the
current checkout. The source tree is NOT clean: `tests/panewidget.cpp`
carries SPEC-TEST-001's uncommitted change (+20/-11 versus HEAD `9d54c0f`),
which this SPEC builds on; `.gitignore` and `README.md` are modified for
unrelated reasons and are not owned by this SPEC.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, spec-compact.md, progress.md.
- SPEC ID check (Bash): `SPEC-UI-001` -> `PASS`. No other `SPEC-UI-*`
  directory exists under `.moai/specs/`.
- Requirements after revision 1: 7 (REQ-UI-001 … REQ-UI-007; ceiling 8).
  Acceptance criteria: 8 (AC-001 … AC-008; ceiling 8), inline in
  `spec.md` §3; traceability table in `spec.md` and `spec-compact.md`.
- Expected totals: macOS `31 passed, 0 failed, 0 skipped` (25 existing +
  4 new = 29 test functions, plus `initTestCase` and the implicit
  `cleanupTestCase`); Windows `30 passed, 0 failed, 1 skipped`.
- Plan-audit iteration 1: FAIL (0.69). Defects addressed in the same
  documents: D1 (AC-002: `/var` is an ancestor of the fixture and has a
  row; `/usr` is the hidden folder without one; plan M4 test (b) the
  same), D2 (13 REQ -> 7, 10 AC -> 8), D3 (REQ-UI-004: file list behaves
  exactly as before this change), D4 (25 tests of SPEC-TEST-001 in the
  plan), D5 (full IDs in spec-compact.md), D7 (`~/.config` as the
  dot-named example; `~/Library` is neither dot-named nor flagged), D6
  (Qt 6.5 guard check in AC-008), D8 (8000 ms bounds in AC-001, 003, 004,
  005).
- Audit: _<pending plan-auditor>_.

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- plan-audit iteration 1: FAIL (0.69) — `.moai/reports/plan-audit/SPEC-UI-001-review-1.md`
- plan-audit iteration 2: _<pending plan-auditor>_
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): plan in plan.md §K

## Plan audit

- plan-audit iteration 1: FAIL (0.69) — `.moai/reports/plan-audit/SPEC-UI-001-review-1.md`
- plan-audit iteration 2: PASS (0.88) — `.moai/reports/plan-audit/SPEC-UI-001-review-2.md`
- Remaining optional notes for the run phase: test (d) must also assert that the row of `b` is in the viewport after the second toggle (AC-004); M4 rows for tests (c) and (d) map to AC-003 and AC-004.
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- plan_complete_at: 2026-11-29T17:52:55Z
- plan_status: audit-ready

## §E Run evidence

_2026-11-29, manager-develop (tdd, sub-agent). Second attempt, after the
orchestrator's decision (b) on the placement: `FolderTreeProxy` stays in the
anonymous namespace of `PaneWidget.cpp`; the header names
`QSortFilterProxyModel *m_treeProxy` and forward-declares that base._

### M1 (RED)

- `cmake --build build --target test_panewidget` — exit 0
- `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` — exit 1

```
FAIL!  : TestPaneWidget::theFolderTreeFollowsAndClicksNavigate() Compared values are not the same
   Actual   (tree->currentIndex().data().toString())           : ""
   Expected ((QString(QtPrivate::qMakeStringPrivate(u"" "b")))): "b"
   Loc: [/Users/chimin/Documents/script/rust-commander/tests/panewidget.cpp(200)]
Totals: 26 passed, 1 failed, 0 skipped, 0 blacklisted, 27607ms
```

### M2/M3 (GREEN)

- Build exit 0. `Totals: 27 passed, 0 failed, 0 skipped, 0 blacklisted, 3301ms`, exit 0.

### M4 — new test functions (4)

`theTreeBringsTheFolderShownIntoView` (a, AC-001),
`hiddenFoldersHaveNoRowWhileHiddenFilesAreOff` (b, AC-002),
`theTreeShowsAHiddenFolderOnlyWhileItIsShown` (c, AC-003),
`showingHiddenFilesAddsTheirFoldersToTheTree` (d, AC-004; also asserts the
row of `b` is in the viewport after the second toggle).

### M5 (macOS 27.2.0, Qt 6.10.3)

```
$ cmake --build build --target test_panewidget            -> exit 0
$ QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget > /tmp/test_panewidget.log 2>&1; echo "exit: $?"
exit: 0
Totals: 31 passed, 0 failed, 0 skipped, 0 blacklisted, 3273ms
$ ! grep -qE '^SKIP ' /tmp/test_panewidget.log            -> exit 0
$ for i in 1 2 3 4 5; do ...; echo "run $i exit: $?"; done
run 1 exit: 0 Totals: 31 passed, 0 failed, 0 skipped, 0 blacklisted, 3223ms
run 2 exit: 0 Totals: 31 passed, 0 failed, 0 skipped, 0 blacklisted, 3456ms
run 3 exit: 0 Totals: 31 passed, 0 failed, 0 skipped, 0 blacklisted, 3511ms
run 4 exit: 0 Totals: 31 passed, 0 failed, 0 skipped, 0 blacklisted, 3675ms
run 5 exit: 0 Totals: 31 passed, 0 failed, 0 skipped, 0 blacklisted, 3815ms
$ cmake --build build                                     -> exit 0 ([18/18])
$ RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120
100% tests passed, 0 tests failed out of 16
Total Test time (real) =  21.87 sec                       -> exit 0
$ git diff --name-only -- src tests CMakeLists.txt
src/panels/PaneWidget.cpp
src/panels/PaneWidget.h
tests/panewidget.cpp
$ grep -n 'beginFilterChange\|endFilterChange\|invalidateFilter' src/panels/PaneWidget.cpp
105:    // @MX:NOTE: [AUTO] beginFilterChange/endFilterChange exist from Qt 6.10 only
110:        beginFilterChange();
111:        endFilterChange();
113:        invalidateFilter();
$ grep -rn '... ' src --include='*.cpp' --include='*.h'   -> hits only in PaneWidget.cpp (105-113) and FileProxyModel.cpp (36, 37, 39)
$ grep -n 'setFilter' src/panels/PaneWidget.cpp
310:    m_treeModel->setFilter(QDir::AllDirs | QDir::NoDotAndDotDot | QDir::Hidden);
```

Deviations and findings:

- M5-8 `git diff HEAD -- tests/panewidget.cpp | grep -c 'PROBE before Space'`
  prints 1, not 0: the diff against HEAD still shows the REMOVED probe line
  of SPEC-TEST-001 (uncommitted). The file itself has none (`grep -c` in
  the file: 0). 30 declarations under `private slots:` (25 + 4 new +
  `initTestCase`).
- H-3 verified with a temporary probe (removed again): `fileInfo(idx).isHidden()`
  is true for a dot-named folder, a `chflags hidden` folder, `/usr` and
  `/var`, false for a visible one. No `QFileInfo` fallback needed.
- H-5: no `/private/` path in any test log (0 hits); the `/var` row of AC-002
  is valid, so the prefix match holds on non-canonical paths.
- (d) needed `QTRY` for the list assertions (the listing of the new file is
  still on its way at the first toggle); `.secret` lives in `a/b`, the
  folder shown.
- The full build printed one compiler warning in a target other than
  `test_panewidget` (tail cut its text; the targeted build of the three
  changed files shows none).

### AC matrix

| AC | Status | Evidence |
|---|---|---|
| AC-001 | PASS | `theTreeBringsTheFolderShownIntoView` |
| AC-002 | PASS | `hiddenFoldersHaveNoRowWhileHiddenFilesAreOff` |
| AC-003 | PASS | `theTreeShowsAHiddenFolderOnlyWhileItIsShown` |
| AC-004 | PASS | `showingHiddenFilesAddsTheirFoldersToTheTree` |
| AC-005 | PASS | `theFolderTreeFollowsAndClicksNavigate` |
| AC-006 | PASS | no `QSKIP`, no defect comment, ends with `toggleFolderTree()` + hidden check |
| AC-007 | PASS | `Totals: 31 passed, 0 failed, 0 skipped`; 5 x exit 0; `100% tests passed, 0 tests failed out of 16` |
| AC-008 | PASS with note | three files; guard as above; PROBE grep prints 1 (removed line in the uncommitted diff) |
