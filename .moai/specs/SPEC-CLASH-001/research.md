# Research: SPEC-CLASH-001

Two read-only sweeps on 2026-12-05 against `main` at `8d739e5`. Line numbers
were read from the working tree, not from a build: nothing was compiled or
run for this file.

## §1 The prompt

- `FileOps::Existing { Cancel, Skip, Overwrite, SkipAll, OverwriteAll }` is
  the answer type (`src/ops/FileOps.h:14-20`).
- `FileOps::OverwritePrompt::ask(const QString &target)` is the seam the
  engine calls (`src/ops/FileOps.h:41-46`). It receives the target path
  only: no source, no "is it a folder", and it returns a choice, never a
  name.
- `Dialogs::askOverwrite(target)` returns `FileOps::Existing`
  (`src/app/Dialogs.h:31`); tests subclass `Dialogs` and answer from a
  script (`src/app/Dialogs.h:11-13`).
- `GuiDialogs::askOverwrite` is a modal `QMessageBox` titled "Already
  there", with Replace, Skip, Replace all, Skip all and a standard Cancel
  (`src/app/Dialogs.cpp:64-99`). The letters R, S, A and L are taken, also
  with Ctrl. Return is Replace; Esc is Cancel.

## §2 How the answer reaches the worker thread

- `OperationRunner::askOnGuiThread` (`src/ops/OperationRunner.cpp:193-220`)
  queues a lambda to the GUI thread, which calls `m_dialogs.askOverwrite`,
  stores the answer under `m_mutex` and notifies `m_answerGiven`. The
  worker waits on the condition variable.
- The mutex guards only the two short hand-offs. It is never held while the
  dialog is up.
- The answer is a single slot, `FileOps::Existing m_answer`
  (`src/ops/OperationRunner.h:84`), with `m_answered` and `m_abandoned`
  beside it (`src/ops/OperationRunner.h:80-84`).
- A Rename answer has to carry a typed name across the same hand-off. The
  slot widens; the abandon path stays: the destructor sets `m_abandoned`
  and the worker gets Cancel (`src/ops/OperationRunner.cpp:86-100`,
  `tests/operationrunner.cpp:130-148`).
- `Bridge::ask` on the worker side forwards to `askOnGuiThread`
  (`src/ops/OperationRunner.cpp:67-70`).

## §3 The engine

- `Engine` is an anonymous-namespace class (`src/ops/FileOps.cpp:151-203`).
  Its job-wide memory is two bools, `m_skipAll` and `m_overwriteAll`
  (`:198-199`). A fresh `Engine` is made for every `FileOps::copy` and
  `FileOps::move`, so they last one job (`:648-662`).
- `Engine::decide` (`:263-288`): `OverwriteAll` and `SkipAll` short-circuit;
  with no prompt the answer is Cancel; otherwise it asks, remembers an
  "all" answer, and marks Cancel with an **empty** error string. An empty
  `error` means "the user stopped it" anywhere in the engine.
- `Engine::clearTarget` (`:290-306`): a missing target is `Target::Free`;
  an existing one is asked about; on Overwrite the target is removed with
  `fs::remove_all` **before** anything is written (`:300`). That holds for
  a folder target as much as a file.
- Copy, folder onto same-named folder (`:399-421`): if the target is a real
  directory and not a symlink, `merge = true` and nothing is asked; the
  children go in and each file is asked about by `clearTarget`. A file or
  a symlink in the way is asked about like any other target.
- Move, same case (`:468-489`): the same silent merge; afterwards
  `fs::remove(from)`, so what was skipped stays behind with its folder.
- A symlink at the destination name is never treated as a merge
  (`!fs::is_symlink(to)`, `:402` and `:468`).
- `Engine::placement` (`:231-261`) refuses Same and Inside by
  `fs::equivalent`, which catches a case-only spelling on APFS and NTFS.
- Stop during a chunked copy removes the half-written file (`:343-360`).
  After an Overwrite answer the old target is already gone, so a Stop there
  leaves no file (`tests/fileops.cpp:486-518`).
- The engine fails at the first non-empty error (`src/ops/FileOps.h:55-56`).

## §4 Progress

- `Progress::tick(done, total, current)` returns false to stop
  (`src/ops/FileOps.h:31-38`). Units are bytes plus one per file and
  folder (`src/ops/FileOps.cpp:102-140`).
- `tick` runs at the start, after each entry, and once per MiB of a large
  file. `current` is the destination path (`:205-221`, `:354-355`,
  `:395-396`).
- `Bridge::tick` ignores the first 400 ms and then updates at most every
  80 ms; it returns `!m_cancelled` (`src/ops/OperationRunner.cpp:17`,
  `:36-65`).

## §5 Names

- No "name 2" helper exists. The nearest is `PaneWidget::unusedName`,
  which gives "base 2", "base 3" with no extension split, for the New
  folder and New file dialogs (`src/panels/PaneWidget.cpp:984-997`,
  used at `:1005` and `:1030`). It tests with `QFileInfo::exists`.
- `FileOps::isAllowedName` is the strict cross-platform validator
  (`src/ops/FileOps.cpp:761-795`); `FileOps::rename` uses it and refuses
  an existing target, allowing a case-only rename through
  `fs::equivalent` (`:735-754`).
- `FolderNames::nameKey` is the app's case- and Unicode-insensitive name
  identity: NFC, then `toCaseFolded` (`src/tools/MultiRenameWindow.cpp:56-91`).
- `FileOps::samePath` ignores case on Windows only (`:69-76`); APFS is
  handled structurally by `fs::equivalent`.

## §6 Callers

- Every copy and move goes through the one `OperationRunner` owned by
  `MainWindow` (`src/app/MainWindow.cpp:84`, passed to both panes
  `:147-155`): F5 and F6 (`PaneWidget::copyTo` and `moveTo`,
  `src/panels/PaneWidget.cpp:1181-1197`), paste (`:1271-1344`) and drop
  (`:1346-1384`). One change at the prompt covers all three.
- `ChecksumWindow::saveChecksumFile` calls `m_dialogs.askOverwrite(path)`
  on the GUI thread and honours only Overwrite and OverwriteAll
  (`src/tools/ChecksumWindow.cpp:1217-1222`). It has to keep working with
  a widened interface.
- No other caller of `FileOps::copy` or `FileOps::move` exists.

## §7 Tests

- One binary per source file in `tests/`, all linked against `app_core`
  (`CMakeLists.txt:140-152`). Run with
  `ctest --test-dir build --output-on-failure --timeout 120`; `build/`
  is configured with Ninja and Qt 6.10.3.
- Four scripted prompt classes share one pattern, take the next scripted
  answer or Cancel when the script is empty: `tests/helpers.h:89-125`,
  `tests/operationrunner.cpp:21-49`, `tests/fileops.cpp:21-37`,
  `tests/panewidget.cpp:40-62`. Each overrides `askOverwrite` and changes
  with the interface.
- `tests/dialogs.cpp:109-124` opens the real prompt and asserts the four
  captions, the letters R, S, A and L, and Replace as the default button.
  It changes with the new buttons. `tests/dialogs.cpp:28-40` shows how a
  test drives a real modal: a zero-timer finds
  `QApplication::activeModalWidget()` and sends it a key.
- Clash tests to extend: `mergesIntoAFolderOfTheSameName`
  (`tests/fileops.cpp:152`), `overwriteChoices` (`:193`),
  `movingIntoAFolderOfTheSameName` (`:310`),
  `asksAboutExistingTargetsOnTheGuiThread`
  (`tests/operationrunner.cpp:201`), `cancellingInTheQuestionStopsTheRest`
  (`:262`).
- Static counts by source (test functions per binary), not a run:
  counted at HEAD `8d739e5` and re-counted at `a837234`, same figures:
  `fileops` 23, `operationrunner` 9, `dialogs` 4, `panewidget` 40,
  `mainwindow` 38.
  The recorded figures in `SPEC-CLIP-001/progress.md` differ from a
  static count, so the run phase reads real totals before it starts.

## §8 Constraints from other SPECs

- `SPEC-PATH-001` pins the Edit menu and the context menu order, and tests
  compare the action lists. CLASH-001 adds no menu item and does not
  touch `PaneWidget`.
- `SPEC-UI-001` says nothing about menus or `Dialogs`.
- `OPS-001` is being planned in another session and also changes
  `OperationRunner`. CLASH-001's change there is one hand-off: widen the
  answer slot and forward a name. Whichever runs second rebases on the
  other.

## §9 Build

- CMake only, C++20, Qt 6.5 minimum (`CMakeLists.txt:10-18`). The
  dialogs are members of `app_core` (`:21-84`; `:21-82` before
  SPEC-VIEW-001's merge added two lines); a change inside
  `Dialogs.cpp` needs no build change.

## §10 Not settled by the code

- The shape of a Keep both name: no style has a precedent except "base 2".
- Whether a folder clash is asked about once per folder or every time, and
  whether it has "all" answers.
- Whether a typed name that is taken is asked about again.
- Whether a Replace on a folder is offered at all, given that it deletes
  the destination before the copy starts.
