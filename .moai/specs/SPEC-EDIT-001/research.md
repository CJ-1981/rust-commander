# SPEC-EDIT-001 — Research

Read on `main` at `5316d24` ("Merge WT-ops-window: the operations window,
SPEC-OPS-002"), 2026-12-05. Working tree clean under `src/` and `tests/`
(`git status --porcelain` shows only `.moai/` telemetry and reports). Every
line below was read in the source this session; what rests on Qt
documentation or memory is marked **Qt fact** and is confirmed first at the
run (plan.md §J M0). The lines are re-read at the start of the run: one SPEC
is running on a branch that touches `src/app` and `src/viewer` (§8), and
four more plans are live in this checkout.

Revision re-pin, 2026-12-05 (after plan audit iteration 1): every
citation was re-opened on the day's `main`. `ViewerWindow.{h,cpp}`,
`Theme.{h,cpp}`, `Highlighter.h`, `CommandLine.cpp`,
`tests/viewer.cpp` and `tests/helpers.h` are unchanged since `5316d24`
(`git diff` empty) and their lines stand as written;
`PaneWidget.{h,cpp}`, `MainWindow.cpp`, `CMakeLists.txt` and
`README.md` moved under them (the TABS merge and its neighbours) and
are re-pinned below. `SPEC-THUMB-001`'s lines are read on its branch
`WT-thumb-images` and each citation says so.

Brief (`.moai/plans/roadmap.md`, "EDIT-001 — Editor: line numbers, find and
replace, reload on change (M)"): line numbers, find and replace, a file
changed in another app shows the new version (asking when there are unsaved
changes). **Where:** `src/viewer/ViewerWindow.{h,cpp}`. **Depends on:**
`SPEC-VIEW-001` (merged). **Check first:** whether the editor has a find
dialog today — the README does not say. Answer: **it has nothing of the
kind** (§2).

## §1 ViewerWindow today

- `src/viewer/ViewerWindow.cpp:63-140` — the constructor. `m_path` is the
  absolute path (`:65`), `m_mode` is `View` or `Edit` (`:66`).
- `:73` — `m_text = new QPlainTextEdit;` — a bare widget: **no margin, no
  line numbers, no gutter of any kind today.** Fixed-pitch font (`:74`);
  `Tab` indents (`:76`).
- The window's only key action is Save, made inline and `addAction`ed
  (`:133-136`, `QKeySequence::Save`). No menu bar; actions are the way this
  window takes keys.
- `:95-98` — the file is opened and read whole (`opened` `:96`,
  `readAll()` `:97`); `m_isText = opened && !looksBinary(bytes)` (`:98`;
  a zero byte in the first 8 KiB means "not text", `:26`, `:34-37`).
- `:100` — text: `m_text->setPlainText(decode(bytes, &m_encoding))`.
  `decode()` (`:41-54`): UTF-8 when it decodes cleanly, else Latin-1 (one
  character per byte). `:101-103` — `m_lineEnding` becomes `\r\n` when the
  bytes hold it.
- `:104-107` — the SPEC-VIEW-001 highlighter attaches inside
  `if (m_isText)`, with its `@MX:WARN` comment (`:104-106`): child of the
  document, never a second one.
- `:108-123` — not text: the placeholder text (`:109-110`), and, when the
  file could be read, the "Open it with its application" button
  (`:112-118`). Untouched by this SPEC.
- `:124` — `setReadOnly(!m_isText || m_mode == Mode::View)`. `:125` —
  `document()->setModified(false)` after the text is set. `:126` — the
  cursor starts at the top.
- `:131` — `modificationChanged` → `updateTitle()`.
- `isModified()` (`:142-145`) — the document's flag, and only when not
  read-only. `save()` (`:147-178`): `toPlainText()` (`:154`), Latin-1 or
  UTF-8 (`:155-165`, Latin-1 turning UTF-8 when new text does not fit),
  the line ending restored (`:167-169`), written truncated (`:170-174`),
  then `setModified(false)` (`:175`). The bytes depend on the text and on
  `m_encoding` / `m_lineEnding` only.
- `saveIfAsked()` (`:180-196`) — `m_dialogs.ask` with Yes (save), No
  (drop), Cancel (stay). `closeEvent` (`:198-205`) runs it;
  `keyPressEvent` (`:210-217`) closes on **Esc with no modifiers** — a
  find field that takes Esc first must sit in front of this handler.
- `updateTitle()` (`:219-225`) — `* ` marker, file name, Viewer/Editor.
- `src/viewer/ViewerWindow.h` — `editor()` (`:26`) returns the
  `QPlainTextEdit *`; `isText()` (`:28`); members `m_text` (`:54`),
  `m_lineEnding` (`:56`), `m_encoding` (`:57`), `m_isText` (`:58`). No
  member for a search bar, a watcher or a gutter — there is none today.

## §2 What of find, replace and watching exists today: nothing

- **No find and no replace anywhere in the viewer.** Grepped `src/viewer`
  for `find` / `replace` / `QLineEdit` / `search`: the only hits are
  `std::find` in `Highlighter.cpp:359` (an implementation detail of the
  occupancy array) and `QByteArray::replace` in `ViewerWindow.cpp:168`
  (the save path restoring `\r\n`). No dialog, no bar, no key.
- **No line numbers.** The widget is a bare `QPlainTextEdit`
  (`ViewerWindow.cpp:73`); nothing paints in a margin.
- **No file watching in the window.** Grepped the tree for
  `QFileSystemWatcher`: the only user is `PaneWidget`, which watches the
  shown **directory** (`PaneWidget.h:351`, `PaneWidget.cpp:221`) and
  debounces through a single-shot `QTimer` — `kChangeDelay = 150` ms
  ("changes come in bursts; one refresh is enough", `PaneWidget.h:352`;
  the constant at `PaneWidget.cpp:129`, the wiring `:230-235`). That is
  the house precedent this SPEC follows for the file itself: 150 ms,
  single-shot, no polling.
- `README.md:102` — the `F3`/`F4` bullet names view, edit, save, closing,
  Tab, encodings, line endings, non-text files, colors — no find, no
  numbers, no reload. The README's silence and the code agree.

## §3 How the window is opened (the F3/F4 path)

- `MainWindow.cpp:281-282` — `a.view` / `a.edit` carry `F3` / `F4` and
  call `showViewer(pane()->cursorPath(), false / true)`.
- `showViewer` (`MainWindow.cpp:898-905`) opens `ViewerWindow::open(path,
  mode, *m_dialogs, this)` for an existing file. The command line's
  `view` / `edit` words land there too (`MainWindow.cpp:804-809`).
- Closing: `MainWindow::closeEvent` closes every open viewer first and
  stays open if one refuses (`MainWindow.cpp:1132-1140`,
  `findChildren<ViewerWindow *>()`).
- This SPEC opens no window and changes no path; everything happens
  inside the window that already exists.

## §4 Colors and questions this SPEC reuses

- `Theme::muted()` (`Theme.cpp:379-383`), `Theme::accent()`
  (`:375-377`), `Theme::hover()` (`:385-387`) — the tokens for "quiet
  text", "where you are" and "a faint wash". `hover()`'s own comment
  (`Theme.h:51-52`) is "a faint wash for what the pointer is over" — the
  natural fill for a match wash. The gutter and the match highlights read
  these at paint time; nothing is stored, so a scheme change shows on the
  next repaint. (The highlighter's five colors are different: copied once
  at construction — `Theme.cpp:393-396`; that SPEC's choice, kept.)
- `Dialogs::ask` has exactly Yes / No / Cancel (`Dialogs.h:26-27`); the
  tests answer from `ScriptedDialogs` (`tests/helpers.h:101-105`,
  `answer` at `:123`, asked questions collected at `:127`). The reload
  question maps: Yes = load the new version, No = keep the user's text,
  Cancel = keep it too, asked again for the next change.

## §5 Tests: what exists, what the new slots sit on

- `tests/viewer.cpp` — 23 slots (`:111-141`), `QTEST_MAIN` (`:809`),
  `viewer.moc` (`:810`). **Measured baseline today, offscreen, binary of
  15:29 built from `5316d24`: `Totals: 25 passed, 0 failed, 0 skipped`
  (23 slots + QtTest's `initTestCase` / `cleanupTestCase`).**
- `Fixture` (`:24-43`) — a `QTemporaryDir` with one `notes.txt`,
  `ScriptedDialogs`, `onDisk()` (`:38-42`) reading the file byte for
  byte. New tests write their own files under `f.root.path()` through
  `writeFile` (`tests/helpers.h:22-26`).
- **`writeFile` does not truncate** (`helpers.h:22-26`: `WriteOnly`
  without `Truncate`). It is used today only on fresh names; a test that
  rewrites an *existing* file with shorter content would leave tail
  bytes. The reload tests need their own local write that opens
  `WriteOnly | Truncate` (plan.md §L H-1).
- Patterns to reuse: the edit-and-save round trip with `\r\n` and
  non-ASCII (`editsAndSaves` `:182-215`; the Latin-1 + CRLF byte check of
  `aHighlightedFileSavesTheSameBytes` `:762-788`); scripted answers
  (`closingWithChangesAsksFirst` `:237-285`); a file that is not text
  (`:287-302`); `coloredTexts` / `rangesOf` (`:83-104`) — the same seam
  reads the find highlights: `QPlainTextEdit::extraSelections()` is the
  bar's own list, and each `ExtraSelection` carries its `cursor`.
- Neighbours, measured today offscreen (same binaries):
  `test_mainwindow` `52 passed`; `test_fileview` `18 passed`. The suite
  is **18 programs** (`CMakeLists.txt:149-151`: OPS-002's
  `operationswindow` joined on `5316d24`; the roadmap's "17" is stale).
- `RC_TEST_TRASH=1`, 60 s timeout (`CMakeLists.txt:146`), offscreen
  (`:156`).

## §6 Build and README

- `CMakeLists.txt:62-65` — the `src/viewer` block of `app_core`
  (`Highlighter.{h,cpp}`, `ViewerWindow.{h,cpp}`); the two new files are
  two added lines in this block, additive only (the gap sits between
  `Highlighter.h` `:63` and `ViewerWindow.cpp` `:64`).
- `:89` — `target_link_libraries(app_core PUBLIC Qt6::Widgets
  Qt6::Concurrent Qt6::Svg Qt6::Network)`. `QFileSystemWatcher` and
  `QTimer` are Qt Core, carried by every one of these; nothing is added
  to the link line. Qt floor 6.5 (`:17`); the local Qt is 6.10.3
  (`build/CMakeCache.txt:176`).
- `README.md:102` — the viewer bullet; the sync phase adds the find key,
  the numbers and the reload to it (and the roadmap gap row closes).

## §7 The SPECs in flight, and the coexistence answer

- **`SPEC-THUMB-001`** (running, `WT-thumb-images`, unmerged). Its
  branch (`git diff main...WT-thumb-images --stat`) adds
  `src/viewer/ImageViewerWindow.{h,cpp}` (a sibling window for images,
  opened by a new branch in `MainWindow::showViewer` — its
  `MainWindow.cpp:919-935`, the image branch at `:929-932`, read on
  `WT-thumb-images`) and reworks the panes
  (`FileView`, `PaneWidget`, `GridProxyModel`, `ops/Thumbnails`) and the
  tests `fileview`, `imageviewer` (new), `mainwindow`, `panewidget`,
  `thumbnails` (new), `CMakeLists.txt`.
  **It does not touch `src/viewer/ViewerWindow.{h,cpp}`,
  `src/app/Theme.{h,cpp}` or `tests/viewer.cpp`** — verified by reading
  the branch diff, not assumed from the roadmap (the roadmap's "may touch
  `ViewerWindow`" is stale). The only shared file is `CMakeLists.txt`:
  THUMB adds its viewer sources in the same alphabetical gap this SPEC
  uses (between `Highlighter.h` `:63` and `ViewerWindow.cpp` `:64` on
  today's `main`; on the branch the gap sits after THUMB's own
  `ImageViewerWindow.h`) — adjacent lines, one textual conflict,
  resolved by whoever merges second (no semantic overlap).
  **No `depends_on`:** this SPEC touches no line THUMB touches.
- **`SPEC-HEX-001`** (not planned yet; stage D after this one) wants a
  third presentation of a file. Nothing here designs it; the notes that
  keep the door open: `Mode` stays the window's own two values, the new
  features attach to the text widget (a gutter subclass and a bar) that
  a hex view would not share, and `showViewer`'s branch point
  (`MainWindow.cpp:898`) is where a third branch would go — outside the
  files this SPEC changes.
- `SPEC-UNDO-001`, `SPEC-SORT-001`, `SPEC-PANELS-001`, `SPEC-DIRCMP-001`,
  `SPEC-CLIPHIST-001`, `SPEC-FLAT-001` (plans live in this checkout):
  none touches `src/viewer` or `tests/viewer.cpp` (their briefs put them
  in `src/ops`, `src/panels`, `src/tools`).

## §8 Qt facts the run confirms at M0 before any edit

None is load-bearing enough to write code against blind; each has a
stated fallback (plan.md §J M0, §L).

1. **Line-number area painting.** The documented way to draw line numbers
   beside a `QPlainTextEdit` is a subclass that keeps a child widget over
   the viewport's left edge, sizes it in `resizeEvent`, updates its width
   when the line count's digit count changes (`blockCountChanged` /
   `updateRequest`), and paints the numbers in its `paintEvent` — the
   shape of Qt's own Code Editor example (**Qt fact**: that this works
   offscreen — digits render, `fontMetrics().horizontalAdvance` gives the
   width, and a `grab()` of the widget shows painted pixels in the
   area). Fallback if digits do not render offscreen: pin the geometry
   and the color seam by unit, and leave the painted-pixels assertion to
   the macOS hand check.
2. **`extraSelections` for the match washes.** `QPlainTextEdit` carries
   `setExtraSelections` / `extraSelections()` of
   `QPlainTextEdit::ExtraSelection { QTextCursor cursor; QTextCharFormat
   format; }`; a background brush on the format paints behind the text
   without touching the document (**Qt fact**: retrievable — a test reads
   the list back and compares `selectionStart()` of each cursor).
3. **Find flags.** `QTextDocument::find(text, cursor, flags)` with
   `FindCaseSensitively` (absent = insensitive), `FindWholeWords`,
   `FindBackward`; it returns a `QTextCursor` that is null when nothing
   matches (**Qt fact**: standard; wrapping is done by the caller —
   restart from the document's start/end when the search from the cursor
   fails).
4. **`QFileSystemWatcher` on a single file, offscreen.** `addPath` /
   `fileChanged(path)`; two behaviours need the probe: (a) an in-place
   rewrite (truncate + write) delivers `fileChanged`; (b) a
   replace-by-rename (the way many editors save) may **drop the watch** —
   after a `fileChanged` for a replaced file the path is no longer in
   `files()` and must be `addPath`ed again (**Qt fact**: documented
   caveat; the probe confirms both offscreen, and the handler re-adds
   after every handled change and after the window's own save whatever
   the probe says).
5. **Shortcut context.** `Ctrl+F` (`QKeySequence::Find`) on a `QAction`
   added to the viewer window fires while the viewer has the keyboard and
   does not fire for the main window's `Ctrl+F` Filter action
   (`MainWindow.cpp:405`): shortcut contexts are per top-level window,
   and the viewer is its own `Qt::Window` (**Qt fact**; AC-004 is itself
   the confirmation — a mismatch fails the test loudly).
6. **Esc delivery to a `QLineEdit`.** A plain field ignores Esc
   (**Qt fact**: it consumes nothing of the sort by default — the find
   field handles Esc in its own `keyPressEvent`, the shape of
   `CommandLine.cpp:85-89`), so the bar closes before the window's
   close-on-Esc (`ViewerWindow.cpp:210-217`) can see the key. AC-004
   pins the order.

## §9 Confidence and gaps

Confirmed by reading the code this session: §1-§7.

Not confirmed (no build, no probe run in the plan phase): all of §8 —
each is probed at M0 before a test is written; the seams the tests use
(`extraSelections()`, `lineNumberAreaWidth()`, the gutter's color
function) are chosen so that a probe answer that differs changes the
test helper, not the requirement.

Also recorded, not verified here:

- How `QFileSystemWatcher` behaves when the watched file is deleted
  (the window keeps the text it shows and stops asking; the handler
  ignores a file that can no longer be opened — plan.md §D step 1). Not
  a criterion.
- The cost of re-computing the match washes per keystroke on a large
  file (every match of a short query in 10,000 lines: the same order as
  the highlighter's initial pass, measured at 70 ms there —
  `SPEC-VIEW-001/progress.md` §E.2). The washes are computed only while
  the bar is open; accepted without a criterion.
- Line numbers after each milestone (the working tree moves; re-read
  before each edit).
