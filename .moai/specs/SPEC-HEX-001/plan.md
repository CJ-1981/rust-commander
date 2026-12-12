# SPEC-HEX-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` (the roadmap's M holds;
re-judged here): eleven files change or are created in the run (§N), the
rough size is about 400 product lines and 450 test lines — inside M's
bands (5-15 files, 300-1000 LOC); Tier S is exceeded by file count and
size together. Requirements 11 and acceptance criteria 11 against M's
ceiling of 16/16. Route A (main-direct, late-branch: nothing created at
plan time). Development mode: `tdd` (`quality.yaml`
`constitution.development_mode`), RED -> GREEN -> REFACTOR, requirement
by requirement.

Line numbers are those of `main` at `19cf76c` (2026-12-12), re-pinned at
the plan-audit revision: `main` already carries SPEC-TABS-001, COLS-001,
THUMB-001, UNDO-001, PREVIEW-001, FLAT-001, ARCH-001/002, SEARCH-001,
DND-001, COMPARE-001 and RENAME-001 — the earlier draft pinned `b5fdc0b`
(content-identical then to `5316d24`), and those merges shifted the
`MainWindow`, `tests/mainwindow.cpp` and `CMakeLists.txt` lines after it.
The working tree has no `src/` or `tests/` entry. **They are re-read at
the start of the run** (§0, M0). Every citation was read in the source
this session; what rests on Qt documentation or memory is marked
"Qt fact" in `research.md` §10 and is probed at M0 before any edit.

## §0 Precondition: which `main`, and the SPECs in flight

- **`SPEC-THUMB-001`** (**merged**; `status: implemented`, its sync not yet
closed): its rewrite of `showViewer` is on `main`
(`MainWindow.cpp:1216-1232` — the exists/isFile gate, the picture branch,
  the text fallback), and so are `ImageViewerWindow.{h,cpp}`, THUMB's
  slots and helpers in `tests/mainwindow.cpp` and its two test programs.
  This SPEC builds on exactly that: the hex branch goes between the
  picture branch and the text fallback of the function as it stands on
  `main`. **`depends_on` is kept**, for one reason: the run gate's
  depends-on pre-flight checks strict fulfillment (`status: completed`),
  and THUMB-001 is `implemented` — its sync may still touch `README.md`
  and the SPEC folder. No code wait remains; the run starts when THUMB-001
  reads `completed` (an `--ignore-deps` override is the owner's logged
  call, not this plan's).
- **`SPEC-EDIT-001`** (planned, committed, waits for the owner's
  decisions and its audit): no `depends_on` — the hex view is a separate
  window that has neither EDIT-001's line-number margin nor its find
  bar, and this SPEC opens, edits or watches no `ViewerWindow`
  (`research.md` §1, §9). The only shared file is `CMakeLists.txt`'s
  viewer block: EDIT inserts its two lines between `Highlighter.h` and
  `ViewerWindow.cpp` (its plan §H), this SPEC its four before
  `Highlighter.cpp` (§H here) — adjacent, textual, resolved by whoever
  merges second; either order works. No EDIT decision is contradicted:
  nothing here adds a mode, a branch or a key to the text window.
- **`SPEC-TABS-001`** (merged, `efb7a99`) and **`SPEC-COLS-001`**
  (merged, `7e5cc5d`, after TABS): both are already in the `main` the
  lines above were re-pinned on, and both edit the §H files. TABS-001
  added the `reopenTab` field to `MainWindow.h`'s `Actions` struct (the
  struct this SPEC adds `hexView` to; the field sits at `:72`, the
  struct `:27-94`), +33 lines to `MainWindow.cpp` (its `createActions`
  and `createMenus` hunks, +2 in `closeEvent`), +104 lines and +3 slots
  to `tests/mainwindow.cpp` (Totals 52 → 55), +2 to `CMakeLists.txt`.
  COLS-001 added +17 lines to `MainWindow.cpp` (its column-chooser
  block, one hunk in the constructor region) and +123 lines and +3
  slots to `tests/mainwindow.cpp` (55 → 58); `MainWindow.h` and
  `CMakeLists.txt` it left alone. The §H citations carry the merged
  numbers; M0 re-reads them once more on the run's `main`.
- **`SPEC-PREVIEW-001`** (merged): added `src/viewer/PreviewPane.{h,cpp}`
  to the viewer block of `CMakeLists.txt` (`:115-116`) and its
  `quickPreview` action to `MainWindow` — the same files as §H, different
  regions. It does not route through `showViewer` and does not change
  what `F3` opens; whoever merges second re-reads. FLAT-001, ARCH-001,
  ARCH-002, SEARCH-001, DND-001, COMPARE-001 and RENAME-001 merged too:
  none touches `src/viewer` or the lines of §H beyond shifting them.
- **`SPEC-PALETTE-001`** (planned, waits for THUMB): its palette action,
  View-menu entry and `Actions` field sit adjacent to this SPEC's File
  menu line and `Actions` field in `MainWindow.{h,cpp}` — textual
  adjacency, no semantic overlap (the palette reads the menus at open,
  so a File-menu hex action joins it with no palette change). Whoever
  merges second re-reads.
- **`SPEC-UNDO-001`** (merged; `status` still `planned` in its spec.md
  at this revision): it modifies `MainWindow.{h,cpp}`, `PaneWidget.{h,cpp}` and
  `CMakeLists.txt` — the same files as §H, different regions (its
  undo/redo actions). Textual adjacency; whoever merges second
  re-reads. Nothing of `src/viewer` is its ground.
- `SPEC-SORT-001`, `SPEC-PANELS-001`, `SPEC-DIRCMP-001`,
  `SPEC-CLIPHIST-001`, `SPEC-FLAT-001`, `SPEC-ARCH-001` (plans in this
  checkout): none touches `src/viewer` or the lines of §H.
- Before M0: the roadmap's "In progress" row for this SPEC exists (added
  2026-12-05); `git status --porcelain` shows no `src/` or `tests/`
  entry; the §I baselines are re-measured on the run's `main`.

## §A Context

See `spec.md` §A-§B and `research.md`. One small model class
(`HexModel`), one window (`HexWindow`), one action with one shortcut and
one File-menu entry, one branch in `showViewer`, one close-cascade loop,
one icon. Nothing in `ViewerWindow`, `Highlighter`, `Theme`, `Settings`,
`Dialogs`, the panes, the operations or the tools changes; `ViewerWindow`
is called for the hand-over, never edited.

## §B Decision 1 (most likely to change): hex is a window of its own, and the table is a model-backed `QTableView`

**A separate window**, sibling of `ViewerWindow` and `ImageViewerWindow`:

```cpp
class HexWindow : public QWidget {          // src/viewer/HexWindow.h
public:
    static HexWindow *open(const QString &path, Dialogs &dialogs, QWidget *parent);
    HexWindow(const QString &path, Dialogs &dialogs, QWidget *parent = nullptr);
    QString filePath() const { return m_path; }
    QTableView *table() const { return m_table; }   // the tests' seam
    HexModel *model() const;                        // and the counting seam
protected:
    void keyPressEvent(QKeyEvent *event) override;  // Esc, Shift+F3
    // private: the Text/Hex control, the copy action, the fallback row,
    // the hand-over; static bool looksText(const QString &path);
};
```

- **Why separate, not a mode inside `ViewerWindow`:** every feature
  `SPEC-EDIT-001` adds attaches to the text widget — the margin is a
  `QPlainTextEdit` subclass, the find bar is text-only (its REQ-EDIT-001
  shows no numbers for a non-text file), the watcher arms for text only.
  A hex face inside that window would have to hide the bar, ignore the
  margin, answer the watcher — three interactions with a SPEC that is
  planned and committed, whose plan this one must not contradict. Hex
  out of the window shares none of it: **the hex window has neither the
  line-number margin nor the find bar**, and being read-only it asks
  nothing and watches nothing. The shape is the house's own: THUMB-001
  put images in a sibling window with a branch in `showViewer`, and the
  brief's "a new window or mode beside `ViewerWindow`" reads exactly
  this.
- **Why a model-backed `QTableView`, not a hand-painted
  `QAbstractScrollArea`** (the alternative that came closest): the
  model/view contract is the brief's whole demand — the view asks
  `data()` only for the cells it shows (**Qt fact**, probed at M0), and
  `rowCount()` is a virtual number, so a six-hundred-million-row file
  costs nothing until a row is looked at. Navigation, row marking and
  the scrollbars come from the view class; the app's own lists live on
  model/view already (`FileModel` + `FileProxyModel` under `FileView`).
  The hand-painted widget would control the row drawing more finely but
  would re-implement the keyboard walk, the selection model, the
  scrollbar mapping and the pixel-to-row arithmetic, each with its own
  tests — more surface than the feature needs, and every one of its
  behaviours a place to be subtly wrong. **Rejected:** a hex mode inside
  `ViewerWindow` (above); a `QTextEdit`/`QPlainTextEdit` full-text dump
  (reads everything — against the brief's one real requirement); a
  `QTableWidget` (an item-based copy of the model, without the laziness
  contract).
- **The row is three cells**: column 0 the offset string, column 1 the
  sixteen hex pairs, column 2 the characters with the placeholder. One
  renderer produces all three strings for a row; `data()` shows them and
  `Ctrl+C` copies them — the copy is by construction the text shown
  (REQ-HEX-007). Widths come from the fixed font's metrics
  (`QFontDatabase::FixedFont`, the viewer's own font,
  `ViewerWindow.cpp:74`); headers are hidden (the columns are
  self-describing), alternating rows on (the style sheet's
  `alternate-background-color`, `Theme.cpp:151-155`).
- Rejected also: putting the offset into the view's vertical header (it
  would not carry the hex/character columns' colors, and the vertical
  header is the wrong place for a column of data the copy needs).

## §C Decision 2: the lazy reads, the cache, and the seam the count test holds

`src/viewer/HexModel.{h,cpp}` — a `QAbstractTableModel` over a path:

- **Pages of `kPageSize = 4096` bytes** (256 rows). `data()` asks the
  page cache; a miss reads `QFile::seek(page)` + `read(kPageSize)`
  (Core; the seek-and-read probe rides AC-002's far-row reads). The
  cache is a `QHash<qint64, QByteArray>` with a FIFO eviction at
  `kMaxPages = 128` (512 KiB): a session that walks a multi-gigabyte
  file does not grow it. One `QFile` member, kept open while the window
  lives, re-seeked per page — the file is opened
  `QIODevice::ReadOnly` once and never written. The plan's expectation
  on every platform is that viewing never stops another program from
  writing the file (a re-read sees what is there now); on Windows,
  whether another program can write or delete the file while this
  handle holds it is Qt's share mode, not probed from this tree — a
  person's Windows hand check is recorded beside H-10's. The size is
  taken once at open: a file that grows afterwards shows the size it
  had; one that shrinks renders what its pages now return.
- **Rows**: `rowCount = (size + 15) / 16` as `int`; the size was capped
  at open — a file beyond `kMaxHexBytes = 2'147'483'647 * 16` (about
  32 GiB, the `int` row ceiling) never becomes a model; it is refused
  at the window with REQ-HEX-009's answer, whose message names the size
  — the file is readable, and the fallback says too large, not
  unreadable. The ceiling constant sits where the cap is written, with
  the `@MX:NOTE` of §O.
- **The renderer**: `rowBytes(row)` gives up to 16 bytes;
  `offsetText(row)` is the offset in lowercase hex, zero-padded to at
  least 8 digits (wider when the file's last offset needs more — the
  digit count is computed once from the size); `hexText(row)` the pairs,
  one space apart; `charsText(row)` the bytes as characters, each byte
  outside `0x20..0x7E` a `'.'`. A page read that comes back short or
  empty — the file shrank or was replaced after open; the kept-open
  handle keeps serving what is there now — renders what came back: a
  short row shows only the bytes that returned, and rows wholly past
  the new end render their offset with empty hex and character columns;
  no bytes are invented. The three are one function's outputs, so the
  copy of §F cannot drift from the view.
- **The seam**: `bytesRead()` (and `pagesLoaded()`) — the counters the
  model increments as it reads. AC-002 bounds them on a 1 MiB file:
  open, three screens of walking, and the bound still holds at a
  fraction of the pages a whole read would take (256 there). Marking
  reads nothing: select-all and rubber-band marking are ranges over row
  numbers, and a scrollbar drag reads only the pages of the rows it
  shows — `data()` is asked for nothing else; the copy is the one path
  that materializes rows, and §F bounds it. The brief's words, kept:
  the test needs no big file on disk — the count proves the laziness.
- Wording-level choices (the tests pin the behaviour, not the spelling;
  the owner may overrule cheaply): lowercase hex; the placeholder
  `'.'`; a single space between pairs; the offset column's minimum 8
  digits.

## §D Decision 3: the keys and the routing [NEEDS CLARIFICATION: the keys]

**Recommended: `Shift+F3`**, the Ferry key for this view. It is free —
grepped `src/`, `tests/`, `README.md` (`research.md` §6) — and it sits
beside `F3` on the keyboards the app targets. The action is
`a.hexView` ("Hex view", icon `binary`), made by the `make()` helper with
a tooltip (`MainWindow.cpp:366-378` is the pattern), put in the File menu
after Edit (`:774-776`), enabled exactly when the active pane's cursor
names an existing file and wired through that same gate: the handler
opens `HexWindow::open(pane()->cursorPath(), *m_dialogs, this)` only
when the path passes the `exists() && isFile()` check `showViewer`
applies (`:1216-1232`) — any file, text or not, never a folder. The gate
must be the action's own: the View action is enabled on a folder too
(`refreshActions`, `:1122`, the cursor rule) and only `showViewer`'s
body excludes folders, so `refreshActions` holds `a.hexView` out of the
cursor-enabled set unless the cursor names an existing file, and the
handler's check keeps it inert even if triggered. The house pins
folder behaviour by test — `reviewViewOnAFolderOpensNothing`
(`tests/mainwindow.cpp:1282`) asserts `F3` on a folder opens nothing;
AC-005 does the same for `Shift+F3`. Inside the hex window the same key
does the hand-over of §G (it cannot mean "open hex" there — the window
is hex). Windows system reservations of `Shift+F3` were not probed in
this session: a person's check on Windows is recorded in `progress.md`
(H-10).

The alternative for the owner: `Ctrl+Alt+H` (free **in the app**, but
`Cmd+Option+H` is macOS's Hide Others — a collision this plan does not
want to bet on), or no key at all (menu-only; discoverable but not
keyboard-first, which this app is).

**The routing** in `showViewer` (`MainWindow.cpp:1216-1232`, THUMB-001's
shape, on `main`), after THUMB's image branch and before the text fallback:

1. a picture -> the image viewer (THUMB-001's branch, untouched);
2. **a file that is not text -> the hex window** (`HexWindow::looksText`
   says which: the same 8 KiB zero-byte rule the viewer itself applies,
   `ViewerWindow.cpp:26`, `:34-37` — the original is private, so the
   rule is restated in `HexWindow.cpp` with an `@MX:NOTE` tying the two,
   §O);
3. the rest -> `ViewerWindow::open` as today.

The `F3`-shows-hex-for-non-text default itself is Decision 4. The
command line's `view`/`edit` words (`CommandLine.cpp:165`, dispatched at
`MainWindow.cpp:1014-1019`) route through `showViewer` and inherit the
branch without a change of their own; no `hex` word is added (out of
scope, `spec.md` §G).

## §E Decision 4 [NEEDS CLARIFICATION: what F3 shows for a non-text file]

**Recommended: hex, with the open-with button still there**
(REQ-HEX-004). Reasons: the brief asks for exactly this decision and
names hex as the default; the placeholder's whole message ("This file is
not text") is strictly less than what the hex window shows — the bytes
themselves, which is the honest answer to "what is in this file"; the
button survives, so nothing the placeholder offered is lost; and the
unreadable file keeps its own message (REQ-HEX-009). The cost:
`README.md:106`'s sentence — "A file that is not text is not shown; a
button opens it with its application instead" — changes in the sync
phase, and `F3`'s answer for a binary is a new window where it was a
note. The alternative for the owner: keep the placeholder as F3's
answer and open hex only by `Shift+F3` (the README unchanged; two keys
to learn for the same file; the hex window becomes a feature only its
key users find). The test that pins it: AC-004 in `tests/mainwindow.cpp`,
THUMB's routing-test pattern.

## §F Decision 5 [NEEDS CLARIFICATION: the copy format]

**Recommended: the row as shown** (REQ-HEX-007) — offset, hex pairs,
characters, one line per marked row, top to bottom. Reasons: what you
copy is what you see (one renderer, §C, so no second formatter to keep
honest); the offset makes a paste self-locating in a report or a
message; it is the shape every hex dump pastes. The alternatives for the
owner: hex pairs only (a paste another tool can re-read, at the cost of
the characters); the raw bytes themselves (not honestly expressible as
clipboard text — it would need the binary MIME form, a machine boundary
this window does not cross); a per-copy choice (a mode this window does
not want). With no row marked, `Ctrl+C` puts nothing (stated in the
requirement; the cursor row is not copied implicitly — the file list's
own rule: nothing marked, nothing copied).

**The bound** `[NEEDS CLARIFICATION: the copy bound]`. Rendering N
marked rows reads ceil(N·16 / 4096) pages and builds N clipboard lines
on the GUI thread, so an unbounded copy of a select-all on a big file
would be the whole read REQ-HEX-002 forbids. **Recommended default: a
copy is limited to the first 4,096 marked rows** — the unit is rows;
at sixteen bytes a row that is 64 KiB of the file's bytes, so the same
bound in either unit. A larger marking copies its first 4,096 rows,
top to bottom, and the window's note says the copy was cut at the
bound (`kMaxCopyRows = 4096` in `HexWindow`, beside the copy action).
Select-all itself reads nothing — it marks a range (§C) — so nothing
in the copy path ever walks every page: the bounded copy reads only
the 32 pages its 4,096 rows need. The constant is the owner's to set
(alternatives: a byte-based bound — the same 64 KiB by another name;
copy restricted to the rows the view shows, refusing the beyond-screen
marking). Pinned by AC-007's bound case.

## §G Decision 6 [NEEDS CLARIFICATION: the switch and the hand-over]

**Recommended: the Text / Hex control in the hex window's header row,
and hand-over.** The control is two checkable buttons, Hex down while
hex is shown; choosing Text (or pressing `Shift+F3` while the window has
the keyboard) opens `ViewerWindow::open(m_path, Mode::View, m_dialogs,
parentWindow)` and closes the hex window — one hand-over at a time, not
a per-file dedup: a file already open as a text window gains a second
one showing the on-disk bytes, exactly as a second `F3` does today
(stacked windows are house-tolerated). Reasons: "two faces of one
viewer" without making `ViewerWindow` carry a hex mode (§B); hand-over
keeps the screen quiet — the alternative (both windows stay open)
leaves two windows for one file that the user closes twice; the app
tolerates stacked windows (a second `F3` opens a second viewer today,
and THUMB's tests count them), but "switch" says one leaves. A
non-text file handed over shows what the text viewer shows for it
today — the placeholder and the button (REQ-HEX-008's last clause).
**The hand-over asks nothing itself** (REQ-HEX-008; `dialogs.questions`
stays empty in AC-008): it opens a fresh viewer in `Mode::View` — never
an editor — and closes only the hex window; no other window on the file
is closed or touched. A file already open as an **editor with unsaved
changes** keeps them: the editor stays shown with its modified text,
its close question is the pre-existing `ViewerWindow` behaviour and
comes when *that* editor closes — the text-to-hex route's own first
step is the same question (`Esc` on an unsaved editor asks first,
`ViewerWindow.cpp:210-217`, unchanged here). The text window has **no**
way back to hex except `Esc` -> list -> `Shift+F3`, which is accepted
and stated here: adding a switch to the text viewer would touch
`ViewerWindow` — EDIT-001's file — for a path the Esc-and-key route
already serves. (That asymmetry is the honest cost of keeping
EDIT-001's ground untouched; the owner may send it the other way at the
plan review — the change is one `addAction` in `ViewerWindow.cpp:133-136`'s
block and one line of `plan.md` §0.)

Decided small, without a marker (the tests pin behaviour, not looks):
the window opens 760×560 like its siblings (`ViewerWindow.cpp:70`,
`ImageViewerWindow.cpp:139-142`, on `main`); the title is
"`name — Hex viewer`" (the `updateTitle` shape, `ViewerWindow.cpp:219-225`);
the fallback row is the ImageViewerWindow's shape — message and button,
the window stays and its keys work (`research.md` §4); the open-with
button does not close the window (the image viewer's choice, not the
text viewer's); a zero-byte file is a readable file with zero rows (an
empty table, not the fallback); go-to-offset stays out (`spec.md` §G —
the brief's recommended default, recorded here for the owner).

## §H File-by-file plan (file:line before the edit; re-read on the run's `main`)

| File | Site | Change |
|---|---|---|
| `src/viewer/HexModel.h` [ADD] | — | `QAbstractTableModel`: ctor(path) (opens ReadOnly, caps the size at `kMaxHexBytes`); `rowCount` (the int arithmetic of §C), `columnCount` 3; `data()` — DisplayRole via the renderer, ForegroundRole (`Theme::muted()` for the offset column, the palette's text color for the two byte columns — per-cell roles; two-tone painting *inside* the characters column is rejected, §M); `bytesRead()` / `pagesLoaded()`; `filePath()`; the page cache members, `kPageSize`, `kMaxPages`, `kMaxHexBytes` |
| `src/viewer/HexModel.cpp` [ADD] | — | the renderer (`offsetText`/`hexText`/`charsText` of §C); the page load (`seek`+`read`, the counters); the FIFO eviction; the size cap and the open failure surfaced to the window |
| `src/viewer/HexWindow.h` [ADD] | — | the class of §B: `open()`, `filePath()`, `table()`, `model()`; `keyPressEvent` (Esc closes, `Shift+F3` hands over); `static bool looksText(const QString &path)` — the 8 KiB rule restated (`@MX:NOTE`, §O); private: table, model, the Text/Hex control, the copy action and `kMaxCopyRows` (§F), the note label, the fallback row, the hand-over |
| `src/viewer/HexWindow.cpp` [ADD] | — | construction: `WA_DeleteOnClose`, `resize(760, 560)`; the fixed font on the table (`ViewerWindow.cpp:74`'s line); table config — `SelectRows` + `ExtendedSelection`, headers hidden, alternating rows, no gridlines, widths from the font metrics; the Text/Hex control (object names `hexTextFace` / `hexHexFace`); the copy action (`Ctrl+C`, `addAction` — the Save pattern `ViewerWindow.cpp:133-136`): the marked rows sorted and rendered, capped at `kMaxCopyRows` with the note saying so (§F); the fallback row (message + open-with button, `Shell::open`, the ImageViewerWindow shape); the hand-over (`ViewerWindow::open` + `close()`); Esc/`Shift+F3` in `keyPressEvent` (the image viewer's order, `research.md` §4) |
| `src/app/MainWindow.h` `Actions` `:27-94` (TABS-001's `reopenTab` sits at `:72`) | `QAction *hexView = nullptr;` after `edit` (`:30`) |
| `src/app/MainWindow.cpp` [MODIFY] | beside `:385` | `a.hexView` by `make()` ("Hex view", icon `binary`, `Shift+F3`, tooltip by the factory), wired through the §D gate: `HexWindow::open(pane()->cursorPath(), *m_dialogs, this)` only when the path `exists() && isFile()` — a folder or a missing path opens nothing |
| | `refreshActions` `:1122` | `a.hexView` enabled only when the cursor names an existing file — not the bare cursor set |
| | `createMenus` `:774-776` | `file->addAction(a.hexView);` after `a.edit` |
| | `showViewer` `:1216-1232` | after THUMB's image branch: `if (!HexWindow::looksText(absolute)) { HexWindow::open(absolute, *m_dialogs, this); return; }` — then the text fallback as it stands |
| | `closeEvent` `:1504-1524` | a `findChildren<HexWindow *>()` close loop beside the viewer loop (`:1507-1512`), asking nothing |
| `resources/icons/binary.svg` [ADD] | — | the Lucide `binary` icon; the source named in a header comment as the others do |
| `resources/resources.qrc` [MODIFY] | the icons list | one `<file>icons/binary.svg</file>` line |
| `CMakeLists.txt` [MODIFY] | viewer block `:113-120` | the four `HexModel`/`HexWindow` lines at the top of the block (`HexM` < `Hig`); the block is at `:113-120` on today's main (the drafts' `:60-63` moved under TABS, COLS, PREVIEW and THUMB) — M0 re-reads |
| | `APP_TESTS` `:212-214` | `hex` added (→ 25 programs on every platform, 26 on Apple) |
| `tests/hex.cpp` [ADD] | — | the new program: the fixture (a temp dir, known byte files), an `initTestCase` and no `cleanupTestCase` — the house shape (`tests/mainwindow.cpp:215`, `:329`), so every hex Totals is **slots + 1** (m-2's pin) — 8 slots (§I), `QTEST_MAIN`, `hex.moc` |
| `tests/mainwindow.cpp` [MODIFY] | slots block | +3 slots (§I) and the `hexViewsFor` helper beside THUMB's `imageViewsFor` (`tests/mainwindow.cpp:162-175`) |

Not modified: `ViewerWindow.{h,cpp}` (called at the hand-over, never
edited), `Highlighter.{h,cpp}`, `Theme.{h,cpp}`, `Settings.{h,cpp}`,
`Dialogs.{h,cpp}`, everything under `src/panels`, `src/ops`,
`src/tools`, `resources/` beyond the one icon, other test programs,
`README.md` (sync phase).

## §I The tests (RED -> GREEN) and the expected totals

Eleven new slots: eight in the new `tests/hex.cpp`, three in
`tests/mainwindow.cpp`. The hex fixture holds known-byte files — a small
one whose every byte is chosen (`"Ned sits in a box"`-style rows), a 1
MiB file for the laziness and navigation bounds, a non-text file (the
`text first\0 then not` pattern, `tests/viewer.cpp:289`), a missing
path — and a `ScriptedDialogs` (`tests/helpers.h:90-132`; the window
asks nothing of it, the hand-over's viewer does). Windows are opened by
`HexWindow::open` directly (like every `ViewerWindow` test,
`tests/viewer.cpp:146`), shown offscreen, closed with
`QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete)`
(the house pattern, `tests/viewer.cpp:150`). Keys go through
`QTest::keyClick` on the table and the window; the scheme sweep through
`TempTheme` (`tests/viewer.cpp:48-51`); the clipboard through
`QGuiApplication::clipboard()` (`test_clipboard` is green offscreen,
`research.md` §7); the routing slots through THUMB's fixture helpers and
a `hexViewsFor` scan of `QApplication::topLevelWidgets()`.

| M | AC | Slot |
|---|---|---|
| M1 | AC-001 | `rowsAreOffsetHexPairsAndCharacters` (hex) — a 17-byte file: 2 rows; row 0's offset `00000000`, its 16 pairs and characters exactly the renderer's strings, read back through `data()`; row 1 offset `00000010`, one pair, one character — the short last row holds only the file's bytes; the three columns' roles and the placeholder (`'.'` over a `\0` and a `\xE9`) on a second file |
| M1 | AC-002 | `onlyTheRowsShownAreRead` (hex) — the 1 MiB file: after open+show, after walking to the middle, after walking on, `pagesLoaded()` stays under 16 while a whole read is 256, and `bytesRead()` is bounded with it; a far row's cells equal the file's bytes at its offset (the seek probe); then `data()` over enough distinct pages to pass `kMaxPages` (128): `pagesLoaded()` stays at 128 — the FIFO evicted and the bound held; then the file is truncated by the test and a far row's cells are re-read: the offset renders, the hex and character columns render empty — the short page shows what is there now; select-all and a scrollbar-drag walk read nothing beyond the shown pages (the counters do not move) |
| M1 | AC-003 | `nothingInTheHexWindowChangesTheFile` (hex) — open, walk the keys, mark rows, `Ctrl+C`, close: `onDisk()` equal at every step; reopened and closed again, still equal |
| M2 | AC-006 | `theKeysWalkTheRows` (hex) — Down, Down, Up land on rows 0, 1, 2, 1 (Qt fact §10-3 probed at M0; fallback: the subclass's own key walk, §L H-3); PageDown/Up step and step back by more than one row and land on the same row again; Home 0; End the last row (255 on a 4096-byte file); past either end the row stays |
| M2 | AC-007 | `markedRowsCopyAsShown` (hex) — rows 0 and 2 marked through `selectionModel()` (`Rows` command): `Ctrl+C` puts exactly the two rendered lines on the clipboard, top to bottom; `Shift+Down` extends the marking; the clipboard cleared, nothing marked, `Ctrl+C`: the clipboard stays cleared; then select-all on a file of more than `kMaxCopyRows` rows (a 70 KiB fixture file): `Ctrl+C` puts exactly the first 4,096 rendered rows, the note says the copy was cut at the bound, and `pagesLoaded()` shows only the rows' pages were read — not the file's 18 pages beyond them |
| M2 | AC-009 | `aFileThatCannotBeReadSaysSoAndOffersItsApplication` (hex) — a missing path: the message label (a could-not-be-read text), the open-with button (found by text), an empty table; a key is pressed: the window is still shown, the message and the button are unchanged, the table still has no rows; Esc closes it (nothing crashed); a zero-byte file: no fallback, an empty table, the offset column still there |
| M2 | AC-010 | `theSchemePaintsItAndTheFixedFontSizesIt` (hex) — through `TempTheme` over the nine schemes (`tests/viewer.cpp:70-80`): the offset/placeholder cells' `ForegroundRole` is `Theme::muted()` at that moment, the byte cells the palette's text color; `font()` is the fixed font (family equal to `QFontDatabase::systemFont(FixedFont)`'s); one `grab()` whose strip is not one uniform color (the paint smoke); the scheme's selection colors are a person's check on macOS (`acceptance.md` §D.4) |
| M3 | AC-008 | `theSwitchHandsOverToTheTextViewer` (hex) — a text file: Text chosen by clicking `hexTextFace`: a `ViewerWindow` for the same path is shown, the hex window is gone (the `QPointer` + `DeferredDelete` pattern), the viewer holds the text; again from a fresh window via `Shift+F3` on it; a non-text file: the hand-over's viewer shows the placeholder (`isText()` false); a file also open as an editor with its text changed and unsaved: the hand-over still runs — the fresh viewer is shown, the hex window is gone, the editor keeps its unsaved text shown, and `dialogs.questions` is empty (the hand-over asked nothing; the editor's own close question is untouched `ViewerWindow` behaviour) |
| M3 | AC-004 | `aFileThatIsNotTextOpensAsHexOnF3` (mainwindow) — the non-text file under the cursor: `F3` opens one `HexWindow` for it (`hexViewsFor` 1, `viewersFor` 0) and the window carries the open-with button; a text file under the cursor: `F3` opens the `ViewerWindow` (`viewersFor` 1, `hexViewsFor` 0) — THUMB's routing-test shape (`f3OpensAnImageInTheViewerEnterStillTheApp`, `tests/mainwindow.cpp:1580` on `WT-thumb-images`, read 2026-12-05) |
| M3 | AC-005 | `shiftF3OpensHexForAnyFile` (mainwindow) — `Shift+F3` on a text file and on a picture (THUMB's `writePicture`): a hex window each, the text viewer and the image viewer not opened by *this* key; the action reads back disabled when the pane has no cursor; a folder under the cursor: the action reads back disabled and pressing it opens no window (the §D gate — the house's `reviewViewOnAFolderOpensNothing` shape, `tests/mainwindow.cpp:1282`, now for `Shift+F3`) |
| M3 | AC-011 | `theHexWindowsCloseWithTheWindow` (mainwindow) — a hex window open: `MainWindow::close()` returns true, the hex window is gone, `dialogs.questions` empty |

Baselines, re-measured 2026-12-12 offscreen (the `build/bin` binaries,
built 2026-12-06 07:22; HEAD `19cf76c` is a few CI-only commits newer,
none of them adding a slot to the programs below — the slot counts were
read in the sources and agree with the binaries for `test_mainwindow`
and `test_viewer`; the audit's 52, and the first revision's 58, were
measured on older trees). The Totals rule, pinned: **the house programs declare
`initTestCase` and no `cleanupTestCase`** (`tests/mainwindow.cpp:215`/
`:329`; none in `tests/viewer.cpp`), so a program in the house shape
totals its **declared slots + 1** — the rule `SPEC-PANELS-001` states.
`tests/hex.cpp` is written in that shape (§H), so:

- `test_hex` (new): 8 slots + `initTestCase` -> **`Totals: 9 passed,
  0 failed, 0 skipped`**.
- `test_viewer`: **`Totals: 25 passed, 0 failed, 0 skipped`**
  (measured). Unchanged by this SPEC — re-measured at M0.
- `test_mainwindow`: **`Totals: 83 passed, 0 failed, 0 skipped`**
  today — 82 slots + `initTestCase` (TABS-001 and COLS-001 took it to
  58, THUMB-001, DND-001, PREVIEW-001, UNDO-001 and the rest to 83).
  After: +3 slots -> `Totals: 86` on today's baseline. **The absolute
  moves with every merge before the run; the delta +3 is the claim, the
  absolute is re-measured at M0.**
- Measured neighbours, unchanged by this SPEC: `test_clipboard`
  **4** (the offscreen clipboard ground), `test_panewidget` **81**,
  `test_fileview` **38** — the last disagrees with its source:
  `tests/fileview.cpp` at HEAD declares 53 slots + `initTestCase` (54 by
  the rule); the binary could not be rebuilt here, so M0 re-measures it.
- Suite: **24 programs** (`CMakeLists.txt:212-214`; 25 on Apple, where
  `spotlightsearch` joins) -> **25** with `hex` (26 on Apple).

RED per slot: M1's slots fail first on the compile error (no
`HexModel`), then on a stub's assertions; M2's on the missing window
pieces (the key walk, the copy, the fallback row); M3's on the missing
wiring (no routing, no hand-over, no close loop). GREEN per §H.

## §J Milestones

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit: on the run's `main`, re-read every cited line of §H; the offscreen probes of `research.md` §10 — lazy `data()` on a real table (1), `seek`+`read` (2), the view's key walk (3), `selectedRows` read-back (4), the `Ctrl+C` scope (5), the font after `applyTextScale` on `m_text` and on the table (6), the `grab()` smoke (7), a throwaway fake model claiming near-`INT_MAX` rows under the scrollbar; re-measure the §I baselines | §H lines and §I totals confirmed or corrected; the probe answers written into `progress.md` §E.2 |
| M1 | `HexModel` — the renderer, the pages, the counters, the cap; AC-001..003 | 3 hex slots green (Totals 4 = 3 slots + `initTestCase`) |
| M2 | `HexWindow` — the table, the keys, marking + copy, the fallback row, the colors and font; AC-006, 007, 009, 010 | 4 more hex slots green (Totals 8 = 7 slots + `initTestCase`) |
| M3 | The wiring — the action, the menu entry, `refreshActions`, the `showViewer` branch, the close cascade; the Text/Hex control and the hand-over; AC-008 (hex), AC-004, 005, 011 (mainwindow) | 1 hex + 3 mainwindow slots green (hex Totals 9; mainwindow 61 on today's numbers) |
| M4 | The icon and the qrc line, the full suite, the counts of §I, the scope and frozen-code checks (§K), the macOS and Windows hand checks recorded | `progress.md` §E |

Each milestone is RED -> GREEN -> REFACTOR on the requirements it
carries; no milestone starts before the previous one is green.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| hex | `QT_QPA_PLATFORM=offscreen ./build/bin/test_hex 2>&1 \| grep Totals` | `9 passed, 0 failed, 0 skipped` |
| viewer | `QT_QPA_PLATFORM=offscreen ./build/bin/test_viewer 2>&1 \| grep Totals` | `25 passed, 0 failed, 0 skipped` (unchanged; re-measured at M0) |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | before + 3 (86 on today's baseline of 83; M0's re-measured number + 3 is the gate) |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 60` | `0 tests failed` out of the suite's program count (25 on every platform, 26 on Apple) |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N |
| Frozen code | `git diff --stat -- src/viewer/ViewerWindow.h src/viewer/ViewerWindow.cpp src/viewer/Highlighter.h src/viewer/Highlighter.cpp src/app/Theme.h src/app/Theme.cpp src/app/Settings.h src/app/Settings.cpp src/app/Dialogs.h src/app/Dialogs.cpp src/panels src/ops src/tools` | empty |
| Viewer untouched | `git diff -- src/viewer/ViewerWindow.cpp \| grep '^-[^-]'` | nothing (and no `+` line either — the file is byte-identical) |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** TABS-001 and COLS-001's merges
  are already inside the pinned lines (§0), and THUMB-001's merge put
  its `showViewer` shape, its APP_TESTS programs, its viewer-block lines
  and `tests/mainwindow.cpp`'s helpers there too. Further merges
  (EDIT-001, PALETTE-001, THUMB-001's sync) can still shift them. M0 re-reads every §H citation on the run's `main`; the
  deltas (+8 hex slots, +3 mainwindow slots) are the claim, not the
  absolutes.
- **H-2 The row ceiling.** `QAbstractItemModel::rowCount` returns `int`;
  sixteen bytes a row caps the model at about 32 GiB. The cap is
  enforced at open (§C) and the refusal is REQ-HEX-009's answer; there
  is no 32 GiB test file — the guard is read in review, not tested
  (`acceptance.md` §D.4).
- **H-3 The view's built-in key walk offscreen.** The probe (§10-3)
  answers which keys move the current row and whether Page steps are
  exact; if they are not assertable, a thin `QTableView` subclass takes
  the six keys in its own `keyPressEvent` — the documented override, no
  re-plan — and AC-006 pins the same behaviour either way.
- **H-4 The text-size zoom and the fixed font.** `applyTextScale`'s loop
  (`Theme.cpp:357-359`) sets the app font on every widget; its comment
  claims monospaced views keep theirs, the code exempts nothing. The M0
  probe reads what lands on the viewer's own `m_text` and on the hex
  table; the requirement is written on the seam — "sized as the app's
  text size sizes the viewer's text" — so the answer is mirrored, and if
  the overwrite breaks the fixed family the hex window re-asserts the
  family keeping the scaled size (a `FontChange` guard), recorded in
  `progress.md`. Whatever the viewer does, hex does the same.
- **H-5 `Ctrl+C` scoping.** The main window's own `Ctrl+C` is a
  `WidgetWithChildrenShortcut` on the file lists
  (`MainWindow.cpp:421-432`) and must not fire for the hex window's
  copy; per-window shortcut scope is the expectation (§10-5) and AC-007
  is the loud confirmation; the fallback is `WidgetWithChildrenShortcut`
  on the table — the same mechanism, one line different.
- **H-6 `selectedRows()` order.** Whatever order the model hands back,
  the copy sorts by row before rendering (§I AC-007), so no probe answer
  can change the clipboard.
- **H-7 `End` on a huge model.** Jumping to the last row of a
  six-hundred-million-row model asks the scrollbar and the layout
  questions the plan phase cannot answer without a probe; §10-1's
  throwaway fake model answers it at M0. If the scrollbar misbehaves at
  extreme counts, End stays as the view gives it and the residual risk
  (§M) states the bound; the requirement does not grow a fix.
- **H-8 The sniff duplication.** `ViewerWindow::looksBinary` is private
  (`ViewerWindow.cpp:34-37`), so the 8 KiB rule is restated as
  `HexWindow::looksText`; the `@MX:NOTE` (§O) ties the two so a change
  to one is findable from the other. Four lines, stated, not hidden.
- **H-9 The hand-over needs a `Dialogs &` and a parent.** `HexWindow`
  holds both from `open()` (the `showViewer` call passes
  `*m_dialogs, this`); `ViewerWindow::open` is called with exactly what
  `showViewer` passes today (`MainWindow.cpp:1230-1231`) — no dialog
  machinery of its own, no new question anywhere.
- **H-10 `Shift+F3` on Windows.** The inventory is app-side; system
  reservations there were not probed. A person's check on Windows is
  recorded in `progress.md`; if the platform takes the key, the menu
  entry still opens hex and the key decision comes back to the owner
  with the alternatives of §D. The same hand check records the share
  question of §C's one open handle: whether another program can write
  or delete a file while a hex window holds it (Qt's Windows share
  mode, not probed from this tree). If Windows refuses such a write
  while the file is being viewed, that is the read-only promise
  holding; no requirement changes either way.
- **H-11 The lazy-`data()` contract.** The whole §B design rests on
  `research.md` §10-1 (a real `QTableView` asks `data()` only for the
  cells it shows). It is the one §10 fact with no narrow fallback: if
  the M0 probe surprises — if the view walks the model — the design
  reverts toward the rejected hand-painted `QAbstractScrollArea` (§B),
  which reads only what it paints by construction. That is a re-plan
  decision for the owner, stated here, never a silent change.

## §M Residual risks (not fixed here)

- The placeholder `'.'` is painted in the characters column's one color
  (the text color), not dimmed: two-tone painting inside one cell would
  need a delegate that repaints per character, for a nicety the shape of
  the dot already carries. A scheme where that reads badly is a review
  finding, not a gate.
- The page constants (4 KiB, 128 pages) are starting values, not
  measured optima; a pathological scroll pattern re-reads evicted pages
  — bounded, and invisible until a profile says otherwise.
- The scroll of a hundreds-of-millions-row model rests on the view's
  scrollbar mapping (probed with a fake at M0, never with a real 32 GiB
  file); a hand check on a real big file is recorded in `progress.md`.
- On a slow medium — a network share — the per-miss 4 KiB read that the
  §E GUI-thread decision accepts locally can stutter a screenful's
  scroll; no worker thread is added for it, and a person's check on a
  share is recorded in `progress.md`.
- Bytes ≥ 0x80 are the placeholder in the characters column — a UTF-8
  file seen as hex shows dots where its letters are; a character-set
  reading is out of scope (`spec.md` §G) and the hex pairs are the truth
  the view promises.
- The switch is asymmetric by design (§G): from the text window, back to
  hex is Esc, then `Shift+F3`.

## §N Files to modify

- `[ADD] src/viewer/HexModel.h`
- `[ADD] src/viewer/HexModel.cpp`
- `[ADD] src/viewer/HexWindow.h`
- `[ADD] src/viewer/HexWindow.cpp`
- `[MODIFY] src/app/MainWindow.h` (one `Actions` field)
- `[MODIFY] src/app/MainWindow.cpp` (action, menu line, refresh row,
  `showViewer` branch, close loop)
- `[ADD] resources/icons/binary.svg`
- `[MODIFY] resources/resources.qrc` (one line)
- `[MODIFY] CMakeLists.txt` (four source lines + `hex` in APP_TESTS)
- `[ADD] tests/hex.cpp` (new program, 8 slots)
- `[MODIFY] tests/mainwindow.cpp` (+3 slots, one helper)
- Not modified: `ViewerWindow.{h,cpp}`, `Highlighter.{h,cpp}`,
  `Theme.{h,cpp}`, `Settings.{h,cpp}`, `Dialogs.{h,cpp}`,
  `src/panels`, `src/ops`, `src/tools`, other test programs,
  `resources/` beyond the one icon, `README.md` (sync phase).

## §O MX tag plan

Depth: lightweight (one model, one window, one branch).

- `// @MX:ANCHOR: [SPEC-HEX-001]` on `HexModel`'s page machinery —
  `// @MX:REASON:` the one read path: `data()` may load a page and
  nothing else in the window reads the file; `bytesRead()` is the seam
  the laziness test bounds, so it must count every byte the model reads
  and nothing else.
- `// @MX:NOTE: [SPEC-HEX-001]` on `kMaxHexBytes` — the `int` row
  ceiling of `spec.md` §D: a file beyond it is refused, not truncated;
  if the row width ever changes, this constant is the one that moves.
- `// @MX:NOTE: [SPEC-HEX-001]` on `HexWindow::looksText` — the 8 KiB
  zero-byte rule restated from `ViewerWindow.cpp:34-37` (private there);
  the two must agree on what "text" means or `F3` and the text viewer
  will disagree about a file.
- `// @MX:WARN: [SPEC-HEX-001]` on the `showViewer` branch —
  `// @MX:REASON:` the order is the contract: pictures first (THUMB-001),
  then non-text to hex, then the text viewer; a branch reordered sends
  pictures to hex or binaries to the placeholder.
- `// @MX:NOTE: [SPEC-HEX-001]` on the renderer — the copy is the view:
  `Ctrl+C` renders the marked rows through the same function
  `data()` shows, capped at `kMaxCopyRows` (§F), and no second
  formatter may appear.

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`:
late-branch, nothing is created at plan time. The SPEC documents are
committed on `main` at the end of this phase; the run pushes its commits
straight to `main` (Route A) — after `SPEC-THUMB-001`'s sync closes and it
reads `completed` (§0: it is merged and `implemented`; nothing of its code
is pending), so the depends-on pre-flight's strict fulfillment is met
without an override.

## §Q Tier fit

Requirements 11 and criteria 11 sit under M's 16/16 ceilings without
grouping strain: one requirement per behaviour the brief names (rows,
lazy reads, read-only, F3-for-non-text, the Shift+F3 key, navigation,
marking and copy, the switch, the unreadable file, look, the invariants).
The file count (eleven, §N) and the size (about 400 product + 450 test
lines) are inside M's bands; Tier S's (fewer than 5 files, under 300
LOC) are not. The roadmap said M; **M is the honest classification by
the table**, unchanged from the brief.

## §R Exclusions ("What NOT to build")

Listed in `spec.md` §G. Not here even if easy: a hex editor or any
write; a go-to-offset field; search inside hex; word views and
endianness; a character-set column; other row widths; a status line; a
hex mode or switch inside `ViewerWindow`; a context-menu or key-row
button; a `hex` command-line word; binary clipboard forms; files beyond
the row ceiling beyond refusing them. Anti-patterns: reading the whole
file to show a part; reading every marked page to answer a copy beyond
the bound (§F); a second formatter beside the renderer; a mode
enum value or a branch inside the text window; an unconditional
`readAll()` anywhere in the window's path; storing a color; a settings
key for any of this.
