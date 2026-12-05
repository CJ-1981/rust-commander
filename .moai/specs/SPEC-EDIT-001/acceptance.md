# SPEC-EDIT-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written on 2026-12-05 in the plan phase; **no criterion
has been run yet.**

Twelve criteria (`spec-workflow.md`: a Tier M SPEC carries at most 16),
verified by twelve new tests, all in `tests/viewer.cpp`. Every test is
named in its criterion's row. All tests run on the offscreen platform:

`QT_QPA_PLATFORM=offscreen ./build/bin/test_viewer`

Before-count, measured 2026-12-05 offscreen (the binary built 15:29
from `main` at `5316d24`) and re-measured unchanged on the revision
session's binaries: `test_viewer` `Totals: 25 passed, 0 failed,
0 skipped` (23 test slots plus QtTest's `initTestCase()` and
`cleanupTestCase()`). The run re-measures before the first edit
(plan.md §J M0) and every total below is judged as **before + 12 new**:
`Totals: 37 passed, 0 failed, 0 skipped` on today's baseline. The
neighbours are unchanged by this SPEC; on the revision session's
binaries (the TABS merge added tests since the first measure) they are
`test_mainwindow` 58 and `test_fileview` 25, re-measured at M0.

Scope check for this SPEC (equals `plan.md` §N; nothing under `src/app`,
`src/panels`, `src/ops`, `src/tools` appears):

`git diff --name-only -- src tests CMakeLists.txt`

"Changed by another program" is produced in a test by writing the open
file from the test — a local helper that opens `QIODevice::WriteOnly |
QIODevice::Truncate` (the shared `writeFile` does not truncate,
`tests/helpers.h:22-26`) — and waiting out the window's 150 ms debounce
with `QTRY_VERIFY_WITH_TIMEOUT` (3 s). "Washed" means an entry of
`editor()->extraSelections()`; a test reads each entry's
`selectionStart()`/`selectionEnd()` and its `format.background()`. The
margin is read through `NumberedTextEdit::lineNumberAreaWidth()` and
`numberColorForLine(int)` — the tests reach the subclass by
`static_cast<NumberedTextEdit *>(window->editor())`, the one seam
plan.md §B names (the constructor is the only maker of `m_text`); its
painted pixels are checked once as a smoke assertion through `grab()`.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `lineNumbersShowInViewAndEdit`: a `code.cpp` of 10 lines, then one of 1000; a window on each in `Mode::View` and, in fresh windows, in `Mode::Edit` | `lineNumberAreaWidth()` is read; the area widget is looked up under the editor; `grab()` is taken and its strip inside the margin width is sampled; the widths of the 10-line and the 1000-line window are compared | in both modes the width is greater than 0 and the area widget exists; the strip holds more than one distinct color (digits painted); the 1000-line window's margin is wider than the 10-line one's; `toPlainText()` and `isModified()` are as before (the numbers changed nothing) | REQ-EDIT-001 |
| AC-002 | `theCursorLinesNumberIsBrighter`: a `code.cpp`, the cursor on line 0 | `numberColorForLine` is read for every line; the cursor is moved to line 2 and the colors are read again; the scheme is switched light/dark with `TempTheme` and the colors read once more under each | the cursor's line is `Theme::accent()` and every other line `Theme::muted()`; after the move, line 2 is the accent one and line 0 is not; under both schemes the two colors are the scheme's own `accent()`/`muted()` at that moment | REQ-EDIT-002 |
| AC-003 | `aFileThatIsNotTextShowsNoNumbersAndNoBar`: a `photo.cpp` holding `text first\0 then not` | a `ViewerWindow` is opened in `Mode::Edit`; the width, the area widget, the watcher child and the bar are looked up; `Ctrl+F` is pressed on the window | `isText()` false; the placeholder text is shown; the margin width is 0 — `setNumbersVisible(false)` went through after the read (plan.md §B), so no area widget is visible; the window has no `QFileSystemWatcher` child; no bar appears on the key | REQ-EDIT-001, REQ-EDIT-011 |
| AC-004 | `findOpensAndEscapeGivesTheKeyboardBack`: a `code.txt` in the viewer and, in a fresh window, in the editor | `Ctrl+F` is pressed; then letters are typed; then Esc; then, in the editor, Esc again after a typed change | in both windows the bar appears and the field has the focus; the letters went into the field; the first Esc closes the bar, asked nothing, and the focus is on the text; the second Esc runs the window's own close — it asks about the change (the editor), exactly as it did before this SPEC | REQ-EDIT-003 |
| AC-005 | `typingHighlightsEveryMatchAndClearingClearsThem`: a file holding `needle` three times — once plain, once as `NEEDLE`, once inside `needles` — plus a literal `a.c` standing beside an `abc`; in a second window, an empty file | `needle` is typed; then `NEEDLE`; then `a.c`; then the field is cleared; then gibberish (`zzzz`) and Return; the washes are read after each step | `needle` washes all three matches at their positions; `NEEDLE` washes the same three (case did not matter); `a.c` washes only the literal `a.c`, never `abc` — the field is plain text; clearing washes none and Return and the buttons move nothing on the emptied field; on the empty file and on the gibberish nothing is washed and Return moves nothing; `toPlainText()` and `isModified()` are unchanged by any of it | REQ-EDIT-004 |
| AC-006 | `nextAndPreviousMoveAndWrap`: a file with three matches of `go`, the cursor at position 0 | Return is pressed four times, the cursor position read after each; then Shift+Return twice; the washes are read at each stop | the cursor walks match 1, 2, 3, then wraps to 1; Shift+Return walks back to 2 and, past the first, to 3; at every stop the washed entry whose span is the cursor's match is washed in the accent color and the others in `Theme::hover()` | REQ-EDIT-005 |
| AC-007 | `caseAndWholeWordsChoicesNarrowTheMatches`: a file holding `Word`, `word` and `wordy` | `word` is typed and the washes read; the case choice is switched on and the washes read; the whole-word choice on top; then case off (whole words still on); then both off | plain: all three; case on: `word` and the `word` inside `wordy`, not `Word`; both on: `word` only; whole words only: `Word` and `word`, not `wordy`; both off: all three again; the choices hold while further letters are typed | REQ-EDIT-006 |
| AC-008 | `replaceKeepsTheEncodingAndTheEndings`: a `code.txt` of `a go\nb go\nc\n` opened in the editor; a Latin-1 + `\r\n` twin pair written as `tests/viewer.cpp:762-788` holds; the viewer's bar opened on another file | `go` is searched; Replace with `went` (the first match changes, the cursor steps to the second); Replace All; the modified flag is read; the file is saved; the Latin-1 pair gets the same Replace All and both are saved; the viewer's bar is inspected | after Replace: one `went`, the cursor on the second `go`; after Replace All: all matches changed and one Ctrl+Z restores the whole original text (one undo step); `isModified()` true after replacing; the saved bytes are `a went\nb went\nc\n` with the file's own endings, and the Latin-1 pair keeps its `\xE9` and its `\r\n` with no `\xEF` introduced; the viewer's bar has no replace field and no replace buttons | REQ-EDIT-007 |
| AC-009 | `aFileChangedOutsideReloadsAndKeepsThePlace`: a 3-line file in the editor, nothing modified, the cursor on line 1; the same in the viewer | the file is rewritten outside to a 5-line text and the debounce is waited out; then rewritten outside to a single line, the cursor having been left on line 2 | the new text is shown in both windows; no question was asked (`dialogs.questions` empty); `isModified()` false; the cursor is on line 1 as before; after the clamp rewrite the cursor is on the file's last (only) line | REQ-EDIT-008 |
| AC-010 | `aChangeOutsideAsksWhenThereAreUnsavedChanges`: a file in the editor with a typed change; the scripted answers set per step | the file is rewritten outside and the debounce is waited out three times — with the answer Yes, then No, then Cancel; then two rewrites land inside one debounce window and the question is answered Yes | Yes: the new text is shown, `isModified()` false, one question was asked; No: the user's text is still shown, `isModified()` still true, one question; Cancel: the user's text stands, one question, and no further question arrives for this same change while nothing else changes; the burst: one question for both rewrites, and the newest text is what shows | REQ-EDIT-009 |
| AC-011 | `theWindowsOwnSaveAsksNothing`: the editor with a typed change, in three windows — on a plain `\n` file, on a `\r\n` file, on a Latin-1 file | `save()` runs in each and the debounce is waited out; the text, the flag, the undo stack and the questions are read; then the same content is written outside again in each and the wait is repeated | no question was asked after any wait; the text is the saved text and nothing was replaced behind it — one Ctrl+Z after the save still undoes the typed change (the reload machinery cleared no undo history); `isModified()` false; the bytes on disk are the ones `save()` wrote — the `\r\n` file keeps its endings, the Latin-1 file keeps its `\xE9` with no `\xEF`; the outside rewrite of the same bytes asks nothing either | REQ-EDIT-010 |
| AC-012 | `theViewerProtectionsHold`: a `code.cpp` in the editor, the bar open with `int` washing matches, numbers on | `toPlainText()` and `isModified()` are read; `x` is inserted at position 5 and the file saved (`onDisk()` read); the file is then rewritten outside with new C++ text and the wait is repeated; a colored range of line 0 and the washes are read | `toPlainText()` is the decoded file text and `isModified()` false before any edit; the saved bytes equal the content with `x` inserted (the `int ax;` pattern); after the reload the highlighter still colours (line 0 has a keyword-colored range) and the washes match the new text (gone when nothing matches); through all of it the text and the flag behave as `SPEC-VIEW-001` left them | REQ-EDIT-008, REQ-EDIT-011 |

## §D.1 Edge Cases

- **AC-005** carries the empty ends: an empty document and a query that
  matches nothing leave no wash and make the move buttons do nothing
  (no crash, no cursor jump); the emptied field does the same; and a
  query of regex characters (`a.c`) washes only its literal letters —
  the field is plain text, and a query cannot span a line ending
  anyway (single-line field, `\n`-normalized document).
- **AC-006** pins both wraps: forward past the last match and backward
  past the first. No match counter exists to be pinned — excluded in
  `spec.md` §G.
- **AC-008** carries the replacement-contains-query case (`go` ->
  `gogo` replaces exactly the two original matches, once each) and the
  one-undo-step property of Replace All; replace is reachable only in
  the editor — the viewer (read-only) has no replace row to press.
- **AC-009** carries the clamp: a shorter file pins the cursor to the
  new last line; and the viewer (read-only) reloads without a question
  exactly as the editor does.
- **AC-010** carries the keep answers and the once-per-change rule:
  the question is asked again for the *next* outside change, not for
  the same one twice; and two rewrites inside one debounce window are
  one question, about the newest bytes.
- **AC-011** carries the window's-own-save edge in all three shapes:
  plain `\n`, `\r\n` and Latin-1 — after each save the watcher's
  decision is a no-op (the would-save compare of plan.md §D step 2),
  the undo stack survives, and no question is asked.
- **AC-003** is the non-text edge of the whole SPEC: no numbers, no
  bar, no watcher, placeholder as today.

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Critical | AC-008, AC-010, AC-011, AC-012 — replacing and reloading must not lose or corrupt the user's text or the file's bytes |
| High | AC-004, AC-005, AC-006, AC-009 — the bar opens, matches stand out, moves wrap, a changed file arrives |
| Medium | AC-001, AC-002, AC-003, AC-007 — the numbers, their brightness, the non-text guards, the two search choices |

A Critical or High failure blocks the run phase; a Medium failure may
be reported and carried to the review with the reason written in
`progress.md` §E.

## §D.3 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-EDIT-001 | 001, 003 | viewer |
| REQ-EDIT-002 | 002 | viewer |
| REQ-EDIT-003 | 004 | viewer |
| REQ-EDIT-004 | 005 | viewer |
| REQ-EDIT-005 | 006 | viewer |
| REQ-EDIT-006 | 007 | viewer |
| REQ-EDIT-007 | 008 | viewer |
| REQ-EDIT-008 | 009, 012 | viewer |
| REQ-EDIT-009 | 010 | viewer |
| REQ-EDIT-010 | 011 | viewer |
| REQ-EDIT-011 | 003, 012 | viewer |

Every requirement maps to at least one criterion and every criterion
maps to requirements; no criterion is unbacked.

## §D.4 Indirect Verification

- **The painted look** of the margin and the washes (the hues, the
  right-alignment of the digits, the wash behind the text) is not
  judged offscreen: AC-001's grab proves pixels are painted, AC-002 and
  AC-006 pin the colors through the scheme's own tokens, and one person's
  look on macOS in a light and a dark scheme is recorded in
  `progress.md` §E.3, the house's way with paint
  (`SPEC-VIEW-001/acceptance.md` §D.4).
- **Scroll position after a reload**: the cursor's line is restored
  (AC-009) and the widget brings the cursor into view as it does on any
  cursor move; the exact scroll offset of a taller new file is not
  pinned.
- **Deletion of the watched file** is out of scope (`spec.md` §G); the
  handler's guard (keep the text, ask nothing) is read in review, not
  tested.
- **A change arriving while the reload question is open**: production
  `Dialogs::ask` runs a modal `QMessageBox::exec()` that pumps events,
  so the handler carries a re-entrancy guard (plan.md §D step 4) —
  read in review, not tested; offscreen the scripted dialogs answer
  synchronously, so AC-010 pins what the tests can reach: two changes
  inside one debounce window collapse into one question about the
  newest bytes, and a change after the answer is asked again.
- **The replace-by-rename watch drop** (H-2): the handler re-adds the
  path after every handled change; the drop itself is probed at M0 and
  else becomes a macOS hand check.
- **`Ctrl+F` not leaking to the main window** is implied by AC-004
  passing inside the viewer window; the main window's own Filter key is
  `test_mainwindow`'s ground, unchanged.
- **Performance**: the washes run only while the bar is open and cost
  one find pass per keystroke; the 10,000-line figure of
  `SPEC-VIEW-001` (70 ms) bounds the order of magnitude. No criterion;
  a slow file is a review finding, not a gate.

## §D.5 Quality Gate

- Clean build, no new compiler warnings in the files of `plan.md` §N.
- `test_viewer` before + 12 (`Totals: 37 passed, 0 failed, 0 skipped`
  on the measured baseline of 25), all other programs unchanged from
  M0's re-measurement; the suite green
  (`RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure
  --timeout 60`, 18 programs).
- `test_viewer` run three times in a row without a failure (it has
  timed waits: the debounce).
- `git diff -- src/viewer/ViewerWindow.cpp | grep '^-[^-]'` shows
  exactly the one constructor line; `grep 'ViewerWindow::save'` on the
  same diff prints nothing (`save()` untouched).
- `git diff -- CMakeLists.txt | grep '^-[^-]'` prints nothing (two
  added lines only).
- Every `@MX` tag of `plan.md` §O is present, and no tag names a line
  that no longer exists.

## §D.6 Definition of Done

- [ ] All Critical and High criteria pass; every Medium failure is
      reported in `progress.md` §E with its reason.
- [ ] Totals are before + 12 as in the head of this file; the suite is
      green (18 programs).
- [ ] M0's probe answers (research.md §8) are written in
      `progress.md`, whatever they were.
- [ ] The macOS hand checks (margin and bar in a light and a dark
      scheme; the rename-save case of H-2 if it could not be probed
      offscreen) are recorded.
- [ ] `README.md` rows (sync phase): the find key, the numbers and the
      reload join the `F3`/`F4` bullet; the test count updated.
- [ ] The roadmap's "In progress" row is closed when the SPEC is
      committed, and the gap table's "Markdown and text editor" row
      gains "Line numbers, find and replace, reload on external change".
