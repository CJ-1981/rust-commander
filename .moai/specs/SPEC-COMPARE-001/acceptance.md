# SPEC-COMPARE-001 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements live in `spec.md` §C.

Run command:
```
QT_QPA_PLATFORM=offscreen ./build/bin/test_compare
```

## §A AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | Two text files with 100 lines where only lines 10 and 90 differ | `CompareWindow::compare()` runs and `hideUnchangedBox()->setChecked(true)` is toggled | `m_table->model()->rowCount()` drops to only the differing rows (2 rows), original line numbers 10 and 90 are preserved, and unchecking restores all rows | REQ-COMPARE-001 |
| AC-002 | Two text files with differing lines and `hideUnchangedBox()` checked | `nextButton()->click()` and `previousButton()->click()` are triggered | Selection moves between visible differing rows without error; for identical files with hide-unchanged checked, `rowCount()` is 0 and status says `"The files are the same."` | REQ-COMPARE-002 |
| AC-003 | Two valid PNG images (one identical pair, one with 4 differing pixels) | `CompareWindow::compare()` runs on each pair | `CompareWindow` switches to the image view, displays dimensions/format, and status reports `"The images are the same."` for the identical pair and `"4 differing pixels"` (or equivalent) for the modified pair | REQ-COMPARE-003 |
| AC-004 | One valid PNG image and one binary/text file | `CompareWindow::compare()` runs | Does not fail with `"is not a text file."`; falls back to byte compare (or reports open error if unreadable) | REQ-COMPARE-004 |
| AC-005 | Two binary files containing `\0` bytes, differing at offset `0x04` | `CompareWindow::compare()` runs (or `byteCompareBox()->setChecked(true)` on any two files) | `CompareWindow` displays byte-level diff rows with hex offsets, `differences() > 0`, and status reports differing byte count; identical binary files report `"The files are the same."` | REQ-COMPARE-005 |
| AC-006 | Any active mode (text with hide-unchanged, image, or byte) | `swapButton()->click()` is triggered | `leftField()` and `rightField()` swap, comparison re-runs in the active mode, and `swapped()` signal is emitted | REQ-COMPARE-006 |
