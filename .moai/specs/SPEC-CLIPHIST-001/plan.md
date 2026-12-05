# SPEC-CLIPHIST-001 — Implementation Plan

Tier L by the Complexity Estimator's table (a feature over 3 files,
roughly 950-1,200 lines across 13 files — `research.md` §5-§6; the fit
note is §Q). Route A (main-direct, late-branch: nothing created at plan
time). Development mode: `tdd` (`quality.yaml`
`constitution.development_mode`), RED -> GREEN -> REFACTOR, test by
test. Harness level expected: `standard` (no auth/payment/migration
keyword; the privacy rules are requirements, not an escalation).

Line numbers are those of `main` at `9bdc7f4`, read on 2026-12-05
**after** SPEC-OPS-002, SPEC-TABS-001 and SPEC-COLS-001 had merged and
**before SPEC-THUMB-001 merges** (§0). They are re-read at the start of
the run, on the `main` the run finds, before each edit (H-1). The
baselines of §I were **measured** on 2026-12-05 with the `build/bin`
binaries built from this `main` (research.md §6); the absolutes are
re-measured at M0 (§J) and every total in §I, §K and the Definition of
Done is the M0 re-measured one, never the number printed here. Every
citation below was read in the source on 2026-12-05.

## §0 Precondition: which `main`, and the neighbours

- **`SPEC-THUMB-001`** (running, worktree `WT-thumb-images`, not
  merged; 15 commits on its branch, in its sync phase, merge pending —
  its roadmap row bars merges of SPECs that touch `FileView`,
  `PaneWidget` or `MainWindow` until the row is gone). The branch diff
  (read 2026-12-05) shows it changes `FileView.{h,cpp}` heavily, adds
  `src/ops/Thumbnails.{h,cpp}`, `src/panels/GridProxyModel.{h,cpp}`,
  `src/viewer/ImageViewerWindow.{h,cpp}`, `tests/thumbnails.cpp`,
  `tests/imageviewer.cpp`, edits `src/main.cpp`, and — what this plan's
  first draft wrongly denied — **also touches four more files this SPEC
  modifies**: `MainWindow.{h,cpp}` (two actions, `thumbnails` and
  `tiles`, in the `Actions` struct beside `folderTree`; the tiles and
  thumbnails actions in `createActions()`, the View menu in
  `createMenus()`, `refreshActions()`, `showViewer()`, `eventFilter()`,
  `closeEvent()`), `Settings.{h,cpp}` (one accessor pair,
  `thumbnailEdge`, beside `textScale`),
  `tests/mainwindow.cpp` (seven new slots — declarations in the slots
  list, bodies appended at the file end — and a `writePicture` helper
  in the `Fixture`), `resources/resources.qrc` (two icons at their
  alphabetical places), `CMakeLists.txt` (three source-list entries and
  two new `APP_TESTS` programs), and `PaneWidget.{h,cpp}` (tile plumbing
  in `buildUi` and new tile helpers beside `setShowsFolderSizes`; **not**
  `setFileClipboard` and **not** `putTextOnClipboard`). It does **not**
  touch `src/ops/Clipboard.*`, `FileModel`, `FileOps` or
  `OperationRunner`. The coexistence with this SPEC, file by file:
  every shared file is touched in **different regions** — `MainWindow.h`
  (THUMB after `folderTree`, this SPEC after `paste`, plus this SPEC's
  members and `showClipboardHistory()` in the private region),
  `MainWindow.cpp` (both grow `createActions()`, THUMB at its tiles
  actions and this SPEC beside the three clipboard keys; THUMB's menus
  are the View menu, this SPEC's the Edit menu; this SPEC alone touches
  the constructor connects, `addPane`, the tool bar row),
  `Settings` (THUMB beside `textScale`, this SPEC beside
  `commandHistory`, keys under `clipboardHistory/`), `PaneWidget`
  (different methods), `resources.qrc` (alphabetical neighbours),
  `CMakeLists.txt` (both insert into the same source list and
  `APP_TESTS`, at different neighbours) — textual merges are expected
  clean, and the appended blocks of `tests/mainwindow.cpp` (THUMB's
  seven slots and this SPEC's two, in the same list and at the same
  file end) are the one place a merge resolves by hand. THUMB's seven
  slots also move the `test_mainwindow` baseline this plan's §I is
  built on — which is why every total there is re-measured at M0.
  **This SPEC's run starts only after THUMB-001 has merged**
  (`depends_on: [SPEC-THUMB-001]`), and M0 re-reads every citation and
  re-measures every baseline on the merged tree.
- **`SPEC-TABS-001`, `SPEC-COLS-001` and `SPEC-OPS-002`** (all merged
  into `main` on 2026-12-05, after this plan's pin) — the reason this
  revision re-pinned its citations. By their first-parent merge
  diffs, each **does** touch files of this SPEC: TABS-001 nine of
  them (`MainWindow.{h,cpp}`, `Settings.{h,cpp}`, `PaneWidget.{h,cpp}`
  heavily, `CMakeLists.txt`, `resources/resources.qrc`,
  `tests/mainwindow.cpp`), COLS-001 four (`MainWindow.cpp`,
  `Settings.{h,cpp}`, `tests/mainwindow.cpp`), OPS-002 four
  (`MainWindow.{h,cpp}`, `CMakeLists.txt`, `tests/mainwindow.cpp`).
  None touches `src/ops/Clipboard.*`. They are merged; the line
  numbers below are their tree, and they impose no ordering on this
  run.
- **`SPEC-UNDO-001`** (planned in parallel by another session, Tier L)
  adds undo/redo in its own journal beside `OperationRunner` and puts
  Undo/Redo into the **Edit menu** (its plan records an Edit-menu
  arithmetic of 10 items). This SPEC also grows the Edit menu (one
  item after the copy-text group). There is no build-order dependency
  — the history consumes nothing of undo's — but whichever run lands
  second re-reads `createMenus()` at its M0 and merges its item into
  the menu as it then stands. Not in `depends_on`.
- **`SPEC-CLIP-001`** (committed) owns `src/ops/Clipboard.{h,cpp}`:
  this SPEC modifies it **nowhere**. The only-this-app feed hooks
  `PaneWidget::putTextOnClipboard` and reads
  `FileClipboard::changed` from `MainWindow` — both outside that
  module. Its settled decisions (a cut never publishes; no fuzzy
  matching) are kept, not reopened.

## §A Context

See `spec.md` §A-§B and `research.md`. One new class that listens and
stores (`ClipboardHistory`), one new window (`ClipboardHistoryWindow`),
one new action with three surfaces (shortcut, Edit menu, tool bar
buttons), one setter and one hook line in `PaneWidget`, three settings
accessor pairs, two icons, a new test program and two slots in
`tests/mainwindow.cpp`. Nothing under `FileOps`, `OperationRunner`,
`src/ops/Clipboard.*`, `FileModel`, `FileView` or `Dialogs` changes.

## §B Decision 1 (most likely to change): how copies reach the store

Three feeds, one entry point:

1. **Foreign and own writes on the system clipboard** — one public
   `void inspect(const QMimeData *mime)` on `ClipboardHistory`. The
   class connects `QClipboard::dataChanged` (as `FileClipboard`
   does, `src/ops/Clipboard.cpp:10-12`) **and** runs a 1 s
   `QTimer`; both call a private `inspectCurrentClipboard()` which
   **first checks the switches** — off, paused, or only-this-app
   returns before the clipboard is touched (the spec's non-functional
   rule: no clipboard read while off, paused, or keeping only this
   app's copies — a foreign copy is not read into even the transient
   fingerprint, and the idle is cheaper) — and otherwise reads
   `clipboard()->mimeData()` (null-safe, the offscreen probe crashed
   on a null read — `research.md` §2) and hands it to `inspect`. Why a
   poll: the macOS plugin announces foreign copies only at activation
   (`research.md` §2, Qt source); reading `mimeData()` re-syncs the
   macOS pasteboard, so the poll's cheap fingerprint (formats + text +
   local-file URLs) sees what the signal missed. The timer additionally
   stops while the history is off, paused, or only-this-app, so no tick
   wakes at all; when the switch that stopped it is unset, the poll
   restarts and its first tick reads the clipboard's current content —
   the same rule as switching the history on.
2. **The app's file copies** — `MainWindow` connects
   `FileClipboard::changed` (beside the existing `refreshActions`
   connection, `MainWindow.cpp:173-174`) and calls
   `history->recordFileCopy(paths)` when the clipboard holds a **copy**
   (`!isCut()`, paths not empty). A cut is never recorded (it never
   publishes, `Clipboard.cpp:25-32`). In normal mode this records the
   same content `inspect` also sees; the dedupe of REQ-CLIPHIST-001
   collapses it into one item, so the double feed is harmless by
   construction.
3. **The app's text copies** — `PaneWidget::putTextOnClipboard()`
   (`PaneWidget.cpp:1744-1752`) calls
   `m_history->recordTextCopy(text)` when a history is set. Needed for
   REQ-CLIPHIST-008: in only-this-app mode `inspect` records nothing,
   and these three copies would otherwise never reach the list.
   Without a history set (every existing test builds panes bare), the
   pane behaves exactly as today.

In only-this-app mode feed 1 records nothing and reads nothing — the
switch check returns before `mimeData()` is read, in the poll, in the
`dataChanged` handler, and in `inspect` itself; feeds 2 and 3 are the
whole story, and they cover every copy REQ-CLIPHIST-008 promises (the
file copies and the three text copies). One small consequence, recorded
so it is a decision and not a surprise: in only-this-app mode a
"copy again" from the history window leaves the list order untouched
(nothing re-records it). Offscreen tests feed `inspect` directly with
hand-built `QMimeData` and call `recordFileCopy` / `recordTextCopy` —
the injectable source; no slot depends on another application's copy,
which offscreen cannot see anyway (research.md §2).

The `inspect` pipeline order is fixed and is the privacy contract:
**on? paused? only-this-app? → formats() read → secret/transient mark
(REQ-CLIPHIST-003) → size caps (REQ-CLIPHIST-005) → fingerprint
unchanged? → then and only then read the content and build the item.**
The promise splits by reason of drop. A copy carrying a secret or
transient **mark** is dropped from its format list alone — its text or
pixels are never read, by the store or anything else. An **oversize**
copy is dropped only after its content has been read, transiently, up
to the cap: a text cap cannot be checked without reading the text's
bytes, and a pixel cap cannot be checked without decoding the picture.
What the contract promises for it is narrower and still firm: the
transient read never reaches the store — not the list, not the
settings, not the fingerprint, which the caps step precedes — and the
content is dropped with the `QMimeData` that carried it.

Rejected: an abstract `ClipboardSource` interface (more machinery than
the three methods need; the concrete seams are already public); a
platform-native listener (out of scope, `research.md` §4); relying on
`dataChanged` alone (misses background copies on macOS, §B-1).

## §C Decision 2: how a secret or transient mark is seen

The skip rule reads **formats only** — one list, two name families:

- everywhere: the Windows convention names, which `QMimeData::formats()`
  carries on Windows as
  `application/x-qt-windows-mime;value="Clipboard Viewer Ignore"`,
  `…value="ExcludeClipboardContentFromMonitorProcessing"`,
  `…value="CanIncludeInClipboardHistory"` (Qt fact,
  `research.md` §3);
- macOS: the three nspasteboard UTIs, made visible by registering a
  `QUtiMimeConverter` (Qt 6.5, `src/gui/platform/darwin/`) that maps
  them to private MIME names (`application/x-rustcommander-concealed`,
  `…-transient`, `…-autogenerated`) and provides no data for them; the
  names live in one constant list (`@MX:ANCHOR`). The converter is
  compiled under `#ifdef Q_OS_MACOS` (H-6) and registered once.

Without the converter the macOS mark is invisible to any Qt app
(`research.md` §3, `QMacPasteboard::formats()` skips unknown UTIs);
**M0 proves the mapping on a real Mac before M2 lands the skip rule**
(§S-2 records the decision and the honest fallback: if the probe
fails, the rule is enforced where marks are visible — Windows and the
private names — and the macOS gap becomes a recorded limitation with a
spec amendment through the orchestrator). Offscreen, the *rule* is
fully testable: a `QMimeData` carrying the private name (or the
windows-mime name as a plain format string) must be skipped
(AC-004, AC-005) — only the *mapping* needs the real platform.

Not detectable at all, and said so: macOS's system-level sensitive
marking exposes nothing public (`research.md` §3).

## §D Decision 3: kinds, caps, the cap of 50, dedupe

- Kind precedence (REQ-CLIPHIST-002): local-file URL present →
  **Files**; else `hasImage()` → **Picture**; else `hasText()` →
  **Text**. Exactly one kind per item; a files item keeps its local
  paths (as `QStringList`), a picture its `QImage`, a text its text.
- Caps (REQ-CLIPHIST-005), constants in `ClipboardHistory.h`, not
  settings: `kMaxItems = 50` (Ferry's number, from the roadmap brief),
  `kMaxTextBytes = 1 MiB` of UTF-8, `kMaxPictureBytes = 16 MiB`
  (width × height × 4, strictly greater is dropped — 2048×2048 exactly
  16 MiB stays), `kMaxPaths = 100`. An oversize copy changes nothing.
- Dedupe: content equality is kind-wise — same paths in the same
  order (Files), equal images (same size and pixels), equal text. An
  equal copy of the newest item moves it to the top with a fresh
  moment; an equal copy of an older item is a new item (it was
  re-copied after others, which is worth seeing). Only the newest item
  is collapsed into; anything else appends.
- Moment: `QDateTime::currentDateTime()` at record time, shown in the
  window (locale short format), not stored anywhere.

## §E Decision 4: the three switches, and who writes what

- `Settings` gains three write-through pairs beside
  `commandHistory` (`Settings.cpp:76-83`), in the house shape of
  `tabPaths` (`:126-133`): `clipboardHistoryOn()` /
  `setClipboardHistoryOn(bool)` (key `clipboardHistory/on`, default
  **true**), `clipboardHistoryOnlyThisApp()` / setter (key
  `clipboardHistory/onlyThisApp`, default **false**),
  `clipboardHistoryPaused()` / setter (key
  `clipboardHistory/paused`, default **false**). No content key ever
  exists under `clipboardHistory/` beyond these three (AC-006).
- `ClipboardHistory` reads the three at construction and owns the
  writes: `setOn`, `setPaused`, `setOnlyThisApp` store and take effect
  at once. The window's checkable buttons call them — the window adds
  no settings logic of its own. Switching off empties the list
  (REQ-CLIPHIST-007); switching on starts empty.
- Defaults: history **on** — the roadmap brief's privacy list says
  "the owner can … switch the history off", which reads as an off
  switch for an on feature, and Ferry keeps it on (§S-3).

## §F Decision 5: the window

`ClipboardHistoryWindow(ClipboardHistory *history, Dialogs &dialogs,
QWidget *parent)` — a `QDialog`-free plain `QWidget` window,
non-modal, one instance owned by `MainWindow` (created on first open,
`raise()` + `activateWindow()` on later ones). Widgets:

- a `QLineEdit` search field (placeholder "Search"), driving
  `rebuild()` on `textChanged` through
  `ClipboardHistory::matches(item, query)` — plain, case-insensitive
  substring over `searchableText()` (REQ-CLIPHIST-009): text content,
  files paths, `Picture <w>x<h>` for pictures;
- a `QListWidget`, newest first, one row per item: the kind word, the
  preview (first line of the text; the names of up to three files and
  "… N more"; `Picture <w>x<h>`) and the moment as the row's tooltip;
- a row of buttons: **Copy again** (REQ-CLIPHIST-010), **Copy into
  active pane** (files items only, REQ-CLIPHIST-011), **Save as
  file…** (text and picture items, REQ-CLIPHIST-012), **Delete**
  (REQ-CLIPHIST-013), **Clear all** (REQ-CLIPHIST-013), then
  checkable **Pause** and **Only this app** (§E);
- a status label: how many items, how many shown by the filter.

The window does not reach into panes: two providers are set by
`MainWindow` when it creates the window —
`setFolderSource(std::function<QString()>)` (the active pane's
directory, for save-as-file) and `setPasteFiles(std::function<void(const
QStringList &)>)` (the copy-into-pane act of §G). With no provider set
(tests, or a future embedding), the two buttons are disabled. One
signal, `folderMayHaveChanged()`, asks `MainWindow` to refresh both
panes after a save (the same lambda that refreshes on
`OperationRunner::finished`, `MainWindow.cpp:177-180`). The store's
`changed()` signal drives `rebuild()`; nothing else listens.

Rejected: a `QDialog::exec` (blocks and would block tests offscreen,
the H-4 lesson of SPEC-CLIP-001); per-pane windows (out of scope,
spec §G); the window holding the `OperationRunner` (it never queues
anything itself).

## §G Decision 6: how the two file acts go through existing paths

- **Copy into active pane (REQ-CLIPHIST-011)**: the provider
  `MainWindow` installs is
  `[this](const QStringList &paths) { m_clipboard->copy(paths);
  m_active->paste(); }` — the same pair the `Ctrl+C` / `Ctrl+V`
  actions run (`MainWindow.cpp:297-301`), so the paste rules of
  `SPEC-CLIP-001` (into-itself, gone sources, already-there, the
  overwrite question) apply untouched, and the item's paths become the
  app's clipboard copy, as "copy again" would make them. The feed of
  §B-2 records that copy — dedupe collapses it into the item the
  action started from (top, fresh moment): the window shows the act.
- **Save as file (REQ-CLIPHIST-012)**: the window asks the name with
  `dialogs.askText` (offered: `Clipboard text.txt` /
  `Clipboard image.png`), asks before replacing an existing target
  (`dialogs.ask`, scripted as `Answer::Yes` in tests), then writes
  UTF-8 bytes or `QImage::save(path, "PNG")` directly into
  `folderSource()` — a small local write, no runner, no `FileOps`
  (constraint §D of the spec) — then emits `folderMayHaveChanged()`.
  A files item offers no save (its button is disabled for that row).
  `MainWindow` refreshes both panes on the signal; the file shows on
  the next listing like any external change.

## §H File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/ops/ClipboardHistory.h` [ADD] | — | `class ClipboardHistory : QObject`: `struct ClipboardItem { enum class Kind { Files, Picture, Text }; Kind kind; QStringList paths; QImage image; QString text; QDateTime when; QString searchableText() const; bool sameContent(const ClipboardItem &) const; };` — `items()`, `count()`, `inspect(const QMimeData *)`, `recordFileCopy(const QStringList &)`, `recordTextCopy(const QString &)`, `removeAt(int)`, `clear()`, `copyItemAgain(int)`, `setOn/setPaused/setOnlyThisApp` (+ getters), `static bool matches(const ClipboardItem &, const QString &)`; signal `changed()`; private pipeline, fingerprint, poll `QTimer`, marker-name constants |
| `src/ops/ClipboardHistory.cpp` [ADD] | — | the pipeline of §B in its fixed order; the marker lists of §C (one constant list, `@MX:ANCHOR`); the 1 s poll + `dataChanged` connect; the caps and dedupe of §D; `copyItemAgain` via `clipboard()->setText` / `setMimeData(urls)` / `setImage`; the `QUtiMimeConverter` subclass registered once, `#ifdef Q_OS_MACOS` (H-6) |
| `src/app/ClipboardHistoryWindow.h`, `.cpp` [ADD] | — | the window of §F: filter, list, five buttons + two checkables, status label, `setFolderSource` / `setPasteFiles` providers, signal `folderMayHaveChanged()`, `saveItem` per §G |
| `src/app/Settings.h` [MODIFY] | beside `:55-56` | the three accessor pairs declared |
| `src/app/Settings.cpp` [MODIFY] | beside `commandHistory` `:76-83` | the six one-line bodies, keys `clipboardHistory/{on,onlyThisApp,paused}`, defaults `true` / `false` / `false`, written through at once |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:25-76` | `QAction *clipboardHistory = nullptr;` after `paste` (`:36`) |
| | members `:128-154` | forward declarations; `ClipboardHistory *m_history = nullptr;`, `ClipboardHistoryWindow *m_historyWindow = nullptr;` (after `m_clipboard`, `:135`); private `void showClipboardHistory();` beside the other private methods (`refreshActions`, `:113`) |
| `src/app/MainWindow.cpp` [MODIFY] | constructor `:151` | `m_history = new ClipboardHistory(this);` beside `m_clipboard` |
| | `:173-174` | second connect on `FileClipboard::changed`: record a **copy** (`!isCut()`, paths non-empty) through `recordFileCopy` (`@MX:NOTE`: a cut is never recorded) |
| | `addPane` `:246` | `pane->setClipboardHistory(m_history);` after `setFileClipboard` |
| | `createActions` `:297-311` | `make(&a.clipboardHistory, "clipboard-list", tr("Clipboard history"), {key("Ctrl+Shift+V")}, …)`; `setShortcutContext(Qt::WidgetWithChildrenShortcut)` + `files()->addAction` in the same loop as the three clipboard keys (`:306-311`) — a field keeps its keys, paste-plain included (§M, §S-5) |
| | `menuActions` `:550-555` | not changed: the pane context menu gains nothing (out of scope, spec §G) |
| | tool bar row `:559-582` | `{a.clipboardHistory, nullptr}` after the folder-tree entry (`:560`): one button per pane, always enabled |
| | `createMenus` `:620-627` | after `edit->addAction(a.copyPath)` (`:627`): `addSeparator()` + `edit->addAction(a.clipboardHistory)` |
| | new `showClipboardHistory()` | create-on-demand, set the two providers + the refresh lambda of §F/§G, `show()`/`raise()`; the window is a child of no pane, deleted with the window |
| `src/panels/PaneWidget.h` [MODIFY] | beside `:204` | forward declaration; `void setClipboardHistory(ClipboardHistory *);`, `ClipboardHistory *m_history = nullptr;` |
| `src/panels/PaneWidget.cpp` [MODIFY] | `putTextOnClipboard` `:1744-1752` | `if (m_history) m_history->recordTextCopy(text);` before the write (`@MX:WARN`: the only feed of the app's text copies in only-this-app mode) |
| | new (beside `setFileClipboard` `:638-648`) | the plain setter, same optional shape |
| `CMakeLists.txt` [MODIFY] | `:52-59` | `src/ops/ClipboardHistory.cpp/.h` after `Clipboard` (`:52-53`) |
| | `:28-29` region | `src/app/ClipboardHistoryWindow.cpp/.h` after `CommandLine` |
| | `:149-151` | `cliphist` in `APP_TESTS` after `clipboard` |
| `resources/icons/clipboard-list.svg`, `pause.svg` [ADD] | — | Lucide at commit `9cb3934c` (`resources/icons/README.md:9`), unmodified, fetched as SPEC-CLIP-001 fetched its two |
| `resources/resources.qrc` [MODIFY] | — | the two files listed |
| `tests/cliphist.cpp` [ADD] | — | `test_cliphist`: the 14 slots of §I; `init()` clears `Settings::values()` and the system clipboard |
| `tests/mainwindow.cpp` [MODIFY] | slots `:172-249` | two new slots (§I); the Edit-menu pin of `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons` (`:1899-1904`) grows by the separator and the history item |

Not modified: `src/ops/Clipboard.{h,cpp}`, `FileOps.*`,
`OperationRunner.*`, `FileModel.*`, `FileView.*`, `FileProxyModel.*`,
`Dialogs.{h,cpp}`, `Icons.{h,cpp}` (the icons module needs no change —
`Icons::setIcon` finds new files by name), `main.cpp`, `README.md`
(sync phase).

## §I The tests (RED -> GREEN) and the expected totals

Fixtures: `tests/cliphist.cpp` is its own program —
`ScriptedDialogs` comes from `tests/helpers.h:90`; `init()` clears
`Settings::values()` and the system clipboard before every slot
(H-7). Feeding is `inspect(hand-built QMimeData)` and
`recordFileCopy` / `recordTextCopy` (§B). The system clipboard is
read for assertions only (as `tests/clipboard.cpp:14-32` does) and
cleared after each slot.

| Milestone | AC | Slot (program) | Notes |
|---|---|---|---|
| M1 | AC-001 | `aCopyIsRecordedAsTheNewestItemOfAtMostFifty` (cliphist) | 51 text items fed; 50 kept, newest first, kinds and moments set |
| M1 | AC-002 | `anIdenticalCopyMovesTheNewestToTheTop` (cliphist) | A, B, then A again: 2 items, A on top with a fresh moment |
| M1 | AC-003 | `filesComeBeforePictureAndPictureBeforeText` (cliphist) | urls+text+image → Files; image+text → Picture; text → Text |
| M1 | AC-012 | `anItemCanBeDeletedAndTheListCanBeCleared` (cliphist) | removeAt keeps the order of the rest; clear empties |
| M2 | AC-004 | `whatIsMarkedSecretIsNeverRecorded` (cliphist) | formats carrying the concealed private name and the windows-mime `Clipboard Viewer Ignore` name: skipped, list unchanged |
| M2 | AC-005 | `aTransientOrAutoGeneratedCopyIsNotRecorded` (cliphist) | the two transient names, same skip |
| M2 | AC-006 | `nothingIsWrittenToDiskAndAFreshHistoryStartsEmpty` (cliphist) | after recording, `Settings::values()` holds no `clipboardHistory/…` key beyond the three switches; a fresh `ClipboardHistory` is empty |
| M2 | AC-007 | `oversizeContentIsNotRecorded` (cliphist) | text of 1 MiB + 1, 101 paths, a picture of 2049×2049: skipped; 2048×2048 (exactly 16 MiB): kept |
| M2 | AC-008 | `pausedTheListStaysAndNothingIsRecorded` (cliphist) | pause keeps the list and records nothing; `Settings::clipboardHistoryPaused()` follows; unpause records again |
| M2 | AC-009 | `switchedOffTheListIsClearedAndNothingIsRecorded` (cliphist) | off empties and records nothing; on starts empty; the setting follows |
| M2 | AC-010 | `onlyThisAppsCopiesAreKeptWhenTheSwitchIsOn` (cliphist) | `inspect` records nothing while only-this-app is on; `recordTextCopy`/`recordFileCopy` still do; the setting follows. The poll reads nothing while the switch is on: a foreign mime is put on the system clipboard (not fed), two poll periods pass with the count unchanged, and the first tick after the switch is off records the copy that waited — proof no fingerprint was fed while the switch was on |
| M2 | AC-011 | `theSearchFiltersByPlainSubstringCaseInsensitive` (cliphist) | `matches` over the three kinds' `searchableText` (`hello`, `report`, `txt`, `PICTURE`, `48`, a miss); the cleared query matches all |
| M3 | AC-013 | `copyAgainPutsTextFilesOrAPictureBack` (cliphist) | text → `clipboard()->text()`; files → the local-file URLs; picture → size + one sampled pixel (H-4) |
| M3 | AC-014 | `textAndPicturesAreSavedAsFilesInTheGivenFolder` (cliphist) | the window with `ScriptedDialogs` and a temp-folder provider: `.txt` written as UTF-8, `.png` reloadable at the size; the replace question asked and honoured; a files row disables the button |
| M4 | AC-015 | `copyingFilesIntoTheActivePaneFromTheHistory` (mainwindow) | a files item fed, the window's act triggered: `QTRY` the file lands in the other pane's folder; the app clipboard holds the paths as a copy; before the act, a `Ctrl+X` cut in a pane is pinned to add **nothing** to the history (the cut clause of REQ-CLIPHIST-001) |
| M4 | AC-016 | `theHistoryOpensByKeysMenuAndToolbarButton` (mainwindow) | Edit menu: the item sits after `a.copyPath`; shortcut `Ctrl+Shift+V`; `buttonFor` finds it in both panes; trigger shows one non-modal window, second trigger raises the same instance; the key row still has 8 buttons. The existing whole-menu pin `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons` (`tests/mainwindow.cpp:1899-1904`, exactly 7 actions ending with the copy-text three) grows by the separator and the history item |

**Baselines** (measured 2026-12-05, evening, `build/bin` built from
this `main` after OPS-002 / TABS-001 / COLS-001 had merged; Qt counts
`initTestCase`/`cleanupTestCase` in `Totals`). The rule that binds the
Definition of Done: **every absolute below is re-measured at M0 on the
merged tree, and the run's totals are the M0 numbers plus this SPEC's
slots** — the numbers printed here are today's tree, not the run's:

- `test_cliphist`: new program — 14 slots → **`Totals: 16 passed,
  0 failed, 0 skipped`** (slots + the two fixtures).
- `test_mainwindow`: measured **58** passed, 0 failed, 0 skipped
  today → +2 slots → 60 on today's tree. At M0, on the tree THUMB-001
  has just merged into, it is **re-measured** — THUMB alone adds
  seven mainwindow slots (expected ≈65 before this SPEC's two, ≈67
  after; expected, not promised: the M0 measurement decides).
- Unchanged by this SPEC, measured today, re-measured at M0:
  `test_clipboard` **4**/0/0, `test_panewidget` **66**/0/0, and the
  full suite: **18 programs** today, measured `100% tests passed,
  0 tests failed out of 18`; the suite total the run answers for is
  the M0-measured count **+ 1** for `cliphist` (19 on today's tree;
  21 expected once THUMB's `thumbnails` and `imageviewer` programs
  are in).

RED per slot: written against the new API, the build fails on the
missing members; where the API exists first (M1's store), the first
run fails on the slot's own assertion. The window is never `exec`ed;
the tests trigger its actions and read its widgets directly (the H-4
rule of SPEC-CLIP-001).

## §J Milestones

| M | Does | Ends with |
|---|---|---|
| M0 | On the run's `main` (THUMB-001 merged): re-read every cited line of §H — THUMB-001 has meanwhile moved `MainWindow.{h,cpp}`, `Settings.{h,cpp}`, `PaneWidget.{h,cpp}`, `CMakeLists.txt`, `resources/resources.qrc` and `tests/mainwindow.cpp`, the files this SPEC wires — and re-measure the §I baselines there (THUMB adds seven mainwindow slots and the `thumbnails` / `imageviewer` programs); **the probe**, person-run, a throw-away program outside the repository: (a) register the converter, print `formats()` of the real clipboard after a copy from an app that marks (or after a tiny helper sets the UTI), (b) copy in another app while this one is in the background and watch when `dataChanged` arrives; on a Windows machine if one is at hand: print `formats()` after a KeePass copy. Record in `progress.md` §E.2 | §H citations and §I totals confirmed or corrected; the §S-2 decision settled with evidence |
| M1 | The store: `ClipboardItem`, `recordFileCopy`/`recordTextCopy`, kinds, dedupe, cap 50, `removeAt`/`clear`, `matches`/`searchableText`; the `CMakeLists.txt` entries and the new test program | 4 cliphist slots green |
| M2 | The pipeline: `inspect`, the marker lists and skip rule (§C), the caps, the fingerprint, the poll + `dataChanged`, the three switches with their settings (the `matches` slot of the store lands here) | 8 cliphist slots green (12 total) |
| M3 | `copyItemAgain`, the window (list, filter, buttons, providers) and `saveItem` | 2 cliphist slots green (14 total) |
| M4 | `MainWindow` and `PaneWidget` wiring, the action, the Edit menu, the tool bar buttons, the single-instance window, the icons fetched first | 2 mainwindow slots green |
| M5 | The full suite, the counts of §I, the scope and frozen-code checks (§K) | `progress.md` §E |

M1 alone leaves the app exactly as today (nothing wired); M2 is the
listener; M3 is the window; M4 is the surfaces.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| cliphist | `QT_QPA_PLATFORM=offscreen ./build/bin/test_cliphist 2>&1 \| grep Totals` | `16 passed, 0 failed, 0 skipped` |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | the §I baseline as **re-measured at M0**, plus this SPEC's 2 slots (60 on the tree the baselines were measured on; ≈67 expected once THUMB's seven slots are in) |
| Neighbours | `test_clipboard`, `test_panewidget` | `4/0/0` and `66/0/0` (measured 2026-12-05), re-measured at M0 |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed` out of the M0-measured program count **+ 1** for `cliphist` (19 on the measured tree; 18 measured before this SPEC) |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N (new files appear once tracked) |
| Frozen code | `git diff --stat -- src/ops/FileOps.* src/ops/OperationRunner.* src/ops/Clipboard.* src/panels/FileModel.* src/panels/FileView.* src/panels/FileProxyModel.* src/app/Dialogs.*` | empty |
| Settings content | recorded in the AC-006 slot | no `clipboardHistory/…` key beyond the three switches |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** THUMB-001 lands before this
  run starts and, per its branch diff, touches `MainWindow.{h,cpp}`,
  `Settings.{h,cpp}`, `PaneWidget.{h,cpp}`, `CMakeLists.txt`,
  `resources/resources.qrc` and `tests/mainwindow.cpp` — every file
  this SPEC modifies except its own new ones (§0); UNDO-001 may add to
  the Edit menu besides. The §H line numbers are pre-THUMB. M0
  re-reads every citation and re-measures every baseline on the run's
  `main`; the Edit-menu item is merged into `createMenus()` as it then
  stands.
- **H-2 The app's own copies are fed twice.** `recordFileCopy` (feed
  §B-2) and the pipeline see the same content in normal mode; the
  dedupe of §D collapses the second sighting into the top item by
  construction. The slots assert content and count, not feed counts.
- **H-3 The macOS mark may stay invisible.** The `QUtiMimeConverter`
  mapping is M0-probed on a real pasteboard (§C); if it fails, the
  skip rule still stands where marks are visible (the windows-mime
  names and the private names) and the macOS gap is recorded as a
  limitation, with the spec amendment going through the orchestrator
  (§S-2).
- **H-4 Picture round-trips offscreen.** `clipboard()->setImage` may
  serialise through the platform layer even offscreen; the AC-013 slot
  compares size and sampled pixels, never object identity.
- **H-5 A picture over a picture in the background.** On macOS, while
  the app is inactive, a copy that differs only in its pixels (same
  formats, no text/URLs) is not seen by the fingerprint; the next
  change of any other kind reveals the newer content and the
  intermediate image is lost. Decoding every poll is not worth the
  CPU. Accepted; on Windows `dataChanged` fires regardless
  (research.md §2). Recorded as a residual risk (§M).
- **H-6 `QUtiMimeConverter` is Darwin-only** (`src/gui/platform/darwin/`):
  the subclass is guarded `#ifdef Q_OS_MACOS`; on other platforms the
  rule rests on the windows-mime names (and the private names, should
  they ever appear in a format list).
- **H-7 Settings and the clipboard leak between slots.** `init()` of
  both test programs clears `Settings::values()`; the clipboard-
  touching slots clear the system clipboard first and last (the house
  helper pattern, `tests/mainwindow.cpp:58-62`).
- **H-8 The poll in tests.** The 1 s timer may fire inside a long
  slot's `qWait` and record what the slot just put on the clipboard;
  harmless — the same content the slot means to have recorded — and
  the slots never rely on the timer, only on direct feeds.
- **H-9 `Ctrl+Shift+V` in a text field.** Elsewhere the keys mean
  paste-as-plain-text; scoped to the file lists with
  `WidgetWithChildrenShortcut` (§H), exactly as `Ctrl+C/X/V` are, so
  no field loses a key. The menu item and the buttons are the way in
  from everywhere else (§S-5).

## §M Residual risks (not fixed here)

- The background picture-over-picture miss on macOS (H-5).
- Password managers that do not mark their copies (KeePassXC on
  Windows, `research.md` §3) are not excluded by anything but the
  only-this-app switch.
- `Ctrl+Shift+V` reaches the history only from a file list (H-9);
  from a field, the menu or a button is the way in.
- A picture item is stored decoded: a 16 MiB cap is 50 × 16 MiB ≈
  800 MiB at the absolute worst; real histories sit far below it
  (most pictures are screenshots), and the cap bounds the worst case.
- `README.md` and `.moai/project/product.md` are updated in the sync
  phase, not here.

## §N Files to modify

- `[ADD] src/ops/ClipboardHistory.h`, `src/ops/ClipboardHistory.cpp`
- `[ADD] src/app/ClipboardHistoryWindow.h`,
  `src/app/ClipboardHistoryWindow.cpp`
- `[ADD] tests/cliphist.cpp`
- `[ADD] resources/icons/clipboard-list.svg`,
  `resources/icons/pause.svg`
- `[MODIFY] src/app/MainWindow.h`, `src/app/MainWindow.cpp`
- `[MODIFY] src/app/Settings.h`, `src/app/Settings.cpp`
- `[MODIFY] src/panels/PaneWidget.h`, `src/panels/PaneWidget.cpp`
- `[MODIFY] CMakeLists.txt`, `resources/resources.qrc`
- `[MODIFY] tests/mainwindow.cpp`
- Not modified: `src/ops/Clipboard.{h,cpp}`, `src/ops/FileOps.*`,
  `src/ops/OperationRunner.*`, `src/panels/FileModel.*`,
  `src/panels/FileView.*`, `src/panels/FileProxyModel.*`,
  `src/app/Dialogs.{h,cpp}`, `src/app/Icons.{h,cpp}`, `src/main.cpp`,
  `README.md` (sync phase).

## §O MX tag plan

Depth: standard (one new listening class whose pipeline is a privacy
contract, one window, one hook in an existing pane method).

- `// @MX:WARN: [SPEC-CLIPHIST-001]` above `ClipboardHistory::inspect`
  — `// @MX:REASON:` the pipeline order (on → paused → only-this-app →
  formats → secret mark → caps → fingerprint → read) is the privacy
  contract, and the promise differs by reason of drop: a **marked**
  copy is dropped from its format list alone and its content is never
  read; an **oversize** copy is dropped only after a transient read of
  its content, up to the cap (a cap cannot be checked otherwise), and
  that read never reaches the store. Do not reorder the steps.
- `// @MX:ANCHOR: [SPEC-CLIPHIST-001]` on the marker-name list
  (`ClipboardHistory.cpp`) — `// @MX:REASON:` the one definition of
  "what is a secret or transient mark" for both platforms; the skip
  rule and the registered converter must not diverge.
- `// @MX:NOTE: [SPEC-CLIPHIST-001]` above the poll timer — why a poll
  exists at all (the Cocoa plugin announces foreign copies only at
  activation; reading `mimeData()` re-syncs the pasteboard).
- `// @MX:WARN: [SPEC-CLIPHIST-001]` above the `putTextOnClipboard`
  hook (`PaneWidget.cpp:1744-1752`) — `// @MX:REASON:` this is the
  only feed of the app's own text copies; without it only-this-app
  mode silently loses them.
- `// @MX:NOTE: [SPEC-CLIPHIST-001]` at the `FileClipboard::changed`
  connection in `MainWindow` — a cut is never recorded; the filter is
  `!isCut()`.
- `// @MX:NOTE: [SPEC-CLIPHIST-001]` at `a.clipboardHistory` — the
  `WidgetWithChildrenShortcut` context keeps `Ctrl+Shift+V` out of
  text fields (paste-plain); do not make it a `WindowShortcut`.

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`:
late-branch, nothing is created at plan time. The SPEC documents and
the roadmap row are committed on `main` at the end of this phase (the
orchestrator commits; this session writes files only). The run pushes
its commits straight to `main` (Route A) after THUMB-001 has merged
(§0).

## §Q Tier fit

Tier L by the table this plan quotes (`spec-workflow.md` § SPEC
Complexity Tier): the estimate is roughly 260 (store) + 260 (window) +
70 (wiring) + 30 (settings) + 450 (tests) ≈ 1,070 lines, and the
Tier L band is "**> 1000 LOC**" — the draft's "Tier M, at the top of
the 300-1,000 band" placed an out-of-band number in the band, and the
audit's M-2 said so. The honest classification is L: plan-auditor pass
threshold **0.85**, and the artifact set of five — `spec.md`,
`plan.md`, `acceptance.md`, `design.md`, `research.md`. **No
`design.md` is carried**: the repository's house style for its Tier L
SPECs runs without one (see `progress.md`, which records the deviation
and its acceptance for SPEC-THUMB-001, and which records this plan's
own deviation note); the look of the window is specified by
measurements in `acceptance.md` and checked in review. Requirements 14
and acceptance criteria 16, both under the Tier L ceilings of 25.
Nothing in the brief is dropped to fit; the one brief item removed
(the exclusion list) is out for a platform reason, not a size reason
(§S-1). Harness `standard`.

## §R Exclusions ("What NOT to build")

Listed in `spec.md` §G. Not here even if easy: any persistence of
items; thumbnails or previews in the list; HTML/RTF kinds; the find
pasteboard or X11 primary selection; per-pane windows; a settings
page; shortcut editing; a context-menu entry for the history;
Windows's own `Win+V` history integration.
Anti-patterns: reading the content of a marked copy into the store;
a settings key that carries item content; a `QDialog::exec` for the
window (offscreen tests block); a fuzzy matcher in the search; a
platform-native listener; a poll that decodes an image every tick;
an `inspect` that runs while the history is off.

## §S Decisions for the owner (each marked here; may be overruled)

- **§S-1** `[NEEDS CLARIFICATION: per-app exclusion list]` The roadmap
  brief's "an exclusion list of apps" is **out of this SPEC**: Qt
  cannot identify the copying application (neither platform plugin
  exposes it; macOS has no public API at all — research.md §4).
  Recommendation: leave it out here; a later platform-native SPEC may
  take it on (Windows realistically only, via `GetClipboardOwner`).
  Alternative: build a Windows-only native shim now, splitting the
  privacy story per platform.
- **§S-2** `[NEEDS CLARIFICATION: macOS secret-mark visibility]` The
  REQ-CLIPHIST-003 rule rests on a registered `QUtiMimeConverter`
  making the nspasteboard marks visible on macOS; M0 proves it on a
  real Mac before the rule lands. Recommendation: keep the
  requirement; if the probe fails, enforce where marks are visible and
  record the macOS gap as a limitation (spec amended through the
  orchestrator). Alternative: scope REQ-CLIPHIST-003 to Windows now.
- **§S-3** `[NEEDS CLARIFICATION: default state of the history]`
  Recommendation: **on** by default (Ferry keeps it on; the brief
  words "switch off" as the owner's opt-out); the only-this-app switch
  is the middle ground for the cautious. Alternative: off until the
  window is first opened.
- **§S-4** `[NEEDS CLARIFICATION: what switching off does]`
  Recommendation: switching off **clears** the list (REQ-CLIPHIST-007)
  — a kept list behind an "off" switch is the surprise the switch
  exists to prevent. Alternative: freeze the list until quit.
- **§S-5** `[NEEDS CLARIFICATION: the shortcut]` Recommendation:
  `Ctrl+Shift+V` scoped to the file lists (`WidgetWithChildrenShortcut`,
  H-9), so no text field loses paste-as-plain-text; the menu item and
  the tool bar buttons reach the window from anywhere. Alternative: a
  window-wide shortcut (fields lose the key), or no shortcut at all.
- **§S-6** `[NEEDS CLARIFICATION: size caps]` Recommendation: 50 items,
  text 1 MiB, picture 16 MiB of decoded pixels, 100 paths — constants,
  not settings (spec §D). Alternative: make some or all of them
  settings.
- **§S-7** `[NEEDS CLARIFICATION: where the switches live]`
  Recommendation: in the history window (Pause, Only this app; on/off
  as the window's own switch), stored at once; no settings page in
  this SPEC. Alternative: checkable items in the Edit menu.

Not a decision, a recorded narrowing, kept here so the owner sees it
beside the decisions: the roadmap brief says "a clipboard listener
runs the whole time the app is open"; spec.md §D scopes the listener
to the main window's lifetime — owned by the window, gone with it. In
this single-window app the two are the same thing (one `MainWindow`,
built at start, living to quit), and the narrowing is recorded in
spec.md §D as well.
