# SPEC-HEX-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Eleven criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by eleven new tests — eight in the new `tests/hex.cpp`, three
in `tests/mainwindow.cpp`. Every test is named in its criterion's row.
All tests run on the offscreen platform:

`QT_QPA_PLATFORM=offscreen ./build/bin/test_hex`
`QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow`

Before-counts, re-measured 2026-12-12 (offscreen, the `build/bin`
binaries, built 2026-12-06 07:22; the audit's 52 and the first
revision's 58 were measured on older trees):
`test_mainwindow` `Totals: 83 passed, 0 failed, 0 skipped` (82 slots +
`initTestCase` — TABS-001, COLS-001, THUMB-001, UNDO-001, PREVIEW-001
and the others' merges included);
`test_fileview` 38 measured, 54 by its source (53 slots + `initTestCase`;
the two disagree, M0 re-measures). `test_viewer` `Totals: 25 passed` (unchanged by this SPEC — cited only
as the untouched neighbour); measured neighbours: `test_clipboard` 4,
`test_panewidget` 81. The run re-measures before
the first edit (plan.md §J M0) and the mainwindow total is judged as
**before + 3 new** (`Totals: 86` on today's baseline; the absolute
moves with every merge before the run, so the delta +3 is the claim). `test_hex` is new, in the house shape — `initTestCase`, no
`cleanupTestCase` (`tests/mainwindow.cpp:215`, `:329`), so a Totals is
**declared slots + 1** — 8 slots -> `Totals: 9 passed, 0 failed,
0 skipped`. Suite: 24 programs on today's `main` (25 on Apple); 25 with `hex` (26 on
Apple).

Scope check for this SPEC (equals `plan.md` §N; nothing under
`src/viewer/ViewerWindow.*`, `src/app/Theme.*`, `src/app/Settings.*`,
`src/panels`, `src/ops`, `src/tools` appears):

`git diff --name-only -- src tests CMakeLists.txt resources`

"The file's bytes" are read through `Fixture::onDisk()`-style helpers
(the byte-for-byte re-read, `tests/viewer.cpp:38-42`). "Shown" is
`data()` over the model and `QTest::keyClick` over the table; "marked"
is `selectionModel()->select(..., Rows)` and `Shift+Down`; "the
clipboard" is `QGuiApplication::clipboard()->text()`. The laziness bound
is `HexModel::pagesLoaded()` / `bytesRead()` (plan.md §C) on a 1 MiB
file — no big file is made. The routing slots reuse THUMB-001's fixture
helpers (on `main`) and a `hexViewsFor` scan of `QApplication::topLevelWidgets()`.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `rowsAreOffsetHexPairsAndCharacters`: a 17-byte file whose every byte is chosen, and a second holding `\0`, a `\xE9` and other non-printables; a hex window on each | `data()` is read for both rows and all three columns, DisplayRole; the placeholder positions are looked at on the second file | the model has 2 rows and 3 columns; row 0 shows `00000000`, the 16 pairs of the first 16 bytes, and those bytes as characters; row 1 shows `00000010`, the one pair, the one character — only the bytes the file has; every byte outside `0x20..0x7E` is the placeholder character; the offset column's text is the same string the copy later shows | REQ-HEX-001 |
| AC-002 | `onlyTheRowsShownAreRead`: a 1 MiB file (4096 pages); the window shown at its natural offscreen size | the counters are read after open+show; the view is walked three screens down and the counters are read; a far row's cells are read and compared with the file's bytes at its offset; then `data()` is read for enough distinct pages to pass the 128-page cache; then the file is truncated in the test and the far row's cells are read again; then select-all is commanded and a scrollbar drag is walked, and the counters are read | at every step `pagesLoaded()` is under 16 (a whole read would be 256) and `bytesRead()` is bounded with it; the far row's offset, pairs and characters equal the file's own bytes — the reads land where they claim; past the cache's capacity `pagesLoaded()` stays at 128 — the FIFO evicted and the bound held; the truncated file's far row renders its offset with empty hex and character columns — no bytes invented; select-all and the drag move the counters not at all — marking reads nothing, only shown rows do | REQ-HEX-002 |
| AC-003 | `nothingInTheHexWindowChangesTheFile`: a small file and its bytes saved; the window open | the keys walk the rows, rows are marked, `Ctrl+C` runs, the window is closed; then the file is re-read; the window is opened and closed once more | the bytes on disk equal the saved bytes after every step; after the second open/close they still do | REQ-HEX-003 |
| AC-004 | `aFileThatIsNotTextOpensAsHexOnF3`: the fixture's pane with a non-text file (`text first\0 then not`) and a text file | `F3` is pressed on the non-text cursor; the windows are counted; then `F3` on the text cursor and counted again | the non-text file has one hex window (`hexViewsFor` 1, `viewersFor` 0) and that window carries the "Open it with its application" button; the text file has one text viewer and no hex window | REQ-HEX-004, REQ-HEX-011 |
| AC-005 | `shiftF3OpensHexForAnyFile`: the fixture's pane, first with a text file under the cursor, then with a picture (THUMB's `writePicture`), then with an empty folder (no cursor), then with a folder under the cursor | `Shift+F3` is pressed in each state; the windows are counted; the action's `isEnabled()` is read | the text file and the picture each get a hex window, with no text viewer and no image viewer opened by this key; with no cursor the action reads back disabled and pressing it opens nothing; with a folder under the cursor the action reads back disabled too (the existing-file gate) and pressing it opens no window — no hex window, no viewer | REQ-HEX-005 |
| AC-006 | `theKeysWalkTheRows`: a 4096-byte file (256 rows), the window shown, the table with the keyboard, the cursor on row 0 | Down, Down, Up are pressed and the current row read; then PageDown, PageUp; then Home; then End; then Down past the end and Up past the top | the cursor lands on 0, 1, 2, 1; PageDown moves down by more than one row and PageUp lands back on the same row; Home returns to row 0; End to row 255; past either end the row stays where it was | REQ-HEX-006 |
| AC-007 | `markedRowsCopyAsShown`: a small multi-row file, and a 70 KiB file (more rows than the copy bound); the clipboard set to a sentinel first | rows 0 and 2 are marked through `selectionModel()` and `Ctrl+C` is pressed on the window; then `Shift+Down` extends the marking and `Ctrl+C` again; then the marking is cleared and `Ctrl+C` once more; then select-all is commanded on the 70 KiB file and `Ctrl+C` again, and the note label is read | the clipboard holds exactly rows 0 and 2 rendered as shown, top to bottom, nothing else; after the extend it holds rows 0-3 in order; with nothing marked the sentinel is still there — nothing was copied; on the 70 KiB file the clipboard holds exactly the first 4,096 rendered rows, the note says the copy was cut at the bound, and `pagesLoaded()` shows only the bounded rows' pages were read — not the file's 18 pages | REQ-HEX-007 |
| AC-008 | `theSwitchHandsOverToTheTextViewer`: a hex window on a text file; a second on a non-text file; a third on a file that is also open as an editor with its text changed and unsaved | on the first: Text is chosen by clicking the control (and, from a fresh window, `Shift+F3` is pressed instead); on the second: Text is chosen; on the third: Text is chosen, and `dialogs.questions` is read | in every hand-over a `ViewerWindow` for the same path is shown and the hex window is gone; the text file's viewer holds the text; the non-text file's viewer shows the placeholder (`isText()` false) — what it showed before this SPEC; on the third the fresh viewer is shown, the hex window is gone, the editor is still shown holding its unsaved text, and `dialogs.questions` is empty — the hand-over asked nothing, and the editor's close question is untouched | REQ-HEX-008 |
| AC-009 | `aFileThatCannotBeReadSaysSoAndOffersItsApplication`: a hex window on a missing path; a second on a zero-byte file | the message and the button are looked up by text; the table's rows are counted; a key is pressed and the window is read again; then Esc is pressed on the missing-file window | the missing path shows a could-not-be-read message and the open-with button, and the table is empty; after the key the window is still shown, the message and the button are unchanged and the table still has no rows, and Esc closes the window; the zero-byte file shows no fallback — an empty table, not a refusal | REQ-HEX-009 |
| AC-010 | `theSchemePaintsItAndTheFixedFontSizesIt`: a hex window on a file with printable and non-printable bytes, opened under each of the nine schemes in turn (`TempTheme`) | the `ForegroundRole` of the offset cell, a byte cell and the characters cell is read under each scheme; `font()` is read; one `grab()` is taken | under every scheme the offset cell reads `Theme::muted()` at that moment and the byte and characters cells the palette's text color; the font is the fixed font the viewer uses (same family); the grabbed strip holds more than one distinct color (pixels are painted); the marked row's selection color is not asserted offscreen (§D.4) | REQ-HEX-010 |
| AC-011 | `theHexWindowsCloseWithTheWindow`: a hex window opened from the main window | `MainWindow::close()` is called | it returns true; the hex window is gone; `dialogs.questions` is empty — nothing was asked | REQ-HEX-011 |

## §D.1 Edge Cases

- **AC-001** carries the short last row (only the real bytes, no
  padding) and the placeholder over a zero byte and a high byte.
- **AC-002** carries the seek proof: a far row's shown bytes equal the
  file's bytes — reading little must also mean reading right. It also
  carries the FIFO eviction (read past the cache's 128 pages: the count
  caps, the bound holds), the shrunk file (a far row renders its offset
  with empty byte columns — nothing invented), and select-all plus a
  scrollbar drag (the counters do not move: marking reads nothing,
  a drag reads only its shown pages).
- **AC-006** carries both ends: Down past the last row and Up past the
  first leave the cursor put.
- **AC-007** carries the nothing-marked case (the sentinel survives)
  and the bound case (select-all on more rows than `kMaxCopyRows`
  copies the first 4,096 and the note says so — no whole-file read).
- **AC-008** carries the file already open as an editor with unsaved
  changes: the hand-over runs, asks nothing, and leaves the editor
  shown with its own close question.
- **AC-009** carries the zero-byte file: readable, so an empty table and
  no fallback — and the missing path: the fallback with the button,
  the key's effect pinned (window shown, message and button unchanged,
  table still empty), Esc closes.
- **AC-005** carries the no-cursor state (the action disabled) and the
  folder-under-cursor state: the existing-file gate disables the action
  and pressing it opens nothing — the house's
  `reviewViewOnAFolderOpensNothing` rule, now for `Shift+F3`.

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Critical | AC-002, AC-003 — the laziness is the SPEC's whole point (a whole read on a big file is the failure the brief names), and the window must never change a byte |
| High | AC-001, AC-004, AC-005, AC-006, AC-007, AC-009 — the rows are right, `F3` and `Shift+F3` route, the keys walk, the copy is the view, an unreadable file is answered |
| Medium | AC-008, AC-010, AC-011 — the switch, the scheme's paint, the close cascade |

A Critical or High failure blocks the run phase; a Medium failure may
be reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-HEX-001 | 001 | hex |
| REQ-HEX-002 | 002 | hex |
| REQ-HEX-003 | 003 | hex |
| REQ-HEX-004 | 004 | mainwindow |
| REQ-HEX-005 | 005 | mainwindow |
| REQ-HEX-006 | 006 | hex |
| REQ-HEX-007 | 007 | hex |
| REQ-HEX-008 | 008 | hex |
| REQ-HEX-009 | 009 | hex |
| REQ-HEX-010 | 010 | hex |
| REQ-HEX-011 | 004, 011 | mainwindow |

Every requirement maps to at least one criterion and every criterion
maps to requirements; no criterion is unbacked.

## §D.4 Indirect Verification

- **The painted look** — the selection color of a marked row, the
  alternating-row tint, the exact hues under each scheme — is not judged
  offscreen: AC-010 pins the quiet/text roles through the scheme's own
  tokens and proves pixels are painted once, and one person's look on
  macOS in a light and a dark scheme is recorded in `progress.md` §E.3
  (the house's way with paint,
  `SPEC-EDIT-001/acceptance.md` §D.4).
- **Files beyond the row ceiling** (about 32 GiB) are refused by a guard
  that no test exercises — no such file is made; the guard is read in
  review, and its constant carries the `@MX:NOTE` (plan.md §O). The
  refusal's message names the size — the file is readable, and the
  wording ("too large", not "could not be read") is stated in
  REQ-HEX-009 and plan.md §C, not asserted by a test.
- **Real multi-gigabyte scrolling** is a person's check on a real big
  file, recorded in `progress.md`; the suite's proof is AC-002's count.
- **`Shift+F3` on Windows** (system reservations) and the **share
  question** (whether another program can write or delete a file while
  a hex window holds its read handle — Qt's Windows share mode, not
  probed from this tree) are a person's checks on Windows, recorded in
  `progress.md` (plan.md §L H-10); the slow-medium scroll on a network
  share is recorded with them (plan.md §M).
- **The command line's `view` word on a non-text file** inherits the hex
  branch through `showViewer` without its own test — AC-004 pins the
  `F3` path, and the routing is one function.
- **Performance** — one page read per 256 rows, the cache bounded — is
  architecture stated in `plan.md` §C/§E and bounded by AC-002's count;
  no timing criterion.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §N.
- `test_hex` `Totals: 9 passed, 0 failed, 0 skipped` (new program; 8
  slots + `initTestCase`, the house shape — no `cleanupTestCase`);
  `test_mainwindow` before + 3 (`Totals: 86` on the measured baseline
  of 83; M0's re-measured number + 3 is the gate); `test_viewer`
  unchanged from M0's re-measurement; the suite green
  (`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure
  --timeout 60`, 25 programs on every platform — 24 today + `hex` — and
  26 on Apple).
- `git diff --name-only -- src tests CMakeLists.txt resources` shows
  exactly the files of `plan.md` §N; the frozen-code check of §K is
  empty — `ViewerWindow.{h,cpp}` byte-identical above all.
- Every `@MX` tag of `plan.md` §O is present, and no tag names a line
  that no longer exists.
- The macOS hand checks (the look under a light and a dark scheme; the
  selection color; the scroll of a real big file) and the Windows hand
  checks (`Shift+F3`; the share question of the long-held read handle)
  are recorded in `progress.md` §E.3.

## §D.6 Definition of Done

- [ ] All Critical and High criteria pass; every Medium failure is
      reported in `progress.md` §E with its reason.
- [ ] Totals as in the head of this file: `test_hex` 9, `test_mainwindow`
      before + 3, `test_viewer` unchanged, the suite green.
- [ ] M0's probe answers (`research.md` §10) are written in
      `progress.md`, whatever they were.
- [ ] The hand checks above are recorded.
- [ ] `README.md` rows (sync phase): the `F3` bullet's non-text sentence
      (hex now, the button stays), `Shift+F3` in the keyboard table, the
      hex window named beside the viewer and editor, the test count
      updated.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's Previews row gains "hex viewer".
