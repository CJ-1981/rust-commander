# SPEC-PREVIEW-001 — Implementation Plan

Tier **M** (`spec-workflow.md`): 1 new widget pair (`src/viewer/PreviewPane.{h,cpp}`), 1 new test program (`tests/previewpane.cpp`), and targeted wiring in `MainWindow.{h,cpp}`, `Settings.{h,cpp}`, `CMakeLists.txt`, and `tests/mainwindow.cpp`.

Development mode: `tdd` (RED -> GREEN -> REFACTOR).

## §A Context

`SPEC-THUMB-001` is merged on `main` and provides `src/ops/Thumbnails.{h,cpp}` (`Thumbnails::isImagePath`, `Thumbnails::render`, `ThumbnailStore`, `ThumbnailProvider`). `MainWindow` uses a horizontal `QSplitter` (`m_splitter`) holding `m_left` and `m_right` (`PaneWidget`).

## §B Decision 1 (most likely to change): Placement — Other Pane vs. Third Pane

`[NEEDS CLARIFICATION: preview placement]`
- **Option A (Recommended for v0.4.0): Third pane on the right of `m_splitter`** (collapsible/hidden when off). Keeps both file panes' tabs, paths, and selection intact when toggling preview on/off, and avoids hiding the destination pane during copy/move operations.
- **Option B (Classic `Ctrl+Q` Quick View): Replace the inactive pane** in `m_splitter` (hiding the inactive `PaneWidget` and showing `PreviewPane` in its place).

The `PreviewPane` widget itself is placement-agnostic; only `MainWindow` wiring differs between Option A and Option B.

## §C Decision 2: Image Decoding & Text Cap

- **Images**: Reuse `Thumbnails::isImagePath` and `Thumbnails::render` with a `ThumbnailStore` or dedicated `QThreadPool` / `QRunnable` keyed by a monotonic request ID so rapid cursor movement cancels/discards stale results cleanly.
- **Text**: Read up to 64 KiB; detect binary content by checking for NUL bytes (`\0`) in the first 8 KiB. Apply `Highlighter` (`src/viewer/Highlighter.h`) on a `QPlainTextEdit` in read-only mode.

## §D Implementation Steps

1. **M1 — `PreviewPane` widget (`src/viewer/PreviewPane.{h,cpp}`)**:
   - `setPath(const QString &path)` with a `QTimer` debounce (e.g., 50 ms) and monotonic `quint64 m_requestId`.
   - `QStackedWidget` with pages: placeholder/metadata `QLabel`, image `QLabel` (with `resizeEvent` rescaling), and read-only `QPlainTextEdit` + `Highlighter`.
2. **M2 — `Settings` & `MainWindow` wiring**:
   - Add `Settings::quickPreview()` / `Settings::setQuickPreview(bool)` under `files/quickPreview` (default `false`).
   - Add `Actions::quickPreview` in `MainWindow::Actions` (View menu, checkable, `Ctrl+Q`).
   - Connect active pane cursor/selection changes to `PreviewPane::setPath`.
3. **M3 — Tests**:
   - `tests/previewpane.cpp`: image async decode + stale request discard, text cap + binary detection, directory/empty placeholder.
   - `tests/mainwindow.cpp`: toggle Quick Preview action, cursor change updates preview, Settings persistence.
