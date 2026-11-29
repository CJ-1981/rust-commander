# SPEC-CLIP-001 — Implementation Plan

Tier M. Route A (main-direct, late-branch: no branch at plan time).
Development mode: `tdd` (`quality.yaml` `constitution.development_mode`),
applied as RED -> GREEN -> REFACTOR, requirement by requirement. Line
numbers are those of the working tree on 2026-11-29 (HEAD `7f22461`, clean).

## §A Context

See `spec.md` §A-§B and `research.md`. The feature is one new small class
(`FileClipboard`), five methods on `PaneWidget`, three actions, a menu, two
buttons' worth of wiring, a dimmed icon in `FileModel`, an `Esc` in
`FileView`, two icons, and tests. Nothing under `FileOps` or
`OperationRunner` changes: a paste is `OperationRunner::copy/move` with a
Done callback, which is the path `F5`/`F6` already take
(`src/panels/PaneWidget.cpp:1152-1168`).

## §B Decision 1 (most likely to change): where the three actions live

One set of `QAction`s, owned by `MainWindow`, with the shortcut context
`Qt::WidgetWithChildrenShortcut`, added to each pane's `FileView` with
`QWidget::addAction`. `PaneWidget` does **not** make `ownAction()` copies
for the keys.

Reasons:

- The context is what keeps the text fields free (REQ-CLIP-002): Qt looks
  for a `WidgetWithChildrenShortcut` only in the focus widget and its
  ancestors. The filter, the path field, the command line and the viewer
  are not inside a `FileView`, so they never see it; their `QLineEdit` /
  `QPlainTextEdit` keep `Ctrl+C`/`X`/`V` for text.
- The existing forwarding of keys to the file list (`src/app/MainWindow.cpp:827-857`)
  only forwards bare keys, so a `Ctrl`+key pressed on a button or label
  goes nowhere. That is acceptable (the README says the keys act on the
  active pane; a text-free focus goes back to the file list on the next
  click). Not widened here.
- `ownAction()` (`src/panels/PaneWidget.cpp:495-512`) is for the tool bar
  row, where each pane shows its own button and makes itself active on
  trigger. A key press already has the focus inside the pane's `FileView`,
  which makes the pane active through `FileView::focusInEvent`
  (`src/panels/FileView.cpp:660-663`), so nothing is gained from a second
  set of actions.
- One `QAction` may sit in a menu and in two widgets at once; Qt keeps its
  `associatedObjects`. The tool bar still gets `ownAction` copies like
  every other button (the row is rebuilt by `setActions`,
  `src/panels/PaneWidget.cpp:457-481`).

Rejected: `Qt::WindowShortcut` (the default the `make` helper leaves) —
would fire from any field; per-pane actions — twice the wiring for no
behaviour.

## §C Decision 2: who owns the clipboard and what the pane is told

- `MainWindow` owns one `FileClipboard`, shared by both panes
  (`addPane()`, `src/app/MainWindow.cpp:142-155`, hands it over with
  `pane->setFileClipboard(...)`).
- `PaneWidget` gets a **setter**, not a constructor argument, because the
  tests build panes with `PaneWidget pane{dialogs, runner}`
  (`tests/panewidget.cpp:72`). Without a clipboard the pane behaves as
  today: `canPaste()` is false, cut and copy do nothing.
- `FileModel` is not told about the clipboard. It gets
  `void setCutPaths(const QStringList &paths)` and draws those rows
  dimmed; the pane calls it whenever the clipboard says `changed()`. The
  model keeps no pointer to anything alive outside it, and relistings
  (`setPath`) need no extra handling: the paths are matched by name.

## §D Decision 3: the stale-clipboard rule in code

`FileClipboard` connects `QClipboard::dataChanged` once in its constructor.
The handler, in this order:

1. return at once while `m_publishing` is set (the signal that the app's
   own `setMimeData` raises; the probe shows it is raised synchronously
   and even for the same pointer);
2. if the own part is a **copy** and the system clipboard's local URLs
   are not equal to `m_published` (the list published last), drop the own
   part;
3. emit `changed()` always (the Paste button may have to follow the
   system clipboard).

Step 2 compares **content**, not a flag set around the publish: a delayed
or spurious `dataChanged` (the Cocoa platform raises one when the app
becomes active) finds the published URLs still there and drops nothing.
A cut never publishes, so it is never touched. Tested by emitting the
signal by hand with the data still in place (AC-016).

## §E File-by-file plan (file:line before the edit)

| Site | Today | After |
|---|---|---|
| `src/ops/Clipboard.h`, `.cpp` (new) | — | `class FileClipboard : QObject`: `copy(paths)`, `cut(paths)`, `clear()`, `paths()`, `isCut()`, `isEmpty()`, `hasSomethingToPaste()`, `pasteSources()`, `takeCut()`/`cutId()`, signal `changed()`; `#include <QClipboard>`, `<QMimeData>`, `<QUrl>`, `<QGuiApplication>` |
| `CMakeLists.txt:50-51` | `src/ops/FileOps.cpp`, `.h` first of `src/ops` | `src/ops/Clipboard.cpp`, `src/ops/Clipboard.h` before them |
| `CMakeLists.txt:141-142` | `APP_TESTS` with 16 names | `clipboard` added after `checksum` |
| `src/panels/FileView.h:59` | `static bool dropIsPossible(...)` | beside it `static bool isAtOrInside(const QString &path, const QString &folder)`; `src/panels/FileView.cpp:52-55` moves out of the anonymous namespace and cleans both paths (`QDir::cleanPath`) before comparing |
| `src/panels/FileView.h:78` | signal `activated()` | new signal `escapePressed()` |
| `src/panels/FileView.cpp:488-537` | `if (bareKey(event))` switch | `case Qt::Key_Escape: emit escapePressed(); return;` — after the quick-search block (`:463-486`), which keeps its own `Esc` |
| `src/panels/FileModel.h:82-90` | no setter | `void setCutPaths(const QStringList &paths);` private `QSet<QString> m_cut` |
| `src/panels/FileModel.cpp:334-335` | `DecorationRole` returns `iconFor(*entry)` | returns `iconFor(*entry)` dimmed to 40% for a path in `m_cut`; `setCutPaths` emits `dataChanged` (Name column, `Qt::DecorationRole`) for rows that left or entered the set |
| `src/panels/PaneWidget.h:77` | `setMenuActions` | `void setFileClipboard(FileClipboard *);` then `cutSelected()`, `copySelected()`, `paste()`, `pasteTarget()`, `canPaste()` (public), `fillContextMenu(QMenu *)` (public) |
| `src/panels/PaneWidget.h:190-193` | private helpers | `void clipboardChanged();`, `FileClipboard *m_clipboard = nullptr;` |
| `src/panels/PaneWidget.cpp:376` | `contextMenuRequested` wiring | connect `FileView::escapePressed` -> clear a cut; in `setFileClipboard` connect `FileClipboard::changed` -> `clipboardChanged()` |
| `:1232-1242` | `showContextMenu` builds and `exec`s | body split: `fillContextMenu(QMenu *)` adds `m_openAction`, `m_actions`, separator, `m_terminalAction`; `showContextMenu` calls it and `exec`s |
| `src/app/MainWindow.h:15`, `:24-66`, `:80` | `Actions` struct; `actions()` | `class FileClipboard;` forward; `cut`, `copyToClipboard`, `paste` in `Actions` (after `move`, `:32`); `FileClipboard *fileClipboard() const` |
| `src/app/MainWindow.cpp:142-155` | `addPane()` | `m_clipboard` created in the constructor before `addPane()`; `pane->setFileClipboard(m_clipboard)` |
| `:157-205` | `make(...)` for the pane's actions | after `a.move` (`:188-189`): `make(&a.cut, "scissors", tr("Cut"), {key("Ctrl+X")}, [pane] { pane()->cutSelected(); })`, `make(&a.copyToClipboard, "copy", tr("Copy"), {key("Ctrl+C")}, [pane] { pane()->copySelected(); })`, `make(&a.paste, "clipboard-paste", tr("Paste"), {key("Ctrl+V")}, [pane] { pane()->paste(); })`; `setShortcutContext(Qt::WidgetWithChildrenShortcut)` on the three; tool tips overridden as at `:187` |
| `:116-119` | refresh on `finished` | connect `m_clipboard->changed` -> `refreshActions` |
| `:397-401` | `menuActions` | `a.cut, a.copyToClipboard, a.paste` inserted before `a.selectAll` |
| `:417-418` | separator, then `a.newFolder` | `{a.paste, &PaneWidget::canPaste}` first in that group |
| `:463-464` | File ends, Go begins | `QMenu *edit = menuBar()->addMenu(tr("&Edit"));` with `a.cut`, `a.copyToClipboard`, `a.paste` |
| `:707-709` | `work` loop | add `m_actions.cut`, `m_actions.copyToClipboard`; then `m_actions.paste->setEnabled(pane->canPaste())` |
| `resources/icons/scissors.svg`, `clipboard-paste.svg` (new), `resources/resources.qrc` | absent | Lucide `scissors` and `clipboard-paste`, unmodified, from the commit named in `resources/icons/README.md:9`; listed in the .qrc |
| `tests/clipboard.cpp` (new) | — | `test_clipboard`: two tests (AC-015, AC-016) |
| `tests/panewidget.cpp:165-206` | 29 slots | 9 new slots (M3) |
| `tests/mainwindow.cpp:116-152` | 29 slots | 6 new slots (M4) |

## §E.1 `PaneWidget::paste()` — the order of the rules

1. `FileClipboard *clip = m_clipboard; if (!clip) return;`
2. `const QStringList all = clip->pasteSources(); if (all.isEmpty()) return;`
3. `const QString target = pasteTarget(); if (target.isEmpty()) return;`
4. inside: any `FileView::isAtOrInside(target, source)` -> `m_dialogs.tell(tr("Paste"), <message with "itself">)` and return (nothing is queued).
5. gone: keep those with `QFileInfo(p).exists() || QFileInfo(p).isSymLink()` (`src/tools/DuplicatesWindow.cpp:987-989`); if all gone -> tell, and a cut is cleared (it names nothing); return.
6. there: drop those whose `QFileInfo(p).absolutePath()` is the target (`isAtOrInside` without the prefix, i.e. `samePath`); if all -> tell "already", return.
7. if some were dropped in 5 or 6, tell how many ("1 of 3", "2 of 3").
8. `const bool move = clip->isCut(); const auto id = clip->cutId();` then
   `m_runner.copy/move(kept, target, move ? [clip, id](const QString &) { clip->clearCut(id); } : Done{})`.
   While a cut is on its way (`takeCut()` set `m_cutPending`) `hasSomethingToPaste()` is false and the rows stay dimmed, so a second `Ctrl+V` before the Done cannot queue the same move twice. `clearCut(id)` clears only if the clipboard still holds that cut (a Copy made in the meantime is kept).
9. `refresh()` is not called here: `MainWindow` refreshes both panes on `OperationRunner::finished` (`src/app/MainWindow.cpp:116-119`).

`cutId()`: a counter `FileClipboard` raises on every `cut()`. Small, and
it keeps the Done from clearing a newer clipboard.

## §F Milestones (RED -> GREEN)

Rules for every milestone: write the test first, build, record the
failure (`progress.md` §E.2), then the code. A compile error is accepted
as the first RED for a new API; for the three core behaviours (AC-002,
AC-013, AC-014) add empty declarations first and record a failing
assertion before the body is written.

### M1 — `FileClipboard` (REQ-CLIP-004, 005, 008, 013; AC-015, AC-016)

1. `git status --porcelain` recorded (only the untracked routing file).
2. RED: `tests/clipboard.cpp` with `aCopyIsPutOnTheSystemClipboardAndACutIsNot`
   and `aCopyReplacedByAnotherProgramIsDroppedButACutStays` as in
   `acceptance.md`; `CMakeLists.txt` entries (§E). Build fails: no
   `ops/Clipboard.h`.
3. GREEN: `Clipboard.h/.cpp` per §D and research §6: `mimeData()` may be
   null; `publish()` sets `m_publishing` around
   `QGuiApplication::clipboard()->setMimeData(mime)` and remembers
   `m_published`; `systemUrls()` returns `{}` on a null mime.
4. Build, run: `Totals: 4 passed, 0 failed, 0 skipped`.

### M2 — `FileView` and `FileModel` primitives (no test of their own)

1. `FileView::isAtOrInside` public static with `QDir::cleanPath`; the
   three callers in `FileView.cpp` (`:73`) unchanged in behaviour.
2. `FileView::escapePressed`, emitted for a bare `Esc` after the quick
   search.
3. `FileModel::setCutPaths` with the dimmed icon: paint `icon.pixmap(16, 16)`
   into a `QPixmap` with `QPainter::setOpacity(0.4)`
   (`src/app/Icons.cpp:24` has the same figure for disabled icons).
4. Build; `test_fileview` and `test_filemodel` keep their totals.

### M3 — `PaneWidget` (REQ-CLIP-001, 003, 005-012; AC-001..008, AC-002a)

RED first: the nine tests of `acceptance.md` in `tests/panewidget.cpp`,
each with `FileClipboard clip; f.pane.setFileClipboard(&clip);` and the
clipboard-clearing helper. Shared helper in the anonymous namespace:
`alphaSum(const QModelIndex &nameIndex)` — sum of the alpha channel of the
`DecorationRole` pixmap (for AC-002 and AC-008).

| Test | Notes |
|---|---|
| `aCopiedItemIsPastedAsACopyAndCanBePastedAgain` | `f.select()` twice with `Select` for two rows, as at `tests/panewidget.cpp:673-675` |
| `aCutItemIsMovedAndTheCutIsOver` | dimming ratio 0.3-0.5 against `two.txt`; after the paste `QTRY_COMPARE_WITH_TIMEOUT(f.rows(), 1, 5000)` on `a` |
| `pasteGoesToTheFolderUnderTheCursorWhenItIsTheOnlyOneSelected` | system clipboard set with `QUrl::fromLocalFile`; `pasteTarget()` is public for this |
| `aFolderIsNotPastedIntoItself` | `told.last().contains("itself")` |
| `whatIsAlreadyInTheFolderIsLeftOut` | `told.last().contains("1")`, then `contains("already")` |
| `aSourceThatIsGoneIsSkippedAndReported` | plus AC-006a with `QFile::link(...)`, `#ifdef Q_OS_WIN` -> `QSKIP` |
| `filesFromTheSystemClipboardArePastedWhenOurOwnIsEmpty` | `QVERIFY(!f.pane.canPaste())` before |
| `escapeClearsACutButNotACopy` | `QTest::keyClick(f.pane.files(), Qt::Key_Escape)`; AC-008a opens the quick search with a letter first |
| `aCutIsOverWhenItsPasteIsStopped` | `f.runner.cancel()` right after `paste()` |

GREEN: `PaneWidget` per §E and §E.1. Expected: `Totals: 40 passed, 0 failed, 0 skipped`.

### M4 — `MainWindow` (REQ-CLIP-002, 003, 014, 015; AC-009..014)

RED: six tests in `tests/mainwindow.cpp`:

| Test | Notes |
|---|---|
| `withNothingToWorkOnCopyCutAndPasteAreDisabled` | `Fixture f{}` with the right pane sent to a new empty folder; `QTRY_VERIFY(!f.right()->hasWork())` |
| `theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane` | menu found as at `tests/mainwindow.cpp:457-461`; `edit->actions()` compared as pointers with `f.window->actions()` |
| `theContextMenuOffersCutCopyAndPaste` | `QMenu menu; f.left()->fillContextMenu(&menu);` |
| `thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs` | `buttonFor` (`src/panels/PaneWidget.h:79`); `findChild<QWidget *>("keyRow")` (`src/app/MainWindow.cpp:514`) |
| `ctrlCXAndVActOnTheActivePaneFromTheFileList` | `pressSequence` (`tests/mainwindow.cpp:44-48`) with the focus in the pane's `files()` |
| `ctrlCXAndVEditTheTextOfAFieldAndPasteNoFiles` | filter via `showFilter()`; command line via `findChild<CommandLine *>()` after `actions().commandLine->trigger()`; path field via `typePath()` then the pane's `QLineEdit` that is not the filter; editor via `F4` and `ViewerWindow::editor()` (`src/viewer/ViewerWindow.h:26`); close the viewer with `Esc` at the end |

GREEN: `MainWindow` per §E, the icons (M5 step 1 may come first so that
`Icons::setIcon` finds them). Expected: `Totals: 37 passed, 0 failed, 0 skipped`.

### M5 — Icons and verification

1. Fetch `scissors.svg` and `clipboard-paste.svg` from Lucide at the
   commit of `resources/icons/README.md:9`; add them to
   `resources/resources.qrc`. Unmodified (the README says so of all).
2. `cmake --build build` — exit 0 (reconfigure picks up the new sources
   and the new test).
3. `QT_QPA_PLATFORM=offscreen ./build/bin/test_clipboard`,
   `test_panewidget`, `test_mainwindow` — the totals of M1, M3, M4.
4. `for i in 1 2 3 4 5; do QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow >/dev/null 2>&1; echo "run $i exit: $?"; done`
   — five times 0 (keyboard tests are the ones that could flake).
5. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
   — `100% tests passed, 0 tests failed out of 17`.
6. `git diff --name-only -- src tests CMakeLists.txt resources` — exactly
   the files of §J.
7. `git diff -- src/ops/FileOps.cpp src/ops/FileOps.h src/ops/OperationRunner.cpp src/ops/OperationRunner.h`
   prints nothing.
8. `git diff -- src/app/MainWindow.cpp | grep -c keyRow` prints 0.
9. Record evidence in `progress.md` §E.2 and the §E.3 signal.

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Clipboard | `QT_QPA_PLATFORM=offscreen ./build/bin/test_clipboard 2>&1 \| grep Totals` | `4 passed, 0 failed, 0 skipped` |
| Pane | `… ./build/bin/test_panewidget 2>&1 \| grep Totals` | `40 passed, 0 failed, 0 skipped` |
| Window | `… ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `37 passed, 0 failed, 0 skipped` |
| Stability | the 5x run of M5-4 | `exit: 0` five times |
| Suite | `cmake --build build && RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 17` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | the files of §J |
| Frozen code | `git diff --stat -- src/ops/FileOps.cpp src/ops/FileOps.h src/ops/OperationRunner.cpp src/ops/OperationRunner.h` | empty |
| Key row | `git diff -- src/app/MainWindow.cpp \| grep -c -i keyrow` | 0 |

## §H Hazards and their handling

- **H-1 `dataChanged` on real platforms.** The probe (research §6) only
  shows the offscreen behaviour: synchronous, once per `setMimeData`. The
  Cocoa platform raises `dataChanged` when the app becomes active and the
  pasteboard changed meanwhile; whether it is raised spuriously with the
  same data was not verified. Handling: §D compares content, so a signal
  that finds the published URLs in place changes nothing. If a platform
  reports the URLs in a different spelling (a trailing slash), the
  comparison fails and the copy is dropped wrongly; then compare
  `QUrl::toLocalFile()` strings cleaned with `QDir::cleanPath`.
- **H-2 Null `mimeData()`.** Offscreen it is null before the first set and
  after `clear()` (the probe crashed on it). Every read goes through
  `systemUrls()`, which returns `{}` for null.
- **H-3 The test process is its own clipboard.** Tests see only what they
  set, but they also see what an earlier test left. Every new test clears
  both parts first (helper). Whether the offscreen platform ever writes
  the real pasteboard was not verified (research §9).
- **H-4 macOS menu roles.** Qt's text heuristic gives "Cut", "Copy",
  "Paste" the system menu roles and merges them into the Edit menu; the
  `F5` action is also called "Copy". On the native menu bar the two may
  end up side by side or the `F5` one may move out of File. Not visible
  offscreen. Handling: if the manual look on macOS shows it, set
  `setMenuRole(QAction::NoRole)` on `a.copy` (and on the new three if
  they should not merge); record it in `progress.md`.
- **H-5 Symbolic links and "into itself".** `FileView::isAtOrInside`
  compares path strings; `FileOps` additionally resolves links and case
  (`src/ops/FileOps.cpp:243-256`). A folder reached through a link into
  its own link is caught only by `FileOps`, which then fails the whole
  operation with its own message and the Done clears the cut. Accepted;
  not reachable from the pane's listing without links.
- **H-6 Case on Windows.** `samePath` is case-insensitive there
  (`src/panels/FileView.cpp:39-44`); the "already in this folder" rule
  uses it, so `C:\A` and `c:\a` count as the same folder. Intended.
- **H-7 The overwrite question on a repeated paste.** A copy pasted into
  the same folder twice is stopped by rule E.1-6; into another folder
  that already holds the name, `OperationRunner` asks as for `F5`
  (inherited, not re-tested here).
- **H-8 Line numbers shift** after M2; re-read before each edit.

## §I Residual risks (not fixed here)

- A cut on rows that the pane no longer shows (the user navigated away)
  keeps dimming those paths wherever they are listed; `Esc` in any file
  list clears it.
- The viewer/editor is a separate window; its text fields are outside
  the `FileView` and so never see the shortcuts (AC-014 covers the
  editor; the viewer's read-only mode is the same widget).
- `README.md` and `.moai/project/product.md` are updated in the sync
  phase, not here.

## §J Files to modify

- `[ADD] src/ops/Clipboard.h`, `src/ops/Clipboard.cpp`
- `[ADD] tests/clipboard.cpp`
- `[ADD] resources/icons/scissors.svg`, `resources/icons/clipboard-paste.svg`
- `[MODIFY] CMakeLists.txt` (`:50-51`, `:141-142`)
- `[MODIFY] resources/resources.qrc`
- `[MODIFY] src/panels/FileView.h`, `src/panels/FileView.cpp`
- `[MODIFY] src/panels/FileModel.h`, `src/panels/FileModel.cpp`
- `[MODIFY] src/panels/PaneWidget.h`, `src/panels/PaneWidget.cpp`
- `[MODIFY] src/app/MainWindow.h`, `src/app/MainWindow.cpp`
- `[MODIFY] tests/panewidget.cpp`, `tests/mainwindow.cpp`
- Not modified: `src/ops/FileOps.*`, `src/ops/OperationRunner.*`,
  `README.md`, `createKeyRow()`.

## §K MX tag plan

Depth: standard (one new class, two existing functions change).

- `@MX:WARN` above the `dataChanged` handler: the signal can come
  delayed and spurious on Cocoa; the rule compares content (H-1).
- `@MX:NOTE` above `FileClipboard::publish()`: `m_publishing` guards the
  synchronous self-signal; never publish a cut.
- `@MX:WARN` above `PaneWidget::paste()`: all rules run before anything
  is queued; `FileOps` is not modified; order fixed in §E.1.
- `@MX:NOTE` at the three actions: `WidgetWithChildrenShortcut` is what
  keeps the text fields free; do not move them to `WindowShortcut`.
- `@MX:WARN` above `FileModel::setCutPaths`: emit `dataChanged` only for
  the Name column and `DecorationRole`, so the sort and filter are not
  re-run.
- `@MX:TODO` (optional) at `a.copy`: two actions called "Copy"; see H-4.

## §L Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`: late-branch,
nothing is created at plan time. A branch is switched to manually at PR
time if wanted (`git switch -c feat/SPEC-CLIP-001-clipboard`).

## §M Exclusions ("What NOT to build")

- Undo; "Copy path / Copy name"; "Paste as symlink"; `Cmd+Option+V`
  move-paste; `Preferred DropEffect` and promised files.
- Any change to `FileOps`, `OperationRunner`, `MainWindow::transfer`,
  `copyToOtherPane`/`moveToOtherPane`, or `createKeyRow()`.
- Anti-patterns: a `WindowShortcut` on the three actions; publishing a
  cut; a predicate in `FileModel` that points at the clipboard; a fixed
  `QTest::qWait` where a `QTRY_*` fits; a new test that leaves a cut or a
  system URL behind for the next test.
