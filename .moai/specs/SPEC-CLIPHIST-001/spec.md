---
id: SPEC-CLIPHIST-001
title: "Clipboard history: the last 50 copies, in memory only"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (manager-spec)
priority: P2
phase: "v0.5.0 target"
module: "src/ops/ClipboardHistory, src/app/ClipboardHistoryWindow, src/app/MainWindow, src/app/Settings, src/panels/PaneWidget"
lifecycle: spec-anchored
tags: "clipboard, history, privacy, conceal, transient, pause, clear, search, in-memory, only-this-app"
tier: L
depends_on: [SPEC-THUMB-001]
---

# SPEC-CLIPHIST-001 — Clipboard history: the last 50 copies, in memory only

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (manager-spec) | Initial draft (plan-phase); the interview was replaced by the roadmap brief plus this plan's recommended defaults (plan.md §S), which the owner may overrule |
| 2026-12-05 | MoAI (manager-spec) | Revision after plan-audit iteration 1 (FAIL, 0.85; 2 BLOCKING, 3 MAJOR, 5 MINOR), findings applied in place: §F's status column set to what is true, the THUMB-001 overlap statement corrected to the branch's real diff, the baselines re-measured on the merged `main` (58 / 66 / 4, 18 programs) and made M0-relative, tier M → L (≈1,070 lines), the privacy narration split into its marked-copy and oversize-copy forms, the only-this-app poll made read-nothing, and the five minor findings applied |

## §A Overview

Rust Commander has a file clipboard (`SPEC-CLIP-001`), but no memory of
what was copied. A path copied as text two steps ago, a picture copied
in another program, a set of files copied in Finder — each is gone the
moment the next copy replaces it. Managers of this family keep a list:
Total Commander's clip collector, and Ferry, which keeps the last 50
things copied, in this app and in every other.

This SPEC adds that list, **in memory only**:

- every copy that lands on the system clipboard — text, files, or a
  picture, copied here or in any other program — is kept as the newest
  of at most **50** items, each with its kind and the moment it was
  copied; copying the same thing again moves the existing item to the
  top instead of adding a second one;
- from the history window: search the list, copy an item again, copy a
  files item into the active pane, save a text or picture item as a
  file, delete one item, clear the whole list, and pause the recording;
- nothing is ever written to disk: the list lives while the app runs
  and is gone when it quits;
- the privacy rules are requirements, not options: what an application
  marks as secret or transient is **never** kept, a copy made by a
  password manager that marks its copies (the nspasteboard and Windows
  conventions) is therefore left out, the owner may keep **only what
  was copied in this app**, and the owner may switch the history off.

The roadmap brief also asked for "an exclusion list of apps". The
research found that Qt cannot tell which application copied (neither
platform plugin exposes it; macOS has no public API at all —
`research.md` §4), so that one item is out of scope here, and the
rules above carry the privacy load instead (`plan.md` §S-1 records the
decision for the owner).

### Problem statement

As the user, I want the last things I copied — here and in other
programs, as text, files or pictures — to be kept for the session in
one searchable list that never touches the disk, so that a copy from
three steps back is one shortcut away, and so that nothing a password
manager marked as secret is ever kept.

### Goals

- One listener that runs while the window is open, on macOS and
  Windows, and records every copy it is allowed to record.
- A window with the list, a search field and the actions, opened by
  `Ctrl+Shift+V`, from the Edit menu, or from a button in each pane's
  tool bar row.
- Privacy that is not a setting someone can forget: secret and
  transient marks are never kept, and memory is the only storage.

## §B Background

- The app's clipboard is `FileClipboard`
  (`src/ops/Clipboard.h:15-72`): a copy publishes local-file URLs to
  the system clipboard, a cut never publishes
  (`src/ops/Clipboard.cpp:83-102`, `:25-32`), and foreign writes are
  heard through `QClipboard::dataChanged`
  (`src/ops/Clipboard.cpp:104-119`). The new module sits beside it and
  changes none of this.
- The window writes text to the system clipboard itself in three
  places — Copy path and name, Copy name, Copy path — all through
  `PaneWidget::putTextOnClipboard()`
  (`src/panels/PaneWidget.cpp:1744-1752`).
- Qt announces a clipboard change with `dataChanged`; on macOS the
  Cocoa plugin emits it only for the app's own writes and when the app
  becomes active again (`research.md` §2, Qt source), so a Qt-only
  history must also poll — reading `mimeData()` re-syncs the macOS
  pasteboard, which is what the poll's fingerprint comparison needs.
- Secret and transient marks are visible on Windows in
  `QMimeData::formats()` (custom formats come through as
  `application/x-qt-windows-mime;value="…"`) and become visible on
  macOS when the app registers a `QUtiMimeConverter` (Qt 6.5) that
  maps the nspasteboard marker UTIs to private MIME names
  (`research.md` §3). Which applications copied is not visible at all
  (`research.md` §4).
- Where the history is reached from: the Edit menu today ends with the
  copy-text group (`src/app/MainWindow.cpp:620-627`), the pane tool
  bar row is the list built in `MainWindow::createActions()`
  (`src/app/MainWindow.cpp:559-582`) and shown through
  `PaneWidget::setActions` (`src/panels/PaneWidget.cpp:554`), and
  every tool of the window is one `QAction` made by the `make` helper
  (`MainWindow.cpp:263-276`). Two tests pin the Edit menu today: one
  pins only the menu's first three actions
  (`tests/mainwindow.cpp:1294`), and one pins the whole menu — exactly
  seven actions, one separator, ending with the three copy-text
  actions (`:1899-1904`) — so the history's menu item updates that
  second test's expectations (plan.md §I, AC-016).
- Settings are one INI store with write-through one-line accessors
  (`src/app/Settings.cpp:76-83`, `:126-133`); `Ctrl+Shift+V` is used
  by no shortcut today (grepped).
- The offscreen test platform keeps the clipboard inside the test
  process (`research.md` §2), so tests feed the history through an
  injectable source (`inspect(const QMimeData *)`) and the two own-copy
  methods, never through a second application.

## §C Requirements (GEARS)

Delta markers: `[ADD]` `src/ops/ClipboardHistory.{h,cpp}`,
`src/app/ClipboardHistoryWindow.{h,cpp}`, `tests/cliphist.cpp`,
`resources/icons/clipboard-list.svg`, `resources/icons/pause.svg`;
`[MODIFY]` `src/app/MainWindow.{h,cpp}`, `src/app/Settings.{h,cpp}`,
`src/panels/PaneWidget.{h,cpp}`, `CMakeLists.txt`,
`resources/resources.qrc`, `tests/mainwindow.cpp`.

- **REQ-CLIPHIST-001** — While the history is on and not paused, when
  a copy lands on the system clipboard (made by this app or by any
  other program), the store shall keep it as the newest item of a list
  that holds at most 50 items, with its content, its kind and the
  moment of the copy; when the content equals the newest item's, the
  store shall move that item to the top with a fresh moment instead of
  keeping a second copy of it; a cut of the app's file clipboard shall
  never be recorded.
- **REQ-CLIPHIST-002** — The store shall read each copy as exactly one
  kind: **files** when it carries a local-file URL, otherwise
  **picture** when it carries an image, otherwise **text**; a files
  item shall keep its local paths, a picture item its picture, and a
  text item its text.
- **REQ-CLIPHIST-003** — When a copy carries a secret or
  machine-made mark — `org.nspasteboard.ConcealedType`,
  `org.nspasteboard.TransientType` or
  `org.nspasteboard.AutoGeneratedType` on macOS, or
  `Clipboard Viewer Ignore`, `ExcludeClipboardContentFromMonitorProcessing`
  or `CanIncludeInClipboardHistory` on Windows — the store shall not
  record it and shall leave the list as it was.
- **REQ-CLIPHIST-004** — The history shall live in memory only: no
  item, and no part of an item, shall ever be written to disk or to
  the settings store; when the app quits the list shall be gone, and
  when the app starts again the list shall be empty.
- **REQ-CLIPHIST-005** — When a copy is over the size the store keeps
  — text over 1 MiB of UTF-8, a picture whose decoded pixels exceed
  16 MiB, or more than 100 paths in a files item — the store shall not
  record it and shall leave the list as it was.
- **REQ-CLIPHIST-006** — While the owner has paused the history, the
  store shall keep its items and shall record nothing; the pause shall
  be stored and shall hold for the next start.
- **REQ-CLIPHIST-007** — When the owner switches the history off, the
  store shall empty the list and record nothing until it is switched
  on again; the switch shall be stored and shall hold for the next
  start.
- **REQ-CLIPHIST-008** — While the owner has set the history to keep
  only what was copied in this app, a change of the system clipboard
  made by another program shall not be recorded, and the copies of
  this app — its file copies and its three text copies — shall be.
- **REQ-CLIPHIST-009** — When the user types in the history window's
  search field, the list shall show only the items whose text answers
  to the typed characters as a plain, case-insensitive substring — a
  text item by its content, a files item by its paths and names, a
  picture item by its word "Picture" and its pixel size — and clearing
  the field shall bring the whole list back.
- **REQ-CLIPHIST-010** — When the user asks to copy an item again, the
  window shall put that item's content back on the system clipboard:
  a text item as text, a files item as local-file URLs, a picture item
  as a picture.
- **REQ-CLIPHIST-011** — When the user asks to bring a files item into
  the active pane, the window shall put the item's paths on the app's
  file clipboard as a copy and run the active pane's paste, so that the
  paste rules of `SPEC-CLIP-001` — a folder is not pasted into itself,
  gone sources are skipped and told, what is already there is left
  out — apply to it as to any other paste.
- **REQ-CLIPHIST-012** — When the user asks to save a text or picture
  item as a file, the window shall ask for a name (offered from the
  item), write a text item as UTF-8 ending `.txt` and a picture item
  as PNG ending `.png` into the folder the active pane shows, ask
  before replacing a file that is already there, and have both panes
  refreshed afterwards; a files item shall offer no save.
- **REQ-CLIPHIST-013** — When the user deletes an item of the history,
  the store shall drop that item and keep the others; when the user
  clears the history, the store shall drop every item.
- **REQ-CLIPHIST-014** — When the user presses `Ctrl+Shift+V`, chooses
  the Edit menu's clipboard-history item — placed after the copy-text
  group — or presses the history button of a pane's tool bar row, the
  window shall show one history window for the whole app, non-modal,
  raised when it is already open, listing the items newest first, each
  as its kind, a one-line preview and the moment it was copied.

## §D Constraints

- `FileOps` and `OperationRunner` are not modified; the save-as-file
  write is a small direct write of its own, asked first, and a
  paste-into-the-pane goes through the existing
  `FileClipboard::copy` + `PaneWidget::paste()` path
  (`src/ops/Clipboard.h:22`, `src/panels/PaneWidget.h:221`).
- `src/ops/Clipboard.{h,cpp}` is not modified: the file clipboard's
  semantics of `SPEC-CLIP-001` — including that a cut never publishes,
  and that module's settled decisions — stand unchanged.
- No fuzzy matching: the search is a plain case-insensitive substring,
  as `SPEC-CLIP-001` settled for this app's matching.
- No new thread: the listener and its poll timer run on the GUI
  thread; pictures are decoded only when a copy is recorded.
- The history holds no content in `Settings`: only the three switches
  (on, only-this-app, paused) are stored, written through at the
  moment they change.
- Qt floor 6.5 (`CMakeLists.txt:17`): `QUtiMimeConverter` (Qt 6.5) is
  the oldest API this SPEC leans on; nothing newer than that.
- The listener is owned by the window and lives only while it does;
  nothing is recorded before the main window exists or after it is
  gone. (The roadmap brief says "the whole time the app is open";
  this narrows it to the main window's lifetime, which is the same
  thing in this single-window app — the note stands in plan.md §S so
  the deviation stays owner-visible.)

## §E Non-Functional Requirements

- The poll reads formats, text and local-file URLs — nothing heavier —
  once a second; a picture is decoded only when a change is recorded;
  while the history is off, paused, or set to only this app, the poll
  stops and no clipboard read happens — in only-this-app mode a
  foreign copy is not read into even the transient fingerprint (the
  app's own copies arrive through their own feeds, plan.md §B).
- The history window rebuilds its visible rows on `changed()` and on
  each keystroke of the search field; the store itself does no work
  per keystroke.
- Recording a copy is bounded by the caps of REQ-CLIPHIST-005: the
  store never holds more than 50 items, never more than 1 MiB of one
  text, never more than 16 MiB of decoded pixels in one picture.

## §F Acceptance Criteria (summary)

Detailed Given-When-Then scenarios: `acceptance.md`. All run offscreen.
The Status column records what is planned, not what has run: no
criterion has been executed yet (the plan phase runs no tests).

| AC | Requirement | Test | Status |
|---|---|---|---|
| AC-001 | REQ-CLIPHIST-001 | `test_cliphist` `aCopyIsRecordedAsTheNewestItemOfAtMostFifty` | planned |
| AC-002 | REQ-CLIPHIST-001 | `test_cliphist` `anIdenticalCopyMovesTheNewestToTheTop` | planned |
| AC-003 | REQ-CLIPHIST-002 | `test_cliphist` `filesComeBeforePictureAndPictureBeforeText` | planned |
| AC-004 | REQ-CLIPHIST-003 | `test_cliphist` `whatIsMarkedSecretIsNeverRecorded` | planned |
| AC-005 | REQ-CLIPHIST-003 | `test_cliphist` `aTransientOrAutoGeneratedCopyIsNotRecorded` | planned |
| AC-006 | REQ-CLIPHIST-004 | `test_cliphist` `nothingIsWrittenToDiskAndAFreshHistoryStartsEmpty` | planned |
| AC-007 | REQ-CLIPHIST-005 | `test_cliphist` `oversizeContentIsNotRecorded` | planned |
| AC-008 | REQ-CLIPHIST-006 | `test_cliphist` `pausedTheListStaysAndNothingIsRecorded` | planned |
| AC-009 | REQ-CLIPHIST-007 | `test_cliphist` `switchedOffTheListIsClearedAndNothingIsRecorded` | planned |
| AC-010 | REQ-CLIPHIST-008 | `test_cliphist` `onlyThisAppsCopiesAreKeptWhenTheSwitchIsOn` | planned |
| AC-011 | REQ-CLIPHIST-009 | `test_cliphist` `theSearchFiltersByPlainSubstringCaseInsensitive` | planned |
| AC-012 | REQ-CLIPHIST-013 | `test_cliphist` `anItemCanBeDeletedAndTheListCanBeCleared` | planned |
| AC-013 | REQ-CLIPHIST-010 | `test_cliphist` `copyAgainPutsTextFilesOrAPictureBack` | planned |
| AC-014 | REQ-CLIPHIST-012 | `test_cliphist` `textAndPicturesAreSavedAsFilesInTheGivenFolder` | planned |
| AC-015 | REQ-CLIPHIST-011 | `test_mainwindow` `copyingFilesIntoTheActivePaneFromTheHistory` | planned |
| AC-016 | REQ-CLIPHIST-014 | `test_mainwindow` `theHistoryOpensByKeysMenuAndToolbarButton` | planned |

## §G Out of Scope

### Out of Scope — the exclusion list of apps
- Naming which application copied, and an owner's list of apps to
  leave out: Qt does not expose the source of a clipboard change, macOS
  has no public API for it, and a Windows-only platform-native shim
  would split the privacy story in two (`research.md` §4). The
  secret-mark rule, the only-this-app switch, pause and off are the
  privacy rules of this SPEC. A later, platform-native SPEC may take
  the exclusion list on.

### Out of Scope — persistence and sync
- Remembering the history across a restart, storing it on disk, or
  syncing it between machines: the history is in memory only, by the
  brief.
- Pinned or favourite items that survive the cap of 50.

### Out of Scope — rich content and previews
- Thumbnails of picture items in the list; HTML, RTF or file-content
  previews; a preview pane in the window. A picture item shows as its
  pixel size until it is saved or copied again.
- Recording the macOS find pasteboard or the X11 primary selection:
  only the clipboard mode is recorded.

### Out of Scope — related code and tools
- Any change to `FileOps`, `OperationRunner`,
  `src/ops/Clipboard.{h,cpp}`, or the paste rules of the panes.
- "Paste text as a file" in the panes (a roadmap gap of its own): the
  save-as-file of this SPEC lives in the history window only.
- A settings dialog page for the history (SETTINGS-001 territory);
  a shortcut editor (SETTINGS-001).
- Windows's own clipboard history (`Win+V`) integration, and reading
  what that system feature keeps.

### Out of Scope — polish
- Fuzzy search (decided against in `SPEC-CLIP-001`; the search here is
  a plain substring).
- Multi-window histories, one per pane; the window is one, for the app.

## §H References

- `research.md` — the code and platform evidence, with the Qt facts
  and the sources; the measured baselines.
- `plan.md` — the decisions, the file-by-file plan, TDD milestones,
  hazards, and the owner-decision list (§S).
- `acceptance.md` — scenarios and closure gates.
- `.moai/plans/roadmap.md` — the CLIPHIST-001 brief (Stage F).
- `SPEC-CLIP-001` — the file clipboard this sits beside; its cut and
  paste semantics are reused, not changed; its "no fuzzy matching"
  decision is kept.
- `SPEC-UNDO-001` — also grows the Edit menu (undo/redo, planned in
  parallel); the coexistence note is plan.md §0.
- `SPEC-THUMB-001` — runs in its worktree and, per its branch diff,
  touches `FileView`, `PaneWidget`, `MainWindow`, `Settings`,
  `tests/mainwindow.cpp`, `CMakeLists.txt` and `resources/resources.qrc`
  among others; the file-by-file overlap and the merge order are
  plan.md §0.
