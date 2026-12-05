# SPEC-COLS-001 — Progress

## Plan-phase record

- **Tier:** S, chosen by the owner on 2026-12-05 against the roadmap's
  M estimate; nothing cut from the brief to fit. **Route:** A
  (main-direct). **Mode:** tdd (RED -> GREEN -> REFACTOR, test by
  test).
- **Origin:** the roadmap's Stage C item COLS-001 ("Column chooser");
  a row in the roadmap's "In progress" table was added by this
  session before the artifacts were written. The SPEC ID is the
  proposed one; nothing to add to the roadmap's "Crossing out"
  section.
- **Interview:** skipped — the owner's research (2026-12-05) and its
  binding decisions answered the brief's open questions (tier, the
  kind column, auto-hide, per-pane scope, planned against `main`).
- **Decisions of the owner (binding, 2026-12-05):** Tier S; the
  existing Type column is the kind column, no new one; auto-hide
  stays; the plan is written against `main` with line numbers re-read
  at run time after SPEC-THUMB-001 merges; the choice is per pane,
  not per tab.
- **Decisions of this plan (owner may overrule; plan.md §B-§G):** the
  extension is cut in the paint path, DisplayRole keeps the full name;
  the order changes by Move left / Move right in the header menu, not
  by dragging sections; the chooser is a context menu on each pane's
  header; keys `panes/<n>/columns` (id list in display order) and
  `panes/<n>/hideExtensions`, written on change; the auto-hide chain
  keeps today's order, extended with the new columns giving way first;
  widths stay unpersisted.
- **Where the research and the code disagreed, the code won:** the
  cited SearchWindow menu is a row menu, not a header menu (no header
  menu exists in the app); the narrow-pane give-away hides Type before
  Modified, which is not "right to left"; the selection ranges ending
  at the last column survive reordering (they span logical columns);
  `test_mainwindow` counts 49 test slots on the current `main`
  (Totals 51) — the `36/38` first written here was OPS-001's earlier
  measurement, corrected by the run-gate audit (§E.1 below).
- **Worktree / branch:** none created. Plan runs in the main
  checkout. The run waits for SPEC-THUMB-001 to merge (it reworks
  `FileView`); THUMB-001's own out-of-scope note ("other column
  layouts") keeps the two SPECs apart.
- **Design route:** not triggered — no new screen, no frontend
  deliverable beyond the existing pane surface.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier S): spec.md, plan.md (AC inline in spec.md §F),
  spec-compact.md, progress.md.
- SPEC ID check (Bash): `SPEC-COLS-001` -> `PASS` (regex run verbatim
  on 2026-12-05; directory `.moai/specs/SPEC-COLS-001/`, unique in
  `.moai/specs/`).
- Frontmatter: 12 canonical fields in schema order, `tier: S`,
  `depends_on: [SPEC-THUMB-001]`; `phase` names the release target
  ("v0.3.1 target", the same unreleased version the sibling panel
  SPECs carry).
- Requirements: 8 (REQ-COLS-001..008); ceiling 8 for Tier S.
- Acceptance criteria: 8 (AC-001..008, inline Given-When-Then in
  spec.md §F); ceiling 8.
- `[NEEDS CLARIFICATION]` markers: none. The two judgement calls a
  reviewer may want to reopen are recorded as decisions, not
  questions: the give-away order (plan.md §F, with the note that the
  brief's "right to left" differs from today's chain) and the Tier-fit
  file count (plan.md §Q, stated for the owner).
- Plan audit, iteration 1 (2026-12-05): **PASS**, score 1.0 against the Tier S
  threshold 0.75; four minor optional notes, two applied (the pronoun in
  REQ-COLS-003 and REQ-COLS-006, two citation line numbers), the other
  two noted: the Tier S size guidance is exceeded (the owner chose to
  stay at S on 2026-12-05) and `spec-compact.md` is a derived review
  aid outside the two-artifact set. Report:
  `.moai/reports/plan-audit/SPEC-COLS-001-review-1.md`.
- The owner approved the plan on 2026-12-05 and chose to keep Tier S.
- Run-gate plan audit, iteration 2 (2026-12-05): **FAIL**, score 1.0,
  on one blocking defect (D1) — the `test_mainwindow` baseline bullet
  carried OPS-001's stale `36/38` measurement — and on the citation
  drift the SPEC-WORK-001 / SPEC-SESS-001 merge (`e0bd1f5`) left in
  the `MainWindow.cpp` / `Settings.cpp` / `PaneWidget` /
  `tests/mainwindow.cpp` references. Both were fixed against the
  current `main` (`46cf3fd`): every drifted citation re-read in the
  source and corrected, the §I baselines re-measured (mainwindow 49
  test slots -> `Totals: 51`, +2 new -> 53; panewidget 46 -> 48;
  fileview 18 -> 24 and filemodel 13 unchanged), and the false
  `status: implemented` frontmatter (flipped by the roadmap-hygiene
  commit) restored to draft. Report:
  `.moai/reports/plan-audit/SPEC-COLS-001-review-2.md`.
- plan_complete_at: 2026-12-05T00:00:00Z
- plan_status: audit-ready

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Run-phase Plan Audit Gate (2026-12-05)

- Run location: the worktree `rust-commander-spec-cols-001`, branch
  `WT-cols-columns`, cut from `main` at `320b4c5` and fast-forwarded to
  `3daebc6` (the code is the same as `main` at `46cf3fd`).
- Gate audit, iteration 2: FAIL at 1.0 (Tier S threshold 0.75) on one
  blocking defect, the stale `test_mainwindow` count; 17 citations had
  moved with the `e0bd1f5` merge. Both fixed against the current `main`.
- Gate audit, iteration 3 (delta-scoped): **PASS** at 1.0; no new
  defects. Report:
  `.moai/reports/plan-audit/SPEC-COLS-001-review-3.md`; the gate record
  is `.moai/reports/plan-audit/SPEC-COLS-001-2026-12-05.md`.
- audit_verdict: PASS
- audit_report: .moai/reports/plan-audit/SPEC-COLS-001-review-3.md
- audit_at: 2026-12-05T12:13:17Z
- auditor_version: plan-auditor (a general-purpose agent standing in)
