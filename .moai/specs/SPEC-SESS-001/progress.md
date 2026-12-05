# SPEC-SESS-001 — Progress

## Plan-phase record

- **Tier:** S (one accessor pair, one pane setter, two `MainWindow`
  call sites, three test files, no new file and no new test program —
  about 40 source lines and 90 test lines by `plan.md` §F). **Route:**
  A (main-direct, late-branch). **Mode:** tdd (RED -> GREEN ->
  REFACTOR, requirement by requirement).
- **Interview:** none, and none was owed. The owner chose the design
  explicitly on 2026-12-05, out of two options put to them after they
  hit the gap (a restart brought the tabs back unnamed): **save the
  tab names in the restart state** — taken — against *remember the
  last opened workspace and apply it at start* — rejected and recorded
  as such (`spec.md` §E). Every decision in `spec.md` and `plan.md` is
  that choice or its direct consequence; the two sub-decisions the
  choice left open (the key layout, the restore mechanism) are decided
  in `plan.md` §B and §D with reasons, not by interview.
- **Why there is no `interview.md` and no `research.md`:** the design
  was chosen by the owner before the plan opened, so there was nothing
  to ask; and the code evidence this SPEC rests on is
  SPEC-WORK-001's `research.md` (tabs, persistence, menus, tests),
  re-verified in this worktree rather than duplicated — every
  load-bearing line was re-read at `127ae9a` and the shifted numbers
  recorded in `spec.md` §B and `plan.md` §F. The gap itself was
  already a named out-of-scope item of SPEC-WORK-001 (its `spec.md`
  §F, "the session restore").
- **Design:** skipped (no new screen, no new widget, no new icon: two
  keys, one setter, two call sites).
- **Worktree / branch:** the plan ran in the existing worktree
  `rust-commander-spec-work-001` (branch `WT-work-spaces` at
  `127ae9a`, SPEC-WORK-001's landed branch), where the owner found the
  gap; the run continues here. No new branch or worktree created at
  plan time.
- **Phase 4 mode selection — solo (`serial`).** One implementer: M1
  `PaneWidget::setTabTitle`, M2 `Settings` + `MainWindow`, M3
  verification. Recommended invocation:
  `/moai run SPEC-SESS-001 --solo`.
- **Line numbers:** read in this worktree at commit `127ae9a` on
  2026-12-05 (post-WORK-001: `Settings.cpp` 220 lines,
  `MainWindow.cpp` 1033, `PaneWidget.cpp` 1514, `PaneWidget.h` 261,
  `Settings.h` 78, `MainWindow.h` 149, `tests/mainwindow.cpp` 1570,
  `tests/panewidget.cpp` 1408). All of them are to be re-read at the
  start of the run (`plan.md` §0, H-6).
- **Baseline** (measured here on 2026-12-05 at `127ae9a`; the build
  was current — `cmake --build build` reported "ninja: no work to
  do"): `test_mainwindow` `Totals: 45 passed, 0 failed` (43 test
  functions), `test_panewidget` `Totals: 44 passed, 0 failed` (42 test
  functions), full suite `17/17` in ~24 s (`RC_TEST_TRASH=1 ctest`).
  Expected after this SPEC's run: **47 and 45** (+2 and +1 functions),
  suite still 17/17 — no new program, `CMakeLists.txt` untouched.
- **Probe:** none of its own. The only new signal behaviour — one
  extra `stateChanged()` per named tab at restore — is documented
  (`plan.md` H-5) and deliberately not pinned by a count: the start
  path has no per-emission contract to protect (unlike the workspace
  apply, whose count WORK-001's AC-006 pins).
- **Naming:** `SPEC-SESS-001`, the roadmap's proposed ID.
  Requirements `REQ-SESS-001..003` (the `REQ-SESS-` prefix is unused
  elsewhere — checked against all `spec.md` files in the repo).
- **Artifact set:** `spec.md` + `plan.md` (Tier S; the acceptance
  criteria are inline in `spec.md` §C), plus `spec-compact.md` and
  `progress.md`; `interview.md` and `research.md` deliberately left
  out (above). No `acceptance.md`.
- **`[NEEDS CLARIFICATION]` markers:** none. The owner's 2026-12-05
  choice settles the design; the key layout and restore mechanism are
  decided with reasons in `plan.md` §B/§D (the layout picked is the
  one that cannot lose the older version's folders, which the brief
  makes non-negotiable).
- **MX tag review** (grep at `127ae9a`, `plan.md` §M): no existing
  tag in `Settings.cpp`, `MainWindow.cpp` or `PaneWidget.cpp` becomes
  false — the two SPEC-WORK-001 tags in `Settings.cpp` and the
  `setTabStates` note in `PaneWidget.cpp` describe code this SPEC does
  not touch. Two new tags are planned (an `@MX:ANCHOR` at the key
  layout, an `@MX:NOTE` at the non-asking setter).
- **Plan review:** first put to the owner on 2026-12-05, not yet
  answered; the audit follows the plan review per the workflow.
- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-SESS-001-review-1.md`, at this worktree's `127ae9a`): **FAIL**,
  0.875 against the 0.75 a Tier S SPEC needs — the seven must-pass
  checks all pass and the score clears the threshold; the verdict is
  carried by two blocking defects. The auditor verified Decision 1 and
  the AC-007 disk round-trip empirically (a scratch Qt program built
  outside the repo, `/tmp/ini-probe`) and re-measured the baselines
  (45 / 44, matching `plan.md` §G exactly). Findings, all applied on
  2026-12-05 by manager-spec, documents only:
  - **D1 (blocking)** — AC-002's Given was self-contradictory ("a
    store … no names key, plus a names list") and its expectation
    (texts "a"/"b", all titles empty) stated a drop-all rule that
    REQ-SESS-002, plan §B, plan H-2 and the compact all contradict
    with the zip rule (paths `{a,b}` + names `{"X","Y","Z"}` restore
    "X"/"Y"). Applied: split into **AC-002** (the missing-key
    pre-SPEC case: folder-derived texts, every title empty) and
    **AC-003** (the mismatch case: too-long restores "X"/"Y" and drops
    the third name; too-short leaves the rest unnamed), both in the
    one planned test function — renamed
    `anOldSettingsFileRestoresUnnamedAndAMismatchZipsByIndex` — so the
    counts stay +2/+1 and **47 / 45**. Later criteria renumbered (now
    AC-001..AC-007); the acceptance table, `plan.md` §G/§B/H-2/§M and
    `spec-compact.md` aligned.
  - **D2 (blocking)** — AC-001 and the last-tab criterion named a
    `<tmp>/a/sub` fixture the planned test does not use
    (`f.left()->addTab(f.b)`; `tests/mainwindow.cpp:630` asserts
    `{f.a, f.b}`, `:652` asserts `f.b`). Applied: AC-001 and **AC-005**
    rewritten to the test's own folders (second tab on `<tmp>/b`, store
    `{<tmp>/a, <tmp>/b}`, restart directory `<tmp>/b`), and
    `spec-compact.md`'s AC-001 likewise ("(as today)" dropped from the
    paths clause); today's `:630/:651-653` assertions stay untouched.
  - **D3 (minor)** — plan §M's grep list now names
    `PaneWidget.cpp:1328-1329` (`@MX:WARN`/`@MX:REASON` on the paste
    rules) among the untouched tags; the "none becomes false"
    conclusion was and stays true.
  - **D4 (minor)** — the "`addTab`'s own behaviour" parenthetical is
    dropped from REQ-SESS-002 (now "the last tab added is the one
    shown"); the mechanism stays in `spec.md` §B and `plan.md` §D.
  - Also corrected per the audit's verification prose (not a numbered
    finding): plan H-5's `refreshActions` connect citation `:153` →
    `:175` (the connect in `addPane`).
- plan_complete_at: 2026-12-05
- plan_status: audit-ready (findings applied; re-audit pending)
- audit_verdict: FAIL (iteration 1, 0.875; D1-D4 applied, not
  re-audited yet)
- audit_report: .moai/reports/plan-audit/SPEC-SESS-001-review-1.md
- **Plan audit, iteration 2** (`.moai/reports/plan-audit/`\
  `SPEC-SESS-001-review-2.md`, at `127ae9a`): **PASS**, 1.0 against the
  0.75 a Tier S SPEC needs. The four findings of iteration 1 are
  resolved. Two leftover references in `plan.md` (a count of six
  criteria that is now seven, and an M2 header missing two ids) are
  corrected after the audit.
- plan_complete_at: 2026-12-05T12:06:00+01:00
- plan_status: audit-ready
- audit_verdict: PASS
- audit_report: .moai/reports/plan-audit/SPEC-SESS-001-review-2.md

## Run-phase record

- **Run taken on** 2026-12-05. The owner chose this design explicitly
  ("2": tab names are saved in the restart state) after trying
  SPEC-WORK-001, and was told the run follows the audit; that is the
  Implementation Kickoff Approval. Solo, in the worktree
  `rust-commander-spec-work-001`, on top of the workspaces code on
  `WT-work-spaces`.
- **Phase 4 Mode Selection — solo.** Tier S, four source files, one
  domain, one writer: `manager-develop`, tdd.
- **M1, M2 (2026-12-05).** RED first at each step: M1
  `error: no member named 'setTabTitle'`, then `Actual (bar->tabText(1)):
  "b" / Expected: "Cellar"`; M2 `error: no member named 'tabNames'`, then
  three `FAIL!` lines. GREEN: `test_mainwindow` `Totals: 47 passed, 0
  failed`, `test_panewidget` `Totals: 45 passed, 0 failed`, `ctest`
  `100% tests passed, 0 tests failed out of 17`. No divergence from the
  plan.
- **Commit:** `17b8d31` on `WT-work-spaces` — `feat(SPEC-SESS-001): tab
  names survive a restart`, seven files, 177 lines added.
- **Quality review** (`.moai/reports/quality/SPEC-SESS-001-run-review-1.md`):
  **PASS, 95/100** (Functionality 95, Security 95, Craft 95,
  Consistency 98). No critical finding, no warning, two suggestions not
  taken: AC-003 does not also assert the tab count after the extra name
  is dropped, and AC-007's fresh `QSettings` shares Qt's in-process
  cache, so the escaped line is re-parsed across processes rather than
  in the test.
- **Totals re-run by the orchestrator in the worktree (2026-12-05):**
  `test_mainwindow` `Totals: 47 passed, 0 failed`, `test_panewidget`
  `Totals: 45 passed, 0 failed`, `ctest` `100% tests passed, 0 tests
  failed out of 17`.
- **Not done in the run:** README and `.moai/project/structure.md` (the
  sync phase); the owner's look at the app, which was rebuilt and
  opened for them.
- **Branch:** `WT-work-spaces`, three commits in all (`29e0572`,
  `127ae9a`, `17b8d31`), not pushed, not on `main`.

## Sync-phase record

- **2026-12-05, on the owner's word ("sync and merge").** `main` was
  merged into `WT-work-spaces` first (`fd8de03`): PATH-001, VIEW-001,
  OPS-001 and CLASH-001 had landed there. The two test programs
  conflicted where both sides append their tests; both sides are kept.
  After the merge: `test_mainwindow` `Totals: 51 passed, 0 failed`,
  `test_panewidget` `Totals: 48 passed, 0 failed`, `ctest` `100% tests
  passed, 0 tests failed out of 17`.
- **Docs:** README.md (a Workspaces bullet beside Favorites; the
  "remembered between starts" sentence names tab names and workspaces)
  and `.moai/project/structure.md` (the `tabNames` and
  `workspaces/items` rows of the persistence table). No doc-claim
  audit was run for these rows; they were written from the code.
- **Status:** completed.
