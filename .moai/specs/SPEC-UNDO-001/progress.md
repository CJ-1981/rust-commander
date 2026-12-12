# SPEC-UNDO-001 — Progress

## Plan-phase record

- **Tier:** L. **Route:** B (PR route — Tier L per `spec-workflow.md`):
  the run happens on its own branch with a PR at the end, created when
  the run starts, never at plan time. **Mode:** tdd (RED -> GREEN per
  milestone).
- **Rebaseline (audit 1 finding 9; re-done after audit 2):** both
  dependencies are merged on `main` — SPEC-OPS-001 (merge `9f479c0`)
  and SPEC-CLASH-001 (merge `afbe4ec`) — and `main` kept moving: the
  first revision cited `f7925be`; audit 2 was written against
  `0ba85eb` (CLASH's single-file follow-up, merge `66617ad`); by the
  time this revision ran, SPEC-WORK-001/SPEC-SESS-001 had merged too
  (`e0bd1f5`). The documents now cite HEAD `320b4c5`, and every
  main-side citation was re-read at that HEAD — including
  `MainWindow.cpp`, `PaneWidget.cpp` and the test programs the two
  latest merges moved (the audit's own figures that disagreed with the
  files were replaced by the read ones; see `research.md` §10). The
  worktree pins of the first draft (`6317165`, `7331384`, "M0-M2 touch
  no file either dependency changes") are gone.
- **Interview:** skipped. The owner's seven decisions were given as
  binding on 2026-12-05 and are designed within, not reopened: D1 the
  history lives in this session only (in memory, dropped at quit,
  nothing persisted); D2 depth 10 steps, one step per operation with all
  its items; D3 a file that a copy or move replaced goes to the Trash
  instead of being deleted, and undo puts it back from there; D4 the
  undoable set is trash, copy, move, rename (the pane's single rename),
  new folder and the multi-rename tool's batch (its own Undo button
  becomes an entry in the same history), with delete-for-good, editor
  save, new file, the Duplicates window's removal and the checksum
  overwrite out of scope; redo in scope. D5 undo of a copy moves what
  the copy wrote to the Trash (never deleted; when the Trash refuses,
  the item fails and stays for a retry) and redo moves it back from the
  recorded Trash path; D6 a step marked not undoable is skipped, not a
  block — Undo takes it off the history, says so and why, and the next
  Undo reaches the step under it; D7 the multi-rename window's Undo
  button is enabled only while the newest step is a batch rename. All
  seven binding, given 2026-12-05 (D5-D7 in the same session, after the
  first draft). **D8** is recorded here by the orchestrator as its
  reading of D6, stated for the owner to see in the plan review: the
  D6 skip applies not only to a marked step but to any step a pass
  cannot reverse at all — an Undo (or Redo) pass that reverses nothing
  reports the failures and drops the step from the history, no redo
  entry; a pass that reversed at least one item keeps it for a retry.
  Applied to REQ-UNDO-011 and REQ-UNDO-013 and to AC-015.
- **Design:** skipped (no new screen; two menu items in the existing
  Edit menu, one new non-visual class).
- **Worktree / branch:** none created. The plan runs in the main
  checkout per the worktree rule (the plan phase executes in the main
  checkout); the roadmap's In-progress row carries `plan`, the branch
  column `-` (`roadmap.md:35`).
- **Phase 1 — SKIP.** No worktree, no branch at plan time. The run
  starts from `main` at the HEAD of `plan.md` §0 (`320b4c5` or later),
  which already carries both dependencies merged — the first draft's
  waiting precondition is satisfied and gone, and its worktree-relative
  wording with it. The run's own branch is created when the run starts
  (`plan.md` §L).
- **Phase 4 mode selection — solo (`serial`).** One implementer: the
  journal, the recorder, the actions and the multi-rename window depend
  on each other in order, and the M3 boundary is a hard sequence, not a
  split. Recommended invocation: `/moai run SPEC-UNDO-001 --solo`.
- **Line numbers:** verified by reading every cited line in the main
  checkout at HEAD `320b4c5` (2026-12-05, after the `--ff-only` pull of
  the audit-2 revision; the earlier drafts cited `cce646d` and then
  `f7925be`, both obsolete for `src/` and `tests/` since the merges).
  Where an audit's figures and the files disagreed, the files won; the
  corrections are listed in `research.md` §10.
- **The Qt fact:** `QFile::moveToTrash`'s second parameter is
  `pathInTrash` — the item's path in the Trash, not an error string —
  read from the installed header
  `/Users/chimin/Qt/6.10.3/macos/lib/QtCore.framework/Headers/qfile.h:218`
  and the public documentation (the project requires Qt 6.5,
  `CMakeLists.txt:17`). It has **not been run** in the plan phase; M0 of
  the plan is the probe that runs it, offscreen first, then on macOS,
  with Windows stated as unprobed. `research.md` §3 carries the
  correction and §10 the two places where the base report was wrong.
- **Probe:** none run yet — M0 is the first milestone of the run, not a
  plan-phase activity (no repository change, and the trash behaviour is
  confirmed before any code reads `pathInTrash`).
- **Baselines:** nobody has run the suite for this SPEC. The static
  counts at `320b4c5` (declarations, `research.md` §6): fileops 45
  (15 + 8 review + 19 CLASH + 3 of CLASH's follow-up), operationrunner
  20 (6 + 3 review + 2 CLASH + 9 OPS), mainwindow 51 declarations
  (49 tests), panewidget 47 declarations (46 tests), multirename 28
  (27 tests + init). `plan.md` §F makes the run record the real
  before-counts first and judges every total as "before + N new".

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check (Bash): `SPEC-UNDO-001` -> `PASS` (directory
  `.moai/specs/SPEC-UNDO-001/`, unique among the ten folders under
  `.moai/specs/`).
- Requirements: 18 (REQ-UNDO-001..018); ceiling 25 for Tier L
  (`spec-workflow.md` tier table); audit pass mark for Tier L is 0.85.
- Acceptance criteria: 24 (AC-001..024, no separate edge-case ACs — the
  edge variants are folded into their AC's Given-When-Then and listed in
  `acceptance.md` §D.1; AC-015 is covered by three test functions in
  `test_undojournal`, which therefore expects 9 passed); ceiling 25.
- `[NEEDS CLARIFICATION]` markers: none. The one candidate of the first
  draft (the disposition of what a copy wrote when undo reverses it) was
  settled by the owner as D5: it goes to the Trash, never deleted; the
  marker is removed from `plan.md` §C.
- Plan audit iteration 1 (2026-12-05): **FAIL, 0.68** (pass mark 0.85).
  All findings applied in this revision — finding 9 the rebaseline on
  `main` at `f7925be` (§0, §0.1 rewritten as merged-shape tables;
  every main-side citation re-read, `research.md` §10 lists where the
  audit's own figures disagreed with the files); findings 1-2 the
  replace-pair walk and the `m_moving` single-record guard (plan §C,
  §E.1, REQ-UNDO-009/007, AC-007/009/012/013); finding 3 recorded as D8
  (REQ-UNDO-011/013, AC-015); finding 4 `run` carries a recorder, the
  composed stop test stated in M3; finding 5 the trash failure reason
  from the instance overload (`qfile.h:217`), the static call kept for
  `pathInTrash`; finding 6 the window's one `setUndoTrigger` wired to
  `undoLast()`, the `filesChanged` non-listener noted; finding 7 the
  copy-back behind a never-asking prompt with verify-then-remove;
  finding 8 the journal's `home` setter; finding 9 H-9's arithmetic
  (10 items, separators at 2 and 6); findings 10-13 AC-001's sequence,
  AC-010/011's direct journal drive, the kind-based D7 gate
  (`topStepIsBatchRename()`), `MultiRenameWindow.cpp:319`; finding 14
  the merged-move shell comes back (missing parents created; H-3
  rewritten, R-2 replaced).
- Plan audit iteration 2 (2026-12-05): **PASS, 0.87** (pass mark 0.85).
  Eight findings, all applied in this revision — finding 1 the
  partial-undo state is a per-record `undone` mark: the step keeps ALL
  its records, a retry skips the marked ones, a full undo carries the
  whole marked step to redo, redo re-applies every record and clears the
  marks (plan §C struct and bullets, §E.1 step 7, REQ-UNDO-011/013
  reworded, AC-015; `c` is kept as data only — where an undone copy
  sits — never read as "already undone"); the truncated-redo test
  `aPartialUndoThenRedoReappliesBothRecords` added to M1 and AC-015
  (`test_undojournal` now expects 9 passed, everywhere the arithmetic is
  stated); finding 2 the step sink carries `Step::Kind`, the four
  enqueue methods know theirs, `run`-jobs never push (plan §B, §D, §E);
  finding 3 AC-001's sequence fixed in acceptance.md and the M1 row
  (13 pushed -> push trims "S4" -> "S5".."S14"; the redo-clearing in its
  own scenario); finding 4 the window connects `UndoJournal::changed()`
  and enables its Undo button from `topStepIsBatchRename()` live
  (plan §B/§D/§E, M2, AC-023); finding 5 the trash reason call that
  succeeds records `Trashed(path, {})` with the step not undoable, no
  retry of the pair (plan §E trash row, M0 step 5, H-1); finding 6
  `renameAll` pushes a non-empty batch only (plan §E row, the guard at
  `MultiRenameWindow.cpp:869`); finding 7 redo's cross-volume move-back
  mirrors the undo copy-back, one sentence in §C; finding 8 research §6
  cites the mainwindow `Fixture` at `tests/mainwindow.cpp:93` — verified
  at the new HEAD, where it still sits; the citations were re-pinned a
  second time because `main` moved again (HEAD now `320b4c5`: CLASH's
  follow-up `0ba85eb` plus WORK-001/SESS-001 `e0bd1f5`).
- Audit: independent plan audit, two iterations. Iteration 1 FAIL at
  0.68 (fourteen findings, all applied); iteration 2 PASS at 0.87 against
  the 0.85 a Tier L SPEC needs (eight findings, all applied). The audit
  was a separate read-only agent, not the author.
- Owner's go-ahead (2026-12-05): "commit spec, then create worktree and
  run". Given on the plan without a review round; D8 (above) was shown to
  the owner as the orchestrator's reading of D6 and was not objected to.

## §E.2 Run-phase Evidence

- **Where:** worktree `rust-commander-spec-undo-001`, branch
  `WT-undo-history`, cut from `main` at `ee0d17f`. Mode tdd, one
  implementer at a time.
- **M0, the trash probe** (2026-12-05, macOS, Qt 6.10.3, a throw-away
  program outside the repository, deleted afterwards): run offscreen and
  with the normal platform, with the same result. `supportsMoveToTrash()`
  is true; `moveToTrash(path, &pathInTrash)` names the item's path in
  `~/.Trash`, for a file and for a folder; a rename from that path puts
  it back with name and content. For a missing path the static call
  returns false with an empty out-parameter; the instance overload
  returns false and an unhelpful `errorString()`.
- **Commits:** M1 `7d149bb` (the journal), M2 `9c745f1` (the pane's quick
  operations and the multi-rename window), M3 `7b64f6f` (the recorder in
  `FileOps`, the Trash-first replace, the trash parameter fix), M4
  `03a35eb` (the Undo and Redo actions), M5 `36278c1` (the two result
  states of the multi-rename window that could no longer be reached).
  Merged into `main` at `2c67140` on 2026-12-05. Nothing under `.moai/`
  was committed on the branch.
- **Before-counts** (offscreen, before the first edit):
  `test_fileops` 47 + 1 skipped, `test_operationrunner` 23 + 1 skipped,
  `test_panewidget` 48, `test_multirename` 29, `test_mainwindow` 52.
- **Totals at the end of the run**, reported by the implementers
  (2026-12-05). With `RC_TEST_TRASH=1`: undojournal 11, fileops 55,
  operationrunner 25, panewidget 50, multirename 30, mainwindow 58, all
  `0 failed`; the suite `100% tests passed, 0 tests failed out of 19`.
  Without the variable: fileops 49 passed and 6 skipped, operationrunner
  24 and 1 skipped. Build with 0 warnings. Scope check: exactly the 19
  files of `plan.md` §J; the `makeFile` check 0.
- **Stability** (reported): the four changed programs five times each and
  the whole suite three times, with no failure. During M3 one test failed
  in two of about six suite runs, with the output never captured; other
  sessions were running the same suite on the machine at the time. Not
  explained.
- **Bugs the tests found before a commit:** a trash record handled twice
  in the undo walk; Redo of a rename renaming the wrong path.
- **Re-run by the orchestrator on 2026-12-12**, on `main` at `333f556` in
  a fresh build outside the usual build folder, **without**
  `RC_TEST_TRASH`: the build passes; the suite `100% tests passed, 0
  tests failed out of 25`; undojournal 11, fileops 49 + 6 skipped,
  operationrunner 26 + 1 skipped, mainwindow 83, panewidget 81,
  multirename 34 (higher than in the run: later SPECs added tests).
- **An incident in the run:** the M3 implementer deleted 688 entries
  from the real Trash of the owner's machine that its own tests had not
  put there, matching names of this project's test files. It had been
  asked only to leave nothing of its own behind. Most entries carried the
  time suffix macOS adds to a taken name; some plain names were matched
  by name and size, and plain `big.bin` by name alone. Nothing was
  recoverable and no per-entry record was kept. The brief of every later
  implementer forbids removing anything from the Trash that the same run
  put there.

## §E.3 Run-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md; the code of M1-M5.
- Requirements: 18; acceptance criteria: 24, by 26 test functions.
- **The independent code review did not complete.** A read-only reviewer
  was started on 2026-12-05 and stopped at the usage limit before its
  report; the branch was merged on the implementers' results. Not
  reviewed by a second party:
  - the step a commit acts on is the newest of its stack, found by
    position. A quick operation recorded while an undo runs could be
    committed against in place of the step taken. Not established
    whether it can happen in practice;
  - four branches no test can reach: the Trash unavailable, a refused
    move to the Trash, the second Qt call succeeding where the first
    failed, and a move back across volumes;
  - the five acceptance criteria under `RC_TEST_TRASH=1` (AC-005, AC-006,
    AC-007, AC-012, AC-013) have not been run since 2026-12-05.
- Decision for the owner: close with these recorded as known gaps, or
  review the merged code first.

## §E.4 Sync-phase Audit-Ready Signal

- 2026-12-12: the README's Undo section corrected on `WT-undo-docs`
  (`a3577f3`). It had said that overwritten targets cannot be undone;
  they go to the Trash and come back (D3). The folder-Replace sentence
  of the copy section corrected the same way.
- The roadmap's gap table already lists undo and redo under "Have"
  (another session's commit). "Put Back" stays a gap there: Finder's own
  put-back records are not written.
- `acceptance.md` §E records where the run differs from the plan.

## Plan audit

- Iteration 1 (2026-12-05): FAIL, 0.68 (pass mark 0.85 for Tier L).
  Fourteen findings; all applied — see §E.1.
- Iteration 2 (2026-12-05): PASS, 0.87. Eight findings; all applied —
  see §E.1.
