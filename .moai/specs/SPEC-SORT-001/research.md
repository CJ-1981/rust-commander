# SPEC-SORT-001 — Research

Read on `main` at `c38516d` on 2026-12-05, and **re-read on the
`main` of the audit revision the same day**, after `SPEC-COLS-001` and
`SPEC-TABS-001` merged: every line number below was re-pinned on the
merged tree, file by file (the first draft's numbers predate both
merges). **The tree keeps moving** (`SPEC-THUMB-001`'s merge is
pending), so the lines are re-read again at the start of the run
(plan.md §0). Earlier moves are part of this file's history: the
reading started at `dfaa6fe` and `SPEC-OPS-002` was merged while it
went on (`5316d24`). Qt facts taken
from documentation or memory are marked **Qt fact** and are confirmed first
at the run (plan.md §J M0).

Brief (`.moai/plans/roadmap.md`, "SORT-001 — Sort order settings and the
empty-folder message (S)"): natural sort or alphabetical, folders first or
mixed in; a message in an empty folder. **Where:** `src/panels/FileProxyModel.{h,cpp}`,
`FileView`, `Settings`. The gap table lists the same three under
"Views and sorting": "natural sort and folders-first as settings;
empty-folder message".

## §1 The sorting path today

- The list is the custom `FileModel` (a `QAbstractTableModel` over
  `FileEntry` records, `src/panels/FileModel.h:15-26`), shown through one
  `FileProxyModel` (a `QSortFilterProxyModel`) per pane. `FileProxyModel` is
  used nowhere else — only the pane path includes it (grepped `src/`:
  `PaneWidget`, `FileView`, `MainWindow`'s forward declarations).
- **The proxy's constructor fixes today's order** (`src/panels/FileProxyModel.cpp:5-17`):
  its `QCollator` member is set to `setNumericMode(true)` and
  `Qt::CaseInsensitive` (`:8-9`) — **natural order is today's behaviour and
  the only one**, as the class comment says (`FileProxyModel.h:12-14`:
  "Folders always come first; names sort in natural order"). Then
  `setDynamicSortFilter(false)` (`:15`) — with the comment explaining why:
  folder sizes arriving one by one must fill the rows in place, and a
  re-sort in the middle would drop the marks and the cursor — and
  `sort(FileModel::NameColumn, Qt::AscendingOrder)` (`:16`).
- `lessThan` (`FileProxyModel.cpp:107-159`) answers "does `a` come before
  `b` when ascending": **the folder rule stands above every column**
  (`:119-121`) — `a->isDir == (sortOrder() == Qt::AscendingOrder)` — which
  is what keeps folders first even in a descending sort (the comment above
  it says exactly that). Then a per-column switch: Size by number
  (`:125-130`, through `SortRole`), Type case-insensitively (`:131-133`),
  Modified by moment with invalid dates first (`:134-140`), and — merged
  since the first draft — Created mirroring Modified (`:141-147`) and
  Extension case-insensitively (`:148-151`, `SPEC-COLS-001`'s branches).
  Ties fall back
  to `m_collator.compare(a->name, b->name)` (`:155-157`) — so the name
  order is also the tie-break of every column.
- The worker thread that lists a folder pre-sorts its result with its own
  collator, numeric mode, case-insensitive, folders first
  (`FileModel.cpp:199-207`), "so that the listing doesn't jump before it is
  sorted by the view's criteria" (`:197-198`). The listing ends in
  `beginResetModel` / `endResetModel` (`FileModel.cpp:133-140`).
- Later arrivals do not re-sort: `setDynamicSortFilter(false)`; folder
  sizes come back as a narrow `dataChanged` for the Size column only
  (`FileModel.cpp:273-274`), and the cut-dim change emits for the Name
  column's `DecorationRole` only, with an `@MX:WARN` explaining that a
  wider change would re-sort or re-filter under the cursor
  (`FileModel.cpp:293-298`). This is the invariant `SPEC-THUMB-001` also
  relies on (a late thumbnail never re-sorts); nothing in this SPEC
  changes it — the only re-sorts are the user's (a header click, a sort
  switch).
- `QCollator::compare` is already called from the const `lessThan` on a
  member (`FileProxyModel.cpp:156`) — const-correct, proven by the
  compiling code. That the mode can be **changed at runtime** and honored
  by the next `compare` is a **Qt fact** (M0 probe); the fallback if a
  platform caches the collator's initialisation is to keep the collator
  rebuilt per mode (plan.md §C).
- **An explicit `sort()` call re-sorts with `dynamicSortFilter(false)` —
  proven by an existing passing test, not a Qt fact**:
  `sortsBySizeAndDate` (declared `tests/filemodel.cpp:45`, defined
  `:358-402`) drives
  `proxy.sort(SizeColumn, …)` / `sort(NameColumn, …)` on a proxy built
  exactly as the app builds it and asserts the resulting orders, including
  the descending folders-first flip ("small", "big", then the files
  descending, `tests/filemodel.cpp:380-381`). That a **source reset**
  re-applies the proxy's standing sort without an explicit call is a
  **Qt fact** (M0 probe: list a folder, read the proxy order without
  calling `sort`).
- Header clicks sort through the view: `setFileModel` (`src/panels/FileView.cpp:209`)
  sets the initial indicator and `setSortingEnabled(true)` (`:229-230`);
  a click then runs `sort()` on the proxy — the same re-sort a settings
  change needs.

## §2 Where the two switches can live, and what is remembered today

- The View menu is the app's place for view choices: `a.hidden`
  ("Show hidden files", checkable, `src/app/MainWindow.cpp:414-416`),
  `a.folderSizes` ("Show folder sizes", checkable, `:417-419`) and
  `a.folderTree` ("Folder tree", checkable, `:420-422`), added to the View
  menu as a group (`:651-653`). Every one acts through the **active pane**:
  `pane()->toggleHidden()` etc. The checkmarks follow the active pane in
  `refreshActions()` (`:891-893`).
- **What is remembered, honestly** (grepped every reader and writer):
  - *Folder tree* — the full precedent: `PaneWidget::setShowsFolderTree`
    writes `Settings::setFolderTree(show)` the moment it changes
    (`src/panels/PaneWidget.cpp:1581-1592`, the write at `:1584`), and each
    pane is built with the stored value (`m_folderTree(Settings::folderTree())`,
    `PaneWidget.cpp:223`). The in-session state is per pane — toggling the
    active pane does not touch the other pane — and the test
    `theFolderTreeSwitchShowsInBothPanes` pins exactly that: after
    Ctrl+Shift+T only the left pane shows the tree while
    `Settings::folderTree()` is already written (`tests/mainwindow.cpp:1094`,
    the slot asserts `!f.right()->showsFolderTree()` and `QVERIFY(Settings::folderTree())`).
  - *Text size* — global and remembered: `zoomText` writes
    `Settings::setTextScale` (`MainWindow.cpp:734-738`, the write at
    `:737`), applied to every
    widget at the end of the constructor (`:237`). No menu checkmark; three
    actions in the View menu (`:663-665`).
  - *Hidden files* — **half-wired**: `Settings::showHidden()` /
    `setShowHidden` exist (`src/app/Settings.cpp:66-74`, key
    `files/showHidden`), but **nothing in `src/` calls `setShowHidden`**,
    and the only reader of the stored value is the folder tree's proxy
    (`PaneWidget.cpp:366`). The file lists themselves start hidden-off and
    toggle per pane, per session (`PaneWidget::toggleHidden`,
    `PaneWidget.cpp:1560-1563`; the proxy state is `m_showHidden`,
    `FileProxyModel.h:50`). The View-menu checkmark shows the active pane's
    session state (`MainWindow.cpp:891`), not the stored key.
  - *Folder sizes* — **not remembered at all**: `m_folderSizes` is a plain
    member of the pane (`PaneWidget.cpp:1621-1628`); no Settings key.
- So the honest statement for the brief's "say what exists today for a
  comparable setting": the **UI surface** is a checkable View-menu entry
  acting on the active pane (hidden, folder sizes, folder tree); the
  **persistence** precedent worth following is the folder tree's — written
  at once, restored into each pane at construction, per pane in session.
  The Settings accessors are one-line static pairs written straight
  through (`Settings.cpp:96-104` is the folder-tree pair; `:86-93` the
  text-scale pair), under the `files/` group beside `files/showHidden`
  (`:66-74`) and `files/folderTree` (`:96-104`).

## §3 The empty state today

- The **status line** is the only empty-state message today: when the pane
  shows no rows it reads "Loading…" while the listing runs, and
  "Nothing here" when it does not (`PaneWidget::updateStatus`,
  `PaneWidget.cpp:1926-…`, the branch at `:1939-1940`). When the live
  filter hides part of a non-empty folder, the status line adds
  "%1 of %2 shown" (`:1949-1950`). Nothing is drawn in the list area
  itself; `FileView::paintEvent` (`FileView.cpp:465-495`) paints only the
  drop-row highlight and the rubber band over the base class's table.
- **The quick search hides nothing** — it is a cursor walk with a small
  label over the list (`FileView.cpp:784-868`); rows stay visible, so it
  can never produce an empty-looking list. Only two things can hide every
  row of a folder that is not empty: the live filter (`filterAcceptsRow`,
  `FileProxyModel.cpp:89-105`, fed by the pane's filter field,
  `PaneWidget.cpp:416`) and the hidden-file rule (same function,
  `:96-98`). Both are "the view of the folder is empty", not "the folder
  is empty" — the distinction the brief asks this SPEC to decide (plan.md
  §E).
- **A failed listing is not an empty folder**: the worker answers with an
  error for a folder that is gone or unreadable (`FileModel.cpp:127-141`);
  `m_error` reaches the proxy's `error()` (`FileProxyModel.cpp:76-80`).
  **Nobody in the app reads `error()` today** (grepped) — an unreadable
  folder also shows the status line's "Nothing here". The new in-list
  message must stay silent on error (an unreadable folder is not an empty
  one) and changing the error display is not this SPEC's work.
- While a listing runs, the previous folder's rows stay on screen
  (`FileModel.cpp:115-116`), so "rows == 0 while loading" happens only when
  the folder before was also empty — the message must be off while
  loading (`isLoading()`, forwarded by the proxy, `FileProxyModel.cpp:70-74`).
- The one piece of text the view draws inline is already `tr`'d in
  `FileView.cpp` (the quick search's "nothing like this",
  `FileView.cpp:864`) — the precedent for the message's text.

## §4 Tests and the baseline

- 18 test programs today (`ctest -N` and `build/bin` agree); one binary
  per file under `build/bin`, the offscreen platform
  (`CMakeLists.txt:143`, `:156`), 60 s timeout.
- **Baseline, re-measured 2026-12-05 in the audit revision, offscreen**
  (the existing `build/bin` binaries of the `main` carrying the merged
  COLS-001 and TABS-001):
  `test_filemodel` `Totals: 13 passed, 0 failed, 0 skipped` (11 slots,
  `tests/filemodel.cpp:38-50` — unchanged since the first draft's
  measurement); `test_fileview` `Totals: 25 passed`
  (23 slots, `tests/fileview.cpp:332-358`; was 16 slots / 18 totals at
  `c38516d` — COLS-001's merged slots moved it); `test_mainwindow`
  `Totals: 58 passed` (56 slots — was 50/52 at `c38516d`; TABS-001's
  and COLS-001's slots moved it); `test_panewidget` `Totals:
  66 passed` (64 slots; was 46/48 before TABS-001 merged). QtTest's
  `Totals` counts the slots plus
  `initTestCase` and `cleanupTestCase` (the correction `SPEC-OPS-001`
  first recorded by measurement; slots + 2 = Totals confirmed again by
  the revision's runs).
- The proxy-sort tests the new settings extend live in
  `tests/filemodel.cpp`: its fixture builds a `FileModel` +
  `FileProxyModel` directly (`sortsBySizeAndDate` at `:45`, defined
  `:358-402`, is the
  exact shape — set a temp folder, list, drive `proxy.sort`, assert
  `names(proxy)`). The view-level tests live in `tests/fileview.cpp`
  (fixture at `:51-111`: a temp folder with `folder-a`, `folder-b` and
  `file00.txt`…`file09.txt` in a `RecordingView`; helpers
  `tests/helpers.h:22`, `:28`, `:53`, `:64` — `writeFile`, `makeFolder`,
  `waitListed`, `names`). The window-level settings tests live in
  `tests/mainwindow.cpp` (`Fixture` `:95-154`, `init()` clears the store
  before every slot `:261-264`, `pressSequence` `tests/helpers.h`; the
  folder-tree slot is the pattern for a stored View-menu switch).
- **Painting a message can be pinned offscreen the way `SPEC-COLS-001`'s
  AC-003 was**: its run captured the delegate's output over an image
  canvas with a capture style (a `QCommonStyle` subclass — its progress
  §E.2, Deviation 1, records why `QProxyStyle` must not be used), and
  drove a view's own delegate over a plain carrier widget. That pattern
  is proven in this suite and is what the message's one capture
  assertion reuses.

## §5 The branches and plans that move these lines

- **`SPEC-THUMB-001`** (running, `WT-thumb-images`, `depends_on`, 16
  commits ahead, `main` merged into its branch): reworks
  `FileView` heavily (`git diff main...WT-thumb-images`: ~+993 lines in
  `FileView.cpp`, a Details/Tiles `Look`, `GridProxyModel` that **never
  sorts and never filters — "the file proxy below decides both"**,
  its `GridProxyModel.h:9`), plus `PaneWidget`, `MainWindow` (+86: two new
  View-menu actions, `a.thumbnails` and `a.tiles`, beside
  `a.folderSizes`). **`Settings` is in its diff now** — a
  `files/thumbnailEdge` pair beside the folder-tree pair (+5/+10 lines;
  the first draft recorded "Settings untouched", true at `c38516d`,
  stale since commit `f4d4c8d` landed) — and **`FileProxyModel`
  is not in its diff** (checked again in the revision). Its empty state: no empty-folder
  message anywhere in its `FileView` (grepped on the branch) — this SPEC's message is
  the first. The invariant this SPEC must keep is THUMB's own: nothing a
  thumbnail or a tile does may re-sort the list — this SPEC adds no new
  automatic re-sort, so the two agree by construction. The run waits for
  THUMB-001 to merge (it rewrites the `paintEvent` / `resizeEvent` regions
  this SPEC's message branch sits beside, and its test slots move the
  baselines again — re-measured at M0).
- **`SPEC-COLS-001`** — **merged onto `main`** (`7e5cc5d`;
  `status: completed`): its
  `lessThan` gains exactly two branches inside the column switch —
  Created mirrors Modified (invalid first), Extension compares
  case-insensitively (now `FileProxyModel.cpp:141-147` and `:148-151` on
  `main`; the branch diff `main...WT-cols-columns` that first read them,
  +11 lines). **The folder rule stands above the switch and the name
  tie-break stands below it — both settings of this SPEC wrap COLS's
  branches without touching them**, and the new columns sort by their own
  values with the name tie-break under whatever name order is set. It
  also grew `Settings` (`panes/<n>/columns`, `panes/<n>/hideExtensions`),
  `MainWindow` (per-pane column restore) and both test programs — the
  same files this SPEC's plan edits; its six fileview slots are in the
  §4 baselines. **This is the `depends_on` entry this plan builds on
  that is already on `main`.**
- **`SPEC-TABS-001`** — **merged onto `main`** (`status: implemented`):
  its `TabBar` and tab menus live in the `PaneWidget` this plan edits
  (the constructor and restore sites re-pinned to the merged file), and
  its tests are in the §4 baselines.
- **`SPEC-OPS-002`** — merged into `main` while the first draft read
  (`5316d24`): the operations window; its
  slot is inside the measured baselines.
- `SPEC-PALETTE-001` / `SPEC-UNDO-001` / three other plans (committed
  drafts): the palette reads menus (no pane code), UNDO adds Edit-menu
  actions — no file conflict with this SPEC; the drafts' roadmap rows say
  they wait for THUMB-001 and audits anyway.

## §6 Conventions and Qt facts to confirm first

- House conventions: `REQ-SORT-NNN` GEARS requirements; frontmatter 12
  fields plus `tier` and `depends_on`; `status: planned` as
  `SPEC-PALETTE-001`/`SPEC-UNDO-001` carry; `phase` a release target, not
  a stage name; `### Out of Scope — <topic>` H3 sub-headings with `-`
  bullets; Tier M = 3 artifacts + compact + research + progress, ceilings
  16/16; `[NEEDS CLARIFICATION]` markers only in `plan.md`/`research.md`.
- **Qt facts the run confirms at M0 before any edit** (none load-bearing
  enough to code against blind):
  1. `QCollator::setNumericMode` (and the other setters) called after
     construction change what the next `compare` answers, on both
     platforms; if a platform caches initialisation, the fallback is
     keeping a collator per mode (plan.md §C, chosen in advance).
  2. With `dynamicSortFilter(false)`, a **source reset** re-applies the
     proxy's standing sort (probe: list a folder, read the proxy's order
     without calling `sort`); the explicit-`sort()` half is already
     proven by `sortsBySizeAndDate` (§1).
  3. `QCollator` with `numericMode(false)` and case-insensitivity orders
     digit-runs character by character (`file10` before `file2`) and
     keeps the locale's placement of accented names (`Éclair` with the
     `E` names, not after `z`) — probe
     prints the two orders in both modes for the same name set, digits
     and accents included (the audit's m-1).
- Not verified here (said honestly): nothing about a Windows collator
  difference — the settings are plain boolean switches on the same
  `QCollator` both platforms already run, and the suite runs offscreen on
  macOS; the plan's M0 probes cover the mode flip, and a person's one
  look at both platforms is recorded in `progress.md` §E.3 by the run, as
  the house does for platform-only looks.
