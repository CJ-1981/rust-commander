# SPEC-DND-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements live in `spec.md` §C.

```
QT_QPA_PLATFORM=offscreen ./build/bin/test_fileview
QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow
```

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `favoritesMenuAcceptsFileDrop`: `MainWindow` with a saved bookmark pointing to a temp target folder, `m_favorites` populated | a `QDragMoveEvent` with file URLs is sent over the bookmark action, followed by a `QDropEvent` with `Qt::ControlModifier` | `dragMoveEvent` is accepted and `activeAction()` is the bookmark action; `dropEvent` triggers a copy of the URLs into the bookmark's target folder; non-bookmark actions ignore the drag | REQ-DND-001 |
| AC-002 | `dragActionLabelReflectsModifiers`: `FileView` over a temp folder | `dragEnterEvent` / `dragMoveEvent` are sent with internal `dragSourceFormat` and: (a) no modifiers, (b) `Qt::ControlModifier`, (c) `Qt::ShiftModifier`, then `dragLeaveEvent` | `dragActionLabel()` is `"Copy / Move…"` for (a), `"Copy"` for (b), `"Move"` for (c), and empty after `dragLeaveEvent` | REQ-DND-002 |
| AC-003 | `springLoadedFolderOpensAfterHover`: `FileView` listing a parent folder containing a subfolder `sub`, with `setSpringLoadInterval(50ms)` | a valid file drag moves onto the `sub` row and stays for > 50 ms | `springLoadRequested` is emitted once with `sub`'s full path and `m_dropRow` resets to `-1` | REQ-DND-003 |
| AC-004 | `springLoadCancelsOnLeaveOrSelfDrop`: `FileView` with `setSpringLoadInterval(50ms)` | (a) a drag hovers over `sub` for 20 ms then leaves (`dragLeaveEvent`), and (b) a drag of `sub` itself hovers over `sub` | `springLoadRequested` is not emitted in either case | REQ-DND-004 |

## §D.1 Traceability

| REQ | AC | Test programs |
|---|---|---|
| REQ-DND-001 | AC-001 | mainwindow |
| REQ-DND-002 | AC-002 | fileview |
| REQ-DND-003 | AC-003 | fileview |
| REQ-DND-004 | AC-004 | fileview |
