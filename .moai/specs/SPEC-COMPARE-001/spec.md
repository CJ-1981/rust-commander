---
id: SPEC-COMPARE-001
title: "Compare files: hide unchanged lines, image compare, byte compare"
version: "0.1.0"
status: planned
created: 2026-12-05
updated: 2026-12-05
author: MoAI (orchestrator)
priority: P2
phase: "v0.3.2 target"
module: "src/tools/CompareWindow, src/tools/LineDiff"
lifecycle: spec-anchored
tags: "compare, diff, hide unchanged, image compare, byte compare, binary, hex"
tier: M
depends_on: []
---

# SPEC-COMPARE-001 — Compare files: hide unchanged lines, image compare, byte compare

## HISTORY

| Date | Author | Change |
|---|---|---|
| 2026-12-05 | MoAI (orchestrator) | Initial draft (plan-phase), grounded in `src/tools/CompareWindow.{h,cpp}`, `src/tools/LineDiff.{h,cpp}`, and `tests/compare.cpp` |

## §A Overview

`CompareWindow` (`src/tools/CompareWindow.{h,cpp}`) currently compares two text files side by side in a 4-column `QTableView` (`DiffModel` + `SpanDelegate`) using `LineDiff::compare`. It has three limitations:

1. **All lines are always shown**: in a large file with a handful of changes, unchanged (`Kind::Equal`) and ignored (`Kind::Ignored`) lines clutter the view; there is no way to hide unchanged lines.
2. **Images are rejected as binary**: `readTextFile` calls `looksBinary()` (checking for `\0` in the first 8192 bytes) and refuses any non-text file with `"%1 is not a text file."`, so comparing two images (PNG, JPEG, BMP, GIF, WebP, etc.) is impossible.
3. **Binary/byte comparison is missing**: non-image binary files are also rejected, and even for text or binary files there is no byte-level (hex/offset) comparison mode.

This SPEC adds three capabilities to `CompareWindow`:

- **Hide unchanged lines**: a checkable `"Hide unchanged lines"` option in the options row that filters `DiffModel` (or its view/model presentation) to show only differing rows (`Removed`, `Added`, `Changed`) — optionally with a small context window or pure differing rows — while keeping `Next difference` / `Previous difference` and `CompareWindow::rows()`/`differences()` consistent.
- **Image compare**: when both files are readable images (`QImageReader::imageFormat()` succeeds for both), `CompareWindow` switches to a side-by-side image comparison view showing both images scaled to fit, their dimensions/format metadata, and an optional difference highlight / pixel-diff summary (count/percentage of differing pixels).
- **Byte compare**: a `"Byte compare"` mode (auto-selected when either file is non-image binary, or selectable manually via a mode toggle/checkbox) that reads raw bytes and displays differing byte offsets side by side in hex + ASCII, with `Next difference` / `Previous difference` stepping through differing byte runs and the status label reporting the total differing bytes.

### Problem statement

As the user, I want to hide unchanged lines in text comparisons, compare two images visually side by side, and compare binary files byte by byte, so that `CompareWindow` handles all file types I compare in a dual-pane file manager.

### Goals

- Keep existing text comparison behavior (`LineDiff::compare`, options, `Next`/`Previous` difference, `Swap sides`) intact when comparing text files with `"Hide unchanged lines"` unchecked.
- Allow hiding unchanged lines in text mode without losing line numbers or breaking `Next`/`Previous` difference navigation.
- Support side-by-side image comparison when both files are valid images.
- Support byte-by-byte comparison for binary files (and when byte mode is explicitly chosen) without crashing or hanging on large files.

## §B Background

- `CompareWindow` (`src/tools/CompareWindow.h:22-79`, `src/tools/CompareWindow.cpp:262-499`) is a `QDialog` with:
  - Path fields `m_left`, `m_right` and browse buttons;
  - Options row (`optionsRow`, `:309-320`): `m_whitespace` (`Ignore trailing whitespace`), `m_lineEndings` (`Ignore line endings`), `m_blank` (`Ignore blank lines`);
  - Action buttons (`buttons`, `:323-350`): `m_compare`, `m_swap`, `m_previous`, `m_next`;
  - Central `m_table` (`QTableView`, `:355-374`) backed by `DiffModel` (`:112-245`) and `SpanDelegate` (`:62-109`);
  - Bottom `m_status` (`QLabel`, `:376-378`).
- `compare(left, right)` (`CompareWindow.cpp:404-444`) calls `readTextFile()` (`:383-402`), which rejects any file containing a `\0` byte in its first `kBinarySniffBytes` (8192) bytes.
- `tests/compare.cpp` tests `LineDiff` and `CompareWindow` (including binary rejection at `:335`).

## §C Requirements (EARS Format)

- **REQ-COMPARE-001 (Hide unchanged lines)**:
  *When* the user toggles `"Hide unchanged lines"` in `CompareWindow`, *the system shall* hide all rows whose `LineDiff::Kind` is `Equal` or `Ignored` from the comparison table while preserving original 1-based line numbers on visible differing rows (`Removed`, `Added`, `Changed`), and *when* `"Hide unchanged lines"` is unchecked, *the system shall* restore all rows.
- **REQ-COMPARE-002 (Navigation with hidden unchanged lines)**:
  *While* `"Hide unchanged lines"` is active, *when* the user clicks `Next difference` or `Previous difference`, *the system shall* step through the visible differing rows without error, and *when* no differing rows exist, *the system shall* display an empty table and `"The files are the same."` in the status label.
- **REQ-COMPARE-003 (Image compare auto-detection & display)**:
  *When* `CompareWindow::compare(left, right)` is called and both files are valid images recognized by `QImageReader`, *the system shall* display both images side by side with their pixel dimensions and format, and *the system shall* report whether the images are pixel-identical or how many pixels differ in the status label.
- **REQ-COMPARE-004 (Image compare fallback)**:
  *When* one file is an image and the other is not (or one fails to decode), *the system shall* fall back to byte compare (or report the read error if a file cannot be opened) rather than failing with `"is not a text file."`.
- **REQ-COMPARE-005 (Byte compare mode)**:
  *When* either file is binary (contains `\0` in the sniff window) and the pair is not an image pair, OR *when* the user enables `"Byte compare"` mode, *the system shall* compare both files byte by byte, displaying differing byte offsets (hex offset, left hex/ASCII, right hex/ASCII) in the table, and *the system shall* report `"The files are the same."` when identical or the count of differing bytes in the status label.
- **REQ-COMPARE-006 (Swap sides across all modes)**:
  *When* the user clicks `Swap sides` in any mode (text, image, or byte), *the system shall* swap `left` and `right` paths, re-run the comparison in the active mode, and emit `swapped()`.
