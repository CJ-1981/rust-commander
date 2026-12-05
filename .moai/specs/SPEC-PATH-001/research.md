# SPEC-PATH-001 — Research

Date: 2026-11-29. All line numbers are from the working tree as read at
20:05 on 2026-11-29 (HEAD `ab70298`, plus the uncommitted work of
SPEC-CLIP-001). **The tree is moving:** another session is working on
SPEC-CLIP-001 in this checkout and rewrote `MainWindow.cpp`,
`PaneWidget.cpp` and both test programs at 20:03 (each test file gained
one test; the four clipboard actions got `QAction::NoRole`). Every
reference below was read at that line at 20:05; the run phase re-reads
them before each edit (hazard H-10 in `plan.md`). This SPEC is written
against the working tree, not against HEAD: it needs the Edit menu and
the file clipboard of SPEC-CLIP-001, which are not committed.

## 1. Where the three would hang

- `src/app/MainWindow.cpp:163-182` — `createActions()` and its `make`
  helper (`:168-181`): an icon by name (`Icons::setIcon(action,
  QLatin1String(icon))`, `:171`), shortcuts, a tool tip "Text (key)" or
  "Text", a handler, and the slot it is stored in. `make` always sets an
  icon name: an action without an icon is not made with it.
- `:196`, `:208-210` — `a.copy`, `a.cut`, `a.copyToClipboard` and
  `a.paste` get `setMenuRole(QAction::NoRole)` (added by SPEC-CLIP-001
  at 20:03; its test `noneOfCopyCutPasteAndF5HasAMenuRole`,
  `tests/mainwindow.cpp:198`). The three new actions follow them.
- `:206-207` — `make(&a.paste, ...)` and its tool tip; `:211-216` —
  the `WidgetWithChildrenShortcut` loop.
- `src/app/MainWindow.h:34-36` — `cut`, `copyToClipboard`, `paste` in
  `Actions`; `:129` — `m_themeMenu`, where a new menu pointer would sit.
- `src/app/MainWindow.cpp:424-426` — `menuActions`, handed to both panes
  with `setMenuActions`: `view, edit, rename, copy, move, trash, erase,
  newFolder, newFile, cut, copyToClipboard, paste, selectAll, properties`.
- `:492-495` — the Edit menu: `a.cut`, `a.copyToClipboard`, `a.paste`,
  between File and Go.
- `:432-456` — the tool bar row (`row` of `PaneWidget::Button`), handed
  over with `setActions` (`:456`). Not touched: the three get no button.
- `:542` — `createKeyRow()`: eight function-key buttons. Not touched.
- `:730` — `refreshActions()`: `work` (`:738`) enables copy, move,
  trash, erase, cut and copyToClipboard (`:740-743`); `paste` follows
  `pane->canPaste()` (`:745`). It runs from `setActivePane`
  (`src/app/MainWindow.cpp:688`), from `PaneWidget::stateChanged`
  (emitted at the end of `updateStatus()`, `src/panels/PaneWidget.cpp:1454`,
  on every listing, selection or row change) and from
  `FileClipboard::changed` (`src/app/MainWindow.cpp:118`).

## 2. PaneWidget

- `src/panels/PaneWidget.h:45-58` — `directory()`, `selectedPaths()`
  ("Paths of the selected items, top to bottom"), `cursorPath()` ("the
  item under the cursor; if there is none, the first selected one"),
  `hasCursor()`, `hasWork()`.
- `src/panels/PaneWidget.cpp:399` — `directory()`: the path of the
  current tab. It does not depend on the listing, so it has a value while
  `showsTheFoldersRows()` is false.
- `:407` — `showsTheFoldersRows()`: false until the listing of the
  folder gone to arrives. `selectedPaths()` (`:412`) and `cursorPath()`
  (`:417`) return empty while it is false. So "the marks, else the cursor
  row" is empty in that state, and `hasWork()` is false, which is what
  REQ-PATH-004 leans on: no new state is needed.
- `:1230-1239` — `copySelected()`, the shape the new functions take:
  `selectedPaths()`, and when that is empty and `hasCursor()`,
  `{cursorPath()}`.
- `:649` — the pane takes the name of an entry as
  `QDir(entry.path).dirName()`; the new `copyNames()` does the same.
- `src/panels/FileView.cpp:211` — `FileView::selectedPaths()` sorts the
  selected rows by row before reading their paths, so "top to bottom"
  holds whatever order they were marked in. Paths come from
  `FileEntry::path` as the model spelled them.
- No listing has a `..` row: `src/panels/FileModel.cpp` has no entry for
  the parent folder (searched for `".."`, `parentRow`, `isParent`), so no
  copied name can be `..`.
- `src/panels/PaneWidget.cpp:560` — `fillContextMenu(QMenu *)`:
  `m_openAction`, then every action of `m_actions` in the order given,
  a separator, `m_terminalAction`. A `QMenu`'s own `menuAction()` is a
  `QAction` and takes a place in that list like any other; a right-click
  first makes the pane active (`FileView::contextMenuEvent` emits
  `activated()`, `src/panels/FileView.cpp:443`), so the menu acts on the
  pane it was opened in.

## 3. The system clipboard

- `src/tools/SearchWindow.cpp:711` —
  `QGuiApplication::clipboard()->setText(texts.join(QLatin1Char('\n')))`,
  the precedent for "one item to a line" in this code base.
- `src/tools/ChecksumWindow.cpp:1180` — the same call for one hash.
- `src/ops/Clipboard.cpp:10, 85, 132` — every access goes through
  `if (QClipboard *clipboard = QGuiApplication::clipboard())`: the
  pointer can be null where there is no platform window, and the new code
  guards the same way.
- `setText()` writes to `QClipboard::Clipboard` (the default mode), the
  one `FileClipboard` reads; on Linux the mouse selection is not touched.

## 4. What happens to the file clipboard afterwards

- `src/ops/Clipboard.cpp:106-119` — `FileClipboard::systemClipboardChanged()`
  (REQ-CLIP-013, SPEC-CLIP-001 §D): on `QClipboard::dataChanged`, while
  the own part is a **copy** and the system clipboard's local URLs are
  not those published last, the own part is dropped and `changed()` is
  emitted; while it is a **cut**, nothing is dropped and only `changed()`
  is emitted.
- `setText()` puts `text/plain` on the clipboard and no URLs. So after
  "Copy path and name":
  - a copy of files on the clipboard is dropped; `canPaste()` becomes
    false in both panes and `refreshActions()` disables Paste, because
    `MainWindow` connects `FileClipboard::changed` to it
    (`src/app/MainWindow.cpp:118`);
  - a cut stays: its paths, its dimmed rows and Paste as they were.
- SPEC-CLIP-001 `research.md` §6 (its probe): offscreen, `dataChanged`
  is raised synchronously, once per write. The new code does not depend on
  the timing: the test of AC-007 waits with `QTRY_*`.

This is the one behaviour a user may not expect: after `Ctrl+C` on files
and "Copy path and name", a paste has nothing to bring until `Ctrl+C` is
pressed again. It is how every program treats one clipboard slot, and it
is the price of leaving `FileClipboard` as it is. Recorded as REQ-PATH-005
and hazard H-1 in `plan.md`.

## 5. Tests

- `tests/panewidget.cpp:70-96` — `Fixture`: the pane shows
  `<temp>/home/a`, which holds the folder `b` (holding `c` and
  `three.md`), `one.txt` and `two.txt`; `<temp>/home/other` is empty. The
  listing is folders first: `b`, `one.txt`, `two.txt`. `f.path(name)`
  joins onto `home`. `select(name)` (`:115`) puts the cursor on a row and
  selects it; `markAlso(name)` (`:179`) adds a mark; `clearClipboard()`
  (`:147`) is the helper SPEC-CLIP-001 added. The pane is built without a
  `FileClipboard`, which is fine: the three new pane functions do not use
  one.
- `tests/mainwindow.cpp:92-151` — `Fixture`: left pane on `a` (`sub`,
  `one.txt`, `two.txt`, `sub/inside.txt`), right pane on `b` (`note.txt`)
  or on a folder given to the constructor. The window starts with the
  **left** pane active (`src/app/MainWindow.cpp:96`, the first pane
  added); a test that wants the right pane clicks its empty viewport at
  `(5, 5)`, as `withNothingToWorkOnCopyCutAndPasteAreDisabled` does.
  `click(pane, name)` makes that pane the active one;
  `clearSystemClipboard()` (`:56`). `MainWindow::Actions` is read through
  `window->actions()`; buttons through `PaneWidget::buttonFor(action)`
  (`src/panels/PaneWidget.h:83`), which returns null for an action that
  has no button.
- `tests/mainwindow.cpp:1017` —
  `theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane` (AC-010 of
  SPEC-CLIP-001) compares the Edit menu's actions **exactly** with
  `{cut, copyToClipboard, paste}`. It changes with this SPEC to compare
  the first three (hazard H-7).
- Listing order is folders first: `sub`, `one.txt`, `two.txt`
  (SPEC-CLIP-001 `progress.md`, M4).
- Totals run in the plan phase at 20:06 from the `build/` the other
  session made at 20:03 (offscreen): `test_mainwindow` **38 passed,
  0 failed**, `test_panewidget` **41 passed, 0 failed**. Expected after
  this SPEC: 42 and 44.

## 6. Not verified here

- How the model spells paths on Windows (backslashes assumed, from
  `QDir`; no Windows machine in the plan phase).
- What a given target program does with `\n` line ends on Windows
  (Notepad, terminals and editors of the last years take it).
- Whether the offscreen platform ever writes the real pasteboard (SPEC-
  CLIP-001 `research.md` §9): unchanged by this SPEC, and its tests clear
  the clipboard before and after.
- Whether the line numbers of this document hold when the run begins:
  the other session may write again (hazard H-10).
