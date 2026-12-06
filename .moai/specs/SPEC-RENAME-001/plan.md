# SPEC-RENAME-001 — Implementation Plan

Tier **M** (`spec-workflow.md`): 4-6 files changed (`src/tools/MultiRenameWindow.{h,cpp}`, `src/app/Settings.{h,cpp}`, `tests/multirename.cpp`, optionally `src/tools/RenameRules.h` if `operator==` is added). Development mode: `tdd` (RED -> GREEN -> REFACTOR).

## §A Context

See `spec.md` §A-§B. All changes are localized to `MultiRenameWindow`, `Settings`, and `tests/multirename.cpp`. No changes to `FileModel`, `FileProxyModel`, `PaneWidget`, or `MainWindow` are required.

## §B Decision 1: Swap / cycle / chain detection in `rebuild()`

In `MultiRenameWindow::rebuild()` (`src/tools/MultiRenameWindow.cpp:686-761`):

1. First pass: compute `RenameRules::newName` for every existing file, check `RenameRules::problem` and `result.ok()`, and identify `State::Unchanged` rows (`result.name == file.name`).
2. Collect the set of `(folder, nameKey(file.name))` for all rows that are *vacating* their current name (i.e. rows that have a valid `result.ok()` and `result.name != file.name`).
3. Check folder collisions: a target `(folder, nameKey(result.name))` is free if `namesIn(file.folder).isFree(result.name, file.name)` OR if the occupying name is in the vacating set (and not held by an `Unchanged` or `Problem` row).
4. Duplicate target check (`wanted` map, `:740-750`) remains unchanged: if two or more rows want the same `(folder, nameKey(result.name))`, all of them are marked `State::Problem`.

## §C Decision 2: Two-phase execution in `renameAll()`

In `MultiRenameWindow::renameAll()` (`src/tools/MultiRenameWindow.cpp:842-883`):

- When a row's target path `(file.folder + '/' + outcome.after)` is currently occupied by another file in the batch that hasn't been moved yet (a cycle or forward chain), move the source to a unique temporary name in `file.folder` (e.g. `.rename_tmp_<pid>_<row>_<uuid/counter>`) first, then move from the temporary name to `outcome.after` once the target is free.
- Update `UndoJournal::Record` with the original `file.name` and final `outcome.after` so UndoJournal undo works as a single `BatchRename` step.

## §D Decision 3: All-or-nothing on error

- Add `bool m_allOrNothing = false;` (or `setAllOrNothing(bool)` / `allOrNothing() const` + checkbox in `buildUi()`) to `MultiRenameWindow`.
- Keep default `false` so existing test `aFileThatFailsDoesNotStopTheOthers` in `tests/multirename.cpp` continues to pass without breaking backward compatibility, OR `[NEEDS CLARIFICATION: should all-or-nothing be opt-in checkbox defaulting to false, or always-on replacing the current partial-rename behavior?]`.
- When `m_allOrNothing` is `true` and any `FileOps::rename` fails:
  - Roll back any already-renamed (or temp-renamed) files in reverse order.
  - Do not push to `m_journal` and do not emit `filesChanged()`.
  - Record `State::Failed` on the failing row and update status text.

## §E Decision 4: Saved settings in `Settings`

- Add `Settings::multiRename()` and `Settings::setMultiRename(const RenameRules::Settings &)` in `src/app/Settings.{h,cpp}` using `multiRename/*` keys in `QSettings`.
- In `MultiRenameWindow` constructor, load `Settings::multiRename()` instead of calling `resetSettings()`.
- Save `Settings::setMultiRename(m_settings)` when `rebuild()` runs after user edits (or on `renameAll()` / `closeEvent()`), and update `resetSettings()` to restore defaults and persist them.

## §M File Inventory

- `src/tools/MultiRenameWindow.h`
- `src/tools/MultiRenameWindow.cpp`
- `src/app/Settings.h`
- `src/app/Settings.cpp`
- `tests/multirename.cpp`
