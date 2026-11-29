# SPEC Review Report: SPEC-UI-001
Iteration: 2/3
Verdict: PASS
Overall Score: 0.88

Reasoning context ignored per M1 Context Isolation. The audit used only the four
artifacts in `.moai/specs/SPEC-UI-001/`, the previous report
(`SPEC-UI-001-review-1.md`, for the defect list), and read-only checks of the
repository at HEAD `9d54c0f` with the uncommitted change to `tests/panewidget.cpp`.
No build or test run was made.

Scope: iteration 2 is the regression check over the iteration-1 defect delta
(D1-D9) plus a cross-document consistency pass over the revision
(spec.md §3 vs spec-compact.md vs plan.md vs progress.md).

Tier S (spec.md:L14): threshold 0.75 from
`.claude/rules/moai/workflow/spec-workflow.md` § SPEC Complexity Tier (L140).
Artifact set: spec.md + plan.md (AC inline in spec.md §3). No fault for the
absence of acceptance.md / research.md.

Cross-backend second opinion: not run (no `audit_model` configured, no
`mcp__moai__*` audit tools available to this agent; fail-open).

## Must-Pass Results

- [PASS] MP-1 REQ number consistency: REQ-UI-001 … REQ-UI-007 at
  spec.md:L84-L112, seven entries in sequence, three-digit padding, no gap, no
  duplicate. No stale REQ-UI-008 … 013, AC-009 or AC-010 remains in any of the
  four artifacts (grep); the only "13" left is the history note at
  progress.md:L51.
- [PASS] MP-2 EARS/GEARS format compliance (judged against the requirement
  layer only, spec.md:L84-L112): all seven entries match a GEARS pattern or
  its compound form — ubiquitous (REQ-UI-001 first clause "The folder tree's
  model shall …", REQ-UI-005 "The test … shall …"), event-driven (REQ-UI-002,
  003, 004, 006: "When …, the … shall …"), state-driven clauses ("while hidden
  files are on, the folder tree shall …", L85-L86; "while hidden files are off,
  the folder tree shall …", L89-L91), negative form (REQ-UI-007 "shall not touch
  … and shall not use …", L109-L112). Compound clauses are PASS-equivalent at
  1.0. The `Given … When … Then …` entries at L116-L166 are `AC-xxx`
  (verification layer) and were not modality-checked.
- [PASS] MP-3 YAML frontmatter validity (spec.md:L1-L16): all 12 canonical
  fields present with correct types — `id` (L2), quoted `title` (L3), quoted
  semver `version: "0.2.0"` (L4), `status: draft` (L5), ISO `created` (L6),
  ISO `updated` (L7), `author` (L8), `priority: P1` (L9), `phase: "v0.3.1
  target"` (L10, a release label, not a lifecycle token), path-like `module`
  (L11), `lifecycle: spec-anchored` (L12), comma-separated `tags` (L13). No
  `created_at` / `updated_at` / `labels` / `spec_id`. Optional allowed fields:
  `tier: S` (L14), `depends_on: [SPEC-TEST-001]` (L15).
- [N/A] MP-4 Section 22 language neutrality: single-language project (C++/Qt).
- [PASS] MP-5 D7 cross-SPEC reconciliation: D7 verb executed. One foreign
  reference, `SPEC-TEST-001` (18 occurrences);
  `.moai/specs/SPEC-TEST-001/spec.md` exists, `status: draft` — not in
  {retired, superseded, archived}. No BLOCKING finding.
- [PASS] MP-6 D8 cross-platform discipline: `grep -c syscall spec.md` → 0;
  D8 auto-pass.
- [PASS] MP-7 clarification gate: `grep -n '\[NEEDS CLARIFICATION'` over the
  four artifacts → no match. research.md does not exist (Tier S).

## Category Scores (0.0-1.0, rubric-anchored)

| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 0.75 | 0.75 | Each REQ-UI-001 … 007 (spec.md:L84-L112) has one reading after the rewording of the file-list clause (L98-L99) and the `/var` vs `/usr` clause (L121-L126). Remaining minor point: AC-004 (L135-L136) requires the row of `b` to lie in the viewport after the second toggle, plan.md test (d) (L162) asserts only "current row `b`". |
| Completeness | 1.0 | 1.0 | HISTORY (L20-L25), Overview with problem statement and goals (L27-L60), Background (L62-L75), Requirements (L82-L112), ACs (L114-L166), Commands (L168-L180), Traceability (L182-L197), Constraints, Out of Scope with three `### Out of Scope — <topic>` H3 headings and bullets (L226-L253); frontmatter complete. REQ 7 and AC 8 are within the Tier S ceilings (8 each; `spec-workflow.md` L146-L152). |
| Testability | 1.0 | 1.0 | Every AC is binary and carries a concrete observation: time bounds 8000 ms (L119-L120, L129-L130, L132-L137, L141), the `Totals:` line and exit status (L147-L153), the CTest line (L150-L152), `git diff --name-only -- src tests CMakeLists.txt` (L154-L157), the two greps (L160-L166, L178-L179). No "appropriate" / "adequate" / "reasonable" / "proper". |
| Traceability | 0.75 | 0.75 | Every REQ-UI-001 … 007 is referenced by at least one of AC-001 … AC-008 and every AC references existing REQs; the inline mappings (spec.md:L116-L154) agree with the table (L184-L197) and with spec-compact.md:L17-L26. Deduction: spec-compact.md:L26 writes "REQ-UI-001, 002" and "REQ-UI-003, 005" in shorthand; the un-asserted "in the viewport" half of AC-004 in plan test (d). |

Aggregate: (0.75 + 1.0 + 1.0 + 0.75) / 4 = 0.88 — at or above the Tier S
threshold 0.75. Iteration 1 was 0.69; no score regression (0.69 → 0.88), no
STOP signal.

## Regression Check (Iteration 2)

Defects from iteration 1 (`SPEC-UI-001-review-1.md`):

- D1 AC-002-MACOS-CONTRADICTS-REQ-003 — [RESOLVED]: spec.md:L124-L126 now
  requires a tree row for `/var` ("an ancestor of the folder shown") and none
  for `/usr` ("hidden flag, not an ancestor"); plan.md:L160 test (b) asserts the
  same (source index of `/var` valid and tree index VALID; `/usr` valid, tree
  index invalid); spec-compact.md:L18 matches. Repository: `TMPDIR` is under
  `/var`, so `/var` is an ancestor; `ls -ldO /usr` shows the `hidden` flag and
  `/usr` is not an ancestor of the fixture. Consistent with REQ-UI-002
  (L89-L91) and plan.md §B (L24) / §C (L52-L55).
- D2 TIER-S-BUDGET-EXCEEDED — [RESOLVED]: 7 REQ (spec.md:L84-L112), 8 AC
  (L116-L166); stated at L79-L80, spec-compact.md:L5 and L15, progress.md:L42-L44.
  Tier stays S by owner decision (progress.md:L5).
- D3 REQ-008-SELF-CONTRADICTORY — [RESOLVED]: the file list is now part of
  REQ-UI-004 (L98-L99: "shall show or hide hidden entries exactly as it did
  before this change"), which agrees with AC-004 (L131-L137) and
  spec-compact.md:L10 and L20.
- D4 PLAN-M5-8-COUNT-WRONG — [RESOLVED]: plan.md:L204-L207 says 25 test
  functions (23 before the comment plus 2 after), `initTestCase` counted
  separately. The file declares exactly those 25 (23 + 2) under
  `private slots:`.
- D5 COMPACT-REQ-IDS-NOT-RESOLVABLE — [RESOLVED]: spec-compact.md:L17-L24 use
  REQ-UI-001 … 007. A residual shorthand remains at L26 (new N1).
- D6 QT-65-CLAIM-HAS-NO-AC — [RESOLVED]: AC-008 (L160-L166) observes the
  6.10 guard and the `invalidateFilter()` in its `#else`, and that no such call
  is added elsewhere under `src/`; commands at L178-L179; plan.md M5-9 (L208-L213)
  and §G (L226). Repository: today the only such calls are at
  `src/panels/FileProxyModel.cpp:36, 37, 39`, so "hits only in
  FileProxyModel.cpp and PaneWidget.cpp" is the correct expectation.
- D7 OVERVIEW-FACT-WRONG — [RESOLVED]: spec.md:L31-L33 names `~/.config` as
  the dot-named example; `/Users/chimin/.config` exists and is dot-named.
- D8 AC-001-SETTLED-UNBOUNDED — [RESOLVED]: AC-001 (L119-L120) "within 8000 ms
  … within 8000 ms more"; plan.md:L159 uses `QTRY_*_WITH_TIMEOUT(…, 8000)`.
- D9 REQ-IMPLEMENTATION-NAMES — [OPEN, optional]: REQ-UI-005 and REQ-UI-007
  (L100-L112) still name the test function and file paths. Left to the
  orchestrator's discretion; acceptable for a Tier S bug fix and not needed for
  the verdict.

No defect from iteration 1 is unchanged.

## Cross-document consistency of the revision

- Expected totals: `31 passed, 0 failed, 0 skipped` (macOS) and
  `30 passed, 0 failed, 1 skipped` (Windows) appear with the same basis in
  spec.md:L104-L108 and L147-L153, plan.md:L184-L186 and L221,
  spec-compact.md:L12 and L23, progress.md:L45-L47. Arithmetic: 25 existing
  (counted in `tests/panewidget.cpp`) + 4 new = 29 test functions; + `initTestCase`
  + implicit `cleanupTestCase` = 31; Windows minus the one `QSKIP` at
  `tests/panewidget.cpp:688-691` = 30 passed, 1 skipped. The counting
  convention is confirmed by the orchestrator's run (26 passed, 1 skipped =
  24 + 2), which also makes plan.md:L138 (27 passed after M2 = 25 + 2) right.
- REQ numbering and REQ-to-AC mapping: identical in spec.md §3, the
  traceability table, spec-compact.md, and plan.md:L105-L108 (AC-001 … 004 =
  the four M4 tests; AC-005, AC-006 = the restored tree test; AC-007, AC-008 =
  M5 checks).
- Restored SPEC-TEST-001 requirements: REQ-TEST-003 → REQ-UI-003,
  REQ-TEST-004 and REQ-TEST-005 → REQ-UI-005 (spec.md:L95, L103; plan.md:L99-L101).
- Cross-references to REQ numbers outside §3: spec.md:L202 (REQ-UI-007 for the
  three files), plan.md:L182 (REQ-UI-005 for the tree setting off) — both point
  at the consolidated entries that now carry the statement.
- `version` raised to 0.2.0 (spec.md:L4); HISTORY row for the revision at L25.
- Scope check AC-008 still satisfiable: `git diff --name-only` shows
  `.gitignore`, `README.md`, `tests/panewidget.cpp`; only `tests/panewidget.cpp`
  is under `src`/`tests`/`CMakeLists.txt`. `tests/panewidget.cpp` is +20/-11
  against HEAD, as plan.md:L96-L97 says.
- Milestone order M1 → M5 and hazards H-1 … H-5 are unchanged from iteration 1
  and still safe and handled.

## Defects Found

N1. COMPACT-TRACE-SHORTHAND — spec-compact.md:L26 — "AC-002 -> REQ-UI-001, 002 …
AC-005 -> REQ-UI-003, 005" abbreviates the IDs (the AC lines above use the full
IDs). — Severity: minor — Class: optional — Required fix: write the full IDs,
as on L18 and L21.

N2. TEST-D-LACKS-VIEWPORT-ASSERTION — plan.md:L162 — AC-004 (spec.md:L135-L136)
requires the row of `b` to stay "in the viewport" after the second toggle; test
(d) checks only that the row is gone and the current row is `b`. — Severity:
minor — Class: optional — Required fix: add to test (d) the viewport check that
test (a) uses, or note in plan.md that AC-004's viewport clause is observed in
test (a).

N3. M4-TABLE-CASE-LABELS — plan.md:L161-L162 — rows (c) and (d) carry no AC
label while (a) and (b) do. — Severity: minor — Class: optional — Required
fix: add "AC-003" and "AC-004" to the two rows (the mapping is already stated
at plan.md:L105-L106).

D9 (carried over, optional): spec.md:L100-L112 — REQ-UI-005 and REQ-UI-007
name a test function and file paths.

## Recommendation

PASS. Evidence per must-pass criterion:

- MP-1: seven sequential REQs, spec.md:L84-L112.
- MP-2: all seven match GEARS patterns or the compound form, spec.md:L84-L112.
- MP-3: 12 canonical fields with correct types, spec.md:L1-L16.
- MP-4: N/A (single-language project).
- MP-5: the only referenced SPEC exists with `status: draft`.
- MP-6: no `syscall` in the SPEC.
- MP-7: no `[NEEDS CLARIFICATION]` marker.

All blocking defects of iteration 1 (D1-D5, D7) are resolved and the revision
introduced no new blocking inconsistency. N1-N3 are optional and may be fixed
at the orchestrator's discretion; none affects the verdict.
