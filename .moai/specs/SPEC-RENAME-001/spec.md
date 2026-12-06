---
id: SPEC-RENAME-001
title: "Batch Rename: swap names, all-or-nothing on error, saved settings"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/tools/MultiRenameWindow, src/tools/RenameRules, src/app/Settings"
lifecycle: spec-anchored
tags: "batch rename, multi-rename, swap, cycle, atomic, rollback, settings, persistence"
tier: M
depends_on: []
---

# SPEC-RENAME-001 — Batch Rename: swap names, all-or-nothing on error, saved settings

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), grounded in `src/tools/MultiRenameWindow.{h,cpp}`, `src/tools/RenameRules.{h,cpp}`, `src/app/Settings.{h,cpp}`, and `tests/multirename.cpp`. |

## §A Overview

`MultiRenameWindow` currently refuses to rename a file whenever its target name is already held by another file in the same folder, even when that other file is in the same batch and is itself being renamed away (for example, swapping `a.txt` and `b.txt`, or rotating `a -> b -> c -> a`, or shifting `a -> b` while `b -> c`). In addition, `renameAll()` renames files one by one and leaves partial results on disk if one file fails, and `MultiRenameWindow` resets all rule fields to defaults on every open without remembering the user's last settings.

This SPEC adds three capabilities to Batch Rename:

1. **Swap / cycle / chain renaming**: files in the same batch may target names currently occupied by other files in the same batch, provided each target name is claimed by at most one file in the batch and is not occupied by a non-batch file (or an unchanged batch file). Execution uses a two-phase temporary-name step when needed so swaps and chains succeed without overwriting.
2. **All-or-nothing on error**: an option (or mode) in `MultiRenameWindow` so that if any file in the batch fails to rename on disk, all files already renamed in that batch are rolled back to their original names, no `UndoJournal` step is pushed, and the status reports the failure.
3. **Saved settings**: `Settings` persists the `RenameRules::Settings` fields (`mask`, `find`, `replace`, `regularExpression`, `caseMode`, `counterStart`, `counterStep`, `counterWidth`, `underscoresToSpaces`) across launches; `MultiRenameWindow` loads them on construction and saves them when changed (or on rename/close), while `resetSettings()` restores the defaults.

### Problem statement

As a user, I want Batch Rename to support swapping or rotating file names, to optionally roll back the entire batch if any file fails to rename, and to remember my last-used rename rules across sessions, so that I can safely perform complex renames without manual intermediate steps or re-typing rules.

### Goals

- Swapping (`a <-> b`), rotating (`a -> b -> c -> a`), and chaining (`a -> b`, `b -> c`) work seamlessly in preview and execution.
- Two batch files targeting the *same* new name, or a batch file targeting a name held by an uninvolved file on disk, are still flagged as `State::Problem`.
- When all-or-nothing mode is enabled and any rename fails on disk, previously renamed files in the batch are restored to their original names and no partial `UndoJournal` step is recorded.
- `RenameRules::Settings` are persisted via `Settings` and restored when `MultiRenameWindow` opens.

## §B Background

- `MultiRenameWindow::rebuild()` (`src/tools/MultiRenameWindow.cpp:686-761`) checks `namesIn(file.folder).isFree(result.name, file.name)` (`:729`) against all entries currently in the folder. Because it does not exclude names vacated by other `State::Rename` rows in the same batch, swaps and chains are marked `State::Problem` ("Something with this name is already in the folder.").
- `MultiRenameWindow::renameAll()` (`src/tools/MultiRenameWindow.cpp:842-883`) iterates rows sequentially and calls `FileOps::rename(file.path, outcome.after, &outcome.message)`. On failure, it records `State::Failed` and continues (`aFileThatFailsDoesNotStopTheOthers` in `tests/multirename.cpp`).
- `MultiRenameWindow` constructor (`src/tools/MultiRenameWindow.cpp:534`) calls `resetSettings()`, which sets `RenameRules::Settings{}` defaults. `Settings` (`src/app/Settings.{h,cpp}`) currently has no `multiRename*` keys.

## §C Requirements (EARS)

### REQ-RENAME-001: Swap, cycle, and chain resolution in preview

**When** `MultiRenameWindow::rebuild()` evaluates a batch of files, **if** a file's target name is currently occupied on disk by another file that is also in the batch and is itself being renamed to a different name (`State::Rename`), **the system shall** allow the rename (`State::Rename`) instead of marking it `State::Problem`, provided no two files in the batch target the same new name.

### REQ-RENAME-002: Two-phase execution for swaps, cycles, and chains

**When** `MultiRenameWindow::renameAll()` executes a batch containing swaps, cycles, or chains where a target path is temporarily occupied by another file in the batch, **the system shall** rename conflicting sources to unique temporary names in the same folder first and then rename them to their final target names, so that no file is overwritten or lost.

### REQ-RENAME-003: All-or-nothing on error

**Where** all-or-nothing mode is enabled on `MultiRenameWindow`, **when** `MultiRenameWindow::renameAll()` encounters a disk rename failure for any file in the batch, **the system shall** roll back all files already renamed in that batch to their original names, leave `m_files` reflecting the restored state, push no `UndoJournal` step, and report the failure in the table and status line.

### REQ-RENAME-004: Persistent rename settings

**The system shall** persist `RenameRules::Settings` (`mask`, `find`, `replace`, `regularExpression`, `caseMode`, `counterStart`, `counterStep`, `counterWidth`, `underscoresToSpaces`) in `Settings`, load them when `MultiRenameWindow` is constructed, and save them when updated, while `MultiRenameWindow::resetSettings()` restores the default `RenameRules::Settings{}` values.
