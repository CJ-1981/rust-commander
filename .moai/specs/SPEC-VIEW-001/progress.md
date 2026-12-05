# SPEC-VIEW-001 — Progress

## Plan-phase record

- **Tier:** M. **Route:** A (main-direct). **Mode:** tdd (RED -> GREEN ->
  REFACTOR, requirement by requirement).
- **Interview:** skipped. The owner's decisions were given as binding:
  a hand-written `QSyntaxHighlighter` subclass with ordered regular
  expressions; no new dependency (KSyntaxHighlighting declined); all
  three language groups. No open question needed an interview.
- **Design:** skipped (no new screen; text colors that follow the
  existing schemes).
- **Worktree / branch:** none created. Plan runs in the main checkout per
  the worktree rule (plan phase must execute in the main checkout).
- **Phase 1 — SKIP.** No worktree, no branch.
- **Working tree (not clean):** HEAD `ab70298` with the uncommitted
  changes of `SPEC-CLIP-001` on top (13 modified files, several
  untracked). The run phase starts from this tree and must leave the
  clipboard work as it finds it; `CMakeLists.txt` gets two added lines
  only (`plan.md` §E).
- **Phase 4 mode selection — solo (`serial`).** One implementer: theme
  -> highlighter -> viewer depend on each other. Recommended invocation:
  `/moai run SPEC-VIEW-001 --solo`.
- **Line numbers:** verified by reading each cited line in the working
  tree of 2026-11-29. Where the brief and the code disagreed, the code
  won: `research.md` §8 (`solarized-dark` is a dark scheme too;
  `kSniffBytes` is not a read limit).
- **Probe:** none in the plan phase. The Qt facts are taken from the Qt
  documentation; what has to be confirmed first in the run phase is
  listed in `research.md` §9 (M0 in `plan.md` §F).

## Plan-phase checklist

- [x] Template read in full (`SPEC-CLIP-001`: six files).
- [x] Code read: `ViewerWindow.{h,cpp}`, `Theme.{h,cpp}`, `tests/viewer.cpp`,
  `CMakeLists.txt`, `README.md:85`.
- [x] `research.md` written, with file:line and a confidence/gaps section.
- [x] `spec.md`: 13 frontmatter fields, HISTORY, §A-§H, GEARS notation.
- [x] `plan.md`: decisions, file-by-file list, milestones, test plan,
  risks, MX targets.
- [x] `acceptance.md`: AC matrix, edge cases, severity, traceability.
- [x] `spec-compact.md`.
- [x] `progress.md` (this file).
- [x] No file outside `.moai/specs/SPEC-VIEW-001/` touched; no build, no
  state-changing git command.
- [x] Independent plan review (plan-auditor): iteration 1 returned NEEDS
  REVISION; every finding was applied in place. A second review pass was
  not run; the orchestrator checked the revisions by spot check.

## §E.1 Plan-phase Audit-Ready Signal

- Artifact set: spec.md, plan.md, acceptance.md, research.md,
  spec-compact.md, progress.md.
- SPEC ID check: `SPEC-VIEW-001` (directory `.moai/specs/SPEC-VIEW-001/`,
  unique; not verified with the `moai` tool in this task).
- Requirements: 12 (REQ-VIEW-001..012); ceiling 16 for Tier M.
- Acceptance criteria: 14 (+3 edge cases: AC-005a, AC-006a, AC-009a);
  ceiling 16.
- `[NEEDS CLARIFICATION]` markers: none.
- Audit: iteration 1 returned NEEDS REVISION; all findings (B-1..B-2,
  S-1..S-9, N-1..N-8) applied. Iteration 2 not run; the orchestrator
  spot-checked the revised files (no leftover markers, one language count,
  REQ-VIEW-003/006/007 consistent with `acceptance.md`).
- plan_complete_at: 2026-11-29T19:07:46Z
- plan_status: audit-ready

## §E.2 Run-phase Evidence

Run phase started 2026-12-05, worktree
`/Users/chimin/Documents/script/rust-commander-spec-view-001`, branch
`WT-view-highlight`, clean tree (the clipboard work of SPEC-CLIP-001 is
committed here, unlike at plan time). Baseline measured before any
change: `cmake --build build` exit 0; `test_viewer` `Totals: 11 passed,
0 failed` (the plan was written against 9); full `ctest` 17/17 planned
re-run in M5.

**M0 probe** (Qt 6.10.3, `QT_QPA_PLATFORM=offscreen`, throw-away program
under `$TMPDIR/view-probe`, built with the same
`CMAKE_PREFIX_PATH=/Users/chimin/Qt/6.10.3/macos`; deleted afterwards).

- (a) After `rehighlight()`, `block.layout()->formats()` shows the
  ranges set by `highlightBlock` with no window shown: line 0 had 1
  range, color `#c678dd`, 0..11. Line 1 colored too; `userState()` (7)
  is stored and readable.
- (b) A plain document shows 0 formats on every block, before and after
  `processEvents()`. No foreign ranges; the helpers can count all
  ranges.
- (c) `rehighlight()` is synchronous: formats are there immediately,
  without `processEvents()`. The attach-triggered initial pass is
  deferred: right after attach without events, 0 formats; after
  `processEvents()`, 1. Direct tests call `rehighlight()`; the viewer
  tests wait with `QTRY_*` / `processEvents()`.
- (d) Neither the attach nor the first highlight pass sets the
  document's modified flag (0 in every case: after attach, after
  `rehighlight()`, after events, after the deferred initial pass).
- (e) `document->findChildren<QSyntaxHighlighter *>()` finds a
  subclass that declares no `Q_OBJECT` of its own (count 1, ours among
  them), through the base class. No fallback counting needed; the
  `Highlighter` class needs no `Q_OBJECT` macro.

**Audit fixes applied before coding** (settled in the run brief): S2
(Qt GUI wording in spec.md §B and research.md §4/§6), S3 (AC-009a named
as shell lines: a lone `\` at the end and an odd number of `"`), N1
(findChildren question added to plan.md M0), N2 (the "second attach
replaces the first" sentence reworded), N3 (plan.md §I now states the
real accepted miss: the comment marker takes the positions first), N4
(research.md §9 and acceptance.md §D.4 distinguish the synchronous
`rehighlight()` from the zero-timer initial pass), N6 (`Theme.h:3`,
`Theme.cpp:64`), N7 (13 frontmatter fields).

**M1 — `Theme::syntaxColors()`** (AC-007, AC-008).

- RED 1 (compile): `lightAndDarkGiveDifferentSyntaxColors` +
  `syntaxColorsAreReadableOnEveryScheme` written first;
  `cmake --build build` fails: `error: no type named 'SyntaxColors' in
  namespace 'Theme'` / `no member named 'syntaxColors' in namespace
  'Theme'` (tests/viewer.cpp:295..313).
- GREEN: `SyntaxColors` in `Theme.h`, `syntaxFor(bool dark)` +
  `syntaxColors()` in `Theme.cpp`, per plan §D. Test run: `Totals: 13
  passed, 0 failed` (11 + 2). The contrast test passes as planned for
  all nine schemes (tightest figures as audited: solarized-light
  number 4.51:1, string 4.75:1); no color had to change.

**M2 — `Highlighter`, resolution, simple rules** (AC-003, AC-004's
negative part, AC-006 + AC-006a).

- RED 1 (compile): the three tests written first; build fails:
  `fatal error: 'viewer/Highlighter.h' file not found`.
- RED 2 (assertions): `Highlighter.{h,cpp}` added with empty bodies
  (`languageFor` returns `nullptr`, `highlightBlock` a no-op) and the
  two CMake lines. Run: `Totals: 14 passed, 2 failed` —
  `aKeywordInsideAStringStaysAString` fails at `'cpp != nullptr'
  returned FALSE` (clean assertion, no crash) and
  `everyKnownTypeResolvesToItsLanguage` fails at `'language != nullptr'
  returned FALSE. (a.c)`; `anUnknownTypeHasNoColoredRanges` passes
  before the wiring, as the plan said it would.
- GREEN: the language table (14 groups) and the occupancy
  `highlightBlock`. Test run: `Totals: 16 passed, 0 failed`. Full
  suite: `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure
  --timeout 120` — `100% tests passed, 0 tests failed out of 17`.
  (Note: the run brief expected M2 to end at 15 passed, but M2 adds
  three named slots on top of M1's 13; the milestone is fully green.)
- One implementation slip caught by the build: `quotedStrings()` (a
  whole `QList<Rule>`) cannot be an element of a braced rule list; it
  became four per-rule helpers. Two lookahead patterns briefly carried
  an extra `)` from the raw-string terminator; fixed before the first
  run.

**M3 — lines that span, Markdown, malformed input** (AC-002, AC-009
+ AC-009a, AC-011, AC-012, AC-013).

- RED: the five tests written first. Run: `Totals: 16 passed, 5
  failed` — all five failed with `Compared lists have different
  sizes`, the right reason: no block state, no span handling, no
  fence rule existed yet. (One compile slip on the way in: a
  `QPair<QString, QColor>` literal inside `QCOMPARE` split the macro's
  arguments; fixed with a local `using`.)
- GREEN: `Span {start, end, kind}` added to `Language` (block comment
  for C/C++, JS/TS, Rust and CSS, `"""` for Python, `<!--`/`-->` for
  HTML and XML; no other language spans), the `colorSpan` state
  machine before the rule loop (state 1 inside, 0 outside, no state
  set at all for languages without a span), and the Markdown fence
  rule. Test run: `Totals: 21 passed, 0 failed`. Full suite: `100%
  tests passed, 0 tests failed out of 17`.
- Two findings from the RED round, both test-harness facts and both
  kept out of the shipped code:
  - A bare `QTextDocument` in Qt 6.10 makes its layout only when
    `documentLayout()` is first called, and Qt emits
    `contentsChange` only when a layout exists — so the edit-driven
    rehighlight (AC-002's insert and undo) needs one
    `doc.documentLayout()` in the test first. A widget's document
    always has one, so the viewer needs nothing of the sort. Verified
    against `qtextdocument_p.cpp` of Qt 6.10.3 (`finishEdit`:
    `if (lout && docChangeFrom >= 0)`), with a throw-away probe,
    deleted afterwards.
  - `QTextDocument::setPlainText` folds `\r\n` into `\n`, so the
    every-byte case of AC-009 compares the text the highlighter was
    given against the text after highlighting, not against the raw
    Latin-1 bytes.

**M4 — viewer wiring and saving** (AC-001, AC-004's positive
assertion, AC-005 + AC-005a, AC-010, AC-012's wiring, AC-014).

- RED: the four tests written first, plus AC-004's positive assertion
  folded into `anUnknownTypeHasNoColoredRanges` (so the end total is
  exactly 25). Run: `Totals: 21 passed, 4 failed` — the four timed out
  in their `QTRY_VERIFY` on colored ranges (no wiring yet), and
  `aFileThatIsNotTextGetsNoHighlighter` passed before the wiring, as
  the plan said it would.
- GREEN: one include and one guarded call in the `ViewerWindow`
  constructor, inside `if (m_isText)`, after the `\r\n` sniff and
  before `document()->setModified(false)` (`ViewerWindow.cpp` gained 5
  lines, none removed; `save()` untouched; `ViewerWindow.h` untouched).
  The README's F3/F4 bullet gained the planned sentence. Two test bugs
  of mine were fixed on the way: three tests opened the Fixture's
  `notes.txt` (an unknown type) where the ACs say `code.cpp` /
  `big.cpp` / `code.cpp`, and the expected bytes of the position-5
  insert were miscounted (a Qt cursor position 5 sits between the 5th
  and 6th characters, so `int a;` becomes `int ax;`). Test run:
  `Totals: 25 passed, 0 failed`.
- AC-014 measured: a 10,000-line `big.cpp` opens and line 0 is colored
  in **70 ms** (also logged by the test itself with `qInfo()`:
  "big.cpp open and line 0 colored in 70 ms"; 71-72 ms across runs).
- H-3 measured (throw-away probe against the real `Highlighter`, 
  deleted afterwards): one **1,048,635-character minified-JS line**
  colors in **183 ms**; the same bytes spread over ~9000 lines take
  107 ms. A single very long line roughly doubles the cost of its
  bytes (one `setFormat` per match on one layout, ~100k ranges), but
  nothing backtracks without bound. No pre-filtering of rules needed;
  not a criterion.

**M5 — build and verification.** All commands from the repository root,
2026-12-05.

| # | Command | Exit | Key output |
|---|---|---|---|
| 1 | `cmake --build build` | 0 | (no work left after the M4 build; 0 warnings) |
| 2 | `QT_QPA_PLATFORM=offscreen ./build/bin/test_viewer` | 0 | `Totals: 25 passed, 0 failed, 0 skipped, 0 blacklisted, 263ms` |
| 3 | `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | 0 | `100% tests passed, 0 tests failed out of 17` |
| 4 | `git status --porcelain` / `git diff --stat` | 0 | only the §J files plus the five SPEC documents; `.moai/state/config-cache.json` (runtime telemetry) left uncommitted |
| 5 | `git diff -- CMakeLists.txt \| grep '^-[^-]'` | grep exit 1, no output | no removed line; the diff holds exactly the two added lines |
| 6 | `git diff -- src/viewer/ViewerWindow.cpp \| grep '^-[^-]'` | grep exit 1, no output | no removed line |
| 7 | `! git diff -- src/viewer/ViewerWindow.cpp \| grep -q 'save()'` | 0 | `save()` untouched |
| 8 | — | — | open time of the 10,000-line file: 70 ms (above) |

Commits on `WT-view-highlight` (by path, nothing under `.moai/state/`):
M1+M2 `8c97427`, M3 `f0e8ac8`, M4+M5 the commit after this record.

## §E.3 Run-phase Audit-Ready Signal

- Artifact set at run end: the six files of `.moai/specs/SPEC-VIEW-001/`
  (this run edited spec.md, acceptance.md, research.md, plan.md and
  progress.md in place, per the settled audit fixes and the run brief).
- SPEC ID check: `SPEC-VIEW-001`, unchanged.
- Requirements: 12, unchanged; acceptance criteria: 14 + 3 edge cases,
  unchanged. No `[NEEDS CLARIFICATION]` markers introduced.
- Status: every AC ran and passed (`test_viewer` 25 passed, 0 failed,
  offscreen, 2026-12-05); the status columns of spec.md §F read `pass`.
- Quality gate: build exit 0; no lint/format toolchain in this
  repository; full suite 17/17 (`RC_TEST_TRASH=1 ctest ... --timeout
  120`). Scope: `git diff --name-only -- src tests CMakeLists.txt
  README.md` lists only the files of plan.md §J (`Highlighter.{h,cpp}`
  added; `CMakeLists.txt` +2 lines; `Theme.{h,cpp}`, `ViewerWindow.cpp`,
  `tests/viewer.cpp`, `README.md` modified). `save()`, `decode()` and
  the non-text branch are untouched (verified by grep, M5 #6-#7).
- Deviations from the plan, all recorded in §E.2: totals re-based on 11
  pre-existing slots (13/16/21/25, not the 11/14/19/23 the plan wrote
  against 9); AC-004's positive assertion written in M4 per the settled
  correction; the clipboard-checksum steps of M1/M5 dropped (the work
  is committed in this worktree, nothing to protect); one extra M0
  finding (edit-driven rehighlights need the document's layout —
  a bare test document must ask for it once; a widget's document
  always has one).
- Measured figures for the review: AC-014 open+color of 10,000 lines
  70 ms; H-3 one 1 MB line 183 ms (same bytes over ~9000 lines:
  107 ms).
- run_complete_at: 2026-12-05
- run_status: audit-ready

## §E.4 Sync-phase Audit-Ready Signal

- Sync audit: **PASS WITH NOTES** (Functionality 9, Security 10, Craft 9,
  Consistency 9). Two findings were fixed in the last run commit
  (`ac90311`): the YAML rules now keep a key that reads like a boolean a
  key, and an unclosed single quote in HTML and XML ends at its line.
  The notes stand as recorded: Markdown `_emphasis_` markers stay plain
  (the rule colors the markers, not the text between); two tests drive
  the event loop with `processEvents()` where a `QTRY_*` macro would
  read more naturally; the plain string rule `"[^"\n]*"` is inlined in
  the table instead of built by a helper.
- Project documents updated on this commit, read in full first:
  `product.md` (the viewer bullet names the highlighter and its limits),
  `structure.md` (the `src/viewer` tree line, the `Highlighter` module
  entry, the include rows that gained `viewer/Highlighter.h`, the
  `Theme` role row, the test-coverage sentence — `Theme` now has test
  coverage through `tests/viewer.cpp`), `tech.md` (the test-count line
  re-measured, one design-decision sentence on the rule-based
  `QSyntaxHighlighter`; the Qt-modules table is unchanged,
  `QSyntaxHighlighter` adds no module to the link line). Codemaps:
  only the statements this SPEC made untrue about the viewer
  (`overview.md` module contents, viewer edges and the size row;
  `dependencies.md` viewer cells and rows; `entry-points.md` the
  `viewer` row — `QTEST_MAIN` line 809, 23 declared slots). The other
  stale codemap figures (16 test programs, total 236, the `panewidget`
  note) predate this SPEC and are left for a codemap refresh.
- `acceptance.md`: AC-007's scenario reworded to what the test does
  (it compares `Theme::syntaxColors()` across all nine schemes, it does
  not build two highlighters); the criterion's meaning is unchanged.
  `spec.md`: status `completed`, `updated` 2026-12-05, one HISTORY row;
  the AC table already read `pass` for every criterion.
- Final verification, re-measured in the sync phase, 2026-12-05 (all
  from the repository root):

| Command | Exit | Key output |
|---|---|---|
| `cmake --build build` | 0 | `ninja: no work to do.` |
| `QT_QPA_PLATFORM=offscreen ./build/bin/test_viewer` | 0 | `Totals: 25 passed, 0 failed, 0 skipped, 0 blacklisted, 276ms` |
| `RC_TEST_TRASH=1 ctest --test-dir build --timeout 120` | 0 | `100% tests passed, 0 tests failed out of 17` (19.55 s) |

- Counts re-measured from this branch: 17 test programs (`APP_TESTS`,
  17 `test_<name>` executables); 269 declared test functions, all
  registered slots (the 17 binaries run offscreen sum to 303, each
  program adding the two implicit `initTestCase`/`cleanupTestCase`
  entries; `test_viewer` holds 23 declared slots and reports 25);
  `tests/*.cpp` 10,137 lines, `tests/helpers.h` unchanged at 125.
  Every one of the 17 binaries was also run by hand, offscreen with
  `RC_TEST_TRASH=1`: 0 failed, 0 skipped in each.
- sync_commit_sha: <filled by the orchestrator after the commit>
- sync_complete_at: 2026-12-05
- sync_status: audit-ready

## Plan audit

- plan-audit iteration 1: NEEDS REVISION — revised in place (settled
  decisions: fenced code interior plain; Makefile stays in the shell
  entry; an unclosed quote ends at its line).
- plan-audit iteration 2: not run (revisions spot-checked by the orchestrator)
- Phase 12 (GitHub issue): skipped, no `--issue` flag
- Phase 13 (git): late-branch, no branch created, nothing pushed
- Phase 14 (MX tags): standard plan in plan.md §K
