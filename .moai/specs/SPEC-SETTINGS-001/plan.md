# SPEC-SETTINGS-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` (the roadmap's M kept,
re-judged here): fourteen files change or are created (§P), the rough
size is about 650 product lines (of which the dialog is ~440) and 470
test lines — the file count sits inside M's 5–15 band, the product LOC
inside M's 300–1000; with the test lines counted in, the total brushes
L's line, which is said here rather than hidden (§S). Requirements 10
and acceptance criteria 10 against M's ceiling of 16/16, over thirteen
tests. Route A (main-direct, late-branch: nothing created at plan
time). Development mode: `tdd` (`quality.yaml`
`constitution.development_mode`), RED -> GREEN -> REFACTOR, requirement
by requirement.

Line numbers are those of `main` at `333f556`, re-pinned on 2026-12-12
when the plan-audit findings were applied. The plan was first read at
`b5fdc0b` on 2026-12-05; TABS-001, COLS-001, THUMB-001, UNDO-001 and
seven other SPECs have merged since, and every citation below was
opened again on the re-pinned commit and corrected. **They are re-read
at the start of the run** — see §0. No citation in this plan is read on
a branch: everything it cites is on `main`. Every citation was read in
the source; what rests on Qt documentation is marked "Qt fact" in
`research.md` §10 and is confirmed at M0 before any edit.

## §0 Precondition: which `main`, and the SPECs in flight

- **`SPEC-PALETTE-001`** (`depends_on`, planned at `2e3bac5`, status
  `planned` — not implemented) adds `MainWindow::gatherCommands()` and
  `CommandPalette::Command { QAction *action; QString text; QString keys; }`
  (its plan §B) — the list the shortcut page consumes — and its own
  View-menu addition sits in the same `createActions()`/`createMenus()`
  this plan edits. **A real dependency, not only an order:** the
  shortcut page's rows *are* `Command` values taken from
  `gatherCommands()` (§E), `SettingsDialog` is built over
  `MainWindow &` and reads that function (§I), and AC-005 holds the
  page against the gather. Without PALETTE's merged API this plan has
  no list to render and no function for M0 to re-read. **The run starts
  only after PALETTE-001 has merged**, and re-reads every cited line
  first, PALETTE's merged API included (§N H-1).
- **`SPEC-THUMB-001`** (`depends_on`, status `completed`, merged into
  `main`): its `a.thumbnails` (Ctrl+Shift+1, `MainWindow.cpp:579`) and
  `a.tiles` (Ctrl+1, `:585`) are on `main`, its two test programs
  (`thumbnails`, `imageviewer`) make the suite 25, and its rewritten
  `PaneWidget` is the one this plan edits. **It stays in `depends_on`
  as a satisfied dependency:** the pane lines this plan changes
  (`PaneWidget.cpp:628-645`, `:335`, `:369`, `:839-847`) exist in this
  shape only since THUMB merged, so the fact is recorded, not waited
  for — the only open wait is PALETTE-001, which itself depends on
  THUMB-001.
- **`SPEC-UNDO-001`** is merged: `a.undo` / `a.redo` (`:403-406`) are
  two more keyed commands, made outside `make()`, with the clipboard
  trio's `WidgetWithChildrenShortcut` context (`:413`) and tooltips in
  the factory's shape (`:410-411`). They need ids like any keyed
  command (§E).
- **Merged since the first draft, each adding keyed or keyless
  commands and Settings keys that this plan now counts on `main`:**
  FLAT-001 (`a.flat`, Ctrl+B — *taken*, so no test may use it as a free
  key), SEARCH-001, PREVIEW-001 (`a.quickPreview`, Ctrl+Q, and
  `files/quickPreview`), DND-001, COMPARE-001, RENAME-001 (the
  `multiRename` settings group), ARCH-001/002 (`a.compressZip`,
  `compressTar`, `extractHere`, `extractOwnFolder`, `extractOtherPane`,
  all keyless).
- **Still planned in this checkout:** `SPEC-CLIPHIST-001`,
  `SPEC-SORT-001`, `SPEC-PANELS-001`, `SPEC-EDIT-001` — none touches
  this plan's files except SORT-001's View-menu entries (which the
  dialog's mirrors would list through the menus — their spec keeps them
  in their own place, so no row is added here).
- Before M0: this SPEC's roadmap "In progress" row exists (added
  2026-12-05); `git status --porcelain` shows no `src/` or `tests/`
  entry; the §K baselines are re-measured on the run's `main`.

## §A Context

See `spec.md` §A-§B and `research.md`. One new dialog
(`SettingsDialog`) with three pages — settings, shortcuts, terminal —
one new command (the dialog's action, `Ctrl+,`), two new store keys
(the terminal choice; the shortcut overrides), one decider changed in
`Shell`, the keyed surfaces taught to follow a changed key (§H: the
function-key row, the action tooltips, the pane tool bar's copies, and
the pane's three own keyed texts), one icon.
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
  group's own triggered body (`MainWindow.cpp:701-713`); the text-size
  row holds the scale in steps of the menu's own 1.1 (0.5–3.0 bounds,
  `:946`) and applies through `zoomText`'s two lines
  (`Settings::setTextScale` + `Theme::applyTextScale`, `:947-948`); the
  hidden-files and folder-sizes rows toggle the **active pane** the way
  `a.hidden` / `a.folderSizes` do (`PaneWidget.cpp:1681-1699`), their
  checkboxes reading the pane's state when the dialog opens
  (`refreshActions`' expressions, `MainWindow.cpp:1127-1128`); the
  folder-tree row drives `a.folderTree`'s body
  (`PaneWidget::setShowsFolderTree`, stored, `:1702-1714`); the updater
  row is a checkbox over `Settings::updatesAtStart()` — the same key
  the Help menu's checkable writes (`MainWindow.cpp:663-668`).
- **While the dialog is open**, the theme or the text size can change —
  from the dialog's own rows, from the pane's theme button, from the
  Ctrl+wheel zoom over the window. The dialog is a child of the window
  and its look comes from the application style sheet
  (`Theme::apply` sets it on `qApp`, `Theme.cpp:334`), so it is restyled
  and rescaled by the same call as the rest of the window and needs no
  handling of its own: it stays open, keeps its position in the row
  table and its typed search text, and its settings rows keep showing
  live values (each row is rebuilt from the store or the pane when the
  page is shown, and the text-size row re-reads `Settings::textScale()`
  when the page is shown again). Nothing caches a colour or a pixel
  size. M0 confirms by probe that a shown dialog keeps its scroll
  position and its search text across `Theme::apply(Dark)` and a text
  scale step; if the restyle clears the search field, the field's text
  is restored around the call — a two-line fix, chosen in advance.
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
  `Shell::terminalChoices()` (§J); the **shortcut page** is §E.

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
words, page, editor — and nothing else; `@MX:ANCHOR` marks it (§Q).
Three stored switches of other SPECs get **no row** here, each for the
same reason — they are one pane's own, per-pane keys, and a single
dialog row cannot honestly carry a `panes/0/…`, `panes/1/…` pair:
COLS-001's *Hide extensions* (`panes/<n>/hideExtensions`,
menu-reachable in the file list's context menu, `FileView.cpp:987-991`)
and its column list, and TABS-001's lock and keep ticks. THUMB-001's
Thumbnails switch is per pane and session-only, and its tile edge is a
number, not a choice. Their own menus keep them (`spec.md` §F).

## §C Decision 2: the dialog is a non-modal `QDialog`, shown, never exec'd

`SettingsDialog` is a `QDialog` child of the window with a search
`QLineEdit` on top and the pages under it, objectName `settingsDialog`,
shown with `show()` (not `exec()`, not even `open()` — window-modal
modality buys nothing here and the house rule keeps the tests free;
the palette's precedent, its plan §C). One instance per window: the
action raises the existing one when it stands open
(REQ-SETTINGS-001). Esc closes it (`QDialog`'s own rejection), the
keyboard returns to the file list the way `CommandLine`'s Escape does
(`MainWindow.cpp:933-934`'s `focusRequested` shape).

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
`focus->window() == this`, `MainWindow.cpp:1462` and `:1481`, so it
stands down by itself; `research.md` §7's command-line precedent is
the ground). **Fallback, chosen in advance and not a re-plan:** if Esc
misroutes, the dialog's `keyPressEvent` closes on Esc explicitly — the
capture strip already swallows its keys. Nothing else in the plan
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
  platform notes keep `Ctrl` = Command, `README.md:140`), it is free
  (grepped `src/` and `tests/` on today's `main`, no hit;
  `research.md` §2), and one key on both platforms is one thing to
  document. Made through `make()` so the tooltip carries it.
  Alternative: on Windows `Ctrl+Alt+S` or no key at all.
- **The menu entry [NEEDS CLARIFICATION: placement]** — recommended:
  added to the File menu after *Reopen closed tab*, before Quit
  (`MainWindow.cpp:805-807`), carrying
  `QAction::PreferencesRole` so macOS moves it into the application
  menu (**Qt fact**, `research.md` §10-5; the tests read the action and
  the File menu's children, so the native relocation costs nothing
  offscreen). Alternative: the Help menu, or no role.
- The action is named `Settings…` (the platform's word), icon
  `settings` (§I), and joins the `Actions` struct as `a.settings`.

## §E Decision 4: the shortcut page consumes the palette's gather; born keys are captured before the overrides; capture is a strip the tests can drive

- **Listing (REQ-SETTINGS-005)**: on every open of the page, the rows
  are `MainWindow::gatherCommands()` (PALETTE's; M0 re-reads its merged
  signature) filtered to `!keys.isEmpty()`. The dedupe already collapsed
  the pane's Open into the window's; the two "Copy" commands survive
  with their different keys (PALETTE plan §B) and so appear as two
  rows, told apart by their keys — exactly the page's own rule. No
  change to `CommandPalette` is needed: `action`, `text`, `keys` are
  all the page reads; the rows show `text` and `keys` and sort in the
  gather's order (menu order). **The page lists the commands a menu
  reaches.** The menuless `a.commandLine` (Ctrl+K, made at
  `MainWindow.cpp:512-516`, never added to a menu) is therefore *not a
  row* — it has no menu to be gathered from, it has no button on the
  page, and it cannot be given another key here. It is still a key of
  the window: the conflict check of §F walks it, so no command can take
  Ctrl+K. **47 rows on today's `main`** (48 keyed commands, 78 in all,
  less the menuless one); PALETTE-001's own entry makes it 48 by the
  run's start.
- **Identity for the store (REQ-SETTINGS-010)
  [NEEDS CLARIFICATION: storage identity]** — recommended: every keyed
  command gets a stable id at creation: `make()` grows an `id`
  parameter and does `action->setObjectName(id)`. The commands made
  outside `make()` get theirs beside their creation: `m_quit`
  (`MainWindow.cpp:715-719`), the two keyed text sizes (`:649-656`),
  `a.undo` and `a.redo` (`:403-406`). **The arithmetic, said once** so
  it can be checked against the code: `main` has **56 `make()` call
  sites** — 43 keyed and 13 keyless (`a.open`, `a.checksum`,
  `a.compressZip`, `compressTar`, `extractHere`, `extractOwnFolder`,
  `extractOtherPane`, `a.bigFiles`, `a.spotlightSearch`, `a.recents`,
  `a.addFavorite`, `a.saveWorkspace`, `a.about`). All 56 gain the id
  parameter: the 43 keyed sites their own id, **the 13 keyless sites an
  explicit empty id (`QString()`)** — uniform, one word per site, and
  an empty objectName, so nothing keyless ever looks stored. With the
  five keyed commands made outside `make()` (Undo, Redo, the two text
  sizes, Quit), **48 commands carry ids, which is exactly the 48 keyed
  commands of `main`**; the 30 keyless commands carry none. The store
  key is `shortcuts/<id>` with the portable sequence string. A stored
  id no command carries any more — a command a later version removed,
  or whose id was changed — is never looked up: it sits unread and
  harmless in the store until Reset all clears the group; no error, no
  warning, nothing applied to a namesake. A later SPEC adds the id at
  its command's birth — the brief's "each later SPEC adds one row".
  Alternative: identity derived from text + default keys at gather time
  (no source churn, but a renamed command or two same-named
  same-keyed commands would orphan overrides silently).
- **The order at construction (REQ-SETTINGS-009 and -010) — born keys
  first, overrides second.** In `createActions()` every command is made
  with its born keys. The constructor then runs, in this order and no
  other:
  1. `createActions()` ends by calling `captureBornShortcuts()`, which
     walks the window's keyed commands (the walk of §F) and records
     each one's `shortcuts()` into `m_bornShortcuts`, a
     `QHash<QString, QList<QKeySequence>>` keyed by the id. At this
     moment no override has been applied, so the map holds the keys the
     code gives the command on this platform — the whole list, both
     keys of Rename.
  2. `createMenus()` runs.
  3. `applyStoredShortcuts()` reads `shortcuts/<id>` for each id in
     `m_bornShortcuts` and calls `setShortcuts({stored})` on the ones
     found — before the command line and the key row are built, so
     every surface is built from the user's keys once.
  4. `refreshKeyedSurfaces(action)` runs for each changed action (§H).

  From step 3 on, `action->shortcuts()` holds the *override*. So
  **Reset one and Reset all restore from `m_bornShortcuts`, never from
  the action's current keys**: Reset one sets `shortcuts()` back to
  `m_bornShortcuts.value(id)` and removes `shortcuts/<id>`; Reset all
  does it for every id and clears the group. A capture taken after step
  3 would have made "default" mean "what was stored" — AC-010's second
  slot pins the order (change a key, build a new window over the store,
  reset).
- **A command with several keys** (Rename: `Shift+F6, F2`; Trash:
  `F8, Del`, four on macOS): the row shows `shortcuts().first()` only;
  a capture replaces the whole list with the one key; Reset returns
  every born key from the map. AC-009 reads Rename's whole list after
  Reset (`Shift+F6, F2`), not only the first.
- **Capture (REQ-SETTINGS-006)**: each row carries a button showing
  the key; pressing it arms a capture strip (a small `QWidget`
  overriding `keyPressEvent`, the row's editor). The strip builds a
  `QKeySequence` from the next key press with its modifiers
  (`event->modifiers() | event->key()`, the `QKeySequence(int)` form),
  shows it, and commits on a second press of Return; Esc cancels the
  capture; clicking elsewhere disarms. **A key the platform cannot
  produce cannot be captured** — every sequence is built from a key
  event that has just happened on that machine, so there is no field to
  type an impossible spelling into. What the store can carry in from
  another platform (a store copied from macOS to Windows, with
  `Ctrl+Backspace` in it) is not this path: `applyStoredShortcuts()`
  applies what it reads, and Reset all is the way home (`spec.md` §F
  keeps export and sync out of scope; §O). No `QKeySequenceEdit` — its
  finish-on-what rules are exactly the offscreen unknowns this codebase
  avoids (the palette's popup probe rationale); a custom strip is ~40
  lines and every keystroke is a `QKeyEvent` the tests send with
  `QTest::keyClick`. Alt-as-Menu mnemonics on Windows are swallowed by
  the strip returning `true` for every key it sees while armed.
- **The change lands on the action**: on commit, the page checks
  conflict (§F), fixed keys (§G), then
  `action->setShortcuts({captured})`, then refreshes the keyed surfaces
  that need help (§H's list) — the menus follow by themselves
  (**Qt fact**, `research.md` §10-1). "Replaces the whole key list"
  is the decision of REQ-SETTINGS-006 ([NEEDS CLARIFICATION: capture
  replaces the key list]; alternative: edit only the first key and
  keep the rest — rejected: "the key" the row shows is
  `shortcuts().first()`, and a page that edits something other than
  what it shows is a lie the tests would have to excuse). The row's key
  label is `shortcuts().first().toString()` — the same single spelling
  the function-key row shows. REQ-SETTINGS-005's "its key or keys"
  names what the command carries, not a second column: a row shows one
  key, before and after a change, whatever the born list held.
- **Storage write**: the override is written as
  `Settings::setShortcutOverride(id, captured)` on commit; Reset one
  removes the key; Reset all clears the group.

## §F Decision 5: conflicts are judged over every shortcut of the window, by scope, and refused here — never left to Qt

**What the check walks.** Before a captured sequence is applied, the
page asks `MainWindow` for every shortcut the window holds, whoever
made it — not the page's rows. The walk, one function
(`MainWindow::windowShortcuts()`), takes in:

- every `QAction` in the window's object tree
  (`findChildren<QAction *>()`): the struct's commands, the text sizes,
  the updater items, the theme group, `m_quit`, and **`a.commandLine`,
  which is in no menu**;
- the panes' own actions and tool-bar copies (`ownAction`,
  `PaneWidget.cpp:628-645`) — they carry no key today, and the walk
  skips whatever has an empty `shortcuts()`, so they cost nothing and
  are covered the day one gets a key;
- every `QShortcut` in the tree, and every widget's own `shortcut()` (a
  button's or a field's mnemonic) — none exists in the window today
  (grepped `src/`: the only ones are in the tools' windows and the
  question dialogs, which are windows of their own), and the walk takes
  them the same way.

Each entry is the key sequence, the command's text (stripped), and its
**scope**: the action's `shortcutContext()`. The walk runs when the
page is built and again on every commit, so a key changed elsewhere is
seen.

**How two commands on one key are judged — by scope, and strictly.**
The scopes in this window are `Qt::WindowShortcut` (every command but
the clipboard trio, Undo and Redo) and `Qt::WidgetWithChildrenShortcut`
(the trio's loop at `MainWindow.cpp:427-431`, Undo and Redo at
`:412-415`: the five are added to each pane's file list). The rule: **the new
key is refused when it equals any key of another command whose scope
shares a focus widget with the command being edited.** A window
command's scope contains the file list, and so does a
`WidgetWithChildren` command's — with the cursor in a file list both
would fire, which is Qt's ambiguous activation. The narrow context
takes nothing away that a window command could use: it shrinks where
Cut works, but the file list is inside every scope here. So **no pair
of commands in this window may share a key, whatever their contexts** —
window against window, window against the trio, the trio against
itself. The context is still read, and the rule is written over it, so
that a command whose scope *is* disjoint (a key on a widget that is not
a file list and not under the window's focus at the same time) would be
allowed its own use of the key without the rule being rewritten; none
exists today. The check compares the whole sequence, both directions
(ordered only — `QKeySequence::matches` is not used, so `Ctrl+Shift+X`
and `Ctrl+X` are different keys), and each key of a multi-key command:
a new key equal to *any* existing key of another command is a conflict,
because Qt activates on any of them.

The refusal reads `%1 is already used by %2.` — the holding command's
stripped text (for `a.commandLine`, "Command line"; for the two
"Copy" rows, the row's tooltip beside the message tells them apart —
§N H-4; the message adds the key). The refusing dialog is
`m_dialogs->tell(...)`, the scripted answers the tests already use
(`tests/helpers.h:106-108`). The command's own current keys are exempt
(re-capturing what it already holds is a no-op commit). Two commands
are never allowed to share a key by this code path; the
ambiguous-activation behaviour of Qt is never relied on (**Qt fact**,
`research.md` §10-4).

**Where the requirement, the criterion and this check agree:**
REQ-SETTINGS-005 says the *page* lists every command a menu reaches
with a shortcut; REQ-SETTINGS-007 says a key is refused when *any other
command of the window* carries it — menus or no menu; AC-005 pins that
the menuless command is absent from the page, and AC-007 pins that its
key is refused.

## §G Decision 6: the fixed keys [NEEDS CLARIFICATION: the fixed list]

Refused as a new key for any command, each refusal with its reason:

1. **Tab, Shift+Tab** — pane switching; an event filter, not a command
   (`MainWindow.cpp:1454-1466`, `README.md:190`).
2. **The file list's own keys** — Space, Insert, Enter, Backspace, Esc,
   the four arrows, PgUp, PgDn, Home, End
   (`FileView.cpp:1492-1545`, `README.md:142-168`), and **any letter or
   digit without a modifier** (the quick search swallows printable
   keys, `FileView.cpp:1550-1554` + the forwarding rule
   `MainWindow.cpp:1481-1488`). F1–F12 and Del with no modifier stay
   allowed (Del is `a.trash`'s and can be refused by §F alone).
3. **On macOS, the system's keys** — `Ctrl+H` (hides the app),
   `Ctrl+Tab`, `Ctrl+Shift+Tab`, `Ctrl+Space`
   (`README.md:140`; the mark key `Ctrl+Alt+Space` is `FileView.cpp:1413`
   and is refused through §F's own list only if some command holds it —
   it does not, so it joins this entry). The macOS variants are
   `#ifdef Q_OS_MACOS` in the fixed list, the way the defaults are
   (`MainWindow.cpp:565-569`).
4. **On Windows, the system's keys** — `Alt+F4` (closes the active
   window), `Alt+Tab` and `Alt+Esc` (switch windows), `F10` and bare
   `Alt` (activate the menu bar), under `#ifdef Q_OS_WIN`. Microsoft's
   own list gives the first two in these words: "Alt+F4: Close the
   active window" and "F10: Activate the menu bar in the active
   window" (`research.md` §12 has the source). Qt does not take them
   from the app: a `QAction` may hold `Alt+F4` and the window stops
   closing on it. Bare Alt cannot be captured (a modifier alone makes
   an empty sequence, item 5); it is listed so nobody adds it. The
   navigation keys `Alt+Left`, `Alt+Right`, `Alt+Up` and `Alt+Home` are
   the app's own defaults on Windows and stay allowed.
5. **A keyless sequence** (empty capture) commits nothing and cancels.

The clipboard trio keeps its `WidgetWithChildrenShortcut` context
whatever key it carries: the context is set once at creation
(`MainWindow.cpp:427-428`) and this SPEC never touches it — changing
Paste's key to `Ctrl+E` makes `Ctrl+E` a file-list key and leaves
`Ctrl+E` in a text field the field's own, because no text field sits
inside a `FileView` (the argument UNDO-001's `@MX:NOTE` carries,
`MainWindow.cpp:397-400`).
AC-008 pins the trio's context from the field side: `Ctrl+C` still
copies text in the command line after any re-assignment. (`Ctrl+B`,
the first draft's example key, is Flat view's since FLAT-001 merged;
the tests use `Ctrl+E`, free on today's `main`.)

Alternative for the owner: a shorter fixed list (Tab and the system's
keys only, letting single letters through). Rejected as the default:
a single-letter command key would fight the quick search on every
keystroke in the list.

## §H The surfaces that follow a changed key

Every text in the main window that embeds a command's key, read on
today's `main`, and how each is kept current:

| # | Surface | Where | Today | What changes |
|---|---|---|---|---|
| 1 | The function-key row's labels | `MainWindow.cpp:905`, built once | `shortcuts().first().toString() + "  " + text()` | the `follow` lambda (`:910-915`) re-reads only enabled and tooltip (`:911-912`); it gains the label line, re-run on `QAction::changed` |
| 2 | The action tooltips made by the factory | `:371-373` | `"%1 (%2)"` — text and the first key | `refreshKeyedSurfaces` (below) |
| 3 | The seven hand-written action tooltips | `:391` Copy `(F5)`, `:396` Move `(F6)`, `:419` Cut `(Ctrl+X)`, `:421` Copy-to-clipboard `(Ctrl+C)`, `:423` Paste `(Ctrl+V)`, `:461` Delete `(F8)`, `:464` Delete for good `(Shift+F8)` | each ends with the key in parentheses | same helper |
| 4 | Undo's and Redo's tooltips | `:410-411` | the factory's `"%1 (%2)"` shape, written by hand | same helper (they are keyed commands outside `make()`) |
| 5 | The pane tool bar's copied tooltips | `ownAction`, `PaneWidget.cpp:628-645`, the copy at `:634` | copied once at construction | a sibling `connect` on `QAction::changed` (below) |
| 6 | The tab row's "+" button | `PaneWidget.cpp:335` | `setToolTip(tr("New tab (Ctrl+T)"))` — **New tab's key, written into the pane's own text** | follows `a.newTab` |
| 7 | The tab close button | `PaneWidget.cpp:847` | `setToolTip(tr("Close tab (Ctrl+W)"))` — **Close tab's key** | follows `a.closeTab` |
| 8 | The filter field's placeholder | `PaneWidget.cpp:369` | `setPlaceholderText(tr("Filter (Ctrl+F)"))` — **Filter's key** | follows `a.filter` |

The menus need nothing: they render from the action (**Qt fact**,
`research.md` §10-1).

1. **The function-key row**: the `follow` lambda gains
   `button->setText(action->shortcuts().isEmpty() ? action->text() :
   action->shortcuts().first().toString() + "  " + action->text());` —
   the same expression the row was built with (`:905`), now re-run on
   `QAction::changed` (which `setShortcuts` fires, **Qt fact**
   `research.md` §10-7). One line inside the existing lambda.
2. **Action tooltips (rows 2–4)**: one helper in `MainWindow` —

   ```cpp
   void MainWindow::refreshKeyedSurfaces(QAction *action);  // §I's declaration
   ```

   — which, when `toolTip()` ends with `")"` and holds a `(`-parenthesized
   trailing key, replaces that trailing key with
   `shortcuts().first().toString()`. **Every keyed action tooltip in
   `MainWindow.cpp` ends with the key in parentheses** — the factory's
   `"%1 (%2)"` (`:371-373`), Undo's and Redo's (`:410-411`), and the
   seven hand-written ones — so one rule covers all of them. The three
   text copies (`toolTip == text`, `:439`) and every keyless tooltip
   are untouched. Called by the page after each commit, and by
   `MainWindow` for each changed action after applying stored
   overrides (§E step 4).
3. **The pane's four surfaces (rows 5–8)**: `ownAction` gains the
   connect
   `connect(action, &QAction::changed, own, [own, action] { own->setToolTip(action->toolTip()); });`
   — three lines, following the key-row pattern. The pane's **three own
   keyed texts are not copies of an action's tooltip and need their
   own follow**: in `PaneWidget`'s constructor the three widgets are
   kept as members (`m_newTabButton`, the tab close button's text, the
   filter field) and each is connected to the window action whose key
   it names — `connect(a.newTab, &QAction::changed, this, [this] {
   m_newTabButton->setToolTip(tr("New tab (%1)").arg(firstKey(a.newTab))); });`
   and the same shape for Close tab and for the filter field's
   `setPlaceholderText`. The pane does not know the window's actions
   when it is built (the window is made after the panes,
   `MainWindow.cpp:218-245`: the panes are built first and the actions
   after), so the connection is made from `MainWindow` — one small
   `PaneWidget::followKey(QAction *action, KeyedSurface which)` or three
   connects in `createActions()`, where both sides exist. The close
   button is made per tab (`closeButton()`, `:847`), so every tab's
   button is connected when it is made; the text is re-set from the
   action, never from a stored string. About fifteen lines in
   `PaneWidget.cpp` plus two declarations in `PaneWidget.h`.

AC-006 reads surfaces 1, 3 and 5 after a change; its second slot walks
all of them (§K).

## §I File-by-file plan (file:line before the edit, `main` at `333f556`)

| File | Site | Change |
|---|---|---|
| `src/app/SettingsDialog.h` [CREATE] | — | the `Row` table type (§B); the class: ctor over `MainWindow &`, `openAndRaise()`, `matches()` static, `void applyShortcutOverride(QAction *, const QKeySequence &)` exposed for the tests' seam; private: search field, page stack, row builders per page, the capture strip, the shortcut page's list |
| `src/app/SettingsDialog.cpp` [CREATE] | — | the table of §B (7 settings rows + terminal + the shortcut page as a page), the search (§B), the capture strip and the conflict/fixed-key checks of §E-§G, the Reset one/all of REQ-SETTINGS-009 read from `MainWindow::bornShortcuts()`, the style-sheet objectNames (`settingsDialog`); no `exec()` anywhere |
| `src/app/MainWindow.h` [MODIFY] | `Actions` `:27-94` | `QAction *settings = nullptr;` |
| | members `:172-185` | `SettingsDialog *m_settingsDialog = nullptr;`, `QHash<QString, QList<QKeySequence>> m_bornShortcuts;`, `void captureBornShortcuts(); void applyStoredShortcuts(); void refreshKeyedSurfaces(QAction *);` and the two readers the page uses: `windowShortcuts()` and `bornShortcuts()` |
| `src/app/MainWindow.cpp` [MODIFY] | `make` `:363-376` | the `id` parameter; `action->setObjectName(id)` beside the icon; **56 call sites** gain it — 43 keyed ids, 13 explicit empty ids (§E) |
| | `createActions` `:361-768` | `setObjectName` for `a.undo`, `a.redo` (`:403-406`), the text sizes (`:649-656`), `m_quit` (`:715-719`); the settings action by `make()` ("Settings…", icon `settings`, `Ctrl+,` of §D, `PreferencesRole`) beside `a.about` (`:670`); `captureBornShortcuts()` as the last statement; the three pane-text follows of §H-3 (`a.newTab` `:604`, `a.closeTab` `:616`, `a.filter` `:562`) |
| | `createMenus` `:805-807` | `file->addAction(a.settings);` after Reopen closed tab, before `m_quit` |
| | ctor `:245-247` | `applyStoredShortcuts()` after `createMenus()` and before `createCommandLine()` — the overrides of §E onto the captured defaults, then `refreshKeyedSurfaces` for each changed one |
| | `createKeyRow` `:910-915` | the `follow` lambda's one-line label refresh (§H-1) |
| | new `captureBornShortcuts()`, `applyStoredShortcuts()`, `refreshKeyedSurfaces(QAction *)`, `windowShortcuts()` | §E's capture and storage read/apply; §H-2's tooltip rule; §F's walk |
| | new: the dialog wiring beside `createCommandLine()` (`:926`) | builds `m_settingsDialog` lazily, connects `a.settings`, focus return on close |
| `src/app/Settings.h` [MODIFY] | after `:74` | `static QString terminalApp(); static void setTerminalApp(const QString &id);` and `static QKeySequence shortcutOverride(const QString &id); static void setShortcutOverride(const QString &id, const QKeySequence &keys); static void clearShortcutOverrides();` |
| `src/app/Settings.cpp` [MODIFY] | beside `:136-143` | the five bodies: `terminal/app` (a bundle id on macOS, `"wt"`/`"cmd"` on Windows, empty = default); `shortcuts/<id>` portable strings, `clearShortcutOverrides()` removes the group |
| `src/ops/Shell.h` [MODIFY] | beside `:28` | `struct TerminalChoice { QString id; QString name; };` and `QList<TerminalChoice> terminalChoices();` |
| `src/ops/Shell.cpp` [MODIFY] | `terminalCommand` `:60-109` | macOS: read `Settings::terminalApp()`; empty or unknown → today's `open -a Terminal` (`:76-79`); a known id → `open -b <id> <folder>`; the known table (§J's constant, names + bundle ids + default paths) feeds both this and `terminalChoices()` (Terminal always first, installed ones first, `QFileInfo` on the known paths under `/Applications` and `/System/Applications/Utilities`) |
| | | Windows unchanged in behaviour: the choice `"wt"` ↔ the `wt.exe` branch, `"cmd"` ↔ `cmd.exe`; an absent chosen `wt.exe` falls to `cmd.exe` (today's own fallback, `:65-75`) |
| `src/panels/PaneWidget.h` [MODIFY] | beside `:93` | the `KeyedSurface` enum and `void followKey(QAction *, KeyedSurface)` of §H-3 |
| `src/panels/PaneWidget.cpp` [MODIFY] | `ownAction` `:628-645` | the tooltip-follow connect (§H-3) |
| | `:335`, `:369`, `:847` | the three keyed texts become followers of their window action (§H-3, rows 6–8) |
| `resources/icons/settings.svg` [CREATE] | — | the Lucide `settings` icon, source named as the other icons' are |
| `resources/resources.qrc` [MODIFY] | the icons list (49 today) | one `<file>icons/settings.svg</file>` line |
| `CMakeLists.txt` [MODIFY] | `app_core` `:62-143` | the two `SettingsDialog` lines, alphabetical beside `Settings.cpp` (`:73`) |
| `tests/mainwindow.cpp` [MODIFY] | slots `:208-327` | eleven new slots (§K); includes for `SettingsDialog` |
| `tests/shell.cpp` [MODIFY] | slots `:13-17` | two new slots; `initTestCase`/`init` gain `Settings::storeIn` of a `QTemporaryDir` (the isolation the program lacks today) |

Not modified: `CommandPalette.{h,cpp}` (the page reads the merged
gather as PALETTE ships it), `FileView.{h,cpp}`,
`Theme.cpp` (the dialog reuses the existing `QDialog`/`QLineEdit`
rules of `kStyleSheet`, `Theme.cpp:131-202`; a look that needs more
than objectNames is a review note, not a requirement), `Dialogs`,
`Updater`, `src/ops` beyond `Shell`, `src/tools`, `src/viewer`,
`main.cpp`, `README.md` (sync phase).

`PaneWidget.h` joins the list (fifteen files, §P): the three pane
follows need a declaration the header does not have.

## §J The pieces of the terminal choice

- The known table (macOS), a constant beside `terminalCommand`:
  Terminal (`com.apple.Terminal`, the system path — always offered,
  first), iTerm2 (`com.googlecode.iterm2`), plus the well-known
  third-party entries the run confirms before shipping — the table is
  the only place a terminal is named (`@MX:NOTE`, §Q). Detection:
  `QFileInfo::isDir` on `<path>.app` under `/Applications` (and the
  system utilities folder for Terminal); `~`-relative
  `~/Applications` checked second; the *bundle-id on disk* reading via
  `QSettings(NativeFormat)` stays the documented alternative,
  `research.md` §10-6.
- `terminalChoices()` returns the installed ones, `name` for the row,
  `id` for the store; the dialog's combo shows them in that order.
- `terminalCommand` maps the stored id through the same table;
  `open -b <id> <folder>` for a found third-party entry,
  today's `open -a Terminal <folder>` for the default
  (`Shell.cpp:76-79`'s shape kept). Windows: the stored `"wt"`/`"cmd"`
  rides the existing branches; the list is `[Windows Terminal (when
  found), Command Prompt]`.
- **When the chosen terminal is uninstalled**, nothing breaks and the
  user is not left with a dead choice: `terminalCommand` does not find
  the id on disk and gives the platform default — the behaviour that
  exists before this SPEC, byte for byte (AC-004's absent-id case). The
  dialog's combo, built when its page is shown, lists only what is on
  disk now, so the gone terminal is not in it and the default is the
  one selected; the stale id stays in the store until the user picks
  another or Reset-like clear is asked for — it is never offered, and
  if the terminal is installed again it is used again. The combo does
  not delete the stored choice on its own: a terminal that is missing
  for a day (an update, another volume) should not have to be chosen
  again.
- The launching itself is never started by a test (the
  `findsATerminal` shape, `tests/shell.cpp:49-61`); that `open -b`
  really opens iTerm on a real Mac is the hand check recorded in
  `progress.md` §E.3, like the palette's popup look.

## §K The tests (RED -> GREEN) and the expected totals

Eleven new slots, in the fixture-driven style the two programs already
have (`Fixture` `tests/mainwindow.cpp:101-192`, `ScriptedDialogs`
`tests/helpers.h:90-132`, `pressSequence` `:58-62`). No `exec()`
anywhere; the dialog is driven through `show()` + `QTest::keyClick`,
the capture through key events on the strip; the conflict and fixed-key
refusals are read from `ScriptedDialogs::told` (the `tell` channel,
`tests/helpers.h:106-108`).

**The tests start from the defaults whatever the developer's running
app has stored.** `initTestCase()` points the store at a temporary
folder (`Settings::storeIn(m_settings.path())`, `tests/mainwindow.cpp:329-333`)
and `init()` empties it before every slot (`Settings::values().clear()`,
`:335-339`). The window's constructor reads `shortcuts/<id>` from that
same store — empty — so every `MainWindow` a test builds is born with
the code's keys, and a slot that changes Paste to `Ctrl+E` cannot leak
into the next slot or read a key the developer set. The three programs
that build a `MainWindow` all do this (`mainwindow`, `multirename`,
`panewidget`: each has `Settings::storeIn`); `tests/shell.cpp` does not
yet and gains it (§I). Keys in the scenarios are spelled through the
actions, never hardcoded against a default.

The mainwindow slots run against a `main` that carries PALETTE-001 —
the row counts in the assertions are read from the gather in the test
itself, never hardcoded against a hand list.

| M | AC | Slot (mainwindow unless said) |
|---|---|---|
| M2 | AC-001 | `settingsOpenFromMenuAndKeyAndLeaveThePanesAlone` — the action's key through `pressSequence` opens the dialog (visible, search field focused, empty); the File menu holds the action; the panes' splitter sizes and the store's keys are unchanged; while open, the panes still react (a `trigger()` of swap changes the splitter order); Esc closes and the file list has the keyboard; a second open raises, and `findChildren<SettingsDialog *>()` counts one |
| M2 | AC-002 | `typingFindsARowOnAnotherPageAndSaysWhenNothingMatches` — "term" finds the terminal row and switches to its page; "font" finds the text-size row (a search word, not the label); "zzzz" shows the nothing-matches state and no rows; clearing restores every row; every row of the table answers to some word |
| M2 | AC-003 | `aDialogRowDoesWhatTheMenuCommandDoes` — the theme-mode row set to Dark: `Settings::themeMode()` is Dark (`theThemeChoiceIsRemembered`'s assertions, `:706-725`); the scheme row set to Monokai: `Settings::scheme()` is "monokai" and the palette moved (the `aNamedSchemePaintsAndIsRemembered` shape, `:589`); the text-size row stepped: `Settings::textScale()` moved like `zoomText`'s; the hidden row toggled: `a.hidden->isChecked()` flipped and the active pane's proxy answers `showsHidden` the other way; the folder-tree row: `Settings::folderTree()` flipped; the updater row: `Settings::updatesAtStart()` flipped; the seven mirrors exist. Then, **with the dialog still open**, the theme is switched to Dark from the menu's own action and the text size stepped from the menu's Bigger: the dialog is still shown, its search text is where it was, and the application style sheet is the dark one, the same for the dialog as for the window |
| M1 | AC-004 | shell · `theKnownTerminalsAreOfferedAndTheChoiceIsStored` — `Shell::terminalChoices()` is non-empty and first names Terminal (macOS) / contains Command Prompt (Windows); storing an id round-trips through `Settings::terminalApp()` · `theStoredChoiceIsUsedAndAnAbsentOneFallsBack` — with a stored known id, `terminalCommand` names that terminal's program shape (`open -b <id>` on macOS; the `wt.exe` branch's shape on Windows); with a stored id that matches nothing on disk — an uninstalled terminal — the command is the platform default (`open -a Terminal` / `cmd.exe`) and `terminalChoices()` does not list it; nothing stored = today's behaviour, byte for byte |
| M3 | AC-005 | `theShortcutPageListsEveryMenuCommandWithoutAHandList` — the page's rows equal the window's gathered commands filtered to keyed ones (the test walks the menus itself, the palette's own proof shape): every row's text matches an action's stripped text and its key label is exactly that action's `shortcuts().first().toString()`; the two Copy rows are present with different keys; **`a.commandLine` (Ctrl+K, in no menu) is absent from the page** — the page lists menu-reachable commands; no row shows a stray `&` |
| M3 | AC-006 | `aChangedKeyRunsTheCommandFromTheNewKeyAndShowsEverywhere` — Rename picked, `Ctrl+J` captured: `actions().rename->shortcut()` is `Ctrl+J`; `QTest::keySequence(window, rename->shortcut())` runs it (the scripted dialog is asked for a name — the `nameTab` shape, `:194`); `Shift+F6` no longer does (nothing asked); the File menu's Rename action still the same object; the function-key row's Rename button label carries `Ctrl+J`; Rename's tooltip ends `(Ctrl+J)`; the pane tool bar's Rename button tooltip carries it too; the action's text, icon and enabled state are what they were |
| M3 | AC-006 | `noToolTipOrPlaceholderKeepsAnOldKey` — New tab, Close tab and Filter are each changed to a free key (`Ctrl+Shift+N`, `Ctrl+Shift+G`, `Ctrl+Shift+F` — grepped free on `main`); then the test walks **every** `QToolButton`, `QAction` and line edit of the window and of both panes (`findChildren` over the window) and reads each tool tip and each placeholder text: none contains the old key's spelling, and the four pane surfaces of §H (the "+" button, every tab's close button, the filter field of each pane, the tool bar's copies) carry the new one |
| M3 | AC-007 | `aKeyAnotherCommandCarriesIsRefusedAndNamed` — Filter picked, `Ctrl+U` (Swap panes') captured: refused; `told` names Swap panes; Filter still `Ctrl+F`; Swap panes still `Ctrl+U`; re-capturing Filter's own `Ctrl+F` commits as a no-op. **Then the menuless key:** `Ctrl+K` (the command line's, which has no row and is in no menu) captured for Filter: refused, `told` names the command line, Filter still `Ctrl+F`. **Then across contexts:** Paste (a file-list-only command) changed to `Ctrl+J` after Rename took `Ctrl+J`: refused, `told` names Rename |
| M3 | AC-008 | `theFixedKeysAreRefusedAndTheClipboardTrioKeepsItsContext` — Tab captured for any command: refused; a bare letter (`g`): refused; on macOS `Ctrl+H` refused; on Windows `Alt+F4` and `F10` refused (the slot is `#ifdef`-split like the defaults); then Paste changed to `Ctrl+E`: in the file list `Ctrl+E` pastes (the `ctrlCXAndVActOnTheActivePaneFromTheFileList` shape, `:1447`), and in the command line `Ctrl+C` still copies text (`cutAndPasteTheText`, `:88-96`) |
| M3 | AC-009 | `oneDefaultComesBackAndResetAllBringsEveryOneBack` — Rename to `Ctrl+J`, Paste to `Ctrl+E`; Reset on Rename: its shortcuts are the born list, both keys (`Shift+F6, F2` on this platform — read as the whole list, not the first), the store's `shortcuts/rename` is gone, Paste still `Ctrl+E`; Reset all: both born (`Paste` = `Ctrl+V`), and `Settings::values()` holds no `shortcuts/` key |
| M4 | AC-010 | `aChangedKeySurvivesARestartAndAnOldStoreChangesNothing` — Rename to `Ctrl+J`; a second `MainWindow` built over the same store (a second `Fixture` in the slot) opens with `rename->shortcut() == Ctrl+J`, the key-row label and tooltip already carrying it; a third window over a fresh store is born with `Shift+F6, F2` and no `shortcuts/` key anywhere |
| M4 | AC-010 | `aWindowBuiltOverAStoreStillKnowsTheBornKeysAndResetsToThem` — **the order of §E:** Rename to `Ctrl+J`; a second window built over that store shows `Ctrl+J` (the override was applied); on that second window Reset is asked for Rename: the keys are `Shift+F6, F2` — the born list, not the override the action held when the window was built — and the store's `shortcuts/rename` is gone. **A removed id:** `Settings::setShortcutOverride("noSuchCommand", Ctrl+J)` is written into a fresh store; a window built over it opens with every command born (Rename `Shift+F6, F2`, nothing holding `Ctrl+J` but nothing), and `Settings::values()` still holds the stray key untouched |

Baselines, measured 2026-12-12 offscreen (the `build/bin` binaries,
built 2026-12-06 07:22; `src`'s last change is `a657492` of the same
morning and the later commits touch other tests' Windows fixes — see
the note; QtTest's `Totals` counts `initTestCase` and `cleanupTestCase`
beyond the slots):

- `test_mainwindow`: **83 passed, 0 failed, 0 skipped** (81 slots,
  `tests/mainwindow.cpp:208-327`). **After: 92 slots -> `Totals: 94
  passed, 0 failed, 0 skipped`.** The delta +11 is the claim; the
  absolute is re-measured at M0 (PALETTE-001's own slots land first).
- `test_shell`: **5 passed, 0 failed, 0 skipped** (3 slots). **After:
  7 passed** (+2 slots). The measured 5 is already 3 slots + QtTest's
  implicit `initTestCase`/`cleanupTestCase`, so adding the explicit
  `initTestCase` (the settings isolation of §I) changes no
  arithmetic — the Totals move only by the two new slots. Corrected at
  M0 if the framework counts differently.
- Unchanged, re-measured at M0: `test_commandline` 9;
  `test_dialogs` 10; the rest of the suite untouched by this SPEC.
- Suite: **25 programs today** (`CMakeLists.txt:212-213`). This SPEC
  adds none.

RED per slot: written against the new API; M1's shell slots fail on
their assertions against today's `Shell`, M2's on the missing dialog,
M3-M4's on the missing page. GREEN per §I.

## §L Milestones

| M | Does | Ends with |
|---|---|---|
| M0 | The probes, thrown away before the first commit: on the run's `main` (PALETTE-001 merged), re-read every cited line of §I including PALETTE's merged `gatherCommands`/`Command`; the dialog probe of §C (a throwaway non-modal `QDialog` offscreen: shown, takes `keyClick` in its field, Esc closes); the restyle probe of §B (a shown dialog keeps its search text and scroll across `Theme::apply(Dark)` and a text scale step); confirm `QKeySequence` portable round-trip and the `QKeySequence(int)` capture form; re-measure the §K baselines; confirm the third-party bundle ids of the terminal table against the vendors' published ids and the run machine's `/Applications`; the `initTestCase`-and-Totals question of §K settled by measurement | §I lines and §K totals confirmed or corrected; the terminal table written with its sources; the probe results in `progress.md` |
| M1 | `Settings`: the two new key families; `Shell`: the table, `terminalChoices()`, the chosen-terminal mapping with its fallback | 2 shell slots green |
| M2 | `SettingsDialog` skeleton: the row table, the seven mirrors, the search, the dialog action, the menu entry, the focus return | 3 mainwindow slots green (AC-001..003) |
| M3 | The shortcut page: the gather-driven rows, the capture strip, the conflict walk of §F and the fixed-key refusals, Reset one/all, every keyed surface of §H, the ids in `make()` | 6 mainwindow slots green (AC-005..009, with AC-006's and AC-007's second halves) |
| M4 | The overrides applied at construction, born keys captured first (§E), the full suite, the counts of §K, the scope and frozen-code checks (§M) | `progress.md` §E |

M1 leaves the window unchanged; M2 is the dialog; M3 is the editor;
M4 is the restart and the audit.

## §M Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| mainwindow | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | `94 passed, 0 failed, 0 skipped` (83 + 11; re-measured at M0) |
| shell | `QT_QPA_PLATFORM=offscreen ./build/bin/test_shell 2>&1 \| grep Totals` | `7 passed, 0 failed, 0 skipped` (5 + 2) |
| Neighbours | `test_commandline`, `test_dialogs` | 9 and 10, unchanged by this SPEC |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 60` | `0 tests failed` out of 25 programs |
| Scope | `git diff --name-only -- src tests CMakeLists.txt resources` | exactly the files of §P |
| Frozen code | `git diff --stat -- src/panels/FileView.cpp src/ops/FileOps.cpp src/tools src/viewer` | empty (`PaneWidget.{h,cpp}`'s follow lines are the §H-3 exception) |
| No exec | `grep -n "exec()" src/app/SettingsDialog.cpp` | no hits |

## §N Hazards and their handling

- **H-1 The tree moves under the plan.** PALETTE-001 lands before this
  run; SORT, PANELS, EDIT, CLIPHIST and the other planned SPECs are
  live in this checkout. M0 re-reads every §I citation on the run's
  `main`, PALETTE's merged gather included; the deltas (+11, +2) are the
  claim, not the absolutes. If PALETTE's merged API differs from its
  plan (its `Command` without `keys`, say), the page falls back to its
  own menu walk — **specified, not assumed:** it lives in
  `SettingsDialog.cpp` as a private
  `QVector<CommandPalette::Command> menuWalk() const`, walks the menu
  bar recursively in order and fires `aboutToShow` on the three
  fill-on-show submenus (`m_volumes`, `m_favorites`, `m_workspaces`,
  `MainWindow.cpp:837-850`) by `QMetaObject::invokeMethod` as the tests
  do (`tests/mainwindow.cpp:672-700`), takes every action with a
  non-empty `shortcuts()`, strips the `&`, and dedupes on
  `(text, keys)` — PALETTE §B's walk without its context-menu half.
  Chosen in advance, no re-plan; the fallback is recorded in
  `progress.md` §E.2.
- **H-2 macOS native menu bar.** The tests read actions and menu
  children, never pixels; that the real menu bar re-renders a changed
  key and that `PreferencesRole` relocates the item are the hand check
  recorded in `progress.md` §E.3 (the palette's H-5 precedent).
- **H-3 The keyed texts that embed a key.** §H's table is the whole
  list on today's `main`: eight rows in `MainWindow.cpp` and the pane
  (the factory's tooltips, seven hand-written ones, Undo's and Redo's,
  the pane tool bar's copies, the "+" button, the tab close button and
  the filter placeholder). The trailing-parenthesis rule covers every
  *action tooltip*; the pane's three own texts are followers of their
  action, not of a tooltip. If a future text embeds a key elsewhere,
  it is stale after a change until it is added to §H's follow — the
  `@MX:NOTE` on the helper says so, and AC-006's second slot walks
  every tool tip and placeholder of the window and fails on any stale
  key, so the addition cannot be forgotten unseen.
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
  running platform, captured by `captureBornShortcuts()` before any
  override; the store holds overrides only. A store moved between
  platforms is not this SPEC's problem (§O); Reset all is always the
  way home.
- **H-7 `init()` clears the store before every slot**
  (`tests/mainwindow.cpp:335-339`); the restart test builds its
  windows inside one slot against one temp store; `tests/shell.cpp`
  gains the same isolation — nothing of the developer's real settings
  is ever read or written (the task's standing rule). The window's
  constructor reads overrides from that same cleared store, so the
  existing slots that press hardcoded keys (`pressSequence(…,
  "Ctrl+Shift+W")`, `reopenClosedTabHasItsKey`, `:892`) start from the
  born keys whatever the developer's app stores.
- **H-8 The terminal table's vendor facts.** Bundle ids are read from
  the vendors' own published identifiers at M0 and named in the
  table's comment with their source; a terminal that cannot be
  confirmed is left out (Terminal + iTerm2 are the brief's named two).
- **H-9 `Ctrl+,` and `QKeySequence::Preferences`.** If the standard
  key does not resolve on Windows, the literal `"Ctrl+,"` stands
  (the tests read the action, not the spelling).
- **H-10 Question dialogs' button keys.** The question dialogs give
  their buttons keys (`"Y, Ctrl+Y"` on Yes, `Dialogs.cpp:59`) — in a
  window of their own, shown for a question. The conflict walk covers
  the main window's tree; a key that equals a question's button key
  (`Ctrl+Y`, `Ctrl+N`, `Ctrl+R`, `Ctrl+S`, `Ctrl+K`, `Ctrl+A`, `Ctrl+L`
  today) is not refused, and while a question is open its button has
  the key. `Ctrl+N` and `Ctrl+L` are the app's own defaults already;
  the rest are left as they are and named here.

## §O Residual risks (not fixed here)

- The dialog mirrors hidden-files/folder-sizes of the **active** pane;
  with both panes differing, the row says nothing about the other one
  (SORT-001's convention accepted).
- The override store is per install, not per platform; a store moved
  across platforms (export and sync are out of scope, spec §F) would
  apply a key the second platform cannot produce — `applyStoredShortcuts()`
  sets what it reads. Reset all is the way home.
- **The viewer's read-only note** embeds the main window's Edit key:
  "To change the file, choose Edit (F4)" (`src/viewer/ViewerWindow.cpp:128`).
  The viewer is a window of its own and its texts are out of this
  SPEC's reach (`spec.md` §F); after Edit's key is changed the note
  keeps saying F4 until a later SPEC passes the key over. Recorded, not
  fixed.
- 47 rows rebuilt per opening of the shortcut page — unmeasurable;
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
- `[MODIFY] src/panels/PaneWidget.h`
- `[MODIFY] src/panels/PaneWidget.cpp`
- `[MODIFY] resources/resources.qrc`
- `[MODIFY] CMakeLists.txt`
- `[MODIFY] tests/mainwindow.cpp`
- `[MODIFY] tests/shell.cpp`
- Not modified: `CommandPalette.{h,cpp}`, `FileView.{h,cpp}`,
  `Theme.{h,cpp}`, `Dialogs.{h,cpp}`, everything else
  under `src/ops`, `src/tools`, `src/viewer`, `main.cpp`, `README.md`
  (sync phase).

## §Q MX tag plan

Depth: lightweight (one dialog, one decider, the small surface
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
- `// @MX:WARN: [SPEC-SETTINGS-001]` on `captureBornShortcuts()` —
  `// @MX:REASON:` the born keys must be read before
  `applyStoredShortcuts()` runs; a capture taken afterwards stores the
  override as the "default", and Reset gives the stored key back.
- `// @MX:NOTE: [SPEC-SETTINGS-001]` on the terminal table in
  `Shell.cpp` — the only place a terminal is named; the bundle ids'
  sources are in the comment; adding a terminal is one entry here.
- `// @MX:WARN: [SPEC-SETTINGS-001]` on the conflict check before
  `setShortcuts` — `// @MX:REASON:` Qt's own behaviour on duplicate
  keys is ambiguous activation, not refusal; this check is the only
  thing keeping the map conflict-free, and it walks every shortcut of
  the window, menuless ones included — every new key must cross it.
- `// @MX:NOTE: [SPEC-SETTINGS-001]` on `refreshKeyedSurfaces` — the
  trailing-parenthesis rule; a text that embeds a key elsewhere needs
  a follower of its own (§H).
- `// @MX:NOTE: [SPEC-SETTINGS-001]` on the capture strip — nothing in
  the dialog's path may call `exec()`; the strip swallows every key
  while armed (the Alt-mnemonic guard).

## §R Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`:
late-branch, nothing is created at plan time. The SPEC documents are
committed on `main` at the end of each phase; the run pushes its
commits straight to `main` (Route A) after PALETTE-001 has merged (§0).

## §S Tier fit

Requirements 10 and criteria 10 sit under M's 16/16 ceilings without
grouping strain: one requirement per behaviour the brief names (open,
search, the settings rows, the terminal, list, change, conflict, fixed,
reset, remember). The two findings that asked for a test each went
into the existing criteria as second slots (AC-006 and AC-007) or a
second slot of AC-010, so thirteen tests verify ten criteria and no
criterion was added. The file count is **fifteen** (§P: fourteen, plus
`PaneWidget.h`, which the three pane followers need) — inside M's
5-15, at its edge; the product size (~650 lines, of which ~440 are the
dialog and ~120 the mechanical id lines) is inside M's 300-1000. The
honest strain is the total with tests (~1120): the table's LOC guidance
is scope guidance, not enforcement, and the file band plus the
requirement band both say M plainly; **M is the classification
carried**, with the strain said here rather than hidden, as TABS-001's
plan did for its own file count. The plan-auditor may disagree upward;
nothing here has to be cut to fit M, and the ceilings leave room
either way.

## §T Exclusions ("What NOT to build")

Listed in `spec.md` §F. Not here even if easy: the clipboard history's
page; THUMB's, SORT's and COLS's per-pane switches; stored keys for
hidden files and folder sizes; editing the file list's raw keys or the
Tab filter; multi-key editing beyond replace-and-Reset; a row for the
menuless command line; viewer/tool-window keys; import/export;
per-machine sync; undo for settings; a per-pane dialog; tool-bar
customization (BARS-001). Anti-patterns: a hand-kept list of commands
on the shortcut page (the menus are the list); a second registry of ids
beside `make()`; trusting Qt to arbitrate duplicate keys; a conflict
check that walks only the page's rows (the menuless command would be
invisible to it); reading the "default" keys off an action after the
overrides were applied; `exec()` in the dialog's path; a dialog that
writes settings its mirrored command does not recognize.
