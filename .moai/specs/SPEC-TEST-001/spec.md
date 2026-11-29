---
id: SPEC-TEST-001
title: "Restore the 25 silent test slots in test_panewidget and make the suite green"
version: "0.2.0"
status: draft
created: 2026-11-29
updated: 2026-11-29
author: MoAI (manager-spec)
priority: P1
phase: "v0.3.1 target"
module: "tests/panewidget.cpp"
lifecycle: spec-anchored
tags: "tests, qtest, panewidget, bugfix"
tier: M
---

# SPEC-TEST-001 — Restore the 25 silent test slots in `test_panewidget`

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-11-29 | MoAI (manager-spec) | Initial draft (plan-phase) |
| 2026-11-29 | MoAI (manager-spec) | Mid-run revision after the M2 blocker: scope narrowed to test-only; tree test gets a `QSKIP` naming the product defect (REQ-TEST-011); REQ-TEST-003 and REQ-TEST-005 deferred to a follow-up SPEC; expected totals 26 passed / 1 skipped |
| 2026-11-29 | MoAI (manager-spec) | Review revision: REQ-TEST-009 (PROBE qWarning) and REQ-TEST-010 (stale comment) promoted from optional to required; CI guard stays out of scope |

## §A Overview

`tests/panewidget.cpp` declares 25 test functions under a `private:` access
specifier instead of `private slots:`. Qt Test therefore never registers them:
`test_panewidget` runs only `initTestCase` and `cleanupTestCase` and reports
success. CI stays green because nothing counts how many functions ran. The 25
PaneWidget behaviours those functions cover (marks, history, tabs, filter,
prompts, copy/move, drops, watcher-driven refresh) have been unverified since
commit `9ca2344`.

Re-opening the slots exposes a **product defect**: the folder tree's model
filters out folders that carry the BSD `hidden` flag (`/var`, `/private`,
`/tmp`, …) when hidden files are off, so the tree cannot follow any folder
below them. `theFolderTreeFollowsAndClicksNavigate` fails at its first wait
for that reason. The production fix is out of scope here (REQ-TEST-006) and
is deferred to a follow-up SPEC; this SPEC skips that test with a reason
that names the defect, and corrects its second, unreached defect (a click
on a positional index) in the body.

Two leftovers in the same file are cleaned up with it: an unconditional
debug `qWarning` and a comment that describes behaviour the code does not
have.

### Problem statement

As the maintainer, I want the 25 PaneWidget tests to run again and pass, so
that regressions in the pane are caught by `ctest` and by CI.

### Goals

- All 25 test functions in `TestPaneWidget` are Qt Test slots again.
- `test_panewidget` reports 26 passed, 0 failed, 1 skipped (initTestCase + cleanupTestCase + 24 passing + the tree test skipped with a reason).
- No unconditional debug output, and comments that describe the code as it is.
- No production code changes.

## §B Background

- Defect source: `tests/panewidget.cpp:146` (`private:` before the 25 declarations at lines 148-174).
- Reference pattern: `tests/mainwindow.cpp:113-155` (all declarations under `private slots:`, the single non-slot data member in a trailing `private:`).
- Full evidence: `research.md`.

## §C Requirements (GEARS)

Delta markers: this SPEC is `[MODIFY]` on one existing file.

- **REQ-TEST-001** — The `TestPaneWidget` class in `tests/panewidget.cpp` shall declare all 25 test functions as Qt Test private slots, and shall keep its non-slot data member outside the slot declarations.
- **REQ-TEST-002** — When `test_panewidget` is built and run off screen on macOS, the test binary shall report 26 passed, 0 failed, 1 skipped.
- **REQ-TEST-003** — When the folder-tree test's simulated click is emitted on the fixture folder `a`, the pane shall navigate there and the test shall reach its final assertion. *(DEFERRED to the follow-up SPEC (SPEC-UI-001) — not a requirement of this SPEC; listed for continuity of numbering.)*
- **REQ-TEST-004** — When the folder-tree test looks up the folder to click, the test body shall obtain the index by path from the tree's file-system model, shall wait at most 8000 ms for it, and shall verify the index is valid before using it. (Not exercised by a run while REQ-TEST-011's skip is in place; verified by code reading.)
- **REQ-TEST-005** — When the folder-tree test finishes passing, the `files/folderTree` setting shall be off again for the tests that follow. *(DEFERRED to the follow-up SPEC (SPEC-UI-001) — not a requirement of this SPEC; listed for continuity of numbering.)*
- **REQ-TEST-006** — The change shall not touch any code file other than `tests/panewidget.cpp` (code: `tests`, `src`, `CMakeLists.txt`, `.github`, `installer`, `scripts`, `resources`). Unrelated pre-existing modifications elsewhere (`.gitignore`, `README.md`) are not owned by this SPEC.
- **REQ-TEST-007** — When the full CTest suite is run with `RC_TEST_TRASH=1` after `cmake --build build`, all tests shall pass.
- **REQ-TEST-008** — The test binary `test_panewidget` shall finish within 60 s on the macOS development machine, so that it stays well inside the 120 s CI timeout.
- **REQ-TEST-009** — The test `marksDoNotSurviveLeavingTheFolder` shall not emit the unconditional debug output `PROBE before Space`, and shall still pass.
- **REQ-TEST-010** — The comment in `spaceMarksAFolderAndTellsHowBigItIs` shall describe what the code does: on entering a folder the pane sets the cursor alone and marks nothing.
- **REQ-TEST-011** — The test `theFolderTreeFollowsAndClicksNavigate` shall begin with `QSKIP` before any assertion, carrying a reason that names the product defect (the tree model filters out hidden-flag ancestors such as `/var` while hidden files are off; `src/panels/PaneWidget.cpp:234-235`) and states that the skip is to be removed by the follow-up SPEC (SPEC-UI-001).

### Review outcome

The user approved the SPEC with changes (2026-11-29): the former optional
items "remove the PROBE `qWarning`" and "correct the stale comment" are now
REQ-TEST-009 and REQ-TEST-010. The former optional item "regression guard for
lost slots" (a CI check on the `Totals:` line or a review checklist item) stays
out of scope; see §G.

## §D Constraints

- Test code only. `src/` is frozen for this SPEC.
- macOS and Windows CI must both stay green; the 25 functions have not run on Windows since the tree landed.
- CTest per-test timeout on CI is 120 s. The RED run took about 27 s offscreen on macOS, nearly all of it the one test that is now skipped before its waits; the GREEN run is expected well under that and is not yet measured. The 60 s bound (REQ-TEST-008) is the only figure asserted.
- A data member may not appear under `private slots:` (moc rejects it: "Not a signal or slot declaration").

## §E Non-Functional Requirements

- REQ-TEST-008 (listed in §C to keep the numbering in order) is the only
  non-functional requirement.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`.

| AC | Requirement | Status |
|---|---|---|
| AC-001 | REQ-TEST-001 | met by run (M2) |
| AC-002 | REQ-TEST-001 | met by run (M2) |
| AC-003 | REQ-TEST-003 | DEFERRED (follow-up SPEC) |
| AC-004 | REQ-TEST-002 | met by run |
| AC-005 | REQ-TEST-005 | DEFERRED (follow-up SPEC) |
| AC-006 | REQ-TEST-006 | met by run |
| AC-007 | REQ-TEST-007 | met by run |
| AC-008 | REQ-TEST-009 | met by run |
| AC-009 | REQ-TEST-009 | met by run |
| AC-010 | REQ-TEST-010 | met by code reading |
| AC-011 | REQ-TEST-009, REQ-TEST-010 | met by code reading |
| AC-012 | REQ-TEST-008 | met by run |
| AC-013 | REQ-TEST-011 | met by run + code reading |
| AC-014 | REQ-TEST-004 | met by code reading only |
| AC-001a | REQ-TEST-001 | edge case |
| AC-003a | REQ-TEST-003, REQ-TEST-004 | DEFERRED (follow-up SPEC) |
| AC-004a | REQ-TEST-002 | platform note (CI only) |

This table is generated from `acceptance.md` §D/§D.1.

## §G Out of Scope

### Out of Scope — production code

- Any change under `src/` (including `PaneWidget.cpp` and the tree root at `/`).

### Out of Scope — other test programs

- Any `tests/*.cpp` other than `panewidget.cpp`.
- `CMakeLists.txt`, `APP_TESTS`, timeouts.

### Out of Scope — regression guard for lost slots

- A CI step that checks each test binary's `Totals:` line, or a review
  checklist item to the same effect (the former optional candidate OPT-2).
- It would change `.github/workflows/ci.yml`, which REQ-TEST-006 forbids here.

## §H References

- `research.md` — evidence with file:line.
- `plan.md` — Reproduction-First milestones.
- `acceptance.md` — scenarios and closure gates.
