---
id: SPEC-HEX-001
title: "Hex viewer"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/viewer/HexWindow, src/app/MainWindow"
lifecycle: spec-anchored
tier: M
tags: "hex viewer, bytes, offset, ascii, qabstracttablemodel, qtableview, lazy reads, f3, shift+f3, read-only"
depends_on: [SPEC-THUMB-001]
---

# SPEC-HEX-001 — Hex viewer

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), from the roadmap brief and this session's research; the interview could not be run in this session, so the brief's open questions carry recommended defaults marked in `plan.md` |
| 2026-12-05 | MoAI (orchestrator) | Plan-audit iteration 1 (FAIL, 0.81) findings applied in place: the `Shift+F3` folder gate (B-1), the copy bound (B-2), TABS-001/COLS-001 in the coexistence map (M-1), the eight MINOR fixes, and every citation re-pinned to the merged `main` |

## §A Overview

A file manager meets files whose insides no text window can honestly
show: an executable, an archive, a corrupted document, a picture whose
decoder is missing. Today `F3` on such a file answers with a placeholder
and a button, and that is all the app ever says about what is in the
file. Ferry, the roadmap's reference, answers with a **hex viewer** — and
the roadmap lists it as the first item of the preview stage.

This SPEC adds one, as **a window of its own beside the text viewer** (the
shape `SPEC-THUMB-001` chose for images): every row shows the **byte
offset** of the row's first byte, the **sixteen bytes as hexadecimal
pairs**, and the **same bytes as characters** — a byte outside the
printable ASCII range shown as a placeholder character. The view is
**read-only**: nothing in it can change a byte of the file. Files of many
gigabytes open, because **only the rows on screen are read**: the model
answers the view's questions out of small blocks it reads on demand, and
a test bounds what was read without a big file on disk, by counting.

Text and hex are two faces of one viewer. `F3` keeps opening the text
view for a text file; a file that is **not text** opens as hex, with the
open-with-its-application button still beside it; and **`Shift+F3`** —
Ferry's key for this view, free in this app — opens any file as hex from
the file list, whatever its type. The hex window carries a **Text / Hex**
control: choosing Text hands the same file to the text viewer and closes
the hex window. Inside the hex window the keys walk the rows (arrows,
Page Up and Page Down, Home and End); rows mark the way the file list
marks, and `Ctrl+C` puts the marked rows on the clipboard as the hex text
shown — a marking larger than the copy bound copies its first rows up to
the bound, and the window says so. A file that cannot be read says so and
offers its application; the
window paints itself in the scheme in use, in the fixed font the viewer
draws with.

Nothing beside it moves: the text viewer and the editor carry no hex
branch — no switch control, no hex key, no margin, no find bar — for hex
is a window of their own kind, not a mode in them; `F3`/`F4` on a text
file, a picture (after `SPEC-THUMB-001`), Enter and double-click all
route as they route today.

### Problem statement

As the user, I want to see what is really in any file — its bytes, where
they sit, and what letters they carry — however big the file is and
whatever its type, without leaving the app and without the app reading a
gigabyte to show me a screenful, so that the answer to "what is this
file" is one key away.

### Goals

- Any file as hex: offset, hex pairs, characters — one row per sixteen
  bytes, in the window's own colors and font.
- Many-gigabyte files open: only the rows shown are read, and a test
  proves it by counting, not by owning a big disk.
- Read-only, always: the bytes on disk are the bytes that were there.
- `F3` keeps its today meaning for text; a file that is not text becomes
  hex; `Shift+F3` opens any file as hex; a Text / Hex control hands a
  file between the two faces.
- The keys walk and mark; `Ctrl+C` copies what is shown, bounded to a
  fixed number of rows; an unreadable file says so and offers its
  application.

## §B Background

- The routing point is `MainWindow::showViewer`
  (`MainWindow.cpp:1216-1232`, read on `main` 2026-12-12) — the gate `exists() && isFile()`, then
  `ViewerWindow::open`; `F3`/`F4` land there from the actions
  (`:281-282`), the command line's `view`/`edit` words too
  (`CommandLine.cpp:165`, dispatched through `showViewer` at
  `MainWindow.cpp:1014-1019`). The gate lives in `showViewer`'s body, not
  in the action: the View action is enabled on a folder too
  (`refreshActions`, `:1122`) — which is why the hex action must
  carry the gate itself (REQ-HEX-005).
  **`SPEC-THUMB-001` rewrote exactly this function, and its rewrite is
  merged** (`MainWindow.cpp:1216-1232` on `main`, read 2026-12-12):
  pictures go to
  `ImageViewerWindow::open` first, the rest fall through as before. The
  hex branch sits between the two. The `viewRequested`/`editRequested`
  signals are connected but never emitted (`PaneWidget.h:277-278`,
  `MainWindow.cpp:354-357`) — the brief's "branch in `PaneWidget`" is
  stale; the branch lives in `MainWindow` (`research.md` §3).
- `ImageViewerWindow` is the sibling-window precedent: a `Qt::Window`
  widget, `WA_DeleteOnClose`, 760×560, its own `keyPressEvent` (Esc
  closes), and a fallback row — message + "Open it with its application"
  button — for a file that cannot be shown
  (`ImageViewerWindow.cpp:139-142`, `:176-186`, `:412-426`, read on
  `main`, read 2026-12-12). The hex window repeats that shape.
- The viewer's non-text rules today: the whole file is read at open
  (`ViewerWindow.cpp:95-98`); "not text" is a zero byte in the first
  8 KiB (`:26`, `:34-37`); the placeholder (`:109-110`) and, when the
  file could be read, the open-with button (`:112-118`); the missing
  file's error string in the note (`:121`).
- Nothing of hex exists anywhere today — grepped `src/` and `tests/`
  (`research.md` §2); `README.md:106` says a non-text file "is not shown".
- The table machinery is all in the linked modules: `QAbstractTableModel`
  and `QTableView` in Qt Widgets, `QFile` in Core
  (`CMakeLists.txt:151`); no new library, the floor stays 6.5
  (`CMakeLists.txt:17`). `Theme::muted()` and the app style sheet's
  `QTableView` block (`Theme.cpp:151-155`) carry the colors;
  `QFontDatabase::FixedFont` is the viewer's own font
  (`ViewerWindow.cpp:74`). The clipboard offscreen is proven by the
  green `test_clipboard` (`tests/clipboard.cpp`, measured `research.md`
  §7).
- The keys: `Ctrl+Alt+T` is taken (Terminal, `MainWindow.cpp:344`);
  `Ctrl+F3` is Search files (`:482`); **`Shift+F3` is free** — grepped
  `src/`, `tests/`, `README.md` (`research.md` §6). `Ctrl` is the
  Command key on macOS (`README.md:140`).
- Actions are enabled from the active pane's state in `refreshActions`
  (`:1122`, the cursor rule); actions are made by the `make()` helper
  with an icon and a tooltip (`:366-378`); the main window closes its
  loose windows in `closeEvent` (`:1507-1512`).
- The model's rows are `int` (`QAbstractItemModel::rowCount`): at
  sixteen bytes a row the ceiling is 2'147'483'647 rows — about 32 GiB —
  and a file beyond it is refused with REQ-HEX-009's answer: the file is
  readable, so the message says it is too large, not that it could not
  be read. That ceiling is stated here, not hidden (`spec.md` §D).
- Evidence with file:line: `research.md`.

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/viewer/HexModel.{h,cpp}`,
`src/viewer/HexWindow.{h,cpp}`, `resources/icons/binary.svg`,
`tests/hex.cpp`; `[MODIFY]` `src/app/MainWindow.h`,
`src/app/MainWindow.cpp`, `resources/resources.qrc`, `CMakeLists.txt`,
`tests/mainwindow.cpp`. No new dependency; the Qt floor stays 6.5
(`CMakeLists.txt:17`). `ViewerWindow.{h,cpp}`, `Highlighter.{h,cpp}`,
`Theme.{h,cpp}`, `Settings.{h,cpp}`, `Dialogs.{h,cpp}` and everything
under `src/panels`, `src/ops`, `src/tools` are not touched;
`README.md` moves in the sync phase.

Acceptance summary (Given-When-Then in `acceptance.md` §D — eleven
criteria over eleven tests; none run yet):

| AC | REQ | test program · test | status |
|---|---|---|---|
| AC-001 | 001 | hex · rowsAreOffsetHexPairsAndCharacters | planned |
| AC-002 | 002 | hex · onlyTheRowsShownAreRead | planned |
| AC-003 | 003 | hex · nothingInTheHexWindowChangesTheFile | planned |
| AC-004 | 004, 011 | mainwindow · aFileThatIsNotTextOpensAsHexOnF3 | planned |
| AC-005 | 005 | mainwindow · shiftF3OpensHexForAnyFile | planned |
| AC-006 | 006 | hex · theKeysWalkTheRows | planned |
| AC-007 | 007 | hex · markedRowsCopyAsShown | planned |
| AC-008 | 008 | hex · theSwitchHandsOverToTheTextViewer | planned |
| AC-009 | 009 | hex · aFileThatCannotBeReadSaysSoAndOffersItsApplication | planned |
| AC-010 | 010 | hex · theSchemePaintsItAndTheFixedFontSizesIt | planned |
| AC-011 | 011 | mainwindow · theHexWindowsCloseWithTheWindow | planned |

- **REQ-HEX-001** — While a readable file is shown in the hex window,
  the window shall show it as rows of sixteen bytes, each row holding
  the offset of its first byte in hexadecimal, the sixteen bytes as
  hexadecimal pairs, and the same bytes as characters, with a byte
  outside the printable ASCII range shown as a placeholder character;
  and the last row shall hold only the bytes the file has.
- **REQ-HEX-002** — While a file is shown, the window shall read the
  file only in fixed-size blocks, and only the blocks that the rows it
  shows — or is about to show — need: when the shown rows move, by
  scrolling or by the cursor moving, the window shall read only what the
  newly shown rows need, and shall never read the whole file to show a
  part of it; and the count of the bytes it has read shall be reachable
  from the model, so that a test can bound it without a big file on
  disk.
- **REQ-HEX-003** — The hex window shall open the file for reading
  only, and nothing in it — no key, no marking, no copying, no closing —
  shall change one byte of the file on disk.
- **REQ-HEX-004** — When `F3` opens a file that is not text — and is not
  a picture, which the image viewer takes first
  (`SPEC-THUMB-001`) — the window shall open the hex window on that
  file, showing it as REQ-HEX-001 shows one, with the button that opens
  it with its application beside what is shown, as the text viewer's
  non-text branch offers today; and while the file `F3` opens is text,
  the text viewer shall open, as it does today.
- **REQ-HEX-005** — When the user presses `Shift+F3` while the file list
  of the active pane has a file under its cursor, the window shall open
  the hex window on that file, whatever its type; the action shall be
  enabled exactly when the cursor names an existing file — the same
  gate `showViewer` applies — so a folder or a missing path under the
  cursor leaves the action disabled, and triggering it there opens
  nothing; and `F3` on the same file shall keep opening what it opens
  today.
- **REQ-HEX-006** — While the hex window has the keyboard, Up and Down
  shall move the current row one row, Page Up and Page Down one window
  of rows, Home to the first row and End to the last; at either end of
  the file the movement shall stop; and the shown rows shall follow the
  current row.
- **REQ-HEX-007** — When the user marks rows — with the mouse the way
  the file list marks, and with `Shift`+arrows while the table has the
  keyboard — and gives the copy command (`Ctrl+C`; the Command key on
  macOS), the hex window shall put the marked rows on the system
  clipboard as the hex text shown, top to bottom, one line of offset,
  hexadecimal pairs and characters per row, the short last row only its
  bytes; the copy shall be bounded: a marking of more than 4,096 rows
  shall copy its first 4,096 rows, and the window shall say that the
  copy was cut at the bound (the bound and its unit are the owner's
  decision, `plan.md` §F); and with no row marked, the copy command
  shall put nothing on the clipboard.
- **REQ-HEX-008** — Where the hex window shows a file, the window shall
  carry the two faces in a control of its own — Text and Hex, Hex the
  chosen one while hex is shown; and when the user chooses Text, or
  presses `Shift+F3` while the hex window has the keyboard, the file
  shall be shown in the text viewer instead and the hex window shall
  close; a non-text file handed over this way shall show what the text
  viewer shows for it today — the placeholder and the button.
- **REQ-HEX-009** — When the file cannot be opened or read, the hex
  window shall say so, shall offer to open it with its application,
  shall keep its keys working, and Esc shall close it; and a file too
  big for the hex view — beyond the row ceiling of `spec.md` §D — shall
  be refused with the same fallback row and button, its message naming
  the size: the file is readable, and the message says it is too large,
  not that it could not be read.
- **REQ-HEX-010** — While a color scheme is in use, the hex window shall
  paint itself in that scheme's colors: the rows on the scheme's base
  and its alternate color, the offsets in the scheme's quiet color, the
  bytes and their characters in the text color, and the marked rows in
  the scheme's selection colors; and the text of the rows shall be drawn
  in the fixed font the viewer draws with, sized as the app's text size
  sizes the viewer's text.
- **REQ-HEX-011** — While the hex window exists, everything beside it
  shall stay as it is: `F3` on a text file the text viewer, `F4` the
  editor, a picture the image viewer (`SPEC-THUMB-001`), Enter and
  double-click their open; the viewer and the editor shall carry no hex
  branch — no switch control, no hex key, no margin, no find bar — for
  the hex view is a window of their own kind; and closing the main
  window shall close every hex window open, asking nothing, for nothing
  in them can be lost.

## §D Constraints

- Qt 6.5+, C++20, no new library: `QAbstractTableModel` + `QTableView`,
  `QFile`, `QApplication::clipboard` — all in the modules already linked
  (`CMakeLists.txt:151`).
- The hex view is a window of its own beside `ViewerWindow` — the
  `ImageViewerWindow` shape (`research.md` §4); `ViewerWindow`,
  `Highlighter`, `Theme`, `Settings`, `Dialogs`, the panes, the
  operations and the tools are not touched; `MainWindow` takes the
  action, the menu entry, the `showViewer` branch and the close
  cascade.
- The model's rows are `int`: sixteen bytes a row gives a ceiling of
  2'147'483'647 rows — about 32 GiB. Files of many gigabytes inside the
  ceiling are this SPEC's ground; a file beyond it is refused with
  REQ-HEX-009's answer, and the ceiling is stated wherever the model is
  written (`@MX:NOTE`, plan.md §O).
- Nothing is stored (`Settings` untouched); the window asks no question
  (the `Dialogs &` it holds exists to hand a file to
  `ViewerWindow::open` at the switch, nothing else); nothing is
  `exec()`ed in the window's path — the house rule that keeps the tests
  offscreen.
- Tests run offscreen; the new program is `tests/hex.cpp`; the two
  routing slots and the close slot join `tests/mainwindow.cpp`. The
  laziness test reads a 1 MiB file and bounds what was read by counting
  — no big file is made on disk (`CMakeLists.txt:209`'s 60 s budget is
  untouched).
- `SPEC-THUMB-001` is **merged**: the `showViewer` rewrite this SPEC inserts
  its branch into, `ImageViewerWindow` and THUMB's test helpers are on
  `main`. `depends_on` stays (`plan.md` §0): the run gate's strict
  check needs `status: completed`, and THUMB-001 is `implemented` until
  its sync closes — a status wait, not a code wait.

## §E Non-Functional Requirements

- Everything runs on the GUI thread. The reads are page-sized
  seek-and-read — one file-system call per 256 rows — and that is why no
  worker thread exists here: a decode is expensive (the image viewer
  threads its decoder), a 4 KiB read is not. No polling, no timer.
- The block cache is bounded (a few hundred KiB at most, evicted oldest
  first): a session that walks a multi-gigabyte file does not grow it.
- The copy is bounded (`plan.md` §F's default: 4,096 marked rows — 64
  KiB of the file's bytes): no copy path reads every page of a marked
  file, and select-all reads nothing — it marks a range, and the pages
  are read only when the bounded copy renders its rows.
- Colors are read at paint time through the model's roles and the
  scheme's tokens; nothing stores a color, so a scheme change shows on
  the next repaint (the EDIT-001 margin rule).
- The window is shown and closed, never `exec()`ed; it holds no state
  worth saving and no position worth restoring.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`.

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-HEX-001 | `test_hex` `rowsAreOffsetHexPairsAndCharacters` | planned |
| AC-002 | REQ-HEX-002 | `test_hex` `onlyTheRowsShownAreRead` | planned |
| AC-003 | REQ-HEX-003 | `test_hex` `nothingInTheHexWindowChangesTheFile` | planned |
| AC-004 | REQ-HEX-004, REQ-HEX-011 | `test_mainwindow` `aFileThatIsNotTextOpensAsHexOnF3` | planned |
| AC-005 | REQ-HEX-005 | `test_mainwindow` `shiftF3OpensHexForAnyFile` | planned |
| AC-006 | REQ-HEX-006 | `test_hex` `theKeysWalkTheRows` | planned |
| AC-007 | REQ-HEX-007 | `test_hex` `markedRowsCopyAsShown` | planned |
| AC-008 | REQ-HEX-008 | `test_hex` `theSwitchHandsOverToTheTextViewer` | planned |
| AC-009 | REQ-HEX-009 | `test_hex` `aFileThatCannotBeReadSaysSoAndOffersItsApplication` | planned |
| AC-010 | REQ-HEX-010 | `test_hex` `theSchemePaintsItAndTheFixedFontSizesIt` | planned |
| AC-011 | REQ-HEX-011 | `test_mainwindow` `theHexWindowsCloseWithTheWindow` | planned |

## §G Out of Scope

### Out of Scope — writing and editing
- Anything that changes a byte: editing in place, saving, patching,
  filling, undo. The view is read-only by definition; the editor (`F4`)
  is where text changes, and a hex editor is not this app's ask.
- Copy as anything but the hex text shown — raw bytes on the clipboard,
  a hex-pairs-only format, a per-copy choice of format: the owner's
  decision on the format is recorded with the alternative in `plan.md`
  §F, and the format is one renderer shared with the view.

### Out of Scope — going places
- A go-to-offset field or dialog (the recommended default of the brief;
  recorded for the owner in `plan.md` §D), search inside the hex view,
  a marker or a colour for a byte of interest, bookmarks, remembering
  the position or the marked rows across opens, a status line with the
  cursor offset (the offset column is the "where am I").
- Dragging bytes out of the window; dropping a file onto the window to
  open it.

### Out of Scope — presentation
- Word views (16/32/64-bit), endianness flips, colouring by byte value,
  character-set choices beyond the ASCII column (bytes ≥ 0x80 are the
  placeholder, not a decoding), other row widths (8 or 32 bytes), a
  toolbar of its own, printing or export.
- Any style-sheet block of its own: the window paints with the app's
  `QTableView` rules and the scheme's tokens (`Theme.cpp:151-155`).

### Out of Scope — neighbours and structure
- Any change to `ViewerWindow.{h,cpp}` (no hex mode inside the text
  window, no switch control in it, no hand-over key in it), to
  `Highlighter`, `Theme`, `Settings`, `Dialogs`, or anything under
  `src/panels`, `src/ops`, `src/tools`; a hex button in the function-key
  row, the panes' tool bars or the context menus; a `hex` word in the
  command line.
- A go-to or a switch in the text viewer or the editor (`SPEC-EDIT-001`'s
  ground, untouched); find or replace in the hex view (plain-text find is
  EDIT-001's, for text).
- Files beyond the row ceiling of §D (about 32 GiB) beyond refusing
  them; directories and special files — the hex action carries the same
  existing-file gate as `showViewer` itself (`MainWindow.cpp:1216-1232`),
  so a folder under the cursor opens nothing and the action sits
  disabled; the exclusion is the action's own gate, not one it borrows.
  Reading a file while it is being written (a re-read of a page sees
  whatever is there now; no watching, no refresh); rows past a file that
  shrank after the window opened render their offset with empty byte
  and character columns — the decision is stated in `plan.md` §C and
  pinned by AC-002.

## §H References

- Brief: `.moai/plans/roadmap.md` § "HEX-001"; the stage D order and the
  gap row ("hex viewer", Previews).
- `research.md` (this folder) — the window anatomy and the
  separate-window answer, the nothing-that-exists finding, the routing
  point and THUMB-001's rewrite of it, the key inventory, the test
  baselines, the coexistence map, the Qt facts to confirm at M0.
- `plan.md`, `acceptance.md`, `spec-compact.md` (this folder).
- `SPEC-THUMB-001` — merged: the sibling image window and the
  `showViewer` shape this SPEC builds on, both on `main`; `depends_on`
  is kept for the run gate's status check only (`plan.md` §0).
- `SPEC-EDIT-001` — the neighbour whose margin, find bar and watcher the
  hex window deliberately does not share; the CMakeLists adjacency of
  §9.
- `SPEC-VIEW-001` — the fixed-font, scheme-colored window conventions
  the hex window follows.
