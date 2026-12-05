# SPEC-PANELS-001 — Implementation Plan

Tier **M** by the table of `spec-workflow.md` — and the roadmap's own
sizing (`roadmap.md:246`): five files change (§D), the rough size is
about 180 product lines and 450 test lines — the file count is M's
band's first entry (5-15; S is "fewer than 5"), the line count sits
under M's 300-line floor on the product side. Honest reading: S by
product lines, M by files and by what the roadmap proposed; **M
stands**, because the run's risk is not the line count but the Qt
splitter behaviour (five facts probed at M0) and the three-way
coexistence of §0. The ceilings are not strained: 7 requirements and 8
acceptance criteria against M's 16/16. Route A (main-direct,
late-branch: nothing created at plan time). Development mode: `tdd`
(`quality.yaml` `constitution.development_mode`), RED -> GREEN ->
REFACTOR, requirement by requirement.

Line numbers are those of `main` at `5316d24`, read on 2026-12-05 (the
last `src`/`tests` commit is `e900de2`). **They are re-read at the
start of the run** — see §0. Every citation was read in the source this
session; what rests on Qt documentation or memory is marked "Qt fact"
in `research.md` §10 and is probed at M0 before any edit.

## §0 Precondition: which `main`, and the three branches in flight

The run must not start from the `main` of today:

- **`SPEC-THUMB-001`** (`WT-thumb-images`, committed through M4
  `d8fdaf1`) adds `Actions::thumbnails` and a `closeEvent` loop —
  neighbouring lines to this SPEC's `Actions` insert and `closeEvent`
  guard.
- **`SPEC-TABS-001`** (`WT-tab-menus`, committed through M6 `03fec72`)
  adds `Actions::reopenTab` right before the `swapPanes` member this
  SPEC inserts beside, `setTabFlags` in the constructor directly above
  the divider-restore block this SPEC extends, and two `setTabFlags`
  writes in `closeEvent` just before the `saveLayout` line this SPEC
  guards. The tightest overlap of the three.
- **`SPEC-COLS-001`** (`WT-cols-columns`, committed through M4
  `3ed1649`) adds the columns restore and its saving connects
  immediately after the same divider-restore block, and two pairs to
  `Settings.h` two lines above this SPEC's.
- `SPEC-OPS-002` is **already on `main`** (`5316d24`) — its Window
  menu (`MainWindow.cpp:623-624`) is part of the lines this plan cites;
  nothing is waited for there. (The session brief still called it
  in-flight; the merge is verified, `git log` at `5316d24`.)

The three branches share no code with this SPEC — the overlap is
textual, in the `Actions` struct, the constructor's restore region and
`closeEvent`, plus the test counts (all three append to
`tests/mainwindow.cpp`; THUMB adds two test programs). **`depends_on`
lists all three**: before M0, the roadmap's "In progress" table shows
them on `main` (marks: `GridProxyModel` and an image-viewer window in
`CMakeLists.txt`, `TabBar.{h,cpp}` in `src/panels`, `columns(` in
`Settings.h`), `git status --porcelain` shows no `src/` or `tests/`
entry, every line of §G is re-read, and the baselines of §I are
re-measured. Whoever merges second resolves the adjacent-line inserts;
this SPEC's run goes last of the four, and its own merge is a
three-way read, not a textually entangled one: no hunk of this SPEC
overlaps a hunk of another branch by more than a shared context line,
except the `Actions` struct — checked line by line this session
(`research.md` §8).

## §A Context

See `spec.md` §A-§B and `research.md`. Two checkable commands and their
handlers in `MainWindow`, three members, one guarded write in
`closeEvent`, two accessor pairs in `Settings`, thirteen tests in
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
   brings it back. Alternative: leave the plain reorder — with one pane
   hidden it is visually a no-op (the shown pane fills the splitter
   before and after), which is why it is not the recommendation. The
   two-pane behaviour is identical either way and is what
   `panesCanBeSwappedAndTheDividerReset`
   (`tests/mainwindow.cpp:434-456`) pins.
2. **The Second pane key** `[NEEDS CLARIFICATION: Ctrl+Shift+U]` —
   **recommended, and the key the tests read from the action** (the
   `tabsHaveTheirKeys` shape, `tests/mainwindow.cpp:410`): it is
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
   (`src/app/Settings.cpp:223-228`):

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
   (`tabsAndDividerAreSavedOnClosing`, `tests/mainwindow.cpp:682-724`)
   keeps meaning what it means.
7. **What quit saves while a pane is hidden.** `closeEvent` keeps
   calling `Settings::saveLayout(this, ...)` once
   (`MainWindow.cpp:1101`), but the splitter state it passes is the
   remembered **two-pane** state of the current orientation — the
   member captured when the pane was hidden (and kept fresh on every
   orientation flip and every `splitterMoved` while both panes show),
   not the live state of the hidden pair. The stored divider is thus
   always a two-pane divider, of the orientation quit in. The
   alternative — temporarily showing the hidden pane at quit to make
   `saveState()` honest — depends on layout settling inside
   `closeEvent` (**Qt fact** nobody has probed); rejected for that.

## §C The shape of the change

1. **Two actions, made without `make`** (no icon — the
   `a.operations` precedent, `MainWindow.cpp:498-504`; both carry
   `QAction::NoRole` for the same reason `a.operations` states): a
   checkable `a.secondPane` "Second pane" with `Ctrl+Shift+U` (§B-2),
   a checkable `a.stackPanes` "One under the other" with no key (§B-3).
   Both go into the View menu after `a.swapPanes` (`:614`), before the
   Theme submenu (`:615`). The menu **bar's** order is pinned by
   `theWindowMenuItemFollowsTheJobs`
   (`tests/mainwindow.cpp:341-346`: View, Window, Help) — an in-View
   insertion does not disturb it; no test pins the View menu's own
   length, and `theThemeOptionsAreInTheMenu` walks the theme submenu,
   not the View menu.
2. **The constructor's restore order** — the one place the Qt facts of
   `research.md` §10 reach code. After the panes are built and before
   the divider restore (`:186-191`):
   `m_splitter->setOrientation(Settings::stackedLayout() ? Qt::Vertical
   : Qt::Horizontal)` — *if* M0's probe says `restoreState` carries and
   applies the blob's own orientation, the set call moves **after**
   `restoreState` (the probe decides; both orders are one line apart);
   the tab loops, the names and the flags of the branches above are
   untouched. Then, after the focus line (`:193-194`): if
   `Settings::hiddenPane()` is 0 or 1, hide that pane, seed
   `a.secondPane`'s checked state, and make **the shown pane** the
   active one — the constructor's `setActivePane(m_left)` (`:194`)
   becomes `setActivePane(Settings::hiddenPane() == 0 ? m_right :
   m_left)`. Focusing a hidden view would put the keyboard nowhere;
   the shown pane is the worked-in pane from the first pixel.
3. **The two handlers.** `setSecondPaneVisible(bool)`: on hide —
   capture `m_splitter->saveState()` into the current orientation's
   member (§C-4), hide the inactive pane, write `hiddenPane` at once,
   untick; on show — show it, restore the captured state, write
   `hiddenPane = -1`, tick; the active pane is never touched (the
   worked-in pane stays active, REQ-PANELS-002). `setStacked(bool)`:
   set the orientation, apply that orientation's member state (or
   `setSizes({1, 1})` when the orientation has none yet this session),
   capture the *other* orientation's state first so the flip back is
   exact, write `stacked` at once, tick. Both handlers are slots on the
   actions' `toggled`, so a scripted trigger and a real click take one
   road.
4. **The divider members.** `QByteArray m_dividerHorizontal,
   m_dividerVertical` beside `m_dividerJustReset`
   (`MainWindow.h:151`), seeded at start-up from the restored blob
   under its orientation; refreshed whenever both panes are visible
   and the splitter moves (`splitterMoved`), on each flip; read by
   `closeEvent` (§B-7) and by the show-half of the Second pane handler.
   One orientation's divider survives a restart — the one quit in; the
   other starts equal (stated in `spec.md` §F, layout presets).
5. **`Settings` gains two accessor pairs** beside
   `saveLayout`/`restoreLayout` (`Settings.h:78-81`), in the house
   scalar style (`Settings.cpp:104-122`):

   ```cpp
   // The two panes one under the other (true), or side by side (the default).
   static bool stackedLayout();
   static void setStackedLayout(bool stacked);
   // The pane (0 or 1) a single-panel layout keeps hidden; -1 shows both.
   static int hiddenPane();
   static void setHiddenPane(int pane);
   ```

6. **Swap by pane, not by index.** The handler at `:396-399` becomes
   `m_splitter->addWidget(m_right); m_splitter->addWidget(m_left);` —
   the two file panes by member, in that order, which lands them at the
   end in each other's order; with exactly two widgets it is the same
   visible result the current line gives and the existing test still
   passes unchanged, and with a third widget someday the preview pane
   can never be swept into a swap (`research.md` §7). In a single panel
   the handler then flips which pane is hidden (§B-1).

## §D File-by-file plan (file:line before the edit, as read at `5316d24`)

| File | Today | After |
|---|---|---|
| `src/app/Settings.h` (82 lines) [MODIFY] | `saveLayout`/`restoreLayout` `:78-81` | `[NEW]` the two accessor pairs of §C-5 after `:81` |
| `src/app/Settings.cpp` (235 lines) [MODIFY] | scalar pairs `:104-122`; `saveLayout` `:223-228`; `restoreLayout` `:230-235` | `[NEW]` `stackedLayout`/`setStackedLayout` and `hiddenPane`/`setHiddenPane` in the scalar style after `:122` |
| `src/app/MainWindow.h` (154 lines) [MODIFY] | `Actions` `:25-75` (`swapPanes` `:60`, `operations` `:74`); methods `:104-125` (`applyWorkspace` `:124`); members `:127-153` (`m_splitter` `:127`, `m_dividerJustReset` `:151`) | `[NEW]` `QAction *secondPane`, `QAction *stackPanes` beside `swapPanes` `:60`; `[NEW]` `setSecondPaneVisible(bool)`, `setStacked(bool)` beside `:124`; `[NEW]` `m_dividerHorizontal`, `m_dividerVertical` (the per-orientation captures of §C-4) beside `:151` |
| `src/app/MainWindow.cpp` (1103 lines) [MODIFY] | splitter `:123-125`; divider restore `:186-191`; focus/active `:193-194`; `swapPanes` `:396-399`; `a.operations` precedent `:498-504`; View menu `:602-621` (`swapPanes` `:614`); `closeEvent` `:1088-1103` (`saveLayout` `:1101`); divider filter `:1005-1020` | `[NEW]` the two actions after `:504`; `[NEW]` the two View-menu lines after `:614`; `[MODIFY]` `:186-194` per §C-2; `[MODIFY]` `:396-399` per §C-6; `[NEW]` the two handlers and the capture helper after `removeWorkspace` (`:1001`); `[MODIFY]` `:1101` per §B-7 |
| `tests/mainwindow.cpp` (1873 lines) [MODIFY] | `Fixture` `:94-153`; `pressSequence` `:51-56`; restart pattern `:682-724`; key check `:492-499` | `[NEW]` 13 test functions (§I); includes `QSplitter` already present (`:24`) |
| `README.md` (sync phase) [MODIFY] | `:64` the two-panes sentence | the sentence gains single panel, one under the other, and the two remembered choices; the keyboard reference gains `Ctrl+Shift+U` |

No `[NEW]` file and no `[EXISTING]`-only rewrite. Not modified:
`PaneWidget.{h,cpp}`, `FileView.{h,cpp}`, `FileModel`, `FileProxyModel`,
`PathBar`, `Theme.cpp`, `resources/`, `CMakeLists.txt`, `main.cpp`,
`src/ops`, `src/tools`, `src/viewer`, `tests/panewidget.cpp`.

## §E The tests (RED -> GREEN) and the expected totals

All thirteen land in `tests/mainwindow.cpp`, in the fixture the
program has. Visibility is `isVisible()`; a restart is a second
`MainWindow` over the same store (the `tabsAndDividerAreSavedOnClosing`
pattern, `:682-724`); the divider is checked through a probe
`QMainWindow` + two-widget checker `QSplitter` (`:699-710`); keys are
read from `shortcuts()` (`:492-499`) and pressed through
`pressSequence` (`:51-56`); the actions are triggered directly, as the
theme tests trigger theirs (`:501-534`).

| M | REQ/AC | Test (mainwindow) |
|---|---|---|
| M1 | 003 / AC-004 | `theSinglePaneChoiceIsRememberedBetweenStarts` — `Settings::setHiddenPane(0)` + `setStackedLayout(false)`, a second `MainWindow`: the left pane hidden, the right shown and active with the keyboard, both `tabPaths()` as saved; quit saves both panes' tabs (`Settings::tabPaths(0/1)` after `close()`) |
| M1 | 003 / AC-004 | `anOldStoreStartsSideBySideWithBothPanes` — a store with only the keys of today (the plain `Fixture`): both panes visible, `orientation() == Qt::Horizontal`, both active-pane rules as `showsTwoPanesWithTheSavedFolders` asserts |
| M1 | 004, 005 / AC-006 | `theStackedChoiceAndItsDividerAreRememberedBetweenStarts` — `setStackedLayout(true)` + a divider written through a first window, a second `MainWindow`: `orientation() == Qt::Vertical`, the heights ratio kept, both panes visible |
| M2 | 001 / AC-001 | `theSecondPaneHidesAndTheActivePaneStays` — the right pane made active (`f.click`), `a.secondPane` triggered: `leftPane()->isVisible()` false, the right shown filling the splitter, still active, its folder and tabs unchanged, `Settings::hiddenPane() == 0` already while the window is open |
| M2 | 001 / AC-001 | `theSecondPaneHasItsKey` — `actions().secondPane->shortcuts().first()` is `Ctrl+Shift+U` and a press through `pressSequence` toggles it; `stackPanes` carries no key |
| M2 | 002 / AC-002 | `bringingTheSecondPaneBackRestoresTheDividerItHad` — sizes `{200, 900}` set, hide, show again: both visible, the ratio of `{200, 900}` back within the checker's tolerance, the right pane still active, `Settings::hiddenPane() == -1` |
| M2 | 004, 005 / AC-005 | `stackedPutsOneUnderTheOtherAndBackKeepsThePanes` — trigger `a.stackPanes`: `orientation() == Qt::Vertical`, both panes visible, both folders unchanged, the active pane unchanged, marks kept; trigger again: horizontal with the side-by-side divider of before the flip (the per-orientation capture) |
| M2 | 005 / AC-005 | `theDividerDoubleClickGivesEqualSizesStacked` — stacked, `QTest::mouseDClick(splitter->handle(1), ...)`: equal heights within 1 px, the shape of `:451-455` |
| M3 | 001, 006 / AC-003 | `theHiddenPaneKeepsItsTabsAndStillReceivesTheCopies` — hide the right pane; `F5` on a selection of the left: the file lands in the hidden right pane's folder (settled after bring-back), the hidden pane's `tabPaths()` untouched throughout |
| M3 | 005 / AC-006 | `theStoreKeepsTheTwoPaneDividerWhileOnePaneIsHidden` — sizes `{300, 800}`, hide, `close()`; the probe of `:699-710` restores `layout/divider` into a two-widget checker: the `{300, 800}` ratio, not a one-pane state |
| M3 | 006 / AC-007 | `paneCommandsActTheSameStacked` — stacked: `F5` copies, `F7` makes a folder in the active pane, `a.swapPanes` exchanges (widget order flips, folders stay with their panes), the key row's buttons still follow the active pane |
| M3 | 006 / AC-007 | `swappingInASinglePanelBringsTheOtherPaneIn` — hide the right pane, trigger `a.swapPanes`: the left hidden, the right shown with its own folder and tabs, still on its side of the exchange, `Settings::hiddenPane()` flipped |
| M3 | 007 / AC-008 | `applyingAWorkspaceChangesNoLayout` — stacked with the right pane hidden, a workspace saved and applied: both `tabStates()` replaced as `:979-990` does, `orientation()` still vertical, the right pane still hidden, the divider member untouched, and the store gains no workspace layout key |

**Baselines and expected counts.** Measured 2026-12-05 offscreen
(binaries of `build/bin`, built 15:29 from `src` at `e900de2` — the
tree of HEAD `5316d24`; QtTest's `Totals` counts `initTestCase` and
`cleanupTestCase` beyond the slots, the correction `SPEC-OPS-001`
first recorded by measurement):

- `test_mainwindow`: **`Totals: 52 passed, 0 failed, 0 skipped`**
  (50 test slots + 2). **After this SPEC's run: +13 slots → 65**
  (52 + 13). The delta +13 is the claim; the absolute is re-measured
  at M0 — `SPEC-THUMB-001`, `SPEC-TABS-001` and `SPEC-COLS-001` all
  add slots to this program first, so the before-count on the run's
  `main` will be higher than 52.
- `test_panewidget`: **`Totals: 48 passed, 0 failed, 0 skipped`** —
  unchanged by this SPEC (`PaneWidget` is not modified).
- Suite: **18 of 18** (`100% tests passed, 0 tests failed out of 18`;
  the 18th is `operationswindow`, `SPEC-OPS-002`'s). Still 18 from this
  SPEC — no new program, `CMakeLists.txt` untouched. THUMB-001's branch
  adds two programs (`thumbnails`, `imageviewer`), so the run states
  its own suite count.

**Commands** (`CMakeLists.txt:154` sets the platform for CTest; by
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
| M0 | The probe, thrown away before the first commit, on the run's `main`: the five Qt facts of `research.md` §10 (a throwaway window with a `QSplitter`: blob-vs-orientation on `restoreState`; a hidden child's space, handle and `sizes()`; `setOrientation` mid-session; a vertical `mouseDClick` on `handle(1)`; `setSizes({1,1})` vertical). Re-reads every line of §D on the merged `main`; fixes the restore order of §C-2; re-measures the baselines of §E | §D lines and §E totals confirmed or corrected; the §C-2 order decided and written into `progress.md` |
| M1 | The `Settings` pairs (§C-5) and the constructor's restore (§C-2): orientation, divider, hidden pane, the shown pane active | 3 tests green (the M1 rows of §E) |
| M2 | The two actions, the View-menu entries, the two handlers, the divider members (§C-1, §C-3, §C-4) | 5 tests green (8 total) |
| M3 | The swap rewrite (§C-6), the `closeEvent` guard (§B-7), and the five coexistence tests | 5 tests green (13 total) |
| M4 | The full suite, the counts of §E, the scope and frozen-code checks (§G), the macOS hand look | `progress.md` §E |

M1 is feature-complete for the restart; M2 is the feature; M3 is the
same-behaviour guarantee; M4 is the audit.

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Build | `cmake --build build` | exit 0 |
| Window | `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow 2>&1 \| grep Totals` | before + 13, `0 failed` (re-measured before at M0) |
| Neighbour | `QT_QPA_PLATFORM=offscreen ./build/bin/test_panewidget 2>&1 \| grep Totals` | 48, or M0's re-measured count, unchanged |
| Suite | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed` out of the suite's program count |
| Stability | the 5x loop over `test_mainwindow` (as `SPEC-WORK-001` plan §I) | `exit: 0` five times |
| Scope | `git status --porcelain`, `git diff --name-only -- src tests` | exactly the §D files, no other |
| Frozen code | `git diff --stat -- src/panels src/ops src/tools src/viewer CMakeLists.txt resources main.cpp` | empty |
| README | `git diff -- README.md` | empty during the run (sync phase updates it) |

## §H Hazards and their handling

1. **The five Qt facts are unprobed.** Everything in §C-2 and §C-4
   rests on `research.md` §10: what `restoreState` does with a
   differently-set orientation, a hidden child's space and handle,
   `setOrientation` mid-session, a vertical double-click offscreen.
   M0 runs all five as one throwaway window before any edit; a
   surprise reorders two lines or re-plans one capture, it does not
   grow the SPEC.
2. **The restore region is a three-way merge.** TABS-001's
   `setTabFlags`, COLS-001's columns restore and this SPEC's
   orientation/hide inserts all land between `:186` and `:196` of
   today. The run starts last (§0), re-reads, and inserts around
   whatever is there; the ordering rule it keeps is: tabs, then flags,
   then columns, then orientation, then the divider restore, then the
   hide, then the active pane. Whoever merges before this SPEC owns
   nothing of that order but their own lines.
3. **A hidden pane and the focus.** `setActivePane` focuses the
   active pane's file list (`:793-796`); a hidden pane's view cannot
   take it. The constructor's active-pane choice (§C-2) and the
   handlers' never-touch rule (§C-3) keep the keyboard on a shown
   pane in every path; AC-001 and AC-004 assert the focus widget.
4. **The double-click filter and the hidden pane.** The filter watches
   `handle(1)` (`:147`, `:1005-1020`) regardless of visibility; with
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
   else changes. The hidden pane's listing runs as usual (the model
   does not care about visibility); its `settle()` in tests uses the
   pane's own model, which is already the fixture's road.
7. **Offscreen `mouseDClick` on a vertical handle** is the same
   synthesis as the horizontal one the suite already runs
   (`:451`); if the vertical synthesis misses the handle's hitbox, M0
   reports it and the test drives the filter directly
   (`QApplication::sendEvent` of a synthesized double-click to
   `handle(1)`) — the assertion stays the window's own behaviour.
8. **The line numbers will have moved by the run** — three branches
   merged first (§0, §H-2). Re-read before every edit; the §D table is
   the map, not the coordinates.
9. **macOS keys and the native bar.** `Ctrl` is Command there
   (`README.md:131`); the two new commands carry `NoRole` like
   `a.operations` (`:498-504`), so no system menu collects them; the
   person's one look on macOS at M4 covers the menu bar and the real
   drag of the vertical divider (`research.md` §11).

## §I Residual risks (not fixed here)

- Only the orientation quit in keeps its divider over a restart; the
  other starts equal. Accepted and stated (`spec.md` §F).
- F5/F6 into a hidden pane copies into a folder the user cannot see
  until bring-back. It is the brief's own rule ("every shortcut acts
  the same in every layout"), pinned by AC-003; no warning is added.
- Swap in a single panel changing which pane is shown (§B-1) is a
  recommendation; if the owner prefers the no-op reorder, AC-007's
  second test flips with it, and nothing else in the SPEC moves.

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

Requirements 7 and criteria 8 sit well under M's 16/16 ceilings. The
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
