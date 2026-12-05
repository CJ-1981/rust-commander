# SPEC Review Report: SPEC-WORK-001

Iteration: 2/3
Verdict: PASS
Overall Score: 1.0 (Tier S PASS threshold: 0.75 — met; the iteration-1 verdict was carried by the MP-7 clarification gate, now resolved)

Delta re-audit per the Retry Loop Contract: scope is the enumerated defect list of `SPEC-WORK-001-review-1.md` (D1–D6) plus the new text added since iteration 1 (`plan.md` H-10), not a from-scratch re-audit. Findings iteration 1 closed with code-verified evidence were not re-opened; the code-side citations the delta touches were re-verified at the current HEAD `ba16293` (branch `main` — the tree moved since iteration 1's `d683d00` by other SPEC work, and every line the delta checks cite was confirmed still saying what the plan says: `PaneWidget.cpp` `:343`, `:679-680`, `:808`, `:897-908`, `:1454`).

Verification method: full-dir `grep -rn "NEEDS CLARIFICATION" .moai/specs/SPEC-WORK-001/`; the changed clauses read in `spec.md`, `plan.md`, `spec-compact.md`, `progress.md`; `PaneWidget.cpp` opened at each cited range; `wc -l README.md`; frontmatter checked field-by-field against `spec-frontmatter-schema.md`; and the two baselines measured empirically in the main checkout: `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` → `Totals: 38 passed, 0 failed`, `test_panewidget` → `Totals: 41 passed, 0 failed` — exactly H-10's "38 and 41 before".

## Must-Pass Results

- [PASS] MP-1 REQ number consistency: `REQ-WORK-001..005` (spec.md:118, 163, 188, 226, 242) — sequential, no gaps, no duplicates; unchanged by the delta edits.
- [PASS] MP-2 GEARS format compliance (judged against the REQ layer in spec.md §C only; inline ACs are the verification layer per M3 § Scope): the reworded REQ-WORK-003 final bullet (spec.md:201-205) opens "**The pane shall** load the new folder once" — a canonical ubiquitous pattern; all other REQ entries are unchanged from iteration 1's PASS. No informal "should/may" in normative text.
- [PASS] MP-3 YAML frontmatter validity: all 12 canonical fields present in canonical relative order (spec.md:2-12, `tags` at :14) — `id`, `title`, `version` "0.1.0" quoted, `status: draft`, `created`/`updated` ISO, `author`, `priority: P2`, `phase: "v0.3.1 target"` (a release target, not a lifecycle word), `module`, `lifecycle: spec-anchored`, `tags` comma-separated. `tier: S` added at spec.md:13 as the schema's optional field (`spec-frontmatter-schema.md:152`, enum S|M|L), inserted between `lifecycle` and `tags` without disturbing the canonical 12. No rejected alias (`created_at`/`updated_at`/`labels`/`spec_id` absent).
- [N/A] MP-4 Section 22 language neutrality: single-language SPEC (C++/Qt file manager). N/A auto-pass.
- [PASS] MP-5 D7 cross-SPEC reconciliation: spec.md references `SPEC-THUMB-001` and `SPEC-PATH-001`; both exist at `.moai/specs/` with `status: draft`. No BLOCKING finding.
- [PASS] MP-6 D8 cross-platform discipline: `grep -rn syscall .moai/specs/SPEC-WORK-001/` → no matches. Auto-pass per D8-4.
- [PASS] MP-7 clarification gate: the actionable marker form `[NEEDS CLARIFICATION: <topic>]` no longer occurs anywhere in the SPEC directory. The full-dir grep returns only two historical references, neither an open marker: `progress.md:59` ("markers: **none.** The one that was open — which tab is current after applying a workspace — was settled by the owner on 2026-12-05: the first stored tab") is the explicit resolution record, and `plan.md:410` is a backticked pointer to the former marker in H-6, carried as defect N-1 below. The decision itself is recorded at plan.md:187-192 ("Decided by the owner on 2026-12-05, before the run: the first stored tab"), spec.md:63-65 (§A blockquote: "One was answered explicitly: after a workspace is opened, each pane shows its first stored tab"), and progress.md:62-66. No unresolved marker exists; the gate's substance is met.

## Category Scores (0.0-1.0, rubric-anchored)

| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 1.0 | every requirement has a single, unambiguous interpretation | The two iteration-1 deductions are gone: the current-tab outcome is pinned to the first stored tab in one voice everywhere — REQ-WORK-003:194-195, AC-005 (spec.md:215 "each pane shows its first stored tab"), AC-006 (spec.md:221 "shows the first"), plan.md §D:176-177 and :187-192 — and the emission clause (spec.md:201-205) states the honest contract with the code anatomy named (`PaneWidget.cpp:808`, `:1454`) and the count delegated to AC-006's QSignalSpy. No pronoun ambiguity, no prospective pinning left. |
| Completeness | 1.0 | all required sections present; frontmatter complete | All sections verified present in the current file: HISTORY (:19), §A (:25), §B (:66), §C (:111), §D (:284), §E (:305), §F (:317, five `### Out of Scope — <topic>` H3s with `-` bullets), §G (:353). Frontmatter now carries all 12 canonical fields plus the schema-sanctioned `tier: S` (:13) — the iteration-1 gap is closed. |
| Testability | 1.0 | every AC binary-testable | All nine ACs retain named test functions and concrete assertions (spec.md:137-268); AC-005/AC-006 now assert exactly what the requirement promises (first tab, pinned emission count); no weasel words. Nothing in the delta weakened an assertion. |
| Traceability | 1.0 | complete both directions | REQ→AC and AC→REQ mapping unchanged and complete (summary table spec.md:272-282 matches the AC bodies; spec-compact.md:17-25 lists all nine consistently). |

## Defects Found (structured defect-list)

N-1. STALE-REF — plan.md:409-410 — H-6 still reads "this SPEC pins the first (§D, the `[NEEDS CLARIFICATION]`)": a backticked pointer to the marker that §D no longer contains. The decision it gestures at is resolved and recorded (§D:187-192), so this is not an open marker and does not fail MP-7's substance — but it is internally inconsistent with §D's resolved state, sends a reader looking for a marker that is gone, and makes the literal MP-7 verification verb (`grep -rn '\[NEEDS CLARIFICATION' plan.md research.md`) return a match in plan.md, which any future mechanical re-check would flag. (`progress.md:59`'s mention is fine as-is: it is the explicit "markers: none … settled" record.) — Severity: minor — Class: blocking — Required fix: reword the parenthetical to point at the decision, e.g. "(§D, the owner's decision of 2026-12-05)". One line; does not change this verdict.

No other new defects in the changed text.

## Regression Check (Iteration 2)

Defects from iteration 1 (`SPEC-WORK-001-review-1.md`):

- D1 (critical, blocking — unresolved `[NEEDS CLARIFICATION]` marker at plan.md:181): **RESOLVED.** The marker text is gone from the entire SPEC directory; the decision — the first stored tab — is recorded at plan.md:176-177 and :187-192, spec.md:63-65 (§A blockquote) and :360-362 (§G), and progress.md:59-66. spec.md §A/§G and plan.md §B (:74-80, "confirmed by the owner on 2026-12-05, before the run") and §C (:139, "Confirmed by the owner …") no longer present the decisions as awaiting confirmation. AC-005 (:215) and AC-006 (:221) both pin the first tab, consistent with the decision and with each other.
- D2 (major, blocking — REQ-WORK-003 emission count contradicted the code): **RESOLVED.** spec.md:201-205 now demands "one `loadTab()` per pane per apply, not one per tab" and "no more" emissions than "one navigation says so today: the explicit `stateChanged()` of the apply plus the ones `updateStatus()` emits on its own (`PaneWidget.cpp:808`, `:1454`), and AC-006 pins that count." Verified against the code at HEAD `ba16293`: `loadTab` calls `updateStatus()` at `:808`; `updateStatus` ends with `emit stateChanged()` at `:1454`; `addTab`'s own `loadTab(); emit stateChanged();` sits at `:679-680`. The same contract is stated consistently in plan.md §D (:181-185), §G item 2 (:266-269), §M (:463-468, "one explicit `stateChanged()`" — always qualified by "explicit", never a bare one-per-apply claim), H-1 (:380-384), and spec-compact.md (REQ-WORK-003 at :9, AC-006 at :22, the PaneWidget file line at :30 "one loadTab"). No remaining "one `stateChanged()` per apply" claim exists anywhere in the artifact set.
- D3 (minor, blocking — `tier: S` missing from frontmatter): **RESOLVED.** `tier: S` at spec.md:13, matching the schema's optional field (enum S|M|L, `spec-frontmatter-schema.md:152`); the 12 canonical fields keep their canonical relative order; no legacy alias; `phase:` carries no lifecycle word.
- D4 (minor, optional — `setTabStates` plan omitted `m_selectNext`): **RESOLVED.** plan.md §D:178-181 now clears `m_selectNext` beside `m_lastCursorRow = -1` / `m_reloading = false`, with the cited evidence verified in code: `m_selectNext.clear()` at `PaneWidget.cpp:343` inside the `currentChanged` lambda (skipped by a `QSignalBlocker`-blocked rebuild), and the stale-row consumption block with `scrollTo` at `:897-908` in `restoreSelection`.
- D5 (minor, optional — research.md README line count 279 vs actual): **RESOLVED.** research.md:610 now reads "`README.md` 278 lines"; `wc -l README.md` → 278.
- D6 was a positive verification (QSettings round-trip probe), not a defect — nothing to regress; the §C storage shape it supported is unchanged.

New-text check (H-10, plan.md:423-430): the owner's decision that this SPEC's run branches from `main`, not from PATH-001's branch, with main's baselines "38 and 41 before, 45 and 43 after". Verified: the baselines were measured in the main checkout at this audit — `test_mainwindow` `38 passed, 0 failed`, `test_panewidget` `41 passed, 0 failed` — and `src/panels/PaneWidget.h` has no `copyPaths` (PATH-001's code is not on `main`), so the main-baseline premise holds. The arithmetic follows (+7 → 45, +2 → 43). No contradiction with §G: §G:312-319 states the same main figures and keeps the 49/46 figures as an explicit conditional ("if SPEC-PATH-001's branch lands first … Either way the run measures its own before-counts first"); H-10 resolves which conditional case applies, and §0:38-42 and spec-compact.md:36 stay consistent with both.

## Recommendation

Verdict PASS. Every iteration-1 defect is resolved with verified evidence; all seven must-pass criteria pass (MP-4 N/A single-language); the aggregate 1.0 clears the Tier S threshold of 0.75. The clarification gate's substance is met: the owner's answer (first stored tab) is recorded in §A, §G, plan §B/§C/§D and progress.md, and AC-005/AC-006 pin it.

One residual cleanup before the Implementation Kickoff Approval, routed to the orchestrator (does not require a third audit round):

1. N-1: reword plan.md:409-410's parenthetical "(§D, the `[NEEDS CLARIFICATION]`)" to "(§D, the owner's decision of 2026-12-05)" so the MP-7 grep verb returns clean for any future mechanical check.

The run should proceed per plan §0/H-9/H-10: re-read §F's line numbers at the start of the run (the tree has moved since `f34a23a` — the delta-checked lines verified unchanged, but the run re-reads all), confirm the one-writer precondition, and measure its own before-counts first (38/41 as of this audit).
