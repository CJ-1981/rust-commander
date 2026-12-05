# SPEC-PANELS-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` — and the roadmap's own
sizing (`roadmap.md:275`): five files change (§D), the rough size is
about 180 product lines and 450 test lines — the file count is M's
band's first entry (5-15; S is "fewer than 5"), the line count sits
under M's 300-line floor on the product side. Honest reading: S by
product lines, M by files and by what the roadmap proposed; **M
stands**, because the run's risk is not the line count but the Qt
splitter behaviour (six facts probed at M0) and the three-way
coexistence of §0. The ceilings are not strained: 7 requirements and 9
acceptance criteria against M's 16/16. Route A (main-direct,
late-branch: nothing created at plan time). Development mode: `tdd`
(`quality.yaml` `constitution.development_mode`), RED -> GREEN ->
REFACTOR, requirement by requirement.

Line numbers are those of `main` at `6717231`, read on 2026-12-05 (the
last `src`/`tests`/`CMakeLists.txt` commit is the merge `f8fafd7`, and
the working tree carries no `src`/`tests` change). **They are re-read
at the start of the run** — see §0. Every citation was read in the
source this session; what rests on Qt documentation or memory is
marked "Qt fact" in `research.md` §10 and is probed at M0 before any
edit. Re-based once already: the first draft cited `main` at `5316d24`
(`e900de2`'s tree); the audit iteration 1 found TABS-001 and COLS-001
merged under it, and every line below was re-pinned to today's `main`
(the one wrong citation found then is corrected too, `research.md` §6).

## §0 Precondition: which `main`, and the branches in flight

The run starts from a `main` that carries everything this SPEC leans
on except one merge:

- **`SPEC-TABS-001` is merged** (`efb7a99`, on `main`): its
  `Actions::reopenTab` sits right before the `swapPanes` member this
  SPEC inserts beside (`MainWindow.h:61`), its `setTabFlags` lines are
  in the constructor's restore region (`:200`, `:209`) and its two
  `setTabFlags` writes sit directly above the `saveLayout` line this
  SPEC guards (`closeEvent` `:1145-1146` before `:1147`). It also
  brought the test program to its present 58 slots (`§E`).
- **`SPEC-COLS-001` is merged** (`3ed1649`'s content, on `main`): its
  columns restore and its saving connects sit **after** the
  divider-restore block this SPEC extends (`MainWindow.cpp:218-221`
  and `:226-232`), and its two `Settings.h` pairs sit above this
  SPEC's (`Settings.h:81`, `:85`, against `saveLayout` `:99`). The
  restore order this leaves is settled in §H-2 as pairwise constraints.
- **`SPEC-THUMB-001` is the one merge still waited for** (`WT-thumb-images`,
  17 commits ahead of `main`, in its sync phase; read on the branch
  with `git show WT-thumb-images:<path>`). On this SPEC's files it adds
  **two** `Actions` members, `thumbnails` and `tiles` (not one — the
  first draft's research named only `thumbnails`; corrected from the
  branch, `research.md` §8), and — also newer than the first draft —
  **two View-menu entries**, above the tab group (below `folderTree`,
  above `newTab`), where this SPEC inserts below `swapPanes` (`:658`):
  the two inserts do not share a hunk. Its `closeEvent` image-viewer
  loop lands at the top of `closeEvent`, before the tab saves, and does
  not touch the `saveLayout` line.
- `SPEC-OPS-002` is on `main` — its Window menu
  (`MainWindow.cpp:667-668`) is part of the lines this plan cites;
  nothing is waited for there.

The branches share no code with this SPEC — the overlap is textual, in
the `Actions` struct, the constructor's restore region and
`closeEvent`, plus the test counts (TABS-001 and COLS-001 already
raised `tests/mainwindow.cpp` to 58 slots; THUMB-001 appends further
and adds two test programs). **`depends_on` still lists all three**:
TABS-001 and COLS-001 stay listed as the merge-order record — their
waits are discharged, and what they leave behind (the shared lines
above, the slot count of §E) is exactly what §0 says to re-read;
THUMB-001 is the only one whose merge gates the run. Before M0: the
roadmap's "In progress" table no longer shows THUMB-001 (marks: the
`thumbnails` and `tiles` view entries and the `imageviewer` window in
`CMakeLists.txt` on `main`), `git status --porcelain` shows no `src/`
or `tests/` entry, every line of §G is re-read, and the baselines of
§E are re-measured. This SPEC's run goes last, and its own merge is a
three-way read, not a textually entangled one: no hunk of this SPEC
overlaps a hunk of another branch by more than a shared context line,
except the `Actions` struct — checked line by line, now against the
merged TABS-001/COLS-001 code and THUMB-001's branch
(`research.md` §8).

## §A Context

See `spec.md` §A-§B and `research.md`. Two checkable commands and their
handlers in `MainWindow`, three members, one guarded write in
`closeEvent`, two accessor pairs in `Settings`, fifteen tests in
`tests/mainwindow.cpp`. Nothing under `src/panels` changes —
`PaneWidget` is not modified by this SPEC (research.md §4).

## §B Decisions (most likely to change first)

1. **Swap in a single panel** `[NEEDS CLARIFICATION: swap in single panel]` —
   **recommended: the exchange brings the pane that was hidden in.**
   Swap panes exchanges the two panes; with one hidden, the hidden one
   comes back in the other's place and the shown one hides, so Swap
   always swaps what the user sees and stays useful in a single panel
   (it becomes "show me the other folder set"). Implemented as the
   existing reorder plus a flip of which pane is hidden; the divider
   the hidden pair had is what comes back, exactly as REQ-PANELS-002
   brings it back — and the pane that comes in becomes the active one,
   with the keyboard (§C-6, §H-3's rule: the pane being worked in hides
   in the same step, so the rule that the active pane is always a shown
   pane forces this). Alternative: leave the plain reorder — with one
   pane hidden it is visually a no-op (the shown pane fills the
   splitter before and after), which is why it is not the
   recommendation. The two-pane behaviour is identical either way and
   is what `panesCanBeSwappedAndTheDividerReset`
   (`tests/mainwindow.cpp:448-470`) pins.
2. **The Second pane key** `[NEEDS CLARIFICATION: Ctrl+Shift+U]` —
   **recommended, and the key the tests read from the action** (the
   `tabsHaveTheirKeys` shape, `tests/mainwindow.cpp:424`): it is
   free (grepped, `research.md` §9), and the `Ctrl+U` family is the
   pane commands — `Ctrl+U` swaps, `Ctrl+Shift+U` brings or takes the
   second pane. Alternatives: `F12` (free; top-row like the view
   toggles, but on some Mac keyboards a hardware key) or no key at all
   (the View menu is one click). A change of key costs the tests
   nothing — they read the action.
3. **No key for One under the other**
   `[NEEDS CLARIFICATION: no key for stacked]` — **recommended**: it is
   a set-once preference, remembered between starts, not a working
   command; the View menu entry is its surface. Alternative:
   `Ctrl+Shift+B` (free, "below"), for anyone who flips layouts daily.
4. **Workspaces store no layout**
   `[NEEDS CLARIFICATION: workspaces stay tabs-only]` — **recommended**:
   a workspace is a set of tabs (`SPEC-WORK-001`'s contract, kept by
   `SPEC-TABS-001`'s ticks-only growth); the layout is a habit of the
   window, stored once, not per workspace. REQ-PANELS-007 pins the
   visible half (applying changes no layout); the storage half is this
   decision. Alternative: `Workspace` gains
   `{stacked, hiddenPane, divider}` and applying one restores them —
   rejected as the default: it changes what a saved workspace means and
   duplicates a global setting per workspace.
5. **The brief's "drag a panel header to move it" is out of this SPEC**
   `[NEEDS CLARIFICATION: header drag excluded]` — **recommended:
   leave it out, menu and shortcut only.** `SPEC-TABS-001` is building
   the pane's drag machinery — the `TabBar` drag-out of its REQ-TABS-007
   — on the pane's top edge right now, uncommitted on its branch; a
   header drag belongs beside that machinery (a drag of the pane by its
   tab row or its mark line), and planning it now against code that is
   still moving would plan fiction. It stays a gap in the gap table
   ("Window and panels") until a follow-up SPEC takes it with TABS-001's
   machinery on `main`. Alternative: include a move-by-header command in
   this SPEC on the splitter's own handles — rejected: that is what the
   divider already is, not what the brief means.
6. **The storage shape.** Two scalar keys beside the existing two
   (`src/app/Settings.cpp:291-296`):

   ```
   layout/stacked     = true | false     (absent: false — side by side)
   layout/hiddenPane  = 0 | 1 | -1       (absent: -1 — both panes shown)
   ```

   `layout/divider` keeps its name, format and quit-time write; in a
   single panel its content is never taken from the live splitter
   (§C-4). Both new keys are written when they change, at once, as the
   per-pane columns of `SPEC-COLS-001`'s branch are and as workspaces
   are — the difference from `layout/divider` is deliberate: the
   divider was always a quit-time write and stays one, so its test
   (`tabsAndDividerAreSavedOnClosing`, `tests/mainwindow.cpp:696-738`)
   keeps meaning what it means.
7. **What quit saves while a pane is hidden.** `closeEvent` keeps
   calling `Settings::saveLayout(this, ...)` once
   (`MainWindow.cpp:1147`), but the splitter state it passes is the
   remembered **two-pane** state of the current orientation — the
   member captured when the pane was hidden and kept fresh by every
   `splitterMoved` and every orientation flip that happened **while
   both panes were shown** (§C-4; a flip with a pane hidden captures
   nothing), not the live state of the hidden pair. The stored divider
   is thus always a two-pane divider, of the orientation quit in. The
   alternative — temporarily showing the hidden pane at quit to make
   `saveState()` honest — depends on layout settling inside
   `closeEvent` (**Qt fact** nobody has probed); rejected for that.

## §C The shape of the change

1. **Two actions, made without `make`** (no icon — the
   `a.operations` precedent, `MainWindow.cpp:544-547`; both carry
   `QAction::NoRole` for the same reason `a.operations` states): a
   checkable `a.secondPane` "Second pane" with `Ctrl+Shift+U` (§B-2),
   a checkable `a.stackPanes` "One under the other" with no key (§B-3).
   Both go into the View menu after `a.swapPanes` (`:658`), before the
   Theme submenu (`:659`). THUMB-001's branch adds its own two
   View-menu entries above the tab group (§0, read on
   `WT-thumb-images`), so the two inserts do not share a hunk. The
   menu **bar's** order is pinned by
   `theWindowMenuItemFollowsTheJobs`
   (`tests/mainwindow.cpp:360-404`: View, Window, Help) — an in-View
   insertion does not disturb it; no test pins the View menu's own
   length, and `theThemeOptionsAreInTheMenu` walks the theme submenu,
   not the View menu.
2. **The constructor's restore order** — the one place the Qt facts of
   `research.md` §10 reach code. After the tab loops and their flag
   lines and before the divider restore (`:210-215`):
   `m_splitter->setOrientation(Settings::stackedLayout() ? Qt::Vertical
   : Qt::Horizontal)` — *if* M0's probe says `restoreState` carries and
   applies the blob's own orientation, the set call moves **after**
   `restoreState` (the probe decides; both orders are one line apart);
   the tab loops, the names, the flags and COLS-001's columns lines are
   untouched. Then, at the focus/active lines (`:234-235`): if
   `Settings::hiddenPane()` is 0 or 1, hide that pane, seed
   `a.secondPane`'s checked state, and make **the shown pane** the
   active one with the keyboard — **both** lines of `:234-235` choose
   the shown pane: `m_left->setFocusToFiles()` and
   `setActivePane(m_left)` each become
   `Settings::hiddenPane() == 0 ? m_right : m_left`'s pane. Focusing a
   hidden view would put the keyboard nowhere; the shown pane is the
   worked-in pane from the first pixel (the start path of §H-3's rule;
   tested by AC-004's first test).
3. **The two handlers.** `setSecondPaneVisible(bool)`: on hide —
   capture `m_splitter->saveState()` into the current orientation's
   member (§C-4; at this moment both panes are still shown — the
   command hides the inactive one — so the capture is a two-pane one
   by construction), hide the inactive pane, write `hiddenPane` at
   once, untick; on show — show it, restore **the current
   orientation's member** — the divider of the layout in force when
   the pane comes back, not a blob remembered from the hide when the
   orientation may have flipped in between (§H-3's sequence, M-1's
   rule) — write `hiddenPane = -1`, tick; the active pane is never
   touched (the worked-in pane stays active, REQ-PANELS-002).
   `setStacked(bool)`: if a pane is hidden it stays hidden — visibility
   is the Second pane command's business, not the orientation's; set
   the orientation, capture the *other* orientation's state first
   **only while both panes are shown** (with one hidden, the capture
   is skipped and that orientation's member keeps its last two-pane
   value), apply this orientation's member state (or
   `setSizes({1, 1})` when the orientation has none yet this session),
   write `stacked` at once, tick. Both handlers are slots on the
   actions' `toggled`, so a scripted trigger and a real click take one
   road.
4. **The divider members.** `QByteArray m_dividerHorizontal,
   m_dividerVertical` beside `m_dividerJustReset`
   (`MainWindow.h:152`), each orientation keeping its own position,
   seeded at start-up from the restored blob under its orientation;
   refreshed **only while both panes are visible** — by every
   `splitterMoved` while both show, and by a flip's capture only when
   both show — so a member never holds a one-pane state (REQ-PANELS-005's
   invariant and the `@MX:ANCHOR` of §J both say exactly this); read by
   `closeEvent` (§B-7) and by the show-half of the Second pane handler.
   One orientation's divider survives a restart — the one quit in; the
   other starts equal (stated in `spec.md` §F, layout presets).
5. **`Settings` gains two accessor pairs** beside
   `saveLayout`/`restoreLayout` (`Settings.h:99-101`), in the house
   scalar style (`Settings.cpp:116-123`, the `updatesAtStart` pair):

   ```cpp
   // The two panes one under the other (true), or side by side (the default).
   static bool stackedLayout();
   static void setStackedLayout(bool stacked);
   // The pane (0 or 1) a single-panel layout keeps hidden; -1 shows both.
   static int hiddenPane();
   static void setHiddenPane(int pane);
   ```

6. **Swap by pane, not by index.** The handler at `:439-442` becomes
   `m_splitter->addWidget(m_right); m_splitter->addWidget(m_left);` —
   the two file panes by member, in that order, which lands them at the
   end in each other's order; with exactly two widgets it is the same
   visible result the current line gives and the existing test still
   passes unchanged, and with a third widget someday the preview pane
   can never be swept into a swap (`research.md` §7). In a single panel
   the handler then flips which pane is hidden (§B-1) **and makes the
   pane that comes in the active one, with the keyboard** — the pane
   being worked in hides in that same step, and §H-3's one rule (the
   active pane is always a shown pane) leaves nothing else to do; the
   pinned test is AC-007's second, which asserts the focus widget and
   the active pane.
7. **The Tab guard.** `switchPane` (`:844-848`) is reached for **any**
   plain Tab or Shift+Tab press in the window outside a text field
   (the filter's forwarding, `:1088-1094`) and toggles
   `m_left`/`m_right` by member with no look at visibility — with one
   pane hidden one press would move the mark, the keyboard and the
   function-key row onto the invisible pane (§H-3, path 2). The guard
   is one look at the window itself: **when one pane is hidden, Tab
   and Shift+Tab do nothing** — the active pane, the focus and the
   hidden pane stay exactly as they are. The reason this and not
   "bring the hidden pane in": the Second pane command already is the
   one step that brings the pane back, Tab's meaning is "the *other*
   pane" and with one panel shown there is no other shown pane to go
   to, and the worked-in pane keeps the keyboard, which is what §A
   promises of every layout. Pinned by AC-009.

## §D File-by-file plan (file:line before the edit, as read at `6717231`)

| File | Today | After |
|---|---|---|
| `src/app/Settings.h` (102 lines) [MODIFY] | COLS-001's pairs `:81`, `:85`; `saveLayout`/`restoreLayout` `:99-101` | `[NEW]` the two accessor pairs of §C-5 after `:101` |
| `src/app/Settings.cpp` (303 lines) [MODIFY] | scalar pairs `:96-133`; `saveLayout` `:291-296`; `restoreLayout` `:298-303` | `[NEW]` `stackedLayout`/`setStackedLayout` and `hiddenPane`/`setHiddenPane` in the scalar style (`:116-123`'s shape), directly above `saveLayout` (`:291`) |
| `src/app/MainWindow.h` (155 lines) [MODIFY] | `Actions` `:25-75` (`swapPanes` `:61`, `operations` `:75`); methods `:104-126` (`applyWorkspace` `:125`); members `:132-154` (`m_splitter` `:132`, `m_active` `:134`, `m_dividerJustReset` `:152`) | `[NEW]` `QAction *secondPane`, `QAction *stackPanes` beside `swapPanes` `:61`; `[NEW]` `setSecondPaneVisible(bool)`, `setStacked(bool)` after `removeWorkspace` (`:126`); `[NEW]` `m_dividerHorizontal`, `m_dividerVertical` (the per-orientation captures of §C-4) beside `:152` |
| `src/app/MainWindow.cpp` (1149 lines) [MODIFY] | splitter `:145-147`; tab loops and flags `:188-209`; divider restore `:210-215`; columns restore `:218-221` and saving connects `:226-232` (COLS-001, merged); focus/active `:234-235`; `swapPanes` `:439-442`; `a.operations` precedent `:544-547`; View menu `:646-659` (`swapPanes` `:658`, theme `:659`); `refreshActions` `:868-896`; `setActivePane` `:826-842`; `switchPane` `:844-848`; `transfer` `:850-866`; `closeEvent` `:1132-1149` (`saveLayout` `:1147`); divider filter `:1049-1064`; Tab forward `:1080-1096`; list-key forward `:1102-1127` | `[NEW]` the two actions after `:547`; `[NEW]` the two View-menu lines after `:658`; `[MODIFY]` the restore region `:188-235` per §C-2 (the orientation beside `:210-215` per the M0 probe; the hide and **both** lines of `:234-235` per §C-2); `[MODIFY]` `:439-442` per §C-6; `[MODIFY]` `:844-848` per §C-7; `[NEW]` the two handlers and the capture helper after `removeWorkspace` (`:1036-1045`); `[MODIFY]` `:1147` per §B-7 |
| `tests/mainwindow.cpp` (2100 lines) [MODIFY] | `Fixture` `:95-154`; `pressSequence` `:52-56`; restart pattern `:696-738` (the probe checker `:713-727`); key check `compareWaitsForItsKey` `:506-513`; swap test `:448-470` (double-click `:465`) | `[NEW]` 15 test functions (§E); includes `QSplitter` already present (`:25`) |
| `README.md` (sync phase) [MODIFY] | `:64` the two-panes sentence; `:77` the drag-and-drop rows; `:84` the end-of-operation sentence | the sentence gains single panel, one under the other, and the two remembered choices; the keyboard reference gains `Ctrl+Shift+U` |

No `[NEW]` file and no `[EXISTING]`-only rewrite. Not modified:
`PaneWidget.{h,cpp}`, `FileView.{h,cpp}`, `FileModel`, `FileProxyModel`,
`PathBar`, `Theme.cpp`, `resources/`, `CMakeLists.txt`, `main.cpp`,
`src/ops`, `src/tools`, `src/viewer`, `tests/panewidget.cpp`.

## §E The tests (RED -> GREEN) and the expected totals

All fifteen land in `tests/mainwindow.cpp`, in the fixture the
program has. Visibility is `isVisible()`; a restart is a second
`MainWindow` over the same store (the `tabsAndDividerAreSavedOnClosing`
pattern, `:696-738`); the divider is checked through a probe
`QMainWindow` + two-widget checker `QSplitter` (`:713-727`); keys are
read from `shortcuts()` (`compareWaitsForItsKey`, `:506-513`) and
pressed through `pressSequence` (`:52-56`); the actions are triggered
directly, as `theThemeChoiceIsRemembered` triggers its group's
(`:628-654`); the notices a handler tells are read from the scripted
dialogs' `told` list (`tests/helpers.h:105-108`), which is how the
same-folder notice of a hidden-pane copy is pinned
(`tests/helpers.h:106-109`, the `told` list at `:128`).

| M | REQ/AC | Test (mainwindow) |
|---|---|---|
| M1 | 003 / AC-004 | `theSinglePaneChoiceIsRememberedBetweenStarts` — `Settings::setHiddenPane(0)` + `setStackedLayout(false)`, a second `MainWindow`: the left pane hidden, the right shown, the active pane with the focus widget the right pane's file list (the start path of §H-3's rule), both `tabPaths()` as saved; quit saves both panes' tabs (`Settings::tabPaths(0/1)` after `close()`) |
| M1 | 003 / AC-004 | `anOldStoreStartsSideBySideWithBothPanes` — a store with only the keys of today (the plain `Fixture`): both panes visible, `orientation() == Qt::Horizontal`, both active-pane rules as `showsTwoPanesWithTheSavedFolders` asserts |
| M1 | 004, 005 / AC-006 | `theStackedChoiceAndItsDividerAreRememberedBetweenStarts` — `setStackedLayout(true)` + a divider written through a first window, a second `MainWindow`: `orientation() == Qt::Vertical`, the heights ratio kept, both panes visible |
| M2 | 001 / AC-001 | `theSecondPaneHidesAndTheActivePaneStays` — the right pane made active (`f.click`), `a.secondPane` triggered: `leftPane()->isVisible()` false, the right shown filling the splitter, still active, its folder and tabs unchanged, `Settings::hiddenPane() == 0` already while the window is open |
| M2 | 001 / AC-001 | `theSecondPaneHasItsKey` — `actions().secondPane->shortcuts().first()` is `Ctrl+Shift+U` and a press through `pressSequence` toggles it; `stackPanes` carries no key |
| M2 | 002 / AC-002 | `bringingTheSecondPaneBackRestoresTheDividerItHad` — sizes `{200, 900}` set, hide, show again: both visible, the ratio of `{200, 900}` back within the checker's tolerance, the right pane still active, `Settings::hiddenPane() == -1` |
| M2 | 004, 005 / AC-005 | `stackedPutsOneUnderTheOtherAndBackKeepsThePanes` — trigger `a.stackPanes`: `orientation() == Qt::Vertical`, both panes visible, both folders unchanged, the active pane unchanged, marks kept; trigger again: horizontal with the side-by-side divider of before the flip (the per-orientation capture) |
| M2 | 005 / AC-005 | `theDividerDoubleClickGivesEqualSizesStacked` — stacked, `QTest::mouseDClick(splitter->handle(1), ...)`: equal heights within 1 px, the shape of `:465-469` |
| M2 | 004, 005 / AC-005 | `hideFlipShowFlipBackKeepsBothDividers` — the combined sequence (§H-3, M-1's rule): sizes `{200, 900}`, hide the right pane, trigger `a.stackPanes` (the right pane stays hidden, vertical in force), trigger `a.secondPane` (both visible, the vertical divider restored from the vertical member), `setSizes({300, 800})` (captured while both show), flip back (horizontal, the `{200, 900}` ratio within 2 px), flip stacked again (vertical, the `{300, 800}` ratio) — each orientation's member comes back its own |
| M2 | 006 / AC-009 | `tabWithOnePanelShownStaysWhereItIs` — hide the right pane with the left active, then Tab and Shift+Tab through the window (`pressSequence` on the window, `:1088-1094`'s road): the left pane still the active one, the focus widget still the left pane's file list, the right pane still hidden, `Settings::hiddenPane()` still `0` |
| M3 | 001, 006 / AC-003 | `theHiddenPaneKeepsItsTabsAndStillReceivesTheCopies` — hide the right pane; `F5` on a selection of the left: the file lands in the hidden right pane's folder (settled after bring-back), the hidden pane's `tabPaths()` untouched throughout; then `F6` on a selection moves a file into the hidden pane the same way (the `transfer` twin, `:850-866`); and with both panes on the same folder and the right hidden, `F5` copies nothing and the scripted dialogs' `told` list carries the same-folder notice (`transfer`'s `:857-859`) |
| M3 | 005 / AC-006 | `theStoreKeepsTheTwoPaneDividerWhileOnePaneIsHidden` — sizes `{300, 800}`, hide, `close()`; the probe of `:713-727` restores `layout/divider` into a two-widget checker: the `{300, 800}` ratio, not a one-pane state |
| M3 | 006 / AC-007 | `paneCommandsActTheSameStacked` — stacked: `F5` copies, `F7` makes a folder in the active pane, `a.swapPanes` exchanges (widget order flips, folders stay with their panes), the key row's buttons still follow the active pane |
| M3 | 006 / AC-007 | `swappingInASinglePanelBringsTheOtherPaneIn` — hide the right pane, trigger `a.swapPanes`: the left hidden, the right shown with its own folder and tabs, still on its side of the exchange, `Settings::hiddenPane()` flipped to `1`, **and the right pane is the active one with the focus widget its file list** (§C-6's rule; the swap path of §H-3) |
| M3 | 007 / AC-008 | `applyingAWorkspaceChangesNoLayout` — one panel shown (stacked with the right pane hidden), a workspace saved and applied: both `tabStates()` replaced as `applyWorkspace` (`:1023-1034`) does today, `orientation()` still vertical, the right pane still hidden, the active pane and the divider member untouched, and the store gains no workspace layout key |

**Baselines and expected counts.** The counting rule, stated once and
used everywhere (m-1 of the audit, re-measured 2026-12-05 offscreen on
the binaries of `build/bin`, built from `src` at HEAD `6717231`):
QtTest's `Totals` counts **each executed test function once, plus the
executed `initTestCase()`, plus a `cleanupTestCase()`** — and that
last one runs and is counted **whether or not the class declares it**
(neither `TestMainWindow` nor `TestPaneWidget` declares it; both
binaries print its `PASS` line; `git log -S cleanupTestCase` over both
files is empty). The per-test `init()` fixture is **never** counted.

- `test_mainwindow`: **`Totals: 58 passed, 0 failed, 0 skipped`**
  on today's `main` — the file declares 58 slots
  (`initTestCase`, `init`, and 56 test functions; the slots block
  `tests/mainwindow.cpp:172-249`), so
  56 + `initTestCase` + the framework's `cleanupTestCase` = 58. At the
  first draft's base `e900de2` the same rule gave the then-measured
  52: 50 test functions + the same two framework functions (the first
  draft's "(50 test slots + 2)" was the right story; the audit's
  "51 + 1, no cleanupTestCase" was not — the binary has always counted
  the synthesized `cleanupTestCase`). **After this SPEC's run: +15
  test functions → 73** (58 + 15). The delta +15 is the claim; the
  absolute is re-measured at M0 — THUMB-001 appends to this program
  first, so the before-count on the run's `main` will be higher
  than 58.
- `test_panewidget`: **`Totals: 66 passed, 0 failed, 0 skipped`** —
  declares 65 slots (`initTestCase` + 64 test functions, no `init`),
  64 + 2 = 66; unchanged by this SPEC (`PaneWidget` is not modified).
- Suite: **18 of 18** (`100% tests passed, 0 tests failed out of 18`;
  the 18th is `operationswindow`, `SPEC-OPS-002`'s; `APP_TESTS` at
  `CMakeLists.txt:149-151`). Still 18 from this SPEC — no new program,
  `CMakeLists.txt` untouched. THUMB-001's branch adds two programs
  (`thumbnails`, `imageviewer`), so the run states its own suite
  count.

**Commands** (`CMakeLists.txt:156` sets the platform for CTest; by
hand it must be set):

- Configure: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="$HOME/Qt/6.10.3/macos"`
- Build: `cmake --build build` (one target: `cmake --build build --target test_mainwindow`)
- One program: `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow`
- Suite: `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120`

## §F Milestones (RED -> GREEN -> REFACTOR)

Rules for every milestone: write the tests first, build, record the
failure in `progress.md`, then the code. A compile error is accepted as
the first RED for a new API; for the core behaviours (AC-001, AC-005)
empty definitions are added second so a failing assertion is recorded
before the bodies are written. Every test runs offscreen.

| M | Does | Ends with |
|---|---|---|
| M0 | The probe, thrown away before the first commit, on the run's `main`: the six Qt facts of `research.md` §10 (a throwaway window with a `QSplitter`: blob-vs-orientation on `restoreState`; a hidden child's space, handle and `sizes()`; `setOrientation` mid-session; a vertical `mouseDClick` on `handle(1)`; `setSizes({1,1})` vertical; a small window meeting a restored vertical divider — that the stored sizes scale to the window it has, and what the stacked minimum height makes the window's floor). Re-reads every line of §D on the merged `main`; fixes the restore order of §C-2; re-measures the baselines of §E | §D lines and §E totals confirmed or corrected; the §C-2 order decided and written into `progress.md` |
| M1 | The `Settings` pairs (§C-5) and the constructor's restore (§C-2): orientation, divider, hidden pane, the shown pane active | 3 tests green (the M1 rows of §E) |
| M2 | The two actions, the View-menu entries, the two handlers, the divider members, the Tab guard (§C-1, §C-3, §C-4, §C-7) | 7 tests green (10 total) |
| M3 | The swap rewrite (§C-6), the `closeEvent` guard (§B-7), and the five coexistence tests | 5 tests green (15 total) |
| M4 | The full suite, the counts of §E, the scope and frozen-code checks (§G), the macOS hand look | `progress.md` §E |

M1 is feature-complete for the restart; M2 is the feature; M3 is the
same-behaviour guarantee; M4 is the audit.

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Window | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | before + 15, `0 failed` (re-measured before at M0; today's before is 58) |
| Neighbour | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | 66, or M0's re-measured count, unchanged |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed` out of the suite's program count |
| Stability | the 5x loop over `test_mainwindow` (as `SPEC-WORK-001` plan §I) | `exit: 0` five times |
| Scope | `git status --porcelain`, `git diff --name-only -- src tests` | exactly the §D files, no other |
| Frozen code | `git diff --stat -- src/panels src/ops src/tools src/viewer CMakeLists.txt resources main.cpp` | empty |
| README | `git diff -- README.md` | empty during the run (sync phase updates it) |

## §H Hazards and their handling

1. **The six Qt facts are unprobed.** Everything in §C-2 and §C-4
   rests on `research.md` §10: what `restoreState` does with a
   differently-set orientation, a hidden child's space and handle,
   `setOrientation` mid-session, a vertical double-click offscreen,
   the small-window scaling of a stored divider. M0 runs all six as
   one throwaway window before any edit; a surprise reorders two
   lines or re-plans one capture, it does not grow the SPEC.
2. **The restore region is a three-way merge, stated as pairwise
   constraints.** TABS-001's `setTabFlags` lines (`:200`, `:209`),
   COLS-001's columns restore and saving connects (`:218-221`,
   `:226-232`) and this SPEC's orientation/hide inserts all land in
   the constructor region `:188-235` of today. The first draft wrote a
   total order ("columns before orientation and divider") that the
   merged code does not have — COLS-001's columns lines sit **after**
   the divider restore on `main` — and no total order is written now.
   The pairwise constraints this SPEC actually needs, whichever order
   the surrounding lines have: (a) the orientation set stands before
   **or** one line after the divider restore, exactly as the M0 probe
   decides (§C-2) — nothing between them but those two calls; (b) the
   hide and the shown-pane choice stand **after** the splitter's
   geometry is settled (after the divider restore, wherever the
   columns lines of COLS-001 sit), and both lines of
   `:234-235` (focus, active) choose the shown pane; (c) the tab loops,
   names, flags and the columns lines are not moved by this SPEC —
   each branch's lines stay where their owner put them; (d) whoever
   merges before this SPEC owns nothing of that order but their own
   lines. M0 re-reads the region and fixes what §C-2 leaves open.
3. **A hidden pane and the focus — the one rule and every path that
   can break it.** The rule: **the active pane is always a shown
   pane** — no code path may leave `m_active` on a hidden pane, and
   `setActivePane` focuses the active pane's file list
   (`MainWindow.cpp:837-840`), so the keyboard follows. The paths that
   can hide a pane or switch the active one, complete on today's
   `main` (`setActivePane` is called only from the constructor
   `:235`, the `addPane` connect `:247` and `switchPane` `:846`; no
   line of `MainWindow.cpp` hides a pane yet — the hide is this
   SPEC's own):
   - **The constructor's start** (`:234-235`): sets the focus and the
     active pane on the left unconditionally — with a stored hidden
     pane the left may be the hidden one. *Rule applied:* both lines
     choose the shown pane (§C-2). *Test:* AC-004's first test asserts
     the focus widget.
   - **Tab / Shift+Tab** (`switchPane` `:844-848`, reached for any
     plain Tab press outside a text field through the filter's
     forwarding `:1088-1094`): toggles by member with no look at
     visibility; one press would move the mark, the keyboard, the
     function-key row's enabled state (`refreshActions` `:868-896`,
     buttons `:689-707`) and even the forwarded list keys
     (`:1116-1125`, `sendEvent` to `m_active->files()`,
     visibility-blind) onto the invisible pane. *Rule applied:* with
     one pane shown, Tab and Shift+Tab do nothing (§C-7). *Test:*
     AC-009.
   - **Swap in a single panel** (`:439-442` + the §C-6 flip): hides
     the pane being worked in. *Rule applied:* the pane that comes in
     becomes the active one, with the keyboard, in the same step
     (§C-6). *Test:* AC-007's second test asserts the focus widget and
     the active pane.
   - **The Second pane command's hide half** (§C-3): hides the
     *inactive* pane by construction — the active pane is never its
     target; the show half never touches the active pane. *Test:*
     AC-001.
   - **The pane's own `activated` signal** (`addPane`'s connect
     `:247`, emitted from the pane's activation filter
     `PaneWidget.cpp:707-716`): only shown panes receive mouse, focus
     and wheel events, so this cannot land on the hidden pane; no
     guard is added, and the M0 hidden-child probe (fact 2) observes
     the quiet filter once.
   - **Everything else** — the orientation flip (§C-3 keeps a hidden
     pane hidden), the workspace apply (`:1029-1030`, tab sets only),
     `transfer` (`:850-866`), the end-of-operation refresh
     (`:177-180`) — touches no visibility and no `m_active`: no path.
   With the rule applied to each path, the claim "the keyboard stays
   on a shown pane in every path" is true by construction, not by
   hope; AC-001, AC-004, AC-007, AC-009 assert the focus widget on the
   four paths a test can reach.
4. **The double-click filter and the hidden pane.** The filter watches
   `handle(1)` (`:169`, `:1049-1064`) regardless of visibility; with
   one pane hidden the handle is not shown, so no event can reach it —
   no guard is added, and the M0 probe (fact 2) observes that the
   handle stays installed and quiet.
5. **The equal-sizes rule with a third widget someday.**
   `setSizes({1, 1})` with three widgets gives equal thirds —
   acceptable and harmless for a preview pane; `PREVIEW-001` may
   refine the rule for its own widget. Stated in `research.md` §7, not
   guarded here.
6. **A workspace applied while a pane is hidden** replaces the hidden
   pane's tabs too — by design, and REQ-PANELS-007 pins that nothing
   else changes (AC-008 runs it with one panel shown: stacked, the
   right pane hidden). The hidden pane's listing runs as usual (the
   model does not care about visibility); its `settle()` in tests uses
   the pane's own model, which is already the fixture's road. The end
   of an operation refreshes **both** panes whatever the layout — the
   `finished` handler calls `m_left->refresh(); m_right->refresh()`
   (`:177-180`) — so a copy into the hidden pane is already listed
   there when it comes back (AC-003 settles on it).
7. **Offscreen `mouseDClick` on a vertical handle** is the same
   synthesis as the horizontal one the suite already runs
   (`:465`); if the vertical synthesis misses the handle's hitbox, M0
   reports it and the test drives the filter directly
   (`QApplication::sendEvent` of a synthesized double-click to
   `handle(1)`) — the assertion stays the window's own behaviour.
8. **The line numbers will have moved by the run** — one branch
   (THUMB-001) still merges first (§0). Re-read before every edit; the
   §D table is the map, not the coordinates.
9. **macOS keys and the native bar.** `Ctrl` is Command there
   (`README.md:133`); the two new commands carry `NoRole` like
   `a.operations` (`:544-547`), so no system menu collects them; the
   person's one look on macOS at M4 covers the menu bar and the real
   drag of the vertical divider (`research.md` §11).
10. **Drag and drop onto a hidden pane** has no target: a hidden pane
    has no area, so a drop lands on whatever is under the pointer —
    the shown pane, or the window's dead space if released over the
    key row. No guard is written; the rule is stated here so no test
    invents a hidden drop target. (`README.md:77` documents the
    two-pane drops; they behave as today — the drop machinery is
    `PaneWidget`'s and this SPEC does not touch it.)
11. **Stacked layout raises the window's minimum height** — two panes'
    minimums (tab row, toolbar, status line each) stack above the key
    row, so the window cannot shrink as low as side by side. And a
    small window meeting a stored vertical divider is a scaling
    question Qt owns: the M0 probe's sixth fact observes once that
    `restoreState` scales the stored sizes to the window it has
    (`research.md` §10.6); nothing is guarded before the probe says
    what is true.
12. **The `--render` picture by default is unchanged**: the renderer's
    temp store (`main.cpp:70`) holds none of the two new keys, so a
    default render builds both panes side by side exactly as today
    (`main.cpp:43-60`; both panes are built whatever the store says,
    `MainWindow.cpp:152-153`; `research.md` §5). No render test is
    added — nothing in the renderer's path changes.

## §I Residual risks (not fixed here)

- Only the orientation quit in keeps its divider over a restart; the
  other starts equal. Accepted and stated (`spec.md` §F).
- F5/F6 into a hidden pane copies into a folder the user cannot see
  until bring-back. It is the brief's own rule ("every shortcut acts
  the same in every layout"), pinned by AC-003; no warning is added.
- Swap in a single panel changing which pane is shown (§B-1) is a
  recommendation; if the owner prefers the no-op reorder, AC-007's
  second test flips with it, and nothing else in the SPEC moves.
- Tab with one panel shown doing nothing (§C-7) is this revision's
  settled default (the audit offered "bring the hidden pane in" as
  the alternative); if the owner prefers that, AC-009's row flips
  with it — the guard becomes "show the hidden pane and make it the
  active one" — and nothing else in the SPEC moves.

## §J MX tag plan

- `// @MX:NOTE: [SPEC-PANELS-001]` on the constructor's layout restore
  — the order is load-bearing (orientation before or after
  `restoreState` per the M0 probe; hide before the active pane), and
  the three-way merge of §H-2 must keep it.
- `// @MX:ANCHOR: [SPEC-PANELS-001]` on the `closeEvent` divider guard
  — the SSOT of "the stored divider is always the two-pane one";
  anything that later writes the live state of a hidden pair breaks
  the next start's bring-back, and AC-006's second test pins it.
- `// @MX:NOTE: [SPEC-PANELS-001]` on the swap handler — panes by
  member, never by splitter index, so a future third widget (the
  preview pane of `SPEC-PREVIEW-001`) cannot be swept into a swap.

No `@MX:WARN`: nothing here freezes the GUI, gates on a Qt version or
holds a stale index across a model reset.

## §K Git environment

`git-strategy.yaml` has `branch_creation.auto_enabled: false`:
late-branch, nothing is created at plan time. The SPEC documents are
committed on `main` at the end of this phase; the run pushes its
commits straight to `main` (Route A) after THUMB-001, TABS-001 and
COLS-001 have merged (§0), in a worktree or the main checkout per the
owner's choice — wherever it runs, the one-writer rule holds: no other
session writes `src/` or `tests/` in the same checkout.

## §L Tier fit

Requirements 7 and criteria 9 sit well under M's 16/16 ceilings. The
file count (five, §D; six with the sync-phase `README.md`) is inside
M's 5-15; the product lines (~180) are below even S's 300 — the tier
is M for the files, the five unprobed Qt facts and the three-way
coexistence, not for volume (`research.md` §8, §10; §H). The roadmap
said M; **M is the honest classification by the table**, taken without
an owner round-trip because nothing has to be cut to fit it. The
plan-auditor may disagree downward; the ceilings leave room either
way.

## §M Exclusions ("What NOT to build")

Listed in `spec.md` §F. Not here even if easy: the header drag (§B-5);
a third pane (the door is left open, nothing walks through it);
per-workspace layout (§B-4); a key for One under the other (§B-3);
layout presets; remembering both dividers across a restart; buttons in
the function-key row; hiding the *active* pane; a minimum-pane-size
setting. Anti-patterns: addressing panes by splitter index anywhere
new; writing the live splitter state while a pane is hidden; a second
container beside the splitter; touching `PaneWidget`; a migration key
for the two new settings; building before M0's probes.
