# SPEC-PATH-001 — Implementation Plan

Tier M (by file count: six files; well under 300 lines of code). Route A
(main-direct, late-branch: no branch at plan time). Development mode:
`tdd` (`quality.yaml` `constitution.development_mode`), applied as RED ->
GREEN -> REFACTOR, requirement by requirement. Line numbers are those of
the working tree as read at 20:05 on 2026-11-29 (HEAD `ab70298` plus the
uncommitted work of SPEC-CLIP-001), where every site was read.

## §0 Precondition: one writer at a time

Another session is working on SPEC-CLIP-001 in this checkout (its files
were rewritten at 20:03 on 2026-11-29, while this plan was audited). The
run phase of this SPEC must not start while that session is still
writing: both change the same four source files and the same two test
programs, and a build would pick up half-written code. Before M1:
`git status --porcelain` and the modification times of the six files are
read, the owner confirms the other session is done (or has committed),
and every line number of §E is re-read.

## §A Context

See `spec.md` §A-§B and `research.md`. The feature is three small
functions on `PaneWidget`, three `QAction`s without keys or icons in
`MainWindow`, a few lines in two menus, two lines in `refreshActions()`,
and tests. Nothing under `src/ops`, `FileView` or `FileModel` changes.

## §B Decision 1 (most likely to change): the shape in the context menu

Recommended: the **Edit menu** shows the three one under the other, after
a separator; the **context menu** of a file list shows them in one
submenu **"Copy to clipboard"**, placed after Paste.

Reasons:

- The Edit menu is where the user looks for clipboard commands; there the
  three are each one click and no more thinking.
- The context menu is already fourteen window actions and one pane action
  long (`src/app/MainWindow.cpp:424-426`). Three more rows at the top
  push Delete and the new-folder commands further down, for commands used
  far less often than those.
- One `QMenu` can be shown in two places, but only the context menu needs
  it here: the Edit menu takes the three actions themselves.
- The label "Copy to clipboard" is the wording of Total Commander's
  Edit menu entry for the group.

[NEEDS CLARIFICATION: context menu shape] The owner may prefer the three
flat in the context menu too, each one click away. Then no submenu is
made, the three go into `menuActions` after `a.paste`, and AC-006 reads
their positions directly. Everything else is the same.

Rejected: a submenu in both menus (two clicks in the Edit menu for
nothing); a dialog with the form to choose (Total Commander asks by
dialog only when a key is configured; here there is no key).

## §C Decision 2: what the text is

- One item to a line, joined with `\n`, no trailing line break: the form
  `SearchWindow` uses (`src/tools/SearchWindow.cpp:711`). No CRLF: no
  program of the last years needs it, and a `\r` pasted into a Unix
  terminal or a shell script is a stray character.
- Paths as the model spells them (`FileEntry::path`), names as
  `QDir(path).dirName()` gives them, as the pane already does
  (`src/panels/PaneWidget.cpp:649`). No quotes and no escaping, whatever
  is in a name: a quoted form helps in one shell and is wrong in the
  next, and "Copy name" of `my file.txt` should paste as that.
- "Copy path" is always the folder of the active pane's current tab
  (`directory()`), whether or not a row is marked. The rule of Paste
  (the folder under the cursor when it is the only item marked) is not
  applied: `Copy path` is for "where am I", and it works in an empty
  folder, where it is needed most.
- Folders count as items: "Copy path and name" of a marked folder gives
  the folder's own path.

## §D Decision 3: who does what

- `PaneWidget` gets three public functions: `copyPaths()`, `copyNames()`
  and `copyDirectoryPath()`. They need no `FileClipboard`, so a pane
  without one (as the pane tests build it) behaves the same.
- `MainWindow` makes the three actions without the `make` helper, which
  always sets an icon (`src/app/MainWindow.cpp:171`): a plain
  `new QAction(text, this)` with a handler. A plain `QAction`'s tool tip
  is its text.
- The three get `setMenuRole(QAction::NoRole)`, as the four clipboard
  actions next to them have (`:196`, `:208-210`), so that Qt's text
  heuristic on macOS cannot move them by their first word.
- The five existing copies of the "marks, else the cursor row" rule
  (`copySelected`, `cutSelected`, delete, copy and move to the other
  pane) are **not** folded into a helper here: a refactor of code another
  SPEC just wrote, with no behaviour to gain.

## §E File-by-file plan (file:line before the edit, as read at 20:05)

| Site | Today | After |
|---|---|---|
| `src/panels/PaneWidget.h:138-139` | `copySelected()`, `cutSelected()` | after them: `void copyPaths();`, `void copyNames();`, `void copyDirectoryPath();` with the comments of §C |
| `src/panels/PaneWidget.cpp:1230-1251` | `copySelected()`, `cutSelected()` | after them: the three functions and the private helper; `#include <QClipboard>`, `<QGuiApplication>` (`QDir` is in, `:18`) |
| `src/app/MainWindow.h:36` | `QAction *paste` | after it: `QAction *copyPathAndName`, `QAction *copyName`, `QAction *copyPath`; private `QMenu *m_copyTextMenu = nullptr;` (next to `m_themeMenu`, `:129`) |
| `src/app/MainWindow.cpp:206-216` | `make(&a.paste, ...)`, `NoRole` on the three, the shortcut-context loop | after the loop (`:216`): the three actions (plain `QAction`, `NoRole`, handler, slot), then `m_copyTextMenu = new QMenu(tr("Copy to clipboard"), this)` holding the three |
| `:424-426` | `menuActions` has `a.paste, a.selectAll` | `m_copyTextMenu->menuAction()` between them (under the flat alternative of §B: the three actions themselves) |
| `:492-495` | Edit menu: Cut, Copy, Paste | `edit->addSeparator();`, then `edit->addAction(...)` for each of the three |
| `:740-743` | `work` loop over six actions | `m_actions.copyPathAndName` and `m_actions.copyName` added to the list; `copyPath` is never disabled |
| `tests/panewidget.cpp:247-258` | 10 clipboard slots | 3 new slots (M1) |
| `tests/mainwindow.cpp:194-202` | 7 clipboard slots | 4 new slots (M2); `:1017` of the existing Edit-menu test compares `mid(0, 3)` |

The three actions are made in `createActions()` and the Edit menu is
filled in `createMenus()` (`:460`), which runs after it (`:104-105`);
`menuActions` is given to the panes inside `createActions()`. So the
submenu is created in `createActions()` too, right after the three
actions, and `menuActions` can hold its `menuAction()` there.

## §E.1 The three functions

```
copyPaths():   QStringList paths = selectedPaths();
               if (paths.isEmpty() && hasCursor()) paths = {cursorPath()};
               put on the system clipboard: paths.join('\n')   (nothing when empty)
copyNames():   the same rows; each path -> QDir(path).dirName(); joined as above
copyDirectoryPath(): put on the system clipboard: directory()    (nothing when empty)
```

"Put on the system clipboard" is one private helper,
`void putTextOnClipboard(const QString &text);`: returns on an empty
text, then `if (QClipboard *clipboard = QGuiApplication::clipboard())
clipboard->setText(text);` — the guard `src/ops/Clipboard.cpp:10` uses.
Nothing is told to the user: a menu command that has nothing to copy is
disabled (REQ-PATH-004); the guard is for a call from a test or a stale
state. No `FileClipboard` is touched and no signal of this pane is
emitted; `FileClipboard` hears the write through `QClipboard::dataChanged`
and does what REQ-CLIP-013 says by itself (`src/ops/Clipboard.cpp:106-119`).

## §F Milestones (RED -> GREEN)

Rules for every milestone: write the tests first, build, record the
failure (`progress.md` §E.2), then the code. A compile error is accepted
as the first RED for a new API; for the core behaviour (AC-001, AC-007)
add empty declarations first and record a failing assertion before the
body is written.

### M1 — `PaneWidget` (REQ-PATH-001, 002; AC-001..003)

1. §0 read: the other session is done; the lines of §E re-read.
2. RED: the three tests of `acceptance.md` in `tests/panewidget.cpp`,
   after the clipboard block (`:923`). `cmake --build build --target
   test_panewidget` -> exit 1, `no member named 'copyPaths'`.
3. GREEN: `PaneWidget` per §E and §E.1.
4. Expected: `Totals: 44 passed, 0 failed, 0 skipped`.

### M2 — `MainWindow` (REQ-PATH-003..006; AC-004..007)

1. RED: the four tests in `tests/mainwindow.cpp`, after the clipboard
   block (`:959`); `:1017` of the Edit-menu test changed to `mid(0, 3)`
   in the same edit (otherwise it fails for the right reason: the menu
   grew). Build -> exit 1, `no member named 'copyPathAndName'`.
2. GREEN: `MainWindow` per §E.
3. Expected: `Totals: 42 passed, 0 failed, 0 skipped`.

### M3 — Verification

1. `cmake --build build` — exit 0.
2. `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget` and
   `test_mainwindow` — the totals of M1 and M2.
3. `for i in 1 2 3 4 5; do QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow >/dev/null 2>&1; echo "run $i exit: $?"; done`
   — five times 0.
4. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`
   — `100% tests passed, 0 tests failed out of 17`.
5. Before M1: `shasum src/ops/Clipboard.{h,cpp} tests/clipboard.cpp
   > /tmp/path001.sha`. After: `shasum -c /tmp/path001.sha` — `OK` three
   times (this SPEC changes none of them).
6. `git diff -- src/app/MainWindow.cpp | grep -c -i keyrow` prints 0.
7. Record evidence in `progress.md` §E.2 and the §E.3 signal.
8. Manual look on macOS: the Edit menu shows the three after a
   separator; the context menu of a file list shows them (under "Copy to
   clipboard" or flat, as decided); neither the tool bar row nor the
   function keys changed; a paste into Terminal gives the path (H-2, H-3).

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Pane | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | `44 passed, 0 failed, 0 skipped` |
| Window | `… ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `42 passed, 0 failed, 0 skipped` |
| Stability | the 5x run of M3-3 | `exit: 0` five times |
| Suite | `cmake --build build && RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 17` |
| Scope | `git status --porcelain` and `git diff --stat` | the files of §J and those of SPEC-CLIP-001, no other |
| Frozen code | `shasum -c /tmp/path001.sha` | `OK` three times |
| Key row | `git diff -- src/app/MainWindow.cpp \| grep -c -i keyrow` | 0 |

## §H Hazards and their handling

- **H-1 A copy of files ends with the text.** After `Ctrl+C` and "Copy
  path and name", Paste has nothing to bring (REQ-CLIP-013). Handling:
  it is specified (REQ-PATH-005) and tested (AC-007); the owner decides
  on it with the plan. No confirmation dialog: it would ask on every use
  of the feature.
- **H-2 macOS menu roles.** Whether Qt's text heuristic moves an action
  called "Copy path" is not verified. Handling: the three get `NoRole`,
  as SPEC-CLIP-001 now gives its four; they stay where they are put
  whatever the heuristic does. The manual look of M3-8 confirms.
- **H-3 Line ends on Windows.** `\n` only. A program of the last years
  takes it; an old one shows the lines run together. Accepted; a CRLF
  option is out of scope.
- **H-4 Null clipboard.** `QGuiApplication::clipboard()` is null without
  a platform window; the helper guards as `src/ops/Clipboard.cpp:10`
  does.
- **H-5 `dataChanged` timing.** AC-007 asserts the state after the
  trigger with `QTRY_*`, not at once, so a platform that raises the
  signal later is not failed by the test.
- **H-6 The test process is its own clipboard.** Every new test clears
  the system clipboard before and after, as SPEC-CLIP-001's do; AC-007
  also starts from an empty `FileClipboard`.
- **H-7 An existing test changes.** `tests/mainwindow.cpp:1017` compares
  the Edit menu exactly; it becomes `mid(0, 3)` in M2, named there, so
  the RED of M2 fails for the new members and not for this line.
- **H-8 Line numbers shift.** They shifted by up to six lines once during
  the plan phase already; re-read before each edit.
- **H-9 Same files as SPEC-CLIP-001.** Both SPECs' changes are in the
  working tree at once; a `git diff` shows the sum. Scope checks name
  hunks, not files: the hunks of this SPEC are those of §E.
- **H-10 Another session writes in this checkout.** Observed at 20:03 on
  2026-11-29. Handling: §0. The run waits; nothing of this SPEC is built
  until the other writer is done.

## §I Residual risks (not fixed here)

- A name with a line break in it would paste as two items; such names are
  refused by the file systems in practice.
- A cut paste after a text copy is verified for one case (AC-007a); the
  rules of a paste themselves are SPEC-CLIP-001's and not re-tested here.
- `README.md` and `.moai/project/product.md` are updated in the sync
  phase.

## §J Files to modify

- `[MODIFY] src/panels/PaneWidget.h`, `src/panels/PaneWidget.cpp`
- `[MODIFY] src/app/MainWindow.h`, `src/app/MainWindow.cpp`
- `[MODIFY] tests/panewidget.cpp` (+3 tests), `tests/mainwindow.cpp`
  (+4 tests, one assertion changed)
- Not modified: `src/ops/*`, `tests/clipboard.cpp`, `src/panels/FileView.*`,
  `FileModel.*`, `FileProxyModel.*`, `CMakeLists.txt`, `resources/`,
  `README.md`.

## §K MX tag plan

Depth: minimal (three functions in one class, three actions in another).

- `@MX:NOTE` above `PaneWidget::putTextOnClipboard`: a write to the system
  clipboard ends a copy on the `FileClipboard` (REQ-CLIP-013); a cut is
  not affected; nothing here touches the file clipboard on purpose.
- `@MX:NOTE` at the three actions in `MainWindow::createActions()`: made
  without `make` because they have no icon; no shortcut on purpose, so
  that no key is taken from a text field.

## §L Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`: late-branch,
nothing is created at plan time. The working tree holds SPEC-CLIP-001
uncommitted; both SPECs would share one branch when one is made
(`git switch -c feat/SPEC-CLIP-001-clipboard` as SPEC-CLIP-001 names it).

## §M Exclusions ("What NOT to build")

- A shortcut, a tool bar button, a key-row button; quoting and shell
  escaping; CRLF and a second path form; "Copy as text".
- The paths of the folder tree, a tab, a hotlist entry, a search result.
- Any change to `FileClipboard`, `FileOps`, `OperationRunner`,
  `FileView`, `FileModel`, the tool bar row, `createKeyRow()`.
- Anti-patterns: a `QMessageBox` before the copy; writing through
  `FileClipboard` (a `copyText()` on it); a `WindowShortcut`; a fixed
  `QTest::qWait` where a `QTRY_*` fits; a test that leaves text on the
  system clipboard; refactoring the five copies of the marks-or-cursor
  rule in this SPEC; building while another session writes the same
  files.
