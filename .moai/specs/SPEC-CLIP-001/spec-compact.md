# SPEC-CLIP-001 (compact)

Full text: `spec.md`, `plan.md`, `acceptance.md`, `research.md`.

## Requirements

- REQ-CLIP-001 — When `Ctrl+C`, `Ctrl+X` or `Ctrl+V` is pressed with the keyboard in a file list, the window shall copy to the clipboard, cut, or paste the marked rows of the active pane, or the row under its cursor when nothing is marked.
- REQ-CLIP-002 — While the keyboard is in a text field (path, filter, command line, viewer/editor, quick search), the window shall leave the keys to the field and shall copy, cut or move no file.
- REQ-CLIP-003 — While the active pane has nothing to copy or cut, the window shall keep Copy and Cut disabled.
- REQ-CLIP-004 — When Copy runs, the `FileClipboard` shall hold the paths as a copy and publish them as local-file URLs to the system clipboard; the copy shall stay after a paste.
- REQ-CLIP-005 — When Cut runs, the `FileClipboard` shall hold the paths as a cut, publish nothing, replace what it held; while cut, the `FileModel` shall draw the icons dimmed (about 40%).
- REQ-CLIP-006 — When `Esc` is pressed in a file list with a cut, the pane shall clear it; with a copy, `Esc` shall leave it.
- REQ-CLIP-007 — When Paste runs, the pane shall target the folder under the cursor when it is the only selected item, otherwise the folder shown.
- REQ-CLIP-008 — When Paste runs, the `FileClipboard` shall hand out the own paths when it holds something, else the local-file URLs on the system clipboard; while neither holds anything, Paste shall be disabled.
- REQ-CLIP-009 — When an item of a paste no longer exists (a dangling link counts as existing), the pane shall leave it out and tell how many; when all were, tell and run nothing.
- REQ-CLIP-010 — When an item is the target folder itself or inside it, the pane shall tell that a folder cannot go into itself and run nothing.
- REQ-CLIP-011 — When an item is already in the target folder, the pane shall leave it out; when all were, tell that they are already in this folder and run nothing.
- REQ-CLIP-012 — When a paste has passed the rules, the pane shall queue it through `OperationRunner::copy` or `move`; the Done of a cut shall clear it whatever the outcome, a copy shall stay.
- REQ-CLIP-013 — When `QClipboard::dataChanged` reports that the system clipboard no longer holds what the app published for its own copy, the `FileClipboard` shall drop that copy; a cut is not affected, and a signal that leaves the published URLs in place drops nothing.
- REQ-CLIP-014 — The window shall offer Cut, Copy and Paste in an Edit menu between File and Go, in the context menu, and as a Paste button in each pane's tool bar row (enabled only while there is something to paste); the function-key row shall not change.
- REQ-CLIP-015 — The `F5` action shall keep the text "Copy"; the tool tips shall say which Copy is the clipboard and which is the other pane.
- REQ-CLIP-016 — REQ-010 and REQ-011 shall compare what the paths name, symbolic links followed (`FileView::realPath`: canonical path, else cleaned), so that the same folder spelled another way is told apart neither more nor less than by its real name. Case shall not matter on Windows.

## Acceptance criteria

Scope check: `git diff --name-only -- src tests CMakeLists.txt resources`. All tests run offscreen, where the system clipboard lives in the test process.

- AC-001 (REQ-004, 012) `test_panewidget` `aCopiedItemIsPastedAsACopyAndCanBePastedAgain`: two marked files, copy, paste into `other`, paste again into `a/b`; copies exist, sources stay, 2 operations, clipboard keeps the copy.
- AC-002 (REQ-005, 012) `test_panewidget` `aCutItemIsMovedAndTheCutIsOver`: cut icons have 30-50% alpha of an uncut row; after the paste the files are moved, the clipboard is empty, the dimming is gone.
- AC-003 (REQ-007) `test_panewidget` `pasteGoesToTheFolderUnderTheCursorWhenItIsTheOnlyOneSelected`: target `a/b`, then `a`, then `a`.
- AC-004 (REQ-010) `test_panewidget` `aFolderIsNotPastedIntoItself`: message with "itself", no operation.
- AC-005 (REQ-011) `test_panewidget` `whatIsAlreadyInTheFolderIsLeftOut`: partial: one operation, told "1"; all: no operation, told "already".
- AC-006 (REQ-009) `test_panewidget` `aSourceThatIsGoneIsSkippedAndReported`: partial: one operation, told "1"; all: no operation, told.
- AC-007 (REQ-008) `test_panewidget` `filesFromTheSystemClipboardArePastedWhenOurOwnIsEmpty`: `canPaste()` false, then true; the file is copied.
- AC-008 (REQ-006) `test_panewidget` `escapeClearsACutButNotACopy`.
- AC-009 (REQ-003, 008) `test_mainwindow` `withNothingToWorkOnCopyCutAndPasteAreDisabled`: the three actions disabled.
- AC-010 (REQ-014, 015) `test_mainwindow` `theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane`: menus `&File`, `&Edit`, `&Go`; Edit holds the three; texts, shortcuts and tool tips as specified.
- AC-011 (REQ-014) `test_mainwindow` `theContextMenuOffersCutCopyAndPaste` (through `fillContextMenu`).
- AC-012 (REQ-014) `test_mainwindow` `thePaneToolbarHasAPasteButtonAndTheKeyRowStaysAsItIs`: Paste button disabled, then enabled; key row has 8 buttons, none "Paste".
- AC-013 (REQ-001) `test_mainwindow` `ctrlCXAndVActOnTheActivePaneFromTheFileList`.
- AC-014 (REQ-002) `test_mainwindow` `ctrlCXAndVEditTheTextOfAFieldAndPasteNoFiles`: filter, command line, path field, editor.
- AC-015 (REQ-004, 005) `test_clipboard` `aCopyIsPutOnTheSystemClipboardAndACutIsNot`.
- AC-016 (REQ-013) `test_clipboard` `aCopyReplacedByAnotherProgramIsDroppedButACutStays`, including a `dataChanged` emitted by hand with the data in place.
- Edge: AC-002a (cut over when its paste is stopped: `aCutIsOverWhenItsPasteIsStopped`), AC-006a (dangling link copied; skipped on Windows), AC-008a (`Esc` closes the quick search first and leaves the cut).
- AC-017 (REQ-016) `test_panewidget` `pathsAreToldApartByWhatTheyAreNotByHowTheyAreSpelled`: through a link to `a`, the files of `a` are "already" there and `a` itself "into itself"; no operation. Skipped on Windows.
- AC-018 (REQ-014, 015) `test_mainwindow` `noneOfCopyCutPasteAndF5HasAMenuRole`: Cut, Copy, Paste and the `F5` action are `QAction::NoRole`.

## Files to modify

- [ADD] `src/ops/Clipboard.h`, `src/ops/Clipboard.cpp` — `FileClipboard`.
- [ADD] `tests/clipboard.cpp`; [ADD] `resources/icons/scissors.svg`, `clipboard-paste.svg`.
- [MODIFY] `CMakeLists.txt` (`:50-51`, `:141-142`), `resources/resources.qrc`.
- [MODIFY] `src/panels/FileView.{h,cpp}` — `isAtOrInside`, `samePath` and `realPath` public static, signal `escapePressed`.
- [MODIFY] `src/panels/FileModel.{h,cpp}` — `setCutPaths`, dimmed icon (`FileModel.cpp:334-335`).
- [MODIFY] `src/panels/PaneWidget.{h,cpp}` — `setFileClipboard`, `cutSelected`, `copySelected`, `paste`, `pasteTarget`, `canPaste`, `fillContextMenu`.
- [MODIFY] `src/app/MainWindow.{h,cpp}` — actions, Edit menu, context menu list, tool bar row, `refreshActions`.
- [MODIFY] `tests/panewidget.cpp` (+10), `tests/mainwindow.cpp` (+7).

## Exclusions (What NOT to Build)

- Undo; "Copy path / Copy name"; "Paste as symlink"; Finder's `Cmd+Option+V` move-paste; `Preferred DropEffect` and promised files (a Cut is app-internal).
- Any change to `FileOps`, `OperationRunner`, `MainWindow::transfer`, `copyToOtherPane`/`moveToOtherPane`, `createKeyRow()`, `README.md`.
