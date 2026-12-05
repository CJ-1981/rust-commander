# SPEC Review Report: SPEC-OPS-001

Iteration: 1/3
Verdict: FAIL
Score: 0.81

Tier S (frontmatter `tier: S`, spec.md:14); PASS threshold 0.75 (spec-workflow.md §140). The verdict FAILs on blocking-class internal-consistency defects (M6), not on the score or the must-pass firewall: all seven must-pass items pass and 0.81 ≥ 0.75, but five blocking defects (D1–D5) would mechanically break the run phase's own verification gate and must be fixed before this verdict stands. Iteration 2 re-audits the D1–D5 delta only. No author reasoning was passed in; nothing to ignore per M1.

## Must-Pass Results

- [PASS] MP-1 REQ number consistency: REQ-OPS-001..010 at spec.md:83-92, sequential, no gaps, no duplicates, consistent `REQ-OPS-0NN` padding.
- [PASS] MP-2 EARS/GEARS format compliance (judged against the REQUIREMENT layer, spec.md §C only — ACs graded under Group 4): all 10 REQs match a GEARS pattern. REQ-OPS-001/003/004/005/006/007/008/010 are Event-driven ("When …, the `OperationRunner` shall …"); REQ-OPS-002/009 are State-driven ("While a job is held, … shall …"). No informal "should/may" in any REQ.
- [PASS] MP-3 YAML frontmatter validity: all 12 canonical fields present at spec.md:2-14 — `id` SPEC-OPS-001 (matches `^SPEC-[A-Z][A-Z0-9]+-[0-9]{3}$`), `title` quoted, `version` "0.1.0" quoted semver, `status: draft` (valid enum), `created`/`updated` 2026-12-05 ISO, `author`, `priority: P1`, `phase: "v0.3.1 target"` (release label; not a prohibited stage name), `module`, `lifecycle: spec-anchored`, `tags` comma-separated string. No snake_case aliases (`created_at`/`updated_at`/`labels`/`spec_id` absent). `tier: S` is the documented optional field.
- [N/A] MP-4 Section 22 language neutrality: single-language SPEC (C++/Qt project, src/ops); auto-passes.
- [PASS] MP-5 D7 cross-SPEC reconciliation: body references only SPEC-CLIP-001 (spec.md:157); it exists at `.moai/specs/SPEC-CLIP-001/spec.md` with `status: draft` — no retired/superseded/archived reference, no BLOCKING. Its §D (lines 98-103) confirms the "froze OperationRunner" claim.
- [PASS] MP-6 D8 cross-platform discipline: `grep -c syscall` = 0 in spec.md and plan.md; auto-PASS.
- [PASS] MP-7 clarification gate: `grep -n "NEEDS CLARIFICATION"` over plan.md → no match; research.md absent at Tier S (N/A per MP-4 precedent). The single grep hit in progress.md:48 is the audit-signal sentence reporting "none", not a marker.

## Category Scores (0.0-1.0, rubric-anchored)

| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 0.75 | "Minor ambiguity in one or two requirements" | AC-003 sequencing ambiguity (plan.md:123-127); spec.md:100-101 "The GUI thread never waits for the worker" contradicts the destructor path the same document endorses (AC-009, plan.md:145-148) |
| Completeness | 1.00 | All required sections present, frontmatter complete | HISTORY spec.md:19-23; WHY/WHAT §A:25-55; REQUIREMENTS §C:78; ACCEPTANCE CRITERIA §F:114; three `### Out of Scope —` H3s with bullets spec.md:135/140/145; References §H:152 |
| Testability | 0.75 | "One AC is not precisely binary-testable but is measurable with minor interpretation" | AC-003 (plan.md:123-127) not executable as sequenced; expected Totals strings internally inconsistent (plan.md:165-166, 176) |
| Traceability | 0.75 | "One AC references a REQ that exists but the mapping is indirect" | AC-006's test name differs across artifacts: spec.md:126 `resumeAllLetsTheQueueRun` vs plan.md:136-137 / spec-compact.md:27 "same test" as AC-005 |

Aggregate: 0.81 (mean). PASS threshold for Tier S is 0.75 — met, but superseded by the blocking findings below.

## Defects Found (structured defect-list)

D1 — plan.md §E (:100), §F (:160-166), §G (:179) — Test-count arithmetic is internally inconsistent. §E and §F say **8 new slots** ("8 new slots (§F)", "RED: the eight slots") but §F defines **nine** distinct new test functions; §F's parenthetical "(18 with `RC_TEST_TRASH=1`)" only works with 9 slots (9 existing + 9 new = 18), and the expected Totals string "17 passed, 0 failed, 0 skipped (AC-011 skipped)" is impossible — a QSKIP'd test function counts in `skipped`, so the default run must print "17 passed, 0 failed, **1 skipped**". §G further expects "0 tests failed out of **18**" while the project defines **17** CTest tests (CMakeLists.txt:143-144: 16 others + operationrunner; §F itself correctly says "the other 16 programs"). Severity: major — Class: blocking. Fix: state nine slots; default Totals `17 passed, 0 failed, 1 skipped`; trash Totals `18 passed, 0 failed, 0 skipped`; §G "out of 17".

D2 — spec.md:126 vs plan.md:136-137 / spec-compact.md:27 — AC-006's test mapping conflicts across artifacts: spec.md §F names a dedicated test `resumeAllLetsTheQueueRun` (which appears nowhere in plan.md's test list), while plan.md and spec-compact.md map AC-006 to AC-005's test (`resumeUnderPauseAllReleasesTheRunningJobOnly`, "Same test"). One artifact is wrong; the run phase cannot tell which slot list to write. Severity: major — Class: blocking. Fix: pick one mapping (the plan/compact one is arithmetically coherent — see D1) and correct spec.md:126 accordingly.

D3 — spec.md §C (10 REQs) / §F (11 ACs) — Tier S budget exceeded. spec-workflow.md § SPEC Complexity Tier caps Tier S at **8 requirements and 8 acceptance criteria** ("Exceeding either ceiling is a signal to tier up or to split the SPEC, not to relax the budget"). This SPEC carries 10 REQ / 11 AC. Severity: major — Class: blocking. Fix: merge the Pause-all family (REQ-OPS-005..008 can compress to 2-3 REQs; AC-001/002 and AC-005/006 already share tests) to reach ≤8/≤8, or honestly re-tier to M (threshold 0.80; acceptance.md becomes a required artifact).

D4 — spec.md:103 ("CTest times out at 60 s per test (`CMakeLists.txt:138`)") — the constraint is mis-cited AND the mechanism is not in force. CMakeLists.txt:138 is `include(CTest)`; `set(CTEST_TEST_TIMEOUT 60)` is line 140. Worse, nothing reads that variable: there is no `CTestConfig.cmake`/`CTestCustom.cmake` in the repo (verified), no per-test `TIMEOUT` property is set (CMakeLists.txt:148-149 sets only ENVIRONMENT), and the installed CMake 3.31.6 Modules tree contains zero references to `CTEST_TEST_TIMEOUT` (verified by grep over `$(cmake --system-information)/Modules` equivalent). Plain `ctest` runs therefore have the CTest default (1500 s) per test, not 60 s. Severity: major — Class: blocking. Fix: enforce the bound properly (`set_tests_properties(... PROPERTIES TIMEOUT 60)` in the foreach at CMakeLists.txt:145-150 is outside this SPEC's three files — so instead, correct spec.md §D to describe reality, or declare the 60 s intent as something the sync phase must add) and cite :140, not :138.

D5 — plan.md:123-127 (AC-003) — the criterion is not executable as sequenced. It calls `pause()` "at once" (before the window exists — the window is only created in `showProgress` from the worker's first tick, plan.md:66-77) and then asserts "before the pause the two buttons read 'Pause' and 'Pause all'". After an immediate pause, `updateProgress` derives button texts from `isPaused()` (plan.md:97-98), so the window can only ever be observed with "Resume" already showing; the pre-pause assertion is unobservable. Severity: major — Class: blocking. Fix: split AC-003: (i) for REQ-OPS-002's at-once show, pause at once and assert window found within 400 ms with label starting "Paused" and buttons "Resume"/"Pause all"; (ii) for the button-text flip, run a copy to its window unheld, assert "Pause"/"Pause all", then pause and assert "Resume", then `pauseAll()` and assert "Resume all".

D6 — plan.md:6 ("HEAD `8d739e5`, clean") and progress.md:26-27, 36-37 — stale baseline. Actual HEAD is `08568c6` ("SPEC-PATH-001: run-phase evidence…"), which landed after this plan was written; the working tree also carries untracked SPEC folders. The three target files' line numbers were re-verified against the current tree and all remain accurate (see citation table), so the damage is contained. Severity: minor — Class: blocking (one-line fix before run). Fix: update the baseline note to the commit the run phase will actually start from; plan.md H-7 (re-read before each edit) stays.

D7 — spec.md:100-101 (§D "The GUI thread never waits for the worker") — contradicts the document's own intended destructor behavior: the destructor runs on the GUI thread and calls `m_watcher->waitForFinished()` (OperationRunner.cpp:97-99), and AC-009 (plan.md:145-148) explicitly allows up to 5 s of that. Severity: minor — Class: optional. Fix: reword to "The GUI thread never waits for the worker while a job runs; only closing the app does, and that must end without hanging (AC-009)."

D8 — spec.md:67-69 and plan.md:20-21 — citation range imprecision (claims themselves verified TRUE): (a) `src/ops/FileOps.cpp:343-360` covers only the per-chunk tick (:355); the "after every entry" ticks are at :396, :423, :455, :473, :507, :624, :641, outside the cited range. (b) `Bridge::tick` spans OperationRunner.cpp:36-65, not 36-63. Severity: minor — Class: optional. Fix: widen the ranges or cite the per-entry tick site (e.g., FileOps.cpp:396).

D9 — spec.md:84 (REQ-OPS-002 "the bar shall not move") — no AC verifies the bar's value stability while held; AC-003 checks label and buttons only. Severity: minor — Class: optional. Fix: extend AC-003 with "and the bar's value does not change while held".

D10 — plan.md §C — residual state note: after a stop-while-held with an empty queue, `m_held` stays true until the next `run()` resets it, so `isPaused()` reports true while idle. No REQ is violated (the window is gone) and no AC exercises it, but the implementer should know `resume()`/job-end do not clear `m_held`. Severity: minor — Class: optional. Fix: one sentence in §C, or accept as documented behavior of the `run()` reset.

D11 — .moai/plans/roadmap.md:33 — the In-progress row for OPS-001 still says "no SPEC folder yet"; the folder now exists. Process note, not a SPEC defect. Severity: minor — Class: optional. Fix: refresh the row when committing the plan-phase artifacts.

## Citation Check Table

Every file:line citation in spec.md and plan.md, checked against the working tree at HEAD `08568c6`:

| Cited as | Where | Claim | Result |
|---|---|---|---|
| `src/ops/OperationRunner.cpp:222-237` | spec.md §B; plan.md §A/§E | `showProgress` makes the QProgressDialog per job | CONFIRMED (signature :222, closes :237) |
| `src/ops/FileOps.h:31-38` | spec.md §B | `Progress::tick(done, total, current)`, `false` stops | CONFIRMED (class :31-:38, `tick` :37) |
| `src/ops/FileOps.cpp:211` | spec.md §B; plan.md §B | `Engine::begin` reports before anything is done | CONFIRMED (`return tick({}, error);` at :211) |
| `src/ops/FileOps.cpp:343-360` | spec.md §B | reports after every entry AND every 1 MiB > 8 MiB | PARTIAL — range shows the per-chunk tick (:355); per-entry ticks at :396/:423/:455/:473/:507/:624/:641 are outside it. Claim true (kChunkSize = 1 MiB, kFastCopyLimit = 8 MiB at :21-22); range too narrow. See D8 |
| `src/ops/OperationRunner.h:80-84` | spec.md §B; plan.md §B/§E | `m_mutex` group guards only the overwrite answer | CONFIRMED (:80-:84 `m_mutex`…`m_answer`) |
| `src/ops/FileOps.h:71-72` | spec.md §B | `trash` takes no `Progress` | CONFIRMED |
| `CMakeLists.txt:138` | spec.md §D | "CTest times out at 60 s per test" | WRONG — :138 is `include(CTest)`; the set is :140, and the mechanism is ineffective (no reader of `CTEST_TEST_TIMEOUT` exists in the repo or in CMake 3.31.6 Modules). See D4 |
| HEAD `8d739e5` | plan.md:6; progress.md:26,36 | baseline commit, clean | STALE — commit exists in history but HEAD is now `08568c6`. See D6 |
| `src/ops/OperationRunner.cpp:36-63` | plan.md §B | top of `Bridge::tick`, before first cancel check | IMPRECISE — `tick` spans :36-65 (:64 final return, :65 close). Content claimed is within the range. See D8 |
| `.cpp:17-18` | plan.md §B | 400 ms show delay, 80 ms throttle | CONFIRMED (`kShowProgressAfter` :17, `kUpdateProgressEvery` :18) |
| `.cpp:86-100` | plan.md §B/§E | destructor sets `m_closing` and `m_cancelled` | CONFIRMED (sets at :90-91, notifies :96, waits :97-99) |
| `.h:80-84` | plan.md §B/§E | overwrite-answer mutex group | CONFIRMED |
| `src/ops/FileOps.cpp:211` | plan.md §B | first report before work | CONFIRMED |
| `.cpp:234` | plan.md §D | `canceled` → `cancel` connection | CONFIRMED |
| `src/ops/FileOps.cpp:356-358` | plan.md §D | partial file removed by FileOps | CONFIRMED (`target.close(); fs::remove(to, ec);` :356-357) |
| `src/ops/OperationRunner.h:42` | plan.md §E | `void cancel();` | CONFIRMED |
| `src/ops/OperationRunner.h:73` | plan.md §E | `QProgressDialog *m_progress` | CONFIRMED |
| `.cpp:36-38` | plan.md §E | tick starts with the cancel check | CONFIRMED (`if (m_runner->m_cancelled.load())` :38) |
| `.cpp:154-156` | plan.md §E/§C | `run()` resets `m_cancelled` | CONFIRMED (`m_cancelled = false;` :156) |
| `.cpp:161-179` | plan.md §E | watcher `finished` handler | CONFIRMED |
| `.cpp:176-178` | plan.md §C | queue-empty / chain-to-next site | CONFIRMED (`if (!m_queue.isEmpty()) run(m_queue.takeFirst());`) |
| `.cpp:239-247` | plan.md §D/§E | `updateProgress` | CONFIRMED |
| `tests/operationrunner.cpp:96-108` | plan.md §E | 9 slots | CONFIRMED (6 + 3 review slots) |
| `tests/operationrunner.cpp:52-89` | plan.md §F | Fixture (temp dir, widget, ScriptedDialogs, runner) | CONFIRMED |
| `tests/operationrunner.cpp:185-196` | plan.md §F (AC-008 pattern) | 5 ms QTimer heartbeat on GUI thread | CONFIRMED (`heartbeat.start(5)` :188) |
| `tests/operationrunner.cpp:151-168` | plan.md §F (AC-009 pattern) | `reviewGoesAwayWhileBusy` delete-timing pattern | CONFIRMED |
| `tests/fileops.cpp:412-413` | plan.md §F (AC-011) | RC_TEST_TRASH gate with QSKIP | CONFIRMED (:412 `if`, :413 `QSKIP`) |

Non-citation factual claims verified along the way: tools (src/tools) contain no OperationRunner references (grep clean); the runner is parented to MainWindow (`new OperationRunner(*m_dialogs, this)`, MainWindow.cpp:84), which supports REQ-OPS-009's close-path claim; the trash job lambda ignores progress (OperationRunner.cpp:134-135); no pause/resume exists today.

## Answers to Probes

**(a) Deadlock-freedom of the pause wait — YES, high confidence (static analysis; no runtime verification possible under the audit's read-only constraints).**
- Hold wait: dedicated `m_holdMutex` + `m_released` CV with a predicate over `m_held` and the atomics `m_cancelled`/`m_closing`; the worker holds no other lock when entering `Bridge::tick` (the overwrite handshake's `m_mutex` unique_lock is destroyed at askOnGuiThread return, OperationRunner.cpp:217-219). No thread ever holds `m_mutex` and `m_holdMutex` together → no lock-order cycle.
- Destructor: sets `m_closing`/`m_cancelled` (:90-91) before `m_answerGiven.notify_all()` (:96), then the proposed `m_released.notify_all()` under `m_holdMutex`, then `m_watcher->waitForFinished()` (:97-99). If the worker is already waiting, notify wakes it; if it has not yet reached the wait, the predicate check on entry sees `m_closing` and returns immediately (CV predicate pattern) → `holdIfHeld()` returns false → job aborts → future finishes → destructor proceeds. No hang.
- Overwrite handshake: a pause requested while a question is up cannot interleave with the ask wait (single worker thread — ask happens between ticks); after the answer, the next tick applies the hold (AC-010). Conversely the GUI thread's `pause()` only briefly takes `m_holdMutex` (held by the worker only momentarily outside the wait, which releases it). GUI thread never blocks on the worker except the destructor path, which AC-009 bounds.
- Residual unverified: the queued "held" update uses a context-object invokeMethod, so post-destruction delivery is dropped — but this depends on the (not yet written) implementation matching the plan; and AC-009's 5 s bound is itself untested today (only planned).

**(b) Inserting two buttons into the QProgressDialog layout above Stop — SOUND per Qt API knowledge, with one unverified link.** What I can establish: QProgressDialog constructs its own layout as a `QBoxLayout` (`QBoxLayout::TopToBottom`) holding label, bar, and — as the LAST item of the top-level box — a nested `RightToLeft` box that contains the cancel button (qtbase `qprogressdialog.cpp`; stable from Qt 4 through Qt 6.x). Consequently `qobject_cast<QBoxLayout *>(m_progress->layout())` succeeds and `insertWidget(layout->count() - 1, button)` inserts the buttons immediately before that nested row, i.e., visually above Stop. `count()-1` arithmetic is right because the nested layout is one item. The plan's approach is coherent, and it correctly self-flags as the one unverified item (§E, H-2) with a `addWidget` fallback. What remains unverified: the exact Qt 6.10 sources are not on this machine (binary-only install; no qprogressdialog.cpp found), and no build/run is permitted — so the cast success and the visual placement stay unverified until M1's first check or the human look at a real window (progress.md §E.3). Confidence: medium-high on the API facts, zero on this exact Qt build.

**(c) Two-flag model vs REQ-OPS-005..008 — CONSISTENT, no unreachable or stuck state.** Mapping: Pause all = `held := true, holdAll := true` (REQ-005); Resume = `held := false` only, so under hold-all the next job starts held via the `run()` reset (REQ-006); Resume all = both cleared (REQ-007); job-end with empty queue clears `holdAll` (REQ-008). Enumerated paths: hold-all on + queue continues → next job held with a window shown at once (Decision 1 step 1), so a release button always exists; hold-all on + queue drains → cleared, satisfying REQ-008 and AC-007; a "do not start next" flag was correctly rejected (it would strand the queue windowless after a Stop). A trash job while hold-all is on runs unheld and leaves hold-all on (REQ-010, H-3) — no stuck state because either the queue drains (clear) or a ticking job follows (held window). Two soft spots (not violations): `isPaused()` can be stale while idle after a stop-while-held (D10), and Pause-all-while-idle is unreachable through the UI (the buttons only exist in a live progress window), so REQ-005's "running job" presupposition always holds in practice.

**(d) Acceptance criteria — binary-testable except one flaw; every REQ covered.** REQ→AC mapping (spec.md §F, all ten REQs covered: REQ-001→AC-001/003/009/010, REQ-002→AC-001/003, REQ-003→AC-002, REQ-004→AC-004, REQ-005→AC-003/005, REQ-006→AC-005, REQ-007→AC-006, REQ-008→AC-007, REQ-009→AC-008/009, REQ-010→AC-011); all ACs trace to existing REQs; all are Given-When-Then with concrete, checkable assertions (counts, texts, file existence, timing bounds). Flaws: AC-003 is not executable as sequenced (D5); AC-006's identity is ambiguous across artifacts (D2); REQ-002's "bar shall not move" has no AC (D9). AC-007's "!isPaused() right after the call" is deterministic (copy() → run() sets the flag synchronously on the GUI thread before returning).

**(e) 256 MiB sparse test strategy — SOUND, within 60 s on healthy hardware; the 60 s cap itself is not actually enforced.** Mechanics verified: 256 MiB > kFastCopyLimit (8 MiB) so the chunked path engages, one tick per 1 MiB chunk (FileOps.cpp:21-22, :343-360) → 256 reports → the hold lands within one chunk. `QFile::resize` yields sparse files on APFS/ext4/NTFS, so originals cost ~0 disk; copies cost real ~256 MiB each and are removed per test (fresh QTemporaryDir per Fixture), making H-6's 1.5 GB estimate plausible. Timing: ~1-3 s per big copy on an SSD; roughly 8-9 big-copy tests plus the existing review tests land well under 60 s for the binary on healthy hardware. Caveats: (1) the 60 s per-test bound the plan leans on does not actually exist at runtime (D4) — no TIMEOUT property, nothing reads CTEST_TEST_TIMEOUT; the plan's own §G runs ctest with `--timeout 120`, which is the operative bound in verification; (2) H-1's escalation to 512 MiB would double per-copy cost — if the race ever shows, prefer investigating over enlarging; (3) actual runtimes unverified (build/tests forbidden to the auditor).

**(f) Frontmatter — PASS.** All 12 canonical fields present with valid types (spec.md:2-14; detailed under MP-3); no snake_case aliases; `tier: S` is the documented optional field.

**(g) Out of Scope heading — PASS.** Three `### Out of Scope — <topic>` H3 headings (spec.md:135 "the operations window", :140 "speed and time left", :145 "related code"), each followed by concrete `-` bullets naming specific exclusions.

## Recommendation

Fix D1–D6 (the blocking set) before re-audit; D7–D11 are at the orchestrator's discretion:

1. plan.md §E/§F/§G + spec.md §F: settle on nine new test slots; default Totals `17 passed, 0 failed, 1 skipped`; trash Totals `18 passed, 0 failed, 0 skipped`; ctest suite "out of 17" (D1).
2. Align AC-006's test between spec.md:126 and plan.md:136-137 (recommend: share AC-005's test, as spec-compact.md already does) (D2).
3. Reconcile the tier budget: merge REQ-OPS-005..008 (and collapse ACs that already share tests) to ≤8 REQ / ≤8 AC, or re-tier to M (D3).
4. Correct spec.md §D: the 60 s per-test CTest timeout is not in force (cite CMakeLists.txt:140 for what the line actually sets, and either state the intent for the sync phase to add a TIMEOUT property or drop the claim) (D4).
5. Rewrite AC-003 so every assertion is observable in sequence (D5).
6. Refresh the baseline: plan.md:6 and progress.md:26/36 — HEAD is now `08568c6`, not `8d739e5` (D6).

Iter-2 audit scope: D1–D6 delta only.
