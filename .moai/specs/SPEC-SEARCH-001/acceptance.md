# SPEC-SEARCH-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements (GEARS) live in
`spec.md` §C. Written in the plan phase; **no criterion has been run yet.**

```
QT_QPA_PLATFORM=offscreen ./build/bin/test_spotlightsearch
QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow
```

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `wholeMachineNameSearchFindsIndexedFile`: on macOS, a known Spotlight-indexed file (e.g. in a temp or user-indexed location) | `SpotlightSearch` runs a name query matching that file | the file's absolute path is returned in the results | REQ-SEARCH-001 |
| AC-002 | `searchCanBeStoppedAndRespectsLimit`: on macOS, a broad Spotlight query with a small result cap (e.g. 5) and a cancellation token | the search runs to the cap, and a second search is cancelled mid-flight | the first stops at ≤ 5 results; the second stops promptly when cancelled | REQ-SEARCH-002 |
| AC-003 | `recentsListsRecentlyUsedFilesNewestFirst`: on macOS, `SpotlightSearch` Recents query | Recents is executed with a cap | returned entries are files with valid paths, ordered by last-used date descending | REQ-SEARCH-003 |
| AC-004 | `spotlightAndRecentsActionsPopulateActivePane`: a `MainWindow` on macOS | Spotlight Search or Recents is triggered for the active pane | the active pane enters non-folder listing mode with the returned entries, while the inactive pane is unchanged | REQ-SEARCH-004 |
| AC-005 | `escapingOrNavigatingExitsSpotlightView`: an active pane showing Spotlight or Recents results | the user presses `Esc` or navigates to a folder | the pane exits the non-folder listing and displays the normal folder view | REQ-SEARCH-005 |

## §D.1 Edge Cases

- **Spotlight disabled / unindexed volume:** if Spotlight returns no
  results or `mdfind` exits non-zero, the pane shows an empty/error
  state without crashing.
- **Non-macOS builds:** `SpotlightSearch` is not compiled and AC-001..005
  are macOS-only (`#ifdef Q_OS_MACOS`).

## §D.2 Severity

| Severity | Criteria |
|---|---|
| Must | AC-001, AC-002, AC-004, AC-005 |
| Should | AC-003 |
