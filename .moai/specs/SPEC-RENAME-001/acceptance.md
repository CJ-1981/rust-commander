# SPEC-RENAME-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (EARS) live in `spec.md` §C.

Test command (from repository root, offscreen platform):

```
QT_QPA_PLATFORM=offscreen ./build/bin/test_multirename
```

Baseline measured 2026-12-05: `Totals: 30 passed, 0 failed, 0 skipped, 0 blacklisted`.

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `swapAndCycleNames`: a temp folder with `a.txt` and `b.txt`, loaded into `MultiRenameWindow` with rules that swap `a.txt` -> `b.txt` and `b.txt` -> `a.txt` (and a 3-file cycle `1.txt` -> `2.txt` -> `3.txt` -> `1.txt`) | `updatePreview()` is called, then `renameAll()` is called | both rows show `State::Rename` (not `State::Problem`); `renameAll()` returns 2 (and 3 for the cycle); on disk `a.txt` has `b.txt`'s original contents and `b.txt` has `a.txt`'s original contents; `UndoJournal` undo restores original contents | REQ-RENAME-001, REQ-RENAME-002 |
| AC-002 | `duplicateTargetStillBlocked`: a temp folder with `a.txt` and `b.txt` | rules set so both `a.txt` and `b.txt` produce `c.txt` | both rows show `State::Problem` and `renameAll()` returns 0 | REQ-RENAME-001 |
| AC-003 | `allOrNothingRollsBackOnFailure`: a temp folder with `a.txt` and `b.txt` where `b.txt` cannot be renamed (e.g. removed before `renameAll()` or read-only target), with `setAllOrNothing(true)` | `renameAll()` is called | `renameAll()` returns 0; `a.txt` is still at `a.txt` on disk (rolled back); no `BatchRename` step is pushed to `UndoJournal`; `a.txt` and `b.txt` rows reflect the failure/rollback | REQ-RENAME-003 |
| AC-004 | `settingsAreSavedAndRestored`: a clean `Settings::storeIn()` temp folder | `MultiRenameWindow` sets custom mask, find, replace, regex, case, counterStart, counterWidth, underscoresToSpaces; then a new `MultiRenameWindow` is constructed | the new `MultiRenameWindow` has the exact same `RenameRules::Settings` values; calling `resetSettings()` restores the default `RenameRules::Settings{}` | REQ-RENAME-004 |

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-002, AC-003, AC-004 |

## §D.3 Traceability

| REQ | AC | Test program |
|---|---|---|
| REQ-RENAME-001 | AC-001, AC-002 | `test_multirename` |
| REQ-RENAME-002 | AC-001 | `test_multirename` |
| REQ-RENAME-003 | AC-003 | `test_multirename` |
| REQ-RENAME-004 | AC-004 | `test_multirename` |
