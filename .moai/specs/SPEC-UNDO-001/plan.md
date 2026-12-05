# SPEC-UNDO-001 — Implementation Plan

Tier L. Development mode: `tdd` (`quality.yaml`
`constitution.development_mode`), applied as RED -> GREEN per milestone.
Line numbers are those of `main` at HEAD `320b4c5` (2026-12-05, pulled
`--ff-only` before this revision), which carries both dependencies,
merged: SPEC-OPS-001 (merge `9f479c0`) and SPEC-CLASH-001 (merge
`afbe4ec`), plus CLASH-001's single-file follow-up (merge `66617ad`,
commit `0ba85eb`) and SPEC-WORK-001/SPEC-SESS-001 (merge `e0bd1f5`) —
the last moved `MainWindow.cpp`, `PaneWidget.cpp` and three test files
as well, so those citations were re-pinned too. Every figure below was
re-read at that HEAD while writing this revision.

## §0 Precondition

- The run starts from `main` at the HEAD recorded above, which carries
  both dependencies. If `main` has moved again by the time the run
  starts, re-read the lines of §0.1 before the first edit; the roadmap's
  In-progress row (`.moai/plans/roadmap.md:34`) is updated before the
  run starts.
- Both dependencies' shapes this SPEC builds on, read at `320b4c5`:
  `FileOps::Answer` and `askMerge` exist (`src/ops/FileOps.h:25-37`,
  `:72`), `nextFreeName` is public (`:124`), the engine rewrites the
  target for Keep both and Rename (`decide`, `src/ops/FileOps.cpp:295`),
  `copyEntry`/`moveEntry` take `to` by value (`:212`, `:214`), and the
  runner has pause/resume beside a second mutex group
  (`src/ops/OperationRunner.h:47-52`, `:114-117`). CLASH-001's follow-up
  added the `canAskAgain` overload of the question
  (`FileOps.h:66-69`, `OperationRunner.h:77`) — the recorder does not
  touch it.
- Milestone order (one line, smallest TDD steps first): M0 the probe ->
  M1 the journal and its executor -> M2 the quick paths and the
  multi-rename window -> M3 the engine's recorder and the Trash-first
  replace -> M4 the actions -> M5 the sweep. M2's only overlap with a
  dependency file is the additive public `run` on `OperationRunner`
  (§D), a new method that rewrites no line of the merged code; the whole
  run is on merged `main`, so there is no rebase question left.

### §0.1 The merged shapes this SPEC edits (what is there at `320b4c5`)

| Place this SPEC touches | What the merged shape is (`320b4c5`) |
|---|---|
| `src/ops/FileOps.h:14-23`, `:25-37` | `Existing` with eight values (KeepBoth, Rename, Merge included) and `struct Answer { choice; name; }` with a converting constructor |
| `src/ops/FileOps.h:58-75` | `OverwritePrompt`: `ask(target)` at `:62`, the `canAskAgain` overload at `:66-69` (CLASH-001's follow-up; the recorder ignores it), `askMerge(folder)` at `:72` |
| `src/ops/FileOps.h:92-103` | the bulk signatures; `remove` and `trash` take `home`; the empty-error contract comment at `:83-90` |
| `src/ops/FileOps.cpp:153-246` | `Engine`, its members: the prompt and progress, `m_canAskAgain` (`:227`, set in `begin`, `:162` and `:166`), the "all" flags, `m_askedMerge`/`m_mergeAnswers` (`:229-230`, asked once per destination folder and per job) |
| `src/ops/FileOps.cpp:295-354` | `decide(fs::path &target, ...)`: the "all" answers, the prompt with `canAskAgain` (`:306`), the Rename re-ask loop (`:339`), the Keep-both rewrite through `nextFreeName` (`:321-326`) |
| `src/ops/FileOps.cpp:356-380` | `clearTarget(fs::path &to, ...)`: asks, `fs::remove_all(to, ec)` at `:365` on Overwrite, Keep both / Rename leave the rewritten name (`:373-376`) |
| `src/ops/FileOps.cpp:382-419` | `decideAboutFolder`: the "all" answers govern, then one ask per destination folder per job |
| `src/ops/FileOps.cpp:483-592` | `copyEntry(from, fs::path to, ...)`: symlink branch `:490-509` (`QFile::link` at `:504`), folder branch `:511-576` (depth > 0 merges silently at `:518`; the Replace `fs::remove_all` at `:529`, behind the `@MX:WARN` at `:526-527`; `create_directory` at `:553`; entries one by one at `:567`), the file branch `:578-591` (`clearTarget` at `:579`, `copyFile` at `:587`) |
| `src/ops/FileOps.cpp:594-703` | `moveEntry(from, fs::path to, ...)`: merged folder at depth > 0 `:609-629` (`fs::remove(from, ec)` at `:627`), the job's own Merge branch `:630-654` (`fs::remove(from, ec)` at `:653`), Replace `:656-663` (`fs::remove_all(to, ec)` at `:659`), `clearTarget` at `:671`, the rename `:684`, the cross-volume fall-through `:695-702` (`copyEntry` at `:695`, `fs::remove_all(from, ec)` at `:698`) |
| `src/ops/FileOps.cpp:854-878` | `FileOps::trash`: protected check `:859-862`, then `QFile::moveToTrash(path, &reason)` at `:868` — the out-parameter is `pathInTrash` (see `research.md` §3) and the failure message at `:869` prints it as a `reason` |
| `src/ops/FileOps.cpp:1003-1024` | `isProtected(path, home)` |
| `src/ops/OperationRunner.h:60-66` | `Job { title; work; done; }` with the work signature `bool(Progress &, OverwritePrompt &, QString *)` at `:62-64` — the recorder enters here as a fourth parameter |
| `src/ops/OperationRunner.h:105-109`, `:114-117` | the answer group (`m_mutex`, `m_answerGiven`, `m_answered`, `m_abandoned`, `m_answer`) and the hold group (`m_holdMutex`, `m_released`, `m_held`, `m_holdAll`); nothing of this SPEC goes inside either |
| `src/ops/OperationRunner.cpp:129-191` | `Bridge`: `Progress` + `OverwritePrompt` today; `tick` at `:137-169` calls `holdIfHeld` first (`:139`), then the cancel check at `:142`; `ask`/`askMerge` at `:171-183` |
| `src/ops/OperationRunner.cpp:317` | the hold `@MX:WARN`: the hold wait wakes on cancelled and closing, releases `m_holdMutex` while it waits, never takes `m_mutex` |
| `src/ops/OperationRunner.cpp:222-258` | the four enqueue methods, each building `Job{tr(title), work, done}` |
| `src/ops/OperationRunner.cpp:373-432` | `enqueue` (`:373-380`), `run` (`:382-432`) with the finished handler at `:394-422`: error told `:405`, `done` `:408`, `finished()` `:410`, the job's hold end and the queue's next `:411-421`; the worker lambda `:424-431` calls `job.work(bridge, bridge, &error)` |
| `src/ops/OperationRunner.cpp:436-480` | `askOnGuiThread` and `askGuiThreadQuestion`, the one hand-off for both questions |
| `src/ops/OperationRunner.cpp:483-510` | `showProgress` with the `PauseProgressDialog`, `setWindowModality(Qt::WindowModal)` at `:491` |
| `tests/fileops.cpp:23-92` | `Answers : OverwritePrompt` returns `FileOps::Answer` with `askMerge` (`:23-52`); `Recorder : Progress` with `stopAfter` (`:55-73`); the `Folders` fixture (`:78-92`) |
| `tests/fileops.cpp:101-156` | 45 slot declarations (15 + 8 review + 19 CLASH + 3 of CLASH's single-file follow-up) |
| `tests/operationrunner.cpp:63-100` | `Fixture` (window, `ScriptedDialogs`, `OperationRunner`) — the file is unchanged since `f7925be` |
| `tests/operationrunner.cpp:142-168` | 20 slot declarations (6 + 3 review + 2 CLASH + 9 OPS) |
| `tests/panewidget.cpp:231-291` | 46 tests + `initTestCase` (WORK-001/SESS-001 appended theirs) |
| `tests/mainwindow.cpp:93`, `:170-234` | the `Fixture` at `:93`; 51 declarations, 49 tests (WORK-001/SESS-001 appended theirs) |
| `CMakeLists.txt:50-57`, `:145-146` | `src/ops/*` in `app_core`; `APP_TESTS`, 17 names |

Places no dependency touched and this SPEC changes alone — re-pinned at
`320b4c5` (WORK-001/SESS-001 moved them):
`src/panels/PaneWidget.{h,cpp}` ("Doing things" at `PaneWidget.h:128`;
quick ops `newFolder` `PaneWidget.cpp:1070-1093` with `makeFolder` at
`:1087`, `newFile` `:1095-1117` with `makeFile` at `:1112`,
`renameCursor` `:1120-1138` with `rename` at `:1132`, `deleteSelected`
`:1140-1165` with `remove`/`trash` at `:1161`/`:1163`; enqueue sites
`:1259`, `:1268`, `:1454-1456`, `:1492-1494`),
`src/tools/MultiRenameWindow.{h,cpp}` (unchanged since the first draft:
`open` `:315-321`, the Undo button `:483-484`, `renameAll` `:837-877`,
`undo` `:879-933`, `m_batches` `MultiRenameWindow.h:163`),
`src/app/MainWindow.{h,cpp}` (`Actions` at `MainWindow.h:25-74`; the
runner at `MainWindow.cpp:118`; the clipboard connect `:152`; the
finished refresh `:155-159`; `addPane` `:195`; the `make` factory `:216`;
`NoRole` at `:244` and `:256-258`; the `WidgetWithChildrenShortcut` loop
`:259-264`; `MultiRenameWindow::open` at `:306`; the context-menu list
`:493-496`; the tool bar row `:502`; `createMenus` `:530`; the Edit menu
`:562-569`; `createKeyRow` `:619`; `transfer` `:789`; `refreshActions`
`:807`), the four other test programs, and the new
`src/ops/UndoJournal.{h,cpp}` + `tests/undojournal.cpp`.

## §A Context

See `spec.md` §A-§B and `research.md`. The work is one new class
(`UndoJournal`: steps of records, the stacks, the texts, and the
reversal executor), a recorder interface in `FileOps` with call sites at
every write, a fourth seam through `OperationRunner`'s `Job::work`, two
actions and their wiring in `MainWindow`, recording in `PaneWidget`'s
quick ops and in `MultiRenameWindow`, and tests. The design was fixed by
the owner's seven decisions (D1-D7, binding, 2026-12-05) plus D8, the
orchestrator's reading of D6 stated for the owner to see in the plan
review (§C): session-only memory, depth 10, replaced files go to the
Trash, the six undoable operations with redo, undone copies go to the
Trash instead of being deleted, a step that cannot be undone is skipped
rather than blocking — including a step whose remaining items all fail
for good — and the multi-rename window's Undo button only ever works on
a batch-rename step.

## §B Decision 1 (most likely to change): who owns what, and how records cross the threads

- `MainWindow` owns one `UndoJournal`, created in its constructor beside
  the runner (`src/app/MainWindow.cpp:118`), handed to both panes with a
  `setUndoJournal(...)` setter (the tests build panes with
  `PaneWidget pane{dialogs, runner}`, the `tests/panewidget.cpp` fixture
  pattern) and to `MultiRenameWindow::open` as a parameter
  (`MainWindow.cpp:306`).
- **Bulk operations buffer, then push.** The `Recorder` the engine calls
  is a small object owned by the job (`OperationRunner`'s `Job` carries
  it). The worker thread appends records into it; nothing else reads it
  while the job runs. When the job's future finishes
  (`OperationRunner.cpp:394-422`), the GUI thread hands `(title, kind,
  records)` to the journal through a step sink the window set once
  (`setStepSink`) — completion order, which is the order the disk
  actually changed in. A job whose recorder holds no records (delete for
  good, an undo, a redo) pushes nothing. The undo and redo jobs are
  enqueued through one new public `OperationRunner::run(title, work,
  done)` that carries a recorder like any job (finding 4 of audit 1: a
  composed job needs it, see M3) — and still pushes nothing, because the
  undo and redo work never calls the recorder: the executor writes no
  records.
- **Quick operations push at once.** `renameCursor`, `newFolder` (and
  the multi-rename window's `renameAll`) run on the GUI thread and call
  `FileOps` directly; after success they call
  `journal.pushStep(title, kind, records)` themselves. No locking is
  needed: the bulk records are still in the worker's buffer until their
  job ends, so GUI and worker never write the journal at the same
  moment.
- `UndoJournal` is a small QObject: no runner, no dialogs. It holds the
  two stacks, answers `canUndo() / canRedo() / undoText() / redoText()`,
  exposes `pushStep`, `stepForUndo() / stepForRedo()`, `undoTopTitle()`
  and `topStepIsBatchRename()` (a kind check, not a string compare — D7,
  audit-1 finding 12), runs the reversal through an executor that takes
  a `FileOps::Progress &` and returns a per-item outcome list, and emits
  one `changed()` signal on every stack move — `MainWindow` connects it
  to `refreshActions()` exactly as it connects the clipboard's
  (`MainWindow.cpp:152`), and the multi-rename window connects it too,
  to enable and disable its Undo button live (finding 4 of audit 2). The
  outcome lists become `m_dialogs->tell` reports in `MainWindow`.

Rejected: the journal owning the runner (it would need the dialogs and
the parent widget, and the multi-rename window would then undo through a
different path than the menu); records pushed live from the worker into
the journal (a mutex on every record and a half-step visible to the GUI);
the runner knowing about undo (one more concept in a class that already
carries the queue, the questions and the holds).

## §C Decision 2: the data model and the undo/redo semantics

```cpp
// src/ops/UndoJournal.h
class UndoJournal {
public:
    struct Record {
        enum class Kind { Trashed, Copied, Moved, Renamed, Created, NotUndoable };
        Kind kind;
        QString a, b, c;
        bool undone = false;
        //  Trashed:     a = original path,      b = path in the Trash
        //  Copied:      a = from,               b = to (as written),
        //               c = where the copy sits while it is undone —
        //               the path in the Trash, filled by the undo; data
        //               only, never read as "already undone"
        //  Moved:       a = from,               b = to
        //  Renamed:     a = path (new),         b = old name, c = new name
        //  Created:     a = path
        //  NotUndoable: a = why
        //
        //  undone: the record is currently in its pre-operation state.
        //  The undo sets it on the records it reverses; a retry skips
        //  the marked ones; a full undo leaves the whole step marked and
        //  carries it to the redo stack; redo re-applies every record
        //  forward and clears the marks; the D8 drop discards the step.
    };
    struct Step {
        enum class Kind { Copy, Move, Trash, Rename, NewFolder, BatchRename, Other };
        Kind kind;              // what the gate of D7 reads (audit-1 finding 12)
        QString title;          // "Move", "Copy", "Trash", "Rename", "New folder", "Batch rename"
        QList<Record> items;    // in the order the work happened; never trimmed
        bool undoable = true;   // false once a NotUndoable record is appended
    };
    ...
    void pushStep(const QString &title, Step::Kind kind, QList<Record> items); // clears redo, trims to 10
    bool canUndo() const;  bool canRedo() const;
    bool topStepIsBatchRename() const;   // the multi-rename button's gate
    QString undoText() const;  QString redoText() const;   // "Undo Move" / plain "Undo"
    ...
};
```

- **Depth 10 (D2)**: `pushStep` appends and, while the undo stack holds
  more than 10 steps, drops the oldest. The redo stack is cleared by
  every `pushStep` (a new step pushes the redo away, standard).
- **The engine records one record per entry, per kind of write**
  (audit-1 finding 2). `moveEntry`'s cross-volume path calls `copyEntry`
  (`FileOps.cpp:695`), so an unguarded recorder would double-record one
  file as Created + Copied + Moved. The engine gains a `bool m_moving`
  member, set by `Engine::move` for the whole job; every recorder call
  in `copyEntry` is guarded by `!m_moving`. A move then records exactly
  one Moved record per moved entry — a rename-move or a copy+delete
  move alike — and a copy records Created for each folder it made and
  Copied for each file and link. The Trash call of `FileOps::trash`
  records one Trashed record with `pathInTrash`.
- **Undo of a step** walks its records in three phases (audit-1 finding
  1: the general rule is that no press and no Stop ever leaves the old
  target destroyed and the replacement gone for good — between the
  phases whatever is not yet back is in the Trash):
  1. **The replacements first.** Every record that wrote onto or inside
     a Trashed record's original path — a Copied record whose `b` equals
     that path, and the Created and Copied records of a replacement
     folder's tree — is undone first, in reverse record order: copies go
     to the Trash (`c` filled, `undone` set), folders made by the step
     are removed while empty.
  2. **The restores.** Every Trashed record, in record order: the item
     goes back from its trash path to its original path, which the first
     phase has freed.
  3. **The rest, in reverse record order** (the last thing the operation
     did is the first thing undone — the `MultiRenameWindow.cpp:888-891`
     rule): plain Copied records (copies that replaced nothing) go to
     the Trash, Moved records move back, Renamed rename back, Created
     folders are removed while they are still empty. A copied folder
     that replaced nothing was recorded as `Created(folder)` +
     `Copied(entry)` outer-to-inner, so this phase sends the leaves to
     the Trash and removes each folder while it is empty.
  A pass reverses only records whose `undone` is still false; each one
  it reverses it marks. The step keeps **all** of its records, always —
  nothing is removed from a step (audit-2 finding 1).
- **Per-record reversal** (the executor, each item: check, act, report,
  go on):
  - `Trashed`: the item must still be at `b` and `a`'s parent must not
    hold the original name — then one rename `b -> a`. Same volume in
    the normal case (the trash of a volume's files sits on that volume);
    a refusal is a failed item.
  - `Copied` (D5): the copy at `b` goes to the Trash —
    `QFile::moveToTrash(b, &inTrash)` — the record's `c` is set to
    `inTrash` and the record is marked undone. The file is **never
    deleted**: when `QFile::supportsMoveToTrash()` is false, or the move
    fails, the item fails and is reported and the copy stays where it is
    — a REQ-UNDO-011 item, kept in the step for a retry, never a
    `NotUndoable` mark. `c` says where the copy is; `undone` says the
    retry should skip it — the two answer different questions.
  - `Moved`: one rename `b -> a`, **creating first any missing parent
    folders of `a`** (`fs::create_directories` of the parent — the
    emptied shell of a merged move comes back with its files, audit-1
    finding 14); when the file system refuses because the sides are on
    different volumes (a move that was copy+delete,
    `FileOps.cpp:695-702`), copy back and then remove the copy at `b`:
    the copy-back runs `FileOps::copy` with a file-local never-asking
    prompt whose `ask` and `askMerge` return `Cancel` (audit-1 finding 7
    — the engine answers a Cancel with an empty error, the "user
    stopped" contract), an empty error from that call is a failed item
    reported as such, and `b` is removed only after the copied-back item
    is verified to exist at `a`. Without that order a Skip answer could
    leave the executor removing the only copy.
  - `Renamed`: `FileOps::rename(path, oldName)` — the same call the
    window's undo uses today (`MultiRenameWindow.cpp:911`).
  - `Created`: remove the folder only while it is still empty;
    otherwise the item fails. Removed outright, not to the Trash (D5):
    an empty folder holds nothing of the user's, so there is nothing to
    lose; a folder that is not empty fails as before.
- **Undo never overwrites**: before every restore or move-back, the
  target must not exist (the file system's own terms, as `clearTarget`
  checks, `FileOps.cpp:359`); a taken way is a failed item, reported,
  not prompted. Sending a copy to the Trash destroys nothing even when
  the file there is no longer the copy — the user's newer bytes ride
  along in the Trash (D5 says so) — so the never-overwrite rule governs
  the way back, not the way to the Trash.
- **Protected paths**: before every removal, `FileOps::isProtected`
  (`FileOps.cpp:1003-1024`); a protected item fails with the engine's
  own words ("%1 is never deleted."). The executor — and `UndoJournal`
  as a whole — takes a `home` that defaults to `QDir::homePath()`
  (audit-1 finding 8), so the rule is testable against a fake home.
- **Partial undo** (REQ-UNDO-011): a failed item is reported; the walk
  continues; the records the pass reversed are marked `undone` and the
  step keeps **all** its records. Pressing Undo retries exactly the
  unmarked ones. No redo entry is made by a partial undo. The step's
  records alone carry the state a retry needs: a step of only copies
  stopped halfway holds some records marked with `c` filled (already in
  the Trash — the retry skips them by the mark, not by `c`) and some
  unmarked (still to send).
- **Full undo** moves the whole step — every record marked — to the redo
  stack. **Redo** re-applies **every record forward**, clearing the
  marks as it goes: trash the restored item again and record the new
  trash path; for a copied record, move the item back from its recorded
  Trash path `c` to `b` — **never a re-copy from the source**, which may
  be long gone (D5); move, rename, create. A redo's cross-volume
  move-back mirrors the undo's copy-back exactly: the same never-asking
  prompt, the same verify-then-remove (audit-2 finding 7). Every redo
  item runs the same check-act-report rules, including "the way must be
  free": a redo whose `b` is now taken fails for that item. A redo pass
  marks what it re-applied (`undone` cleared); the records still marked
  stay for the redo's own retry.
- **A pass that reverses nothing drops the step** (D8, the
  orchestrator's reading of D6, stated for the owner to see in the plan
  review): when an Undo pass leaves every remaining — unmarked — item
  failed, the reports are told and the step is dropped from the history
  (no redo entry), so the next Undo reaches the step under it. A pass
  that reversed at least one item keeps the step for a retry, as above.
  The same rule on the redo side: a redo pass that re-applies nothing
  drops the step from the redo stack with its reports.
- A `NotUndoable` record marks the whole step (D3: the trash of an old
  target failed or was impossible, so the step destroyed something). A
  marked step is **skipped, not a block** (D6): when Undo reaches it,
  the journal takes it off the history — no redo entry, no reversal —
  and says that it cannot be undone and why (`Dialogs::tell`); the next
  Undo reaches the step under it. The `why` travels in the record's `a`.

## §D Decision 3: the actions, the quick ops, and the multi-rename window

- **The two actions** are made with the window's `make` helper
  (`MainWindow.cpp:216`) as `a.undo` and `a.redo` in `Actions`
  (`MainWindow.h:25-74`), `QKeySequence::Undo` / `QKeySequence::Redo`,
  and are put at the top of the Edit menu (`:562-569`), before `a.cut`,
  with a separator after them. The texts change with the history
  (`undoText()` / `redoText()`), and `refreshActions()` (`:807-835`)
  enables them from the journal, driven by a `changed()` signal the
  journal emits on every stack move — the same shape as the clipboard's
  (`:152`).
- **`QAction::NoRole` on both** (`:256-258` is the precedent). Judged,
  not copied blindly: Qt's text heuristic would give "Undo" and "Redo"
  the system roles and merge them into the application menu on macOS —
  which is idiomatic for a menu-bar app, but here it would remove the
  first two items from the window's own Edit menu and split Undo/Redo
  from the Cut/Copy/Paste that sit in that same menu with `NoRole`
  (SPEC-CLIP-001 fixed exactly that split for the clipboard actions and
  the F5 "Copy", `MainWindow.cpp:242-244`). One menu, one rule: `NoRole`.
- **`Qt::WidgetWithChildrenShortcut` on both**, added to both panes'
  file lists (`:259-264` pattern). Judged: a `QLineEdit` and the editor
  carry their own undo and must keep `Cmd+Z` / `Ctrl+Z` while they have
  the focus (the clipboard actions took the same context for the same
  reason, `:247-249`); the viewer/editor is a separate top-level window
  (`ViewerWindow.cpp:64`), so its text undo and the file undo can never
  fire together, and the window-level risk CLIP-001's H-4 described does
  not arise. With this context, REQ-UNDO-016 holds without a guard.
- **Quick ops are recorded by the pane, not by `FileOps`.** `renameCursor`
  and `newFolder` call `journal.pushStep(...)` after their `FileOps` call
  succeeds (`PaneWidget.cpp:1132`, `:1087`); the pane has the old name,
  the new name and the path at hand, and the quick ops' signatures stay
  as they are. `makeFile` records nothing (out of scope, REQ-UNDO-018).
- **Multi-rename**: `MultiRenameWindow` receives `UndoJournal *` (and
  hands its records in). `renameAll()` appends each successful rename as
  a `Renamed` record and pushes the batch as one step titled "Batch
  rename" of kind `BatchRename` — a non-empty batch only, as the code
  guards today (`MultiRenameWindow.cpp:837-877`, the guard at `:869`;
  audit-2 finding 6). The Undo button (`:483`) stops calling the
  window's own `undo()` and fires one trigger —
  `setUndoTrigger(std::function<void()>)` (audit-1 finding 6) — which
  `MainWindow` wires to the very `undoLast()` the menu's Undo action
  runs: one path only, worker thread, progress window, Stop. The window
  never calls the journal's executor itself. The button follows the
  journal **live**: the window connects `UndoJournal::changed()` and
  sets `setEnabled(journal.topStepIsBatchRename())` from it
  (audit-2 finding 4) — enabled only while the newest step of the
  history is a batch rename, a kind check, not a compare of translated
  titles (D7, audit-1 finding 12) — so it can never undo somebody
  else's step, and it flips by itself while the window stands open and
  a pane pushes a copy or a move. Its tooltip says what it gives — the
  last batch's names back — as today (`MultiRenameWindow.cpp:484`). If
  another multi-rename window renamed after this one, the newest batch
  step is that window's; undoing it is still what the button says, and
  that is accepted (one multi-rename window at a time is the normal
  use). The window's own `m_batches` (`MultiRenameWindow.h:163`) **goes
  away**: two lists of the same facts drift (the journal must reverse
  what the window did; a batch the journal already reversed but the
  window still holds would be renamed back twice), and the result column
  the window shows is carried by the per-row outcomes, not by
  `m_batches`. The window's `undo()` (`:879-933`) and its `Renaming`
  bookkeeping are deleted; the outcome reporting it did (restored /
  restore-failed per row) is driven from the undo outcome the trigger's
  job reports. Nobody in `src/` listens to the window's `filesChanged`
  today and none of this changes that; the panes refresh through their
  own directory watcher (`PaneWidget.cpp:177`, `:189`) and, for the
  journal's own work, through `OperationRunner::finished`.
- **The runner gains one public method**:
  `void run(const QString &title, Work work, Done done = {})` — the
  existing `enqueue` path (`OperationRunner.cpp:373-380`) made callable
  for jobs the window composes itself. It carries a recorder like any
  job (audit-1 finding 4: a composed job's work may report items and a
  composed stop needs a caller's `Progress`); an undo and a redo are
  such jobs whose work never calls the recorder, so they push no step.
  The four built-in enqueue methods (`:222-258`) know their kind and
  pass it with the step; a `run`-job never pushes (audit-2 finding 2).

## §E File-by-file plan (file:line at `320b4c5`, before the edit)

| Site | Today | After |
|---|---|---|
| `src/ops/UndoJournal.h`, `.cpp` (new) | — | the model of §C: `Record` (with `undone`), `Step` (with `Kind`), the two stacks (depth 10), `pushStep`, `canUndo/canRedo/undoText/redoText`, `undoTopTitle`, `topStepIsBatchRename`, `stepForUndo/stepForRedo`, `commitUndo/commitRedo/commitSkipped` (stack moves from an outcome; `commitSkipped` drops a step — a marked one or a dead one — with no redo entry), a `home` member defaulting to `QDir::homePath()` with a setter (audit-1 finding 8), the executor `reverse(step, progress, reports)` / `reapply(step, progress, reports)` — copies go to the Trash and their `c` is filled, redo moves them back from `c`, restores create missing parents; one `changed()` signal on every stack move, connected to `refreshActions` (`MainWindow.cpp:152` pattern) and to the multi-rename window's button |
| `src/ops/FileOps.h:58-75` | `OverwritePrompt` | after it (the class ends at `:75`): `class Recorder { public: virtual ~Recorder() = default; virtual void trashed(from, inTrash); virtual void copied(from, to); virtual void moved(from, to); virtual void renamed(path, oldName, newName); virtual void created(path); virtual void notUndoable(why); }` — all pure virtual with empty default bodies allowed |
| `src/ops/FileOps.h:92-103` | the bulk signatures | each gains `Recorder *recorder = nullptr` as the last parameter, so no caller changes |
| `src/ops/FileOps.cpp:153-246` | `Engine`, its members | a `FileOps::Recorder *m_recorder` and a `bool m_moving = false` beside the prompt and progress members; `Engine::move` sets `m_moving = true` |
| `src/ops/FileOps.cpp:356-380` | `clearTarget`: asks, `fs::remove_all` at `:365` | on the Overwrite path, before the remove: if `QFile::supportsMoveToTrash()` and `QFile::moveToTrash(toQString(to), &inTrash)` succeed, record `Trashed(to, inTrash)`; else remove as before and `recorder->notUndoable(...)` (the Overwrite branch of the merged `decide`) |
| `src/ops/FileOps.cpp:529`, `:659` | the two folder-Replace `fs::remove_all` sites | the same trash-first recording before each (both are behind `decideAboutFolder`'s Replace answer) |
| `src/ops/FileOps.cpp:553` (`create_directory` in `copyEntry`) | the folder a copy creates | `if (!m_moving) recorder->created(toQString(to))` after a successful create — the merge branches record nothing here |
| `src/ops/FileOps.cpp:504` (`QFile::link`), `:587` (`copyFile`) | the writes of a link and of a file | `if (!m_moving) recorder->copied(from, to)` after success, with the final `to` (by value; the Keep-both rewrite has happened in `decide`) |
| `src/ops/FileOps.cpp:684` (`fs::rename` in `moveEntry`), `:695-698` (copy + `remove_all`) | the two ways a move writes | `recorder->moved(from, to)` after either succeeds — one record shape for both (§C); the `!m_moving` guard on `copyEntry`'s own calls is what keeps a cross-volume move single-recorded |
| `src/ops/FileOps.cpp:868-869` (`trash`) | `QString reason; QFile::moveToTrash(path, &reason)` — the out-parameter is `pathInTrash`, misnamed and printed as an error | keep the static call for success (it alone yields `pathInTrash`) and record `Trashed(path, inTrash)`; when it fails, call the instance overload on the same path **only to get a reason** (`QFile file(path); file.moveToTrash(); file.errorString()`, `qfile.h:217` — the instance form returns no location). If that instance call succeeds, the item **is** in the Trash at an unknown location: record `Trashed(path, {})`, mark the step not undoable, count the item as done and go on — no retry of the pair, per H-1's rule (audit-2 finding 5). If it fails too, the job fails with the reason as today |
| `src/ops/OperationRunner.h:60-66` | `Job {title, work, done}` | a `std::shared_ptr<FileOps::Recorder> recorder` member (never null — `run` builds one too, its work just never calls it) and the work signature's fourth parameter `FileOps::Recorder *` |
| `src/ops/OperationRunner.h:38-43` | `copy/move/remove/trash`, `cancel` | unchanged signatures; they build the recorder into the job and know the step kind they push (`Copy`, `Move`, `Other` for remove/trash — a delete records nothing, but the sink's signature carries the kind, audit-2 finding 2); new public `run(title, work, done)` per §D |
| `src/ops/OperationRunner.h:93-117` | the queue, the two member groups | the step sink is **not** stored in either group: `void setStepSink(std::function<void(const QString &title, UndoJournal::Step::Kind, QList<UndoJournal::Record>)>)` is a member declared after the hold group with its own comment (the groups stay as the merges left them); the sink carries the kind, which the enqueue methods know and a `run`-job never supplies (it never pushes) |
| `src/ops/OperationRunner.cpp:129-191` (`Bridge`) | `Progress` + `OverwritePrompt` | gains `FileOps::Recorder` as a third base, forwarding to the job's recorder; the recorder calls sit after the hold and cancel checks (the order at `:139-142`) |
| `src/ops/OperationRunner.cpp:222-258` | the four enqueue methods | each builds a recorder into its job and remembers its kind for the sink |
| `src/ops/OperationRunner.cpp:394-422` (finished handler) | error, done, finished, hold end, next | the step sink is called with `(job.title, job.kind, records)` when the recorder holds anything, before `emit finished()` (`:410` — the panes must refresh after the step exists); OPS-001's hold-end block at `:411-421` stays |
| `src/app/MainWindow.h:25-74` | `Actions` | `QAction *undo = nullptr; QAction *redo = nullptr;` after `paste`; `UndoJournal *undoJournal() const` |
| `src/app/MainWindow.cpp:118-131` | the runner, the clipboard | `m_undoJournal(new UndoJournal)` beside them; the step sink set on the runner; handed to the panes in `addPane()` (`:195`) and to `MultiRenameWindow::open` at `:306` |
| `src/app/MainWindow.cpp:216` (`make`) | the action factory | `a.undo` and `a.redo` made with `QKeySequence::Undo` / `QKeySequence::Redo`, tool tips per the helper, `setMenuRole(QAction::NoRole)` (`:256-258` pattern) and the `WidgetWithChildrenShortcut` + `files()->addAction` loop of `:259-264`; handlers call `undoLast()` / `redoLast()` |
| `src/app/MainWindow.cpp:562-569` | the Edit menu | `edit->addAction(a.undo); edit->addAction(a.redo); edit->addSeparator();` before `a.cut` |
| `src/app/MainWindow.cpp:807-835` (`refreshActions`) | the enabled state | `a.undo->setEnabled(m_undoJournal->canUndo()); a.undo->setText(m_undoJournal->undoText());` and the redo pair |
| `src/app/MainWindow.cpp` (new private) | — | `undoLast()` / `redoLast()`: take the step from the journal, `m_runner.run(title, work, done)` with a work lambda that calls the journal's executor and a `Done` that reports the per-item failures with `m_dialogs->tell`, commits the stack move, and lets the runner's `finished` (`:155-159`) refresh both panes |
| `src/panels/PaneWidget.h:128-176` | the quick ops | `setUndoJournal(UndoJournal *)` beside `setFileClipboard`; `UndoJournal *m_undoJournal = nullptr;` |
| `src/panels/PaneWidget.cpp:1132` (`renameCursor`) | `FileOps::rename(path, *name, &error)` | after success: `m_undoJournal->pushStep(tr("Rename"), Kind::Rename, {Record::renamed(newPath, oldName, *name)})` |
| `src/panels/PaneWidget.cpp:1087` (`newFolder`) | `FileOps::makeFolder(...)` | after success: `pushStep(tr("New folder"), Kind::NewFolder, {Record::created(path)})` |
| `src/tools/MultiRenameWindow.h:133`, `:163` | `Renaming`, `m_batches` | both removed; the constructor and `open` (`:315-321`) gain `UndoJournal *` (called from `MainWindow.cpp:306`); `setUndoTrigger(std::function<void()>)` beside it (audit-1 finding 6); the window connects the journal's `changed()` for the button's live state (audit-2 finding 4) |
| `src/tools/MultiRenameWindow.cpp:483-484`, `:652`, `:879-933` | the Undo button, the emptiness check, `undo()` | the button fires the trigger and follows `journal.topStepIsBatchRename()` from the `changed()` connection for its enabled state (the tooltip at `:484` stays); `undo()` is deleted; the outcome reporting is driven by the trigger's job result; `filesChanged` keeps its emitter and its lack of listeners (§D) |
| `src/tools/MultiRenameWindow.cpp:837-877` (`renameAll`) | appends to `m_batches` | collects `Renamed` records and pushes the batch — **a non-empty batch only**, as the guard at `:869-871` does today (audit-2 finding 6); the rest of the function (outcomes, `filesChanged`) stays |
| `CMakeLists.txt:50-57`, `:145-146` | `src/ops/*` in `app_core`; `APP_TESTS`, 17 names | `src/ops/UndoJournal.cpp`, `src/ops/UndoJournal.h` beside them; `undojournal` added (18 names, 18 programs) |
| `tests/undojournal.cpp` (new) | — | the journal and executor tests of §F-M1 (no real Trash needed: a fake trash folder is just a folder in the temp tree, and the journal's `home` setter takes a fake home) |
| `tests/fileops.cpp:23-92` (`Answers`, `Recorder`) | the scripted prompt (now `Answer`-shaped), the progress recorder | a `JournalRecorder : FileOps::Recorder` that appends into a `UndoJournal` the test inspects; every test that undoes a copy or touches the real Trash runs under `RC_TEST_TRASH=1` (D5 made undo-of-a-copy a Trash operation) |
| `tests/operationrunner.cpp:63-100`, `:142-168` | the fixture; 20 slots | the Bridge recorder handed through a running job; the composed stop test of M3 |
| `tests/mainwindow.cpp:93`, `:170-234` | the fixture; 49 tests | 6 new slots; `theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane` (`:1117-1140`) and `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons` (`:1729-1755`) updated for the two actions and the separator at the top of the Edit menu (§H H-9) |
| `tests/multirename.cpp:164-196` | 27 tests + init | 1 new slot (the batch into the journal, undone through the trigger, outliving the window); the existing undo tests keep passing — the window's undo still works, now through the journal |
| `tests/panewidget.cpp:231-291` | 46 tests + `initTestCase` | 2 new slots (rename and new-folder recording + undo) |

## §E.1 The undo walk, in one place

1. `Step step = journal.stepForUndo();` (empty -> the action is disabled,
   so this cannot run).
2. If the step is marked (`!step.undoable`): `m_dialogs->tell(tr("Undo"),
   tr("%1 cannot be undone: %2.", step.title, why))` — the `why` is the
   marked record's `a` — and `commitSkipped()` drops the step (no redo
   entry, no reversal); return. The next Undo reaches the step under it
   (D6).
3. The replacements first (§C phase 1): every unmarked record that wrote
   onto or inside a Trashed record's original path, in reverse record
   order — copies to the Trash (`c` filled, marked), step-made folders
   removed while empty.
4. The restores (§C phase 2): every Trashed record, in record order —
   check the item is at `b`, check `a` is free, rename `b -> a`; a
   failure is reported and the record stays unmarked for a retry.
5. The rest (§C phase 3), in reverse record order: plain copies to the
   Trash, moves back (parents created as needed), renames back, created
   folders removed while empty. Records already marked `undone` are
   skipped — the retry's resume; a `Copied` record the pass reverses
   gets its `c` filled and its mark set (D5).
6. `Progress`: the executor ticks once per item (`done` = items handled,
   `total` = records in the step), so the runner's window appears for
   large steps and Stop works at item boundaries (what is done stays
   done).
7. Outcome: no failed items -> the whole step — every record marked —
   moves to the redo stack; some failed but at least one item was
   reversed -> the step keeps **all** its records, the reversed ones
   marked, the reports are told, no redo entry, and the next press
   retries the unmarked ones; **nothing was reversed** (every remaining
   unmarked item failed) -> the reports are told and the step is dropped
   from the history, no redo entry (D8). Both panes refresh through
   `OperationRunner::finished` (`MainWindow.cpp:155-159`).

Redo is the same walk with the forward application (§C) and the stacks
exchanged: it re-applies **every record** and clears the marks; a partial
redo keeps the marked-rest records on the redo stack; D8's
nothing-reapplied rule drops the step there too.

## §F Milestones (RED -> GREEN)

Rules for every milestone: write the test first, build, record the
failure in `progress.md` §E.2, then the code. A compile error is accepted
as the first RED for a new API. Before the first edit, the run builds and
runs `test_undojournal`, `test_fileops`, `test_operationrunner`,
`test_panewidget`, `test_multirename` and `test_mainwindow` and records
the real before-counts (the static counts of `research.md` §6 are
declarations, not run results: fileops 45, operationrunner 20,
mainwindow 49 tests, panewidget 46 tests, multirename 27 tests at
`320b4c5`). Every expected total is "before + N new".

### M0 — the trash probe (no repository change)

A throw-away Qt program outside the repository (compiled in a temp
folder against the project's Qt 6.10.3, deleted afterwards, as CLIP-001's
clipboard probe was), run twice: with `QT_QPA_PLATFORM=offscreen` and
with the default macOS platform.

1. Print `QFile::supportsMoveToTrash()`.
2. Write a temp file with known bytes; `QFile::moveToTrash(p, &inTrash)`;
   print the result, `inTrash`, and whether `inTrash` is empty.
3. `QFile::rename(inTrash, p)`; check the bytes and the name are back.
4. Repeat for a temp folder. Record what the Trash does to a duplicated
   name (macOS appends " 2") — the restore uses the recorded path, so it
   must not matter, and the probe records it.
5. Also probe the failure path: `moveToTrash` on a path that cannot be
   trashed, then the instance overload's `errorString()` for the same
   path (`qfile.h:217`) — what the failure message of M3 will print —
   and whether the instance call can succeed where the static one
   failed (if it can, the §E trash row's unknown-location rule
   applies: `Trashed(path, {})`, the step not undoable).
6. State plainly: **Windows is unprobed** — everything Windows-side is
   taken from the documentation.

Gate: the probe's output is recorded in `progress.md` §E.2. If `inTrash`
comes back empty offscreen, the trash-recording tests run only where it
is filled (the `RC_TEST_TRASH=1` gate gains a probe result note), and M3's
trash sites are still built as specified — the header is unambiguous.

### M1 — `UndoJournal` (AC-001, AC-004, AC-008, AC-014, AC-015, AC-017, AC-019)

RED: `tests/undojournal.cpp` + the `CMakeLists.txt` entries. Build fails:
no `ops/UndoJournal.h`. Tests (temp trees, a fake "trash" folder — the
journal only ever holds paths, and no test below sends a live copy to
the Trash: the copy records that stand for already-undone items carry
`c` and their mark set, and the other records are not copies — so no
real Trash is needed and nothing is gated; the protected-path test uses
the journal's `home` setter with a fake home):

| Test | Notes |
|---|---|
| `stepsAreKeptInTheOrderTheyArePushedAndTrimmedAtTen` | 13 pushed "S1".."S13" (the stack holds "S4".."S13"); a 14th is pushed: the trim drops "S4" and the stack holds "S5".."S14"; the redo-clearing of a push is shown in its own scenario — one undo first (redo holds "S13"), then the push clears it (audit-2 finding 3); `undoText()` follows |
| `aTrashedRecordIsRestoredByNameAndContent` | the record `Trashed(a/one.txt, fakeTrash/x)`, the file moved to the fake trash by the test; undo puts it back, bytes equal |
| `aMovedRecordGoesBackAsAMove` | content and original folder restored; the source name taken -> failed item; and the merged-move case: the original parent folder missing -> the executor creates it and the file comes back inside it |
| `anItemThatCannotBeUndoneIsReportedAndTheStepCanBeRetried` | two records, the first's target taken: reported, the second reversed and marked, the step keeps BOTH records; after the obstacle is cleared, Undo retries the unmarked one and finishes the step; no redo entry meanwhile. Variants: a gone trash item; the Trash refusing a copied record (D5); and the D5 mix — a half-undone copy step whose first record is marked (`c` filled, the test moved that file to the fake trash itself) and whose remaining records are `Created`: the retry skips the marked record and removes the empty folders |
| `aPartialUndoThenRedoReappliesBothRecords` | the two-record step with the first blocked: the first undo marks only the second; the retry finishes the first; the step — both records marked — moves whole to redo; **Redo re-applies both records** and clears both marks (audit-2 finding 1: the redo must not re-apply a truncated step) |
| `aStepThatReversesNothingIsDropped` | a step whose every remaining unmarked item fails (the gone-trash variant, nothing else in it): the reports are told and the step is dropped — the next undo reaches the step under it; no redo entry (D8) |
| `aMarkedStepIsSkippedAndSaidSo` | a `NotUndoable` record; `undoText()` still names it; undo reports it, drops the step with no redo entry, and the next Undo reaches the step under it (D6) |
| `undoNeverOverwrites` | a `Trashed` record whose original path is taken by a newer file: the item fails, the newer file's bytes are untouched (fake trash) |
| `nothingProtectedIsRemoved` | a `Created` record inside a fake home; the journal's `home` is set to that fake; the executor refuses with the engine's words |

GREEN: `UndoJournal.{h,cpp}` per §B-§C and §E.1. Expected:
`Totals: <before 0> + 9 passed, 0 failed, 0 skipped`.

### M2 — the quick paths and the multi-rename window (AC-010, AC-011, AC-023)

Files: `PaneWidget.{h,cpp}`, `MultiRenameWindow.{h,cpp}`,
`MainWindow.{h,cpp}` (journal ownership, `undoLast`/`redoLast`, the
runner's `run`), `tests/panewidget.cpp`, `tests/multirename.cpp`.
**No `FileOps`; `OperationRunner` gains only the additive public `run` —
a new method that rewrites no line of the merged code (§0).**

RED:

| File | Test | Notes |
|---|---|---|
| panewidget | `undoOfARenameGivesTheNameBack` | rename via the pane's dialog script; the test drives the journal directly — `stepForUndo()`, the executor, `commitUndo()` — because a pane test has no `MainWindow`; the name is back |
| panewidget | `undoOfANewFolderRemovesItWhileItIsEmpty` | new folder, undo (same direct drive), gone; then a folder with a file put in: the item is reported, the folder stays |
| multirename | `aBatchGoesIntoTheJournalUndoesThroughItAndOutlivesItsWindow` | two batches renamed; the window's Undo button (the trigger) undoes the newest batch through the journal; with the window open, a pane pushes a copy and the button flips to disabled (`changed()` -> `topStepIsBatchRename()`), and back under a fresh batch step (audit-2 finding 4); the window closed, the app-level undo (driven directly) gives the first batch's names back |

GREEN: §E's pane, window and multi-rename edits. Expected: panewidget
`before + 2`, multirename `before + 1`, each `0 failed`.

### M3 — the recorder in `FileOps`, the Trash-first replace, the parameter fix (AC-002, AC-003, AC-005, AC-006, AC-007, AC-009, AC-012, AC-013)

**The whole run is on merged `main` (§0), so the engine edits land on
the merged shapes of §0.1.** Files: `FileOps.{h,cpp}`,
`OperationRunner.{h,cpp}`, `tests/fileops.cpp`,
`tests/operationrunner.cpp`.

RED, `tests/fileops.cpp`:

| Test | Notes |
|---|---|
| `theRecorderSeesEveryItemAndTheNameActuallyWritten` | a copy of two items, the second clashing and answered Keep both (`Answer{KeepBoth}`); the recorder holds two records, the second with `report 2.pdf` as its `to` |
| `undoOfACopySendsTheCopiesToTheTrashAndNothingElse` | `RC_TEST_TRASH=1` — undoing a copy is a Trash operation (D5). Copy two files, undo the step: both copies are in the Trash (the records hold where), the sources and the target folder's other files untouched; nothing deleted |
| `undoOfACopiedFolderSendsOnlyWhatTheCopyMadeToTheTrash` | `RC_TEST_TRASH=1`; a copied folder tree; undo sends exactly the tree to the Trash, the folder shells removed while empty; then a merged copy (a folder over a folder with one shared name answered Overwrite): one undo press restores the overwritten file from the Trash, sends the added entries to the Trash, and leaves the folder and the rest in place (audit-1 finding 1: no second press) |
| `aReplacedFileIsBackAfterOneUndoPress` | `RC_TEST_TRASH=1`; a clashing copy answered Overwrite; one undo press: the old bytes are back at the name and the replacement is in the Trash (audit-1 finding 1) |
| `aReplacedFolderIsBackAfterOneUndoPress` | `RC_TEST_TRASH=1`; CLASH-001's folder Replace; one undo press: the old folder and its contents are back |
| `undoOfATrashPutsTheFilesBack` | `RC_TEST_TRASH=1`; the existing trash test's shape (`tests/fileops.cpp:459-487`), plus the restore |
| `aCrossVolumeMoveRecordsOneMovedRecord` | `MoveOptions{renameOnSameVolume=false}` (the copy+delete path, `FileOps.cpp:695-702`); the recorder holds exactly one Moved record per moved entry — no Created and no Copied beside it (audit-1 finding 2); undo puts the file back at the source and clears the copy at the target |

RED, `tests/operationrunner.cpp`:

| Test | Notes |
|---|---|
| `aStepStopsWhereAComposedJobStops` | **Audit-1 finding 4: the stop is a composed job through the new `run(title, work, done)`** — the work lambda wraps the Bridge's progress in a counting stopper (the `stopAfter` shape of `tests/fileops.cpp:55-73`) and calls `FileOps::copy` with it. `run` carries a recorder like any job, so the finished handler pushes the partial step; the test reads it: one Copied record per file written, nothing for the rest. An undo and a redo push nothing only because their work never calls the recorder |

GREEN: the recorder class, the signature widening (default null — every
existing call site compiles unchanged), `m_moving` and the guarded
`copyEntry` calls, the `clearTarget` and folder-Replace trash-first
sites, the `trash()` parameter fix (the static call kept for
`pathInTrash`, the instance overload only for the failure reason, the
succeeded-instance case recorded as `Trashed(path, {})` with the step
marked not undoable), the `Job::work` fourth parameter, the Bridge
forwarding, the finished-handler step sink with the kind. Expected:
fileops `before + 7`, operationrunner `before + 1`, each `0 failed`
(skips only where `RC_TEST_TRASH` is unset).

### M4 — the actions (AC-016, AC-018, AC-020, AC-021, AC-022, AC-024)

Files: `MainWindow.{h,cpp}`, `tests/mainwindow.cpp`. Six slots, six
mainwindow ACs — the mapping is the table's first column. The tests that
undo something use a **move** step (a move's undo and redo are renames,
no Trash), so they stay ungated; undoing a real copy is AC-006's gated
business.

RED:

| Test | AC | Notes |
|---|---|---|
| `theEditMenuOpensWithUndoAndRedo` | AC-020 | the Edit menu's first two actions are `actions().undo` and `actions().redo`, a separator third, the clipboard three fourth to sixth, a second separator, then the three text copies (the pointers compared — 10 items, 2 separators, §H H-9); both carry `QKeySequence::Undo` / `QKeySequence::Redo`; both `QAction::NoRole`; both in the panes' file lists with the `WidgetWithChildrenShortcut` context |
| `undoAndRedoNameTheStepAndFollowTheHistory` | AC-021 | empty -> disabled and the text is "Undo"/"Redo"; after a move the text names it and Undo is enabled; after the undo, Redo is enabled and names the step, Undo disabled |
| `undoRunsAsAnOperationAndRefreshesBothPanes` | AC-016 | a move undone; both listings show the state before; the runner was busy (`QSignalSpy` on `finished`) |
| `redoAppliesTheStepAgainAndANewStepClearsIt` | AC-018 | a move undone, redone: the file is back at the target; then a second operation clears the redo and disables Redo |
| `theEditorKeepsItsOwnUndo` | AC-022 | an editor open on a file (F4, `ViewerWindow::editor()`, `src/viewer/ViewerWindow.h:26`); type, `pressSequence(w, "Ctrl+Z")` (`tests/mainwindow.cpp:50-54`) — the text undoes, the document's modified state follows the text, no operation ran, the journal is unchanged |
| `deleteForGoodLeavesNoStep` | AC-024 | one file moved, another erased for good; the history holds one step (the move); Undo moves the file back, and the erased file stays gone |

GREEN: §E's MainWindow edits; the two existing Edit-menu tests updated
(they are this SPEC's to update: the menu gains two actions and a
separator at its top). Expected: mainwindow `before + 6`, with the two
updated slots still passing.

### M5 — the sweep

1. `cmake --build build` — exit 0.
2. Every binary of §E's test plan offscreen, "before + N" each.
3. `RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure
   --timeout 120` — `100% tests passed, 0 tests failed out of 18`.
4. The 5x stability run of `test_mainwindow` (keyboard tests flake
   first).
5. `git diff --name-only -- src tests CMakeLists.txt` — exactly §J.
6. `git diff -- src/panels/PaneWidget.cpp | grep -c makeFile` — 0 (no
   recording of a new file).
7. Evidence into `progress.md` §E.2, the §E.3 signal.

## §G Self-Verification

| Check | Command | Expected |
|---|---|---|
| Before-counts | the six binaries run before the first edit | the real figures in `progress.md` §E.2 |
| Build | `cmake --build build` | exit 0 |
| Journal | `QT_QPA_PLATFORM=offscreen ./build/bin/test_undojournal 2>&1 \| grep Totals` | `9 passed, 0 failed, 0 skipped` |
| FileOps | `… ./build/bin/test_fileops …` | `<before + 7> passed, 0 failed`, skips only without `RC_TEST_TRASH` |
| Runner | `… ./build/bin/test_operationrunner …` | `<before + 1> passed, 0 failed, 0 skipped` |
| Pane | `… ./build/bin/test_panewidget …` | `<before + 2> passed, 0 failed, 0 skipped` |
| Multi-rename | `… ./build/bin/test_multirename …` | `<before + 1> passed, 0 failed, 0 skipped` |
| Window | `… ./build/bin/test_mainwindow …` | `<before + 6> passed, 0 failed, 0 skipped` |
| Suite | `cmake --build build && RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120` | `0 tests failed out of 18` |
| Scope | `git diff --name-only -- src tests CMakeLists.txt` | exactly the files of §J |
| New file not recorded | `git diff -- src/panels/PaneWidget.cpp \| grep -c makeFile` | 0 |

## §H Hazards and their handling

- **H-1 The trash probe fails offscreen or on macOS.** M0 answers before
  any code depends on it. If `pathInTrash` is not filled in a given
  environment, the trashed record cannot be made there: `FileOps::trash`
  records `Trashed(path, {})` and the step is marked not undoable for
  that item (the REQ-UNDO-010 machinery, applied at recording time) —
  no code path silently assumes a path it does not have. The same rule
  covers the audit-2 finding 5 case: the static call failed but the
  instance call (made only for the reason) succeeded — the item is in
  the Trash at an unknown path, so the record is `Trashed(path, {})`
  and the step is not undoable; there is no retry of the pair.
- **H-2 Windows is unprobed.** The Recycle Bin layout, Qt's reported
  path there, and per-drive behaviour are documentation facts. The
  restore is a same-volume rename by construction; if Windows reports a
  cross-volume path, the item is reported as failed — never a wrong
  restore. A Windows probe is the first Windows run's business.
- **H-3 The emptied shell of a merged move comes back.** The engine
  removes the shell it emptied (`FileOps.cpp:627`, `:653`); the Moved
  records hold the moved entries, and the executor creates any missing
  parent folder of an original path before its rename
  (`fs::create_directories`, §C) — so undoing the whole step brings the
  source folder back with its files in it, as the user expects
  (audit-1 finding 14). A partially undone step leaves the shell
  existing with part of its files back; the retry brings the rest.
  Recorded as the designed outcome, not a risk any more.
- **H-4 The replace pair and the walk.** A replace step holds a Trashed
  record and the replacement's records for the same path (a file) or
  the same tree (a folder); §C's three phases pair them by recorded
  paths so that one press restores the old and Trash-homes the new
  (audit-1 finding 1). If a Stop lands between the phases, whatever is
  not yet back is in the Trash — nothing is destroyed, and the next
  press continues with the restore. The pairing is by recorded paths, so
  a rename of the replacement between operation and undo (by hand or by
  another job) breaks the pair: the restore then fails its free-path
  check and is reported, per REQ-UNDO-011. Accepted.
- **H-5 Undo of a copy depends on the Trash.** Settled as D5: what a
  copy wrote goes to the Trash, never deleted, and the record keeps the
  trash path for the redo. Where the Trash is unavailable, full or
  read-only, those items fail and are reported and the step keeps them
  for a retry (REQ-UNDO-011) — there is no fallback to deletion, ever.
  On such a system undo of copies is impossible, and the app says so
  item by item instead of destroying files.
- **H-6 The records' paths are strings; the world moved on.** Every
  reversal checks at use (the item where the record says it is, the way
  free) and reports what fails (REQ-UNDO-011). A symlink at a recorded
  path counts as "something is there" (`fs::exists(fs::symlink_status)`,
  the engine's own check, `FileOps.cpp:359`).
- **H-7 The two mutexes.** The recorder buffers in the job's own object;
  neither `m_mutex` nor `m_holdMutex` is taken by journal code (the
  merged hold `@MX:WARN` at `OperationRunner.cpp:317` stands). The
  records cross to the GUI thread in the finished handler, as the error
  string does.
- **H-8 The multi-rename window's Undo button only undoes a batch**
  (D7). The button is enabled only while the newest step of the history
  is a batch rename (`topStepIsBatchRename()`, a kind check), following
  `UndoJournal::changed()` so the state is live while the window stands
  open (audit-2 finding 4), disabled otherwise, so it can never undo a
  copy, a move or any other step; its tooltip says it gives the last
  batch its names back (`MultiRenameWindow.cpp:484`). If another
  multi-rename window renamed after this one, the newest batch step is
  that window's — undoing it is still what the button says; accepted,
  one multi-rename window at a time being the normal use. The window is
  non-modal (`MultiRenameWindow.cpp:319`), which is exactly why the gate
  is needed, and its undo goes through the one trigger `MainWindow`
  wires to `undoLast()` (§D). Documented in the window's `@MX:NOTE`.
- **H-9 The Edit-menu tests belong to this SPEC.** Both Edit-menu tests
  read the menu's head, not only the first one:
  `theEditMenuHoldsCutCopyAndPasteAndF5StaysTheOtherPane`
  (`tests/mainwindow.cpp:1117-1140`, `edit->actions().mid(0, 3)`) and
  `theEditMenuAndTheContextMenuOfferTheThreeWithoutKeysOrButtons`
  (`:1729-1755`: `editActions.size() == 7`, `mid(0, 3)` the clipboard
  three, the separator at index 3, `mid(4)` the text copies). With Undo,
  Redo and a separator at the top the menu holds **10 items**: Undo,
  Redo, separator (index 2), the clipboard three at `mid(3, 3)`,
  separator (index 6), the three text copies at `mid(7, 3)`. Both tests
  are updated in M4 to that shape — not left broken. The context-menu
  half of the second test and the key-row check (8 buttons) are
  untouched by this SPEC and keep their assertions.
- **H-10 The `RC_TEST_TRASH` gate.** Without it the trash and copy-undo
  tests skip; the totals must be stated with and without the variable
  (`research.md` §6, `tests/fileops.cpp:464-466`).
- **H-11 Line numbers move.** The figures here are `320b4c5`'s;
  re-read before each edit (§0.1 is the checklist).

## §I Residual risks (not fixed here)

- R-1: the completion order of steps. Two overlapping jobs record in
  completion order, which is the disk's order; a quick op pushed between
  a bulk job's start and end sits older than the job's step even if the
  quick op finished later. The window between is human-scale; accepted.
- R-2: a replace pair whose replacement was renamed by hand between the
  operation and the undo (H-4): the pairing fails, the restore is
  reported as a failed item, the step keeps it for a retry. The Trash
  still holds everything; accepted.
- R-3: a restored folder's dates. The trash preserves them; the rename
  back preserves them; no dates are re-set. Nothing to do.
- R-4: `README.md` and `.moai/project/product.md` are updated in the
  sync phase, not here.

## §J Files to modify

- `[ADD] src/ops/UndoJournal.h`, `src/ops/UndoJournal.cpp`
- `[ADD] tests/undojournal.cpp`
- `[MODIFY] src/ops/FileOps.h`, `src/ops/FileOps.cpp`
- `[MODIFY] src/ops/OperationRunner.h`, `src/ops/OperationRunner.cpp`
- `[MODIFY] src/app/MainWindow.h`, `src/app/MainWindow.cpp`
- `[MODIFY] src/panels/PaneWidget.h`, `src/panels/PaneWidget.cpp`
- `[MODIFY] src/tools/MultiRenameWindow.h`, `src/tools/MultiRenameWindow.cpp`
- `[MODIFY] CMakeLists.txt` (`:50-57`, `:145-146`)
- `[MODIFY] tests/fileops.cpp`, `tests/operationrunner.cpp`,
  `tests/mainwindow.cpp`, `tests/multirename.cpp`, `tests/panewidget.cpp`
- Not modified: `src/app/Dialogs.*` (no new dialog; the reports go
  through the existing `tell`), `src/panels/FileView.*`,
  `src/panels/FileModel.*`, `src/viewer/*`, `src/tools/*` other than
  `MultiRenameWindow.*`, `resources/`, `README.md` (sync phase).

## §K MX tag plan

Depth: thorough (a new class with a file-system executor, an engine-wide
recorder seam, a destructive path changed to a non-destructive one).

- `@MX:WARN` above the `clearTarget` trash-first branch and the two
  folder-Replace sites: the old target now survives in the Trash; when
  the Trash is unavailable the remove is as before and the step is
  marked not undoable — do not let a failed trash pass silently as a
  plain overwrite.
- `@MX:WARN` on `UndoJournal`'s executor: undo never overwrites and
  never deletes — a copy goes to the Trash and its record's `c` is
  filled, a created folder is removed only while empty, a restore and a
  move-back need a free way and create missing parents, and nothing
  `isProtected` holds (against the journal's `home`) is touched; a
  failure is an item outcome, not an error, and no Copied record is
  ever undone with `fs::remove`.
- `@MX:ANCHOR` on `UndoJournal::Record`: the five record kinds, their
  `a/b/c` meanings and the `undone` mark — `c` is data (where an undone
  copy sits), `undone` is state (what a retry skips and a redo clears);
  the journal holds paths only, and the path written (not the path asked
  about) is what lands here.
- `@MX:NOTE` on the engine's `m_moving` guard: `copyEntry` records only
  when it is not working for a move, or a cross-volume move would carry
  Created + Copied + Moved records for one file.
- `@MX:NOTE` at the two actions: `NoRole` keeps Undo/Redo in the window's
  own Edit menu beside Cut/Copy/Paste; `WidgetWithChildrenShortcut` is
  what leaves the fields' and the editor's own text undo alone.
- `@MX:NOTE` on the runner's `run(title, work, done)`: it carries a
  recorder like any job; an undo or a redo pushes no step only because
  its work never calls the recorder.
- `@MX:NOTE` at `MultiRenameWindow`'s Undo button: it fires the trigger
  `MainWindow` wires to `undoLast()`, follows `changed()` for its live
  enabled state and is enabled only while `topStepIsBatchRename()`
  holds; the window keeps no batch list of its own and never calls the
  executor itself.

## §L Git environment

Tier L: Route B (PR route) per `spec-workflow.md` — the run happens on
its own branch, created when the run starts
(`git worktree add ../rust-commander-spec-undo-001 -b
feat/SPEC-UNDO-001-undo-redo`), with a PR at the end, cut from `main` at
the HEAD of §0's header. The SPEC documents the run writes
(`progress.md`, a changed `acceptance.md`) go to `main` from the main
checkout, committed by path, never on the branch (the SPEC take-on
rule). Before the first edit: re-read §0.1 if `main` has moved.

## §M Exclusions ("What NOT to build")

- A persisted journal, more than 10 steps, a history window, per-item
  undo inside a step, "undo all".
- Undo of delete-for-good, of an editor save, of a new file, of the
  Duplicates window's removals, of a checksum overwrite; Finder "Put
  Back" integration.
- Any change to `Dialogs`, `FileView`, `FileModel`, the key row, the
  tool bar row, the context menu list, `resources/`.
- Anti-patterns: recording at the question instead of at the write (the
  Keep-both path would journal the wrong name); a mutex per record
  (buffer per job instead); undo that asks questions (a taken way is a
  failed item); a second batch list in `MultiRenameWindow`; journal code
  that takes `m_mutex` or `m_holdMutex`; a fixed `QTest::qWait` where a
  `QTRY_*` fits; recording `copyEntry`'s writes while the engine is
  moving (`m_moving` guards it, audit-1 finding 2); comparing translated
  titles for the D7 gate (`topStepIsBatchRename()`, audit-1 finding 12);
  reading `c` as "already undone" instead of the `undone` mark
  (audit-2 finding 1).
