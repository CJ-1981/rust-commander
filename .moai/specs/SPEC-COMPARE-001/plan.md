# SPEC-COMPARE-001 — Implementation Plan

Tier **M** (`spec-workflow.md`: 2–4 modified files, ~200–400 product LOC + ~150–250 test LOC). Development mode: `tdd` (RED → GREEN → REFACTOR).

## §A Context & Scope

Files to modify:
- `src/tools/CompareWindow.h` — expose `hideUnchangedBox()`, `byteCompareBox()` (for tests), and mode/view accessors as needed.
- `src/tools/CompareWindow.cpp` — add `"Hide unchanged lines"` checkbox, `"Byte compare"` checkbox, `QStackedWidget` (or mode-switched central widget) for text/byte `QTableView` vs. side-by-side image `QWidget`, `DiffModel` filtering, byte-diff model/builder, and image-diff helper.
- `tests/compare.cpp` — add unit/widget tests for hide-unchanged, image compare, byte compare, and swap across modes.

No changes needed in `src/tools/LineDiff.{h,cpp}` unless a helper is extracted; `LineDiff::Row` already carries `kind`, `leftNumber`, and `rightNumber`.

## §B Architecture & Key Decisions

1. **Hide unchanged lines (`DiffModel` filtering)**:
   - Store `m_allRows` (`QList<LineDiff::Row>`) and `m_hideUnchanged` (`bool`) in `DiffModel`.
   - When `m_hideUnchanged` is true, `m_visibleRows` contains only rows with `kind != Equal && kind != Ignored`.
   - `CompareWindow::rows()` and `differences()` continue to work cleanly; `gotoDifference()` operates on `m_model->rowCount()` which naturally reflects visible rows.

2. **Central view switching (`QStackedWidget`)**:
   - Page 0: existing `m_table` (`QTableView` with `DiffModel` + `SpanDelegate`) for text mode and byte mode (or a dedicated `ByteDiffModel` / shared `QTableView` model swap).
   - Page 1: side-by-side image comparison widget (`QLabel` for left image, `QLabel` for right image, metadata labels for `WxH · format`, scaled with `Qt::KeepAspectRatio` and `Qt::SmoothTransformation`).
   - Text-only checkboxes (`Ignore trailing whitespace`, `Ignore line endings`, `Ignore blank lines`, `Hide unchanged lines`) are disabled when in image or byte mode.

3. **Byte compare**:
   - Read both files as `QByteArray` (cap or chunk if needed; for typical files `readAll()` is fine, and we can group consecutive differing/matching 16-byte lines or show only differing 16-byte chunks with hex offset `0x00000000`, hex bytes, and ASCII representation).
   - Re-use `m_table` with a `ByteDiffModel` (4 columns: `Offset`, `Left`, `Right`, `ASCII` or `Offset`, `Left (Hex | ASCII)`, `Right (Hex | ASCII)`).
   - Auto-enable byte mode when `looksBinary()` is true on either file and the pair is not a valid image pair; allow manual toggle via `m_byteCompare` checkbox.

4. **Image compare**:
   - Detect via `QImageReader(path).canRead()` (or `QImageReader::imageFormat(path)` non-empty) for both files.
   - Load `QImage` for both; if both valid, compute pixel diff count (convert to `QImage::Format_ARGB32` if sizes match, otherwise report size mismatch) and display side-by-side in Page 1.

## §C Milestones

- **M1**: Hide unchanged lines (`m_hideUnchanged` checkbox, `DiffModel` filtering, `tests/compare.cpp` test).
- **M2**: Byte compare (`m_byteCompare` checkbox, binary auto-detection, `ByteDiffModel`, `tests/compare.cpp` test).
- **M3**: Image compare (`QImageReader` detection, `QStackedWidget` image page, pixel diff status, `tests/compare.cpp` test).
- **M4**: Swap sides & edge cases across all 3 modes; full `test_compare` pass.
