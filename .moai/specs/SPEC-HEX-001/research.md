# SPEC-HEX-001 — Research

Read on `main` at `19cf76c` (2026-12-12, the plan-audit revision), re-
pinned from the first draft's `b5fdc0b` (content-identical then to
`5316d24`): TABS-001, COLS-001, THUMB-001, UNDO-001, PREVIEW-001,
FLAT-001, ARCH-001/002, SEARCH-001, DND-001, COMPARE-001 and RENAME-001
merged in between and shifted the `MainWindow`, `tests/mainwindow.cpp`
and `CMakeLists.txt` lines, and this revision re-opened every cited
file on the merged `main` — THUMB-001's code included, no longer read
on its branch. The working tree has no `src/` or `tests/` entry. What
rests on Qt documentation or memory is marked **Qt fact** and is
confirmed at M0 before any edit (plan.md §J); each probe has a fallback
in plan.md §L.

Brief (`.moai/plans/roadmap.md`, "HEX-001 — Hex viewer (M)"): any file as
hex, offset and characters beside the bytes, files of many gigabytes (only
the rows on screen are read). **Where:** a new window or mode beside
`src/viewer/ViewerWindow.{h,cpp}`; a branch in the F3 path. **Depends on:**
`SPEC-VIEW-001` and `SPEC-THUMB-001`. VIEW-001 and THUMB-001 are both merged; THUMB-001 rewrote the exact branch
point this SPEC inserts into (§4), and `depends_on: [SPEC-THUMB-001]`
stays only for the run gate's strict status check (plan.md §0).

## §1 ViewerWindow today, and why hex is not a mode in it

- `src/viewer/ViewerWindow.cpp:63-140` — the constructor: `resize(760, 560)`
  (`:70`); the bare `QPlainTextEdit` (`:73`) in the fixed font
  (`:74`, `QFontDatabase::FixedFont`); the wrap/note row (`:79-92`); the
  whole file read at open (`:95-98`, `readAll()`); `m_isText = opened &&
  !looksBinary(bytes)` (`:98`; a zero byte in the first 8 KiB, `:26`,
  `:34-37`); `setPlainText(decode(...))` (`:100`); the highlighter inside
  `if (m_isText)` (`:104-107`); the non-text branch: placeholder text
  (`:109-110`) and — when the file could be read — the "Open it with its
  application" button (`:112-118`, `Shell::open(m_path); close();`); when
  it could not, the error string in the note (`:121`). Read-only set at
  `:124`; `document()->setModified(false)` at `:125`.
- The one key action is Save, made inline and `addAction`ed
  (`:133-136`). `keyPressEvent` closes on **Esc with no modifiers**
  (`:210-217`). `save()` `:147-178`; `isModified()` `:142-145`;
  `updateTitle()` `:219-225` ("`* ` name — Viewer/Editor").
- `ViewerWindow.h` — `Mode` is `View | Edit` (`:15-18`); `open()` (`:21`);
  `editor()` (`:26`); `isText()` (`:28`); members `:51-58`.
- Every feature `SPEC-EDIT-001` adds attaches to this text widget: the
  number margin is a `QPlainTextEdit` subclass swap at `:73` (EDIT-001
  plan §B), the find bar sits under the text and is text-only
  (REQ-EDIT-001/003: a file that is not text gets no numbers, no bar), and
  the reload watcher arms only `while a text file is shown`. A hex face
  inside this window would interact with all three; hex as a **separate
  window** (the shape `SPEC-THUMB-001` already chose for images, §4)
  shares none of them: **the hex window has neither the line-number margin
  nor the find bar, and no watcher** — read-only, it asks nothing and
  watches nothing. This is the coexistence answer; EDIT-001's committed
  plan is untouched by it and this SPEC does not contradict any of its
  decisions.

## §2 What of hex exists today: nothing

- Grepped `src/` and `tests/` for `hex`/`Hex`: the only hits are the
  checksum tool's hex digits (`src/tools/Checksums.h:95-97`,
  `Checksums.cpp:22-124`) and the updater's `toHex()` (`Updater.cpp:214`)
  — no hex view, no hex window, no byte dump anywhere.
- README.md:106 — the `F3`/`F4` bullet: "A file that is not text is not
  shown; a button opens it with its application instead." That sentence is
  what REQ-HEX-004 changes (a decision for the owner, plan.md §E); the
  README itself moves in the sync phase only.

## §3 The F3/F4 path, and where the branch goes

- `MainWindow.cpp:384-385` — `a.view` ("View", `F3`) and `a.edit`
  ("Edit", `F4`) call `showViewer(pane()->cursorPath(), false/true)`.
  The `PaneWidget` signals `viewRequested`/`editRequested` are declared
  (`PaneWidget.h:277-278`) and connected (`MainWindow.cpp:354-357`) but
  **never emitted** — the roadmap brief's "a branch in the F3 path in
  `PaneWidget`" is stale: the branch lives in `MainWindow`.
- `MainWindow::showViewer` (`:1216-1232`): the gate `info.exists() &&
  info.isFile()`, then `ViewerWindow::open(path, mode, *m_dialogs, this)`.
  This is the single routing point for `F3`, `F4`, the key-row buttons and
  the command line's `view`/`edit` words (`CommandLine.cpp:165`,
  dispatched at `MainWindow.cpp:1014-1019`).
- The action is enabled exactly when the active pane has a cursor
  (`refreshActions`, `:1122`: `a.view`, `a.edit`, `a.rename`, `a.open`
  — `setEnabled(cursor)`). A folder under the cursor is a cursor: the
  View action is enabled there, and only `showViewer`'s body excludes
  folders — so the hex action, wired outside `showViewer`, must carry
  the existing-file gate itself (REQ-HEX-005, AC-005); the house pins
  folder behaviour by test (`reviewViewOnAFolderOpensNothing`,
  `tests/mainwindow.cpp:1282`).
- The File menu holds Open, View, Edit (`:774-776`); the context-menu list
  `menuActions` (`:730-733`); the function-key row is the eight buttons of
  `createKeyRow` (`:899-900`) — no hex button is added there (out of
  scope, `spec.md` §G).
- Closing: `MainWindow::closeEvent` (`:1504-1524`) closes every
  `ViewerWindow` first and stays open if one refuses (`:1507-1512`,
  `findChildren<ViewerWindow *>()`). A hex window holds nothing that could
  be lost; it is closed without a question, the way the image
  viewer is (§4).

## §4 SPEC-THUMB-001, merged: the routing point this SPEC builds on

THUMB-001 is merged (`status: implemented`, its sync not yet closed);
its code is read on `main` at `19cf76c` (2026-12-12). The first draft
read it on `WT-thumb-images`; nothing is read on the branch any more.

- `showViewer` is **rewritten** by THUMB-001 (on `main`,
  `MainWindow.cpp:1216-1232`): after the exists/isFile gate, a picture
  (`Thumbnails::isImagePath`) goes to
  `ImageViewerWindow::open(absolute, imageSiblings(absolute), this)`;
  everything else falls through to `ViewerWindow::open` as before. The
  hex branch this SPEC adds sits **between the image branch and the text
  fallback** — text files and pictures are untouched by it.
- `ImageViewerWindow` is the sibling-window precedent this SPEC follows:
  a `QWidget (Qt::Window)` with `WA_DeleteOnClose`, `resize(760, 560)`
  (`ImageViewerWindow.cpp:139-142`), its own keyPressEvent
  (Esc closes, `:412-426`), a **fallback row** for a file that cannot be
  shown — a message and an "Open it with its application" button, shown
  while the picture area stays, keys still working (`:176-186`; the
  button does not close the window, unlike the text viewer's
  `ViewerWindow.cpp:114-117` which closes). `ImageViewerWindow.h:26-27`
  is the `open(path, siblings, parent)` shape.
- Tests on `main`: `tests/mainwindow.cpp` carries the routing test
  `f3OpensAnImageInTheViewerEnterStillTheApp` (`tests/mainwindow.cpp:1580`; F3 on a
  picture opens the image viewer, F3 on a text file still the text
  viewer) and the helpers `viewersFor`/`imageViewsFor` that scan
  `QApplication::topLevelWidgets()` with `qobject_cast` (`:149-175`) —
  the exact pattern for this SPEC's routing slots. The window's own tests
  live in the new program `tests/imageviewer.cpp` (on `main`).
- `CMakeLists.txt` on `main` carries the `ImageViewerWindow` lines at
  `:117-118`, and APP_TESTS (`:212-214`) `thumbnails` and `imageviewer`.
  (The first draft recorded a textual APP_TESTS conflict at THUMB's own
  merge, the branch being cut before OPS-002; that merge is done and the
  conflict is gone.)

## §5 Colors, fonts, clipboard — what the window reuses

- `Theme::accent()` / `muted()` / `hover()` (`Theme.cpp:375-388`,
  `Theme.h:49-52`) — read at paint time; nothing stores a color, so a
  scheme change shows on the next repaint (EDIT-001's margin rule).
- The app-wide style sheet already styles `QTableView` — base,
  alternate-background-color, transparent gridlines, selection colors
  with `@dimSelection@` and, for the active widget, `@accent@`
  (`Theme.cpp:151-155`). A `QTableView` in the hex window takes all of it
  without a new style-sheet block; the model's `ForegroundRole` paints
  the quiet offsets over it.
- Fonts: the viewer takes `QFontDatabase::systemFont(QFontDatabase::FixedFont)`
  at construction (`ViewerWindow.cpp:74`); the compare table does the same
  (`CompareWindow.cpp:500`). `Theme::applyTextScale` (`Theme.cpp:348-360`)
  sets the scaled application font on **every** widget of
  `QApplication::allWidgets()` (`:357-359`) — its own comment (`:353-356`)
  says monospaced views "keep those", but the code exempts nothing. What
  actually lands on a fixed-font widget after a zoom is probed at M0 on
  the viewer's own `m_text` and mirrored (H-4, plan.md §L).
- The system clipboard offscreen: `tests/clipboard.cpp` drives
  `QGuiApplication::clipboard()` and is green today (measured 2026-12-05:
  `Totals: 4 passed` — §7).
- `Dialogs` (`Dialogs.h:17-27`, Yes/No/Cancel): the hex window asks
  nothing — it holds a `Dialogs &` only to hand a file to
  `ViewerWindow::open(path, mode, dialogs, parent)` when the switch
  control (REQ-HEX-008) chooses Text. `Shell::open(path)` (`Shell.h:21`)
  is the open-with-application call the button makes.
- No new setting: `Settings` (`Settings.h`) holds nothing hex-shaped and
  gains nothing (nothing is stored — the EDIT-001/PALETTE-001 rule for
  session-scoped state).

## §6 The keys: what is taken, what is free

Read from `MainWindow.cpp`'s `key(...)` inventory and `README.md`'s
keyboard reference (`:132-216`) and its macOS note (`:134`: `Ctrl` is the
Command key; `Ctrl+H` hides the app there; the system keeps `Ctrl+Tab` and
`Ctrl+Space`):

- **Taken:** `F3`/`F4` (`:384-385`), `Ctrl+F3` Search files (`:482`),
  **`Ctrl+Alt+T` Terminal (`:465`) — Ferry's own text-switch key is not
  free here**, `Ctrl+H` hidden files, `Ctrl+F` Filter (`:405`),
  `Ctrl+K` (`:375`), `Ctrl+G` (`:384`), plus the rest of the table.
- **Free:** `Shift+F3` — no hit in `src/`, `tests/` or `README.md`
  (grepped this session). It is Ferry's hex-view key, it sits beside `F3`
  on the keyboards the app targets, and it is the recommendation of
  plan.md §D. `Ctrl+Alt+H` is also free **in the app**, but
  `Cmd+Option+H` is macOS's Hide Others — recorded as the alternative,
  not the default.
- Windows reservations were not probed (no Windows machine in this
  session): a person's check on Windows is recorded in `progress.md`
  (H-10, plan.md §L).

## §7 Tests: what exists, what the new slots sit on

Re-measured 2026-12-12, offscreen, the `build/bin` binaries (built
2026-12-06 07:22; the audit's 52 and the first revision's 58 were
measured on older trees):

- `test_viewer`: **`Totals: 25 passed, 0 failed, 0 skipped`**
  (`tests/viewer.cpp` slots block `:111-141`). This SPEC adds nothing
  to it (hex touches no viewer file) — re-measured at M0.
- `test_mainwindow`: **`Totals: 83 passed, 0 failed, 0 skipped`** —
  82 slots + `initTestCase` (58 after TABS-001 and COLS-001; THUMB-001,
  DND-001, PREVIEW-001, UNDO-001 and the rest took it to 83). This SPEC
  adds three routing/close slots (plan.md §I) -> 86; the delta +3 is the
  claim, re-measured at M0.
- `test_clipboard`: `Totals: 4 passed` — the clipboard works offscreen.
  Measured neighbours, untouched by this SPEC: `test_panewidget` 81,
  `test_fileview` 38 — which disagrees with its source (53 slots +
  `initTestCase` at HEAD); M0 re-measures it.
- Suite: **24 programs** (`CMakeLists.txt:212-214`; 25 on Apple, where
  `spotlightsearch` joins). This SPEC adds `tests/hex.cpp` -> 25 (26 on
  Apple).
- The Totals arithmetic, pinned (the plan-audit's m-2): the house
  programs declare `initTestCase` and **no** `cleanupTestCase`
  (`tests/mainwindow.cpp:215`, `:329`; none in `tests/viewer.cpp`), so
  a program in the house shape totals its **declared slots + 1** —
  `test_hex`'s 8 slots total 9, not 10.
- Patterns to reuse: `Fixture` of `tests/viewer.cpp:24-43` (a temp dir +
  `ScriptedDialogs` + `onDisk()`); `TempTheme` (`:48-51`) for AC-010's
  scheme sweep; the nine schemes' table (`:70-80`); the non-text file
  pattern `text first\0 then not` (`:289`, `:797`); the missing-file
  window (`:299-301`); `writeFile` (`tests/helpers.h:22-26` — does not
  truncate; new files only, so no reload helper is needed here); the
  `viewersFor`/`imageViewsFor` scan (`tests/mainwindow.cpp:149-175`) for the routing slots'
  `hexViewsFor`.
- `RC_TEST_TRASH=1`, 60 s per program (`CMakeLists.txt:209`), offscreen
  (`:222`). The house programs declare `initTestCase` and no
  `cleanupTestCase` (pinned above): a new 8-slot program in that shape
  totals 9.

## §8 Build and README

- `CMakeLists.txt:113-120` — the `src/viewer` block of `app_core`
  (`Highlighter.{h,cpp}`, `PreviewPane.{h,cpp}`,
  `ImageViewerWindow.{h,cpp}`, `ViewerWindow.{h,cpp}`); TABS-001,
  COLS-001, PREVIEW-001 and THUMB-001's merges moved it from the first
  draft's `:60-63`. The four hex lines go at the **top** of the block:
  `HexModel` and `HexWindow` sort before `Highlighter` (`He` < `Hi`). M0
  re-reads the block's lines on the run's `main`.
- `:151` — `Qt6::Widgets Qt6::Concurrent Qt6::Svg Qt6::Network` already
  linked; `QAbstractTableModel`, `QTableView`, `QFile`, the clipboard are
  Widgets/Core — nothing added to the link line. Qt floor 6.5 (`:17`).
- `resources/icons/` holds 37 icons (`resources.qrc`), THUMB-001's two included. This SPEC adds the Lucide `binary` icon — one file, one qrc line
  (the `SPEC-PALETTE-001`/THUMB shape).
- README rows move in the sync phase: the `F3` bullet's non-text sentence
  (`README.md:106`), the keyboard table's `F3`/`F4` row (`:200`) gains
  `Shift+F3`, and the viewer bullet names the hex view.

## §9 The SPECs in flight, and the coexistence answer

- **`SPEC-THUMB-001`** (`depends_on`, kept): **merged** — `status:
  implemented`, its sync not yet closed. Its rewrite of `showViewer` (the
  exact function this SPEC inserts a branch into), `ImageViewerWindow`
  and its `tests/mainwindow.cpp` slots and helpers are on `main`, and
  every §4/§8 citation is read there. `depends_on` stays for one reason:
  the run gate's depends-on pre-flight checks strict fulfillment
  (`status: completed`), and THUMB-001 reads `implemented` until its sync
  closes. No code wait remains (an `--ignore-deps` override is the
  owner's call, not this plan's).
- **`SPEC-TABS-001`** (merged, `efb7a99`) — already in the `main` this
  revision re-pinned: it added the `reopenTab` field to
  `MainWindow.h`'s `Actions` struct (the field this SPEC's `hexView`
  sits beside), +33 lines to `MainWindow.cpp` (its `createActions` and
  `createMenus` hunks, +2 in `closeEvent`), +104 lines and +3 slots to
  `tests/mainwindow.cpp`, +2 to `CMakeLists.txt`.
- **`SPEC-COLS-001`** (merged, `7e5cc5d`, after TABS) — also in the
  re-pinned `main`: +17 lines to `MainWindow.cpp` (its column-chooser
  block) and +123 lines and +3 slots to `tests/mainwindow.cpp`;
  `MainWindow.h` and `CMakeLists.txt` untouched.
- **`SPEC-EDIT-001`** (planned, committed, waits for the owner's
  decisions): no `depends_on` — the hex view is a **separate window that
  has neither EDIT-001's line-number margin nor its find bar**, and this
  SPEC opens, edits and watches no `ViewerWindow`. The only shared file is
  `CMakeLists.txt`'s viewer block: EDIT inserts its two lines between
  `Highlighter.h` and `ViewerWindow.cpp`, this SPEC its four before
  `Highlighter.cpp` — adjacent, textual, resolved by whoever merges
  second (the same discipline EDIT-001's §0 records for its THUMB
  adjacency). Either order works; the second merger re-reads.
- **`SPEC-PREVIEW-001`** (merged): added `src/viewer/PreviewPane.{h,cpp}`
  to the viewer block of `CMakeLists.txt` (`:115-116`) and its
  `quickPreview` action to `MainWindow` — the same files as §H, different
  regions. It does not route through `showViewer` and does not change
  what `F3` opens; whoever merges second re-reads. FLAT-001, ARCH-001,
  ARCH-002, SEARCH-001, DND-001, COMPARE-001 and RENAME-001 merged too:
  none touches `src/viewer` or the lines of §H beyond shifting them.
- **`SPEC-PALETTE-001`** (planned, waits for THUMB): also edits
  `MainWindow.{h,cpp}` — its palette action, View-menu entry and
  `gatherCommands` touch `createActions`/`createMenus` regions adjacent to
  this SPEC's File-menu line and `Actions` field. Textual adjacency, no
  semantic overlap (the palette reads menus at open, so a hex action
  added to the File menu joins the palette with no palette change);
  whoever merges second re-reads.
- **`SPEC-UNDO-001`** (merged; `status` still `planned` in its spec.md
  at this revision): it modifies `MainWindow.{h,cpp}`, `PaneWidget.{h,cpp}` and
  `CMakeLists.txt` — the same files as §3/§H here, different regions
  (its undo/redo actions). Textual adjacency; whoever merges second
  re-reads. Nothing of `src/viewer` is its ground.
- `SPEC-SORT-001`, `SPEC-PANELS-001`, `SPEC-DIRCMP-001`,
  `SPEC-CLIPHIST-001`, `SPEC-FLAT-001`, `SPEC-ARCH-001` (plans in this
  checkout): none touches `src/viewer` or the lines this SPEC changes
  (their briefs put them in `src/panels`, `src/ops`, `src/tools`).

## §10 Qt facts the run confirms at M0 before any edit

None is load-bearing enough to write code against blind; each has a
stated fallback (plan.md §L).

1. **Lazy model/view.** A `QTableView` asks `data()` only for the cells
   it shows (plus the handful a scroll brings in), and `rowCount()` may
   be huge — the view never walks it (**Qt fact**; the counting probe:
   a model on a 1 MiB file through a real table offscreen reads a few
   pages while a whole read would read 256; a throwaway model may claim
   `rowCount()` near `INT_MAX` to see the scrollbar survive it). This
   is the one §10 fact whose fallback is coarse (plan.md §L H-11): if
   the probe surprises, the design reverts toward the rejected
   hand-painted `QAbstractScrollArea` (plan.md §B) — a re-plan decision
   for the owner, never a silent change.
2. **`QFile::seek(qint64)` + `read(n)`** returns the bytes at the offset
   (Core; the content probe rides AC-002's far-row reads).
3. **Built-in key walk.** `QAbstractItemView::keyPressEvent` moves the
   current index for Up/Down/Left/Right/PageUp/PageDown/Home/End
   (`MoveUp`/`MoveHome`/`MoveEnd`/`MovePageUp`/`MovePageDown`...) and
   with `SelectRows` the whole row follows (**Qt fact**; probed offscreen:
   which of the six keys move, and that Page steps are exact enough to
   assert; fallback: a thin `QTableView` subclass with its own
   `keyPressEvent` — the documented override, and the window already
   owns the pattern `ViewerWindow.cpp:210-217`).
4. **Selection read-back.** `selectionModel()->selectedRows()` returns
   the marked rows; their order is probed (and sorted before copying
   regardless — the copy does not depend on it) (**Qt fact**).
5. **Shortcut scope.** An action `addAction`ed to the hex window fires
   for its `Ctrl+C` while that window has the keyboard, and the main
   window's own `Ctrl+C` (a `WidgetWithChildrenShortcut` on the file
   lists, `MainWindow.cpp:421-432`) stays put — shortcut contexts are per
   top-level window, as `SPEC-EDIT-001` argues for its `Ctrl+F`
   (research §8-5 there) (**Qt fact**; AC-007 is the loud confirmation;
   fallback: `WidgetWithChildrenShortcut` on the table).
6. **Fonts and the text size.** `QFontDatabase::FixedFont` is fixed-pitch
   and its `horizontalAdvance` is uniform, so column widths computed from
   it align (**Qt fact**); what `Theme::applyTextScale`'s loop
   (`Theme.cpp:357-359`) leaves on the viewer's `m_text` and on the hex
   table after a zoom is **probed on both**, and the answer is mirrored
   — if the loop's overwrite breaks the fixed family, the hex window
   keeps the family and takes only the size (a `FontChange` guard), the
   requirement's "sized as the app's text size sizes the viewer's text"
   still holding (H-4).
7. **Offscreen paint smoke.** `grab()` of the table shows painted pixels
   (the house's smoke assertion, EDIT-001 plan §B/AC-001's pattern).

## §11 Confidence and gaps

Confirmed by reading the code this session: §1-§9, and the emptiness of
§2 (grepped) and §6 (grepped). Measured today: §7's baselines.

Not confirmed (no build, no probe in the plan phase): all of §10 — each
is probed at M0 before a test is written, and the seams are chosen so a
differing probe answer changes a helper, not a requirement.

Also recorded, not verified here:

- Real multi-gigabyte behaviour (no multi-GB file is made by the tests;
  the laziness proof is the counted reads of §10-1 on a 1 MiB file, and
  the scroll of a hundreds-of-millions-row model is a person's hand check
  on a real big file, recorded in `progress.md`).
- The scrollbar's behaviour at row counts near `2^31` is probed only with
  a throwaway fake model, never in the suite (a real file that size is
  not made in a test).
- Windows system reservations of `Shift+F3` (§6; a hand check).
- The painted look under every scheme (the grab smoke + the color seams
  are the tests' share; the look is a person's check on macOS, as
  `SPEC-VIEW-001` and EDIT-001 do).
