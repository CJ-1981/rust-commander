# SPEC-EDIT-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` (the roadmap's M holds;
re-judged here): six files change or are created in the run (§N), the
rough size is about 450 product lines and 420 test lines — inside M's
bands (5-15 files, 300-1000 LOC); Tier S is exceeded by file count and
size together. Requirements 11 and acceptance criteria 12 against M's
ceiling of 16/16. Route A (main-direct, late-branch: nothing created at
plan time). Development mode: `tdd` (`quality.yaml`
`constitution.development_mode`), RED -> GREEN -> REFACTOR, requirement
by requirement.

Line numbers are those of `main` at `5316d24` (the merge of
SPEC-OPS-002), read on 2026-12-05; the working tree is clean under
`src/` and `tests/`. **They are re-read at the start of the run** — see
§0. Every citation was read in the source this session; what rests on Qt
documentation or memory is marked "Qt fact" in `research.md` §8 and is
probed at M0 before any edit.

## §0 Precondition: which `main`, and the SPECs in flight

- **`SPEC-THUMB-001`** (running, `WT-thumb-images`, `research.md` §7):
  no `depends_on`, for two reasons read from the tree, not assumed.
  First, the brief's own dependency, `SPEC-VIEW-001`, is merged and
  complete — satisfied by history, as the roadmap's row concedes.
  Second, THUMB reworks the F3/F4 path by branching
  `MainWindow::showViewer` for images (its `MainWindow.cpp:929-932`,
  read on `WT-thumb-images`) and reworks the panes for thumbnails —
  but `MainWindow.cpp` and `PaneWidget.cpp` are not files this SPEC
  modifies, so there is no line-level overlap:
  `ViewerWindow.{h,cpp}`, `Theme.{h,cpp}` and `tests/viewer.cpp` are
  all absent from `git diff main...WT-thumb-images` (verified by
  reading the branch). The one shared file is `CMakeLists.txt`, and
  only as adjacent lines: THUMB inserts
  `src/viewer/ImageViewerWindow.{h,cpp}` in the alphabetical gap
  between `Highlighter.h` (`:63`) and `ViewerWindow.cpp` (`:64`) on
  today's `main` — the same gap this SPEC's two lines use. A shared
  insertion point is a merge-order note (resolved textually by whoever
  merges second), not a build or semantic dependency. The run may
  start before or after THUMB merges; if THUMB lands first, the gap
  sits after its `ImageViewerWindow.h`; the run re-reads every cited
  line of §H first either way, and a landed THUMB brings two test
  programs of its own (`imageviewer`, `thumbnails`) that M0's suite
  count takes in.
- **`SPEC-HEX-001`** (not planned): nothing shared; the door stays open
  (`spec.md` §G; this plan adds no branch and no mode).
- `SPEC-UNDO-001` and the four other plans live in this checkout: none
  touches `src/viewer` or `tests/viewer.cpp`.
- Before M0: the roadmap's "In progress" row for this SPEC exists
  (added 2026-12-05); `git status --porcelain` shows no `src/` or
  `tests/` entry; the §I baselines are re-measured on the run's `main`.

## §A Context

See `spec.md` §A-§B and `research.md`. Two additions to the window: one
small widget class (the text edit with the number margin) and one bar
(the search row), plus the watcher and the reload rules inside
`ViewerWindow`. Nothing in `MainWindow`, the panes, `Settings`,
`Dialogs`, `Highlighter` or the non-text branch changes; `save()` and
`decode()` are called, never modified.

## §B Decision 1 (most likely to change): the gutter is a `QPlainTextEdit` subclass

```cpp
class NumberedTextEdit : public QPlainTextEdit {   // src/viewer/NumberedTextEdit.h
public:
    explicit NumberedTextEdit(QWidget *parent = nullptr);
    int lineNumberAreaWidth() const;               // the margin's width, in pixels
    void setNumbersVisible(bool on);               // off for a file that is not text: area hidden, width 0
    QColor numberColorForLine(int blockNumber) const;  // accent on the cursor's line, muted elsewhere
protected:
    void resizeEvent(QResizeEvent *event) override;
    // (private) the area widget, blockCountChanged/updateRequest wiring,
    // and the area's paintEvent: numbers from 1, one per line, right-aligned
};
```

- This is the shape of Qt's own Code Editor example (**Qt fact**, probed
  at M0 — research.md §8-1): a child widget over the viewport's left
  edge, moved and sized in `resizeEvent`, its width grown when the line
  count gains a digit (`blockCountChanged`), repainted on
  `updateRequest`. All of it is inside the subclass; `ViewerWindow`
  only constructs `new NumberedTextEdit` where `:73` said
  `new QPlainTextEdit` — `m_text` stays declared `QPlainTextEdit *`
  (`ViewerWindow.h:54`), `editor()` keeps its type, nothing else in the
  window notices.
- **The margin and a file that is not text.** The widget is built
  before the window knows whether the file is text — the swap sits at
  `ViewerWindow.cpp:73`, the read at `:95-98` — so visibility is a
  switch, not a construction choice: after the read, beside
  `setReadOnly` (`:124`), the constructor calls
  `setNumbersVisible(m_isText)`. Off, the area widget is hidden and
  `lineNumberAreaWidth()` returns 0 — no numbers for the placeholder
  and no reserved gutter (REQ-EDIT-001's last clause). The constructor
  keeps a `NumberedTextEdit *` local beside the `QPlainTextEdit *`
  member for that call; the tests reach the subclass by
  `static_cast<NumberedTextEdit *>(window->editor())` — the
  constructor is the only maker of `m_text`, so the cast cannot miss.
- **Wrapped lines.** Wrap is on by default in the viewer
  (`ViewerWindow.cpp:83`), so one logical line often spans several
  visual rows: the margin numbers each block once, at its first visual
  row, right-aligned there — one number per logical line is the stated
  behavior (the Code Editor shape, which does the same).
- The colors are read at paint time (`Theme::muted()` /
  `Theme::accent()`); nothing stores them, so a scheme change shows on
  the next repaint. Different from the highlighter's copied-once colors
  on purpose: the margin repaints constantly anyway.
- `numberColorForLine` is the tests' seam for "the cursor's line
  brighter" without pinning pixels; the painted pixels are checked once
  as a smoke assertion (the strip is not uniform), and the margin's look
  is a person's check on macOS, recorded in `progress.md` (the house's
  way with paint, `SPEC-VIEW-001/acceptance.md` §D.4).

Rejected: painting numbers inside `ViewerWindow` with an event filter on
the viewport (the same code with more plumbing and no home for the
paint); a separate side widget scrolled in step with the text edit
(two scroll bars to keep honest, for no gain); turning the margin off
for short files (a mode nobody asked for).

## §C Decision 2: the find bar, and the seams the tests hold

**The bar** is a hidden row widget of the window's layout, objectName
`findBar`: a `QLineEdit` (`findField`), a previous and a next
`QToolButton`, checkable `QToolButton`s for the two choices
(`findCase`, `findWords`), and — in the editor only — a replace field
(`findReplace`) with Replace and Replace All buttons. It sits directly
under the text edit, above the wrap/note row (`ViewerWindow.cpp:79-92`
is the row pattern); shown and hidden, never `exec()`ed. The widgets
are standard and are styled by the app-wide sheet that already styles
`QLineEdit` (`Theme.cpp:166-168`); no new style-sheet block is added —
the look is a person's check on macOS, recorded in `progress.md`.

**The mechanics**: every match wash is one
`QPlainTextEdit::ExtraSelection` whose cursor covers the match and whose
format carries `Theme::hover()` as background — the token that already
means "a faint wash" (`Theme.h:51-52`); the match the cursor stands on
is the one whose cursor is the found cursor, washed in `Theme::accent()`
instead. Moves use `QTextDocument::find(text, from, flags)` —
`FindCaseSensitively` and `FindWholeWords` added by the two choices —
and wrap by restarting from the document's start (or end, backward) when
the search from the cursor returns a null cursor (**Qt fact**,
research.md §8-3). A query cannot span a line ending: the field is a
single-line `QLineEdit` and the document holds `\n`-normalized text, so
no match — and no replacement — ever straddles one. Regex characters
typed into the field are plain characters: `QTextDocument::find` with
no regex flag takes them literally (`a.c` matches the letters `a.c`,
never `abc`); AC-005 pins it. The washes are recomputed on every keystroke and
after every document edit while the bar is open, and cleared when the
field empties. Replace edits through `QTextCursor::insertText` — the
modified flag and `save()` follow the document, REQ-EDIT-007's whole
point. Replace All computes every match range first and replaces from
the last to the first (a replacement that contains the query cannot
re-match; one `beginEditBlock`/`endEditBlock`, so Ctrl+Z undoes it as
one step).

**The seams the tests hold**: the bar and its children are reached by
`findChild` on their object names; the washes are read back through
`editor()->extraSelections()` (each `ExtraSelection`'s cursor gives
`selectionStart()`, its format the wash color — **Qt fact** §8-2 that
the list reads back); the moves are asserted through
`editor()->textCursor().position()`.

**The key**: the find action is an inline `QAction` with
`QKeySequence::Find` (`Ctrl+F`), `addAction`ed beside Save
(`ViewerWindow.cpp:133-136` is the pattern). Inside this window it is
free: the main window's own `Ctrl+F` (Filter, `MainWindow.cpp:405`)
belongs to that window's shortcut context and cannot fire while the
viewer has the keyboard (**Qt fact** §8-5; AC-004 is the loud
confirmation).

**Esc**: the field takes Esc in its own `keyPressEvent` — clear-free,
close the bar, focus the text — the exact shape of
`CommandLine.cpp:85-89`, whose offscreen behaviour the passing
`test_commandline` already proves; the window's close-on-Esc
(`ViewerWindow.cpp:210-217`) keeps working whenever the text has the
keyboard. AC-004 pins both halves.

Rejected: `QTextEdit::find`-only (it moves the cursor but gives no list
to wash); a `QDialog` (house rule: nothing `exec()`ed in a testable
path); putting the bar in the wrap/note row (it would steal the note's
space and exist in the viewer too).

## §D Decision 3: the reload rules, and the 150 ms debounce

The window holds a `QFileSystemWatcher` on `m_path` — created and
`addPath`ed in the constructor only when `m_isText` — and a single-shot
150 ms timer between `fileChanged` and any decision (the house
debounce: "changes come in bursts", `PaneWidget.h:352`; the constant
`PaneWidget.cpp:129`, the wiring `:230-235`; this window repeats the
constant for itself rather than reaching into `PaneWidget`). When the
timer fires, the handler is:

1. Re-read the file and decode it exactly as at open (`decode()`,
   `ViewerWindow.cpp:41-54`; the `\r\n` sniff of `:101-103`). If it can
   no longer be opened, keep the text shown and stop — no question, no
   placeholder (deletion is out of scope, `spec.md` §G).
2. Compare in **one direction only**: the bytes the window would save
   for the text it shows now, against the file's bytes just read.
   Build the would-save bytes through the same rules `save()` applies —
   the encoding switch as the members stand, including its UTF-8
   fallback for a character the encoding cannot hold, computed without
   mutating anything (`ViewerWindow.cpp:154-165`), then the remembered
   line ending restored (`:167-169`) — and compare those bytes with the
   file's. Equal: nothing to do — **this is the path the window's own
   `save()` takes** (REQ-EDIT-010: save writes, the watcher fires, the
   bytes on disk are the ones the window left; its own save is never
   treated as an outside change, asks nothing, and clears no undo
   history). The direction is the point: `decode()` does no
   end-of-line conversion (`:41-54`), so a CRLF file decodes to a
   QString still holding `\r\n` while the document holds `\n` —
   `save()`'s own `bytes.replace("\n", "\r\n")` (`:167-169`) is the
   proof the document never carries `\r\n`, for it would double every
   `\r` if it did. A decoded-versus-shown equality therefore never
   holds for a CRLF file, and the window's own save would take step 3,
   reset the document and wipe its own undo stack on exactly the files
   where endings matter. Comparing save-side bytes against file bytes
   is encoding- and ending-faithful in one step: an outside change of
   the text, of the encoding or of the line endings all fail the
   compare and reload.
3. If the text has no unsaved change (`isModified()` false): `setPlainText`
   the new text, clear the modified flag (the constructor's own order:
   `:125`), put the cursor on the line it stood on — the block number
   recorded before the swap, clamped to the new last line — and let the
   highlighter recolour (it is a child of the document and survives
   `setPlainText`; nothing is re-attached).
4. Otherwise ask through the `Dialogs` the window holds: Yes loads the
   new version (step 3), No and Cancel keep the user's text and the
   flag, and a later change asks again (REQ-EDIT-009's last clause
   covers both answers). **[NEEDS CLARIFICATION: the reload question's
   No and Cancel are one answer, not two]** — recommended default:
   both keep the text and both re-ask on the next change (the vacuous
   pair stated plainly); alternative for the owner: Cancel also
   silences re-asking until the window closes, so the question that
   can end in destroyed work carries a real "leave me alone" answer.
   Deciding it costs one branch in the handler and one test either
   way; the production `Dialogs::ask` renders both answers
   (`QMessageBox::exec()`, Esc mapped to Cancel, `Dialogs.cpp:47-73`),
   so the difference is user-visible whichever way it goes.
   Re-entrancy: `QMessageBox::exec()` pumps events, so a `fileChanged`
   can arrive while the question is open — the handler guards itself:
   a change seen while the question is up marks the decision stale and
   re-arms the 150 ms timer once the modal returns, and the next
   decision is a fresh one (REQ-EDIT-009's once-per-change guarantee).
   Offscreen the scripted dialogs answer synchronously, so what the
   tests pin is the collapse of two changes inside one debounce window
   into a single question about the newest bytes (AC-010); the
   mid-modal delivery itself is a code-read item
   (`acceptance.md` §D.4).
5. In every case that touched the file: if the path fell out of the
   watcher (`files()`), `addPath` it again — editors that save by
   replace-and-rename drop the watch (**Qt fact** §8-4), and the
   window's own `save()` (truncate in place, `:171`) does not, but the
   handler re-adds unconditionally so both are covered. `save()` itself
   re-adds nothing: step 2 absorbs its change.

"Same place in the text" is the cursor's line, not the scroll offset —
the brief's words; the scroll follows the cursor (`ensureCursorVisible`
is what the widget does on a cursor move). Accepted and stated.

Rejected: a mtime/size cache instead of decode-and-compare (two sources
of truth, and the compare is cheap); reloading without the debounce
(editors that truncate-then-write would raise two questions); asking
even when unmodified (the brief: ask "when there are unsaved changes").

## §E Decision 4 [NEEDS CLARIFICATION: always-on line numbers]

**Recommended: always on for text files, no setting** (REQ-EDIT-001).
Reasons: the brief's own words ("always on for text files, with no
setting" as the recommended default of the roadmap's note);
`SPEC-VIEW-001` excluded numbers for exactly this reason and this SPEC
is the one that takes them on; a margin of a few tens of pixels costs
nothing on either platform; and every editor this app's users know
shows numbers by default. The alternative for the owner: a setting
beside `folderTree` (`Settings.h:61`) with a default of on — one
more key, one more row in a future settings dialog, and one more test.
The tests read nothing from `Settings`, but the owner's choice changes
one constructor line **and the requirement text with it** — REQ-EDIT-001's
"always and with no setting deciding it" (`spec.md` §C) and AC-001's
expectations carry the same default, so an overrule rewrites both.

## §F Decision 5 [NEEDS CLARIFICATION: regular expressions out]

**Recommended: plain text only** (REQ-EDIT-004/006). Reasons: the brief
names regex as "an alternative to decide"; the app's one regex find
lives in the file-search tool (`Search files`, `README.md:115`), where
the user asked for regex by reaching for a search tool; a regex toggle
doubles the bar's states and its test matrix; and a mis-typed pattern
needs an error surface this bar does not want. The alternative for the
owner: a third checkable button (`findRegex`) whose pattern is matched
with `QRegularExpression` and whose washes use `matchFor` cursors —
contained in Decision 2's seams, one more milestone. Out of scope here
(`spec.md` §G) unless the owner says otherwise at the plan review.

## §G Decision 6: colors and placement, decided small

- Washes: every match `Theme::hover()`, the current match
  `Theme::accent()` (both read at paint time; contrast against `base`
  is what those tokens are for). Asserted by seam (cursors), looked at
  once on macOS — the house's split between test and eye.
- The bar sits under the text, above the wrap/note row; the wrap/note
  row stays last. Under is where the eye already goes for the command
  line; above the text would push the file down on open.
- The find key is `Ctrl+F` (`QKeySequence::Find`), standard and free in
  this window (§C).

## §H File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/viewer/NumberedTextEdit.h` [ADD] | — | the subclass of §B: `lineNumberAreaWidth()`, `setNumbersVisible(bool)`, `numberColorForLine(int)`, the area widget and its paint, the wiring; no `Q_OBJECT` needed (no signals of its own) |
| `src/viewer/NumberedTextEdit.cpp` [ADD] | — | the margin: numbers from 1, right-aligned, `muted()`/`accent()` at paint time, width from the digit count of `blockCount()`; `setNumbersVisible(false)` hides the area and zeroes the width |
| `src/viewer/ViewerWindow.h` [MODIFY] | members `:51-58` | forward-declare the new pieces; `m_text` stays `QPlainTextEdit *`; add the bar's members (`m_findBar`, field, choices, replace row), `m_watcher`, `m_changeTimer`, the handler and the wash-recompute slots |
| `src/viewer/ViewerWindow.cpp` [MODIFY] | `:73` | `new NumberedTextEdit`, kept in a `NumberedTextEdit *` local that `m_text` is pointed at (include added) |
| | between `:77` (`layout->addWidget(m_text, 1)`) and the row block `:79-92` | the bar row (hidden), built once; shown by the find action — under the text edit, above the wrap/note row (§C, §G) |
| | beside `setReadOnly` (`:124`) | `setNumbersVisible(m_isText)` through the local — no numbers for a file that is not text (§B) |
| | beside `:133-136` | the find action, `QKeySequence::Find` |
| | inside `if (m_isText)` | the watcher + timer + connect, after the highlighter call `:107` |
| | new | the reload handler of §D and the wash recomputation |
| `CMakeLists.txt` [MODIFY] | `:63-64` | the two `NumberedTextEdit` lines inserted between `Highlighter.h` (`:63`) and `ViewerWindow.cpp` (`:64`), alphabetical inside the viewer block; additive only, nothing moved |
| `tests/viewer.cpp` [MODIFY] | slots `:111-141` | twelve new slots (§I) and the local helpers (the truncating rewriter of §L H-1, a find-bar opener) |

Not modified: `ViewerWindow::save()`, `decode()`, the non-text branch,
`Highlighter.{h,cpp}`, `Theme.{h,cpp}`, `MainWindow`, the panes,
`Settings`, `Dialogs`, any other test program, `resources/`,
`README.md` (sync phase).

## §I The tests (RED -> GREEN) and the expected totals

Twelve new slots in `tests/viewer.cpp`, in the fixture the program has
(`Fixture` `:24-43`, `ScriptedDialogs` `tests/helpers.h:90-132`). The
bar is driven through `findChild` on the object names of §C; keys
through `QTest::keyClick` (the Esc tests' pattern, `:143-168`); the
outside change is produced by writing the file the window has open —
through a local helper that opens `WriteOnly | Truncate` (§L H-1) —
and waiting out the 150 ms debounce with `QTRY_VERIFY_WITH_TIMEOUT`
(3 s), the offscreen way the watcher tests of the panes wait
(`tests/panewidget.cpp`).

| M | AC | Slot (viewer) |
|---|---|---|
| M1 | AC-001 | `lineNumbersShowInViewAndEdit` — a `code.cpp` in `Mode::View` and one in `Mode::Edit`: `lineNumberAreaWidth() > 0`, the area widget exists, `grab()`'s strip in the margin is not one uniform color, and a 10-line and a 1000-line document give the wider margin the thousand-line file needs |
| M1 | AC-002 | `theCursorLinesNumberIsBrighter` — `numberColorForLine(cursor block)` is `Theme::accent()`, the others `Theme::muted()`; the cursor moved to another line, the accent follows |
| M1 | AC-003 | `aFileThatIsNotTextShowsNoNumbersAndNoBar` — the `photo.cpp` zero-byte pattern (`:791-807`): placeholder shown, `lineNumberAreaWidth() == 0` (or no area widget), no `QFileSystemWatcher` child, `Ctrl+F` opens no bar |
| M2 | AC-004 | `findOpensAndEscapeGivesTheKeyboardBack` — `Ctrl+F` opens the bar in the viewer and in the editor, the field has the focus; typing goes into the field; Esc closes the bar, runs nothing, the focus is on the text; Esc again closes the window (the second ask only when the editor has changes) |
| M2 | AC-005 | `typingHighlightsEveryMatchAndClearingClearsThem` — a file with `needle` three times in one case, mixed case and inside a word, plus a literal `a.c` standing beside an `abc`: typing `needle` washes all three (positions read from `extraSelections()`); `NEEDLE` the same (insensitive default); `a.c` washes only the literal `a.c`, never `abc` (regex characters are plain text); clearing the field leaves none and Return and the buttons do nothing on the emptied field; an empty document and a gibberish query wash none and the buttons do nothing |
| M2 | AC-006 | `nextAndPreviousMoveAndWrap` — three matches, the cursor at the top: Return walks 1st, 2nd, 3rd, then wraps to the 1st; Shift+Return walks back past the 1st to the 3rd; the washed selection whose cursor is the text cursor is the current one and it is washed in the accent, the others in `hover()` |
| M2 | AC-007 | `caseAndWholeWordsChoicesNarrowTheMatches` — a text with `Word`, `word` and `wordy`: `word` washes all three; the case choice on leaves `word` and the `word` inside `wordy`, not `Word`; whole words on (case off) leaves `Word` and `word`, not `wordy`; both on leaves `word` only; both off returns all three; the choices survive a later keystroke |
| M3 | AC-008 | `replaceKeepsTheEncodingAndTheEndings` — the editor: Replace changes the current match and steps on; Replace All changes every match in one undo step (Ctrl+Z once restores the whole text); the modified flag is set; `save()` writes the bytes expected with the file's `\r\n` endings; the Latin-1 + CRLF edge (`aHighlightedFileSavesTheSameBytes` `:762-788`'s pattern): the `\xE9` kept, no `\xEF`; the viewer's bar has no `findReplace` and no replace buttons; a replacement that contains the query replaces exactly the original matches |
| M4 | AC-009 | `aFileChangedOutsideReloadsAndKeepsThePlace` — the editor, nothing modified, the cursor on line 1 of 3: the file rewritten outside (new text, 5 lines); the window shows the new text, the cursor is still on line 1, nothing was asked, `isModified()` false; the clamp: a rewrite to 1 line puts the cursor on that last line; the same in the viewer |
| M4 | AC-010 | `aChangeOutsideAsksWhenThereAreUnsavedChanges` — the editor with a typed change: the file rewritten outside; the question arrives (one, scripted); Yes loads the new text and clears the flag; again with No — the user's text stays, the flag stays true; again with Cancel — the text stays and no second question for the same change; then two rewrites land inside one debounce window — one question, about the newest text |
| M4 | AC-011 | `theWindowsOwnSaveAsksNothing` — the editor with a typed change, three windows on a plain `\n` file, a `\r\n` file and a Latin-1 file: `save()` in each, the events waited out; no question asked, the text the save wrote and nothing replaced behind it, `isModified()` false, one Ctrl+Z still undoes the typed change after the save (no cleared undo history); the disk bytes are `save()`'s — the `\r\n` endings kept, the Latin-1 `\xE9` kept with no `\xEF`; the same content written outside after the save raises nothing either |
| M5 | AC-012 | `theViewerProtectionsHold` — a `code.cpp` in the editor, bar open with a query washing matches, numbers on: `toPlainText()` is the decoded file text and `isModified()` is false; an insert of `x` at position 5 saves the bytes expected (the `int ax;` pattern of `:727-760`); a reload outside keeps the highlighter working (a keyword-colored range on line 0 after it); the washes recomputed for the new text (or gone when the query no longer matches) |

Baselines, measured 2026-12-05 offscreen (first on the `build/bin`
binaries built 15:29 from `main` at `5316d24`; re-measured on the
revision session's binaries after the TABS merge — the viewer
unchanged, the neighbours moved; QtTest's `Totals` counts the two
implicit case functions beyond the slots, the arithmetic
`SPEC-OPS-001` first recorded by measurement):

- `test_viewer`: **`Totals: 25 passed, 0 failed, 0 skipped`** (23
  slots, `:111-141`), unchanged on the re-measure. **After: 35 slots
  -> `Totals: 37 passed, 0 failed, 0 skipped`.** The delta +12 is the
  claim; the absolute is re-measured at M0.
- Unchanged by this SPEC, re-measured at M0: `test_mainwindow` 58,
  `test_fileview` 25 (today's binaries; the first snapshot's 52 and 18
  predate the TABS merge's new tests). No other program touches these
  files.
- Suite: **18 programs** on today's `main` (`CMakeLists.txt:149-151`;
  the roadmap's 17 is stale since OPS-002 merged; a landed THUMB-001
  adds its `imageviewer` and `thumbnails` programs before the count
  M0 takes).

RED per slot: written against the new API; M1's slots fail first on the
compile error (no `NumberedTextEdit`), then a stub with a zero-width
margin and plain `muted()` colors records the failing assertions;
`aFileThatIsNotTextShowsNoNumbersAndNoBar`'s negatives hold before the
wiring exists — its RED is the compile error, and its positive
placeholder assertion is written with it (the `anUnknownTypeHasNoColoredRanges`
pattern of `SPEC-VIEW-001`). M2's slots fail on the missing bar; M3's
on the missing replace row; M4's on `QTRY` timeouts with no reload
happening; AC-012's RED is M1-M4's wiring missing piece by piece, so
its slot is written last and fails on the first missing protection.
GREEN per §H.

## §J Milestones

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit: on the run's `main`, re-read every cited line of §H; the offscreen probes of research.md §8 — the margin painting and grab (1), `extraSelections` read-back (2), find flags and wrap (3), the file watcher's in-place rewrite and the replace-by-rename re-arm (4); re-measure the §I baselines | §H lines and §I totals confirmed or corrected; the probe answers written into `progress.md` §E.2 |
| M1 | `NumberedTextEdit`, the constructor swap, AC-001..003 | 3 viewer slots green (Totals 28) |
| M2 | The find bar, the washes, the moves, the two choices, the key and the Esc order, AC-004..007 | 4 viewer slots green (Totals 32) |
| M3 | The replace row, Replace and Replace All, AC-008 | 1 viewer slot green (Totals 33) |
| M4 | The watcher, the debounce, the reload handler, the question, the re-arm, AC-009..011 | 3 viewer slots green (Totals 36) |
| M5 | AC-012, the full suite, the counts of §I, the scope and frozen-code checks (§K), the macOS hand checks recorded | `progress.md` §E |

Each milestone is RED -> GREEN -> REFACTOR on the requirements it
carries; no milestone starts before the previous one is green.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Viewer | `QT_QPA_PLATFORM=offscreen ./build/bin/test_viewer 2>&1 \| grep Totals` | `37 passed, 0 failed, 0 skipped` (25 + 12; re-measured at M0) |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 60` | `0 tests failed` out of 18 |
| Neighbours | `test_mainwindow`, `test_fileview` | 58 and 25 as measured today, or M0's numbers, unchanged by this SPEC |
| Scope | `git diff --name-only -- src tests CMakeLists.txt` | exactly the files of §N |
| Frozen code | `git diff --stat -- src/app src/panels src/ops src/tools` | empty |
| Viewer edit shape | `git diff -- src/viewer/ViewerWindow.cpp \| grep '^-[^-]'` | exactly one removed line — `m_text = new QPlainTextEdit;` (the constructor swap of §B); nothing else removed |
| Save untouched | `! git diff -- src/viewer/ViewerWindow.cpp \| grep -q 'ViewerWindow::save\|ViewerWindow::decode'` | exit 0 — `save()` and `decode()` are called, never edited |
| Additive CMake | `git diff -- CMakeLists.txt \| grep '^-[^-]'` | nothing |

## §L Hazards and their handling

- **H-1 The shared `writeFile` does not truncate** (`tests/helpers.h:22-26`).
  Every reload test rewrites an existing file; a shorter write would
  leave tail bytes and poison the scenario. The reload tests carry a
  local `rewrite(path, bytes)` that opens `WriteOnly | Truncate`. The
  helper stays in the test file; `helpers.h` is not modified (two test
  programs share it).
- **H-2 The watcher offscreen, and the replace-by-rename drop.** The
  probe (M0) answers both; the handler re-adds the path after every
  handled change whatever the probe says, so the code is right either
  way; if the rename case cannot be reproduced offscreen, the in-place
  rewrite carries the tests and the rename case is a person's check on
  macOS, recorded in `progress.md`.
- **H-3 The debounce in tests.** 150 ms + `QTRY` (3 s) per wait, three
  slots with a handful of waits: seconds against a 60 s program budget
  (`CMakeLists.txt:146`). No flake room taken from the suite.
- **H-4 Esc ordering.** The field must see Esc before the window's
  handler (`ViewerWindow.cpp:210-217`). The CommandLine shape
  (`CommandLine.cpp:85-89`) is proven offscreen by `test_commandline`;
  AC-004 pins both halves; if a plain `QLineEdit` swallows the key
  differently, the bar owns the field subclass, not the window.
- **H-5 The washes on a changed document.** An edit while the bar is
  open shifts every position after it; the washes are recomputed on
  `contentsChange` (or on the same signal the highlighter uses), never
  patched by offset arithmetic. AC-012 covers the reload case; the
  typed-edit case is part of M2's GREEN.
- **H-6 `Ctrl+F` and the window context.** If the probe shows the main
  window's Filter action winning (it must not — §C), the find action
  gets `Qt::WidgetWithChildrenShortcut` and AC-004 still decides.
- **H-7 The tree moves under the plan.** THUMB-001 may merge first; M0
  re-reads every §H citation on the run's `main`. The deltas (+12
  viewer) are the claim, not the absolutes.
- **H-8 Reload of a Latin-1 file.** Step 3 of §D decodes again — the
  same `decode()`, so a Latin-1 file reloaded byte-faithfully; the
  step 2 compare reads the encoding as the members stand, so the
  window's own save of a Latin-1 file stays a no-op (AC-011's Latin-1
  window pins it); AC-008's edge already proves the save side, AC-012
  the reload side.
- **H-9 `m_text`'s type.** `editor()` returns `QPlainTextEdit *`; every
  existing test keeps compiling. The one risk is code that
  `qobject_cast<QPlainTextEdit *>`s — grepped: none outside the viewer's
  own tests.

## §M Residual risks (not fixed here)

- "Keep" on the reload question leaves the user's text and the disk
  diverging on purpose; nothing marks the divergence beyond the
  modified flag the text already carries. A later change asks again.
- A file changed between the read and the watcher's arming (a race at
  open, nanoseconds wide in practice) shows the older text until the
  next change; no polling is added for it.
- The washes on a huge file with a one-character query (thousands of
  selections) are one repaint's cost each time the text changes under
  an open bar; accepted until a profile says otherwise (the bar is
  closed by default).

## §N Files to modify

- `[ADD] src/viewer/NumberedTextEdit.h`
- `[ADD] src/viewer/NumberedTextEdit.cpp`
- `[MODIFY] src/viewer/ViewerWindow.h`
- `[MODIFY] src/viewer/ViewerWindow.cpp`
- `[MODIFY] CMakeLists.txt` (`:63-64`, two added lines)
- `[MODIFY] tests/viewer.cpp` (+12)
- Not modified: `Highlighter.{h,cpp}`, `Theme.{h,cpp}`, `MainWindow`,
  the panes, `Settings`, `Dialogs`, `src/ops`, `src/tools`,
  `resources/`, other test programs, `README.md` (sync phase).

## §O MX tag plan

Depth: lightweight (one small class, one bar, one handler).

- `// @MX:NOTE: [SPEC-EDIT-001]` on `NumberedTextEdit`'s paint — the
  margin is painting only: no digit is in the document, and
  `lineNumberAreaWidth()` is the one place the width is computed.
- `// @MX:WARN: [SPEC-EDIT-001]` on the wash recomputation —
  `// @MX:REASON:` positions after an edit are stale by definition;
  recompute from the current text, never shift by an offset.
- `// @MX:WARN: [SPEC-EDIT-001]` on Replace All —
  `// @MX:REASON:` the ranges are computed first and replaced
  back-to-front inside one edit block; replacing forward through live
  searches loops when the replacement contains the query.
- `// @MX:WARN: [SPEC-EDIT-001]` on the reload handler's would-save
  compare — `// @MX:REASON:` the encode/ending rules mirror `save()`'s
  (`ViewerWindow.cpp:154-169`) because `save()` is frozen and is not
  called for a comparison; if `save()`'s rules ever change, both
  places change together — one compare built on rules that drifted
  silently treats the window's own save as an outside change.
- `// @MX:ANCHOR: [SPEC-EDIT-001]` on the reload handler —
  `// @MX:REASON:` the order of its steps is the contract: decode
  first, the would-save bytes equal to the file's bytes is the no-op
  the window's own save takes, ask only when modified, never re-enter
  while the question is open, re-add the watch in every case that
  touched the file.
- `// @MX:NOTE: [SPEC-EDIT-001]` on the find field — Esc here belongs
  to the bar, and only when the bar is closed does the key reach the
  window's close-on-Esc.

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`: late-branch,
nothing is created at plan time. The SPEC documents are committed on
`main` at the end of this phase; the run pushes its commits straight to
`main` (Route A). If THUMB-001 merges first, `CMakeLists.txt` takes the
two edits of §N on top of THUMB's lines (adjacent, §0).

## §Q Tier fit

Requirements 11 and criteria 12 sit under M's 16/16 ceilings without
grouping strain: one requirement per behaviour the brief names
(numbers, brighter cursor line, bar open/close, washes, moves, choices,
replace, silent reload, asked reload, own save, the invariants). The
file count (six, §N) and the size (about 450 product + 420 test lines)
are inside M's bands; Tier S's (fewer than 5 files, under 300 LOC) are
not. The roadmap said M; **M is the honest classification by the
table**, unchanged from the brief.

## §R Exclusions ("What NOT to build")

Listed in `spec.md` §G. Not here even if easy: regex find; a match
counter; persisted find choices or history; a line-number setting; a
reload diff/merge or backup; deletion markers; changes to `MainWindow`,
`Settings`, `Dialogs`, `Highlighter` or the non-text branch; a third
presentation mode. Anti-patterns: painting numbers into the document;
patching wash offsets after an edit; replacing forward through live
searches; asking about the window's own save; a settings key for any
of this; a watcher on a file that is not text.
