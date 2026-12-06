---
id: SPEC-PREVIEW-001
title: "Live preview in the other pane or a preview pane"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.4.0 target"
module: "src/viewer/PreviewPane, src/app/MainWindow, src/panels/PaneWidget, src/ops/Thumbnails"
lifecycle: spec-anchored
tags: "preview, quick view, image, text, thumbnails, pane, splitter, view menu"
tier: M
depends_on: [SPEC-THUMB-001]
---

# SPEC-PREVIEW-001 — Live preview in the other pane or a preview pane

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), grounded in `src/ops/Thumbnails.{h,cpp}`, `src/panels/PaneWidget.{h,cpp}`, `src/app/MainWindow.{h,cpp}`, and `.moai/plans/roadmap.md` |

## §A Overview

Today, inspecting a file in `rust-commander` requires opening a separate window (`ViewerWindow` for text/hex via `F3` or `ImageViewerWindow` for images via `MainWindow::showViewer`). There is no live, non-modal preview that updates as the user moves the cursor across files in a pane.

This SPEC adds a **live preview** (`PreviewPane` widget) that follows the active pane's cursor (`PaneWidget::cursorPath()`):

- **Images**: decoded asynchronously via `Thumbnails::render` / `ThumbnailProvider` / `ThumbnailStore` (`src/ops/Thumbnails.{h,cpp}`), scaled to fit the preview area while preserving aspect ratio, without blocking the GUI thread.
- **Text files**: a bounded head slice (e.g., first 64 KiB) shown read-only with `Highlighter` (`src/viewer/Highlighter.h`) syntax highlighting when applicable, and a clear truncation indicator when the file exceeds the preview cap.
- **Binary / unsupported / directories / empty selection**: a clean metadata/status summary (file name, size, type, or "Select a file to preview") rather than garbled bytes or a blank box.
- **Placement**: toggled from the View menu (`Ctrl+Q` or View -> Quick Preview), shown either in the **other pane's slot** (classic orthodox file manager `Ctrl+Q` Quick View) or as a **third pane** in `MainWindow::m_splitter` (see `plan.md` §B for the placement decision).

### Problem statement

As the user, I want a live preview that follows my cursor selection for images and text files, so that I can browse folders of photos, logs, or source files without opening and closing a viewer window for every file.

### Goals

- Live, debounced preview updates as the cursor moves in the active pane.
- Reuse `Thumbnails::isImagePath`, `Thumbnails::render`, `ThumbnailStore`, and `ThumbnailProvider` for image decoding and caching.
- Bounded, non-blocking text preview with syntax highlighting.
- Clean toggle in the View menu with remembered state across restarts.

## §B Background

- `src/ops/Thumbnails.{h,cpp}` (from `SPEC-THUMB-001`) provides `Thumbnails::isImagePath(path)`, `Thumbnails::render(request, &out)`, `ThumbnailStore::shared()`, and `ThumbnailProvider` running on dedicated worker threads.
- `PaneWidget` (`src/panels/PaneWidget.h:58`) exposes `cursorPath()` and `files()` (`FileView *`), and `MainWindow` (`src/app/MainWindow.h:91-94`) manages `m_left`, `m_right`, `m_active`, and `m_splitter` (`QSplitter`, horizontal).
- `MainWindow::showViewer` (`src/app/MainWindow.cpp:1036`) already routes images to `ImageViewerWindow` and text/other files to `ViewerWindow` (`src/viewer/ViewerWindow.h`).
- `src/viewer/Highlighter.h` provides syntax highlighting that can be reused for text previews.

## §C Requirements (GEARS)

Delta markers: `[NEW]` `src/viewer/PreviewPane.{h,cpp}`, `tests/previewpane.cpp`; `[MODIFY]` `src/app/MainWindow.{h,cpp}`, `src/app/Settings.{h,cpp}`, `CMakeLists.txt`, `tests/mainwindow.cpp`.

Acceptance summary:

| AC | REQ | test program · test | status |
|---|---|---|---|
| AC-001 | 001 | previewpane · previewsImageAsynchronously | planned |
| AC-002 | 002 | previewpane · previewsTextWithCapAndHighlight | planned |
| AC-003 | 003 | previewpane · handlesDirectoriesAndBinaryGracefully | planned |
| AC-004 | 004 | mainwindow · quickPreviewTogglesAndFollowsCursor | planned |
| AC-005 | 005 | mainwindow · quickPreviewStateIsStored | planned |

- **REQ-PREVIEW-001** — When the previewed path is a supported image (`Thumbnails::isImagePath(path)`), `PreviewPane` shall decode it off the GUI thread using `Thumbnails::render` / `ThumbnailStore` and display it scaled to fit the preview viewport while preserving aspect ratio; stale decode results for a previously selected path shall be discarded.
- **REQ-PREVIEW-002** — When the previewed path is a readable text file, `PreviewPane` shall read at most a bounded prefix (64 KiB) off-blocking or with a size cap, display it read-only with `Highlighter` syntax highlighting, and indicate if the file was truncated.
- **REQ-PREVIEW-003** — When the previewed path is a directory, a binary/unreadable file, or empty, `PreviewPane` shall display a concise status/metadata summary (name, size, or placeholder) without attempting to render raw binary bytes as text.
- **REQ-PREVIEW-004** — While Quick Preview is enabled in `MainWindow` (via the View menu action), moving the cursor in the active pane (`PaneWidget::cursorPath()`) shall update `PreviewPane` after a short debounce; toggling Quick Preview off shall hide `PreviewPane` and restore the normal two-pane layout.
- **REQ-PREVIEW-005** — When Quick Preview is toggled, its enabled state shall be persisted via `Settings` and restored on the next `MainWindow` startup.
