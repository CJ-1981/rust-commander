# SPEC Review Report: SPEC-SESS-001

Iteration: 1/3
Verdict: FAIL
Overall Score: 0.875

Reasoning context ignored per M1 Context Isolation: owner decisions were taken from the artifacts' own records (`spec.md` §A blockquote, §E), not from the briefing.

## Scope and verification method

Tier S input contract: `spec.md` + `plan.md` (AC inline), plus `spec-compact.md`, `progress.md`, `tasks.md`. All code claims were checked against the worktree at `127ae9a` (branch `WT-work-spaces`, clean of `src/`/`tests/` modifications). The two load-bearing Qt behaviour claims were confirmed **empirically**, not from reading alone: a scratch Qt 6.10.3 console program was built and run **outside the repo** (`/tmp/ini-probe`, CMake against `$HOME/Qt/6.10.3/macos`). Results:

- A `QStringList` written with `setValue` lands as **one escaped line per key**: `panes\0\tabs=/Users/me/a, /Users/me/a/sub`.
- An array lands as **sub-keys under the key's name**: `panes\0\tabs\1\path=...`, `panes\0\tabs\size=2`.
- After reshaping `tabs` into an array, the old reader's `value("panes/0/tabs")` returns `isValid = false`, `toStringList()` empty — `startFolders` (`MainWindow.cpp:64-71`) would fall back to home and the folders would be lost. **plan.md §B's Decision 1 is confirmed true.**
- The sibling key does not collide; `{"", "a, b = c"}` round-trips **on disk** through a fresh `QSettings` after `sync()` (written line: `0\tabNames=, "a, b = c"`); a missing `tabNames` key reads as an empty list (the pre-SPEC file). **AC-006's criterion is achievable as written.**

Baselines **measured** on this worktree at `127ae9a` (build current — `cmake --build build` → "ninja: no work to do"):

- `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` → `Totals: 45 passed, 0 failed` (43 test functions, verified via `-functions`)
- `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` → `Totals: 44 passed, 0 failed` (42 test functions)

Both match plan.md §G's stated baselines exactly; each program's Totals is functions + 2, so the post-run expectation **47 / 45** and suite 17/17 (`ctest -N`: Total Tests: 17) follows arithmetically from +2/+1 test functions.

Restore mechanism (Decision 3, Option B) verified against the code: the constructor's loops (`MainWindow.cpp:148-153`) call `addTab`, which does `setCurrentIndex(index)` (`PaneWidget.cpp:687`) — the last tab is current by construction; `stateChanged → refreshActions` is wired in `addPane` (`:175`), invoked at `:118-119` before the loops, so restore-time emissions do reach `refreshActions` before show (H-5's substance holds; its `:153` citation is loose — the connect is `:175`). Per tab today: `addTab`'s explicit `stateChanged` (`:692`) plus `updateStatus`'s own (`:1513`, reached via `loadTab` `:868`). The proposed `setTabTitle` mirrors `renameTab`'s tail (`:796-798`: store + `setTabText(tabTitle(index))` + one `stateChanged`), so the delegation preserves trim/empty-clears behaviour and leaves the tooltip (path) untouched, as `renameTab` does. No public select-by-index API exists (public verbs: `PaneWidget.h:92-93, 112-116`), confirming Option A's stated obstacle. `setTabStates`'s only callers are the workspace apply (`MainWindow.cpp:917-918`) — nothing on the restart path calls it. Caller grep `tabPaths|setTabPaths` over `src/` and `tests/` matches plan §C's table exactly (6 `PaneWidget::tabPaths()` hits in `tests/panewidget.cpp`, a different function). All §F line numbers and file line counts verified (e.g. `Settings.h` 78, `Settings.cpp` 220, `PaneWidget.cpp` 1514, `tests/mainwindow.cpp` 1570). MX tags verified at the cited lines; none becomes false (the tagged regions — `Settings.cpp:164/189`, `MainWindow.cpp:216/221`, `PaneWidget.cpp:86/106/200/738/1198-1200` — are untouched by §F/§L).

## Must-Pass Results

- [PASS] MP-1 REQ number consistency: REQ-SESS-001 (`spec.md:122`), REQ-SESS-002 (`:142`), REQ-SESS-003 (`:184`) — sequential, no gaps, no duplicates, consistent prefix.
- [PASS] MP-2 EARS/GEARS format compliance (judged against the requirement layer, `spec.md` §C): REQ-SESS-001 Event-driven ("When the window closes, the window shall…", `:124`) + negative ("Nothing else shall join…", `:129`) + State-driven ("While a quit is vetoed… the store shall stay untouched", `:131`); REQ-SESS-002 Event-driven (`:144`), State-driven (`:146`), Ubiquitous (`:148`), Where-gate (`:151`); REQ-SESS-003 Ubiquitous (`:186`) + Where-gate (`:192`). No informal REQ entries.
- [PASS] MP-3 YAML frontmatter validity (`spec.md:2-14`): all 12 canonical fields present in canonical order with correct types (`id` matches the ID regex; `version` "0.1.0" quoted semver; `status: draft` in the 8-value enum; `created`/`updated` ISO dates; `priority: P2`; `phase: "v0.3.1 target"` — a release label, no lifecycle word; `lifecycle: spec-anchored`; `tags` comma-separated). No rejected snake_case aliases. `tier: S` is the sanctioned optional field (schema § Optional Fields), placed without disturbing the canonical order.
- [N/A] MP-4 Section 22 language neutrality: single-language SPEC (Qt C++ file manager); no multi-language tooling covered.
- [PASS] MP-5 D7 cross-SPEC reconciliation: `SPEC-WORK-001` exists, `status: planned` (not retired/superseded/archived — reconciliation not required); `SPEC-CLIP-001` exists, `status: draft`. No D7 BLOCKING finding. `TABS-001`/`PANELS-001`/`SETTINGS-001` carry no `SPEC-` prefix and are forward exclusion references, not D7 subjects.
- [PASS] MP-6 D8 cross-platform discipline: `grep -rn "syscall" .moai/specs/SPEC-SESS-001/` → no match; D8 auto-PASS.
- [PASS] MP-7 clarification gate: `grep -rn '\[NEEDS CLARIFICATION' plan.md research.md` → no match (`research.md` absent, Tier S). The only folder-wide hit is `progress.md:64`, a **negated mention** ("`[NEEDS CLARIFICATION]` markers: none"), not an unresolved marker.

## Category Scores (0.0-1.0, rubric-anchored)

| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 0.50 | Multiple criteria require interpretation; an engineer might implement differently than intended | AC-002 (`spec.md:157-165`) contradicts its own requirement's mismatch rule (`:154-155`) and plan §B/§E/H-2; AC-001/AC-004 (`:135-139`, `:174-175`) name a fixture (`<tmp>/a/sub`) the planned test does not use (plan.md `:214`, `:218`) |
| Completeness | 1.00 | All required sections present; frontmatter complete | HISTORY `:19-23`; WHY/WHAT §A `:25-64`; Background §B `:66-113`; REQUIREMENTS §C `:115-214`; Constraints §D `:216-237`; four `### Out of Scope — <topic>` H3s with specific bullets `:241-267`; References §F `:269-281` |
| Testability | 1.00 | Every AC binary-testable with a named test function | AC-001…AC-006 each name its test (`:134, 157, 167, 172, 177, 198`); all planned tests verified drivable against the real fixtures/helpers (`nameTab` `tests/mainwindow.cpp:156-163`, fixture writes `:112-113`, `init()` clears `:235-239`, `Settings::storeIn` `Settings.cpp:39-45`); AC-006's disk criterion proven achievable by the empirical probe |
| Traceability | 1.00 | Every REQ covered; every AC traces to an existing REQ | Acceptance summary `spec.md:205-214`: AC-001→REQ-001; AC-002…005→REQ-002; AC-006→REQ-003; no orphans, no uncovered REQs |

## Defects Found (structured defect-list)

D1. SPEC-SESS-001-AC-002-mismatch-contradiction — `spec.md:157-165` (and mirrors `plan.md:222-229`, `spec-compact.md:16`) — AC-002's Given is self-contradictory ("a store in the pre-SPEC shape … no names key, **plus a names list `{"X","Y","Z"}`**": a store cannot both lack the names key and carry one) and its expectation contradicts the mismatch rule its own requirement states: REQ-SESS-002 (`spec.md:154-155`), plan §B (`plan.md:70-72`), plan H-2 (`:328`) and compact (`spec-compact.md:8`) all pin the zip rule — "names past the paths' end are ignored", i.e. for paths `{a,b}` + names `{"X","Y","Z"}` the restore shows **"X" and "Y"** with titles `{"X","Y"}`, "Z" dropped — while AC-002 asserts texts "a"/"b" "(not "X" and "Y")" and "every name reads as empty", i.e. a drop-all rule stated nowhere else. plan.md's own restore loop (§E, `:165-166`: set `setTabTitle(i, names.at(i))` while `i` is under the names' size) implements zip, so **the plan's §G.2 test as specified cannot pass against the plan's own §E code**; achieving GREEN would force silently abandoning the rule pinned in four places, or a failing acceptance. plan §B `:72` and H-2 `:328` both say "AC-002 pins the too-long case" — the pin pins the wrong outcome. Severity: major — Class: blocking — Required fix: split AC-002 into two scenarios in the one planned test function (keeps +2 functions and the 47 total): (a) pre-SPEC store — `setTabPaths(0,{a,b})`, `setTabPaths(1,{b})`, **no names key** → texts "a"/"b" derived from the folders, every `tabStates().title` empty (the owner-mandated migration case, currently only pinned here); (b) too-long mismatch — same paths plus `setTabNames(0,{"X","Y","Z"})` → texts **"X"/"Y"**, titles `{"X","Y"}`, the third name dropped. Update `plan.md` §G.2 and `spec-compact.md:16` to the same two-stage expectations.

D2. SPEC-SESS-001-AC-001-fixture-mismatch — `spec.md:135-139` and `:174-175` (and `spec-compact.md:15`) — AC-001 places the left pane's second tab on `<tmp>/a/sub` (store `{<tmp>/a, <tmp>/a/sub}`) and AC-004 asserts the restart lands on `<tmp>/a/sub` "as the test asserts today"; plan §G.1 (`plan.md:214-218`) keeps the existing test's `f.left()->addTab(f.b)`, asserts `tabPaths(0)` "as today" (= `{f.a, f.b}`, `tests/mainwindow.cpp:630`) and the probe "left `directory() == f.b`" — which is what the test asserts today (`:652` asserts `f.b`, i.e. `<tmp>/b`), so AC-004's "as the test asserts today" is factually false as written. The run following plan §G.1 produces a store whose paths contradict AC-001's literal wording, and AC-004's literal directory never holds. Severity: major — Class: blocking — Required fix: rewrite `spec.md` AC-001 (`:135-139`) and AC-004 (`:174-175`) to the plan's actual fixture — second tab on `<tmp>/b`, store `{<tmp>/a, <tmp>/b}`, restart directory `<tmp>/b` — and `spec-compact.md:15` `{a, a/sub}` → `{a, b}` (and drop its "(as today)" from the paths clause, which is only true of `{a, b}`); this keeps today's `:630/:651-653` assertions untouched, the smaller diff the plan intends. (The alternative — changing plan §G.1 to `addTab(f.a + "/sub")` — would force rewriting today's `:630/:651/:652` assertions and three "as today" clauses; not recommended.)

D3. MX inventory claim narrower than its wording — `plan.md:377` — §M says "Existing tags checked by grep at `127ae9a`" but the list omits `PaneWidget.cpp:1328-1329` (`@MX:WARN`/`@MX:REASON` on the paste rules; found by re-running the grep). The conclusion "none becomes false" still holds — that region is outside §F/§L — but the list is not the exhaustive grep it claims. Severity: minor — Class: optional — Required fix: add the two tags to the §M list, or scope the sentence to "tags in the code regions §F touches".

D4. Function name inside a requirement — `spec.md:149` — REQ-SESS-002's third bullet parenthetically cites "`addTab`'s own behaviour" (an RQ-4 HOW reference in the requirement layer). The requirement stays behavioural and the reference matches plan §D's analysis, so this does not breach MP-2. Severity: minor — Class: optional — Required fix: drop the parenthetical or move it to plan.md §D (e.g. "exactly as today, the last tab added"). (The `panes/<n>/tabs` key names in REQ-SESS-001/003 are not flagged: the stored shape is itself the compatibility contract the owner fixed, i.e. WHAT here.)

## Regression Check (Iteration 2+ only)

First iteration — no prior defects.

## Recommendation

FAIL — two blocking consistency defects (D1, D2), both textual, both confined to the acceptance criteria and their mirrors; the mechanism, key layout, restore design, test plan, frontmatter and structure are sound and empirically grounded. Score 0.875 is above the Tier S threshold (0.75), so no category rewrite is needed. Fixes for manager-spec:

1. Apply D1: split AC-002 into the missing-key (pre-SPEC) scenario and the too-long zip scenario; align `plan.md` §G.2 and `spec-compact.md` AC-002. Keep one test function so the counts stay 47/45/17.
2. Apply D2: rewrite AC-001/AC-004 and compact AC-001 to the plan's actual fixture (`<tmp>/b` as the second tab's folder).
3. Optionally apply D3 and D4.
4. Re-audit will be delta-scoped to D1-D4; nothing else needs re-verification.
