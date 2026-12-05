# SPEC-SETTINGS-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` (the roadmap's M kept,
re-judged here): fourteen files change or are created (§N), the rough
size is about 600 product lines (of which the dialog is ~420) and 420
test lines — the file count sits inside M's 5–15 band, the product LOC
inside M's 300–1000; with the test lines counted in, the total brushes
L's line, which is said here rather than hidden (§Q). Requirements 10
and acceptance criteria 10 against M's ceiling of 16/16. Route A
(main-direct, late-branch: nothing created at plan time). Development
mode: `tdd` (`quality.yaml` `constitution.development_mode`), RED ->
GREEN -> REFACTOR, requirement by requirement.

Line numbers are those of `main` at `b5fdc0b`, read on 2026-12-05 (the
last `src`/`tests` commit is `e900de2`, the WT-ops-window merge; the
tree is clean). **They are re-read at the start of the run** — see §0.
Every citation was read in the source this session; what rests on Qt
documentation or memory is marked "Qt fact" in `research.md` §10 and is
confirmed at M0 before any edit.

## §0 Precondition: which `main`, and the SPECs in flight

- **`SPEC-PALETTE-001`** (`depends_on`, planned at `2e3bac5`) adds
  `MainWindow::gatherCommands()` and `CommandPalette::Command` — the
  list the shortcut page consumes — and its two View-menu additions sit
  in the same `createActions()`/`createMenus()` this plan edits. **The
  run starts only after PALETTE-001 has merged** (which itself waits
  for THUMB-001), and re-reads every cited line first, PALETTE's merged
  API included (§N H-1).
- **`SPEC-THUMB-001`** (`depends_on`, run complete on
  `WT-thumb-images`, unmerged) reworks the pane code, adds
  `a.thumbnails` / `a.tiles` (Ctrl+1) and `files/thumbnailEdge`; this
  plan's edits to `PaneWidget.cpp` (three lines in `ownAction`) and to
  the View menu sit on its rewritten lines. It merges before
  PALETTE-001, so the order is already fixed; M0 reads its merged
  form.
- **`SPEC-CLIPHIST-001`** / **`SPEC-SORT-001`** / **`SPEC-PANELS-001`**
  / **`SPEC-EDIT-001`** / **`SPEC-ARCH-001`** (planned in this
  checkout): none touches this plan's files except SORT-001's View-menu
  entries (which the dialog's mirrors would list through the menus —
  their spec keeps them in their own place, so no row is added here)
  and UNDO-001's future Ctrl+Z / Ctrl+Shift+Z (two more rows the
  gather lists, no change here).
- Before M0: this SPEC's roadmap "In progress" row exists (added
  2026-12-05); `git status --porcelain` shows no `src/` or `tests/`
  entry; the §L baselines are re-measured on the run's `main`.

## §A Context

See `spec.md` §A-§B and `research.md`. One new dialog
(`SettingsDialog`) with three pages — settings, shortcuts, terminal —
one new command (the dialog's action, `Ctrl+,`), two new store keys
(the terminal choice; the shortcut overrides), one decider changed in
`Shell`, three surfaces taught to follow a changed key, one icon.
Nothing under `src/tools`, `src/viewer` or the operations changes; the
dialog reads `MainWindow`'s menus through PALETTE's `gatherCommands()`
and writes through the setters the menus already use.

## §B Decision 1 (most likely to change): the dialog is a table of rows, and a page is a filter over it

The whole dialog is one declarative table — the thing later SPECs add
one entry to:

```cpp
struct Row {                      // in SettingsDialog.h
    QString label;                // what the row shows
    QStringList words;            // label + the words people use ("font", "zoom", ...)
    enum Page { Appearance, Files, Updates, Terminal, Shortcuts } page;
    std::function<QWidget *()> make;  // the row's editor widget
};
```

- The **settings rows** (REQ-SETTINGS-003) mirror the menu commands by
  driving the same code: the theme mode row and the scheme row build
  radio/choice widgets over `Settings::themeMode()`/`Settings::scheme()`
  and apply through `Theme::apply` + the setters, exactly the theme
  group's own triggered body (`MainWindow.cpp:478-490`); the text-size
  row holds the scale in steps of the menu's own 1.1 (0.5–3.0 bounds,
  `:692`) and applies through `zoomText`'s two lines
  (`Settings::setTextScale` + `Theme::applyTextScale`); the
  hidden-files and folder-sizes rows toggle the **active pane** the way
  `a.hidden` / `a.folderSizes` do (`PaneWidget.cpp:1168-1186`), their
  checkboxes reading the pane's state when the dialog opens
  (`refreshActions`' expressions, `MainWindow.cpp:847-848`); the
  folder-tree row drives `a.folderTree`'s body
  (`PaneWidget::setShowsFolderTree`, stored); the updater row is a
  checkbox over `Settings::updatesAtStart()` — the same key the Help
  menu's checkable writes (`MainWindow.cpp:440-445`).
- The **search** (REQ-SETTINGS-002) is one static function, the
  palette's matching rule over `label + words` (AND of words,
  case-insensitive substrings — `SPEC-PALETTE-001` plan §D, the owner's
  no-fuzzy decision):

```cpp
static QVector<const Row *> matches(const QVector<Row> &rows,
                                    const QString &typed);
```

  A match whose page is not the shown one switches to it; an empty
  result shows a "nothing matches" label; an empty field restores every
  page. Filtering is pure, so the RED tests pin it without the widget.

- The **terminal row** (page Terminal) is a combo filled by
  `Shell::terminalChoices()` (§D); the **shortcut page** is §E.

Why a table, not five hand-built pages: the search must span pages
anyway (the rows carry their page), a later SPEC's row is one struct
entry (research.md §9), and the tests can pin the row list — AC-003
asserts the seven mirrors exist — without walking widgets.

Rejected: a `QStackedWidget` of hand-built pages with the search
matching into a side map (two structures to keep in step); config-file
driven rows (no second language for six rows); mirroring by
`trigger()`-ing the menu actions directly (the theme group's actions
carry no handler of their own that a dialog radio can hold a tick of —
the rows read/write the same setters, which is the same code path
REQ-SETTINGS-003 asks for).

**The registration rule**: a setting appears in the dialog if and only
if it has a row in the table. A later SPEC adds one `Row` — label,
words, page, editor — and nothing else; `@MX:ANCHOR` marks it (§O).

## §C Decision 2: the dialog is a non-modal `QDialog`, shown, never exec'd

`SettingsDialog` is a `QDialog` child of the window with a search
`QLineEdit` on top and the pages under it, objectName `settingsDialog`,
shown with `show()` (not `exec()`, not even `open()` — window-modal
modality buys nothing here and the house rule keeps the tests free;
the palette's precedent, its plan §C). One instance per window: the
action raises the existing one when it stands open
(REQ-SETTINGS-001). Esc closes it (`QDialog`'s own rejection), the
keyboard returns to the file list the way `CommandLine`'s Escape does
(`MainWindow.cpp:679-680`'s `focusRequested` shape).

Why non-modal: the run-phase tests drive shown widgets, not modal
loops, and nothing in the brief asks the window to freeze while
settings change. A change (theme, text size) is visible in the panes
behind the dialog as it is made — which is what "applied at once"
means.

**M0 probes the one piece documentation does not settle**: that a
non-modal `QDialog` shown offscreen takes `QTest::keyClick` into its
search field and its capture strip, and that Esc reaches the dialog
rather than being eaten (the pane's own actions listen for keys while
the dialog has the focus only if the focus is wrong — the dialog is a
window of its own, and the file-list forwarding checks
`focus->window() == this`, `MainWindow.cpp:1065`, so it stands down by
itself; `research.md` §7's command-line precedent is the ground).
**Fallback, chosen in advance and not a re-plan:** if Esc misroutes,
the dialog installs `QWidget::setTabOrder`-independent handling — the
capture strip already swallows its keys, and the dialog's
`keyPressEvent` closes on Esc explicitly. Nothing else in the plan
changes with the outcome.

## §D Decision 3: the search rule and the dialog's key and menu entry

- **The search rule [NEEDS CLARIFICATION: matching rule]** —
  recommended: the palette's plain rule (§B), plus per-row `words`
  ("font", "zoom", "size" for the text-size row; "trash", "hidden",
  "dotfiles" for hidden files; "dark", "light", "colors" for the
  theme; "startup", "check" for the updater; "shell", "console" for
  the terminal). No wildcards, no fuzzy (`SPEC-CLIP-001`'s owner
  decision, inherited by the palette's rule). Alternative: fuzzy
  matching; rejected as the default for the same reason the palette
  rejected it.
- **The shortcut [NEEDS CLARIFICATION: Ctrl+,]** — recommended, on both
  platforms: it is the standard settings key on macOS (the README's
  platform notes keep `Ctrl` = Command, `README.md:131`), it is free
  (grepped, `research.md` §2), and one key on both platforms is one
  thing to document. Made through `make()` so the tooltip carries it.
  Alternative: on Windows `Ctrl+Alt+S` or no key at all.
- **The menu entry [NEEDS CLARIFICATION: placement]** — recommended:
  added to the File menu after *Close tab*, before Quit
  (`MainWindow.cpp:573-574`), carrying
  `QAction::PreferencesRole` so macOS moves it into the application
  menu (**Qt fact**, `research.md` §10-5; the tests read the action and
  the File menu's children, so the native relocation costs nothing
  offscreen). Alternative: the Help menu, or no role.
- The action is named `Settings…` (the platform's word), icon
  `settings` (§G), and joins the `Actions` struct as `a.settings`.

## §E Decision 4: the shortcut page consumes the palette's gather, and capture is a strip the tests can drive

- **Listing (REQ-SETTINGS-005)**: on every open of the page, the rows
  are `MainWindow::gatherCommands()` (PALETTE's; M0 re-reads its merged
  signature) filtered to `!keys.isEmpty()`. The dedupe already collapsed
  the pane's Open into the window's; the two "Copy" commands survive
  with their different keys (PALETTE plan §B) and so appear as two
  rows, told apart by their keys — exactly the page's own rule. No
  change to `CommandPalette` is needed: `action`, `text`, `keys` are
  all the page reads; the rows show `text` and `keys` and sort in the
  gather's order (menu order). 41 rows today; THUMB-001's Tiles and
  PALETTE-001's own entry join by the same rule.
- **Identity for the store (REQ-SETTINGS-010)
  [NEEDS CLARIFICATION: storage identity]** — recommended: every keyed
  command gets a stable id at creation: `make()` grows an `id`
  parameter and does `action->setObjectName(id)`; `m_quit` gets its
  `setObjectName("quit")` beside its creation
  (`MainWindow.cpp:492-496`). 41 mechanical one-line edits, listed in
  §I's file table as one line each on existing rows. The store key is
  `shortcuts/<id>` with the portable sequence string; overrides are
  read at window construction into a `QHash<QString, QKeySequence>`
  and applied to the actions after `createActions()` — before the
  window is shown, so a restart opens with the user's keys and every
  surface (menus, row, tooltips) is built from them once. A later SPEC
  adds the id at its command's birth — the brief's "each later SPEC
  adds one row". Alternative: identity derived from text + default
  keys at gather time (no source churn, but a renamed command or two
  same-named same-keyed commands would orphan overrides silently).
- **Capture (REQ-SETTINGS-006)**: each row carries a button showing
  the key; pressing it arms a capture strip (a small `QWidget`
  overriding `keyPressEvent`, the row's editor). The strip builds a
  `QKeySequence` from the next key press with its modifiers
  (`event->modifiers() | event->key()`, the `QKeySequence(int)` form),
  shows it, and commits on a second press of Return; Esc cancels the
  capture; clicking elsewhere disarms. No `QKeySequenceEdit` — its
  finish-on-what rules are exactly the offscreen unknowns this codebase
  avoids (the palette's popup probe rationale); a custom strip is
  ~40 lines and every keystroke is a `QKeyEvent` the tests send with
  `QTest::keyClick`. Alt-as-Menu mnemonics on Windows are swallowed by
  the strip returning `true` for every key it sees while armed.
- **The change lands on the action**: on commit, the page checks
  conflict (§F), fixed keys (§G), then
  `action->setShortcuts({captured})`, then refreshes the three
  surfaces that need help (§H's `follow` extension, the tooltip rule
  in §H, `ownAction`'s follow) — the menus follow by themselves
  (**Qt fact**, `research.md` §10-1). "Replaces the whole key list"
  is the decision of REQ-SETTINGS-006 ([NEEDS CLARIFICATION: capture
  replaces the key list]; alternative: edit only the first key and
  keep the rest — rejected: "the key" the row shows is
  `shortcuts().first()`, and a page that edits something other than
  what it shows is a lie the tests would have to excuse).
- **Storage write**: the override is written as
  `Settings::setShortcutOverride(id, captured)` on commit; Reset one
  removes the key; Reset all clears the group.

## §F Decision 5: conflicts refused here, never left to Qt

Before a captured sequence is applied, the page walks the gathered
commands (the same list it rendered) and compares
`command.action->shortcuts()` — **including the newly captured one as
it would stand** — with the sequence the user pressed. Equal sequences
(both directions of a one-key compare, and each key of a multi-key
command: a new key equal to *any* existing key of another command is a
conflict, because Qt activates on any of them) refuse the change with
`%1 is already used by %2.` — the holding command's stripped text
(`a.copyToClipboard`'s "Copy" said beside the "the other pane" tooltip
in its row label is enough to tell the two Copies apart; the message
adds the key). The refusing dialog is `m_dialogs->tell(...)` — the
scripted answers the tests already use (`tests/helpers.h:106-109`), no
native message box to fight offscreen. Two commands are never allowed
to share a key by this code path; the ambiguous-activation behaviour
of Qt is never relied on (**Qt fact**, `research.md` §10-4).

The command's own current keys are exempt (re-capturing what it
already holds is a no-op commit).

## §G Decision 6: the fixed keys [NEEDS CLARIFICATION: the fixed list]

Refused as a new key for any command, each refusal with its reason:

1. **Tab, Shift+Tab** — pane switching; an event filter, not a command
   (`MainWindow.cpp:1036-1052`, `README.md:180`).
2. **The file list's own keys** — Space, Insert, Enter, Backspace, Esc,
   the four arrows, PgUp, PgDn, Home, End
   (`FileView.cpp:490-535`, `README.md:133-159`), and **any letter or
   digit without a modifier** (the quick search swallows printable
   keys, `FileView.cpp:466-468` + the forwarding rule
   `MainWindow.cpp:1069-1072`). F1–F12 and Del with no modifier stay
   allowed (Del is `a.trash`'s and can be refused by §F alone).
3. **On macOS, the system's keys** — `Ctrl+H` (hides the app),
   `Ctrl+Tab`, `Ctrl+Shift+Tab`, `Ctrl+Space`
   (`README.md:131`; `FileView.cpp:458-465` for the Spotlight note).
   The macOS variants are `#ifdef Q_OS_MACOS` in the fixed list, the
   way the defaults are (`MainWindow.cpp:367-371`).
4. **A keyless sequence** (empty capture) commits nothing and cancels.

The clipboard trio keeps its `WidgetWithChildrenShortcut` context
whatever key it carries: the context is set once at creation
(`MainWindow.cpp:265-270`) and this SPEC never touches it — changing
Paste's key to `Ctrl+B` makes `Ctrl+B` a file-list key and leaves
`Ctrl+B` in a text field the field's own, because no text field sits
inside a `FileView` (the `@MX:NOTE`'s argument, `MainWindow.cpp:253-255`).
AC-008 pins the trio's context from the field side: `Ctrl+C` still
copies text in the command line after any re-assignment.

Alternative for the owner: a shorter fixed list (Tab and the system's
keys only, letting single letters through). Rejected as the default:
a single-letter command key would fight the quick search on every
keystroke in the list.

## §H The three surfaces that follow a changed key

1. **The function-key row's label** (`MainWindow.cpp:651`): the `follow`
   lambda gains `button->setText(action->shortcuts().isEmpty()
   ? action->text()
   : action->shortcuts().first().toString() + "  " + action->text());`
   — the same expression the row was built with, now re-run on
   `QAction::changed` (which `setShortcuts` fires, **Qt fact**
   `research.md` §10-7). One line inside the existing lambda.
2. **Tool tips**: one helper in `MainWindow` —

   ```cpp
   void MainWindow::refreshKeyedSurfaces(QAction *action);  // §I's declaration
   ```

   — which, when `toolTip()` ends with `")"` and holds a `(`-parenthesized
   trailing key, replaces that trailing key with
   `shortcuts().first().toString()`. Every keyed tooltip today ends
   with the key in parentheses — the factory's `"%1 (%2)"`
   (`:227-229`) and all seven hand-written ones (`:247`, `:252`,
   `:257`, `:259`, `:261`, `:299`, `:302`) — so one rule covers all;
   the three text copies (`toolTip == text`, `:277`) and every keyless
   tooltip are untouched. Called by the page after each commit, and by
   `MainWindow` at construction after applying stored overrides.
3. **The pane tool bar's copied tooltips** (`ownAction`,
   `PaneWidget.cpp:516-533`): the lambda that already re-triggers the
   window action gains a sibling connect —
   `connect(action, &QAction::changed, own, [own, action] { own->setToolTip(action->toolTip()); });`
   — three lines, following the key-row pattern. THUMB-001 rewrites
   `PaneWidget` around it; this lands after its merge (`depends_on`).

The menus need nothing: they render from the action (**Qt fact**
`research.md` §10-1). AC-006 reads all three surfaces after a change.

## §I File-by-file plan (file:line before the edit)

| File | Site | Change |
|---|---|---|
| `src/app/SettingsDialog.h` [CREATE] | — | the `Row` table type (§B); the class: ctor over `MainWindow &`, `openAndRaise()`, `matches()` static, `void applyShortcutOverride(QAction *, const QKeySequence &)` exposed for the tests' seam, signal nothing (it closes); private: search field, page stack, row builders per page, the capture strip, the shortcut page's list |
| `src/app/SettingsDialog.cpp` [CREATE] | — | the table of §B (7 settings rows + terminal + the shortcut page as a page), the search (§B), the capture strip and the conflict/fixed-key checks of §E-§G, the Reset one/all of REQ-SETTINGS-009, the style-sheet objectNames (`settingsDialog`); no `exec()` anywhere |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:25-75` | `QAction *settings = nullptr;` |
| | members `:127-154` | `SettingsDialog *m_settingsDialog = nullptr;` and `void applyStoredShortcuts(); void refreshKeyedSurfaces(QAction *);` |
| `src/app/MainWindow.cpp` [MODIFY] | `make` `:222-235` | the `id` parameter; `action->setObjectName(id)` beside the icon; 40 call sites gain their id (mechanical, one word each) |
| | `createActions` `:217-542` | the settings action by `make()` ("Settings…", icon `settings`, `Ctrl+,` of §D, `PreferencesRole`) beside `a.about` (`:447`); `m_quit` gets `setObjectName("quit")` (`:492-496`) |
| | `createMenus` `:573-574` | `file->addAction(a.settings);` before `m_quit` |
| | ctor `:138-141` | `applyStoredShortcuts()` after `createMenus()` — the overrides of §E onto the fresh actions, then `refreshKeyedSurfaces` for each changed one |
| | `createKeyRow` `:656-661` | the `follow` lambda's one-line label refresh (§H-1) |
| | new `applyStoredShortcuts()`, `refreshKeyedSurfaces(QAction *)` | §E's storage read/apply; §H-2's tooltip rule |
| | new: the dialog wiring beside `createCommandLine()` (`:140`) | builds `m_settingsDialog` lazily, connects `a.settings`, focus return on close |
| `src/app/Settings.h` [MODIFY] | after `:61` | `static QString terminalApp(); static void setTerminalApp(const QString &id);` and `static QKeySequence shortcutOverride(const QString &id); static void setShortcutOverride(const QString &id, const QKeySequence &keys); static void clearShortcutOverrides();` |
| `src/app/Settings.cpp` [MODIFY] | beside `:114-122` | the four bodies: `terminal/app` (a bundle id on macOS, `"wt"`/`"cmd"` on Windows, empty = default); `shortcuts/<id>` portable strings, `clearShortcutOverrides()` removes the group |
| `src/ops/Shell.h` [MODIFY] | beside `:28` | `struct TerminalChoice { QString id; QString name; };` and `QList<TerminalChoice> terminalChoices();` |
| `src/ops/Shell.cpp` [MODIFY] | `terminalCommand` `:60-109` | macOS: read `Settings::terminalApp()`; empty or unknown → today's `open -a Terminal`; a known id → `open -b <id> <folder>`; the known table (§J M1's constant, names + bundle ids + default paths) feeds both this and `terminalChoices()` (Terminal always first, installed ones first, `QFileInfo` on the known paths under `/Applications` and `/System/Applications/Utilities`) |
| | | Windows unchanged in behaviour: the choice `"wt"` ↔ the `wt.exe` branch, `"cmd"` ↔ `cmd.exe`; an absent chosen `wt.exe` falls to `cmd.exe` (today's own fallback, `:65-75`) |
| `src/panels/PaneWidget.cpp` [MODIFY] | `ownAction` `:516-533` | the tooltip-follow connect (§H-3) |
| `resources/icons/settings.svg` [CREATE] | — | the Lucide `settings` icon, source named in the header comment as the others do |
| `resources/resources.qrc` [MODIFY] | the icons list | one `<file>icons/settings.svg</file>` line |
| `CMakeLists.txt` [MODIFY] | `app_core` `:21-84` | the two `SettingsDialog` lines, alphabetical beside `Settings.cpp` (`:32-33`) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:174-235` | nine new slots (§L); includes for `SettingsDialog` |
| `tests/shell.cpp` [MODIFY] | slots `:14-17` | two new slots; `initTestCase`/`init` gain `Settings::storeIn` of a `QTemporaryDir` (the isolation the program lacks today) |

Not modified: `CommandPalette.{h,cpp}` (the page reads the merged
gather as PALETTE ships it), `PaneWidget.h`, `FileView.{h,cpp}`,
`Theme.cpp` (the dialog reuses the existing `QDialog`/`QLineEdit`
rules of `kStyleSheet`, `Theme.cpp:131-202`; a look that needs more
than objectNames is a review note, not a requirement), `Dialogs`,
`Updater`, `src/ops` beyond `Shell`, `src/tools`, `src/viewer`,
`main.cpp`, `README.md` (sync phase).

## §J The pieces of the terminal choice

- The known table (macOS), a constant beside `terminalCommand`:
  Terminal (`com.apple.Terminal`, the system path — always offered,
  first), iTerm2 (`com.googlecode.iterm2`), plus the well-known
  third-party entries the run confirms before shipping — the table is
  the only place a terminal is named (`@MX:NOTE`, §O). Detection:
  `QFileInfo::isDir` on `<path>.app` under `/Applications` (and the
  system utilities folder for Terminal); `~`-relative
  `~/Applications` checked second (**Qt fact** for nothing — plain
  file checks; the *bundle-id on disk* reading via
  `QSettings(NativeFormat)` stays the documented alternative,
  `research.md` §10-6).
- `terminalChoices()` returns the installed ones, `name` for the row,
  `id` for the store; the dialog's combo shows them in that order.
- `terminalCommand` maps the stored id through the same table;
  `open -b <id> <folder>` for a found third-party entry,
  today's `open -a Terminal <folder>` for the default
  (`Shell.cpp:76-79`'s shape kept). Windows: the stored `"wt"`/`"cmd"`
  rides the existing branches; the list is `[Windows Terminal (when
  found), Command Prompt]`.
- The launching itself is never started by a test (the
  `findsATerminal` shape, `tests/shell.cpp:49-61`); that `open -b`
  really opens iTerm on a real Mac is the hand check recorded in
  `progress.md` §E.3, like the palette's popup look.

## §K The tests (RED -> GREEN) and the expected totals

Ten new slots, in the fixture-driven style the two programs already
have (`Fixture` `tests/mainwindow.cpp:94-153`, `ScriptedDialogs`
`tests/helpers.h:90-132`, `pressSequence` `:51-55`). No `exec()`
anywhere; the dialog is driven through `show()` + `QTest::keyClick`,
the capture through key events on the strip; the conflict and fixed-key
refusals are read from `ScriptedDialogs::told` (the `tell` channel,
`tests/helpers.h:106-109`). The nine mainwindow slots run against a
`main` that already carries PALETTE-001 (the gather) and THUMB-001
(Ctrl+1 among the rows) — the row counts in the assertions are read
from the gather in the test itself, never hardcoded against a hand
list.

| M | AC | Slot (mainwindow unless said) |
|---|---|---|
| M2 | AC-001 | `settingsOpenFromMenuAndKeyAndLeaveThePanesAlone` — the action's key through `pressSequence` opens the dialog (visible, search field focused, empty); the File menu holds the action; the panes' splitter sizes and the store's keys are unchanged; while open, the panes still react (a `trigger()` of swap changes the splitter order); Esc closes and the file list has the keyboard; a second open raises, and `findChildren<SettingsDialog *>()` counts one |
| M2 | AC-002 | `typingFindsARowOnAnotherPageAndSaysWhenNothingMatches` — "term" finds the terminal row and switches to its page; "font" finds the text-size row (a search word, not the label); "zzzz" shows the nothing-matches state and no rows; clearing restores every row; every row of the table answers to some word (each label matches itself) |
| M2 | AC-003 | `aDialogRowDoesWhatTheMenuCommandDoes` — the theme-mode row set to Dark: `Settings::themeMode()` is Dark (`theThemeChoiceIsRemembered`'s assertions, `:632-635`); the scheme row set to Monokai: `Settings::scheme()` is "monokai" and the palette colour moved (the `aNamedSchemePaintsAndIsRemembered` shape, `:501-519`); the text-size row stepped: `Settings::textScale()` moved like `zoomText`'s; the hidden row toggled: `a.hidden->isChecked()` flipped and the active pane's proxy answers `showsHidden` the other way; the folder-tree row: `Settings::folderTree()` flipped; the updater row: `Settings::updatesAtStart()` flipped; the seven mirrors exist (the row list asserted) |
| M1 | AC-004 | shell · `theKnownTerminalsAreOfferedAndTheChoiceIsStored` — `Shell::terminalChoices()` is non-empty and first names Terminal (macOS) / contains Command Prompt (Windows); storing an id round-trips through `Settings::terminalApp()` · `theStoredChoiceIsUsedAndAnAbsentOneFallsBack` — with a stored known id, `terminalCommand` names that terminal's program shape (`open -b <id>` on macOS; the `wt.exe` branch's shape on Windows); with a stored id that matches nothing on disk, the command is the platform default (`open -a Terminal` / `cmd.exe`); nothing stored = today's behaviour, byte for byte |
| M3 | AC-005 | `theShortcutPageListsEveryMenuCommandWithoutAHandList` — the page's rows equal the window's gathered commands filtered to keyed ones (the test walks the menus itself, the palette's own proof shape): every row's text matches an action's stripped text and its key matches `shortcuts().first().toString()`; the two Copy rows are present with different keys; `a.commandLine` (menuless) is absent — the page lists menu-reachable commands; no row shows a stray `&` |
| M3 | AC-006 | `aChangedKeyRunsTheCommandFromTheNewKeyAndShowsEverywhere` — Rename picked, `Ctrl+J` captured: `actions().rename->shortcut()` is `Ctrl+J`; `QTest::keySequence(window, rename->shortcut())` runs it (the scripted dialog is asked for a name — the `nameTab` shape, `:157-164`); `Shift+F6` no longer does (nothing asked); the File menu's Rename action still the same object (`shortcut()` read from it); the function-key row's Rename button label carries `Ctrl+J`; Rename's tooltip ends `(Ctrl+J)`; the pane tool bar's Rename button tooltip carries it too |
| M3 | AC-007 | `aKeyAnotherCommandCarriesIsRefusedAndNamed` — Filter picked, `Ctrl+U` (Swap panes') captured: refused; `told` names Swap panes; Filter still `Ctrl+F`; Swap panes still `Ctrl+U`; re-capturing Filter's own `Ctrl+F` commits as a no-op |
| M3 | AC-008 | `theFixedKeysAreRefusedAndTheClipboardTrioKeepsItsContext` — Tab captured for any command: refused; a bare letter (`g`): refused; on macOS `Ctrl+H` refused (the slot is `#ifdef`-split like the defaults); Paste changed to `Ctrl+B`: in the file list `Ctrl+B` pastes (the `ctrlCXAndVActOnTheActivePaneFromTheFileList` shape, `:1261`), and in the command line `Ctrl+C` still copies text (`cutAndPasteTheText`, `:81-92`) |
| M3 | AC-009 | `oneDefaultComesBackAndResetAllBringsEveryOneBack` — Rename to `Ctrl+J`, Paste to `Ctrl+B`; Reset on Rename: its keys are the born list (`Shift+F6, F2` on this platform) and the store's `shortcuts/rename` is gone, Paste still `Ctrl+B`; Reset all: both born, `Settings::values()` holds no `shortcuts/` key |
| M4 | AC-010 | `aChangedKeySurvivesARestartAndAnOldStoreChangesNothing` — Rename to `Ctrl+J`; a second `MainWindow` built over the same store (a second `Fixture` in the slot) opens with `rename->shortcut() == Ctrl+J`, the key-row label and tooltip already carrying it; a fresh store (the fixture's default): a third window is born with `Shift+F6, F2` and no `shortcuts/` key anywhere |

Baselines, measured 2026-12-05 offscreen (binaries of `build/bin`,
built 15:29 from `src` at `e900de2`; QtTest's `Totals` counts
`initTestCase` and `cleanupTestCase` beyond the slots):

- `test_mainwindow`: **52 passed, 0 failed, 0 skipped** (50 slots,
  `tests/mainwindow.cpp:174-235`). **After: 59 slots -> `Totals: 61
  passed, 0 failed, 0 skipped`.** The delta +9 is the claim; the
  absolute is re-measured at M0 (PALETTE-001's own +9 lands first).
- `test_shell`: **5 passed, 0 failed, 0 skipped** (3 slots). **After:
  7 passed** (+2 slots). The measured 5 is already 3 slots + QtTest's
  implicit `initTestCase`/`cleanupTestCase`, so adding the explicit
  `initTestCase` (the settings isolation of §I) changes no
  arithmetic — the Totals move only by the two new slots. Corrected at
  M0 if the framework counts differently.
- Unchanged, re-measured at M0: `test_commandline` 9;
  `test_dialogs` 10; the rest of the suite untouched by this SPEC.
- Suite: 17 programs today; 18 after THUMB-001's `thumbnails`.

RED per slot: written against the new API; M1's shell slots fail on
their assertions against today's `Shell`, M2's on the missing dialog,
M3-M4's on the missing page. GREEN per §I.

## §L Milestones

| M | Does | Ends with |
|---|---|---|
| M0 | The probes, thrown away before the first commit: on the run's `main` (PALETTE-001 and THUMB-001 merged), re-read every cited line of §I including PALETTE's merged `gatherCommands`/`Command`; the dialog probe of §C (a throwaway non-modal `QDialog` offscreen: shown, takes `keyClick` in its field, Esc closes); confirm `QKeySequence` portable round-trip and the `QKeySequence(int)` capture form; re-measure the §K baselines; confirm the third-party bundle ids of the terminal table against the vendors' published ids and the run machine's `/Applications`; the `initTestCase`-and-Totals question of §K settled by measurement | §I lines and §K totals confirmed or corrected; the terminal table written with its sources; the probe results in `progress.md` |
| M1 | `Settings`: the two new key families; `Shell`: the table, `terminalChoices()`, the chosen-terminal mapping with its fallback | 2 shell slots green |
| M2 | `SettingsDialog` skeleton: the row table, the seven mirrors, the search, the dialog action, the menu entry, the focus return | 3 mainwindow slots green (AC-001..003) |
| M3 | The shortcut page: the gather-driven rows, the capture strip, the conflict and fixed-key refusals, Reset one/all, the three surfaces of §H, the ids in `make()` | 5 mainwindow slots green (AC-005..009) |
| M4 | The overrides applied at construction (the restart half of AC-010), the full suite, the counts of §K, the scope and frozen-code checks (§M) | `progress.md` §E |

M1 leaves the window unchanged; M2 is the dialog; M3 is the editor;
M4 is the restart and the audit.

## §M Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `61 passed, 0 failed, 0 skipped` (52 + 9; re-measured at M0) |
| shell | `QT_QPA_PLATFORM=offscreen ./build/bin/test_shell 2>&1 \| grep Totals` | `7 passed, 0 failed, 0 skipped` (5 + 2) |
| Neighbours | `test_commandline`, `test_dialogs` | 9 and 10, unchanged by this SPEC |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 60` | `0 tests failed` out of the suite's program count (18 after THUMB-001) |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §N |
| Frozen code | `git diff --stat -- src/panels/FileView.cpp src/ops/FileOps.cpp src/tools src/viewer` | empty (`PaneWidget.cpp`'s three lines are the §H-3 exception) |
| No exec | `grep -n "exec()" src/app/SettingsDialog.cpp` | no hits |

## §N Hazards and their handling

- **H-1 The tree moves under the plan.** THUMB-001 and PALETTE-001
  both land before this run; UNDO-001 and the seven other planned
  SPECs (SORT, PANELS, EDIT, ARCH, DIRCMP, CLIPHIST, FLAT) are live in
  this checkout. M0 re-reads every §I citation on the run's `main`,
  PALETTE's merged gather included; the deltas (+9, +2) are the claim,
  not the absolutes. If PALETTE's merged API differs from its plan
  (its `Command` without `keys`, say), the page falls back to its own
  twenty-line menu walk — chosen in advance, no re-plan; the fallback
  is recorded in `progress.md` §E.2.
- **H-2 macOS native menu bar.** The tests read actions and menu
  children, never pixels; that the real menu bar re-renders a changed
  key and that `PreferencesRole` relocates the item are the hand check
  recorded in `progress.md` §E.3 (the palette's H-5 precedent).
- **H-3 The seven hand-written tooltips.** The trailing-parenthesis
  rule covers all of them today (`research.md` §3); if a future
  tooltip embeds a key elsewhere, the rule refreshes only the trailing
  one — the `@MX:NOTE` on the helper says so.
- **H-4 The two "Copy" rows and identity.** Their ids are distinct
  objectNames (`copy` and `copyToClipboard`); conflict messages name
  the stripped text, which is "Copy" for both — the row's tooltip
  beside it disambiguates, and AC-007 pins the refusal, not the exact
  wording.
- **H-5 The capture strip vs Alt-mnemonics on Windows.** The strip
  consumes every key while armed (§E), so a menu mnemonic cannot
  trigger mid-capture; the strip is disarmed by clicking elsewhere, and
  Esc first cancels the capture, a second Esc closes the dialog
  (REQ-SETTINGS-001's Esc close is the dialog's, not the capture's).
- **H-6 Platform-split defaults.** Defaults are the born keys of the
  running platform; the store holds overrides only. A store moved
  between platforms (an exported file — out of scope, spec §F) is not
  this SPEC's problem; Reset all is always the way home.
- **H-7 `init()` clears the store before every slot**
  (`tests/mainwindow.cpp:247-251`); the restart test builds its
  windows inside one slot against one temp store; `tests/shell.cpp`
  gains the same isolation — nothing of the developer's real settings
  is ever read or written (the task's standing rule).
- **H-8 The terminal table's vendor facts.** Bundle ids are read from
  the vendors' own published identifiers at M0 and named in the
  table's comment with their source; a terminal that cannot be
  confirmed is left out (Terminal + iTerm2 are the brief's named two).
- **H-9 `Ctrl+,` and `QKeySequence::Preferences`.** If the standard
  key does not resolve on Windows, the literal `"Ctrl+,"` stands
  (the tests read the action, not the spelling).

## §O Residual risks (not fixed here)

- The dialog mirrors hidden-files/folder-sizes of the **active** pane;
  with both panes differing, the row says nothing about the other one
  (SORT-001's convention accepted).
- The override store is per install, not per platform; a user syncing
  their store across platforms (out of scope) would carry
  `Ctrl+Shift+H` where it means something else.
- 41 rows rebuilt per opening of the shortcut page — unmeasurable;
  nothing to optimise until a profile says otherwise.

## §P Files to modify

- `[CREATE] src/app/SettingsDialog.h`
- `[CREATE] src/app/SettingsDialog.cpp`
- `[CREATE] resources/icons/settings.svg`
- `[MODIFY] src/app/MainWindow.h`
- `[MODIFY] src/app/MainWindow.cpp`
- `[MODIFY] src/app/Settings.h`
- `[MODIFY] src/app/Settings.cpp`
- `[MODIFY] src/ops/Shell.h`
- `[MODIFY] src/ops/Shell.cpp`
- `[MODIFY] src/panels/PaneWidget.cpp`
- `[MODIFY] resources/resources.qrc`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] tests/mainwindow.cpp`
- `[MODIFY] tests/shell.cpp`
- Not modified: `CommandPalette.{h,cpp}`, `FileView.{h,cpp}`,
  `PaneWidget.h`, `Theme.{h,cpp}`, `Dialogs.{h,cpp}`, everything else
  under `src/ops`, `src/tools`, `src/viewer`, `main.cpp`, `README.md`
  (sync phase).

## §Q MX tag plan

Depth: lightweight (one dialog, one decider, three small surface
fixes).

- `// @MX:ANCHOR: [SPEC-SETTINGS-001]` on the row table in
  `SettingsDialog.cpp` — `// @MX:REASON:` the one definition of "what
  the dialog holds": a setting appears here iff it has a row; a later
  SPEC registers by adding one `Row`, not by editing pages.
- `// @MX:ANCHOR: [SPEC-SETTINGS-001]` on the `make()` id parameter —
  `// @MX:REASON:` the storage identity of every keyed command; a new
  command without an id is invisible to the override store (it still
  runs and lists, but Reset and persistence cannot tell it apart) —
  the one line a later SPEC must not forget.
- `// @MX:NOTE: [SPEC-SETTINGS-001]` on the terminal table in
  `Shell.cpp` — the only place a terminal is named; the bundle ids'
  sources are in the comment; adding a terminal is one entry here.
- `// @MX:WARN: [SPEC-SETTINGS-001]` on the conflict check before
  `setShortcuts` — `// @MX:REASON:` Qt's own behaviour on duplicate
  keys is ambiguous activation, not refusal; this check is the only
  thing keeping the map conflict-free, and every new key must cross
  it.
- `// @MX:NOTE: [SPEC-SETTINGS-001]` on the capture strip — nothing in
  the dialog's path may call `exec()`; the strip swallows every key
  while armed (the Alt-mnemonic guard).

## §R Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`:
late-branch, nothing is created at plan time. The SPEC documents are
committed on `main` at the end of this phase; the run pushes its
commits straight to `main` (Route A) after PALETTE-001 (and therefore
THUMB-001) has merged (§0).

## §S Tier fit

Requirements 10 and criteria 10 sit under M's 16/16 ceilings without
grouping strain: one requirement per behaviour the brief names (open,
search, the settings rows, the terminal, list, change, conflict, fixed,
reset, remember). The file count (fourteen, §P) is inside M's 5-15; the
product size (~600 lines, of which ~420 are the dialog and ~120 the
mechanical id lines) is inside M's 300-1000. The honest strain is the
total with tests (~1020): the table's LOC guidance is scope guidance,
not enforcement, and the file band plus the requirement band both say
M plainly; **M is the classification carried**, with the strain said
here rather than hidden, as TABS-001's plan did for its own file
count. The plan-auditor may disagree upward; nothing here has to be
cut to fit M, and the ceilings leave room either way.

## §T Exclusions ("What NOT to build")

Listed in `spec.md` §F. Not here even if easy: the clipboard history's
page; THUMB's and SORT's switches; stored keys for hidden files and
folder sizes; editing the file list's raw keys or the Tab filter;
multi-key editing beyond replace-and-Reset; viewer/tool-window keys;
import/export; per-machine sync; undo for settings; a per-pane dialog;
tool-bar customization (BARS-001). Anti-patterns: a hand-kept list of
commands on the shortcut page (the menus are the list); a second
registry of ids beside `make()`; trusting Qt to arbitrate duplicate
keys; `exec()` in the dialog's path; a dialog that writes settings its
mirrored command does not recognize.
