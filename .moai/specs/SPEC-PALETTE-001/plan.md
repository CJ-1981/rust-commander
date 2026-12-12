# SPEC-PALETTE-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` (the roadmap's S–M
estimate re-judged here): nine files change or are created (§N), the
rough size is about 300 product lines and 280 test lines — both inside
M's bands (5–15 files, 300–1000 LOC); Tier S's "fewer than 5 files,
under 300 LOC" is exceeded by the file count alone. Requirements 8 and
acceptance criteria 8 against M's ceiling of 16/16. Route A
(main-direct, late-branch: nothing created at plan time). Development
mode: `tdd` (`quality.yaml` `constitution.development_mode`), RED ->
GREEN -> REFACTOR, requirement by requirement.

Line numbers are those of `main` at `333f556`, re-pinned on 2026-12-12
after plan audit 1 (first read at `3daebc6`; SPEC-COLS-001,
SPEC-TABS-001, SPEC-OPS-001/002, then THUMB-001, UNDO-001 and seven
more SPECs merged in between). **They are re-read at the
start of the run** — see §0. Every citation was read in the source this
session; what rests on Qt documentation or memory is marked "Qt fact"
in `research.md` §8 and is confirmed at M0 before any edit.

## §0 Precondition: which `main`, and the SPECs around it

- **Nothing is waited for.** The plan's first version had
  `depends_on: [SPEC-THUMB-001]` because THUMB-001 was unmerged and
  edited the same functions. It is merged (as are UNDO-001, FLAT-001,
  ARCH-001/002, SEARCH-001, PREVIEW-001, DND-001, COMPARE-001 and
  RENAME-001), so the field is dropped; the reason for it is gone.
- **What the merged SPECs touch.** `MainWindow.{h,cpp}`: THUMB-001
  (`a.thumbnails` `Ctrl+Shift+1`, `a.tiles` `Ctrl+1`, View menu
  `:862-863`, before the tab block); UNDO-001 (`a.undo` / `a.redo`, top
  of the Edit menu `:810-811`, in `Actions`); the archive commands (five
  `Actions` members, in the File menu and the context-menu list); FLAT
  (`a.flat`), SEARCH (`a.bigFiles`, `a.spotlightSearch`, `a.recents`,
  the last two in the Go menu on macOS only), PREVIEW
  (`a.quickPreview`, View menu `:861`). All are menu entries, so the
  gathering carries them with no palette change. `CMakeLists.txt`,
  `resources/resources.qrc` and `tests/mainwindow.cpp` were changed by
  the same merges: every count of this plan is re-measured, not carried.
- **The two View-menu places do not meet.** THUMB's and PREVIEW's entries
  sit before the tab block (`:861-863`); the palette's entry goes after
  "Normal size" (`:873-875`), which is still the View menu's last block
  (a test pins that Window and Help follow View,
  `tests/mainwindow.cpp:440-448` — unaffected by an entry inside View).
- **`SPEC-UNDO-001`** (merged): no `depends_on` — its `a.undo` /
  `a.redo` are carried by the gathering at open, with their keys. A
  later branch that adds to `Actions` or to the top of the Edit menu
  touches neighbouring lines; whoever merges second re-reads.
- `SPEC-DIRCMP-001` / `SPEC-CLIPHIST-001` (in plan; FLAT-001 is merged):
  briefs put them in `src/tools` / `src/ops`; no shared file. Any menu
  entry they add joins the palette by the gathering rule.
- Before M0: the roadmap's "In progress" row for this SPEC exists
  (added 2026-12-05); `git status --porcelain` shows no `src/` or
  `tests/` entry; the §I baselines are re-measured on the run's `main`.

## §A Context

See `spec.md` §A-§B and `research.md`. One new widget
(`CommandPalette`), one new action with one shortcut and one View-menu
entry, one gather function in `MainWindow`, one style-sheet block, one
icon. Nothing under `src/panels`, `src/ops`, `src/tools`, `src/viewer`
changes; the palette only reads `PaneWidget`'s public
`fillContextMenu` (`PaneWidget.h:116`) and triggers the window's
existing `QAction`s.

## §B Decision 1 (most likely to change): what a command is, and how the list is gathered

The palette's row data is a small value:

```cpp
struct Command {          // in CommandPalette.h
    QAction *action;      // triggered on Return
    QString text;         // action->text()
    QString keys;         // the function-key row's spelling, or empty
};
```

`keys` is `action->shortcuts().isEmpty() ? QString() :
action->shortcuts().first().toString()` — the exact expression of the
key row (`MainWindow.cpp:905`) and of the tooltip factory
(`MainWindow.cpp:371-373`). Two commands that share a text are told
apart by their keys (REQ-PALETTE-004) because `keys` is on the row.

`text` is `action->text()` **with the mnemonic ampersand stripped**:
seven actions carry one (`"&Bigger text"`, `"&Smaller text"`,
`"&Normal size"`, `"Check for &updates…"`, `"Check for updates at
&startup"`, `"&Operations"`, `"&Recents"` on macOS, `MainWindow.cpp:649-663`,
`:724`, `:538`), and
`QAction::text()` returns
it raw (**Qt fact** the M0 gather print confirms). Both what a row
shows and what the filter of §D matches is the stripped text, so
typing "updates" finds the updater command and no row shows a stray
`&`.

**Gathering** is one function in `MainWindow`:

```cpp
QVector<CommandPalette::Command> gatherCommands() const;  // private
```

- Walk `menuBar()->actions()`: for each menu title, recurse into
  `menu()`. At every level take plain actions, skip separators
  (`QAction::isSeparator()`), skip submenu titles and recurse into
  their menus instead. Before walking Volumes, Favorites and
  Workspaces, fill them the way the app's own tests fill a menu without
  showing it: `QMetaObject::invokeMethod(menu, "aboutToShow")` — the
  fills clear first (`MainWindow.cpp:1262`, `:1274`, `:1311`), so this
  cannot double entries; take only their **enabled** entries, which
  leaves the "(nothing yet)" fillers out (`:1278-1281`, `:1322-1325`) while
  every static menu keeps its disabled commands (REQ-PALETTE-006).
- Then build a local `QMenu` and call
  `m_active->fillContextMenu(&menu)` (`PaneWidget.cpp:691-699`), walk it
  the same way (its separator skipped; the pane's own Open and Terminal
  taken), and never show it.
- **Dedupe on (text, shortcuts joined)**: a command seen twice is
  listed once, the menu-bar copy first. The pane's Open — the same text
  and the same (empty) keys as the window's `a.open` — collapses into
  it; the two "Copy" commands (`F5` `MainWindow.cpp:390`, `Ctrl+C`
  `:420`) have different keys and both stay. Two actions with the same
  text and the same keys but different behaviour do not exist today
  (grepped); if one ever appears, the first (menu-bar) wins, and the
  `@MX:ANCHOR` on the gather says so.
- The walk yields in menu order; that order is the palette's tie order
  (REQ-PALETTE-007).

Why gathered at open, not cached: `refreshActions()` keeps enabled
states current (`MainWindow.cpp:1087-1139`), the dynamic menus refill on
demand, and the actions of the merged SPECs (THUMB-001, UNDO-001 and the rest) join
with no palette change. A cached list would need invalidation wiring this SPEC
does not want.

Rejected: walking the `Actions` struct (the hand list the brief
refuses: sixteen actions live outside it — `MainWindow.h:172-185`, the
three text sizes, quit, the two updater items and the theme group's
ten in `m_theme` — and every new SPEC edits the struct, not the list);
a static registry each action registers into (the same hand list with
extra steps); `findChildren<QAction *>()` on the window (catches the
context-menu actions twice, the pane buttons' own copies —
`ownAction`, `PaneWidget.cpp:628-645` — and every unlisted action such
as the menu titles themselves; no order guarantee).

**The registration rule** (the roadmap's "say exactly where a new
action has to be registered"): a command is in the palette if and only
if its `QAction` is reachable from the menu bar's menus or from a
pane's context menu (`setMenuActions`, `MainWindow.cpp:736-737`, or the
pane's own two). A tool-bar-only action is not listed. Today every
toolbar action is in a menu (`MainWindow.cpp:741-767`, plus the theme
menu View holds); `SPEC-THUMB-001`'s two actions are in the View menu
(`:862-863`), so nothing is lost there either.

## §C Decision 2: the palette is a `Qt::Popup` frame child of the window

`CommandPalette` is a `QFrame` constructed with `Qt::Popup` (window
flags), parented to the `MainWindow`, holding a `QLineEdit` and a
`QListWidget`. `open(QWidget *over)` centres it over the window (about
460 px wide, upper third), clears the field, rebuilds the rows,
`show()`s it and puts the keyboard in the field (`setFocus` +
`selectAll`, the `showFilter` shape, `PaneWidget.cpp:1792-1796`).

Why a popup:

- The keyboard comes to it whole — a popup grabs keys, so no file-list
  key can leak in while it is open (REQ-PALETTE-005/008).
- `MainWindow`'s own event filter already stands down while a popup is
  active: both the Tab branch and the file-list forwarding check
  `!QApplication::activePopupWidget()` (`MainWindow.cpp:1463`, `:1483`).
  Nothing new to guard.
- The hotlist test proves popup windows work offscreen in this suite
  (`tests/mainwindow.cpp:1099-1122`:
  `QApplication::activePopupWidget()`, trigger, `popup->close()`).

M0 probes the one piece documentation does not settle: that a
non-`QMenu` popup frame takes `QTest::keyClick` into its field
offscreen and closes as expected (`research.md` §8-1). **Fallback,
chosen in advance and not a re-plan:** drop `Qt::Popup`, make it a
plain raised child frame — the filter also stands down for a field
(`typesText`, `MainWindow.cpp:69-73`, checked at `:1462`, `:1481`), so
the `QLineEdit` keeps its keys and REQ-PALETTE-008 still holds (while
closed the palette is hidden and takes nothing). Everything else in
this plan is unchanged by the choice; only `open()`'s show call and one
hazard differ.

Rejected: a `QDialog` (`exec()` is the one thing the tests cannot
run — house rule from `SPEC-COLS-001` plan §D); `QMenu` as the palette
itself (a menu is not a filter list; rows need keys and greying, not
menu semantics); a docked widget (moves the panes — REQ-PALETTE-001
forbids it).

## §D Decision 3: the matching rule [NEEDS CLARIFICATION: matching rule]

**Recommended: plain, case-insensitive, every word a substring of the
command's text** (REQ-PALETTE-003). The typed text splits on spaces;
empty pieces are dropped; a command matches when every piece
`contains(word, Qt::CaseInsensitive)` on its `text()`. No wildcards
here (the quick search's `*`/`?` serve file names, `FileView.cpp:1563-1572`;
a command name with a `*` in it does not exist); no scoring, no
fuzzy — `SPEC-CLIP-001`'s owner decision ruled fuzzy matching out, and
the roadmap's brief names that decision as the default here. The rule
is one static function so the RED tests can pin it without the widget:

```cpp
static QVector<Command> orderAndFilter(const QVector<Command> &all,
                                       const QStringList &recent,
                                       const QString &typed);
```

Filtering and the MRU tie order (§F) live in this one function; the
list rebuild calls it on every `textChanged` (`PaneWidget.cpp:446` is
the connect-shape precedent).

Alternative for the owner: fuzzy or acronym matching (Sublime-style
subsequence hits with highlighting). Rejected as the default: the
owner's recorded decision, and the predictability the brief asks for
("type part of its name").

## §E Decision 4: disabled commands are shown, not hidden [NEEDS CLARIFICATION: shown disabled]

**Recommended: grey them out** (REQ-PALETTE-006). Reasons: the list
does not jump while the user types or while a pane's state changes
under an open palette; a command's key stays visible and learnable
even when it cannot run just now (the function-key row teaches keys the
same way — it greys its buttons through `action->changed`,
`MainWindow.cpp:910-915`); and Ferry, the roadmap's reference, keeps
them visible. A `QListWidgetItem` without `Qt::ItemIsEnabled` paints
greyed and refuses picks; Return on it does nothing.

The run gate is not the row's look but the action itself: Return
re-checks `action->isEnabled()` and triggers only then (REQ-PALETTE-006;
**Qt fact** that triggering a disabled action is a no-op — the run does
not rely on it, `research.md` §8-3). So a command that became enabled
or disabled while the palette stood open is judged at the only moment
that matters.

Alternative for the owner: hide disabled commands (a shorter, all-runnable
list that jumps as the panes change). Rejected as the default for the
two reasons above.

## §F Decision 5: the recently-run order — in memory [NEEDS CLARIFICATION: memory, not stored]

**Recommended: keep it in the palette object** (REQ-PALETTE-007). The
palette lives as long as its window; `QStringList m_recent` holds the
texts of what was run from it, newest first, capped at 10
(`orderAndFilter` puts a recent text's first occurrence before its
ties; everything else keeps the menu order). Nothing is written to
`QSettings`. The reasoning is the closed-tab list's (`SPEC-TABS-001`
plan §E): a used-commands list that outlives the app is a different
feature — "recent commands" — and this brief asks for Ferry's
recently-run-first behaviour, which is a session habit, not a fact to
remember at a restart. The stored-history precedent exists if the owner
prefers it: the command line's `cmdline/history` (`Settings.cpp:76-83`,
written through on every run, `MainWindow.cpp:1002-1008`).

Alternative for the owner: store the last ten under
`palette/recent`. Rejected as the default: settings churn on every
run, and a stale "recently run" list from last week is worse than an
honest session list.

## §G Decision 6: the shortcut, the menu entry, the icon

- **Shortcut [NEEDS CLARIFICATION: Ctrl+Shift+P]** — recommended. It is
  free (grepped again on `main` at `333f556`, `research.md` §1), and it
  is the command-palette key of the editors this app's users live in
  (Ferry, VS Code, Sublime). Made through `make()` so the tooltip
  carries it (`MainWindow.cpp:371-373`). Alternative: `Ctrl+P` (also
  free, one modifier fewer). The tests read the key from the action
  (`actions().palette->shortcut()` — the shape of `tabsHaveTheirKeys`,
  `tests/mainwindow.cpp:498`), so a change of key does not touch them;
  on macOS `Ctrl` is the Command key, as the README's keyboard
  reference says (`README.md:140`).
- **Menu entry [NEEDS CLARIFICATION: View menu]** — recommended: a
  separator and "Command palette" after "Normal size"
  (`MainWindow.cpp:873-875`, after `:875`), so the shortcut is
  discoverable and the
  palette lists itself (harmless: running it from an open palette
  closes and reopens). No existing test pins the View menu's exact
  length (the Edit menu pins are `SPEC-UNDO-001`'s to maintain).
  Alternative: the Help menu (least loaded).
- **Icon**: `make()` always sets one (`MainWindow.cpp:369`); add the
  Lucide `command` icon as `resources/icons/command.svg` + one
  `resources.qrc` line (the shape of `SPEC-TABS-001`'s two added
  icons; `research.md` §4).

## §H File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/app/CommandPalette.h` [CREATE] | — | the `Command` value (§B); the class: `setCommands(QVector<Command>)`, `setRecent(QStringList)` / `recent()`, `open(QWidget *over)`, `close()`, signal `finished()`; `static QVector<Command> orderAndFilter(all, recent, typed)` (§D, §F — the tests' seam); private: field, list, row rebuild, key handling |
| `src/app/CommandPalette.cpp` [CREATE] | — | the widget: `Qt::Popup` frame, objectName `commandPalette`; `orderAndFilter` (words AND, case-insensitive; recent first, then menu order — §D, §F); rows: text left, keys right, disabled greyed without `ItemIsEnabled` (§E); Up/Down/Return/Esc in `keyPressEvent` (field first: typing, then the four); Return checks `isEnabled()` before `trigger()`, records `m_recent`, closes, emits `finished()`; empty-field + no rows + Return runs nothing and stays open |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:27-94` | `QAction *palette = nullptr;` |
| | members `:160-186` | `CommandPalette *m_palette = nullptr;` and `QVector<CommandPalette::Command> gatherCommands() const;` |
| `src/app/MainWindow.cpp` [MODIFY] | `createActions` `:361-768` | the palette action by `make()` ("Command palette", icon `command`, key of §G, tooltip by the factory) beside the text sizes (`:649-658`) |
| | `createMenus`, the View menu `:853-875` | View menu: separator + `a.palette` after `a.normalText` (`:875`) |
| | new `createPalette()` called from the ctor beside `createCommandLine()` (`:247`) | builds `m_palette`, connects its `finished` to `m_active->setFocusToFiles()` (the command line's `focusRequested` shape, `:933-934`), connects `a.palette` to open: gather (§B), `setRecent`, `open(this)` |
| | new `gatherCommands()` | the walk of §B (menu bar recursive, three fills by signal, the pane's context menu, dedupe) |
| `src/app/Theme.cpp` [MODIFY] | `kStyleSheet` `:131-202` | one block: `QFrame#commandPalette` (background `@menu@`, border `@border@`, radius 6) and its list's selected row (`@accent@`), the tokens of `:112-125` |
| `resources/icons/command.svg` [CREATE] | — | the Lucide `command` icon, source named in the header comment as the others do |
| `resources/resources.qrc` [MODIFY] | the icons list | one `<file>icons/command.svg</file>` line |
| `CMakeLists.txt` [MODIFY] | `app_core` `:62-143` | the two `CommandPalette` lines, alphabetical beside `CommandLine` (`:69-70`) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:208-324` | nine new slots (§I); includes for `CommandPalette` |

Not modified: `PaneWidget.{h,cpp}`, `FileView.{h,cpp}`,
`FileModel`, `FileProxyModel`, `Settings.{h,cpp}` (nothing is stored),
`Dialogs`, `src/ops`, `src/tools`, `src/viewer`, `main.cpp`, `README.md`
(sync phase).

## §I The tests (RED -> GREEN) and the expected totals

Nine new slots in `tests/mainwindow.cpp`, in the fixture the program
already has (`Fixture` `:101-181`, `pressSequence` `:58-62`,
`ScriptedDialogs` `tests/helpers.h:90`). Menus are never shown to be
read: the gather is driven through the palette itself, and the context
menu is read through `fillContextMenu` on a local menu as
`theContextMenuOffersCutCopyAndPaste` does (`:1398-1410`). Keys reach
the palette through `QTest::keyClick` on its field or
`pressSequence` on the window; no `exec` anywhere (house rule).

| M | AC | Slot (mainwindow) |
|---|---|---|
| M1 | AC-003 | `typingShowsTheCommandsThatCarryEveryWord` — the widget alone: a hand-picked command set; "new fo" leaves New folder; "COPY" matches both Copy rows; "copy na" leaves the two name copies; gibberish empties the list; clearing brings all back |
| M1 | AC-004 | `theRowsShowTheShortcutAsTheKeyRowDoes` — Rename's row shows `shortcuts().first().toString()` exactly; Swap panes shows Ctrl+U; a keyless command (About) shows no key; the two Copy rows differ in their keys |
| M1 | AC-005 | `upDownAndEscapeMoveAndClose` — Down, Down, Up move the choice; Esc closes, `finished` emitted, nothing triggered |
| M2 | AC-001 | `thePaletteOpensOverTheWindowWithItsKey` — the action's own key through `pressSequence` opens it; the field has the focus; the panes' splitter sizes are unchanged; the menu entry opens it too; Esc closes and the focus is back on the active pane's file list |
| M2 | AC-002 | `thePaletteListsEveryCommandWithoutAHandList` — with a bookmark and a workspace stored, the list holds commands from all six menus (Rename, Copy path, Swap panes, a scheme name like "Monokai", the updater command with its `&` stripped), a favorite's entry and a workspace's entry, and the pane's Terminal; no separators, no submenu titles, no "(nothing yet)", no stray `&` on any row; "Open" listed once; exactly two rows named "Copy"; a second opening after a bookmark is added lists the new entry without any code change |
| M2 | AC-005 | `returnRunsTheChosenCommandAndClosesThePalette` — type "swap", Return: the panes are swapped, the palette closed, the file list has the keyboard; nothing asked |
| M2 | AC-006 | `returnOnNothingAndOnADisabledRowDoesNothing` — empty right pane (the fixture of `withNothingToWorkOnCopyCutAndPasteAreDisabled`, `:1315-1349`): Cut, Copy and Paste rows shown greyed; Return on the Paste row: nothing transferred, the store untouched, the palette open; gibberish typed, Return: still open, nothing happened |
| M2 | AC-007 | `commandsRunFromThePaletteComeFirstNextTime` — run Swap panes, then Filter; reopen with an empty field: Filter first, Swap panes second, then the menu order; the store holds no palette key after a `close()` |
| M2 | AC-008 | `theClosedPaletteTakesNoKeystrokeAndFocusComesBack` — closed: a letter on the file list opens the view's quick search, not the palette; in the filter field letters edit the text; after Esc from the palette, no popup is active and the file list has the focus |

Baselines, re-measured 2026-12-12 offscreen (the `build/bin` binaries of
`main` at `333f556`, built Dec 6 07:22 just after the last merge; the
commits after them are Windows/MSVC portability fixes; QtTest's `Totals`
counts `initTestCase` and `cleanupTestCase` beyond the slots, the
correction `SPEC-OPS-001` first recorded by measurement):

- `test_mainwindow`: **83 passed, 0 failed, 0 skipped** (81 slots,
  `:208-324`). **After: 90 slots -> `Totals: 92 passed, 0 failed, 0
  skipped`.** The delta +9 is the claim; the absolute is re-measured at
  M0. (The plan's earlier readings were 51 at `fd8de03` and 58 at
  `1f887e8`.)
- Unchanged, re-measured at M0: `test_commandline` 9; `test_panewidget`
  81.
- Suite: **25** programs today (24 in `CMakeLists.txt`'s list plus
  `spotlightsearch` on Apple, `CMakeLists.txt:212-216`); **26** with
  this SPEC's none — no program is added, the count stays 25.

RED per slot: written against the new API; M1's slots fail on their
assertions against a compiling stub, M2's on the missing wiring.
GREEN per §H.

## §J Milestones

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit: on the run's `main`, re-read every cited line of §H (the tree may have moved again); the popup probe of §C (a throwaway `Qt::Popup` frame: shown offscreen, is the active popup, takes `keyClick`, closes); confirm `QKeySequence::toString()` stays PortableText here and the gather counts (a throwaway window that walks the menus and prints the count and the duplicates); re-measure the §I baselines | §H lines and §I totals confirmed or corrected; the §C popup-vs-fallback choice made and written into `progress.md` |
| M1 | `CommandPalette` with `orderAndFilter`, the rows, the keys, the run guard, `m_recent` | 3 mainwindow slots green |
| M2 | `MainWindow`: the action, the key, the View entry, `gatherCommands`, open/close wiring, the focus return, the MRU hand-off | 6 mainwindow slots green (9 total) |
| M3 | The style-sheet block, the icon, the full suite, the counts of §I, the scope and frozen-code checks (§K) | `progress.md` §E |

M1 leaves the window unchanged (the widget is built but never opened by
the app until M2 wires it); M2 is the feature; M3 is the look and the
audit.

## §K Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `92 passed, 0 failed, 0 skipped` (before + 9; re-measured at M0) |
| Neighbours | `test_commandline`, `test_panewidget` | 9/0/0 and 81/0/0 as measured today (2026-12-12), or M0's numbers, unchanged by this SPEC |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 60` | `0 tests failed` out of the suite's program count (25 today; this SPEC adds no program) |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N |
| Frozen code | `git diff --stat -- src/panels src/ops src/tools src/viewer` | empty |

## §L Hazards and their handling

- **H-1 The tree moves under the plan.** Other sessions merge into this
  checkout while the plan waits (nine SPECs landed between the audit
  and this revision). M0 re-reads every §H citation on the run's `main`;
  the deltas (+9 mainwindow) are the claim, not the absolutes.
- **H-2 The popup probe fails offscreen.** Then the fallback of §C
  (plain raised child frame) is taken — chosen in advance, no re-plan;
  `MainWindow`'s filter already stands down for a focused field
  (`:1462`, `:1481`). Recorded in `progress.md`.
- **H-3 The dynamic menus and the fill-by-signal.** The fills clear
  before adding (`:1262`, `:1274`, `:1311`), so gathering twice is safe;
  `fillWorkspaces` also deletes stale submenus (`:1315-1318`). The
  enabled-only rule keeps "(nothing yet)" out; AC-002 pins it. A
  favorite whose folder was removed still navigates (the restart's
  quiet-tab rule) — nothing new to handle.
- **H-4 The two "Copy" rows.** Dedupe is on (text, shortcuts) — §B.
  AC-002 pins both rows and the collapsed "Open". If a future action
  copies text and keys exactly, the first wins; the `@MX:ANCHOR` says
  where to look.
- **H-5 macOS keys and the native menu bar.** `Ctrl` is Command there
  (`README.md:140`); `m_quit` carries `QuitRole` (`:717`) so the
  native bar may relocate it, but the `QAction` stays a child of the
  File menu and the gather reads the menu's children (**Qt fact**,
  `research.md` §8-4; the M0 gather count confirms). The system keeps
  no `Cmd+Shift+P`; a person's single check on macOS is recorded in
  `progress.md` §E.3, as the house does for platform-only looks.
- **H-6 The palette lists itself.** The View-menu entry is gathered
  like any command; running it from an open palette closes and reopens
  it. Accepted (stated in spec §F); not special-cased.
- **H-7 `init()` resets the store before every slot**
  (`tests/mainwindow.cpp:335-339`); the MRU test runs inside one
  fixture's window, so nothing leaks; the no-storage check reads the
  store after a run and expects no `palette/` key.
- **H-8 Offscreen popup and focus.** `QTest::keyClick` goes to a widget,
  not through the window system; the tests drive the field and the
  list directly where a grab would matter, and the one
  end-to-end key path (AC-001) uses `pressSequence` on the window with
  the palette closed. The hand check of H-5 covers the real-grab look.

## §M Residual risks (not fixed here)

- The MRU is per window instance; a second `MainWindow` (tests only
  today) starts with an empty list.
- The gather walks ~85 actions per opening (the count is printed at
  M0) — unmeasurable, but a `QListWidget` rebuild per keystroke is O(n)
  with n ≤ ~85; nothing to optimise until a profile says otherwise.
- A command whose text changes at runtime (`a.undo`'s "Undo Move",
  `SPEC-UNDO-001`) is gathered fresh at each opening, so the row is
  current; a row shown while the palette stands open is not re-gathered
  mid-session.

## §N Files to modify

- `[CREATE] src/app/CommandPalette.h`
- `[CREATE] src/app/CommandPalette.cpp`
- `[CREATE] resources/icons/command.svg`
- `[MODIFY] resources/resources.qrc`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] src/app/Theme.cpp`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] tests/mainwindow.cpp`
- Not modified: `PaneWidget.{h,cpp}`, `FileView.{h,cpp}`,
  `Settings.{h,cpp}`, everything under `src/ops`, `src/tools`,
  `src/viewer`, `README.md` (sync phase).

## §O MX tag plan

Depth: lightweight (one widget, one gather function, one action).

- `// @MX:ANCHOR: [SPEC-PALETTE-001]` on `gatherCommands()` —
  `// @MX:REASON:` the one definition of "what a command is": a command
  appears in the palette iff its action sits in a menu-bar menu or in a
  pane's context menu; a tool-bar-only action is not listed, and a new
  SPEC registers a command by putting it in a menu, not here.
- `// @MX:NOTE: [SPEC-PALETTE-001]` on the palette's construction — the
  `Qt::Popup` choice and the offscreen/test constraints: nothing in the
  palette's path may call `exec()`.
- `// @MX:WARN: [SPEC-PALETTE-001]` on the Return run guard —
  `// @MX:REASON:` only `isEnabled()` at the moment of Return decides;
  the row's grey state is a look, and triggering a disabled action is
  silently nothing, so the guard is what makes REQ-PALETTE-006 hold.

## §P Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`
(`.moai/config/sections/git-strategy.yaml`): late-branch, nothing is
created at plan time. The SPEC documents are committed on `main` at the
end of this phase; the run pushes its commits straight to `main`
(Route A) on today's `main` (§0: nothing is waited for).

## §Q Tier fit

Requirements 8 and criteria 8 sit under M's 16/16 ceilings without
grouping strain: one requirement per behaviour the brief names (open,
list, filter, keys per row, keyboard, disabled, recent, closed-takes-
nothing). The file count (nine, §N) and the size (about 300 product +
280 test lines) are inside M's bands; Tier S's are not (five files,
300 LOC). The roadmap said S–M; **M is the honest classification by the
table**, taken without an owner round-trip because nothing has to be
cut to fit it. The plan-auditor may disagree downward; the ceilings
leave room either way.

## §R Exclusions ("What NOT to build")

Listed in `spec.md` §F. Not here even if easy: fuzzy matching; stored
recent-run order; a settings page; icons on rows; commands of tool
windows; arguments after a command's name; a free-text shell fallback
(the command line exists); hiding disabled commands; re-ordering the
list alphabetically. Anti-patterns: a hand-kept list of commands; a
cached command list with invalidation wiring; `exec()` in the palette's
path; triggering without the enabled check; a second registry next to
the menus.
