# SPEC Review Report: SPEC-OPS-001

Iteration: 2/3
Verdict: PASS
Score: 1.00

Tier S (frontmatter `tier: S`, spec.md:14); PASS threshold 0.75. Delta-scoped re-audit per the Retry Loop Contract: the D1–D6 blocking set from review-1, plus a regression sweep over the revision (numbering, traceability, cross-artifact test agreement, frontmatter, Out of Scope). All six blocking defects are fixed with evidence; the revision introduced no new blocking defect; all seven must-pass items pass; 1.00 ≥ 0.75. No author reasoning was passed in; nothing to ignore per M1.

## Must-Pass Results

- [PASS] MP-1 REQ number consistency: REQ-OPS-001..008 at spec.md:84-91 — sequential, no gaps, no duplicates, consistent `REQ-OPS-0NN` padding; identical set and verbatim-identical text at spec-compact.md:7-14 (verified by diff).
- [PASS] MP-2 EARS/GEARS format compliance (judged against the REQUIREMENT layer, spec.md §C only — ACs graded under Group 4): all 8 REQs match a GEARS pattern. REQ-OPS-001/003/004/005/006/007/008 are Event-driven ("When …, the `OperationRunner` shall …", including REQ-OPS-008's embedded canonical negative "shall not hold"); REQ-OPS-002 is State-driven ("While a job is held, the window shall …"). No informal "should/may", no deprecated `If … then` form.
- [PASS] MP-3 YAML frontmatter validity: all 12 canonical fields present at spec.md:2-14, field-by-field against spec-frontmatter-schema.md § Canonical 12 Required Fields — `id` SPEC-OPS-001 (matches `^SPEC-[A-Z][A-Z0-9]+-[0-9]{3}$`), `title` quoted, `version` "0.2.0" quoted semver, `status: draft` (valid enum), `created`/`updated` 2026-12-05 ISO, `author`, `priority: P1`, `phase: "v0.3.1 target"` (release label; not a prohibited stage name), `module` path-like, `lifecycle: spec-anchored`, `tags` comma-separated string. Grep for `created_at`/`updated_at`/`labels`/`spec_id` → no match. `tier: S` is the documented optional field.
- [N/A] MP-4 Section 22 language neutrality: single-language SPEC (C++/Qt project, src/ops); auto-passes.
- [PASS] MP-5 D7 cross-SPEC reconciliation: body references only SPEC-CLIP-001 (spec.md:158); it exists with `status: draft` (verified this session) — no retired/superseded/archived reference, no BLOCKING.
- [PASS] MP-6 D8 cross-platform discipline: `grep -c syscall` = 0 in both spec.md and plan.md; auto-PASS.
- [PASS] MP-7 clarification gate: `grep -n "NEEDS CLARIFICATION"` over plan.md → no match; research.md does not exist at Tier S (N/A per MP-4 precedent). progress.md:52 correctly reports "none" and records the two candidates as hazards (H-2, H-8) instead.

## D1–D6 Delta Verification

| Defect | Status | Evidence |
|---|---|---|
| D1 — test-count arithmetic inconsistent (8 vs 9 slots, impossible Totals, "out of 18") | FIXED | plan.md:109 §E "9 new slots (§F)"; plan.md:121 §F "Nine new test slots."; plan.md:178-180 "Expected: `Totals: 17 passed, 0 failed, 1 skipped` (9 existing and 8 new pass; AC-004a is the one skipped). With `RC_TEST_TRASH=1`: `18 passed, 0 failed, 0 skipped`"; plan.md:180-181 "The other 16 programs keep their totals"; plan.md:194 §G "`0 tests failed out of 17`". Independently recounted: plan.md §F defines exactly 9 test slots (AC-001, -002, -003, -004, -004a, -005, -006, -007, -008); tests/operationrunner.cpp:97-107 declares exactly 9 existing slots with zero `QSKIP` (so 9 existing pass); CMakeLists.txt:143-144 lists exactly 17 `APP_TESTS` programs (16 besides `operationrunner`). Arithmetic: 9+9 = 18 total, AC-004a QSKIPs by default → 17 passed / 1 skipped; trash env → 18 / 0 / 0; CTest suite = 17. Every Totals string in plan.md §F, plan.md §G and spec-compact.md:32-33 agrees. |
| D2 — AC-006's test mapping conflicted across artifacts | FIXED | All three tables now agree: spec.md:130 `AC-006 \| REQ-OPS-002 \| theGuiStaysFreeWhileAJobIsHeld`; plan.md:160-162 (same name, heartbeat pattern); spec-compact.md:28 (same). `resumeAllLetsTheQueueRun` is gone from the whole SPEC directory (grep → no match). All 9 names verified identical across spec.md §F, plan.md §F and spec-compact.md. |
| D3 — Tier S budget exceeded (10 REQ / 11 AC) | FIXED | spec.md §C now carries exactly 8 REQs (:84-91) and spec.md §F exactly 8 numbered ACs (:124-132); AC-004a (spec.md:128, plan.md:151-155, spec-compact.md:26) is a suffixed sub-criterion pairing within AC-004's family and not a separate numbered criterion. HISTORY documents the merge (spec.md:24, "0.2.0"); progress.md:50-51 states 8 (+1 edge case) against the ceiling. 8/8 within budget. |
| D4 — CTest timeout mis-cited and not in force | FIXED | spec.md:103-105 now states it truthfully: "`CMakeLists.txt:140` sets `CTEST_TEST_TIMEOUT` to 60, but nothing applies it to the tests; the bound that holds is the plan's own `ctest --timeout 120`." Verified in the current tree: CMakeLists.txt:140 is `set(CTEST_TEST_TIMEOUT 60)`; the foreach at :145-150 sets only NAME and `ENVIRONMENT` (:149), no `TIMEOUT` property; no `CTestConfig.cmake`/`CTestCustom.cmake` exists. plan.md:227-231 (H-8) documents the same; "making the CTest timeout take effect" is excluded in both spec.md:149 and plan.md:276; §G's operative bound is `--timeout 120` (plan.md:194). |
| D5 — old AC-003 not executable as sequenced (pre-pause assertion unobservable) | FIXED | The criterion was restructured into AC-002 (plan.md:134-140, `theWindowShowsAtOnceAndTheButtonsFollow`): pause at once → within 400 ms the window is found with label starting "Paused", buttons "Resume"/"Pause all", bar value identical 200 ms later; then resume() → "Pause"/"Pause all" while still open; pauseAll() → "Resume"/"Resume all". No pre-pause assertion remains. Observability holds: Decision 1 step 1 (plan.md:27-29) posts the held update without the 400 ms show delay, and updateProgress derives button texts from `isPaused()`/`isHoldAll()` (plan.md:79, :107); the 256 MiB copy continues for a few tenths of a second after resume, so the still-open checks are executable. |
| D6 — stale baseline commit in plan/progress | FIXED | plan.md:6-10 reframed: the audit "confirmed every citation against the tree at `08568c6`" (historical statement, true) and "the run phase does not start from a commit named here: it starts from `main` at the HEAD it finds and re-reads each cited line first (H-7)" (H-7 retained at plan.md:224-226). progress.md:40-42 matches. HEAD has since moved again (now `f34a23a`) — anticipated by exactly this design; I re-verified the load-bearing citations this session (CMakeLists.txt:138-150, tests/operationrunner.cpp:96-108, OperationRunner.cpp:36-65, FileOps.cpp:395-396) and they still hold. |

## Regression Sweep (revision introduced no new blocking defect)

- Requirement numbering contiguous REQ-OPS-001..008, no gaps/duplicates (spec.md:84-91).
- Every REQ has ≥ 1 AC: REQ-001→AC-001/007/008; REQ-002→AC-002/006; REQ-003→AC-001; REQ-004→AC-003/007; REQ-005→AC-004; REQ-006→AC-004; REQ-007→AC-005; REQ-008→AC-004a. Every AC names existing REQs; no orphans.
- Test names, counts and Totals strings agree across spec.md §F, plan.md §F/§G and spec-compact.md (9 slots; `17 passed, 0 failed, 1 skipped`; `18 passed, 0 failed, 0 skipped` with trash; "out of 17").
- Frontmatter: 12 canonical fields, no snake_case aliases (see MP-3).
- Out of Scope: three valid `### Out of Scope — <topic>` H3 headings with concrete `-` bullets (spec.md:136 "the operations window", :141 "speed and time left", :146 "related code"); the "These four" count at spec.md:144 matches the 3+1 bullets above it.
- REQ texts verbatim-identical between spec.md and spec-compact.md (diff-verified).
- Plan-internal consistency holds: §C's flag lifecycle ("isPaused() is false whenever no job runs", plan.md:63) matches §E's job-end clearing rows (:104-105); §G's scope check ("exactly the three files of §J") matches §J; the exclusions in spec.md §G, plan.md §M and spec-compact.md agree.

## New Findings

- N1 — plan.md:134, :160 (AC-002, AC-006) — two ACs compress the When into the Given/Then ("Given a running copy that is paused at once, then …"; "Given a held copy, then a 5 ms QTimer heartbeat …"). The scenarios are unambiguous and binary-testable — the trigger is present, only the sentence structure is compressed — so this is formality, not a testability defect. Severity: minor — Class: optional. Fix (at the run phase's discretion): "Given a running copy, when `pause()` is called at once, then …" and "Given a held copy, when the GUI thread is observed, then a 5 ms `QTimer` heartbeat keeps counting".
- N2 — progress.md:56-60 still says "five blocking defects of the 0.1.0 draft" where review-1 enumerated six blocking (D1–D6; D6 the stale baseline, classified minor/blocking). A bookkeeping slip in the record, not in the SPEC artifacts. Severity: minor — Class: optional. Fix: change "five" to "six" when writing the iteration-2 outcome into progress.md §E.1.

No blocking or major findings. Per M6, these two optional items do not affect the verdict.

## Prior Optional Defects (D7–D11)

All five were addressed:
- D7 — FIXED: spec.md:99-102 reads "The GUI thread never waits for the worker while a job runs; the one place it does is the runner's destructor, when the app closes, and that must end without hanging (REQ-OPS-004)" — the exact recommended reword.
- D8 — FIXED: per-entry tick now cited as `src/ops/FileOps.cpp:396` (verified: `add(Work{.files = 1});` :395 then `return tick(...)` :396) at spec.md:69 and plan.md:41; `Bridge::tick` range widened to `OperationRunner.cpp:36-65` (verified: :36 signature through :65 close) at plan.md:25.
- D9 — FIXED: AC-002 now asserts "the bar's value is the same 200 ms later" (plan.md:137-138), covering REQ-OPS-002's "the bar shall not move" (spec.md:85).
- D10 — FIXED: the residual idle-state concern was eliminated by design — job-end now clears *held* unconditionally ("When a job ends, *held* is cleared", plan.md:61-62; §E row :105), giving the documented invariant "isPaused() is false whenever no job runs" (:63).
- D11 — FIXED: the roadmap In-progress row no longer says "no SPEC folder yet" (roadmap.md:33: "SPEC written (0.2.0), plan review by the owner pending").

## Category Scores (0.0-1.0, rubric-anchored)

| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 1.00 | "Every requirement has a single, unambiguous interpretation" | All 8 REQs single-reading (spec.md:84-91); prior ambiguities resolved — AC sequencing now observable (plan.md:134-140), GUI-wait constraint no longer self-contradictory (spec.md:99-102); NFR "same bytes, same error, same callbacks" (spec.md:113-114) grounds REQ-OPS-003 |
| Completeness | 1.00 | All required sections present, frontmatter complete | HISTORY :19-24 (0.2.0 entry), §A/§B :26-77, §C :79-91, §D :93-107, §E :109-115, §F :117-132, §G :134-152, §H :154-159; frontmatter :2-14 complete; three Out of Scope H3s with bullets :136/:141/:146 |
| Testability | 1.00 | "Every AC is binary-testable" | Every AC carries concrete bounds and assertions: 400 ms window find, "Paused" label prefix, exact button texts, 300 ms Done-count holds, "17 passed, 0 failed, 1 skipped" / "18 / 0 / 0", 5 s destructor bound, size equality (plan.md §F :128-171); no weasel words in any AC; Totals arithmetic independently verified |
| Traceability | 1.00 | "Every REQ has ≥ 1 AC; every AC references a valid REQ" | Coverage matrix complete (see Regression Sweep); all mappings direct; identical tables across spec.md:124-132, plan.md §F, spec-compact.md:22-30 |

Aggregate: 1.00 (mean). Tier S PASS threshold 0.75 — met with no blocking defect outstanding.

## Regression Check (Iteration 2)

Defects from previous iteration: D1 through D6 — all RESOLVED (evidence in the delta table above). Optional D7–D11 — all RESOLVED. No stagnation; score progressed 0.81 → 1.00 (no STOP-triggering regression).

## Recommendation

PASS — proceed to Implementation Kickoff Approval (plan→run human gate) and `/moai run SPEC-OPS-001`. No further plan-audit iteration needed. Two optional notes for the orchestrator, in priority order:

1. When writing the iteration-2 outcome into progress.md §E.1, correct "five blocking defects" to "six" and record this verdict (N2).
2. N1's AC wording formality may be taken up or left as-is; the plan as written is executable.
