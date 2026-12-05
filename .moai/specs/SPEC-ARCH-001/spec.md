---
id: SPEC-ARCH-001
title: "Compress and extract archives"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.5.0 target"
module: "src/ops/Archives, src/ops/OperationRunner, src/app/MainWindow, src/panels/PaneWidget"
lifecycle: spec-anchored
tags: "archives, compress, extract, zip, tar, libarchive, safety, zip-bomb, operationrunner"
tier: L
depends_on: [SPEC-OPS-002]
---

# SPEC-ARCH-001 — Compress and extract archives

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), on the roadmap's brief, a read-only research pass over `main` at `f36c839` and public documentation for the library decision; the owner's interview was not run — the open decisions are recorded as recommended defaults in `plan.md` and `progress.md` |

## §A Overview

A file manager that copies, moves and renames anything cannot yet put a
set of files into an archive, or take one apart. Sending a folder to
someone means reaching for another program; opening what arrives means
the same. The roadmap counts archives among the gaps — "All of it,
including Compress" — and splits the work: this SPEC compresses and
extracts; `ARCH-002` (later) opens archives as folders in a pane.

This SPEC adds:

- **Compress** the selection, from the context menu, into a **.zip**
  or a **.tar** beside the files, named after the selection (a number
  added when the name is taken), and **selected when it is ready**.
- **Extract** a recognised archive **here** (its contents into the
  folder shown), **into a new folder named after the archive** (each of
  several selected archives into a folder of its own), or **into the
  other panel**.
- The safety rules the brief names, as requirements: extracting stops
  and leaves nothing behind when the disk is nearly full or when an
  archive would unpack far beyond its size (more than 200 times its
  own size, 10 GB or more, or a million entries); an entry that fails
  the name or type checks — a `..` component under either separator, an
  absolute, drive-letter or UNC path, a name Windows forbids (a
  trailing space or dot, a reserved device name), a symlink or
  hardlink entry, an entry the archive marks encrypted — is refused
  before anything is written; nothing that is already there is replaced
  without the clash question; the new archive and the extracted folder are written under
  a temporary name and take their real names only when they are
  complete.
- Long jobs report **bytes** (so the operations window's speed line
  works), pause and stop like every other job through
  `OperationRunner`; the stop rules are stated per mode: a stopped
  compress leaves no archive, a stopped extract into its own folder
  leaves nothing at the real name, and a stopped extract here keeps
  what is done, as a stopped copy does.

### Problem statement

As the user, I want to mark some files and make a .zip or a .tar of
them right where they are, and to unpack an archive that arrives into
the folder it sits in, into a folder of its own, or into the pane
across the window — knowing that a poisoned archive cannot write
outside where I send it, that a full disk stops the work cleanly
instead of leaving half of it behind, and that anything already there
is asked about, not overwritten.

### Goals

- The everyday formats, honestly: ZIP read and write, TAR read and
  write, `.tar.gz` read. No 7-Zip or RAR yet — `ARCH-002`'s brief.
- The operations machinery the app already has — queue, Pause, Stop,
  the operations window, the clash question — is what the new jobs
  use; nothing parallel is built.
- Safe by construction: nothing is written at its real name until the
  job is complete, and every path that comes out of an archive is
  checked before anything is written.
- Double-click on an archive still opens it with its application;
  the panes do not enter archives in this SPEC.

## §B Background

- **Nothing archive-related exists in the app.** Grepped
  `compress|extract|archive` over `src/`, `tests/`, `CMakeLists.txt`,
  `README.md`: only the Updater, which shells out to `ditto` and
  PowerShell's `Expand-Archive` for its own self-update
  (`src/app/Updater.cpp:226-274`) — a precedent for system helpers,
  not a starting point for archive work. `QZipReader`/`QZipWriter` are
  private Qt headers and `qCompress` writes a Qt-only zlib blob, so
  Qt alone cannot close even the ZIP half
  (`research.md` §6, sources listed there).
- **The library is libarchive, compiled from source into the build**
  (vendored tree preferred; the decision, the comparison table and
  what they lost to are `research.md` §6 and `plan.md` §B, where the
  open choice is marked for the owner). It reads ZIP/TAR (+filters) and
  writes ZIP/TAR under a 2-clause BSD licence; it exposes every
  entry's path, type and size before anything is written, which is
  what the safety requirements need; static into `app_core`, it costs
  the four packages, both deployers, the NSIS installer and CI
  nothing.
- **Jobs go through `OperationRunner`** (`src/ops/OperationRunner.{h,cpp}`):
  a job is a title, a `std::function<bool(FileOps::Progress &,
  FileOps::OverwritePrompt &, QString *error)>` and a `Done` callback
  (`OperationRunner.h:78-85`, `:36`); `copy` and `move` are enqueued
  exactly so (`OperationRunner.cpp:132-150`), one at a time on
  `QtConcurrent::run` (`:400`). Pause holds at every report
(`:255-303`), Stop at the next one (`:44-50`); `Done` runs on the
GUI thread (`:383-385`), and `MainWindow` refreshes both panes on
every `finished` (`MainWindow.cpp:177-181`).
- **The report carries bytes** since SPEC-OPS-002:
  `tick(done, total, bytesDone, bytesTotal, current)`
  (`FileOps.h:59-63`), which the operations window's speed line reads
  (`OperationsWindow.h:36-38`). A compress reports input bytes read
  against the selection measured first; an extract reports
  uncompressed bytes written against the archive's listed total.
- **The clash question is ready**: `FileOps::Existing` with KeepBoth
  and Rename (`FileOps.h:14-37`), `OverwritePrompt` per target and
  once per folder (`:67-82`), the GUI dialog with Replace / Skip /
  Keep both / Rename… / the "all" answers (`Dialogs.cpp:87-140`,
  `askMerge` `:174`), and `FileOps::nextFreeName` for "report 2.zip"
  (`FileOps.h:133`, `FileOps.cpp:993-1011`). The Bridge the runner
  hands every job is both the progress and the prompt
  (`OperationRunner.cpp:28`).
- **The house's stop-and-clean precedent**: a big file's chunked copy
  removes the partial file when it is stopped — "not half a file"
  (`FileOps.cpp:477-481`) — and the engine measures the whole job
  before it writes (`measure`, `FileOps.cpp:110-140`, `begin`
  `:241-251`). The archive engine follows both shapes, and removes a
  whole temporary output, not only the last file.
- **Where the commands hang**: the window's actions reach the panes'
  context menus through `setMenuActions` (`MainWindow.cpp:548-556`,
  `PaneWidget.cpp:633-636`, `fillContextMenu` `:650-657`) and the File
  menu by hand (`MainWindow.cpp:590-611`); `refreshActions` decides
  what is enabled (`:868-903`). The selection pattern — marks, or the
  row under the cursor — is `deleteSelected` (`PaneWidget.cpp:1528-1548`);
  "the other pane" is `transfer`'s rule (`MainWindow.cpp:850-866`).
  What the selection produces is chosen with `m_selectNext` +
  refresh, as `newFolder` does (`PaneWidget.cpp:1458-1479`).
- **Free space** is a call away: `Shell::freeBytes(path)`
  (`src/ops/Shell.h:34`), -1 when unknown.
- **Recognition is by suffix**: .zip, .tar, .tar.gz, .tgz in this
  SPEC; double-click keeps opening with the application
  (`PaneWidget::openCursor`, `PaneWidget.cpp:1415-1436`) until
  `ARCH-002` changes that on purpose.
- The test ground: `tests/archives.cpp` (new) after `tests/fileops.cpp`'s
  engine-first shape (`ScriptedDialogs`, `tests/helpers.h:90-132`);
  `tests/operationrunner.cpp`'s `Fixture` (`:65-102`) and `waitPaused`
  (`:118-147`); `tests/mainwindow.cpp`'s `Fixture` (`:95-152`). No test
  uses a system tool: roundtrip fixtures are written by the code under
  test, the hostile entries (a `..` path under either separator, an
  absolute path, a drive-letter head absolute and relative, a UNC head,
  a name with a trailing space or dot, a reserved device name, a
  symlink, a hardlink, an entry marked encrypted) are committed byte
  arrays (`research.md` §7, `plan.md` §I). Baselines re-measured
  2026-12-05 on `main` at `9bdc7f4` (the TABS `efb7a99` and COLS
  `7e5cc5d` merges in; the plan-phase numbers at `f36c839` moved with
  them): `test_fileops` 47/0/1, `test_operationrunner` 23/0/1,
  `test_mainwindow` 58/0/0, `test_panewidget` 66/0/0,
  `test_operationswindow` 10/0/1, suite 18/18 (`research.md` §7).

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/ops/Archives.{h,cpp}`,
`tests/archives.cpp`, `third_party/zlib/`, `third_party/libarchive/`,
`resources/icons/file-archive.svg`;
`[MODIFY]` `src/ops/OperationRunner.{h,cpp}`,
`src/app/MainWindow.{h,cpp}`, `src/app/AboutDialog.{h,cpp}` (the About
box's component list gains the two libraries),
`src/panels/PaneWidget.{h,cpp}`,
`CMakeLists.txt` (third-party glue included),
`resources/resources.qrc`, `resources/licenses/` (the library's
licence texts), `tests/operationrunner.cpp`, `tests/mainwindow.cpp`.

Acceptance summary (Given-When-Then in `acceptance.md` §D — twelve
criteria over twenty-four tests; none run yet):

| AC | REQ | test program · tests | status |
|---|---|---|---|
| AC-001 | 001 | archives · theNamingRuleNamesTheArchiveAfterTheSelection; mainwindow · compressActionsActOnTheSelectionAndSelectTheArchive | planned |
| AC-002 | 002 | archives · compressTarWritesATarTheSameWay | planned |
| AC-003 | 003 | archives · compressZipWritesARealZipBesideTheSelection, compressProgressReportsBytesOfASelectionMeasuredFirst | planned |
| AC-004 | 004 | archives · extractHereAsksAboutWhatIsInTheWay, keepBothAndRenameWorkOnAnExtract; mainwindow · extractHereUnpacksIntoThePaneShown | planned |
| AC-005 | 005 | archives · extractToItsOwnFolderCompletesUnderATempName; mainwindow · extractEachSelectedArchiveIntoItsOwnFolder | planned |
| AC-006 | 006 | mainwindow · extractToTheOtherPaneUnpacksThere | planned |
| AC-007 | 007 | archives · pathsThatEscapeTheDestinationAreRefused, aSymlinkEntryRefusesTheExtract, anEncryptedEntryRefusesTheExtract | planned |
| AC-008 | 008 | archives · aNearlyFullDiskRefusesBeforeWriting | planned |
| AC-009 | 009 | archives · anArchiveThatUnpacksTooFarIsRefused | planned |
| AC-010 | 010 | archives · extractToItsOwnFolderAsksNothingInside (with AC-004's two slots) | planned |
| AC-011 | 011 | operationrunner · aCompressJobRunsThroughTheQueueAndCanBeStopped, anExtractJobStopsAndLeavesNothingBehind; archives · aStoppedCompressLeavesNoArchive, aStoppedExtractHereKeepsWhatIsDone | planned |
| AC-012 | 012 | archives · theSuffixRuleRecognisesTheListedSuffixes, gzipArchivesAreRecognisedAndExtracted; mainwindow · theExtractActionsFollowTheSuffixOfTheRow | planned |

- **REQ-ARCH-001** — When the user chooses Compress to .zip for the
  selection (the marks, or the row under the cursor), an archive named
  after the selection shall be written **beside the files** — in the
  folder shown: one item is named after it (a file without its last
  extension, a folder by its name), several items after the folder
  shown; **when** that name is taken, the next free numbered name
  ("name 2.zip") shall be used without asking; the archive shall be
  written under a temporary name and carry its real one only when it
  is complete; and **when** the job ends, the archive shall be the
  pane's selected row.
- **REQ-ARCH-002** — When the user chooses Compress to .tar, the same
  rules shall produce a TAR archive under the same naming rule, with
  the `.tar` extension.
- **REQ-ARCH-003** — The archive shall hold what the selection names:
  files and folders with their contents, folders walked to the depth
  the file system allows (links stored as links, not followed), each
  item at the archive's root, several items side by side. The archive
  itself — and its temporary form — shall never be part of what is
  read. The work shall be **measured before anything is written**, and
  every report shall carry the input bytes read against that measure.
- **REQ-ARCH-004** — When the user chooses Extract here for one
  recognised archive, its contents shall be unpacked into the folder
  shown, each entry under the path the archive gives it; **when** an
  entry lands on something that is already there, the clash question
  shall be asked for it (Replace, Skip, Keep both, Rename, and the
  "all" answers), and **when** a folder of the archive lands on a
  folder of the same name, the folder question shall be asked once per
  folder, as a copy asks it. Whether something is "already there" is
  what the platform's own existence check answers, as
  `FileOps::nextFreeName`'s is (`FileOps.h:128-133`): on a file system
  that matches names case-insensitively (macOS, Windows), an entry
  whose name differs from what is there only by case lands on it and
  is asked about; on a case-sensitive one it is written beside it.
- **REQ-ARCH-005** — When the user chooses Extract to its own folder
  for one or more recognised archives, each archive shall be unpacked
  into a new folder named after the archive's base name (without the
  archive extension), inside the folder shown; **when** that folder's
  name is taken, the next free numbered name shall be used, as
  REQ-ARCH-001 numbers a taken archive name; the folder shall be built
  under a temporary name and carry its real one only when its archive
  is completely unpacked; nothing inside it shall be asked about —
  nothing there can be in the way.
- **REQ-ARCH-006** — When the user chooses Extract to the other pane
  for one recognised archive, its contents shall be unpacked by the
  rules of REQ-ARCH-004 into the other pane's folder (the same pane
  pair rules as Copy use); **while** both panes show the same folder,
  the command shall be disabled.
- **REQ-ARCH-007** — Before anything of an extract is written, every
  entry of the archive shall have been checked in the listing pass.
  The check splits each entry's path on **both** separators (a `\` is
  treated as a `/` before the split, on every platform — the split is
  the engine's own, not `fs::path`'s platform-dependent one, so the
  same archive is judged the same on macOS, Windows and Linux), strips
  one trailing separator (the folder marker the formats carry), and
  requires every component to pass `FileOps::isAllowedName`
  (`FileOps.h:126` — the house's name rules, the strictest of the
  platforms) with no component left empty. **When** an entry's path
  fails that check — which refuses at least: a `..` component with
  either separator (`../evil.txt`, `..\evil.txt`), an absolute path (a
  leading `/` or `\`), a drive-letter head absolute or drive-relative
  (`C:\evil.txt`, `C:evil.txt`), a UNC head (`\\server\share\evil.txt`),
  a component that ends in a space or a dot, a reserved device name
  (`CON`, `PRN`, `AUX`, `NUL`, `COM1`–`COM9`, `LPT1`–`LPT9`, under
  their own name or before an extension, as `CON.txt`); **when** the
  entry is a symlink or a hardlink (a link entry's target cannot
  escape, and no later entry can be written through it, because the
  refusal precedes every write); **when** the archive marks the entry
  encrypted (`archive_entry_is_encrypted`, with
  `archive_read_has_encrypted_entries` beside it); or **when** the
  entry is anything else that is not a plain file or a folder — the
  job shall be refused with an error naming the entry, and nothing
  shall have been written at the destination.
- **REQ-ARCH-008** — **When** free space on the destination's volume
  is less than the archive's total uncompressed size plus a margin of
  64 MiB, an extract shall be refused before anything is written;
  **when** space runs out while it runs (the free-space check at the
  reports fails, or a write fails for lack of space), the job shall
  end as a failure, the partial output shall be removed — entirely
  for an extract into its own folder, and as far as the job's own
  writes reach for an extract into the folder shown (REQ-ARCH-011).
- **REQ-ARCH-009** — **When** an archive would unpack to more than
  200 times its own size, or to 10 GB or more, or holds more than
  1,000,000 entries, an extract shall be refused before anything is
  written; **when** the listing cannot tell the sizes, the same limits
  shall be enforced on the running totals and shall end the job with
  the partial output removed entirely.
- **REQ-ARCH-010** — Nothing that is already at the destination shall
  be replaced, skipped or kept without the clash question, asked on the
  GUI thread through the job's prompt, with the answers
  `FileOps::Existing` carries; an extract into its own fresh folder
  (REQ-ARCH-005) shall ask nothing inside it, its only question being
  the one nobody asks — the name it starts from.
- **REQ-ARCH-011** — A compress and an extract shall run as
  `OperationRunner` jobs: queued one at a time with the rest, pausable
  and stoppable as OPS-001 says, listed in the operations window with
  every report carrying bytes; **when** a compress is stopped, the
  temporary archive shall be removed so that no archive is left;
  **when** an extract into its own folder is stopped or fails,
  everything it wrote under its temporary name shall be removed, so
  that nothing stands at the real name; **when** an extract into the
  folder shown is stopped, what is done shall stay and the entry being
  written shall be removed, as a stopped copy keeps what is done
  (`FileOps.cpp:477-481`); **when** such an extract fails part-way
  (space or limits), what the job itself wrote shall be removed, so
  that nothing the job wrote remains — an original that a Replace
  answer removed before the write is not restored, as in a copy whose
  Replace fired (`FileOps.cpp:372-378`).
- **REQ-ARCH-012** — The app shall recognise an archive by its suffix:
  `.zip`, `.tar`, `.tar.gz` and `.tgz` (case-insensitive). **While**
  the row under the cursor (or the one marked item) is a recognised
  archive, the Extract here and Extract to the other pane actions
  shall be enabled; **while** every marked item is one, Extract to its
  own folder shall be enabled; otherwise they shall be disabled. A
  double-click on an archive shall keep opening it with its
  application, as today.

## §D Constraints

- The library is libarchive compiled from source into the build, with
  zlib beside it (`plan.md` §B; the choice is marked there for the
  owner). Static into `app_core`: no change to either
  deployer, the NSIS installer, the four packages or the CI's Qt
  install (`ci.yml:51`, `:293` stay as they are) — verified reasoning
  in `research.md` §6.
- Formats in this SPEC: ZIP write (deflate) and read; TAR write
  (ustar/pax) and read; `.tar.gz` read. No gzip/bzip2/xz/zstd writing,
  no 7-Zip, no RAR — `ARCH-002`'s ground.
- Every job goes through `OperationRunner` and reports through
  `FileOps::Progress`; `FileOps` itself is not modified, and the
  archive engine does not reach into `FileOps`' `Engine` — it reuses
  the public shapes (`Existing`/`Answer`, `OverwritePrompt`,
  `nextFreeName`, `Totals`, `Progress`) and follows the rules of
  `SPEC-OPS-002` its jobs must follow (`research.md` §4).
- The clash questions are the ones the app already asks
  (`Dialogs.{h,cpp}` unmodified); an extract into its own folder asks
  nothing inside (REQ-ARCH-005, REQ-ARCH-010).
- Nothing that an extract or a compress has written stands at its real
  name before the job is complete (the temporary-name rule of
  REQ-ARCH-001/005/011); what a stopped or failed job wrote is removed
  entirely.
- A double-click does not enter an archive (`PaneWidget::openCursor`
  untouched); the panes show no archive contents — `ARCH-002`.
- The run starts from a `main` that carries `SPEC-OPS-002` (it does,
  `5316d24`) and, for the shared files, waits for `SPEC-THUMB-001` to
  merge — the one wait left: `SPEC-TABS-001` merged at `efb7a99` and
  `SPEC-COLS-001` at `7e5cc5d` while this plan was under audit
  (`plan.md` §0). Not a `depends_on` — the edits are textual, but the
  regions are shared.
- All tests run offscreen (`CMakeLists.txt:154`); one new test program
  (`tests/archives.cpp`); the suite's bound stays `ctest --timeout
  120` — no test waits on a real long archive, and none uses a system
  tool (`research.md` §7).

## §E Non-Functional Requirements

- A report at least every entry and every chunk of a file, so Stop and
  Pause take hold within one 1 MiB chunk or one entry, as a copy's do.
- The listing pass of an extract reads the archive's headers once and
  keeps per-entry records (path, type, size, compressed offset); no
  entry's content is held in memory beyond the chunk being written.
- The measure of a compress is one walk of the selection before the
  first byte is written; nothing is read twice that need not be.
- The GUI thread never blocks on archive work: the questions are the
  runner's existing hand-off, and the window answers while a job runs.
- A million-entry archive stays a listing of a million small records;
  nothing quadratic on the listing pass.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md` §D. Expected
totals are written as "before + N new" against the baselines measured
on 2026-12-05 and re-measured the same day on `main` at `9bdc7f4`
(`acceptance.md` head; `research.md` §7): `test_fileops` 47/0/1,
`test_operationrunner` 23/0/1, `test_mainwindow` 58/0/0,
`test_panewidget` 66/0/0, `test_operationswindow` 10/0/1, suite 18/18.

- **AC-001** (REQ-ARCH-001) — Compress to .zip names the archive after
  the selection by the rule (one item, several, taken names numbered),
  writes it beside the files and selects it when done. Tests:
  `theNamingRuleNamesTheArchiveAfterTheSelection` (archives),
  `compressActionsActOnTheSelectionAndSelectTheArchive` (mainwindow).
- **AC-002** (REQ-ARCH-002) — Compress to .tar produces a TAR under
  the same rules. Test: `compressTarWritesATarTheSameWay` (archives).
- **AC-003** (REQ-ARCH-003) — A compress holds every selected item and
  folder's contents (links as links), never the archive itself, and
  reports input bytes of a selection measured before writing. Tests:
  `compressZipWritesARealZipBesideTheSelection`,
  `compressProgressReportsBytesOfASelectionMeasuredFirst` (archives).
- **AC-004** (REQ-ARCH-004) — Extract here unpacks into the folder
  shown and asks about what is in the way, per entry and per folder,
  including a name that differs from what is there only by case where
  the file system matches case-insensitively. Tests:
  `extractHereAsksAboutWhatIsInTheWay`,
  `keepBothAndRenameWorkOnAnExtract` (archives),
  `extractHereUnpacksIntoThePaneShown` (mainwindow).
- **AC-005** (REQ-ARCH-005) — Extract to its own folder builds a
  folder named after the archive under a temporary name, numbers a
  taken name, and asks nothing inside. Tests:
  `extractToItsOwnFolderCompletesUnderATempName` (archives),
  `extractEachSelectedArchiveIntoItsOwnFolder` (mainwindow).
- **AC-006** (REQ-ARCH-006) — Extract to the other pane unpacks into
  the other pane's folder. Test: `extractToTheOtherPaneUnpacksThere`
  (mainwindow).
- **AC-007** (REQ-ARCH-007) — An entry whose path fails the name
  check — a `..` component with either separator, an absolute path, a
  drive-letter or UNC head, a trailing space or dot, a reserved device
  name — or a symlink or hardlink entry, or an entry marked encrypted,
  refuses the extract before anything is written, with the entry
  named. Tests: `pathsThatEscapeTheDestinationAreRefused`,
  `aSymlinkEntryRefusesTheExtract`, `anEncryptedEntryRefusesTheExtract`
  (archives).
- **AC-008** (REQ-ARCH-008) — A nearly full destination refuses before
  writing, and a space shortage that appears mid-job ends the job as a
  failure with what it wrote removed; the free-space source is
  injected. Test: `aNearlyFullDiskRefusesBeforeWriting` (archives).
- **AC-009** (REQ-ARCH-009) — An archive past the ratio, size or entry
  limits is refused; the limits are the brief's numbers. Test:
  `anArchiveThatUnpacksTooFarIsRefused` (archives).
- **AC-010** (REQ-ARCH-010) — The clash answers do what they do in a
  copy, and an extract into its own folder asks nothing inside. Tests:
  `extractHereAsksAboutWhatIsInTheWay`, `keepBothAndRenameWorkOnAnExtract`,
  `extractToItsOwnFolderAsksNothingInside` (archives).
- **AC-011** (REQ-ARCH-011) — The jobs run through the runner with
  bytes on every report; a stopped compress leaves no archive, a
  stopped extract into its own folder leaves nothing, and a stopped
  extract here keeps what is done. Tests:
  `aCompressJobRunsThroughTheQueueAndCanBeStopped`,
  `anExtractJobStopsAndLeavesNothingBehind` (operationrunner),
  `aStoppedCompressLeavesNoArchive`, `aStoppedExtractHereKeepsWhatIsDone`
  (archives).
- **AC-012** (REQ-ARCH-012) — The suffix rule, the actions that follow
  it, and `.tar.gz` extracting; a double-click still opens with the
  application (asserted indirectly: `openCursor` is untouched —
  `acceptance.md` §D.4). Tests: `theSuffixRuleRecognisesTheListedSuffixes`,
  `gzipArchivesAreRecognisedAndExtracted` (archives),
  `theExtractActionsFollowTheSuffixOfTheRow` (mainwindow).

| AC | Requirement | Test |
|---|---|---|
| AC-001 | REQ-ARCH-001 | `theNamingRuleNamesTheArchiveAfterTheSelection` (archives), `compressActionsActOnTheSelectionAndSelectTheArchive` (mainwindow) |
| AC-002 | REQ-ARCH-002 | `compressTarWritesATarTheSameWay` (archives) |
| AC-003 | REQ-ARCH-003 | `compressZipWritesARealZipBesideTheSelection`, `compressProgressReportsBytesOfASelectionMeasuredFirst` (archives) |
| AC-004 | REQ-ARCH-004 | `extractHereAsksAboutWhatIsInTheWay`, `keepBothAndRenameWorkOnAnExtract` (archives), `extractHereUnpacksIntoThePaneShown` (mainwindow) |
| AC-005 | REQ-ARCH-005 | `extractToItsOwnFolderCompletesUnderATempName` (archives), `extractEachSelectedArchiveIntoItsOwnFolder` (mainwindow) |
| AC-006 | REQ-ARCH-006 | `extractToTheOtherPaneUnpacksThere` (mainwindow) |
| AC-007 | REQ-ARCH-007 | `pathsThatEscapeTheDestinationAreRefused`, `aSymlinkEntryRefusesTheExtract`, `anEncryptedEntryRefusesTheExtract` (archives) |
| AC-008 | REQ-ARCH-008 | `aNearlyFullDiskRefusesBeforeWriting` (archives) |
| AC-009 | REQ-ARCH-009 | `anArchiveThatUnpacksTooFarIsRefused` (archives) |
| AC-010 | REQ-ARCH-010 | `extractToItsOwnFolderAsksNothingInside` (archives), with AC-004's two slots |
| AC-011 | REQ-ARCH-011 | `aCompressJobRunsThroughTheQueueAndCanBeStopped`, `anExtractJobStopsAndLeavesNothingBehind` (operationrunner), `aStoppedCompressLeavesNoArchive`, `aStoppedExtractHereKeepsWhatIsDone` (archives) |
| AC-012 | REQ-ARCH-012 | `theSuffixRuleRecognisesTheListedSuffixes`, `gzipArchivesAreRecognisedAndExtracted` (archives), `theExtractActionsFollowTheSuffixOfTheRow` (mainwindow) |

## §G Out of Scope

### Out of Scope — formats
- Writing gzip, bzip2, xz or zstd (no `.tar.gz` compressing in this
  SPEC — `.tar` and `.zip` are the written formats); writing, listing
  or extracting 7-Zip and RAR: `ARCH-002`'s brief carries them.
- Password-protected and encrypted archives — their support is out of
  scope; the behaviour on encountering one is REQ-ARCH-007's refusal
  before anything is written —, split/multi-volume archives, archive
  comments and per-entry metadata beyond dates and permissions.
- A format or compression choice of the user's: Compress to .zip and
  Compress to .tar are fixed commands (the brief names two formats,
  not a dialog).

### Out of Scope — browsing archives as folders
- Opening an archive in a pane, entering it, extracting by drag or by
  copy out of a listing, browsing as a virtual folder: `ARCH-002`,
  which this SPEC only prepares by recognising the suffixes.
- A double-click that opens an archive in the app: it keeps opening it
  with its application, as today.

### Out of Scope — operations machinery
- Undo of a compress or an extract (`UNDO-001`'s ground); Put Back of
  what an extract replaced (the clash question decides before the
  write, as in a copy).
- A per-entry log window, an extract preview, a choice of encoding for
  entry names; speeds and time-left are the operations window's own
  concern and come from the bytes every report carries.
- Compression level and format options in Settings; no settings keys
  of any kind are added.

### Out of Scope — related code
- `FileOps`, `Dialogs`, the tools, the Updater (its `ditto`/
  `Expand-Archive` self-update stays as it is), `README.md` (the sync
  phase updates it), and any change to the CI workflow, the deployers
  or the installer beyond what the vendored third-party glue in
  `CMakeLists.txt` needs (none is expected — `research.md` §6).

## §H References

- `research.md` — evidence with `file:line`, the library comparison
  and its sources, the OPS-002 rules a job must follow, the measured
  baselines, what M0 must confirm.
- `plan.md` — decisions, file-by-file plan, tests, milestones,
  hazards, the open choices marked for the owner.
- `acceptance.md` — the scenarios, quality gate, definition of done.
- `spec-compact.md` — the same SPEC, short.
- `.moai/plans/roadmap.md` — the ARCH-001 brief (Stage F) and the
  ARCH-002 note ("Archive browsing … extract comes first").
- `SPEC-OPS-002` — the operations window and the bytes-every-report
  rule its jobs follow; `SPEC-OPS-001` — Pause and Stop.
- `SPEC-CLASH-001` — the Keep both / Rename / Merge answers this
  SPEC's extract reuses.
- libarchive and zlib documentation/licence texts — the sources listed
  at the foot of `research.md`.
