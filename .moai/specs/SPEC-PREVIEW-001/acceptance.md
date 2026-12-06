# SPEC-PREVIEW-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements live in `spec.md` §C. **No criterion has been run yet.**

Commands (offscreen):
```
QT_QPA_PLATFORM=offscreen ./build/bin/test_previewpane
QT_QPA_PLATFORM=offscreen ./build/bin/test_mainwindow
```

## §D AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | `previewsImageAsynchronously`: a temp folder with a valid PNG image and a `PreviewPane` | `setPath(pngPath)` is called and the event loop processes until decode completes | the image page is active and displays a non-null pixmap scaled to the viewport | REQ-PREVIEW-001 |
| AC-002 | `previewsTextWithCapAndHighlight`: a temp text file larger than 64 KiB | `setPath(textPath)` is called | the text page is active, read-only, displays at most 64 KiB of content, and shows a truncation indicator | REQ-PREVIEW-002 |
| AC-003 | `handlesDirectoriesAndBinaryGracefully`: a temp directory and a binary file containing NUL bytes | `setPath(dirPath)`, then `setPath(binPath)`, then `setPath("")` are called | the metadata/placeholder page is active in all three cases and no raw binary bytes are shown in the text editor | REQ-PREVIEW-003 |
| AC-004 | `quickPreviewTogglesAndFollowsCursor`: a `MainWindow` over a temp folder with a text file | the Quick Preview View-menu action is triggered and the cursor moves to the text file | `PreviewPane` becomes visible and displays the text file's preview; triggering again hides `PreviewPane` | REQ-PREVIEW-004 |
| AC-005 | `quickPreviewStateIsStored`: a `MainWindow` with Quick Preview toggled on | `Settings::quickPreview()` is read and a new `MainWindow` is constructed | `Settings::quickPreview()` is `true` and the new `MainWindow` starts with `PreviewPane` visible | REQ-PREVIEW-005 |
