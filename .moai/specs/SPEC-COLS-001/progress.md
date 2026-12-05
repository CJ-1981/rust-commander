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

Run in the worktree `/Users/chimin/Documents/script/rust-commander-spec-cols-001`
(branch `WT-cols-columns`, cut from `main` at `89d5be4`, clean tree at the
start). Every command ran from that directory. The main checkout's SPEC
documents were written by path only; no git commands ran there.

**M0 — the probe (nothing committed).** Every `file:line` of plan.md §H
re-read against the worktree: all held (`FileEntry` 15-25, `humanSize`
27-28, `enum Column` 42-48, listing loop 141-166 with `modified` at 150
and `suffix` at 151, Type fallback 153-161, dataChanged 264-271, display
switch 352-369, SortRole 406-418, headerData 424-441, delegate paint
82-91, `setFileModel` 188-209, `rowRect` 257-266, `updateColumns`
300-319, quick search 641, selection ends 749/778/803, `lessThan`
107-148 with Type at 131-133 and Modified at 134-140, `tabPaths`
124-132, MainWindow 130-131 / 160-185 / 200-207 / 701 / 713 / 1080-1081,
test slots as cited, helpers 22/28/53/90, `PaneWidget.h` files() at 67,
`PropertiesWindow.cpp` birthTime at ~112, PaneWidget rename/copy/menu
sites). H-5 dot-rule check: the listing's `info.suffix().toLower()`
(FileModel.cpp:151) and the §B rule agree on where the dot is — both give
empty for `.gitignore` and `file.`, the last suffix for `archive.tar.gz`;
the §B rule keeps the name's spelling. Build clean (exit 0). Baselines,
measured (`QT_QPA_PLATFORM=offscreen ./build/bin/<prog> | grep Totals`):
fileview `Totals: 18 passed, 0 failed, 0 skipped` (planned 18),
mainwindow `Totals: 51 passed` (planned 51), filemodel `Totals: 13
passed` (planned 13), panewidget `Totals: 48 passed` (planned 48) — all
four as §I planned.

**M1 — the model and the view's chosen set (commit `e0ccd45`).**
RED (tests first): the three slots written, the build failed on the
missing members the plan names — `no member named 'CreatedColumn' in
'FileModel'`, `no member named 'ExtensionColumn' in 'FileModel'`,
`no member named 'setColumnsShown' in 'FileView'`,
`no member named 'columnsShown' in 'FileView'` (13 errors generated).
GREEN: `created` from `birthTime()` beside `modified` in the listing
(with the §O @MX:NOTE), `CreatedColumn`/`ExtensionColumn` appended to the
enum, the shared `fileExtension` rule plus the `fileColumnIds` /
`fileColumnFromId` id vocabulary declared beside `humanSize`, display /
SortRole / headerData branches, the two `lessThan` branches, the
chosen-set state with today's defaults, `updateColumns` walking the
chosen columns in keep-priority order (with the §O @MX:WARN), the
`rowRect` right edge from the visually last section. Test command
`QT_QPA_PLATFORM=offscreen ./build/bin/test_fileview | grep Totals`:
GREEN `Totals: 21 passed, 0 failed, 0 skipped` (one assertion corrected
during GREEN: under a descending Created sort the folders stay first but
their names fall with the order — today's name order inverts, which
REQ-COLS-008's "today's name order" already covers; the AC's "descending
flipping the files" claims only the files). Full suite `RC_TEST_TRASH=1
ctest --test-dir build --output-on-failure --timeout 120`: `100% tests
passed, 0 tests failed out of 17`.

**M2 — the trim, the header menu, hide-extensions (commit `8dcdce3`).**
RED (tests first): the three slots plus the `ColumnView` seam written,
the build failed on `use of undeclared identifier 'buildHeaderMenu'`
(tests/fileview.cpp:139). GREEN: the trim branch in `FileDelegate::paint`
(only what is painted is cut; DisplayRole stays the full name; folders
and extension-less names stay whole; the §O @MX:WARN + @MX:REASON), the
header's `CustomContextMenu` policy + connect in `setFileModel`, the
`buildHeaderMenu` builder (checks per non-Name column, Move left / Move
right disabled on Name and at the edges, Hide extensions), `setColumnChosen`
/ `moveColumn` / `syncChosenToHeader` behind them, `setHideExtensions`
repainting the viewport. The paint assertion drives the view's own
delegate over an image canvas with a capture style on a plain carrier
widget (see Deviation 1); the file icons are kept out of it by a
text-only `QIdentityProxyModel` twin. Test command as above: GREEN
`Totals: 24 passed, 0 failed, 0 skipped` — the §I target. `narrowPanesDropColumns`
passed unchanged. Full suite: `0 tests failed out of 17`.

**M3 — the remembering (commit `2aec2b7`).** RED (tests first): the two
mainwindow slots written, the build failed on `no member named 'columns'
in 'Settings'` / `no member named 'extensionsHidden' in 'Settings'`
(6 errors). GREEN: the four accessors beside `tabNames` (`columns` /
`setColumns` with the §E normalisation — missing key reads as today's
four, unknown ids and duplicates dropped, Name forced first —
`extensionsHidden` / `setExtensionsHidden`, all written through at once),
the save wiring on `columnsChanged` with the pane's index in the lambda,
and the restore beside the layout restore in the constructor. Test
command `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow | grep
Totals`: GREEN `Totals: 53 passed, 0 failed, 0 skipped` — the §I target.
Full suite: `0 tests failed out of 17`. One defect found by the slot and
fixed (see Deviation 2): the save connection first sat in `addPane()`,
whose emission during the startup restore wrote pane one's not-yet-
restored `hideExtensions` back over the stored value; the connection now
starts after the restore.

**M4 — the checks (commit `3ed1649`, the §O @MX:ANCHOR on the shared
extension rule, the only product change).** Full suite `RC_TEST_TRASH=1
ctest --test-dir build --output-on-failure --timeout 120`:
`100% tests passed, 0 tests failed out of 17`. Counts against §I:
fileview `Totals: 24 passed, 0 failed, 0 skipped` (planned 24), mainwindow
`Totals: 53 passed, 0 failed, 0 skipped` (planned 53), filemodel `Totals:
13 passed` (unchanged), panewidget `Totals: 48 passed` (unchanged).
Scope check `git diff --name-only 89d5be4~1..HEAD -- src tests
CMakeLists.txt resources`: exactly the ten §N files. Frozen code
`git diff --stat -- src/ops src/tools src/viewer resources`: empty.

**Run-phase review (sync-audit iteration 1) and the fix commit
`c32ef92`.** The independent review of `89d5be4..3ed1649` passed at
89/100 with no critical or security finding
(`.moai/reports/sync-audit/SPEC-COLS-001-run-review-1.md`); F1
(warning, blocking class) taken as required, F3 and F4 as the small
optionals, F2 (move left/right crossing hidden-by-choice sections) left
as the plan's accepted consequence, not taken.

- **F1 (required) — Name forced first in both normalisers, test
  first.** New mainwindow slot `aHandEditedColumnListCannotPutNameSecond`:
  a hand-edited `panes/0/columns=created,name,extension,size` must read
  back and come up as `name,created,extension,size` with the Name section
  at visual index 0. RED captured in two legs: solo run 1 failed at the
  reader assertion (`Compared lists differ at index 0`,
  `Totals: 2 passed, 1 failed` — Name stayed second); after the reader
  fix, solo run 2 failed at the view's empty-list leg (`Compared lists
  have different sizes`, same Totals line). GREEN: `Settings::columns`
  and `FileView::setColumnsShown` now `removeAll` the name id and
  `prepend` it once — the position is forced, not just the presence —
  full program `Totals: 54 passed, 0 failed, 0 skipped`.
- **F3 (optional, taken)** — the Move-right edge assertion in
  `theHeaderMenuChoosesHidesAndOrders` now chooses all six columns first
  (asserting `!isColumnHidden(ExtensionColumn)`), so the edge menu is
  built over a shown section and cannot pass through a hidden section's
  zero width; the `columnsChanged` spy expectation moved 4 -> 5 (the
  choosing is itself a choice).
- **F4 (optional, taken — agreement, not just comments)** — the two
  normalisers now agree that an empty list reads as today's four:
  `setColumnsShown` maps empty to `fileColumnIds().mid(0, 4)` before the
  forced Name prepend, the same meaning `Settings::columns` gives a store
  without the key; both sites carry the sentence saying so. The slot's
  last assertion pins the view side.
- Post-fix verification: `cmake --build build` exit 0; suite
  `100% tests passed, 0 tests failed out of 17`; fileview `Totals: 24
  passed` (unchanged), mainwindow `Totals: 54 passed` (+1), filemodel
  `Totals: 13 passed`, panewidget `Totals: 48 passed`. plan.md §I and §K
  and spec-compact.md updated to the 52-slot / 54-passed mainwindow
  figures in the same pass.

**Drift check — planned vs actually touched files.** Planned (§N): the
ten files. Touched: the same ten, no more (`git diff --name-only
89d5be4~1..HEAD` names exactly `src/app/MainWindow.cpp`,
`src/app/Settings.cpp`, `src/app/Settings.h`, `src/panels/FileModel.cpp`,
`src/panels/FileModel.h`, `src/panels/FileProxyModel.cpp`,
`src/panels/FileView.cpp`, `src/panels/FileView.h`,
`tests/fileview.cpp`, `tests/mainwindow.cpp`). Not modified, as planned:
`PaneWidget.{h,cpp}`, `FileProxyModel.h`, `Theme.cpp`, `CMakeLists.txt`,
resources, `README.md`.

**Deviations from the plan (all inside the §N envelope).**

1. **The paint capture of AC-003 rides `QCommonStyle`, not
   `QProxyStyle`.** The first design (`setBaseStyle(QApplication::style())`)
   corrupted the whole suite: `QProxyStyle::setBaseStyle` transfers
   ownership and parents the style to the proxy, so the stack proxy's
   destructor deleted the *application style* — every later widget
   construction then crashed on freed style memory (ASAN pinned it:
   `QProxyStyle::setBaseStyle` → `ExternalRefCountData::getAndRef`, and
   `applyQIconStyleHelper` during icon painting). The capture style now
   subclasses `QCommonStyle` directly and owns nothing; the synthetic
   paint skips the file icons via a text-only `QIdentityProxyModel` twin.
   Also within this milestone, `syncChosenToHeader()` was extracted so
   re-checking a column keeps the display order instead of appending the
   id at the end of the chosen list (found by AC-005's slot).
2. **The save connection starts after the startup restore, not in
   `addPane()`.** plan.md §E named `addPane()` as the wiring spot
   ("alongside the existing pane connections"); connected there, the
   restore's own first emission wrote pane one's not-yet-restored
   `hideExtensions` (false) over the stored true, which AC-007's slot
   caught. The connection moved to the constructor, directly after the
   restore block — still "at construction", still no `MainWindow.h`
   member (plan §E's own constraint), and the user cannot act before the
   constructor ends. AC-007's key-absence assertion for pane two holds
   again with this.
3. **`fileColumnIds()` / `fileColumnFromId()` live in `FileModel.h`
   beside the extension rule.** plan.md §H's table names only the shared
   extension rule there; the stable-id vocabulary of §E is needed by both
   `Settings::columns`' normalisation (the plan puts normalisation in the
   reader) and `FileView`'s chosen set, and one definition keeps them
   from diverging. `FileModel.h` is in the §N set.
4. **The descending-Created expectation of AC-008 was corrected during
   GREEN** (folder tie order falls with the sort, as today's name order
   does); no requirement text changed, see M1 above.

## §E.3 Run-phase Audit-Ready Signal

```yaml
run_complete_at: 2026-12-05
run_commit_sha: c32ef92
run_status: complete
run_review: {verdict: PASS, score: "89/100", report: .moai/reports/sync-audit/SPEC-COLS-001-run-review-1.md, findings_taken: "F1 (required), F3, F4", findings_declined: "F2 stays the plan's accepted consequence", fix_commit: c32ef92}
run_branch: WT-cols-columns (worktree rust-commander-spec-cols-001)
run_base: 89d5be4
cycle_type: tdd
red_evidence:
  m1: "build fails on missing members: CreatedColumn / ExtensionColumn (FileModel), setColumnsShown / columnsShown (FileView) — 13 errors"
  m2: "build fails on: use of undeclared identifier 'buildHeaderMenu' (tests/fileview.cpp)"
  m3: "build fails on: no member named 'columns' / 'extensionsHidden' in 'Settings' — 6 errors"
ac_matrix:
  AC-001: {status: PASS, requirement: REQ-COLS-001, slot: theCreatedColumnShowsTheBirthTimes, program: test_fileview, note: "cells equal the yyyy-MM-dd HH:mm shaping of the stored birth time; the storage here always answers, so the empty-cell branch rides the shared invalid path with Modified (H-2)"}
  AC-002: {status: PASS, requirement: REQ-COLS-002, slot: theExtensionColumnAnswersToTheName, program: test_fileview, note: "JPG / gz / empty for point. . .gitignore README, folder with a dot empty; the name's spelling"}
  AC-003: {status: PASS, requirement: REQ-COLS-003, slot: hiddenExtensionsKeepQuickSearchWorking, program: test_fileview, note: "painted name is report, .gitignore and pack.zip stay whole; quick search txt still lands on report.txt via the full name; choice off repaints report.txt"}
  AC-004: {status: PASS, requirement: REQ-COLS-003, slot: selectGroupAndRenameKeepTheWholeName, program: test_mainwindow, note: "Select group *.txt marks report.txt with extensions hidden, Unselect clears it, Rename offers report.txt"}
  AC-005: {status: PASS, requirement: REQ-COLS-004/005, slot: theHeaderMenuChoosesHidesAndOrders, program: test_fileview, note: "checks on the shown ones, no Name entry, move one place with Name pinned first and edges disabled, Hide extensions in the same menu, columnsChanged per choice"}
  AC-006: {status: PASS, requirement: REQ-COLS-006, slot: chosenColumnsGiveWayAndComeBack, program: test_fileview, note: "900 all six; narrowing hides Extension, then Created, then today's order (Type, Modified, Size), Name always visible; widening brings all back"}
  AC-007: {status: PASS, requirement: REQ-COLS-007, slot: theColumnChoiceIsStoredAndRestored, program: test_mainwindow, note: "stored at once for pane one only, key absent for pane two; fresh window restores pane one's choice and pane two as today; no record reads as today"}
  AC-008: {status: PASS, requirement: REQ-COLS-008, slot: theNewColumnsSortThroughTheProxy, program: test_fileview, note: "folders first, files by moment oldest first, descending flips the files, extension sort groups jpg with JPG case-insensitively, ties fall back to name order"}
final_counts:
  test_fileview: "24 passed, 0 failed, 0 skipped (planned 24)"
  test_mainwindow: "54 passed, 0 failed, 0 skipped (53 by §I + the run-review regression slot)"
  test_filemodel: "13 passed, 0 failed, 0 skipped (unchanged)"
  test_panewidget: "48 passed, 0 failed, 0 skipped (unchanged)"
  suite: "0 tests failed out of 17 (RC_TEST_TRASH=1 ctest --output-on-failure --timeout 120)"
scope_check: "the ten §N files changed by the milestones, plus the review-fix commit touching Settings.cpp, FileView.cpp and the two test programs (all §N members)"
new_warnings_or_lints_introduced: none
cross_platform_build: {os: macOS 27.2.1 arm64, qt: 6.10.3, notes: "offscreen platform only; no Windows/Linux build run"}
total_run_phase_files: 10
m1_to_mN_commit_strategy: "one commit per finished milestone (M1 e0ccd45, M2 8dcdce3, M3 2aec2b7), M4 for the §O anchor tag (3ed1649), and the review-fix commit (c32ef92)"
person_checks_pending:
  - "H-2: the Created column's empty cell and the invalid-first sort order on a storage without birth times — needs a look on an exFAT/FAT volume; offscreen APFS always answers (the code path is shared with Modified, which is tested)"
  - "H-4: one real right-click on a pane's header on macOS — the menu itself is never exec'ed offscreen by design (the builder seam is what the tests drive)"
known_deviations: 4 (see §E.2 — QCommonStyle capture instead of QProxyStyle; save connection after the restore; column-id vocabulary in FileModel.h; AC-008 descending expectation corrected)
review_fixes: "F1 Name-forced-first in both normalisers (RED x2 legs -> GREEN, slot aHandEditedColumnListCannotPutNameSecond); F3 edge menu over a shown section; F4 empty list means today's four on both sides; F2 declined, stays the plan's accepted consequence"
```

## §E.4 Sync-phase Audit-Ready Signal

```yaml
sync_complete_at: 2026-12-05
sync_commit_sha: pending (the sync commit is the orchestrator's; this phase changed documents only)
sync_status: complete
documents_changed:
  - "README.md (worktree): the columns sentence names all six columns, the header menu and the per-pane memory; the tests paragraph says eighteen programs and names the operations window"
  - ".moai/project/product.md (worktree): the file-list options line carries the per-pane column choice and the hiding of extensions"
  - ".moai/project/structure.md (worktree): the FileModel and FileView rows mention created / extension, fileExtension() and the column ids, the view's column choice and the FileDelegate trim; panes/<n>/columns and panes/<n>/hideExtensions added to the State Persistence table"
facts_checked_against_code:
  - "header titles Name / Size / Type / Modified / Created / Extension (FileModel.cpp headerData)"
  - "Extension cell: the part after the last dot in the name's own spelling, empty for folders and for names like .gitignore (fileExtension + data, FileModel.cpp)"
  - "menu wording Move left / Move right / Hide extensions; a tick per column, none for Name, which stays first (buildHeaderMenu, FileView.cpp)"
  - "hide-extensions cuts only the painted text in FileDelegate (FileView.cpp); quick search, Select group, the filter, sort, rename and copy keep the full name"
  - "keys panes/<n>/columns and panes/<n>/hideExtensions, written at once on columnsChanged and read back at startup (Settings.cpp, MainWindow.cpp); column widths not saved"
  - "narrow pane: room is given in Size, Modified, Type, Created, Extension order, so the new columns give way first (updateColumns, FileView.cpp)"
  - "a header click sorts by that column, folders first (FileView.cpp setFileModel, FileProxyModel.cpp lessThan)"
test_totals:
  measured_by: "the orchestrator, in the worktree, after the merge of main (0939116); the later merge b4532ce brought documents only"
  test_fileview: "24 passed"
  test_mainwindow: "55 passed"
  test_filemodel: "13 passed"
  test_panewidget: "48 passed"
  suite: "18 of 18 programs"
```

Correction note: the §E.2/§E.3 figures above (54 for `test_mainwindow`, a
17-program suite) were measured before SPEC-OPS-002 merged into the
branch; they stand as written, and the counts in this section are the
current ones.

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

- Merge (2026-12-05): by the owner's order the branch waited for
  `SPEC-TABS-001`; after it merged (`efb7a99`), `main` was merged into the
  branch (`f8fafd7`). Three keep-both conflicts, resolved by hand: the
  column accessors beside the tab-flag accessors in `Settings.{h,cpp}`, and
  the `src/panels` table in `structure.md`. Measured after that merge, in the
  worktree and again on `main`: the suite 18 of 18; `test_fileview`
  `Totals: 25 passed`, `test_mainwindow` `Totals: 58 passed`, `test_filemodel`
  `13 passed`, `test_panewidget` `66 passed` (the rises over §E.4 are
  TABS-001's tests). Merged into `main` at `7e5cc5d`; nothing pushed.
- sync_complete_at: 2026-12-05
- sync_status: completed
- merged_commit: 7e5cc5d
