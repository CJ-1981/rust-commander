# SPEC Review Report: SPEC-TEST-001
Iteration: 2/3
Verdict: FAIL
Overall Score: 0.94

Reasoning context ignored per M1 Context Isolation. Scope: the iteration-1 defect list (D1-D9) plus a regression sweep over the revised passages (AC-012, the scoped `git diff`, the REQ-to-AC table, REQ-TEST-005, the timing statements). The orchestrator's statement that `build/bin/test_panewidget` was rebuilt and now prints `Totals: 2 passed … 2ms` is not evidence this audit could check (no build or run); it is used only to judge the wording of research.md §3.

## Must-Pass Results
- [PASS] MP-1 REQ number consistency: REQ-TEST-001..010 in order, no gap, no duplicate (spec.md:L67-L76).
- [PASS] MP-2 EARS/GEARS format compliance (requirement layer only: the REQ-TEST entries in spec.md §C; AC entries were not modality-checked): REQ-TEST-001 ubiquitous (L67); 002, 003, 004, 005, 007 event-driven (L68-L71, L73); 006 ubiquitous (L72); 008 ubiquitous (L74); 009 negative (L75); 010 ubiquitous (L76). 10/10.
- [PASS] MP-3 YAML frontmatter validity: spec.md:L2-L14 unchanged from iteration 1; 12 canonical fields, correct types, `phase: "v0.3.1 target"` is a release target, no rejected alias.
- [N/A] MP-4 Section 22 language neutrality: N/A — single-language (C++/Qt) project SPEC.
- [PASS] MP-5 D7 cross-SPEC reconciliation: only self-references to `SPEC-TEST-001`; no other SPEC directory exists.
- [PASS] MP-6 D8 cross-platform discipline: `syscall` count is 0 in all six artifacts.
- [PASS] MP-7 clarification gate: no `[NEEDS CLARIFICATION` marker in `plan.md` or `research.md`.

## Category Scores (0.0-1.0, rubric-anchored)
| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 1.00 | 1.0 | Each requirement has one reading: REQ-TEST-001..004, 006..010 (spec.md:L67-L76); REQ-TEST-005 (L71) now names the passing path and defers the failing path to plan.md §G (plan.md:L156-L166), which agrees with it. |
| Completeness | 1.00 | 1.0 | HISTORY (spec.md:L19-L24), problem statement (L45-L48), overview and goals (L26-L55), requirements (L63-L76, L93-L96), acceptance summary (L98-L121), Out of Scope with three H3 headings and bullets (L123-L138); frontmatter complete. The §F table (L102-L118) now lists AC-001..AC-012 and the three edge cases with the same REQ mapping as acceptance.md:L11-L24 and L50-L59. |
| Testability | 0.75 | 0.75 | AC-001..AC-009, AC-011, AC-012 each carry a command with an exit status or a concrete observation (acceptance.md:L13-L24). Two criteria are not cleanly binary: AC-006 (L18) depends on whether the milestones were committed when it runs (D4, partially unresolved); AC-010 (L22) is a read-and-judge on comment wording (D5). |
| Traceability | 1.00 | 1.0 | Every REQ has at least one AC and every AC names an existing REQ (acceptance.md:L50-L59); REQ-TEST-008 is covered by AC-012 (L24); spec.md:L102-L118 and spec-compact.md agree with acceptance.md. |

Aggregate: (1.00 + 1.00 + 0.75 + 1.00) / 4 = 0.94, above the Tier M threshold 0.80. The verdict is FAIL because one iteration-1 defect is unresolved (Retry Loop Contract: an unresolved prior-iteration defect is FAIL regardless of score).

## Defects Found (structured defect-list)
D1. AC-006-COMMIT-STATE — acceptance.md:L18 (also plan.md:L38, L122, L136; spec-compact.md AC-006; spec.md:L72) — The pre-existing-modification half of iteration-1 D4 is fixed: the command is now `git diff --name-only -- tests src CMakeLists.txt .github installer scripts resources`, `.gitignore` and `README.md` are excluded, and the scope set covers every tracked code path (`git ls-tree -r HEAD`: all tracked code is under `tests/`, `src/`, `.github/workflows/ci.yml`, `installer/`, `scripts/`, `resources/`, `CMakeLists.txt`). The commit-state half is not: the command compares working tree to index/HEAD only. Under Route A, manager-develop may commit per milestone (`.claude/rules/moai/development/manager-develop-prompt-template.md` §B9: "Both per-M separate commits + final push … are allowed"); once M1-M3 are committed, the command prints nothing and AC-006 (severity Critical, acceptance.md:L44) fails on a correct implementation. plan.md has no commit step and no baseline SHA, so the outcome depends on the implementer's commit timing. — Severity: major — Class: blocking — Required fix: add to plan.md §C Pre-flight: record `BASE=$(git rev-parse HEAD)` (expected `9d54c0f` on a clean tree). Change AC-006, plan.md §D, M4 step 7, §F Scope row and spec-compact.md to: `git diff --name-only $BASE -- tests src CMakeLists.txt .github installer scripts resources` prints exactly `tests/panewidget.cpp` (this form covers committed, staged and unstaged changes against the baseline). State in M4 that the check runs against `$BASE`, before or after the milestone commits.
D5. AC-010-JUDGEMENT — acceptance.md:L22 — Unchanged from iteration 1: "it says the pane sets the cursor alone … and marks nothing" is a judgement on prose; only "no longer says the pane marks the first row" is checkable. — Severity: minor — Class: optional — Required fix: none required; if wanted, state it as two observations: `grep -c 'marks the first row of a folder on entering' tests/panewidget.cpp` prints `0`, and the rewritten comment contains the fixed phrases the author chooses (e.g. "cursor" and "marks nothing").
D7. RQ-4-IMPLEMENTATION-DETAIL — spec.md:L67, L70, L75, L76 — Unchanged: requirements name the class, test functions and the lookup mechanism. Acceptable because the SPEC's subject is one named test file. — Severity: minor — Class: optional — Required fix: none.
D9. UNVERIFIED-CLAIMS — research.md:L50-L53, L63-L64, L153; acceptance.md:L36-L40 — UNVERIFIED: the 2-pass baseline run, the GREEN run duration and the Windows 26/1 expectation were not checked by this audit (no build or run). The code premises were re-checked in iteration 1 and the source files are unchanged. — Severity: minor — Class: optional — Required fix: none at plan time; M1 and M4 record these figures.
D10. RESEARCH-WORDING — research.md:L48, L58-L62, L155; plan.md:L28 — research.md §3 opens "Three distinct runs" and lists four. Item 3 says the binary in `build/` "was built from the experimental source", and the §7 risk row still says in the present tense "`build/` holds a stale experimental binary"; plan.md §B says it "may be a stale experimental binary". If the orchestrator's rebuild happened (the binary's modification time is later than that of `tests/panewidget.cpp`, which is consistent but not proof of what it prints), the §7 row and plan.md §B describe a state that no longer exists. The instruction "rebuild first, do not use the binary as the baseline" (research.md:L62, plan.md M1 step 2) stays correct either way, so this does not affect the plan. — Severity: minor — Class: optional — Required fix: change "Three" to "Four" or move the GREEN expectation out of the list; reword item 3 and the §7 row to "was stale during planning; rebuilt from the committed source on 2026-11-29 (reported `Totals: 2 passed … 2ms`, not re-verified here)"; keep M1 step 2 as is.
D11. LINE-REF-204 — acceptance.md:L31-L35; plan.md:L80-L83, L88 — AC-003a and plan.md M3 cite "the same 8000 ms bound as the existing waits at `tests/panewidget.cpp:199, :204, :206`", while M3's last bullet says the `there` / `rowCount` wait (line 204) is removed "if the new lookup covers it". After that removal the reference to `:204` points at a deleted line. — Severity: minor — Class: optional — Required fix: cite `:199` and `:206` only, or write "the existing waits".
D12. PROGRESS-LABELS — progress.md:L26-L32 — The audit-ready signal refers to "Defects D1-D4 and T1-T9"; the iteration-1 report uses D1-D9 (no T-ids), and lists D1-D4 as blocking, D5-D9 as optional. It also does not say that iteration 2 is pending while D4 is still open. — Severity: minor — Class: optional — Required fix: change to "D1-D9 (D1-D4 blocking)", and update the line after this report.

## Regression Check (Iteration 2+)
Defects from previous iteration (`.moai/reports/plan-audit/SPEC-TEST-001-review-1.md`):
- D1 REQ-TEST-008 uncovered: RESOLVED — AC-012 (acceptance.md:L24) maps to REQ-TEST-008; §D.3 line "REQ-TEST-008: AC-012" (L57); spec.md:L115. Command check: the sed expression on a `Totals: … 0 blacklisted, 27259ms` line prints `27259`; `[ -n "$ms" ] && [ "$ms" -lt 60000 ]` fails closed on an empty capture. AC count 12, within the Tier M ceiling of 16.
- D2 spec.md §F summary drift: RESOLVED — spec.md:L102-L118 lists AC-001..AC-012, AC-001a, AC-003a, AC-004a; each mapping equals acceptance.md §D (AC-009 → REQ-TEST-009, AC-010 → REQ-TEST-010, AC-011 → REQ-TEST-009 + 010, AC-012 → REQ-TEST-008).
- D3 REQ-TEST-005 vs plan: RESOLVED — REQ-TEST-005 (spec.md:L71) is narrowed to the passing path and is a valid event-driven GEARS sentence; plan.md:L156-L166, acceptance.md:L17 and L53-L54, L68-L70, and spec-compact.md all state the same scope.
- D4 AC-006 unpassable: UNRESOLVED (partially) — the pre-existing `.gitignore` / `README.md` modifications are handled (plan.md:L32, L38, L50-L53; acceptance.md:L71-L72, L83-L86); the command still breaks after a milestone commit (D1 above).
- D5 AC-010 judgement: UNRESOLVED (optional) — acceptance.md:L22 unchanged.
- D6 REQ-008 ordering: RESOLVED — REQ-TEST-008 is in §C at spec.md:L74; §E (L93-L96) explains.
- D7 implementation detail in REQs: UNRESOLVED (optional) — left as is, acceptable.
- D8 plan editorial: RESOLVED in part — M4 steps are numbered 1-9 (plan.md:L113-L124); research.md §3 is rewritten. The §F "Tree flag" row remains "not asserted directly" (plan.md:L138), which is now consistent with the narrowed REQ-TEST-005. Optional remainder: the row's parenthetical "its last assertion switches the tree off" — the last assertion checks visibility after the toggle at `tests/panewidget.cpp:207-208`; wording only.
- D9 unverified claims: UNRESOLVED (optional) — by nature, until the run phase.

## Checks on the Revised Passages (no defect)
- AC-008: `grep -c` with zero matches prints `0` and exits 1; wrapped as `[ "$(grep -c …)" = 0 ]` the result is exit 0. Checked on the current file (1 match, exit 0) and on a string that does not occur (0, exit 1).
- AC-009: `grep -E '^PASS +: TestPaneWidget::marksDoNotSurviveLeavingTheFolder\(\)'` matches a Qt Test `PASS   : …` line; `! grep -q` is exit-status-safe; the log is required to exist and be non-empty.
- AC-005: the PASS-line evidence is the same pattern as AC-009; the tree test's last statement is `QVERIFY(!tree->isVisible())` after `toggleFolderTree()` (`tests/panewidget.cpp:207-208`), so the PASS line does imply the toggle ran.
- AC-007 and M4 step 4 / §F Suite row: `cmake --build build` before the full suite; 16 programs in `APP_TESTS` (`CMakeLists.txt:139-140`).
- Timing statements: spec.md:L90, acceptance.md:L61-L63, plan.md:L150-L153 and spec-compact.md now attribute ~27 s to the RED run and assert only the 60 s bound. Internally consistent with research.md §3.
- Line references: `tests/mainwindow.cpp:113-155` (class L113, `private:` L153, close L155), `tests/panewidget.cpp:679-683` with the `QSKIP` at `:682`, `:146-175`, `:203-205`, `:217-218`, `:239-241`, `src/panels/PaneWidget.cpp:43, 122-124, 232-240, 783-845, 823, 830-832, 842, 1030, 1036` all hold; HEAD is still `9d54c0f`; no change under `tests/`, `src/`, `CMakeLists.txt`, `.github/`.

## Recommendation
1. Fix D1: record a baseline SHA in plan.md §C and compare against it in AC-006, plan.md §D / M4 step 7 / §F and spec-compact.md (`git diff --name-only $BASE -- <scope>`). This is the only blocking defect; it is a wording change in four places.
2. Optional, at the orchestrator's discretion: D5, D7, D9, D10, D11, D12.

After D1 the aggregate is above the Tier M threshold and all must-pass criteria pass; iteration 3 is scoped to D1 and the regression list above.
