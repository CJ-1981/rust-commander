# SPEC-THUMB-001 — Progress

## Plan-phase record

- **Tier:** L (about 24 files; §J adds 10 new files — three source
  pairs, two test programs, two icons — milestones M0-M7; ceilings 25
  REQ / 25 AC, and the SPEC counts **22 primary** acceptance criteria,
  its 14 edge cases being sub-cases of the primaries, not separate
  entries against the ceiling). **Route:** B (PR route; late-branch, nothing created at plan
  time). **Mode:** tdd (RED -> GREEN -> REFACTOR, requirement by
  requirement).
- **Interview:** skipped. The owner's decisions were given as binding
  (thumbnails in both places; an image viewer on `F3`/`F4` with
  `Enter` unchanged; formats from `QImageReader`; memory + disk cache;
  per-session switch following the folder-sizes pattern; tile edge
  48..256 stored, default 128; `Ctrl+1`; CI and deployers ship the
  image format plugins). One question — the switch model, and with it
  whether `Ctrl+1` is gated behind the switch — was carried as an
  open-question marker in the first draft and **was answered by the
  owner during audit iteration 1** (2026-11-29): option (a), a
  per-pane, per-session Thumbnails switch with `Ctrl+1` working only
  while it is on (`plan.md` §B, "Decided").
- **Design:** skipped (no design.md; the look of tiles and thumbnails
  is specified by measurements in `acceptance.md` and checked in
  review). The Tier L artifact set in `spec-workflow.md` names
  design.md; the repository's house style (`SPEC-VIEW-001`,
  `SPEC-CLIP-001`) carries none. **The orchestrator accepted this
  deviation for this SPEC** (stated by the orchestrator with the audit
  findings of iteration 1).
- **Worktree / branch:** none created. Plan runs in the main checkout
  per the worktree rule (plan phase must execute in the main checkout).
- **Phase 1 — SKIP.** No worktree, no branch.
- **Working tree (not clean):** HEAD `f3900bf` (clipboard work
  committed). Untracked: `.moai/specs/SPEC-PATH-001/`,
  `.moai/specs/SPEC-VIEW-001/`, three `.moai/state/routing-pending-*.json`.
  The run phase starts from this tree and must leave the two SPEC
  directories as it finds them (checksums in M1, `plan.md` §I).
- **Phase 4 mode selection — solo (`serial`) recommended**, in
  milestone order M0 -> M7. The milestones depend on each other
  (engine -> provider -> list; grid -> tiles) and touch the same
  files (`FileView`, `MainWindow`); two write-capable agents at once
  would conflict. Recommended invocation: `/moai run SPEC-THUMB-001
  --solo`. Tier L is normally `manager-lead` territory; with 8
  sequential milestones on shared files the lead would serialise them
  anyway.
- **Line numbers:** verified by reading each cited line in the working
  tree of 2026-11-29, and again for every line the audit cited. Where
  the brief and the code disagreed, the code won: `research.md` §11
  (HEAD is `f3900bf`, the clipboard work is committed;
  `CMakeLists.txt` lines 17 / 83 / 58-59 / 143-144; `ci.yml:51` and
  `:293`; Qt 6.10.3 in CI; Left/Right move by one row). Where the
  first draft and the code disagreed, the audit was right and the
  code: `tests/mainwindow.cpp` has 36 tests (not 34);
  `FileView.cpp:778` and `:803` use `m_model->index` (not
  `model()->index`); `Icons.cpp` uses `QSvgRenderer`.
- **Probe:** none in the plan phase (no build). The Qt facts are taken
  from the Qt documentation; what has to be confirmed first in the run
  phase is listed in `research.md` §10 (M0 in `plan.md` §I).

## Plan-phase checklist

- [x] Template read in full (`SPEC-VIEW-001`: six files; frontmatter
  of `SPEC-CLIP-001`).
- [x] Code read: `FileView.{h,cpp}`, `FileModel.{h,cpp}`,
  `FileProxyModel.{h,cpp}`, `PaneWidget.{h,cpp}`, `MainWindow.{h,cpp}`,
  `ViewerWindow.{h,cpp}`, `Settings.{h,cpp}`, `Theme.cpp`, `Icons.cpp`,
  `main.cpp`, `CMakeLists.txt`, `.github/workflows/ci.yml`, `README.md`,
  `tests/helpers.h`, the slot lists of the test programs,
  `resources/icons/`.
- [x] SPEC ID check run as a command: `SPEC-THUMB-001` -> `PASS`.
- [x] Frontmatter: 12 canonical fields present, no snake_case alias,
  `phase` is a release label (`"v0.3.1 target"`, the project version,
  `CMakeLists.txt:10`), `tier: L`, `version: "0.3.0"`.
- [x] `research.md` written, with file:line, Qt facts marked as such,
  M0 list, contradictions, confidence/gaps.
- [x] `spec.md`: 12 frontmatter fields, HISTORY, §A-§H, GEARS notation,
  `### Out of Scope —` sub-headings with bullets.
- [x] `plan.md`: decisions (the settled switch first), architecture,
  the table of details-layout assumptions and their fixes,
  file-by-file list, milestones, test plan, risks, MX targets, Tier L
  sequencing.
- [x] `acceptance.md`: AC matrix, edge cases, severity, traceability,
  indirect verification, gate, DoD.
- [x] Phase 15 self-check: 22 REQ, 22 AC, each REQ covered by >= 1 AC,
  each AC mapped to REQs (`acceptance.md` §D.3); ceilings 25 / 25.
- [x] `spec-compact.md`.
- [x] `progress.md` (this file).
- [x] No file outside `.moai/specs/SPEC-THUMB-001/` touched; no build,
  no test run, no state-changing git command.
- [x] Independent plan review (plan-auditor), iteration 1: **FAIL**,
  score 0.69 (Tier L needs 0.85). Every finding — B-1..B-24 — was
  applied in place (`plan.md` §B carries the owner's decision that
  resolved B-1).
- [x] Independent plan review, iteration 2: **NEEDS REVISION**, score
  0.88 (above the 0.85 Tier L bar; all must-pass checks pass; B-1..
  B-24 confirmed fixed except B-23 partly, closed by the End/Home and
  rectangle wording of iteration 2). Every finding — C-1..C-13 — was
  applied in place. The deltas were re-checked by the orchestrator
  only before iteration 3 ran.
- [x] Independent plan review, iteration 3 (delta-scoped): **PASS**,
  score 0.94. C-1..C-13 confirmed fixed (C-13 partly: one count was
  still wrong). Its five minor slips of the revision and two minor
  pre-existing count errors are applied in place; that last pass was
  checked by the orchestrator only.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check: `SPEC-THUMB-001` (directory `.moai/specs/SPEC-THUMB-001/`,
  unique in `.moai/specs/`; not verified with the `moai` tool in this
  task).
- Requirements: 22 (REQ-THUMB-001..022); ceiling 25 for Tier L. None
  added, none retired in iteration 1.
- Acceptance criteria: 22 (+14 edge cases: AC-002a/b, 004a/b, 009a/b/c/d,
  010a/b, 011a, 013a/b, 018a); ceiling 25. None added, none retired.
- Open-question markers: **0**. The one marker of the first draft
  (switch model) was resolved by the owner during audit iteration 1.
- Audit: iteration 1 FAIL 0.69, iteration 2 NEEDS REVISION 0.88, all
  findings of both applied in place; the iteration-2 deltas re-checked
  by the orchestrator only. Iteration 3 (delta-scoped, by an auditor):
  **PASS 0.94**; its five minor slips and two minor pre-existing count
  errors are applied in place and checked by the orchestrator only.
- Requirement / AC ceiling: the SPEC carries 22 requirements and 22
  primary acceptance criteria (ceilings 25 / 25). Its 14 edge cases
  (AC-002a/b, 004a/b, 009a/b/c/d, 010a/b, 011a, 013a/b, 018a) are
  sub-cases inside their primary ACs, not counted against the ceiling;
  a stricter count that included them (36) would breach it. This
  counting is the one `acceptance.md` §D and this signal use.
- plan_complete_at: 2026-11-29T20:01:23Z (read from the system clock after
  the orchestrator's spot check)
- plan_status: audit-ready

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_

## Plan audit

- plan-audit iteration 1: FAIL (0.69) — every finding applied in place;
  B-1 resolved by the owner's decision (switch + `Ctrl+1`), not by a
  marker.
- plan-audit iteration 2: NEEDS REVISION (0.88, above the 0.85 bar;
  all must-pass checks pass) — every finding C-1..C-13 applied in
  place; the deltas re-checked by the orchestrator only before
  iteration 3.
- plan-audit iteration 3 (delta-scoped): **PASS** (0.94) — C-1..C-13
  confirmed fixed; seven minor wording and count slips applied in
  place and checked by the orchestrator only.
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): full-depth plan in plan.md §L
