# SPEC-CLASH-001 — Compact

Keep both, Rename and a folder Merge choice on a clash. Tier M,
`depends_on: SPEC-CLIP-001`. Full form: `spec.md`, `plan.md`,
`acceptance.md`.

## Requirements

- **REQ-CLASH-001** — the file question offers Keep both and Rename…, and Replace all and Skip all only while the job can ask again (several items or a folder);
  beside the five answers it has; Return = Replace, Esc = Cancel.
- **REQ-CLASH-002** — Keep both writes under the next free numbered
  name, touches nothing existing, sets no "all" answer.
- **REQ-CLASH-003** — Rename writes under the typed name.
- **REQ-CLASH-004** — the dialog validates a typed name
  (`isAllowedName` + taken-in-that-folder by the file system's own
  terms), says why, asks again; cancelling there stops the job with an
  empty error and writes nothing.
- **REQ-CLASH-005** — the engine re-checks a Rename, re-asks at most
  three times on a taken name, then fails with a non-empty error.
- **REQ-CLASH-006** — a folder meeting a real folder (not a symlink),
  no "all" answer in force: asked once per folder per job — Merge,
  Replace, Skip, Cancel.
- **REQ-CLASH-007** — Merge is today's merge; inner files asked one by
  one; deeper folders silent; on a move the source folder is gone only
  when nothing in it was skipped — what was skipped stays behind with
  its folder.
- **REQ-CLASH-008** — Replace removes the destination with
  `fs::remove_all` before anything is written; no undo; a move goes
  over whole.
- **REQ-CLASH-009** — Skip leaves both sides alone; on a move the
  source folder is gone only when nothing in it was skipped — what was
  skipped stays behind with its folder.
- **REQ-CLASH-010** — Cancel stops the job with an empty error; an
  empty `error` keeps meaning "the user stopped it".
- **REQ-CLASH-011** — the name: `report 2.pdf`, then `3`; folder
  `photos 2`; `.gitignore 2`; otherwise the number goes before the last
  extension; start at 2, first free wins; case-only counts as taken per
  the file system.
- **REQ-CLASH-012** — file question: Keep both on K, Rename… on N
  (R/S/A/L stay); folder question: its own modal, Merge/Replace/Skip/
  Cancel, Return = Merge, Esc = Cancel.
- **REQ-CLASH-013** — a symlink or a file at a folder's target name is
  asked the old way (the file question).
- **REQ-CLASH-014** — `ChecksumWindow::saveChecksumFile` honours only
  Overwrite and OverwriteAll; anything else is "do not save".
- **REQ-CLASH-015** — the name crosses the same hand-off as the
  choice; an abandoned question still yields Cancel.
- **REQ-CLASH-016** — "all" answers stay per job and preempt both
  questions while in force (OverwriteAll as Replace, SkipAll as Skip on
  a folder clash); Keep both, Rename and Merge set no "all" answer.

## Acceptance criteria

AC-001 keep-both file, twice in one job (REQ-002/011/016) · AC-002
keep-both folder beside a file of the same name (002/011) · AC-003
dotfile kept whole (011) · AC-004 case-only counts as taken (011) ·
AC-005 numbers skip up (011) · AC-006 Replace all still overwrites
(002/016) · AC-007 rename writes the typed name (003) · AC-008 taken
name asked for again in the dialog (004) · AC-009 invalid name asked
for again (004) · AC-010 cancel after a rename writes nothing (004) ·
AC-011 engine re-asks when taken in between (005) · AC-012 engine
fails after three re-asks (005) · AC-013 merge on copy, once per folder
(006/007) · AC-014 merge on move, skipped files stay (006/007) · AC-015
replace on copy removes the destination first (006/008) · AC-016
replace on move moves the folder whole (006/008) · AC-017 skip leaves
both sides alone (006/009) · AC-018 cancel in the folder question stops
the job (006/010) · AC-019 deeper folders merge silently (007) · AC-020
symlink at the name asked the old way (013) · AC-021 an "all" answer
replaces or skips the folder without asking (006/016) · AC-022 the file
question's buttons and letters, extended (001/012) · AC-023 the folder
question's buttons and keys (012) · AC-024 a rename answer crosses the
thread with its name (015) · AC-025 the folder question on the GUI
thread; abandon path kept (015) · AC-026 the checksum call site,
indirect (014).

## Files to modify

- `[MODIFY] src/ops/FileOps.h`, `src/ops/FileOps.cpp`
- `[MODIFY] src/app/Dialogs.h`, `src/app/Dialogs.cpp`
- `[MODIFY] src/ops/OperationRunner.h`, `src/ops/OperationRunner.cpp`
- `[MODIFY] src/tools/ChecksumWindow.cpp` (one call site)
- `[MODIFY] tests/helpers.h`, `tests/fileops.cpp`, `tests/dialogs.cpp`,
  `tests/operationrunner.cpp`, `tests/panewidget.cpp`
- No new file, no new test binary, no build change.

## Exclusions

- Undo (the roadmap's proposed UNDO-001, not planned yet); a saved
  clash setting or default answer;
  "Merge all" / "Replace all"; any menu, tool bar, key-row or
  `PaneWidget` change; any new choice in the checksum window; questions
  for nested folders; configurable name patterns; reusing
  `PaneWidget::unusedName`; a member added inside
  `OperationRunner.h:80-84`.
