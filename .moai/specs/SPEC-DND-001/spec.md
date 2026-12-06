---
id: SPEC-DND-001
title: "Drag and drop: onto favorites, copy-or-move label during drag, spring-loaded folders"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.1 target"
module: "src/panels/FileView, src/panels/PaneWidget, src/app/MainWindow"
lifecycle: spec-anchored
tags: "drag and drop, favorites, drop action label, copy, move, spring-loaded folders, hover"
tier: M
depends_on: [SPEC-TABS-001]
---

# SPEC-DND-001 — Drag and drop: onto favorites, copy-or-move label during drag, spring-loaded folders

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), grounded in `FileView`, `TabBar`, `PaneWidget`, and `MainWindow` |

## §A Overview

Drag and drop in `rust-commander` works between panes, onto folder rows, onto tabs (`SPEC-TABS-001`), and to and from Finder/Explorer. Three gaps remain in the interaction:

1. **Onto favorites**: `MainWindow::m_favorites` (`Go -> Favorites`, also opened as a popup at `MainWindow.cpp:493`) lists saved bookmarks (`Settings::bookmarks()`), but the menu does not accept drops. Dropping files onto a favorite bookmark should copy or move them to that bookmark's folder using the same `FileView::dropAction` rule as folder rows and tabs.
2. **Copy-or-move label during drag**: `FileView::dropAction` (`FileView.cpp:1082-1098`) decides `CopyAction`, `MoveAction`, or `ask = true` from the modifier keys and `dragSourceFormat`, but during the drag (`dragMoveEvent`) the view paints only the drop-row highlight (`m_dropRow`). The user has no live visual cue of whether releasing will copy, move, or ask.
3. **Spring-loaded folders**: `TabBar` (`TabBar.cpp:33-38`) already switches tabs when a drag hovers over a tab for `m_hoverInterval`, but `FileView` has no equivalent timer when a drag hovers over a folder row (`m_dropRow >= 0`). Holding a drag over a folder row should open that folder in the pane after a hover interval so the user can drop into nested folders without releasing.

### Problem statement

As the user, I want to drop dragged files onto my favorite folders, see a live copy-or-move label while dragging, and have hovered folders spring open after a short delay, so that drag-and-drop feels predictable and reaches deep or bookmarked destinations in one gesture.

### Goals

- Dropping URLs onto a bookmark entry in the Favorites menu transfers them to that bookmark's path using `FileView::dropAction` and `PaneWidget`'s existing drop-transfer path.
- While a valid file drag is over `FileView`, a small painted badge/label indicates the resolved action (`Copy`, `Move`, or `Copy / Move…` when `ask` is true), updating live on modifier changes and clearing on `dragLeaveEvent` / `dropEvent`.
- Holding a valid file drag over a folder row (`m_dropRow >= 0`) for the spring-load interval navigates the pane into that folder, cancelling cleanly if the drag leaves the row or drops first.

## §B Background

- `FileView::dropAction(const QMimeData &, Qt::KeyboardModifiers, bool *ask)` (`src/panels/FileView.cpp:1082-1098`) is the single `@MX:ANCHOR` rule for what a drop means: `ControlModifier` -> `CopyAction`, `ShiftModifier | AltModifier` -> `MoveAction`, internal `dragSourceFormat` without modifier -> `ask = true` (`CopyAction` default), external without modifier -> `CopyAction`.
- `FileView::updateDrag` (`src/panels/FileView.cpp:1990-2000`), `dragLeaveEvent` (`:2002-2006`), and `dropEvent` (`:2008-2032`) manage `m_dropRow` and `m_dropColumn`; `paintEvent` (`:1135-1158`) paints the `m_dropRow` highlight.
- `TabBar` (`src/panels/TabBar.h:31, 43, 77-78`, `src/panels/TabBar.cpp:33-38`) implements hover-to-switch with a single-shot `QTimer m_hover` and `setHoverSwitchInterval(std::chrono::milliseconds)`.
- `MainWindow::m_favorites` (`src/app/MainWindow.h:154`, `src/app/MainWindow.cpp:690, 1092-1112`) is a `QMenu` populated on `aboutToShow` with `Settings::bookmarks()`, where each bookmark action stores its `path` in `toolTip()`.

## §C Requirements (EARS)

- **REQ-DND-001 (Onto favorites — Ubiquitous / Event-driven)**:
  When a drag carrying file URLs enters or moves over a bookmark action in `MainWindow::m_favorites` whose target path passes `FileView::dropIsPossible`, the Favorites menu shall accept the drag and highlight that bookmark action; when dropped, it shall resolve the action via `FileView::dropAction` and invoke the pane's drop-transfer flow targeting that bookmark's path. Non-bookmark actions (e.g., "Add this folder to the favorites", "(nothing yet)", "Remove" submenu) shall not accept drops.

- **REQ-DND-002 (Copy-or-move label during drag — State-driven)**:
  While a valid file drag (`dropIsPossible` is true) is active over `FileView`, `FileView` shall display a painted action label showing `"Copy"` for `Qt::CopyAction` (`ask == false`), `"Move"` for `Qt::MoveAction`, and `"Copy / Move…"` when `ask == true`, updating immediately as `dragMoveEvent` receives modifier changes and hiding when `dragLeaveEvent` or `dropEvent` fires.

- **REQ-DND-003 (Spring-loaded folders — Event-driven)**:
  When a valid file drag remains over the same folder row (`m_dropRow >= 0`) in `FileView` for `m_springInterval` (default 700 ms, configurable via `setSpringLoadInterval` for testing), `FileView` shall emit `springLoadRequested(folderPath)` so `PaneWidget` navigates to `folderPath` and resets `m_dropRow`. Moving to a different row, moving off folder rows, leaving the view, or dropping before the timer fires shall stop the timer.

- **REQ-DND-004 (Unwanted behavior — Safety)**:
  `FileView` shall not spring-load a folder if `dropIsPossible(mime, entry->path)` is false (e.g., dragging a folder onto itself), and `m_favorites` shall not accept drops that lack URLs or fail `dropIsPossible`.
