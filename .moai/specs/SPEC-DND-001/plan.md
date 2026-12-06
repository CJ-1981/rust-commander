# SPEC-DND-001 — Implementation Plan

Tier **M**: 4–6 source files (`src/panels/FileView.{h,cpp}`, `src/panels/PaneWidget.cpp`, `src/app/MainWindow.{h,cpp}` plus tests in `tests/fileview.cpp`, `tests/mainwindow.cpp`), ~150–250 product LOC and ~180–250 test LOC. Development mode: `tdd` (RED -> GREEN -> REFACTOR).

## §A Architecture & Decisions

### 1. Onto favorites (`MainWindow` + `FavoritesMenu` / event filter)
- Subclass `QMenu` (e.g. `FavoritesMenu` in `MainWindow.cpp` or a small helper) for `m_favorites` with `setAcceptDrops(true)`.
- Store each bookmark's path in `action->setData(path)` in `MainWindow::fillFavorites()` (`MainWindow.cpp:1106`) so `FavoritesMenu` can distinguish bookmark actions from `m_actions.addFavorite`, `(nothing yet)`, and `Remove`.
- In `dragEnterEvent` / `dragMoveEvent`: check `event->mimeData()->hasUrls()`, resolve `actionAt(event->position().toPoint())`, verify `!action->data().toString().isEmpty()` and `FileView::dropIsPossible(*event->mimeData(), targetPath)`. Call `setActiveAction(action)` and `event->acceptProposedAction()`; otherwise `event->ignore()`.
- In `dropEvent`: resolve `FileView::dropAction(*event->mimeData(), event->modifiers(), &ask)`, set `event->setDropAction(action)` when `!ask`, and emit `filesDropped(urls, targetPath, action, ask)` connected to `m_active`'s drop handler.

### 2. Copy-or-move label during drag (`FileView`)
- Add `QString m_dragActionLabel;` to `FileView` (`src/panels/FileView.h`), updated in `FileView::updateDrag(QDragMoveEvent *event)` using `FileView::dropAction(*event->mimeData(), event->modifiers(), &ask)`:
  - `ask == true` -> `tr("Copy / Move…")`
  - `action == Qt::MoveAction` -> `tr("Move")`
  - otherwise -> `tr("Copy")`
- Clear `m_dragActionLabel` in `dragLeaveEvent` and `dropEvent` (and when `dropIsPossible` is false).
- In `FileView::paintEvent`, when `!m_dragActionLabel.isEmpty()`, paint a compact pill/badge in the bottom-right corner of `viewport()` (similar in style to the quick-search label).

### 3. Spring-loaded folders (`FileView` + `PaneWidget`)
- Add `QTimer m_springTimer;` (single-shot) and `std::chrono::milliseconds m_springInterval{700};` to `FileView`, plus `setSpringLoadInterval(std::chrono::milliseconds ms)` (matching `TabBar::setHoverSwitchInterval`) and signal `void springLoadRequested(const QString &path);`.
- In `FileView::setDropRow(int row)`: when `row` changes, stop `m_springTimer`; if `row >= 0`, start `m_springTimer` with `m_springInterval`.
- On `m_springTimer` timeout: if `m_dropRow >= 0`, look up the `FileEntry` for `m_dropRow`, verify `entry && entry->isDir`, reset `setDropRow(-1)`, and emit `springLoadRequested(entry->path)`.
- In `PaneWidget`: connect `m_files->springLoadRequested` to `navigateTo(path)`.

## §B Milestones

1. **M1 — Spring-loaded folders**: Add `m_springTimer`, `setSpringLoadInterval`, `springLoadRequested`, and `PaneWidget` wiring; verify with `tests/fileview.cpp`.
2. **M2 — Copy-or-move label during drag**: Add `m_dragActionLabel` state, `updateDrag`/`dragLeaveEvent`/`dropEvent` updates, and `paintEvent` badge; verify with `tests/fileview.cpp`.
3. **M3 — Onto favorites**: Add `FavoritesMenu` (or `QMenu` subclass) for `m_favorites`, `action->setData(path)` in `fillFavorites()`, and drop wiring to `m_active`; verify with `tests/mainwindow.cpp`.
