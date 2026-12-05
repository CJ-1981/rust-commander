# SPEC-SESS-001 — Run-Phase Quality Review (iteration 1)

Audited: commit `17b8d31` ("feat(SPEC-SESS-001): tab names survive a
restart", 7 files, +177/-1) in worktree `rust-commander-spec-work-001`,
branch `WT-work-spaces`, against `.moai/specs/SPEC-SESS-001/spec.md`
(REQ-SESS-001..003, AC-001..007) and `plan.md` (decisions §B-§E,
test plan §G, tag plan §M, scope §L). Independent audit; nothing fixed.

## Evaluation Report

SPEC: SPEC-SESS-001 — Tab names survive a restart
Overall Verdict: **PASS** — overall score **95/100**

### Dimension Scores

| Dimension | Score | Verdict | Evidence (verbatim) |
|-----------|-------|---------|---------------------|
| Functionality (40%) | 95/100 | PASS | `cmake --build build` → `ninja: no work to do`; `QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow` → `Totals: 47 passed, 0 failed, 0 skipped, 0 blacklisted, 16331ms`; `./build/bin/test_panewidget` → `Totals: 45 passed, 0 failed, 0 skipped, 0 blacklisted, 7959ms`; `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` → `100% tests passed, 0 tests failed out of 17` (41.99 s). After a `--clean-first` rebuild the same two programs re-ran `47 passed` / `45 passed`. The counts equal plan §G's prediction (47 / 45 / 17 of 17) exactly. |
| Security (25%) | 95/100 | PASS | The only new persistence I/O is `Settings::tabNames`/`setTabNames` (`src/app/Settings.cpp:139-147`), a sibling `QStringList` key in the app's own `QSettings` store — the same trust level and the same file as the pre-existing `panes/<n>/tabs`. Read values are consumed only as tab-bar text (`PaneWidget.cpp:806-807` via `tabTitle`); no name reaches a path, a shell, a query, or a log. No secrets, no new network/file surface, no `--render` interaction. |
| Craft (20%) | 95/100 | PASS | Clean rebuild collected 3 warnings, all pre-existing on lines the diff does not touch: `tests/mainwindow.cpp:517:48 -Wmultichar` (`QChar(' | ')`, the identical statement at `127ae9a:514` — pre-existing, confirmed), `tests/compare.cpp:33 -Wdeprecated-declarations`, `src/app/Updater.cpp:243 -Wunused-result`. Zero new warnings. No `qDebug`/TODO/dead code added. Both new `@MX` tags present and true (`Settings.cpp:134`, `PaneWidget.cpp:799`); no existing tag became false. |
| Consistency (15%) | 98/100 | PASS | `git diff --stat 127ae9a 17b8d31` = exactly the 7 §L files (+177/-1); `git status --porcelain -- src tests CMakeLists.txt resources README.md` empty; working tree carries no src/tests delta beyond HEAD. Sibling key `panes/%1/tabNames` (`Settings.cpp:141,146`); `setTabPaths` untouched; nothing else joined the restart state (`MainWindow.cpp:1050-1060`); `MainWindow.h` unchanged; no new file. |

Must-pass firewall: Functionality and Security both PASS independently.

### AC-by-AC verification (all tested, not read off)

| AC | Verdict | Evidence |
|----|---------|----------|
| AC-001 | PASS | `tests/mainwindow.cpp:628` names the second tab "Sub" through the real user route (`nameTab`: double-click on the pane's `QTabBar` + scripted dialog, `tests/mainwindow.cpp:156-163`); after `f.window->close()` the store asserts paths `{f.a, f.b}` (`:634`) **and** names `{"", "Sub"}` (`:635`), right pane `{f.b}` / `{""}` (`:636-637`). Not a tautology: the names key is written only by `closeEvent` (`MainWindow.cpp:1057-1058`), and the value flows through `renameTab`'s dialog trim. |
| AC-002 | PASS | `tests/mainwindow.cpp:669-691`: only `setTabPaths` written (pre-SPEC shape, `init()` cleared the store at `:238`), fresh `MainWindow` asserts derived texts "a"/"b"/"b" on both panes and all three `tabStates()` titles empty (`:684-686`). |
| AC-003 | PASS | Too-long stage `:693-707` (`{"X","Y","Z"}` → texts/titles "X","Y" at indices 0-1); too-short stage `:709-723` (`{"X"}` → text(0) "X", text(1) falls back to "b", titles "X"/empty). Both directions of the zip rule asserted. The "third name dropped" clause is only implicit — see F1. |
| AC-004 | PASS | The restart probe of `tabsAndDividerAreSavedOnClosing` reads a **second** window built on the closed store and asserts `bar->tabText(0)=="a"` (derived, not empty) and `tabText(1)=="Sub"` (`:663-667`). |
| AC-005 | PASS | The same probe asserts `next.leftPane()->directory() == f.b` — the pane's last tab, since `addTab` leaves each new tab current (`PaneWidget.cpp:687`) and the restore adds nothing that changes it (`MainWindow.cpp:162-176`). Asserted at `:659` (right pane too, `:660`). |
| AC-006 | PASS | `tests/panewidget.cpp:1410-1435`: fixture pane starts with one tab (`:96`), test adds one → two tabs; `setTabTitle(1,"Cellar")` asserts bar text **and** stored title; `setTabTitle(1,"")` asserts fallback to "b" and empty stored title; `setTabTitle(-1,…)`/`(99,…)` assert size 2 and both titles unchanged. |
| AC-007 | PASS | `tests/mainwindow.cpp:725-735`: name `a, b = c` via `nameTab`, `close()`, `Settings::values().sync()`, then `QSettings onDisk(Settings::values().fileName(), QSettings::IniFormat)` reads `panes/0/tabNames` → `{"", "a, b = c"}`; a fresh `MainWindow` shows the text exactly. The AC's stated method (sync + fresh QSettings over the same file) is implemented exactly — with one in-process caveat, see F2. The restart-lands-on-last-tab requirement is asserted (AC-005), not assumed. |

### Findings

No critical findings. No warning-severity findings. Two suggestions:

- **F1** `[suggestion]` `[optional]` `tests/mainwindow.cpp:693-707` —
  **What**: AC-003's "the third name is dropped" is only implicit. The
  too-long stage asserts texts and titles at indices 0 and 1 but never
  asserts `tabStates().size() == 2`; a regression that materialised a
  third tab from a stray name would still pass every assertion in the
  stage (the tab count is structurally safe today because the restore
  loop iterates the paths list alone, `MainWindow.cpp:165-171`).
  **Evidence**: no `QCOMPARE(next.leftPane()->tabStates().size(), …)`
  anywhere in the function. **Fix**: add
  `QCOMPARE(next.leftPane()->tabStates().size(), 2);` in the too-long
  stage (and optionally the too-short stage).
- **F2** `[suggestion]` `[optional]` `tests/mainwindow.cpp:730-732` —
  **What**: AC-007's "fresh `QSettings` over the same file" shares
  Qt's per-process `QConfFile` cache with the static
  `Settings::values()` object (both resolve to the same canonical file
  path), so the read after `sync()` can be served from the
  already-parsed in-memory map rather than a re-parse of the escaped
  INI text; the escape-decode path is therefore exercised fully only
  across processes. **Evidence**: `values()` is a `static QSettings`
  (`Settings.cpp:47-49`) redirected by `storeIn` (`:39-45`); the test
  constructs `QSettings(values().fileName(), IniFormat)` — same path,
  same cache entry. **Why not a defect**: this is exactly the method
  AC-007 itself pins, and the identical pattern is the accepted
  SPEC-WORK-001 precedent
  (`aWorkspaceRoundTripsFoldersWhoseNamesTheSettingsEscapes`); the
  write side (real INI serialisation of `,` and `=`) genuinely runs in
  `sync()`. **Fix, if a true disk proof is ever wanted**: read the raw
  file with `QFile` and compare the escaped line, or verify from a
  fresh process.

### Correctness beyond the tests (checked, no findings)

- **Write-side index alignment** (`MainWindow.cpp:1054-1058`):
  `m_left->tabPaths()` and `m_left->tabStates()` both derive from the
  same private `m_tabList` synchronously (`PaneWidget.cpp:422-440`);
  the four writes run in one event-loop turn with no queued events
  between them, so the two lists cannot drift — a tab closed "between
  the two reads" is impossible. An empty name is a real list element
  (round-tripped by AC-007); a whitespace-only name cannot arise
  through the UI because `renameTab` trims before delegating
  (`PaneWidget.cpp:796`), and a hand-edited whitespace name is the
  user's own file (plan H-2; plan §O pins "stored as given, the caller
  trims" as deliberate).
- **Read-side zip** (`MainWindow.cpp:162-176`): names read once per
  pane before the loop; the running index counts `addTab` calls
  one-for-one; the `index < names.size()` clamp covers short and long
  lists; a pane falling back to home (`startFolders`, `:64-71`) simply
  reads as unnamed. No out-of-step path found.
- **`setTabTitle`** (`PaneWidget.cpp:802-810`): bounds-checked silent
  return identical to `renameTab`'s guard; stores as given; text via
  `tabTitle(index)` so an empty title re-derives the folder/volume
  name; tooltip deliberately untouched (stays the path — same as the
  pre-SPEC rename behaviour, per plan §E); emits `stateChanged()` —
  byte-equivalent to the old `renameTab` tail it replaced.
- **`renameTab` delegation** (`PaneWidget.cpp:781-797`): compared
  against `git show 127ae9a:src/panels/PaneWidget.cpp` — the ask and
  the `title->trimmed()` stay; the tail (store → `setTabText` →
  `emit stateChanged()`) is the same three operations in the same
  order. Behaviour identical.
- **Lambdas/captures**: the diff adds no `connect`, no lambda, no
  captured local; the restore loop is plain constructor code holding
  `leftNames`/`rightNames` by value. The one `stateChanged` consumer
  is the pre-existing `refreshActions` connect (`MainWindow.cpp:201`);
  the extra emissions at start are plan H-5's documented, accepted
  chatter.

### Consistency with the plan's decisions

Every plan §B-§E decision is honoured: the sibling key
`panes/<n>/tabNames` (`Settings.cpp:141,146`); `panes/<n>/tabs` key,
shape and writer untouched (`Settings.cpp:129-132`); nothing else
joined the restart state (the `closeEvent` delta is exactly the two
`setTabNames` lines, `MainWindow.cpp:1057-1058`); no new file, no
`CMakeLists.txt`/`resources`/`main.cpp`/`README.md` change (README and
`.moai/project/structure.md` are the sync phase's, per plan §F/§K);
the restore goes through `addTab` + `setTabTitle`, `setTabStates` off
the restart path; the last-tab rule holds by construction; the
`Settings.h` comment (`:66-67`) is plan §C's verbatim; `tabNamesOf`
(`MainWindow.cpp:105-115`) sits beside the WORK-001 converters in the
same shape. Divergences: **none**. Only line-number drift of the §M
tag citations (CLIP-001 tags now `:242`/`:247`) — harmless.

### MX tags (plan §M)

- New: `Settings.cpp:134` `@MX:ANCHOR: [SPEC-SESS-001]` — true (the
  pair below it is the only writer of `tabNames`; the layout and
  mismatch rule are as stated). `PaneWidget.cpp:799` `@MX:NOTE:
  [SPEC-SESS-001]` — true (non-asking setter; `renameTab` delegates).
- Existing: WORK-001's `Settings.cpp:179,204`, CLIP-001's
  `MainWindow.cpp:242,247`, PaneWidget `[AUTO]` tags `:86,:106,:200`
  and `:1209-1211,:1339-1340`, WORK-001's `:738` — all untouched by
  the diff and still true as written.

### Recommendations

- Optionally apply F1 (one-line assertion) in a follow-up; it is not
  blocking. F2 is documentation-grade only; no action required for
  this SPEC.

Verdict authority: sync-auditor. Fix routing: none required; F1/F2 are
optional.
