# SPEC Review Report: SPEC-SESS-001

Iteration: 2/3
Verdict: PASS
Overall Score: 1.0

Reasoning context ignored per M1 Context Isolation; this iteration is the delta-scoped re-check mandated by the Retry Loop Contract: iteration 1's four findings (D1 blocking, D2 blocking, D3 minor, D4 minor) verified against the documents as they now stand at `127ae9a` (branch `WT-work-spaces`), plus a consistency sweep over the renumbering the D1 fix introduced.

## Scope and verification method

Tier S inputs: `spec.md`, `plan.md`, plus `spec-compact.md`, `progress.md`, `tasks.md`. Code claims re-verified in this worktree. The build is current (`cmake --build build` → "ninja: no work to do").

**Baselines re-measured on 2026-12-05:**

- `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` → `Totals: 45 passed, 0 failed` (43 test functions via `-functions`)
- `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` → `Totals: 44 passed, 0 failed` (42 test functions)
- `ctest -N --test-dir build` → `Total Tests: 17`

These match `plan.md` §G (`:260-267`), `spec-compact.md:32`, `progress.md:45-51` and `tasks.md` T-003 exactly. The plan adds +2 and +1 test functions (§G: tests 2 and 3 new in `test_mainwindow`, test 4 new in `test_panewidget`, test 1 modified only), so the expected 47 / 45 with the suite still 17/17 follows arithmetically.

**D1 outcome-tracing.** The §G.2 test's three stages were traced against the restore code plan §E describes (`plan.md:163-169`: names read once before the loop; inside, running index; `setTabTitle(i, names.at(i))` only while `i` is under the names' size, after `addTab(path)`): missing key → empty names list → no `setTabTitle` → folder-derived texts "a"/"b"/"b", all `tabStates()` titles empty (AC-002's exact expectation); names `{"X","Y","Z"}` over paths `{a,b}` → `setTabTitle(0,"X")`, `setTabTitle(1,"Y")`, no third call → "Z" dropped (AC-003 too-long); names `{"X"}` → second tab skipped → `tabTitle` re-derives "b" (AC-003 too-short). Stage transitions are sound: a `MainWindow` writes the store only in `closeEvent` (§B, `spec.md:69-73`), so the fresh `MainWindow` instances between stages do not rewrite the paths the stages layer names onto.

**D2 outcome-tracing.** `tests/mainwindow.cpp:620-654` read directly: fixture writes `setTabPaths(0, {a})` / `(1, {b})` (`:112-113`), the test adds `f.left()->addTab(f.b)` (`:624`), asserts `{f.a, f.b}` / `{f.b}` (`:630-631`), and the restart probe asserts `next.leftPane()->directory() == f.b` (`:652`). The `nameTab` helper takes an index (`:156-163`), so `nameTab(f.left(), f.dialogs, 1, "Sub")` per §G.1 names the second tab. AC-001/AC-004/AC-005 now state exactly these folders.

**Renumbering sweep.** `grep -n "AC-0"` over the SPEC folder: every AC-001..AC-007 reference in `spec.md` (acceptance table `:217-225`), `spec-compact.md:15-21`, `plan.md` §B (`:61-63, :72-73`), §G (`:214, :225, :238, :252`), H-2 (`:336`), §M (`:415`) and `tasks.md` (T-001/T-002) agrees on ids, test functions and stage labels. Two stale spots survive in `plan.md` — see D5/D6 below. `grep -rn "a/sub"` shows no AC residue (only `progress.md:101`, which quotes the iteration-1 finding, and `plan.md:46`, §B's INI-format example, unrelated to the AC fixture).

**D3 re-verified by re-running the grep** over `Settings.cpp`, `MainWindow.cpp`, `PaneWidget.cpp` (+ the three headers): the tag set is exactly `Settings.cpp:164, :189`; `MainWindow.cpp:216, :221`; `PaneWidget.cpp:86, :106, :200, :738, :1198-1200, :1328-1329` — now identical to plan §M's list (`:385-397`). §M's claim is exhaustive as worded.

## Must-Pass Results

- [PASS] MP-1 REQ number consistency: REQ-SESS-001 (`spec.md:123`), REQ-SESS-002 (`:144`), REQ-SESS-003 (`:194`) — sequential, no gaps, no duplicates, consistent prefix.
- [PASS] MP-2 EARS/GEARS format compliance (judged against the requirement layer, `spec.md` §C only): REQ-SESS-001 Event-driven ("When the window closes… the window shall", `:125`) + negative ("Nothing else shall join", `:130`) + State-driven (`:132`); REQ-SESS-002 Event-driven (`:146`), State-driven (`:148`), Ubiquitous ("The restart shall land…", `:150`), Where-gate (`:154-158`); REQ-SESS-003 Ubiquitous (`:196`) + Where-gate (`:202`). No informal REQ entry; the Given-When-Then AC-XXX entries are the verification layer and are not graded here (M3 § Scope).
- [PASS] MP-3 YAML frontmatter validity (`spec.md:2-14`): all 12 canonical fields present in canonical order (`id, title, version, status, created, updated, author, priority, phase, module, lifecycle, tags`) with correct types; `tier: S` is the sanctioned optional field placed between `lifecycle` and `tags` without disturbing the canonical order; `phase: "v0.3.1 target"` carries no lifecycle word; no `created_at`/`updated_at`/`labels`/`spec_id` aliases.
- [N/A] MP-4 Section 22 language neutrality: single-language SPEC (Qt C++ file manager); no multi-language tooling covered.
- [PASS] MP-5 D7 cross-SPEC reconciliation: referenced SPECs re-checked — `SPEC-WORK-001` `status: planned`, `SPEC-CLIP-001` `status: draft`; neither retired/superseded/archived, no BLOCKING finding. `TABS-001`/`PANELS-001`/`SETTINGS-001` remain forward exclusion references, not D7 subjects.
- [PASS] MP-6 D8 cross-platform discipline: `grep -rn "syscall" .moai/specs/SPEC-SESS-001/` → no match; D8 auto-PASS.
- [PASS] MP-7 clarification gate: `grep -rn '\[NEEDS CLARIFICATION'` over the SPEC folder → the only hit is `progress.md:64`, a negated mention ("markers: none"); `plan.md` clean, `research.md` absent (Tier S).

## Category Scores (0.0-1.0, rubric-anchored)

| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 1.00 | Every requirement has a single, unambiguous interpretation; measurable acceptance criteria | Iteration 1's contradictions are gone: AC-002 (`spec.md:160-167`) is the self-consistent missing-key case; AC-003 (`:169-175`) pins the zip rule both directions, agreeing with REQ-SESS-002 (`:154-158`), plan §B (`:69-73`), H-2 (`:331-337`) and `spec-compact.md:16-17`; AC-001/AC-004/AC-005 (`:135-142, :177-185`) match the test's real fixture (`tests/mainwindow.cpp:624, :630-631, :652`). The two residual slips (D5/D6) are plan bookkeeping, not requirement or AC ambiguity |
| Completeness | 1.00 | All required sections present; frontmatter complete | HISTORY incl. the audit-1 row (`spec.md:19-24`); §A-§F all present; four `### Out of Scope — <topic>` H3s with bullets (`:252-278`); frontmatter MP-3 above |
| Testability | 1.00 | Every AC binary-testable with a named test function | Seven ACs, each naming its test (`spec.md:135, :160, :169, :177, :182, :187, :208`); AC-002/AC-003's stage expectations traced to exact outcomes of the plan §E restore loop (see Scope); AC-005's "as the test asserts today" is now factually true (`:652` asserts `f.b`); baselines re-measured and the 47/45/17 expectation follows |
| Traceability | 1.00 | Every REQ covered; every AC traces to an existing REQ | Acceptance summary `spec.md:217-225`: AC-001→REQ-001; AC-002…006→REQ-002; AC-007→REQ-003; no orphans, no uncovered REQs; `tasks.md` T-001 (AC-006) + T-002 (AC-001..005, AC-007) jointly cover all seven |

## Defects Found (structured defect-list)

D5. sess-plan-context-stale-ac-count — `plan.md:30-31` — §A Context still says "six acceptance criteria over the two existing test programs"; the D1 fix split AC-002 and renumbered to seven (AC-001..AC-007), and the acceptance table (`spec.md:217-225`), `spec-compact.md:15-21` and `tasks.md` all say seven. Severity: minor — Class: optional — Required fix: "six" → "seven". (Root cause shared with D6: the renumbering was propagated to §G/§B/H-2/§M but not to §A's prose.)

D6. sess-plan-m2-header-stale-ac-list — `plan.md:293` — the M2 milestone header reads "(AC-001, 002, 003, 004, 006)": under the new numbering AC-006 is M1's pane criterion (M1's own header, `plan.md:284`), and M2's actual set is AC-001..005 plus AC-007; as written it double-claims AC-006 and omits AC-005 and AC-007. No routing effect: M2's body step 1 (`:294-298`) names all three mainwindow tests explicitly and `tasks.md` T-002 carries the correct list. Severity: minor — Class: optional — Required fix: header → "(AC-001, 002, 003, 004, 005, 007)".

## Regression Check (Iteration 2+ only)

Defects from previous iteration:

- D1 (blocking) AC-002 self-contradiction / drop-all rule — [RESOLVED]: `spec.md:160-167` is now the missing-key case only ("…written and no names key anywhere" — no contradiction); the mismatch moved to AC-003 (`:169-175`) stating the zip rule ("texts are 'X' and 'Y' with exactly those titles stored and the third name is dropped"; too-short leaves the second "unnamed … 'b'"), matching REQ-SESS-002 (`:154-158`), plan §B (`:70-73`: "AC-003 pins both directions; AC-002 pins the missing-key read"), H-2 (`:335-336`) and `spec-compact.md:16-17`. The one planned test function (`anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex`, plan §G.2 `:224-237`) stages all three cases and would produce exactly these outcomes against the §E restore loop (traced in Scope). Counts unchanged (+2 functions → 47).
- D2 (blocking) AC-001/AC-004 fixture mismatch — [RESOLVED]: AC-001 (`spec.md:135-142`) now states the second tab on `<tmp>/b`, store `{<tmp>/a, <tmp>/b}`, right pane `{<tmp>/b}` — exactly `tests/mainwindow.cpp:624, :630-631`; the restart criterion is now AC-005 (`:182-185`) asserting the left pane's directory `<tmp>/b` "as the test asserts today", which `:652` (`QCOMPARE(next.leftPane()->directory(), f.b)`) really does; `spec-compact.md:15` reads `{a, b}` with "(as today)" kept only on the directory clause (`:19`) where it is true.
- D3 (minor) §M tag list incomplete — [RESOLVED]: `plan.md:393-395` now lists `PaneWidget.cpp:1328-1329` (`@MX:WARN`/`@MX:REASON` on the paste rules); the tags re-verified in place at those lines, and §M's list is now exactly the grep result (see Scope), so its "checked by grep" claim holds.
- D4 (minor) function name in REQ-SESS-002 — [RESOLVED]: the third bullet (`spec.md:150-153`) now reads "the last tab added is the one shown" with no `addTab` parenthetical; the mechanism lives in §B (`:82-84`) and plan §D. `spec-compact.md:8` retains "(addTab's own doing …)" — the compact is a summary layer, not the requirement layer MP-2 binds, and its gloss matches plan §D; not a recurrence.

No new blocking defect in the changed text. The two new findings (D5, D6) are minor and optional.

## Recommendation

PASS — all seven must-pass criteria pass, score 1.0 clears the Tier S threshold (0.75), and all four iteration-1 defects are resolved with evidence. The plan-phase artifacts are internally consistent on everything that routes work: the seven criteria, their test functions, the +2/+1 counts, the 47/45/17 expectations (baselines re-measured today: 45 passed / 43 functions and 44 passed / 42 functions, suite 17) and the zip-rule semantics agree across `spec.md`, `plan.md` §B/§D/§E/§G/§H(M1)/§J/§M, `spec-compact.md` and `tasks.md`.

For the orchestrator (discretionary, both one-line edits): apply D5 (`plan.md:31` "six" → "seven") and D6 (`plan.md:293` M2 header → "(AC-001, 002, 003, 004, 005, 007)") — naturally folded into the run's §0 line re-read; neither affects any criterion, test or count that §G/§I/tasks.md pin. Proceed to Implementation Kickoff Approval (`/moai run SPEC-SESS-001`, plan→run human gate).
