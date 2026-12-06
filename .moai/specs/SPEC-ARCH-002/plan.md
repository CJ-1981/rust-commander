# SPEC-ARCH-002 — Implementation Plan

Tier **L** (multi-module: `src/ops/Archives`, `src/ops/OperationRunner`,
`src/panels/FileModel`, `src/panels/PaneWidget`, plus unit/integration tests).
Development mode: `tdd` (RED -> GREEN -> REFACTOR).

## §0 Preconditions

- `SPEC-ARCH-001` is implemented/merged (provides `src/ops/Archives` with
  `libarchive` and safety validators).
- `SPEC-FLAT-001` is implemented/merged (provides the non-folder listing
  pattern in `PaneWidget` and `FileModel`).

## §A Architecture & Key Decisions

1. **Virtual path representation (`ArchivePath`):**
   - Introduce a small value/helper in `src/ops/Archives` (e.g.
     `ArchivePath::parse(path)` / `isArchivePath(path)`) using an unambiguous
     separator (e.g. `::/` or `archive.zip/sub/dir` resolved by walking
     ancestors to find the archive file).
   - **Open decision:** Choose between explicit `::/` delimiter (unambiguous,
     never collides with real paths) vs. transparent `/` path walking. Explicit
     `::/` is recommended for simplicity and zero filesystem stat overhead.

2. **`FileModel` dispatch (`src/panels/FileModel.{h,cpp}`):**
   - In `FileModel::load(const QString &path)`, check `ArchivePath::isArchive(path)`.
   - If true, run `Archives::listEntries(archiveFile, innerPath)` on `m_pool`
     and map entries into `QList<FileEntry>`, synthesizing missing intermediate
     directory entries when archives omit explicit dir records.

3. **`PaneWidget` integration (`src/panels/PaneWidget.{h,cpp}`):**
   - `PaneWidget::navigateTo`: recognise archive files and archive virtual
     paths before `QFileInfo::isDir()` rejects them.
   - `PaneWidget::loadTab`: skip `m_watcher->addPath(folder)` for archive
     virtual paths; keep `m_path->setPath(folder)` and `m_model->setPath(folder)`.
   - `PaneWidget::openActivated` / `goUp`: entering an archive file navigates to
     `archivePath::/`; `goUp` from `archivePath::/` navigates to the archive's
     host directory.

4. **Copy out & Copy in (`src/ops/OperationRunner`, `src/ops/Archives`):**
   - **Copy out:** `Archives::extractEntries(archiveFile, innerPaths, destDir)`
     run as an `OperationRunner` job with byte progress, pause/stop, clash
     handling, and `SPEC-ARCH-001` safety checks.
   - **Copy in:** `Archives::insertEntries(archiveFile, innerDestDir, sourcePaths)`
     copies existing entries + new entries into a sibling temp archive, then
     atomically replaces `archiveFile` on success.

## §B Milestones

- **M1:** `ArchivePath` helper + `Archives::listEntries` for ZIP, TAR, 7z, RAR
  (with synthesized parent dirs) + unit tests.
- **M2:** `FileModel` virtual archive listing + `PaneWidget` navigation (`navigateTo`,
  `loadTab`, `goUp`, `PathBar`) + `test_panewidget` / `test_filemodel` tests.
- **M3:** Copy-out (`extractEntries`) and Copy-in (`insertEntries` with atomic
  temp-file replace + read-only format refusal) via `OperationRunner` + tests.
