# SPEC Review Report: SPEC-UI-001
Iteration: 1/3
Verdict: FAIL
Overall Score: 0.69

Reasoning context ignored per M1 Context Isolation. The audit used only the four
artifacts in `.moai/specs/SPEC-UI-001/` plus read-only checks of the repository at
HEAD `9d54c0f` with the uncommitted change to `tests/panewidget.cpp`.

Tier S (spec.md:L14): PASS threshold 0.75 taken from
`.claude/rules/moai/workflow/spec-workflow.md` § SPEC Complexity Tier (L140).
Artifact set: spec.md + plan.md (AC inline in spec.md §3), cross-checked against
spec-compact.md and progress.md. No fault is given for the absence of
acceptance.md / research.md (Tier S).

Cross-backend second opinion: not run. No `audit_model` is set under
`.moai/config/sections/`, and the `mcp__moai__*` audit tools are not available to
this agent (fail-open; the verdict is the primary audit's).

## Must-Pass Results

- [PASS] MP-1 REQ number consistency: REQ-UI-001 … REQ-UI-013 at spec.md:L82-L117,
  13 entries in sequence, three-digit padding throughout, no gap, no duplicate.
  spec-compact.md:L7-L19 lists the same 13.
- [PASS] MP-2 EARS/GEARS format compliance (judged against the requirement layer,
  the `REQ-UI-xxx` entries of spec.md:L82-L117 only): 12 entries match a GEARS
  pattern exactly — ubiquitous (001, 009, 010: "The … shall …"), event-driven
  (002, 005, 006, 007, 008, 011, 012: "When …, the … shall …"), state-driven
  (003, 004: "While …, the … shall …"). REQ-UI-013 (L115-L117) uses the negative
  form "shall touch no code file other than …", which is the meaning of the
  canonical "shall not" form. The `Given … When … Then …` entries at L121-L161
  are `AC-xxx` (verification layer) and were not modality-checked. No
  `[DEPRECATED]` IF/THEN form.
- [PASS] MP-3 YAML frontmatter validity (spec.md:L1-L16): all 12 canonical fields
  present with correct types — `id: SPEC-UI-001` (L2, matches
  `^SPEC-[A-Z][A-Z0-9]+-[0-9]{3}$`), `title` quoted (L3), `version: "0.1.0"`
  quoted semver (L4), `status: draft` (L5, in enum), `created: 2026-11-29` (L6),
  `updated: 2026-11-29` (L7), `author` (L8), `priority: P1` (L9, in enum),
  `phase: "v0.3.1 target"` (L10 — a release label, whole value is none of
  plan/run/sync/mx), `module` path-like (L11), `lifecycle: spec-anchored` (L12),
  `tags` comma-separated string (L13). None of `created_at`, `updated_at`,
  `labels`, `spec_id` occurs. Optional fields used: `tier: S` (L14), `depends_on:
  [SPEC-TEST-001]` (L15) — both allowed by the schema's Optional Fields table.
- [N/A] MP-4 Section 22 language neutrality: single-language project (C++/Qt);
  the rule concerns multi-language tooling content.
- [PASS] MP-5 D7 cross-SPEC reconciliation: the D7 verb was executed. One foreign
  reference, `SPEC-TEST-001` (17 occurrences over the four artifacts);
  `.moai/specs/SPEC-TEST-001/spec.md` exists, `status: draft` — not in
  {retired, superseded, archived}. No BLOCKING finding. The dependency is stated
  in frontmatter (spec.md:L15), Goals (L58-L59), §2 (L72), plan.md §E (L96-L103)
  and progress.md (L31-L34).
- [PASS] MP-6 D8 cross-platform discipline: `grep -c syscall spec.md` → 0; D8
  auto-pass (D8-4).
- [PASS] MP-7 clarification gate: `grep -n '\[NEEDS CLARIFICATION'` over
  spec.md, plan.md, spec-compact.md, progress.md → no match. plan.md exists;
  research.md does not exist (Tier S) and was not checked.

No must-pass criterion failed. The FAIL verdict comes from the blocking defects
below and from an aggregate score under the Tier S threshold.

## Category Scores (0.0-1.0, rubric-anchored)

| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 0.50 | 0.50 | REQ-UI-008 contradicts itself and AC-004 (spec.md:L100-L102 vs L134-L138); AC-002's macOS clause contradicts REQ-UI-003 and plan.md §B/§C (spec.md:L126-L129 vs L87-L89, plan.md:L22-L24, L52-L55); "once the tree has settled" (L125) and "behave as before" (L101) have no stated bound; plan.md:L199-L201 gives two different counts ("27 tests", "23 … plus the 2") for the same check. |
| Completeness | 0.75 | 0.75 | HISTORY (L20-L24), Overview with problem statement and goals (L26-L59), Background (L61-L74), Requirements (L80-L117), ACs (L119-L161), Commands (L163-L173), Constraints, Out of Scope with three `### Out of Scope — <topic>` H3 headings and bullets (L202-L229); frontmatter complete. Deduction: Tier S REQ/AC budget exceeded (13 REQ vs ceiling 8; 10 AC vs ceiling 8 — `spec-workflow.md` L146-L152); REQ-UI-013's "keep building with Qt 6.5" half has no AC. |
| Testability | 0.75 | 0.75 | AC-004, AC-005, AC-006, AC-007, AC-008, AC-009, AC-010 are binary with concrete commands (spec.md:L134-L161, L165-L173). Deductions: AC-001 "once the tree has settled" (L125) needs the plan's QTRY bound to be decidable; AC-002 as written cannot pass under the specified design (D1); no AC observes the Qt 6.5 build claim of REQ-UI-013 (L117). |
| Traceability | 0.75 | 0.75 | Every REQ-UI-001 … 013 is referenced by at least one of AC-001 … AC-010, and every AC references existing REQs (spec.md:L121-L156). Deduction: spec-compact.md:L23-L26 writes `REQ-001`, `REQ-002`, … `REQ-008` — IDs that do not exist in the document. |

Aggregate: (0.50 + 0.75 + 0.75 + 0.75) / 4 = 0.69 — below the Tier S threshold 0.75.

## Facts verified against the repository

- Line citations in spec.md §1-§2 and plan.md §A/§C/§D/§J all match the working
  tree: `PaneWidget.cpp` `FolderTreeModel` :43-52, click handler :122-124,
  `directoryLoaded` re-sync :127-131, filter :234-235, `setModel` :236, root
  index :240, `toggleHidden` :993-1000, `setShowsFolderTree` :1012-1024,
  `syncTree` :1030-1046, includes :28-29; `PaneWidget.h` :14 and :203;
  `FileProxyModel.cpp` :24-41 and :89-99; `FileModel.cpp` :65, :131, :137-139;
  `Settings.cpp` :31-34 (default false); `tests/mainwindow.cpp` :766-779;
  `tests/panewidget.cpp` tree test :185-220, comment :187-190, `QSKIP`
  :191-193, lookup :213-214, Windows skip :688-691.
- `beginFilterChange()` / `endFilterChange()` exist in the installed Qt 6.10.3
  (`QtCore.framework/…/Headers/qsortfilterproxymodel.h` L124-L125); the
  `/Users/chimin/Qt/6.10.3/macos/include` directory named in the task does not
  exist, the headers live under `lib/*.framework`. The guarded pattern at
  `FileProxyModel.cpp:33-41` is as plan.md §C describes. Minimum Qt in
  `CMakeLists.txt:17` is 6.5.
- `/var`, `/tmp`, `/usr`, `/private` carry the `hidden` flag (`ls -ldO`).
  `TMPDIR=/var/folders/…/T/`, so the fixture of `tests/panewidget.cpp` lies
  below `/var` (basis of D1).
- `~/Library` carries no flags and is not dot-named (basis of D7).
- `git diff --name-only` → `.gitignore`, `README.md`, `tests/panewidget.cpp`;
  `git diff --stat -- tests/panewidget.cpp` → +20/-11 (plan.md:L96-L97 holds).
  `git diff --name-only -- src tests CMakeLists.txt` currently prints only
  `tests/panewidget.cpp`, so AC-010's scope check is satisfiable after the three
  planned edits.
- `APP_TESTS` in `CMakeLists.txt:139-140` lists 16 tests; `RC_TEST_TRASH` is
  read at `tests/fileops.cpp:412`.
- Test-count arithmetic: `tests/panewidget.cpp` declares 25 test functions plus
  `initTestCase` under `private slots:` (23 before the "added by the reviewer"
  comment, 2 after). With 4 new functions: 29 test functions + `initTestCase`
  + `cleanupTestCase` = 31 passed, 0 failed, 0 skipped on macOS; Windows 30
  passed, 1 skipped. These figures are the same in spec.md:L107-L109 and
  L147-L150, plan.md:L179-L181 and L209, spec-compact.md:L29, progress.md:L43-L45.
  They rest on QtTest counting both harness functions; that convention was not
  confirmed from the Qt sources here and is UNVERIFIED, but plan.md:L133 (27
  passed before the new tests = 25 + 2) uses the same convention.
- Milestone order M1 (RED: skip removed, failure observed) → M2 (proxy and
  rewiring, GREEN) → M3 (re-sync and `toggleHidden`) → M4 (new tests) → M5
  (verify) is safe; every test addition comes after the production change.
  Hazards H-1 … H-5 (plan.md §H) each carry a handling. Exclusions are present in
  spec.md §7 and plan.md §L and do not conflict with the included requirements.

## Defects Found

D1. AC-002-MACOS-CONTRADICTS-REQ-003 — spec.md:L126-L129 (and plan.md:L155, test (b) "`under #ifdef Q_OS_MACOS the same for /var`") — AC-002 expects no proxy row for `/var` while the pane is at `<home>/a/b`. The fixture's `<home>` lies below `/var` (`TMPDIR=/var/folders/…`), so `/var` is an ancestor of the folder shown; REQ-UI-003 (L87-L89), plan.md §B (L24: "it is the folder shown, or an ancestor of it") and the `filterAcceptsRow` rule (plan.md:L52-L55) all require a row for it. As written, AC-002 and test (b) cannot pass with the specified design, which also breaks the expected `31 passed`. — Severity: critical — Class: blocking — Required fix: drop the macOS `/var` clause from AC-002 and from test (b), or replace it with the inverse assertion (a row for `/var` exists because it is an ancestor, while a hidden folder that is not an ancestor — e.g. `/usr` — has none); keep the `.dotc` assertion.

D2. TIER-S-BUDGET-EXCEEDED — spec.md:L80-L161, progress.md:L41-L42 — 13 requirements against the Tier S ceiling of 8 and 10 acceptance criteria against the ceiling of 8 (`.claude/rules/moai/workflow/spec-workflow.md` L146-L152: "a signal to tier up or to split the SPEC, not to relax the budget"). — Severity: major — Class: blocking — Required fix: either consolidate to at most 8 REQ and 8 AC (e.g. one REQ for the test totals, the suite and the stability runs; one REQ for the tree test; one AC for the file-scope check), or re-tier to M by owner decision (which makes acceptance.md part of the artifact set).

D3. REQ-008-SELF-CONTRADICTORY — spec.md:L100-L102 — "the list of files shall behave as before (hidden entries shown or not); the change shall not alter the file list": the second clause, read of the preference change, contradicts the first and AC-004 (L134-L138), where the list names `.secret` after the toggle. — Severity: major — Class: blocking — Required fix: state that the file list's behaviour is unchanged by this work: "When the hidden-files preference changes, the file list shall show or hide hidden entries exactly as before this change."

D4. PLAN-M5-8-COUNT-WRONG — plan.md:L198-L201 — "the declarations of the 27 tests of SPEC-TEST-001 … (the 23 before … plus the 2 after)": 23 + 2 = 25, the file declares 25 test functions, and spec.md:L160 says "all 25 test functions". — Severity: minor — Class: blocking — Required fix: replace "27" with "25" at plan.md:L199.

D5. COMPACT-REQ-IDS-NOT-RESOLVABLE — spec-compact.md:L23-L26 — ACs cite `REQ-001`, `REQ-002`, … `REQ-008`; no such IDs exist (the REQs are REQ-UI-001 … 013). — Severity: minor — Class: blocking — Required fix: use the full IDs as in spec.md.

D6. QT-65-CLAIM-HAS-NO-AC — spec.md:L117 (REQ-UI-013 "the app shall keep building with Qt 6.5") — AC-010 (L156-L161) checks only the file scope; the Qt 6.5 claim is covered only by plan.md §G's grep (L214), which is not an acceptance criterion. — Severity: minor — Class: optional — Required fix: add to AC-010's Then the plan §G check (every `beginFilterChange`/`endFilterChange` hit inside the `QT_VERSION >= 6.10.0` guard), or state that the claim is verified by code reading.

D7. OVERVIEW-FACT-WRONG — spec.md:L30-L31 — "dot-named folders such as `~/Library`": `~/Library` is not dot-named and carries no `hidden` flag on this machine (`ls -ldO` shows `-`), so it is not an example of the filter's effect. — Severity: minor — Class: blocking — Required fix: replace the example with a real dot-named folder (e.g. `~/.config`, `~/.ssh`) or remove it.

D8. AC-001-SETTLED-UNBOUNDED — spec.md:L124-L125 — "once the tree has settled" has no bound; plan.md:L154 uses `QTRY` without stating a timeout for this case. — Severity: minor — Class: optional — Required fix: give the bound in AC-001 (e.g. within 8000 ms, as the neighbouring waits) or refer to plan.md M4.

D9. REQ-IMPLEMENTATION-NAMES — spec.md:L103-L117 — REQ-UI-009 … 013 name test functions, test programs and file paths (RQ-4: implementation detail in the requirement layer). — Severity: minor — Class: optional — Required fix: none required for a Tier S bug fix; acceptable as is if D2's consolidation is done.

## Regression Check (Iteration 2+ only)

Not applicable (iteration 1).

## Recommendation

1. Fix D1: rewrite the macOS part of AC-002 (spec.md:L126-L129) and plan.md M4 test (b) (L155) so that it agrees with REQ-UI-003 and plan.md §B.
2. Fix D3: reword REQ-UI-008 (spec.md:L100-L102).
3. Fix D2: bring REQ and AC counts within Tier S (8 each), or re-tier with the owner's decision and record it in progress.md.
4. Fix D4 (plan.md:L199: 27 → 25), D5 (spec-compact.md:L23-L26 full REQ IDs) and D7 (spec.md:L31).
5. Optional, at the orchestrator's discretion: D6, D8, D9.
6. After the revision, re-run the count check: every figure (25 current test functions, 29 after, 31/30 totals) must be the same in spec.md, plan.md, spec-compact.md and progress.md.
