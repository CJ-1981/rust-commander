# SPEC-CLIPHIST-001 — Research

Date: 2026-12-05. Code citations were first read at `main` `46cf3fd`
while writing this document and **re-read on the merged `main` at
`9bdc7f4` the same day, after SPEC-OPS-002, SPEC-TABS-001 and
SPEC-COLS-001 had merged** — the line numbers below are that tree's,
and they are re-read again at M0 once SPEC-THUMB-001 merges (plan.md
§0). Platform facts are marked **Qt fact** (read in
Qt 6 source or documentation; Qt 6.10.3 is the toolchain this checkout
builds against, `CMakeLists.txt:17` floors at 6.5) or **platform fact**
(OS behaviour, with the source named). Baselines were measured today
with the binaries in `build/bin`, built 2026-12-05 17:20 from this same
merged `main`.

## 1. What exists beside the new module

- `FileClipboard` (`src/ops/Clipboard.h:15-72`): the app's copy/cut
  clipboard of SPEC-CLIP-001. Its constructor connects
  `QClipboard::dataChanged` once (`src/ops/Clipboard.cpp:7-13`); a copy
  is published as local-file URLs (`Clipboard.cpp:83-102`, guarded by
  `m_publishing`); foreign writes drop the app's copy but never a cut
  (`Clipboard.cpp:104-119`, `@MX:WARN` about late spurious Cocoa
  signals); `readSystemUrls()` is null-safe (`Clipboard.cpp:130-145`).
  A **cut never publishes** — the system clipboard never sees it.
- The clipboard actions of the window: `MainWindow::createActions()`
  (`src/app/MainWindow.cpp:258`) — `Ctrl+X/C/V` at `:297-301` with
  `Qt::WidgetWithChildrenShortcut` on each pane's `FileView` (the loop
  at `:306-311`) and `QAction::NoRole` (`:291`, `:303-305`) so the
  macOS menu bar does not merge them; the Edit menu
  (`MainWindow.cpp:620-627`) holds Cut, Copy, Paste, a separator,
  then Copy path and name / Copy name / Copy path; the context-menu
  list (`MainWindow.cpp:550-555`); the pane tool bar row
  (`MainWindow.cpp:559-582`, first entry `{a.folderTree, …}` at
  `:560`); `refreshActions()` enables Paste from the pane's `canPaste()`
  (`MainWindow.cpp:885`); `FileClipboard::changed` already drives
  `refreshActions` (`MainWindow.cpp:173-174`).
- Where the app writes text to the system clipboard itself:
  `PaneWidget::putTextOnClipboard()`
  (`src/panels/PaneWidget.cpp:1744-1752`) behind Copy path and name /
  Copy name / Copy path (`:1714-1739`). Its `@MX:NOTE` (`:1741-1743`)
  says the file clipboard hears of such a write through `dataChanged`
  by itself — the same is true for the history.
- The optional-setter precedent: `PaneWidget::setFileClipboard()`
  (`PaneWidget.cpp:638-648`) — a plain setter instead of a constructor
  argument, so tests can build panes with two arguments. The history
  needs the same shape for its one hook into `putTextOnClipboard`.
- Remembered settings patterns: write-through accessors like
  `Settings::commandHistory` / `setCommandHistory`
  (`src/app/Settings.cpp:76-83`, the command line keeps at most 30,
  `MainWindow.cpp:791-796`) and the pane accessors
  (`Settings.cpp:126-133`). `Settings::values()` is one INI store.
- Dialogs: `askText` / `ask` / `tell` (`src/app/Dialogs.h:24-29`);
  `GuiDialogs::askText` is a `QInputDialog`
  (`src/app/Dialogs.cpp:30-39`); tests script them with
  `ScriptedDialogs` (`tests/helpers.h:90-132`, `told`/`questions`
  recorded, `askText` answered from `text`).
- Icons: `Icons::setIcon(target, name)` keeps the name on the target
  (`src/app/Icons.cpp:119-128`) and loads 16 px Normal + Disabled
  pixmaps per theme (`:71-90`). `resources/icons/` has
  `clipboard-paste.svg` but no `clipboard-list` and no `pause`; the set
  is Lucide at commit `9cb3934c` (`resources/icons/README.md:5-9`).
- CMake: `src/ops` sources at `CMakeLists.txt:52-59`; `APP_TESTS` at
  `:149-151` (18 programs today); each test runs with
  `QT_QPA_PLATFORM=offscreen` (`:156`); the CTest timeout is 60 s
  (`:146`).
- Two tests pin the Edit menu today: one pins only the menu's **first
  three** actions (`tests/mainwindow.cpp:1294`, `actions().mid(0, 3)`),
  and one pins the whole menu — exactly seven actions, one separator,
  ending with the three copy-text actions
  (`theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons`,
  assertions at `:1899-1904`) — so an item added after the copy-text
  group updates that second test's expectations. The key row
  test counts its 8 buttons (`:1362`). `init()` clears the settings
  store before every slot (`:261-265`).
- Clipboard test helpers already exist: `systemUrls()` /
  `setSystemUrls()` / `clearClipboard()` (`tests/clipboard.cpp:14-32`)
  and a `dataChanged` emitted by hand (`:104`) — the pattern the
  history tests reuse.

## 2. How an app learns that the clipboard changed (the pipeline)

- `QClipboard::dataChanged()` is the content-changed signal for the
  clipboard mode. **Qt fact** (`qcocoaclipboard.mm`, qtbase `dev`): on
  macOS the Cocoa plugin connects
  `QGuiApplication::applicationStateChanged`; the handler returns
  unless the state is `Qt::ApplicationActive`, then syncs the
  pasteboards and emits `dataChanged` if the content differs from what
  was last seen. There is **no timer and no polling** in the plugin;
  own `setMimeData` writes emit at once, and `mimeData()` re-syncs the
  pasteboard opportunistically before returning.
  Consequence: a copy made in another program **while our app is in the
  background is not announced** — it surfaces only at the next
  activation.
- **Qt fact** (`qwindowsclipboard.cpp`, qtbase `dev`): on Windows the
  plugin registers `AddClipboardFormatListener` on a hidden window
  (legacy `SetClipboardViewer` chain as fallback) and handles
  `WM_CLIPBOARDUPDATE` / `WM_DRAWCLIPBOARD` by emitting `dataChanged`
  — for changes made by **any** process, with **no focus requirement**.
- **Platform fact** (GTK issue
  [GNOME/gtk#1757](https://gitlab.gnome.org/GNOME/gtk/-/issues/1757)):
  macOS provides no system notification when the pasteboard changes;
  toolkits must poll the pasteboard's change count. Qt's Cocoa plugin
  does not poll — it checks on activation (above).
- **Qt fact** (probe in `SPEC-CLIP-001/research.md` §6, run on this
  checkout's Qt): offscreen keeps the clipboard **inside the process**;
  `dataChanged` is emitted synchronously inside each `setMimeData`;
  `mimeData()` is null before the first write and after `clear()`.
  Offscreen tests can never see another application's copy.
- **Consequence for the design**: a Qt-only listener must **poll**.
  Reading `clipboard()->mimeData()` re-syncs the pasteboard on Cocoa
  (Qt fact above), so a poll that reads `mimeData()` and compares a
  cheap fingerprint (formats + text + local-file URLs) notices changes
  that the signal missed. The plan is: connect `dataChanged` **and**
  run a 1 s `QTimer`; both feed one `inspect(const QMimeData *)`.
  A picture copied over another picture (identical formats, no text or
  URLs to compare) can still slip past while the app is in the
  background on macOS; decoding an image every second to catch that is
  not worth the CPU, and it is accepted as a limitation (plan.md §L).

## 3. Secret / concealed / transient content

- **Platform fact** ([nspasteboard.org](http://nspasteboard.org)): an
  app marks a copy as secret by also placing the type
  `org.nspasteboard.ConcealedType` on the pasteboard; it may mark
  machine-made copies with `org.nspasteboard.TransientType` and
  `org.nspasteboard.AutoGeneratedType`. 1Password's app marks
  ConcealedType; Bitwarden tracked the same as issue
  [bitwarden/desktop#350](https://github.com/bitwarden/desktop/issues/350);
  browser extensions may not mark at all. The site also defines
  `org.nspasteboard.source`, which a copying app **may** fill with its
  own identity — it exists only when the copying app volunteers it.
- **Qt fact** (Windows; `QMimeData` class documentation): custom
  clipboard formats surface in `QMimeData::formats()` as
  `application/x-qt-windows-mime;value="<format name>"`. The Windows
  monitor-exclusion conventions — `Clipboard Viewer Ignore`,
  `ExcludeClipboardContentFromMonitorProcessing`,
  `CanIncludeInClipboardHistory` (set to 0) — are therefore visible to
  a plain Qt app. **Platform fact**: those three are the conventions
  clipboard managers honour ([CopyQ security
  documentation](https://copyq.readthedocs.io/en/latest/security.html));
  KeePass 2.x sets `Clipboard Viewer Ignore` behind an option, but
  KeePassXC does **not** set it
  ([keepassxreboot/keepassxc#7127](https://github.com/keepassxreboot/keepassxc/issues/7127))
  — so on Windows the rule can only honour what an app marks, and the
  major open-source password manager currently marks nothing there.
- **Qt fact** (macOS; `qmacclipboard.mm`, `QMacPasteboard::formats()`):
  the formats of a read `QMimeData` keep only the pasteboard types that
  some registered `QUtiMimeConverter` maps to a MIME type
  (`flavorToMime`); a type no converter handles is **skipped**, not
  kept under a synthetic name. A plain Qt app therefore **cannot see**
  `org.nspasteboard.ConcealedType` on macOS at all.
- **The Qt-only way to see it**: `QUtiMimeConverter` (Qt 6.5+, Qt GUI,
  `src/gui/platform/darwin/`) is public API for exactly this mapping.
  The app can register a converter whose `mimeForUti()` maps the three
  nspasteboard marker UTIs to private MIME names (for example
  `application/x-rustcommander-concealed`) and provides no data for
  them; after that, `formats()` carries the marker and one skip rule
  serves both platforms. **Qt fact**: the class exists since 6.5 (the
  project's floor) and is consulted only by the Cocoa platform — the
  offscreen platform never runs it, so the mapping itself must be
  proven on a real Mac in M0.
- Not coverable at all: the system-level sensitive marking (for
  example a password copied from a browser's password field on macOS
  14+) exposes nothing through any public Qt API. The requirement is
  worded to what an app *marks*: honour the marks, identify no apps.

## 4. The source application of a copy

- **Qt fact**: neither platform plugin exposes the clipboard owner or
  source application. `qwindowsclipboard.cpp` tracks only whether the
  clipboard holds the app's own data (`ownsClipboard()`); the Cocoa
  plugin exposes nothing of the kind. There is no Qt API.
- **Platform fact**: on Windows it *is* reachable with platform-native
  code — `GetClipboardOwner()` gives the window that last set the
  clipboard, `GetWindowThreadProcessId` its process, and
  `QueryFullProcessImageName` its program (Microsoft Win32
  documentation). On macOS there is **no public API** for the source of
  a pasteboard change; `NSPasteboard` exposes only its name and change
  count (the `org.nspasteboard.source` marker aside, which only exists
  when the copying app volunteered it).
- **Consequence for the roadmap brief's "an exclusion list of apps"**:
  it cannot be offered by a Qt-only implementation. It would need
  platform-native code on Windows, and on macOS it is out of reach of
  public API entirely. This SPEC scopes it out and carries the privacy
  load with what Qt can see: the secret-mark rule (§3), the
  "only what was copied in this app" switch, pause, and off.
  Recorded for the owner as the §S-1 decision (plan.md §S-1).

## 5. What the history keeps, and how much

- The roadmap brief (`CLIPHIST-001`): the last N things copied in any
  app (text, files, pictures) — Ferry keeps 50; search, pause, remove,
  clear; kept in memory only; secret-marked content never kept. N is
  fixed at 50.
- One clipboard often carries several kinds at once (a file copy
  usually also carries a string form of the paths). Kind precedence
  decided for this SPEC: **files** (any local-file URL) before
  **picture** (`hasImage()`) before **text** (`hasText()`), so that a
  files item is always pasteable into a pane.
- Size caps decided for this SPEC (constants in the new module, not
  settings): text over 1 MiB of UTF-8 is not kept; a picture whose
  decoded pixels exceed 16 MiB (width × height × 4) is not kept; a
  files item of more than 100 paths is not kept. An oversize copy
  leaves the history as it was.
- Identical content copied again moves the existing newest entry to the
  top (its moment refreshed) instead of adding a second row — the shape
  every clipboard manager of this family uses.
- The app's own copies are part of the history: Copy (files, via
  `FileClipboard::copy`) and the three text copies (via
  `putTextOnClipboard`). A **cut is never recorded** — it is app
  internal and never on the system clipboard (`Clipboard.cpp:25-32`).

## 6. Tests, feeding, and the measured baseline

- New test program `cliphist` (registered in `APP_TESTS`,
  `CMakeLists.txt:149-151`; ctest goes 18 → 19). The seam is
  `ClipboardHistory::inspect(const QMimeData *)`: tests hand it
  `QMimeData` built in the test — the injectable source — and never
  depend on another application's copy (which offscreen cannot see
  anyway, §2). Own-copy seams: `recordFileCopy(paths)` /
  `recordTextCopy(text)`. "Copy again" assertions read the real
  in-process clipboard like `tests/clipboard.cpp` does.
- `tests/mainwindow.cpp` grows two slots: the surfaces (Edit menu,
  shortcut, tool bar buttons, single non-modal window) and
  copy-files-into-the-active-pane through the window. Helpers in
  place: the `Fixture` (`:95-154`), `clearSystemClipboard` (`:58-62`),
  `pressSequence` / `pressIn` (`:52-56`, `:73-77`),
  `ScriptedDialogs` (`tests/helpers.h:90-132`) for the save-as-file
  name question.
- **Baselines measured today** (real runs, offscreen, binaries built
  from this merged `main` at 17:20; the audit's own re-measure agreed):
  - `test_mainwindow` → `Totals: 58 passed, 0 failed, 0 skipped`
  - `test_clipboard` → `Totals: 4 passed, 0 failed, 0 skipped`
  - `test_panewidget` → `Totals: 66 passed, 0 failed, 0 skipped`
  - full suite `RC_TEST_TRASH=1 ctest …` → `100% tests passed, 0 tests
    failed out of 18` (58.2 s).
  These supersede the draft's 51 / 4 / 48 / out-of-17, which were
  measured at `46cf3fd`, before OPS-002, TABS-001 and COLS-001
  merged; the run re-measures at M0 again, on the tree THUMB-001 has
  just merged into.
  Qt's `Totals` counts `initTestCase`/`cleanupTestCase` beyond the
  slots (measured, `SPEC-OPS-001/progress.md`; `SPEC-COLS-001/plan.md`
  §I).
- Nothing in the code records a clipboard history today (grepped: no
  `ClipboardHistory`, no history window). No shortcut in `src/` uses
  `Ctrl+Shift+V` (grepped); the Edit menu has room after the copy-text
  group, and the existing Edit-menu test pins only its first three
  actions (§1).

## 7. Contradictions with the roadmap brief

- "An exclusion list of apps" is not offerable in a Qt-only
  implementation (§4). The SPEC scopes it out; the secret-mark rule,
  the only-this-app switch, pause and off carry the privacy load.
  Recorded as the §S-1 decision (plan.md §S-1).
- "What an app marks as secret is never kept" is directly reachable on
  Windows (formats carry the markers, §3) but needs the registered
  `QUtiMimeConverter` on macOS; without it a plain Qt app cannot see
  the mark there at all. The requirement stands; M0 proves the
  mechanism, with the honest fallback documented if it fails
  (plan.md §S-2).
- The brief said "in any app": true for every kind through the poll +
  signal feed, with the macOS background-picture edge of §2.

## 8. Not verified

- The `QUtiMimeConverter` mapping surfacing on a **real** NSPasteboard
  (offscreen never consults converters) — M0, person-run.
- Real-platform `dataChanged` behaviour around activation on macOS
  (source-read conclusion of §2, not probed on this machine).
- The Windows marker formats on a real Windows machine (doc-based;
  no Windows machine was available).
- What macOS 14+ system-sensitive marking exposes — nothing public is
  known; not probed.
- Whether the owner's password managers mark copies at all (KeePassXC
  does not on Windows, §3; 1Password's browser extensions may not).
- Line numbers after the edits (they shift); the plan cites lines as
  they are before each milestone and re-reads them at M0.
