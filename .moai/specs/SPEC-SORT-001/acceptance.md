# SPEC-SORT-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Six criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by six new tests, two each in `tests/filemodel.cpp`,
`tests/mainwindow.cpp` and `tests/fileview.cpp`. Every test is named in
its criterion's row.

All commands run from the repository root, on the offscreen platform:

```
QT_QPA_PLATFORM=offscreen ./build/bin/test_filemodel
QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow
QT_QPA_PLATFORM=offscreen ./build/bin/test_fileview
```

Before-counts, re-measured 2026-12-05 in the audit revision (offscreen,
the existing `build/bin` binaries of the `main` that carries the merged
`SPEC-COLS-001` and `SPEC-TABS-001`): `test_filemodel` `Totals: 13
passed, 0 failed, 0 skipped` (11 slots); `test_mainwindow` `Totals: 58
passed, 0 failed, 0 skipped` (56 slots); `test_fileview` `Totals: 25
passed, 0 failed, 0 skipped` (23 slots); the untouched neighbour
`test_panewidget` `Totals: 66 passed` (64 slots). (QtTest's `Totals`
counts the slots plus `initTestCase()` and `cleanupTestCase()`.) The
run re-measures before the first edit — `SPEC-THUMB-001` adds slots to
`tests/fileview.cpp` and `tests/mainwindow.cpp` and a `thumbnails`
program before this SPEC starts (`plan.md` §0) — and every total below
is judged as **before + 2 new per program** on the M0 re-measurement:
`Totals: 15` / `60` / `27 passed, 0 failed, 0 skipped`. The neighbours
are unchanged by this SPEC: `test_panewidget` 66, as measured today;
the suite is 18 programs today and 19 once THUMB-001 lands.

Scope check for this SPEC (equals `plan.md` §M; nothing under
`src/ops`, `src/tools`, `src/viewer`, `resources` appears; no new
file):

`git diff --name-only -- src tests CMakeLists.txt`

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `theNameOrderFollowsItsSetting`: a temp folder with `file2.txt`, `file10.txt`, `Éclair.txt`, `zebra.txt`, `ABC.txt` and `abc.txt` (and a folder), listed and shown through a `FileProxyModel` at its defaults | the Name order is read; `setNaturalOrder(false)` is set and the order read again; `setNaturalOrder(true)` back and the order read a third time; then two files of equal size are sorted by Size in both modes | at the defaults `file2.txt` comes before `file10.txt`; after the flip `file10.txt` comes before `file2.txt`; back at natural the first order returns; `Éclair.txt` comes before `zebra.txt` in both modes — the locale's collation, not byte order, which would put `É` last; `ABC.txt` and `abc.txt` take one place in both modes — case decides nothing — and neither changes against the other across the re-sorts (collator-equal rows keep the listing's order); sorted by Size, the equal-size pair follows the same flip — the name order is the tie-break of another column too | REQ-SORT-001 |
| AC-002 | `foldersFirstAndMixedFollowTheirSetting`: a folder with two subfolders and three files of distinct sizes and dates, listed, at the defaults; where the platform allows it a dateless entry beside them (a broken symlink, whose stat answers no date) | the Name, Size and Modified sorts are read ascending and descending; `setFoldersFirst(false)` is set and the same reads repeated; the Modified sorts are read once more with the dateless entry present; a fresh listing arrives with the mixed setting standing and no explicit sort is issued | at the defaults folders stand above files in every column and both directions (today's orders, as `sortsBySizeAndDate` pins them); mixed, folders and files interleave by the sorted column alone and the direction turns them alike; the dateless entry stands first in Modified order in both directions (the inherited branch the settings wrap, not a new rule); ties follow the name order; the fresh listing arrives already in the standing mixed order without an explicit sort | REQ-SORT-002 |
| AC-003 | `theSortSwitchesAreViewMenuEntries`: the fixture window over folders holding `file2.txt`/`file10.txt`, nothing stored | the View menu is walked for the two entries and their check state read; the natural-order entry is triggered; the left pane's proxy state and the right pane's are both read, `Settings::naturalOrder()` is read, and the left list's order is read; the active pane is switched to the right and both checkmarks are read again; the left pane is made active again | both entries exist in the View menu, checkable, natural and folders-first checked at the defaults; after the toggle the left pane's proxy is natural-off, the right pane's is still natural-on, `Settings::naturalOrder()` is already `false`, and the left list orders `file10.txt` before `file2.txt` at once; on the right pane active, its switch is unchecked and the left's checked state is not its own; back on the left, the checkmark matches the left pane again | REQ-SORT-003 |
| AC-004 | `theSortChoicesAreStoredAndRestored`: the fixture window, nothing stored; then the left pane's two choices made | `Settings::values()` is read for the two keys; a fresh `MainWindow` is built over the same folders and both panes' proxies are read; then the two keys are removed from the store and another fresh window is built | both keys are in the store at once (written on the choice, not at quit); both panes of the fresh window start natural-off and folders-mixed — the stored pair is the app's, so the pane that made the choices and its twin come back the same (REQ-SORT-004's "every pane"); with no keys stored, both panes of the last window are at both defaults — natural and folders-first, ordering as `main` does today; the slot removes any key it wrote | REQ-SORT-004 |
| AC-005 | `anEmptyFolderSaysSoInTheList`: a view whose model lists a created-but-empty folder, listed and settled; a second model pointed at a folder that does not exist; the pure `FileView::emptyMessageFor` | the decision is taken for the listed empty folder; the view's paint is captured over a carrier and the captured image is compared against one from a run with the message suppressed; the missing-folder listing is settled and its decision taken; the pure function is called with `loading` set, with an error text, and with entries > 0 | the empty folder's decision is the message text and the capture shows the word the suppressed run lacks; the missing folder's decision is empty (an error, not an empty folder) and no word is captured; the pure function returns empty for loading, for error, and for entries > 0, and the message only for the listed-and-errorless-and-empty case | REQ-SORT-005 |
| AC-006 | `aFolderHidingItsRowsIsNotCalledEmpty`: a folder with visible files, listed, the pane's filter field set to a word no name carries; then a folder only of dot-named files with hidden files off; then the filter cleared | after each arrangement the proxy's row count is read, the source model's row count is read, and `FileView::emptyMessageFor` is taken on the live view's state; one capture is taken during the filter arrangement | the proxy is empty in the first two arrangements while the source is not; the decision is empty in both (and the capture shows no word); after the filter clears the proxy is full again and the decision is still empty | REQ-SORT-006 |

## §D.1 Edge Cases

- **AC-001** pins the tie-break reach of REQ-SORT-001: the setting is
  not only the Name column's — two equal sizes ordered by Size flip
  with it, because the collator is every column's tie-break
  (`FileProxyModel.cpp:155-157`). The `Éclair`/`zebra` pair decides the
  audit's m-1 question on paper: alphabetical is the locale's
  collation, not byte order (plan.md §C marker). The `ABC`/`abc` pair
  pins tie determinism (m-4): collator-equal rows keep the listing's
  order — the worker pre-sort's, itself deterministic — through every
  re-sort, because the proxy sorts stably.
- **AC-002** pins the descending rule from both sides: folders-first
  descending keeps folders on top (today's pinned order, flipped), and
  mixed descending turns folders and files alike — the `m_foldersFirst`
  gate must cover the whole rule, not one branch (plan.md §N's
  `@MX:WARN`) — with the inherited exception REQ-SORT-002 carries: an
  entry with no date for the sorted column stands first in both
  directions (`FileProxyModel.cpp:135-137`, wrapped unchanged). The
  dateless arrangement is produced through the real listing (a broken
  symlink); where the platform insists on a date for it or the listing
  refuses the entry, the slot says so with `QSKIP` and the exception
  stands documented, not tested. The no-explicit-sort listing pins the
  reset re-applies the standing order (the M0 probe, promoted to an
  assertion once it holds).
- **AC-003** pins the folder-tree pattern's three faces at once: acts
  on the active pane, writes at once, checkmark follows the active
  pane — and the other pane keeps its own state during the session.
- **AC-004** pins both halves of the one stored pair (the §B default
  the audit's B-1 restored): a fresh window over a store with keys
  restores them into **every** pane — the pane that made the choices
  and its twin alike; a store without the keys reads as today's
  defaults in both panes, to the row. The in-session divergence AC-003
  pins is a session state, never a start state.
- **AC-005** separates "the folder is empty" from every look-alike:
  still loading, listing failed, entries filtered out — each returns
  no message; the capture proves the word is actually painted, not
  only decidable.
- **AC-006** is REQ-SORT-006's honesty test on both hiding mechanisms
  the app has: the live filter and the hidden-file rule. The quick
  search needs no row here — it hides nothing (spec §F records the
  reason).

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-002, AC-003, AC-005, AC-006 — the two orders, the folder place, the switches, the message and its honesty |
| Should | AC-004 — the remembering |

A failure in a Must row blocks the run phase; a Should row may be
reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-SORT-001 | 001 | filemodel |
| REQ-SORT-002 | 002 | filemodel |
| REQ-SORT-003 | 003 | mainwindow |
| REQ-SORT-004 | 004 | mainwindow |
| REQ-SORT-005 | 005 | fileview |
| REQ-SORT-006 | 006 | fileview |

Every requirement has exactly one criterion and every criterion maps to
one requirement; no criterion is unbacked.

## §D.4 Indirect Verification

- **The default orders are pinned by the tests that already exist**:
  `sortsBySizeAndDate` (`tests/filemodel.cpp:45`, `:358-402`) and
  `narrowPanesDropColumns` (`tests/fileview.cpp:875`) must pass
  unchanged after M1 — they are today's behaviour standing guard over
  "the defaults change nothing".
- **The pure function's loading branch** is verified only through the
  pure function, not through a listing caught mid-flight (a race);
  the view's wiring of the live state is pinned by AC-005's real
  empty-folder capture and AC-006's real filter arrangement.
- **Windows hidden files**: AC-006's dot-name folder is hidden by the
  Unix dot rule; on Windows the same slot sets the hidden attribute
  through `setHiddenAttribute` (`tests/helpers.h:42-50`). The slot is
  written so the mechanism is the helper's, not the name's.
- **A person's single check on macOS** (recorded in `progress.md`
  §E.3, as the house does for platform-only looks): flip the
  alphabetical choice on a folder of numbered files and watch the
  re-sort land in one movement with the marks kept; and one look at
  the message in a dark and a light scheme.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §M.
- `test_filemodel` before + 2 (`Totals: 15 passed, 0 failed, 0 skipped`
  on the measured baseline of 13), `test_mainwindow` before + 2 (60 on
  58), `test_fileview` before + 2 (27 on 25); `test_panewidget` (66)
  and the suite unchanged from M0's re-measurement
  (`RC_TEST_TRASH=1 ctest`, 120 s timeout).
- `test_fileview` run five times in a row without a failure (it has
  timing-sensitive slots: listings, drags).
- Every `@MX` tag of `plan.md` §N is present, and no tag names a line
  that no longer exists.
- `git status --porcelain` shows exactly the files of `plan.md` §M
  plus `progress.md`.

## §D.6 Definition of Done

- [ ] All Must criteria pass; every Should failure is reported in
      `progress.md` §E with its reason.
- [ ] Totals are before + 2 per touched program as in the head of this
      file; the suite is green.
- [ ] M0's probe results (the collator flip; the reset re-sort) are
      written in `progress.md`, whatever they were, with the §C/§H-3
      fallbacks taken if needed.
- [ ] The macOS hand check (re-sort keeps marks; the message in a dark
      and a light scheme) is recorded.
- [ ] `README.md` rows (sync phase): the two View-menu switches in the
      feature list, and the empty-folder message if the README names
      list behaviours.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's "Views and sorting" row gains
      natural sort, folders-first and the empty-folder message.
