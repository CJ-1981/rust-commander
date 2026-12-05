# SPEC-ARCH-001 — Progress

## Plan-phase record

- **Picked from the roadmap** on 2026-12-05: the Stage F item
  `ARCH-001` ("Compress and extract"). The roadmap's "In progress" row
  for `SPEC-ARCH-001` was already present (added by the orchestrator
  session before this background agent started); the SPEC ID is the
  proposed one, so nothing goes to the roadmap's "Crossing out"
  section.
- **Tier: L — re-estimated from the roadmap's M, honestly.** Eighteen
  first-party files (over M's 5–15 band, in L's ">15"; 16 at the
  plan-phase draft, +2 when the audit's M-2 wired the licence texts
  into the About box), about 900–1,100
  product lines plus 800–900 test lines (over 1,000 total), and two
  vendored third-party trees. The requirements (12) and criteria (12)
  fit even M's 16/16 budget, but the file and line counts are what
  they are; `SPEC-FLAT-001` (Tier L) shows the house's six-file
  artifact set carries no `design.md`, and this SPEC takes the same
  set — its UI is five menu actions on existing surfaces, no new
  screen. The Tier L plan-audit pass mark is 0.85.
- **Route:** A (main-direct, late-branch). Nothing created at plan
  time. **Mode:** tdd (RED -> GREEN -> REFACTOR, test by test).
- **Interview: skipped — replaced.** This plan was written by a
  background agent that cannot ask the owner anything.
  Context-First Discovery's interview (Rule 5) could not run; in its
  place the roadmap brief answered the WHAT and this session recorded
  every open decision as a recommended default, each marked
  `[NEEDS CLARIFICATION]` where the convention allows (`plan.md` §B
  and §G), for the owner to overrule at the plan review:
  - **The library is libarchive + zlib, compiled from source**
    (vendored trees preferred, `FetchContent` the alternative;
    `plan.md` §B, `[NEEDS CLARIFICATION: library choice]`);
    alternatives: the system `bsdtar`/`tar.exe` tools through
    `QProcess` (the closest — lost on owned path-escape refusal, byte
    progress and version drift), and miniz for ZIP only (lost: the
    brief names TAR as a written format).
  - **No shortcut keys** for the five new actions (`plan.md` §G,
    `[NEEDS CLARIFICATION: shortcut keys]`); alternative: one key for
    the compress pair.
  - **A stopped extract-here keeps what is done** and a *failed*
    extract-here rolls back its own writes (`plan.md` §E.4); the
    alternative reading — stop removes too — would break the house's
    stopped-copy rule.
  - **A taken folder name for extract-to-own-folder is numbered
    without asking** (same answer as a taken archive name);
    alternative: ask with the offered free name, as `newFolder` does.
  - **Several items compress under the folder shown's name**;
    alternative: "Archive.zip".
  - **Unknown free space passes the pre-check** and leans on the
    running checks (`plan.md` §F); alternative: refuse when the space
    cannot be told.
  - **No settings keys, no format dialog** — Compress to .zip and
    Compress to .tar are fixed commands; alternative: a dialog with a
    format choice (kept out of scope, `spec.md` §G).
- **Decisions of this plan** (owner may overrule; `plan.md` §B–§G):
  the engine split `Archives` (no UI) with `Limits` carrying the
  injected free-space source; two extract modes on one engine
  signature (`freshFolder`); the two-pass extract (list/validate,
  then write); the `.rcpart` temp-name rule; the rollback write-set;
  five actions with the enable rules in `refreshActions`; two pane
  methods; the `Done`-before-`finished` ordering that makes
  "selected when it is ready" one guarded line.
- **`SPEC-OPS-002` merged while this plan was written** (`5316d24`):
  the brief's context ("run in a worktree, uncommitted") was out of
  date. Its code is on `main`, its rules are what a compress or
  extract job must follow (`research.md` §4), and it is the one
  `depends_on`. Note for the run gate: its frontmatter reads
  `status: implemented`, which the strict pre-flight counts as
  unfulfilled — the run waits for the sync commit that flips
  `completed`, or the owner overrides with a logged rationale.
  Nothing of substance is missing from `main`.
- **`SPEC-THUMB-001` and `SPEC-TABS-001` awaited, not depended on**
  (`plan.md` §0): both touch `PaneWidget`/`MainWindow`, which this
  SPEC edits too; the edits are textual, so they are not
  `depends_on`, but the run does not start until both have merged.
  `SPEC-COLS-001` touches other regions. *(Superseded 2026-12-05 in
  the audit revision: TABS-001 merged at `efb7a99` and COLS-001 at
  `7e5cc5d`; THUMB-001 is the one remaining wait and its shared
  files are named in `plan.md` §0.)*
- **Design route: not triggered.** Five menu actions on existing
  surfaces (the panes' context menu, the File menu, the operations
  window); no new screen or layout surface.
- **Research:** one read-only pass over `main` at `f36c839` written to
  `research.md`; every `file:line` in it and in `spec.md` §B and
  `plan.md` §H was read in this session. Library and platform facts
  came from public documentation, each source listed at the foot of
  `research.md`; the macOS tool facts were verified on this machine
  (read-only) and a bsdtar zip/tar.gz probe ran in a temp folder
  outside the repository. Nothing from this repository went into a
  web query. No code, test, CMake or README file was modified; no
  build was run. The only executions were the existing test binaries
  of `build/bin` (offscreen), for the baselines.
- **Baseline** (first measured 2026-12-05 at `main` `f36c839`,
  binaries built 15:29 that day, not built by this session;
  **re-measured the same day at `main` `9bdc7f4`** after the TABS
  `efb7a99` and COLS `7e5cc5d` merges — audit m-6):
  `test_fileops` `47 passed, 0 failed, 1 skipped`;
  `test_operationrunner` `23 passed, 0 failed, 1 skipped`;
  `test_mainwindow` `58 passed, 0 failed` (was 52);
  `test_panewidget` `66 passed, 0 failed` (was 48);
  `test_operationswindow` `10 passed, 0 failed, 1 skipped`;
  `RC_TEST_TRASH=1 ctest … --timeout 120` → `100% tests passed,
  0 tests failed out of 18` (70.1 s re-measured; 41.8 s first).
  Expected after the run: `test_archives` new 17 slots → 19 (18/0/1
  on Windows — the AC-003 link face is a Unix face),
  `test_operationrunner` +2, `test_mainwindow` +5, the rest
  unchanged, suite = the M0-measured program count + 1 — re-measured
  at M0, deltas are the claim (THUMB-001's merge shifts the base
  first).
- **Phase 4 mode selection — solo (`serial`).** One implementer, M0
  to M5 (`plan.md` §J). Recommended invocation:
  `/moai run SPEC-ARCH-001 --solo`, from a `main` that carries
  OPS-002 and, per `plan.md` §0, the THUMB-001 and TABS-001 merges.
- **Naming:** `SPEC-ARCH-001`, the roadmap's proposed ID.
  Requirements `REQ-ARCH-001..012` (the `REQ-ARCH-` prefix is unused
  elsewhere), criteria AC-001..012.
- **Artifact set:** `spec.md` (0.1.0), `plan.md`, `acceptance.md`,
  `spec-compact.md`, `research.md`, `progress.md`. No `interview.md`
  (skipped, replaced as above), no `design.md` (the house's Tier L
  set carries none — `SPEC-FLAT-001`), no `tasks.md` (written by the
  run).
- **`[NEEDS CLARIFICATION]` markers: two**, in the two places the
  convention allows — `plan.md` §B (the library choice) and `plan.md`
  §G (the shortcut keys); `research.md` §6 carries the same library
  marker with the recommendation. None in `spec.md`,
  `acceptance.md` or `spec-compact.md` (an earlier draft had three
  stray tokens there; removed in the self-review). The other defaults
  are recorded as decisions with alternatives in the list above.
- **Harness in this session:** the MoAI agent types (`manager-spec`,
  `plan-auditor`) are not available to this session; a background
  agent of the orchestrator session wrote the documents itself from
  one read-only research pass, standing in for `manager-spec` per the
  session's ground rules.
- **The independent plan audit was NOT run.** No `plan-auditor` agent
  (and no `general-purpose` stand-in) was spawned for this SPEC in
  this phase; the run's Phase 1 Plan Audit Gate executes the audit
  before any implementation, and the orchestrator may also run the
  audit brief as its own pass before the plan review. **A
  self-review against `spec-workflow.md`'s plan-phase checklist was
  done by the author instead** (below) — author-run, so it does not
  count as an independent audit.

### Self-review pass (author-run, 2026-12-05)

Checklist from `spec-workflow.md` (plan phase + the skill's
verification list), and what it found and fixed:

1. *Frontmatter: the 12 canonical fields, `tier`, `depends_on`, no
   snake_case, `phase` a release target* — written so (`status:
   planned` as the planned siblings carry; `phase: "v0.5.0 target"`
   as the newest planned sibling carries; `tier: L` after the honest
   re-estimate).
2. *Every requirement in GEARS form, no IF/THEN, no "should"* —
   verified by grep: no `IF … THEN` in any artifact; the only
   "Should" hits are `acceptance.md`'s severity table, which is the
   house's own wording (DIRCMP's acceptance carries it too).
3. *Out of Scope has `###` sub-headings with `-` bullets* — four of
   them (`spec.md` §G).
4. *`[NEEDS CLARIFICATION]` placement* — one fix applied: an earlier
   draft carried the token three times in `spec.md` and once in
   `spec-compact.md`; the convention allows only `plan.md` and
   `research.md`, and the stray tokens were rewritten to pointers
   (`spec.md` §B, §D, §H; `spec-compact.md`).
5. *Test counts consistent everywhere* — two fixes applied: the
   milestone table's slot counts now sum with M1 carrying six slots
   (the suffix rule is an M1 slot), so M2 and M3 say "5 more (11
   total)" and "5 more (16 total)"; the totals in `plan.md` §I,
   `spec.md` §F, `acceptance.md` and `spec-compact.md` all say
   18/25/57 with the Windows 17/0/1 variant for the archives program.
6. *A contradiction between requirements, found and resolved* — AC-003
   read a compress-with-symlink archive back, but REQ-ARCH-007 refuses
   symlink entries on extract: the read-back is now the listing pass
   (headers carry the entry type), and the link face is marked a
   Unix-gated skip (`acceptance.md` §D AC-003; the guard is the
   `tests/fileops.cpp:646-648` shape). The stop rules were sharpened
   the same way: `spec.md` §A's overview bullet now states the three
   stop behaviours per mode that REQ-ARCH-011 states, instead of a
   single over-broad sentence.
7. *Acceptance criteria observable, traceable both ways* — the §D.3
   matrix of `acceptance.md` is complete: 12 requirements, 12
   criteria, every criterion names its tests and every test names its
   criterion (`plan.md` §I maps slots to milestones too).
8. *Every code citation re-read* — done during research and re-pinned
   by grep at the end of the session (the `FileOps.h` `Progress`
   overload lines, the `OperationRunner` job shapes, the
   `MainWindow`/`PaneWidget` sites, the CMake/CI/installer lines).
   The run re-reads all of them again at M0 (§0: OPS-002 landed
   mid-plan; THUMB/TABS will land before the run).
9. *Ceilings respected* — 12 REQ / 12 AC against Tier L's 25/25.
10. *Depends_on pre-flight would currently BLOCK* — `depends_on:
    [SPEC-OPS-002]` reads `implemented`, not `completed`; the strict
    gate waits for the sync close or takes a logged override. The
    merged code this SPEC stands on is entirely on `main`; recorded
    here so nobody is surprised by the gate.
11. *The baselines are real runs* — measured by executing the
    existing `build/bin` binaries offscreen this session (allowed by
    the session's ground rules); no build was run and no tree state
    changed beyond this SPEC folder.

### Plan-audit revision (2026-12-05)

- **Plan audit, iteration 1** (`.moai/reports/plan-audit/`\
  `SPEC-ARCH-001-review-1.md`, at `main` as of 2026-12-05,
  post-`efb7a99`): **FAIL**, **0.81** against the **0.85** a Tier L
  SPEC needs — Clarity 0.75, Completeness 0.75, Testability 0.75,
  Traceability 1.0; **1 BLOCKING, 2 MAJOR, 8 MINOR** findings. Run by
  an independent auditor that read only the six artifacts. **All
  findings applied in place on 2026-12-05**, in the six files of this
  folder:
  - **B-1 (BLOCKING, clarification gate)** — the two
    `[NEEDS CLARIFICATION]` markers are the owner's decisions and
    stay open as they are: `plan.md` §B (the library choice — the
    auditor independently confirmed the vendored libarchive + zlib
    decision's facts and found them sound; the call itself is the
    owner's, as the roadmap row also says) and `plan.md` §G (the
    shortcut keys). The gate stands before Implementation Kickoff
    Approval.
  - **M-1 (MAJOR)** — applied: `spec.md` REQ-ARCH-007 rewritten so
    the validation splits every entry path on **both separators**
    (the engine's own split, not `fs::path`'s) and requires every
    component to pass `FileOps::isAllowedName` (`FileOps.h:126`),
    naming the cases — `..` with `/` and with `\`, absolute paths, a
    leading `\`, drive letters absolute and relative, UNC heads,
    trailing space/dot, reserved device names — plus the symlink
    foreclosures (target-escape and write-through-link are impossible
    by construction) and the encrypted-entry refusal (m-7's home);
    `plan.md` §F pins the same mechanism; `acceptance.md` AC-007's
    fixtures are extended to the zip-format arrays and the
    link-then-file ustar array; `anEncryptedEntryRefusesTheExtract`
    is the one new slot (24 tests, 17 archives slots).
  - **M-2 (MAJOR)** — applied: `src/app/AboutDialog.{h,cpp}` joins
    `plan.md` §H/§N with the two component rows in `components()`
    (`AboutDialog.cpp:36-45`), `spec.md` §C's `[MODIFY]` list gains
    it, `acceptance.md` §D.6's README rows gain the licence section,
    M5 wires it; first-party file count 16 → 18 everywhere.
  - **m-1** — applied: "the destination is left as the job found it"
    reworded in `spec.md` REQ-ARCH-011 and `plan.md` §E.4 to what is
    true — nothing the job wrote remains; a Replace-removed original
    is not restored (`FileOps.cpp:372-378`).
  - **m-2** — applied: `plan.md` §I states the stop mechanism per
    program (archives slots via the engine's progress stub;
    operationrunner slots via `cancel()`, the Bridge being
    runner-internal — `OperationRunner.cpp:400-407`).
  - **m-3** — applied: `plan.md` §B's off-list is now complete
    against libarchive v3.7.7's defaults (`ENABLE_LZ4`,
    `ENABLE_LIBXML2`, `ENABLE_EXPAT`, `ENABLE_ACL` and the rest
    default ON; tools, `ENABLE_TEST`, `ENABLE_INSTALL`,
    `BUILD_SHARED_LIBS`; no docs option; trees unpruned), with the
    CMakeLists source opened and cited in `research.md`.
  - **m-4** — applied: AC-007's fixture set covers zip-format arrays
    for the backslash and drive-letter forms (validation is
    format-agnostic).
  - **m-5** — applied: `plan.md` §0 rewritten — TABS-001 (`efb7a99`)
    and COLS-001 (`7e5cc5d`) merged, THUMB-001 is the one wait, the
    seven shared files named, `ci.yml` flagged for the M0 re-read;
    `depends_on` unchanged (THUMB is a coordination wait, not an API
    dependency).
  - **m-6** — applied: baselines re-measured at `main` `9bdc7f4`
    (mainwindow 58, panewidget 66; the three untouched programs
    matched) and written everywhere the old numbers stood.
  - **m-7** — applied: the encrypted-entry refusal is REQ-ARCH-007's
    clause and a `plan.md` §F bullet; the per-format reporting is an
    M0 confirmation item (`research.md` §10, item 6), with
    `archive.h` opened and cited.
  - **m-8** — applied: `plan.md` §O gains the `@MX:NOTE` on the clash
    rules pointing at `FileOps.cpp:303-426` as the mirror source.
- **Citations re-pinned** the same day: every `file:line` of the
  files the TABS/COLS merges moved (`MainWindow.{h,cpp}`,
  `PaneWidget.{h,cpp}`, `CMakeLists.txt`, `resources/resources.qrc`,
  `tests/mainwindow.cpp`) was re-read on `main` at `9bdc7f4` and
  corrected in `spec.md` §B, `plan.md` §D-§H; `FileOps`,
  `OperationRunner`, `Dialogs`, `Shell`, the Updater and `ci.yml`
  did not move and their citations stand. Nothing cited comes from
  THUMB-001's branch; its facts are marked read on `WT-thumb-images`.
- **Iteration 2 has not been run.** No verdict is claimed for this
  revision; the confirming re-audit is the orchestrator's to
  schedule.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set (Tier L, house set): spec.md, plan.md, acceptance.md,
  spec-compact.md, research.md, progress.md. No design.md (the
  house's Tier L SPECs carry none), no interview.md, no tasks.md.
- SPEC ID check: `SPEC-ARCH-001` matches
  `^SPEC-[A-Z][A-Z0-9]+-[0-9]{3}$`; directory
  `.moai/specs/SPEC-ARCH-001/`, unique in `.moai/specs/`.
- Frontmatter: the 12 canonical fields in schema order, `tier: L`,
  `depends_on: [SPEC-OPS-002]`, `phase: "v0.5.0 target"` (a release
  target, not a stage), `status: planned` (as the current planned
  siblings carry).
- Requirements: 12 (REQ-ARCH-001..012); ceiling 25 for Tier L.
- Acceptance criteria: 12 (AC-001..012) over 24 tests (23 at the
  draft; the audit's M-1/m-7 added `anEncryptedEntryRefusesTheExtract`);
  ceiling 25.
- `[NEEDS CLARIFICATION]` markers: 2 unique topics — `plan.md` §B
  (the library choice, with recommendation and alternative) and
  `plan.md` §G (the shortcut keys); `research.md` §6 restates the
  library one. None elsewhere; seven further defaults listed in the
  plan-phase record for the owner to overrule.
- Independent plan audit: **iteration 1 run after this signal was
  written** — FAIL at 0.81 (see "Plan-audit revision" above); the
  revision applied every finding in place on 2026-12-05. Iteration 2
  has not been run; the gate is the confirming re-audit, plus the
  owner's answers to the two `[NEEDS CLARIFICATION]` markers.
- plan_complete_at: 2026-12-05T15:20:00Z (revised in place later the
  same day; no new verdict claimed)
- plan_status: audit-ready (revision applied; re-audit pending)

## §E.2 Run-phase Evidence

_<pending run-phase>_

## §E.3 Run-phase Audit-Ready Signal

_<pending run-phase>_

## §E.4 Sync-phase Audit-Ready Signal

_<pending sync-phase>_
