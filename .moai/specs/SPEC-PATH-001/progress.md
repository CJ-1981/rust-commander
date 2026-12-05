# SPEC-PATH-001 — Progress

## Plan-phase record

- **Tier:** M (six files; by file count, as the code is well under 300
  lines). **Route:** A (main-direct). **Mode:** tdd (RED -> GREEN ->
  REFACTOR, requirement by requirement).
- **Interview:** one round. The owner's scope was given in the answer to
  one question: "Copy path and name", "Copy name" and "Copy path", as
  Total Commander has them. The one topic of Decision Point 1 (the shape in the
  context menu, `plan.md` §B) was decided by the owner on 2026-12-05:
  the recommended submenu.
- **Design:** skipped (no new screen, no new icon, no new widget).
- **Worktree / branch:** none created. Plan runs in the main checkout per
  the worktree rule (plan phase must execute in the main checkout).
- **Phase 1 — SKIP.** No worktree, no branch.
- **Prerequisite:** SPEC-CLIP-001 is in the working tree, uncommitted
  (its files are modified and new in the working tree at HEAD `ab70298`; the counts were still changing while this was written). This SPEC is
  planned against that tree and touches the same files.
- **Phase 4 mode selection — solo (`serial`).** One implementer: three
  pane functions, then the window actions that call them (M1 -> M2).
  Recommended invocation: `/moai run SPEC-PATH-001 --solo`.
- **Line numbers:** verified by reading each cited line in the working
  tree at 20:05 on 2026-11-29. They had shifted by up to six lines
  since the first reading at 19:58, because another session wrote to
  the same files (see the next point).
- **Another writer in this checkout.** At 20:03 on 2026-11-29 a second
  session working on SPEC-CLIP-001 rewrote `src/app/MainWindow.cpp`,
  `src/panels/PaneWidget.cpp`, `tests/mainwindow.cpp` and
  `tests/panewidget.cpp` (one test added to each; `NoRole` on the four
  clipboard actions), and `.moai/specs/SPEC-VIEW-001/` appeared. The
  audit was run against that newer tree. The run phase waits until that
  session is done (`plan.md` §0, hazard H-10).
- **Baseline (run in the plan phase at 20:06, offscreen, from the
  `build/` that session made at 20:03):** `test_mainwindow` 38 passed,
  `test_panewidget` 41 passed, 0 failed each. Expected after: 42 and
  44. Read again when the run starts.
- **Probe:** none of its own. The offscreen clipboard probe of SPEC-CLIP-001
  (`research.md` §6 there) is relied on for the `dataChanged` timing,
  and AC-007 does not depend on it (`QTRY_*`).
- **Naming:** `SPEC-PATH-001`, not `SPEC-CLIP-002`: SPEC-CLIP-001 numbers
  its requirements `REQ-CLIP-001..015`, so `REQ-CLIP-002` is taken by its
  second requirement.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check: `SPEC-PATH-001` -> `.moai/specs/SPEC-PATH-001/`, unique
  (the others are SPEC-CLIP-001, SPEC-TEST-001, SPEC-UI-001).
- Requirements: 6 (REQ-PATH-001..006); ceiling 16 for Tier M.
- Acceptance criteria: 7 (+3 edge cases: AC-001a, AC-005a, AC-007a);
  ceiling 16.
- `[NEEDS CLARIFICATION]` markers: none (the context menu shape was
  decided on 2026-12-05).
- Audit: two iterations; verdict of iteration 2 **audit-ready** (the
  record is under "Plan audit" below).

## §E.2 Run-phase Evidence

Run on 2026-12-05, solo and serial, in the worktree
`../rust-commander-spec-path-001` (branch `WT-path-copies`, HEAD `a61fb55`,
working tree clean at the start; SPEC-CLIP-001's work is committed there,
so the plan's line numbers were re-read before every edit). Mode: TDD,
RED -> GREEN per milestone. Nothing was committed, branched or stashed in
the worktree. Baseline before any change (fresh Release build, offscreen):
`test_mainwindow` **38 passed**, `test_panewidget` **41 passed**, 0 failed
each — the same figures the plan expected, so the after-figures stay 42
and 44.

### M1 — `PaneWidget` (REQ-PATH-001, 002; AC-001..003)

- **RED 1:** the three tests added to `tests/panewidget.cpp` after the
  clipboard block, then `cmake --build build --target test_panewidget` ->
  exit 1, first error `tests/panewidget.cpp:1326:12: error: no member named
  'copyPaths' in 'PaneWidget'` (then `copyNames`, 5 more of the same).
- **RED 2:** empty declarations (`copyPaths() {}` and friends) so that the
  core behaviour fails on an assertion before the body is written -> exit 1,
  `Totals: 41 passed, 3 failed`: each of the three fails with
  `Compared values are not the same`, actual `""` (nothing written).
- **GREEN (first run):** the three functions + the `putTextOnClipboard`
  helper (guard as `src/ops/Clipboard.cpp:10`) + `<QClipboard>`,
  `<QGuiApplication>` -> exit 2, `Totals: 43 passed, 1 failed` —
  `copyNamesPutsOnlyTheNamesOnTheClipboard`: actual `"b\none.txt"`,
  expected `"one.txt\nb"`. Test-side mistake: `acceptance.md` AC-003
  spells the text in the order of the marking, but the requirement it
  traces to (REQ-PATH-002, "the same order and form" as REQ-PATH-001's
  "top to bottom") and AC-001a make the order of the rows normative, and
  the folder row comes first (`b`, `one.txt`, `two.txt`). The expectation
  was corrected to `"b\none.txt"`; no product code was involved.
- **GREEN:** exit 0, `Totals: 44 passed, 0 failed, 0 skipped, 0
  blacklisted` (AC-001, AC-001a, AC-002, AC-003).

### M2 — `MainWindow` (REQ-PATH-003..006; AC-004..007)

- **RED 1:** the four tests added to `tests/mainwindow.cpp` after the
  clipboard block and `theEditMenuHolds…` changed to `mid(0, 3)` in the
  same edit, then `cmake --build build --target test_mainwindow` -> exit 1,
  first error `tests/mainwindow.cpp:1240:25: error: no member named
  'copyPath' in 'MainWindow::Actions'` (then `copyPathAndName`,
  `copyName`, 5 more of the same).
- **RED 2:** the `Actions` members declared and the three plain actions
  made (text, tool tip, `NoRole`) but not connected and not placed, so
  that AC-007 fails on an assertion before the wiring is written ->
  exit 1, `Totals: 38 passed, 4 failed`: AC-004 `Compared values are not
  the same` (the trigger wrote nothing), AC-005
  `'!actions.copyPathAndName->isEnabled()' returned FALSE` (never
  disabled), AC-006 `Compared values are not the same` (the Edit menu
  shape), AC-007 `'clip->paths().isEmpty()' returned FALSE` (the copy was
  not dropped).
- **GREEN (first run):** the handlers, the submenu
  `m_copyTextMenu` in `createActions()`, its `menuAction()` after
  `a.paste` in `menuActions`, the three after `edit->addSeparator()` in
  `createMenus()`, and the two row copies added to the `work` loop of
  `refreshActions()` -> exit 0 on the first run, `Totals: 42 passed,
  0 failed, 0 skipped, 0 blacklisted` (AC-004..007).

### M3 — Verification (plan §G, the M3 list of the run brief)

| Check | Command | Result |
|---|---|---|
| Build | `cmake --build build` | exit 0, no warnings |
| Pane | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` | `Totals: 44 passed, 0 failed, 0 skipped, 0 blacklisted, 4175ms` |
| Window | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` | `Totals: 42 passed, 0 failed, 0 skipped, 0 blacklisted, 2353ms` |
| Stability | the 5x run | `run 1..5 exit: 0` |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `100% tests passed, 0 tests failed out of 17`, total 24.02 sec |
| Scope | `git status --porcelain`, `git diff --stat` | exactly the six files of §J: `src/app/MainWindow.{cpp,h}`, `src/panels/PaneWidget.{cpp,h}`, `tests/mainwindow.cpp`, `tests/panewidget.cpp` (+320/-3); no untracked file |
| Key row | `git diff -- src/app/MainWindow.cpp \| grep -c -i keyrow` | 0 |
| Frozen code | `git diff -- src/ops tests/clipboard.cpp CMakeLists.txt resources README.md \| wc -l` | 0 (the tree was clean at the start, so diff vs HEAD is exactly this run's change) |

Not verified here (manual looks, as the plan allows): the native macOS
menu bar (H-2) and a paste into Terminal (H-3); the offscreen run and
AC-006's `toolTip()` assertions stand in for them in the suite.

### Deviations from plan.md and acceptance.md

- **Line numbers:** as hazard H-8 said, they had moved (SPEC-CLIP-001
  committed since); every §E site was re-read and edited at its current
  line. `tests/mainwindow.cpp` "after the clipboard block" is now the end
  of the file (after `ctrlCXAndVEditTheTextOfAFieldAndPasteNoFiles`); in
  `tests/panewidget.cpp` the end of the file likewise.
- **Tool tips are set explicitly** (`action->setToolTip(action->text())`),
  where §D said "a plain `QAction`'s tool tip is its text": the code base
  sets the tool tip of every action (the `make` helper does), REQ-PATH-006
  requires the equality and AC-006 asserts it, so it is set rather than
  relied on. The `make` helper's own two branches do the same.
- **AC-003's expected text** (test-side, recorded at M1 GREEN above):
  `one.txt\nb` corrected to `b\none.txt`, the order of the rows that
  REQ-PATH-002 mandates.
- The three actions are made with a small loop over
  `{copyPathAndName, copyName, copyPath}` for the common parts (tool tip,
  `NoRole`), with the three `connect`s written out; §E described them as
  three single declarations. The shape in the menus is as §B decided:
  flat in the Edit menu after a separator, the submenu only in the
  context menu, after `a.paste`.

## §E.3 Run-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md (progress.md updated with §E.2 above;
  `spec.md` §F table set to `pass`).
- All seven AC pass: AC-001..003 in `test_panewidget`, AC-004..007 in
  `test_mainwindow`; totals 44 and 42 passed, 0 failed, 0 skipped —
  baseline (38, 41) + (4, 3) as the plan expected.
- Full suite green: `cmake --build build` exit 0; `RC_TEST_TRASH=1 ctest`
  17/17 passed.
- Scope: exactly the six files of §J, verified by `git status --porcelain`
  and `git diff --stat`; frozen files (src/ops, tests/clipboard.cpp,
  CMakeLists.txt, resources, README.md) at 0 diff lines.
- MX tags: the two `@MX:NOTE` comments of §K are in
  `PaneWidget::putTextOnClipboard` and at the three actions in
  `MainWindow::createActions()`.
- Deviations: three, all minor and recorded in §E.2 above (stale line
  numbers, explicit tool tips, the AC-003 order correction).

## §E.4 Sync-phase Audit-Ready Signal

- **Scope (owner, 2026-12-05):** documents only, before any merge. The
  owner tried the app from the worktree on macOS and reported that it
  works (the real menu bar and a paste, the two items the run left to a
  person).
- **README.md:** a subsection "Copying a path as text" under "Copy, cut
  and paste" (the three commands, where they are, the one-clipboard
  rule). No key-table entry: the three have no key.
- **`.moai/project/product.md`:** the clipboard line and the Edit menu
  line name the three commands.
- **Where it is committed:** on `WT-path-copies` (`d77dd16`), with the
  code it describes, because the owner asked for the sync before the
  merge and `main` does not build the feature yet. Nothing of the sync
  is on `main`.
- **Quality:** unchanged since the run (code untouched): 42 and 44
  passed, 17 of 17 in CTest.
- **Deviation from the take-on rule:** no sync row was opened in
  `.moai/plans/roadmap.md` before this sync; the run row had been closed
  at `08568c6`. The sync took one commit and is over.
- **Not done:** no CHANGELOG exists in the repository; none was made.

## Plan audit

- plan-audit iteration 1 (2026-11-29 20:00-20:03, read-only
  `general-purpose` agent standing in for `plan-auditor`, which this
  harness cannot spawn): verdict "needs revision"; Completeness 4,
  Correctness 2, Testability 3, Consistency 2.
  - BLOCKER — stale baseline: the tree had changed under the plan (38 and
    41 passed, not 37 and 40; line numbers shifted). Resolved: every
    citation re-read at 20:05, both programs run at 20:06.
  - MAJOR — the Edit menu was flat in `plan.md` §B and a submenu in §E,
    AC-006 and the compact file. Resolved: flat in the Edit menu, a
    submenu only in the context menu, everywhere.
  - MAJOR — AC-007 pasted into the active (left) pane, so the cut was not
    moved to `b`. Resolved: the right pane is made active first.
  - MINOR — AC-004 and AC-005 did not say how the right pane becomes
    active. Resolved: a click on the empty part of its list.
  - MINOR — `m_biggerText` was cited as an icon-free action and has an
    icon. Resolved: the precedent is dropped.
  - MINOR — seven citation mismatches. Resolved.
  - MINOR — AC-006 asserted a tool tip and the key row that no
    requirement named. Resolved: the tool tip is in REQ-PATH-006; the
    key row was already in it.
  - MINOR — the stale-listing half of REQ-PATH-004 has no test.
    Resolved: named as indirect in `spec.md` §F and `acceptance.md` §D.4.
  - MINOR — `fileName()` against the `dirName()` the pane uses.
    Resolved: `dirName()`.
- plan-audit iteration 2 (20:09-20:10, the same agent): verdict
  **audit-ready**; Completeness 4, Correctness 4, Testability 4,
  Consistency 4. The nine findings of iteration 1 are resolved; the
  baseline (38 and 41 passed) and the +4 / +3 arithmetic were confirmed
  by running both programs. Six minor findings remained and were applied
  right after: two slot counts, two citations in `spec.md`, the file
  counts in this record, `NoRole` added to REQ-PATH-006 (AC-006 asserts
  it), the flat alternative noted in `plan.md` §E and the compact file,
  and this record no longer stating a verdict before it was given.
- Harness note: `plan-auditor` is not spawnable in this harness; a
  read-only `general-purpose` agent did the audit with its brief.
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): minimal plan in plan.md §K
- plan_complete_at: 2026-11-29T20:10:00+01:00
- plan_status: audit-ready
