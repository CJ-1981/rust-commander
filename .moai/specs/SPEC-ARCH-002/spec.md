---
id: SPEC-ARCH-002
title: "Browse archives as folders (ZIP, TAR, 7-Zip, RAR; copy in and out)"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.5.0 target"
module: "src/ops/Archives, src/panels/FileModel, src/panels/PaneWidget, src/ops/OperationRunner"
lifecycle: spec-anchored
tags: "archives, virtual-folder, zip, tar, 7z, rar, libarchive, panewidget, filemodel, operationrunner"
tier: L
depends_on: [SPEC-ARCH-001, SPEC-FLAT-001]
---

# SPEC-ARCH-002 — Browse archives as folders (ZIP, TAR, 7-Zip, RAR; copy in and out)

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), grounded in `src/panels/FileModel.{h,cpp}`, `src/panels/PaneWidget.{h,cpp}`, `SPEC-ARCH-001`, `SPEC-FLAT-001`, and `roadmap.md` |

## §A Overview

`SPEC-ARCH-001` adds one-shot compress and extract jobs, but double-clicking an
archive still hands it to the operating system instead of opening it inside the
pane. Users who want to inspect a single file inside a `.zip`, `.tar`, `.7z`, or
`.rar`, or pull out a few entries without unpacking the whole archive, have to
extract everything first.

This SPEC adds **virtual archive browsing** and **copy in / copy out**:

- **Open as folder:** activating a recognised archive (`.zip`, `.tar`,
  `.tar.gz`/`.tgz`, `.tar.bz2`, `.tar.xz`, `.7z`, `.rar`) in a pane enters it as
  a virtual folder, listing its top-level entries in `FileModel` and allowing
  navigation into archive subfolders, `Back`/`Forward`, `Up`, and `PathBar`
  breadcrumbs.
- **Copy out:** copying or dragging entries from an archive into a real folder
  extracts only the selected entries (and their subtrees) through
  `OperationRunner`, enforcing `SPEC-ARCH-001`'s path-traversal, zip-bomb, and
  encryption safety checks.
- **Copy in:** copying or dragging real files/folders into a writable archive
  (ZIP, TAR, 7-Zip) rebuilds the archive atomically via a temporary file through
  `OperationRunner` so a cancelled or failed job never corrupts the original;
  read-only formats (RAR, compressed TAR filters if unsupported for append)
  refuse writes with a clear message.

### Problem statement

As the user, I want to open ZIP, TAR, 7-Zip, and RAR archives directly in a
pane like ordinary folders, browse their subfolders, and copy files in or out
through the normal copy workflow, so that I do not have to extract an entire
archive just to read or update a few files.

### Goals

- Reuse `FileModel` (`QAbstractTableModel`) and `SPEC-FLAT-001`'s non-folder
  listing pattern in `PaneWidget` rather than replacing `QFileSystemModel` in
  the sidebar tree (`m_treeModel`).
- Reuse `SPEC-ARCH-001`'s `libarchive` backend and safety validators.
- Route all copy-in and copy-out work through `OperationRunner` with progress,
  pause/stop, and clash handling.

## §B Background

- **Pane listing model:** `FileModel` (`src/panels/FileModel.h:55`) is already
  a custom `QAbstractTableModel` populated asynchronously on a worker thread via
  `QtConcurrent::run` (`FileModel.cpp:147`). Only the optional folder-tree
  sidebar (`PaneWidget.h:360`, `QFileSystemModel *m_treeModel`) uses
  `QFileSystemModel`, so virtual archive folders fit directly into `FileModel`
  and `PaneWidget` without rewriting the tree.
- **Navigation:** `PaneWidget::navigateTo` (`src/panels/PaneWidget.cpp:1206`)
  checks `QFileInfo(path)` (`isFile()` / `isDir()`) and `loadTab()`
  (`PaneWidget.cpp:1261`) calls `m_path->setPath(folder)`,
  `m_watcher->addPath(folder)`, and `m_model->setPath(folder)`. Virtual archive
  paths (e.g. `/path/to/archive.zip::/sub/dir` or an `ArchivePath` helper) need
  `PaneWidget` to skip `QFileSystemWatcher` for virtual paths and `FileModel` to
  dispatch archive listings to `src/ops/Archives`.
- **Archive backend:** `SPEC-ARCH-001` introduces `src/ops/Archives` backed by
  `libarchive`, which supports reading ZIP, TAR (with gzip/bzip2/xz filters),
  7-Zip, and RAR, and writing ZIP, TAR, and 7-Zip.

## §C Requirements

### REQ-ARCH2-001 — Archive virtual path & detection
**When** the user navigates to or activates a file with a supported archive
extension (`.zip`, `.tar`, `.tar.gz`, `.tgz`, `.tar.bz2`, `.tar.xz`, `.7z`,
`.rar`), **the system shall** parse the path into `(archiveFilePath, innerPath)`
and enter the archive as a virtual folder in the active pane instead of
launching an external application.

### REQ-ARCH2-002 — Virtual folder listing in `FileModel`
**When** `FileModel::setPath` receives an archive virtual path, **the system
shall** list the immediate children (files and virtual subdirectories) at
`innerPath` on a worker thread using `libarchive`, populating `FileEntry`
(`name`, `path`, `size`, `modified`, `isDir`) and emitting `listingFinished` or
`listingFailed` without touching `QFileSystemWatcher`.

### REQ-ARCH2-003 — Navigation inside and out of archives
**While** a pane is showing an archive virtual path, **the system shall**
support entering archive subdirectories, navigating `Up` to the parent
directory (returning to the host folder when leaving the archive root),
`Back`/`Forward` history, and `PathBar` breadcrumb navigation.

### REQ-ARCH2-004 — Copy out of archives
**When** the user copies or drags entries from an archive virtual folder to a
real filesystem folder, **the system shall** extract only the selected entries
(recursively for archive subdirectories) through `OperationRunner`, enforcing
`SPEC-ARCH-001`'s path-traversal, zip-bomb/size-ratio, disk-space, and
encryption safety checks and clash prompts.

### REQ-ARCH2-005 — Copy into writable archives
**When** the user copies or drags real files or folders into a writable archive
virtual folder (`.zip`, `.tar`, `.7z`), **the system shall** rebuild the archive
atomically via a temporary file through `OperationRunner` (preserving existing
entries and adding/replacing the copied ones) and reload the pane listing on
completion; **if** the archive format is read-only (`.rar` or unsupported
compressed TAR), **the system shall** refuse the write and inform the user.

### REQ-ARCH2-006 — Error and cancellation safety
**If** an archive is corrupt, password-protected, or a copy-in/copy-out job is
stopped by the user, **the system shall** leave the original archive and any
target files intact (cleaning up temporary files) and report the error in the
pane or operations window.
