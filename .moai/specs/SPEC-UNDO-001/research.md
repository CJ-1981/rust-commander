# SPEC-UNDO-001 — Research

Date: 2026-12-05, twice revised the same day: once after plan audit 1
(FAIL, 0.68 — findings applied, the citations re-read on current
`main`), once after plan audit 2 (PASS, 0.87 — the eight remaining
findings applied and the citations re-read again, because `main` had
moved). All line numbers are from the main checkout at HEAD `320b4c5`
(pulled `--ff-only` before the second revision), which carries both
dependencies, merged: SPEC-OPS-001 (merge `9f479c0`), SPEC-CLASH-001
(merge `afbe4ec`) and CLASH-001's single-file follow-up (merge
`66617ad`, commit `0ba85eb`), plus SPEC-WORK-001/SPEC-SESS-001 (merge
`e0bd1f5`) — the last moved `MainWindow.cpp`, `PaneWidget.cpp` and the
test programs as well, so those figures were re-pinned too. Every
reference below was read at that line while writing this document; where
an audit figure disagreed with the file, the file won (§10).

## 1. Every code path that changes the file system

### 1a. `src/ops/FileOps.{h,cpp}` — the engine (no UI; blocking; runs on whatever thread calls it)

The bulk functions take a caller-provided `Progress` and `OverwritePrompt`
and return `bool` with an out-param `QString *error` (empty error = user
stopped) and an optional `Totals` out-param (`files`, `folders`, `bytes`)
(`src/ops/FileOps.h:92-103`). The contract is pinned in the header at
`:83-90`: an empty `*error` means the user stopped it; a folder of the
job meeting a folder of the same name is asked about (Merge, Replace,
Skip, Cancel) once per destination folder and per job; folders deeper
inside merge silently.

- **copy** — `Engine::copy` (`src/ops/FileOps.cpp:705-733`) loops the
  sources, refuses a source that is gone (`:717-720`), refuses
  copy-into-itself (`:721-724`, the message at `:723`), then `copyEntry`
  (`:483-592`). A folder of the job meeting a folder of the same name at
  depth 0 is asked about by `decideAboutFolder` (`:382-419`): Merge, or
  Replace — `fs::remove_all(to, rmError)` at `:529`, behind the
  `@MX:WARN` at `:526-527` ("the Replace branch of a folder clash
  deletes the destination before anything is written") — or Skip, or
  Stop. Folders deeper inside (`depth > 0`, `:518`) keep merging
  silently. Each entry goes in one by one (`:567`), each file asked
  about by `clearTarget` (`:356-380`; `fs::remove_all(to, ec)` at `:365`
  on Overwrite; Keep both and Rename rewrite `to` through `decide` at
  `:295-354` and leave the free name, `:373-376`). Symlinks are copied
  as links (`:490-509`, `QFile::link` at `:504`). Small files in one
  `fs::copy_file` (`:427-443`); large files in 1 MiB pieces, and a Stop
  deletes the half-written file (`:467-470`, `fs::remove(to, ec)` at
  `:469` — "not half a file"). Every folder the copy creates goes
  through `fs::create_directory` (`:553`), including folders deeper
  inside (`:568` recursion).
- **move** — `Engine::move` (`:735-762`) → `moveEntry`
  (`:594-703`). Folder-meets-folder on move: at depth > 0 today's
  merge, unchanged (`:609-629`, `fs::remove(from, ec)` at `:627`); at
  depth 0 the job's own folder question (`:630-668`) — Merge (contents
  move in one by one, `fs::remove(from, ec)` at `:653` on the emptied
  shell), Replace (`fs::remove_all(to, ec)` at `:659`, then the
  whole-item path), Skip (both sides stay, `:665`), Stop (`:667`). Then
  `clearTarget` (`:671-683`), a same-volume `fs::rename` (`:684`), and
  the cross-volume fall-through: `copyEntry(from, to, depth, error)` at
  `:695` followed by `fs::remove_all(from, ec)` at `:698` — a
  cross-volume move is internally a copy and a delete, stoppable
  halfway, **and it runs copyEntry's code, which matters for recording
  (audit-1 finding 2)**. `MoveOptions::renameOnSameVolume`
  (`src/ops/FileOps.h:40-45`) can force the copy path on the same
  volume; `tests/fileops.cpp` uses that for its cross-volume test.
- **remove** — `Engine::remove` (`:764-781`) refuses protected paths
  first (`isProtected`, `:1003-1024`: the home folder and everything
  above it up to the root of its volume), then `removeTree`
  (`:792-822`) deletes one entry at a time so that "there is something
  left to stop" (`:779`). Permanently destructive; nothing is kept.
- **trash** — `FileOps::trash` (`:854-878`). It refuses protected paths
  first (`:859-862`), then, per path: `QFile::moveToTrash(path,
  &reason)` (`:868`) and, on failure,
  `fail(error, tr("%1 could not be moved to the Trash: %2").arg(path,
  reason))` (`:869`). Qt's `QFile::moveToTrash` only; no
  platform-specific code. Totals count files and folders; bytes stay 0.
  **The second parameter is not an error string** (§3): the code
  misnames it `reason` and prints it as one.
- **makeFolder / makeFile** — `:883-898`, `:900-915`; refuse an existing
  target ("`%1 already exists.`", `:891`, `:908`), refuse `.` or `..` in
  the path (`:886`, `:903`). Never overwrite.
- **rename** — `:917-933`; validates with `isAllowedName` (`:943-981`),
  refuses an existing target (`:927-930`), then `fs::rename` (`:931`).
  Same folder only.

Who calls FileOps: every bulk call goes through `OperationRunner` (worker
thread); `makeFolder`, `makeFile` and `rename` are called directly on the
GUI thread from `PaneWidget` (§1c). Two tools bypass the runner on their
own threads: `DuplicatesWindow` (§1d) and `ChecksumWindow` writing
checksum files on the GUI thread.

### 1b. `src/app/MainWindow.cpp` — no direct file-system writes

MainWindow owns the runner: `MainWindow.cpp:118`
(`m_runner(new OperationRunner(*m_dialogs, this))`). Its only reaction to
a finished job is a refresh of both panes (`:155-159`).
`MainWindow::transfer` (`:789-805`) routes F5/F6 to
`from->moveTo(...)` / `from->copyTo(...)`. Everything else (viewer save,
tools, the workspaces menu WORK-001 added) is delegated to other windows
or to dialogs; none of it writes a file path the journal would care
about.

### 1c. `src/panels/PaneWidget.cpp` — the GUI-thread quick ops and all runner enqueue sites

Declared in `PaneWidget.h:128-176` ("Doing things, on the selection and
the cursor of this pane"). The quick ops sit deeper in the file now —
WORK-001/SESS-001 inserted pane features above them — and the line
numbers below are `320b4c5`'s.

| Function | File:line | Thread | What it does |
|---|---|---|---|
| `newFolder()` | `PaneWidget.cpp:1070-1093` | GUI | `FileOps::makeFolder(folder + '/' + name, &error)` at `:1087` after `isAllowedName`; sets `m_selectNext`, `refresh()` |
| `newFile()` | `:1095-1117` | GUI | `FileOps::makeFile(...)` at `:1112`; same shape |
| `renameCursor()` | `:1120-1138` | GUI | `FileOps::rename(path, *name, &error)` at `:1132`; sets `m_selectNext`, `refresh()` |
| `deleteSelected(bool)` | `:1140-1165` | enqueue | asks ("Delete %1 for good? This can't be undone." / "Move %1 to the Trash?", `:1153-1154`), then `m_runner.remove(paths)` (`:1161`) or `m_runner.trash(paths)` (`:1163`) |
| `copyTo(...)` | `:1253-1259` | enqueue | `m_runner.copy(what, targetFolder)` (`:1259`) |
| `moveTo(...)` | `:1262-1268` | enqueue | `m_runner.move(what, targetFolder)` (`:1268`) |
| `paste()` | `:1385-1458` | enqueue | the rules run first (into-itself `:1409`, gone `:1414`, already-there `:1432-1446`), then `m_runner.move(...)` (`:1454`) or `m_runner.copy(...)` (`:1456`) |
| `dropped(...)` | `:1460-1498` | enqueue | drag and drop; `m_runner.move/copy(paths, targetFolder)` (`:1492-1494`) |

The `@MX:WARN` at `PaneWidget.cpp:1383` (a paste) says it outright:
every rule runs here, before anything is given to the runner. UNDO-001
breaks that line deliberately: `FileOps` must report each item as it is
done, because only the engine knows the path actually written (a
Keep-both or Rename answer rewrites it, `FileOps.cpp:321-326`,
`:328-334`).

### 1d. `src/tools/*` — writers outside the main window

- **DuplicatesWindow** — its own background thread, not OperationRunner.
  `removeMarked` (`src/tools/DuplicatesWindow.cpp:737-771`) calls
  `FileOps::trash({file.path}, &error)` or `FileOps::remove(...)` per
  file (`:757-758`), after refusing files that changed since the scan or
  whose other copies are gone (`:740-754`). Started by
  `removeChecked(bool)` (`:1347-1390`) after a confirmation; runs on
  `QtConcurrent::run` (`:1387-1388`); a `NoProgress : FileOps::Progress`
  stub exists at `:110`. Status text "Moved %1 to the Trash (%2)." at
  `:1409`.
- **ChecksumWindow** — writes checksum files on the GUI thread:
  `saveChecksumFile` (`src/tools/ChecksumWindow.cpp:1196-1237`), asks
  the file question if the file exists (`:1218`), then
  `Checksums::write(path, entries, &error)` (`:1225`), which opens
  `QIODevice::WriteOnly | QIODevice::Truncate`
  (`src/tools/Checksums.cpp:665`). The old checksum file is destroyed in
  place; nothing is kept.
- **MultiRenameWindow** — has the only undo that exists today (§1f).
- **ViewerWindow** — saves on the GUI thread with
  `QIODevice::WriteOnly | QIODevice::Truncate`
  (`src/viewer/ViewerWindow.cpp:171`); the previous content is destroyed
  in place, no backup. `save()` is `:147-178`; the Save action carries
  `QKeySequence::Save` (`:133-136`). The editor's text undo is
  `QPlainTextEdit`'s built-in; the widget is made at `ViewerWindow.cpp:73`.
- **CompareWindow, SearchWindow, FileSearch, PropertiesWindow,
  RenameRules, LineDiff, Checksums (hashing)** — read-only.

### 1e. `src/app/Dialogs.{h,cpp}`

`Dialogs.h:32` — `virtual FileOps::Answer askOverwrite(const QString
&target) = 0;`, `:34-38` — CLASH-001's follow-up added the
`canAskAgain` overload on top of it, and `Dialogs.h:41` —
`virtual FileOps::Existing askMerge(const QString &folder) = 0;` — are
the seams where an overwrite decision is made today;
`GuiDialogs::askOverwrite` (`src/app/Dialogs.cpp:80`, its `canAskAgain`
overload at `:87`) and `GuiDialogs::askMerge` (`:174`) are the real
dialogs. The whole class is virtual so tests script it.

### 1f. The existing undo: `src/tools/MultiRenameWindow`

`MultiRenameWindow.h:163` — `QList<QList<Renaming>> m_batches; // what
Undo can give back, the last first`; the `Renaming` struct (`path`,
`oldName`) is at `MultiRenameWindow.h:133`. The file is unchanged since
the first draft.

- `renameAll()` (`src/tools/MultiRenameWindow.cpp:837-877`) applies
  `FileOps::rename` per file, appends a batch of `{path, oldName}`
  records (`:858-866`, appended to `m_batches` at `:870` behind the
  non-empty guard at `:869`), continues past failures (`:852-856`).
- `undo()` (`:879-933`) takes the last batch, walks it **in reverse**
  ("The file that was renamed last goes back first.", `:888-889`),
  renames back with `FileOps::rename` (`:911`), and keeps what failed in
  a `stillToDo` batch for a retry (`:924-927`).
- The Undo button is made at `:483` with its tooltip at `:484` ("Give the
  files of the last rename the names they had."); the emptiness check is
  at `:652`. The window is opened non-modally by
  `MultiRenameWindow::open` (`:315-321`, `window->show()` at `:319`), so
  other operations can run while it is open.
- Called from `MainWindow.cpp:300-306` (`MultiRenameWindow::open(files,
  *m_dialogs, this)` at `:306`).
- `filesChanged` is emitted by the window (`:874`, `:930`; declared at
  `MultiRenameWindow.h:120`) and **nobody in `src/` listens to it**; the
  panes refresh through their own `QFileSystemWatcher`
  (`PaneWidget.cpp:177`, `:189`).

This is the pattern the journal's partial undo copies: record per item,
walk back, report what failed, keep it for a retry.

## 2. `src/ops/OperationRunner.{h,cpp}`

The contract UNDO-001 extends, with OPS-001's holds, CLASH-001's answers
and the follow-up's `canAskAgain` merged (`320b4c5`):

- `Done = std::function<void(const QString &error)>`
  (`OperationRunner.h:31`); `copy`, `move`, `remove`, `trash` enqueue
  jobs (`:38-41`); `cancel()` (`:43`); the pause group `pause`,
  `pauseAll`, `resume`, `resumeAll`, `isPaused`, `isHoldAll` (`:47-52`);
  `finished()` (`:57`).
- `struct Job { title; work; done; }` (`:60-66`), where `work` is
  `std::function<bool(FileOps::Progress &, FileOps::OverwritePrompt &,
  QString *error)>` (`:62-64`). **This signature is where a per-item
  recorder has to be handed to the engine** — today there is none.
- The answer hand-off members (`:105-109`: `m_mutex`, `m_answerGiven`,
  `m_answered`, `m_abandoned`, `m_answer`, now a `FileOps::Answer`) and
  OPS-001's hold group beside them (`:114-117`: `m_holdMutex`,
  `m_released`, `m_held`, `m_holdAll`); `askGuiThreadQuestion` is
  declared at `:122` and now carries the follow-up's `canAskAgain`.
- Mechanics: `enqueue` runs at once or queues (`OperationRunner.cpp:
  373-380`); `run()` (`:382-432`) wraps `job.work` in
  `QtConcurrent::run` (`:424-431`, `job.work(bridge, bridge, &error)`)
  with a `Bridge` that is both `Progress` and `OverwritePrompt`
  (`:129-191`; `holdIfHeld` first in `tick` at `:139`, the cancel check
  at `:142`); the finished handler (`:394-422`) tells the error
  (`:405`), calls `done` (`:408`), emits `finished()` (`:410`), ends the
  job's hold and starts the next (`:411-421`). The questions cross
  `askGuiThreadQuestion` (`:451-480`); the destructor (`:200-220`)
  abandons a question into Cancel and wakes a held job. The progress
  window is OPS-001's `PauseProgressDialog` (`:39-124`), shown after
  400 ms (`:23`), `setWindowModality(Qt::WindowModal)` at `:491`, Stop
  wired to `cancel()` at `:495`.
- The four enqueue methods (`:222-258`) construct their `Job::work`
  lambdas and **discard the `Totals`** — no per-item record of what was
  written, replaced or renamed exists anywhere. A journal fed from
  outside the engine would record the path asked about, not the path
  written; the recorder has to go through the engine (§1c, §8).

## 3. Trash — and the correction the first draft carried

`QFile::moveToTrash` in the installed Qt (6.10.3,
`/Users/chimin/Qt/6.10.3/macos/lib/QtCore.framework/Headers/qfile.h`):

```cpp
bool moveToTrash();                                                              // :217
static bool moveToTrash(const QString &fileName, QString *pathInTrash = nullptr); // :218
```

`static bool supportsMoveToTrash()` sits above them (`:216`). The static
form's second parameter is named `pathInTrash` in Qt's own headers and in
the public documentation of every Qt 6 version; it receives **the path of
the item in the Trash**, not an error message. The project requires Qt
6.5 (`CMakeLists.txt:17`), and the parameter has carried this meaning
since it was introduced in Qt 5.15. **The instance form (`:217`) returns
only `bool` — it yields no location**; its `errorString()` is the only
reason a failure reports (finding 5 of audit 1, sharpened by audit-2
finding 5: the static call is kept for success because of `pathInTrash`;
the instance overload is called on a failed path **only to get a
reason**; if that reason call succeeds, the item is in the Trash at an
unknown location and is recorded `Trashed(path, {})` with the step
marked not undoable — no retry of the pair).

Consequence for the code: `FileOps::trash` (`FileOps.cpp:868-869`) names
that out-parameter `reason` and prints it as an error — it is really the
trash path. When the move **succeeds**, `reason` holds where the item
went and is silently dropped; when it fails, the message shows a path
where a reason belongs. Both readings are wrong. This was established by
reading the header and the Qt documentation; **it has not been run in
this plan phase** — milestone M0 of `plan.md` is the probe that runs it.

The consequence for the design is the load-bearing one: the journal can
record where each trashed item went, and undo can put it back with a
rename.

Nothing in the repository uses `supportsMoveToTrash` or reads a trash
path today (grep over `src/` and `tests/` finds neither name). Nothing
can put a file back: no "put back", no trash enumeration, no restore
path. The roadmap's gap table lists "Undo" and "Put Back" among the gaps
(`.moai/plans/roadmap.md:74` — the row now also counts Keep both,
Rename and the folder Merge/Replace as merged, CLASH-001's work). The
existing trash test asserts only disappearance
(`tests/fileops.cpp:459-487`), skipped unless `RC_TEST_TRASH=1`
(`:464-466`, "This puts test files into the real Trash"). The suite runs
offscreen (`CMakeLists.txt:151`), and CLIP-001's run proved the trash
test passes under the offscreen platform when the variable is set — so
`moveToTrash` works offscreen on macOS. Whether the offscreen run fills
`pathInTrash` is exactly what M0 answers.

## 4. Where the Undo action goes, and what holds the keys today

- The menus are made in `MainWindow::createMenus()`
  (`MainWindow.cpp:530`); the Edit menu is `:562-569`: Cut, Copy (the
  clipboard one), Paste, a separator, the three text copies from
  SPEC-PATH-001. WORK-001 added its menus after Go; the Edit menu's
  shape is unchanged. There is no Undo or Redo anywhere in the window.
- Actions are built by the `make` lambda in `createActions()`
  (`:216`) with shortcuts from the `key` helper (`:107-109`). The
  clipboard actions carry `QAction::NoRole` (`:256-258`, and `:244` for
  the F5 "Copy") and `Qt::WidgetWithChildrenShortcut`, added to both
  panes' file lists (`:259-264`), with the `@MX:NOTE` at `:247-249`
  explaining why: the context is looked for in the focus widget and its
  parents, and no text field is inside a `FileView`, so the keys stay
  the field's own there.
- `QKeySequence::Undo` / `QKeySequence::Redo` are taken by nothing in
  the repository (grep for `Undo|Redo` outside `MultiRenameWindow` finds
  only comments). The only built-in undo is `QPlainTextEdit`'s inside
  ViewerWindow (`ViewerWindow.cpp:73`) — widget-internal, active only
  while the editor has focus. ViewerWindow is a separate top-level
  window (`ViewerWindow.cpp:64`, `QWidget(parent, Qt::Window)`), not a
  child of a `FileView`, so a `WidgetWithChildrenShortcut` Undo in the
  main window's file lists cannot shadow it, and its own text undo keeps
  the key while it has focus.
- `refreshActions()` (`:807-835`) is where the enabled state follows the
  selection (`:818-822`); the clipboard's Paste follows `canPaste()`
  (`:824`); the clipboard's `changed` signal drives it (`:152`). An
  Undo/Redo pair would follow the journal the same way.
- The context menu of a file list takes `menuActions` (`:493-496`); the
  tool bar row is `:502-525`; the function-key row (`createKeyRow`,
  `:619-651`) shows eight fixed actions and is not touched by this SPEC.
- There is no toast or status line after an operation: after a job both
  panes simply refresh (`:155-159`). The failure text is a modal
  (`OperationRunner.cpp:405`). Undo's per-item reports have no existing
  surface to land on except `Dialogs::tell`.

## 5. Settings — the journal does not persist

`Settings` is a thin static wrapper over a QSettings (`Settings.h:22`).
WORK-001 added workspace keys to it; none of that concerns a journal
that D1 keeps in memory only, dropped at quit. Nothing here needs to
change.

## 6. Tests and helpers

- Framework: QtTest, one binary per `tests/<name>.cpp`, all run
  offscreen, 60 s timeout (`CMakeLists.txt:140-153`; `APP_TESTS` at
  `:145-146`, 17 names). A new test file is one line in `APP_TESTS` and
  one entry in `app_core`'s sources for the new class (`:21-84`;
  `src/ops/*` at `:50-57`).
- `tests/helpers.h` — `writeFile` (`:22-26`), `makeFolder` (`:28-31`),
  `setModified` (`:33-39`), `waitListed` (`:53-60`), `names` with
  Unicode normalisation (`:64-72`), `readFile` (`:80-87`), and
  `ScriptedDialogs` (`:90-125`): a `Dialogs` implementation answering
  from members (`text`, `answer`, `overwrite` taken one per ask) and
  recording `questions`, `told`, `targets`, `textsAsked`; `askOverwrite`
  returns `FileOps::Answer` and `askMerge` sits beside it (`:110`,
  `:115`) — the shape every GUI-facing suite shares. The file is
  unchanged since the first draft.
- `tests/fileops.cpp` — 45 slot declarations (`:101-156`; 15 original +
  8 review + 19 CLASH + 3 of CLASH's single-file follow-up).
  `Answers : FileOps::OverwritePrompt` pops an `Answer` script
  (`:23-52`); `Recorder : FileOps::Progress` counts ticks and can
  `stopAfter` N (`:55-73`); the `Folders` fixture builds a source tree
  and an empty destination (`:78-92`). The trash test (`:459-487`) skips
  unless `RC_TEST_TRASH=1` (`:464-466`). The undo tests extend this file
  with a recorder of the new kind and scripted answers.
- `tests/operationrunner.cpp` — 20 slot declarations (`:142-168`; 6 + 3
  review + 2 CLASH + 9 OPS). The file is unchanged since `f7925be`. The
  `Fixture` holds a `QWidget` window, `ScriptedDialogs` and a real
  `OperationRunner` (`:63-100`); its own `ScriptedDialogs` is at `:23`.
  `stoppingKeepsWhatIsDone` (`:288`) pins "what was done stays done" and
  "stopping is not a failure"; the reviewer tests are the hazards made
  tests: `reviewAMoveAskedForTwiceDestroysAFile` (`:173`),
  `reviewGoesAwayWhileAQuestionIsWaiting` (`:191`),
  `reviewGoesAwayWhileBusy` (`:212`, asserts the copied debris a stop
  leaves). The undo tests add the composed-job stop and the Bridge
  recorder.
- `tests/mainwindow.cpp` — 51 slot declarations (`:170-234`), of which
  49 are tests (`initTestCase` and `init` make the other two; WORK-001
  and SESS-001 appended nine of them). The Edit menu test
  `theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane`
  (`:1117-1140`) compares `edit->actions().mid(0, 3)` with the three
  clipboard actions, and
  `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons`
  (`:1729-1755`) pins the menu's size at 7 — prepending Undo/Redo and a
  separator shifts both, so these tests are updated by this SPEC, not
  broken silently. `pressSequence` (`:50-54`) presses portable keys the
  way the platform turns them into; the `Fixture` is at `:93`
  (audit-2 finding 8).
- `tests/multirename.cpp` — 27 tests + `init` (`:164-196`). The undo
  tests are `renamingAndUndo` (`:925`), `undoStepByStep` (`:980`),
  `anUndoThatFailsCanBeTriedAgain` (`:1053`) — the retry pattern pinned.
  Unchanged since the first draft.
- `tests/panewidget.cpp` — 46 tests + `initTestCase` (`:231-291`;
  WORK-001/SESS-001 appended four).

## 7. What the other SPECs say about undo

- SPEC-CLIP-001 handed undo over: "No undo of a paste, a cut or a move"
  (`.moai/specs/SPEC-CLIP-001/spec.md` §G).
- SPEC-CLASH-001: "Undo of a Replace, of a Keep both, of a Rename or of
  anything else in this SPEC. Undo is the roadmap's proposed UNDO-001"
  (`.moai/specs/SPEC-CLASH-001/spec.md` §G). Its folder Replace deletes
  the destination before anything is written — UNDO-001 is what changes
  that, and its `@MX:WARN` at `FileOps.cpp:526-527` names UNDO-001 as
  the roadmap's proposal.
- SPEC-OPS-002 leaves "undo of a dropped waiting job" to UNDO-001
  (`.moai/specs/SPEC-OPS-002/spec.md` §G).
- The roadmap brief: `.moai/plans/roadmap.md:177-184` — undo of the last
  N operations, redo; "a new journal beside `OperationRunner`; every
  operation has to record what it did, item by item"; depends on OPS-001
  and CLASH-001 — both now merged. The gap table counts "Undo" and
  "Put Back" as gaps (`roadmap.md:74`); the In-progress row for this
  planning session is `roadmap.md:34`.

## 8. The merged dependencies (both on `main`)

### 8a. SPEC-OPS-001 — pause/resume, merged in `9f479c0`

- `OperationRunner` carries `pause/pauseAll/resume/resumeAll/isPaused/
  isHoldAll` (`OperationRunner.h:47-52`) and the hold group
  (`:114-117`), with `holdIfHeld` first in `Bridge::tick`
  (`OperationRunner.cpp:139`) and `releaseHeld` beside it. The hold
  wait wakes on cancelled and closing and releases `m_holdMutex` while
  it waits; its `@MX:WARN` (`OperationRunner.cpp:317`) forbids taking
  `m_mutex` there — "a hold and a question can meet".
- A held job can sit indefinitely **between two items**. The journal
  must therefore hold records made as the work happens, not at the end:
  a job paused after three of five files has done three, and undo must
  reverse exactly those three.
- `tests/operationrunner.cpp` carries the nine pause tests among its 20
  slots (`:142-168`).

### 8b. SPEC-CLASH-001 — clash choices, merged in `afbe4ec`, follow-up in `66617ad`

- `Existing` has eight values including `KeepBoth`, `Rename`, `Merge`
  (`FileOps.h:14-23`); `struct Answer { choice; name; }` with a
  converting constructor (`:25-37`); `OverwritePrompt::ask` returns
  `Answer`, the `canAskAgain` overload sits at `:66-69`, and
  `askMerge(folder)` at `:72`; `nextFreeName(folder, name)` is public
  (`:124`, defined at `FileOps.cpp:983-1001`).
- The engine rewrites the target: `decide` (`FileOps.cpp:295-354`) takes
  `fs::path &target` and rewrites it for Keep both (`:321-326`) and
  Rename (`:328-334`, with the three-re-ask bound); `clearTarget`
  (`:356-380`) takes `to` by reference; `copyEntry`/`moveEntry` take
  `to` **by value** (`:212`, `:214`, "`to` is by value: Keep both and
  Rename rewrite it before the write"). A journal hooked at the prompt
  level would record the path asked about; the recorder belongs at the
  write, where `to` is final.
- The folder question is wired: `decideAboutFolder` (`:382-419`), the
  copy Replace at `:524-534` (`fs::remove_all` at `:529`), the move
  Replace at `:656-668` (`fs::remove_all` at `:659`). These two sites
  are where the trash-before-remove of this SPEC goes, together with
  `clearTarget`'s file Overwrite at `:365`.
- `GuiDialogs::askOverwrite` returns `Answer` (`Dialogs.cpp:80`, the
  `canAskAgain` overload at `:87`); `askMerge` is at `:174`.

## 9. Hazards for the undo design

1. **Overwrite destroys the old file** (`FileOps.cpp:365`; the folder
   Replace at `:529` and `:659`). Once replaced, the old content is
   gone — undo of a replace needs it kept, which is why D3 sends it to
   the Trash first.
2. **Trash destination and put-back.** Solved by `pathInTrash` (§3),
   but not yet run (M0). The restore is a rename from the trash path to
   the original one; on both platforms the trash of a volume's files
   sits on that volume (`~/.Trash` on macOS, the Recycle Bin per drive
   on Windows), so the rename is same-volume in the normal case.
   Windows is unprobed — taken from the documentation only.
3. **A stopped job leaves a half-done tree.** The chunked copy removes
   the half file (`FileOps.cpp:467-470`) but earlier items stay
   (`tests/operationrunner.cpp:288`, `stoppingKeepsWhatIsDone`); OPS-001's
   pause can hold a job between items indefinitely (§8a). Records made
   as the work happens are the only way undo reverses exactly what was
   done.
4. **Files moved or changed since.** A journal entry can name paths that
   no longer exist or targets now taken. The engine's own defence is
   checked-at-use (`FileOps.cpp:717-720`); DuplicatesWindow refuses
   changed files (`DuplicatesWindow.cpp:740-754`). Undo follows the same
   rule per item: check, then act, report what fails, go on.
5. **Cross-device moves are copy+delete inside one job**
   (`FileOps.cpp:684-702`) — and they run `copyEntry`, so a recorder
   without a guard would record them twice (audit-1 finding 2; the
   `m_moving` guard is the fix). The record is `moved(from, to)` either
   way; undo moves back, trying a rename first and, when the volumes
   differ, copying back through `FileOps::copy` and removing the copy —
   with a never-asking prompt and the removal only after the way back is
   verified (audit-1 finding 7); redo mirrors it (audit-2 finding 7).
6. **Name clashes when restoring.** Undo never overwrites: a restore
   whose name is taken fails for that item and is reported.
   `FileOps::rename` refuses existing targets (`FileOps.cpp:927-930`);
   the same check runs before every undo write.
7. **Keep both / Rename redirect the write** (`decide` at `:295`). Record
   at the write, not at the question.
8. **Two thread hand-offs, two mutexes** (§8a). The journal records
   through the per-job recorder object on the worker thread and never
   takes `m_mutex` or `m_holdMutex`; the buffered records cross to the
   GUI thread with the job's future, as the error string already does.
9. **The protected-path rule and "Delete for good" framing.** The UI
   already says erase cannot be undone (`PaneWidget.cpp:1153`);
   `isProtected` guards the home (`FileOps.cpp:1003-1024`). Undo must
   not quietly change those promises: it records nothing for `remove`,
   and it applies `isProtected` to what it removes — with the journal's
   own `home` so the rule is testable (audit-1 finding 8).
10. **Tool writes bypass OperationRunner** (§1d). If UNDO-001 covers
    only the main window's operations and the multi-rename tool, the
    Duplicates window's removals, the checksum overwrite and the editor
    save stay undoable-by-nobody; the SPEC scopes them out explicitly.
11. **Cmd+Z collision.** Answered by the shortcut context (§4): the
    editor is another top-level window and keeps its own text undo.
12. **Trash tests in CI.** The `RC_TEST_TRASH=1` convention
    (`tests/fileops.cpp:464-466`) is kept for every test that touches
    the real Trash — and D5 extends it to every test that undoes a real
    copy.

## 10. Corrections carried through the revisions

- The "biggest open fact" of the base report (whether `moveToTrash` can
  reveal the destination) is settled: the static form's second parameter
  is `pathInTrash` (`qfile.h:218`), not an error string; the instance
  form (`:217`) yields no location but is the failure message's source
  (audit-1 finding 5; audit-2 finding 5 defines the succeeded-instance
  outcome). `FileOps.cpp:868-869` misnames the parameter `reason`, which
  this SPEC fixes.
- Roadmap lines: the base report cited the gap-table row at `:75` and
  the brief at `:174-181`; at `320b4c5` they are `:74` and `:177-184`
  (two more In-progress rows landed above the table since).
- Audit 1's own figures were corrected against the files at `f7925be`:
  `m_mutex` group `OperationRunner.h:105-109` (not 95-103), hold group
  `:114-117` (not 104-110), hold `@MX:WARN` `OperationRunner.cpp:317`
  (not 312), enqueue methods (then `:218-254`, not 213-249), `enqueue`
  (then `:369-376`, not 364-371), `run` (then `:378-428`, not 373-423),
  finished handler (then `:390-418`, not 385-413), hand-off (then
  `:432-476`, not 427-454), `setWindowModality` (then `:486`, not 464),
  the emptied-shell removals `FileOps.cpp:612` and `:638` (not ~651),
  `GuiDialogs::askOverwrite` `Dialogs.cpp:80`, `MultiRenameWindow.cpp:
  319` for `show()` (the first draft had `:318`).
- Audit 2's rebaseline: after `0ba85eb`, SPEC-WORK-001/SPEC-SESS-001
  (merge `e0bd1f5`) moved `MainWindow.cpp` (+150 lines: the runner now
  at `:118`, the Edit menu at `:562-569`, `refreshActions` at `:807`),
  `PaneWidget.cpp` (+72: the quick ops now at `:1070-1165`), the test
  programs (fileops 42 -> 45 slots; mainwindow 40 -> 49 tests; panewidget
  42 -> 46 tests) and `FileOps.cpp` (+21: `decide` at `:295`,
  `clearTarget` at `:356`, `copyEntry` at `:483`, `moveEntry` at `:594`,
  `trash` at `:854`), `FileOps.h` (+8: the `canAskAgain` overload at
  `:66-69`) and `Dialogs.{h,cpp}`. The audit-2 figures this revision
  verified against the files matched, with one addition: `main` had two
  more merges by the time of this revision, so the recorded HEAD is
  `320b4c5`, not `0ba85eb`.

## 11. Not verified

- **The Qt trash behaviour is not run.** `pathInTrash` is taken from the
  installed header (`qfile.h:218`) and the public documentation; M0 runs
  it (offscreen first, then a plain macOS run), together with the
  instance overload's `errorString()` on a failing path and whether that
  call can succeed where the static one failed (audit-2 finding 5).
  Windows is unprobed: the Recycle Bin path, the name Qt reports there,
  and whether `moveToTrash` succeeds for every drive layout are
  documentation facts only.
- **Whether the offscreen platform fills `pathInTrash`** — the existing
  trash test proves `moveToTrash` succeeds offscreen on macOS, not that
  the out-parameter is written. M0 answers it before any code depends on
  it.
- Whether `moveToTrash` follows a symlink at the given path, and what it
  does with a file whose name the Trash already holds (macOS appends
  " 2"): the restore uses the recorded path, so the difference does not
  matter to the journal, but the probe records it.
- Slot totals are static counts read from the sources (fileops 45,
  operationrunner 20, mainwindow 49 tests, panewidget 46 tests,
  multirename 27 tests, all at `320b4c5`); nobody has run the suite for
  this SPEC in the plan phase (the run records the real before-counts
  first).
- Line numbers shift under the edits; the plan cites lines as they are
  at `320b4c5` and re-reads before each edit.
