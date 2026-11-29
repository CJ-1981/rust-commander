# SPEC-CLIP-001 — Research

Date: 2026-11-29. All line numbers are from the working tree at HEAD
`7f22461` (clean: only an untracked routing file under `.moai/state/`).
Every reference below was read at that line while writing this document.

## 1. Where the commands live today

- `src/app/MainWindow.cpp:157` — `createActions()`. The `make` helper
  (`:162-175`) gives an action its icon, its shortcuts, a tool tip of the
  form "Text (key)" and a handler; `pane()` (`:176`) is `m_active`.
- `:186-187` — `a.copy`, text "Copy", key `F5`, calls
  `pane()->copyToOtherPane()`; tool tip overridden to "Copy the selected
  items to the other pane (F5)". `:188-189` — `a.move`, `F6`.
- `:397-401` — `menuActions`, the list the panes show in their context
  menu, handed over with `setMenuActions`.
- `:405-429` — the tool bar row: `{action, &PaneWidget::hasWork}` entries
  (`a.copy` at `:421`), handed over with `setActions` (`:428-429`).
- `:432-463` — `createMenus()`: File (`:435`), then Go (`:464`), View
  (`:478`), Help (`:499`).
- `:509-541` — `createKeyRow()`: eight function-key buttons (`:518-519`).
  Not touched by this SPEC.
- `:697-720` — `refreshActions()`: `work` (`:705`) enables copy, move,
  trash, erase (`:707-709`).
- `:116-119` — after `OperationRunner::finished` both panes refresh.
- `:56-60`, `:827-857` — `typesText()` and the key forwarding of the event
  filter: only bare keys are forwarded to the file list; a key with Ctrl
  pressed is not. So `Ctrl+C` pressed on a button would reach nothing unless
  it is a shortcut.

## 2. PaneWidget

- `src/panels/PaneWidget.h:40-41` — constructor
  `PaneWidget(Dialogs &, OperationRunner &, QWidget *parent, QMenu *themeMenu)`.
- `:46-48`, `:54-57` — `selectedPaths()`, `cursorPath()`, `hasCursor()`,
  `hasWork()`. Implemented at `src/panels/PaneWidget.cpp:405-413`: both are
  empty while the listing on show is not the folder shown
  (`showsTheFoldersRows()`, `:400-403`).
- The "marks, else the cursor row" rule is written out three times:
  `:1043-1046` (delete), `:1172-1175` (copy to the other pane),
  `:1183-1186` (move). The new functions follow the same shape.
- `:1152-1168` — `copyTo` / `moveTo`: `m_runner.copy/move(what, targetFolder)`
  with no Done callback.
- `:1192-1230` — `dropped()`: local-file URLs to paths, then a queued
  `m_runner.move/copy(paths, targetFolder)`. A paste does the same without
  the menu and without the queue hop.
- `:1232-1242` — `showContextMenu()`: `m_openAction`, then `m_actions`,
  a separator, `m_terminalAction`, then `menu.exec(...)`. `exec` blocks the
  caller until the menu closes, which is why a test cannot read the menu
  from the outside; see §7.
- `:457-481` — `setActions()` rebuilds the tool bar and wraps every window
  action in an `ownAction()` (`:495-512`): a copy with the same text, icon
  and tool tip, which first makes its pane the active one and then triggers
  the window's action.
- `:524-534` — `updateActions()`: `Ready = bool (PaneWidget::*)() const`
  (`PaneWidget.h:64`) decides enabled/checked per button. `updateStatus()`
  (`:1244-1247`) calls it on every listing, selection or row change.
- `:220-223` and `:588-597` — every child gets the pane's event filter; the
  first click, focus or wheel in an inactive pane makes it active. A
  `FileView` that receives the keyboard focus emits `activated()`
  (`src/panels/FileView.cpp:660-663`).
- `PaneWidget.h:199-200` — the pane holds `FileModel *m_model` and
  `FileProxyModel *m_proxy`; `FileProxyModel::fileModel()` exists too
  (`src/panels/FileProxyModel.h:46`, `FileProxyModel.cpp:19-22`).

## 3. FileView: Esc, context menu, the "into itself" rule

- `src/panels/FileView.cpp:450-547` — `keyPressEvent`. `Esc` is handled in
  one place only: with the quick search open it puts the cursor back
  (`:473-475`). A bare `Esc` with no quick search falls through to
  `QTableView::keyPressEvent` (`:546`), which does nothing with it. The
  brief's "Esc puts the cursor back" is true only for the quick search.
- `:427-438` — `contextMenuEvent`: selects the row under the pointer unless
  it is one of the selected, emits `activated()` and `contextMenuRequested`.
- `:39-55` — `kPathCase` (case-insensitive on Windows), `samePath()`,
  `isAtOrInside()`: "Whether `path` is `folder` itself or lies inside it".
- `:68-78` — `targetInsideDragged()`, with the comment "a folder can't go
  into itself or into its own contents". `dropIsPossible()` (`:236-247`)
  is the public static that uses both.
- All three helpers are in the file's anonymous namespace; nothing outside
  `FileView.cpp` can call them today.
- `src/ops/FileOps.cpp:243-257` — `Engine::placement()`: the same rule by
  `fs::equivalent` (through links and case) and by the `source + '/'`
  prefix; the messages "%1 can't be copied into itself." (`:543`) and
  "%1 can't be moved into itself." (`:572`). `FileOps` fails the whole
  operation when one item is inside; that is why the paste rules run first
  and leave such a paste unqueued (REQ-CLIP-010).

## 4. FileModel: icons

- `src/panels/FileModel.cpp:334-335` — `DecorationRole` returns
  `iconFor(*entry)` for the Name column; `iconFor` is at `:250`.
- `src/panels/FileModel.h:133` — `mutable QFileIconProvider m_icons`.
- `src/app/Icons.cpp:24` — `kDisabledOpacity = 0.4`, "What can't be used
  now is still to be seen, only clearly dimmed." The same figure is used
  for cut rows (REQ-CLIP-005), so the two kinds of dimming look alike.
- Icons are Lucide SVGs. `resources/icons/` has `copy.svg` (used by `F5`)
  but no `scissors` and no `clipboard-paste`; `resources/icons/README.md`
  names the source URL and the Lucide commit `9cb3934c`; the ISC text is
  `resources/licenses/lucide.txt:1-8`. Two icon files are added by this
  SPEC and listed in `resources/resources.qrc`.
- `CMakeLists.txt:90-94` reads the icon list from the .qrc, so a new icon
  needs no CMake edit — but the new source pair and the new test do.

## 5. The runner's contract

- `src/ops/OperationRunner.h:30-38` — `Done = std::function<void(const QString &error)>`
  (`:30`), `copy(sources, targetFolder, done)` (`:37`), `move(...)` (`:38`);
  `error` is empty "when all is done, and when the user stopped it"
  (`:27-29`).
- `src/ops/OperationRunner.cpp:102-120` — both queue one job;
  `:145-152` — `enqueue` runs at once or appends to `m_queue`;
  `:154-179` — when the job is over: the error is told (`:169-171`), then
  `done(error)` (`:172-174`), then `finished()` (`:175`).
- `tests/operationrunner.cpp:250` records "stopping is not a failure".
  So the Done of a cut is called exactly once, whatever happens.
- `src/tools/DuplicatesWindow.cpp:987-989` — the dangling-link pattern:
  `if (!info.exists() && !info.isSymLink()) return;`.

## 6. The system clipboard on the offscreen platform (probe)

A small Qt Widgets program (not part of the repository, compiled in `/tmp`
against the project's Qt 6.10.3, deleted afterwards) was run twice with
`QT_QPA_PLATFORM=offscreen`. Results, identical both times:

| Step | `dataChanged` count | Observation |
|---|---|---|
| start | 0 | `clipboard()->mimeData()` is **null** (dereferencing it crashed the first probe, exit 139) |
| `setMimeData(first)` | 1 | emitted synchronously inside the call |
| 100 ms idle | 1 | nothing further |
| `setMimeData(first)` again (same pointer) | 2 | emitted again |
| `setMimeData(second)` | 3 | `mimeData()` returns the very pointer that was set |
| `clear()` | 4 | `mimeData()` is null again |

Conclusions for the plan:

- Offscreen keeps the clipboard **in this process**: the pointer set is the
  pointer read back. The tests therefore see only what they set.
- `dataChanged` fires for every `setMimeData`, also with the same pointer,
  and only synchronously. The spurious, delayed signals of real platforms
  do not occur here; REQ-CLIP-013's rule is tested by emitting the signal
  by hand (`emit clipboard->dataChanged()` is allowed from outside).
- `mimeData()` must be checked for null before use (the first probe
  crashed on it).

Not verified: that the offscreen platform never writes to the real macOS
pasteboard. It follows from Qt's design (the offscreen plugin ships no
clipboard integration, so `QPlatformClipboard`'s in-memory default is used),
and the existing suite already calls `clipboard()->setText` offscreen
(`src/tools/ChecksumWindow.cpp:1180`), but the pasteboard was not read
back. See §9.

## 7. Tests and helpers

- `tests/panewidget.cpp:66-126` — `Fixture`: `<temp>/home/a` with the
  folder `b` (holding `three.md`), `one.txt`, `two.txt`, and an empty
  `<temp>/home/other`; `ScriptedDialogs` (`:34-62`) records `questions`,
  `told`, `targets` and answers overwrite questions with `Cancel`;
  `QSignalSpy operations` on `OperationRunner::finished` (`:73`); `select()`
  (`:109-113`) selects one row with the cursor on it; `drop()` (`:115-125`).
- `:668-690` — `copyingAndMovingIntoAFolder`: the pattern to copy
  (`QTRY_COMPARE_WITH_TIMEOUT(f.operations.count(), before + 1, 15000)`).
- `:692-710` — `copyingToTheOtherPaneIsAskedFor`: "Nothing marked: the row
  under the cursor stands for the selection" (`:705-709`).
- The class declares 29 tests under `private slots:`;
  `tests/mainwindow.cpp` declares 29 (`:119-151`, between `init()` and the
  trailing `private:`). The new tests go into the same lists, before the
  trailing `private:`.
- `tests/mainwindow.cpp:44-48` — `pressSequence()`: presses the first key of
  a portable sequence as the platform turned it into. Use it for `Ctrl+C`
  and friends (the comment at `:41-43` says why a raw `Ctrl` from QTest
  disagrees on macOS).
- `:50-109` — `Fixture`: `<temp>/a` (with `one.txt`, `two.txt`, `sub/`)
  and `<temp>/b` (with `note.txt`), `click()` (`:89-95`) makes a pane the
  active one, `settle()` (`:77-83`) waits for both listings.
- `:187-204` — `tabGoesToTheOtherPaneButNotFromAField`: how a field keeps
  its key (`showFilter()`, then a key click on `filterField()`).
- `:663-695` — the command line is `findChild<CommandLine *>()`; `Esc`
  there clears it and gives the keyboard back.
- `:411-448` — the tool bar is `pane->findChild<QToolBar *>()`; the View
  menu is found through `f.window->menuBar()->actions()` (`:457-461`).
- `:640-661` — a `QLabel *` of the pane takes focus for a "focus elsewhere"
  case.
- `tests/helpers.h:22-80` — `writeFile`, `makeFolder`, `setHiddenAttribute`,
  `names`, `rowOfName`. There is no helper for symbolic links.
- `src/viewer/ViewerWindow.h:26` — `editor()` returns the `QPlainTextEdit`.
- `src/panels/PathBar.h:45`, `:60` — the path field is a `QLineEdit`
  (`m_edit`), shown by `edit()`.
- `CMakeLists.txt:141-148` — `APP_TESTS` and the loop that builds
  `tests/<name>.cpp` into `test_<name>`; `:21-80` the `app_core` sources
  (`src/ops/*` at `:50-55`).

## 8. Contradictions with the brief

- The brief said Esc "puts the cursor back" in `FileView`. That is true only
  while the quick search is open (`src/panels/FileView.cpp:463-476`); a
  bare `Esc` at other times reaches `QTableView` and does nothing. The SPEC
  adds the clearing of a cut as a new `Esc` meaning, behind the quick
  search's (AC-008a).
- The brief named `resources/icons/README.md` as the place to check icons
  and suggested `scissors` or `cut`, `clipboard-paste`: none of them exists
  in `resources/icons/`. Adding two Lucide files is part of the work.

## 9. Not verified

- Whether the offscreen platform writes to the real pasteboard (§6).
- The behaviour of `QClipboard::dataChanged` on the Cocoa and Windows
  platforms: the documentation warns of spurious signals on some platforms
  (macOS: when the application becomes active); not probed here.
- What Qt's macOS menu bar does with two actions whose text is "Copy": by
  Qt's text heuristic (`QAction::TextHeuristicRole`) "Cut", "Copy" and
  "Paste" are given the system roles and merged into the Edit menu, so the
  `F5` "Copy" of the File menu may move there too. The offscreen tests use
  a `QMenuBar` widget and cannot see it.
- Whether `QFileIconProvider` icons have a Disabled pixmap at 16 px; the
  plan therefore paints the dimmed icon instead of asking for a mode.
- Windows: symbolic links in a test need a privilege; the edge case of
  AC-006a is skipped there.
- Line numbers after the edits (they shift); the plan cites the lines as
  they are before each milestone.
