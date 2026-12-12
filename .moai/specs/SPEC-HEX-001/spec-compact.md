# SPEC-HEX-001 (compact)

Full text: `spec.md`, `plan.md`. `SPEC-THUMB-001` is **merged** — its
rewrite of `showViewer`, the branch point this SPEC inserts into, is on
`main`. `depends_on` is kept only for the run gate's strict check
(`completed`; THUMB-001 reads `implemented` until its sync closes —
plan.md §0). Re-read every cited line on the run's `main` first (plan.md
§0, §L H-1);

M0 probes the Qt facts before any edit (`research.md` §10).

## Requirements

- **REQ-HEX-001** — While a readable file is shown: rows of sixteen
  bytes, each with the offset in hex, the bytes as hex pairs, and the
  same bytes as characters (non-printables a placeholder); the last row
  only the bytes the file has.
- **REQ-HEX-002** — The file is read only in fixed-size blocks, only for
  the rows shown or about to be; never the whole file for a part; the
  count of bytes read is reachable so a test can bound it without a big
  file.
- **REQ-HEX-003** — The window opens the file read-only; nothing in it
  changes a byte on disk.
- **REQ-HEX-004** — `F3` on a file that is not text (and is not a
  picture — the image viewer takes those) opens the hex window, with the
  open-with-its-application button still there; `F3` on a text file
  still opens the text viewer.
- **REQ-HEX-005** — `Shift+F3` opens the hex window on the cursor's
  file, whatever its type; enabled exactly when the cursor names an
  existing file (the `showViewer` gate — a folder or missing path
  leaves it disabled, and pressing it opens nothing); `F3`
  keeps its today meaning.
- **REQ-HEX-006** — Up/Down one row, PageUp/PageDown one window of rows,
  Home first, End last; the ends stop it; the shown rows follow.
- **REQ-HEX-007** — Marked rows (mouse as the file list marks, and
  `Shift`+arrows) copied by `Ctrl+C` as the hex text shown, top to
  bottom; a marking over the bound copies its first 4,096 rows and the
  window says so (the bound is plan.md §F's, marked for the owner);
  nothing marked, nothing copied.
- **REQ-HEX-008** — The window carries a Text/Hex control (Hex chosen);
  Text, or `Shift+F3` in the window, hands the file to the text viewer
  and closes the hex window; a non-text file handed over shows the
  placeholder as today.
- **REQ-HEX-009** — A file that cannot be read: said so, with the
  open-with button, keys alive, Esc closes; a file beyond the ~32 GiB
  row ceiling refused with the same fallback row and button, its
  message naming the size — too large, not unreadable (the file is
  readable).
- **REQ-HEX-010** — Painted in the scheme in use (base, alternate, quiet
  offsets, text-colored bytes and characters, the scheme's selection),
  in the fixed font the viewer draws with, sized as the app's text size
  sizes the viewer's text.
- **REQ-HEX-011** — Everything beside it stays: text viewer, editor,
  image viewer, Enter, double-click; the text window carries no hex
  branch (hex has neither the margin nor the find bar); closing the main
  window closes the hex windows, asking nothing.

## Acceptance criteria

Eleven, Given-When-Then in `acceptance.md` §D; plan.md §I maps each to
its slot and milestone. Scope check:
`git diff --name-only -- src tests CMakeLists.txt resources`.

| AC | Requirement | Test |
|---|---|---|
| AC-001 | 001 | hex · `rowsAreOffsetHexPairsAndCharacters` |
| AC-002 | 002 | hex · `onlyTheRowsShownAreRead` |
| AC-003 | 003 | hex · `nothingInTheHexWindowChangesTheFile` |
| AC-004 | 004, 011 | mainwindow · `aFileThatIsNotTextOpensAsHexOnF3` |
| AC-005 | 005 | mainwindow · `shiftF3OpensHexForAnyFile` |
| AC-006 | 006 | hex · `theKeysWalkTheRows` |
| AC-007 | 007 | hex · `markedRowsCopyAsShown` |
| AC-008 | 008 | hex · `theSwitchHandsOverToTheTextViewer` |
| AC-009 | 009 | hex · `aFileThatCannotBeReadSaysSoAndOffersItsApplication` |
| AC-010 | 010 | hex · `theSchemePaintsItAndTheFixedFontSizesIt` |
| AC-011 | 011 | mainwindow · `theHexWindowsCloseWithTheWindow` |

Expected totals (the deltas are the claim; absolutes re-measured at M0,
whatever merges before the run moves them; the house Totals rule is declared slots
+ 1 — `initTestCase`, no `cleanupTestCase`): `test_hex` new, 8 slots ->
9 passed; `test_mainwindow` +3 -> 86 on today's measured baseline of
83; `test_viewer` 25 unchanged; `test_fileview` 38 measured, 54 by its
source; suite 24 programs on today's `main` (25 on Apple), 25 with `hex`.

## Files to modify

- `[ADD] src/viewer/HexModel.h` / `.cpp` — the model: rows, renderer,
  pages, counters, the ~32 GiB cap.
- `[ADD] src/viewer/HexWindow.h` / `.cpp` — the window: table, keys,
  Text/Hex control, copy, fallback row, hand-over, `looksText`.
- `[MODIFY] src/app/MainWindow.h` — one `Actions` field.
- `[MODIFY] src/app/MainWindow.cpp` — the action, the File-menu line,
  `refreshActions`, the `showViewer` branch, the close cascade.
- `[ADD] resources/icons/binary.svg`; `[MODIFY] resources/resources.qrc`
  (one line).
- `[MODIFY] CMakeLists.txt` — four viewer lines + `hex` in APP_TESTS.
- `[ADD] tests/hex.cpp` (8 slots); `[MODIFY] tests/mainwindow.cpp`
  (+3 slots, one helper).

Not modified: `ViewerWindow.{h,cpp}` (called, never edited),
`Highlighter`, `Theme`, `Settings`, `Dialogs`, `src/panels`, `src/ops`,
`src/tools`, other test programs, `README.md` (sync phase).

## Decisions taken on recommended defaults (owner may overrule)

- The keys: `Shift+F3` (the owner's open question, plan.md §D;
  alternatives: `Ctrl+Alt+H` — free in the app but `Cmd+Option+H` is
  macOS's Hide Others — or no key at all. `Ctrl+Alt+T`, Ferry's own
  text-switch key, is taken: Terminal, `MainWindow.cpp:465`).
- `F3` on a file that is not text shows hex, button still there
  (the owner's open question, plan.md §E; alternative: keep the
  placeholder, hex only by `Shift+F3`).
- The copy is the row as shown: offset, pairs, characters (the owner's
  open question, plan.md §F; alternatives: pairs only, raw bytes — the
  binary MIME form, per-copy choice) — bounded at the first 4,096
  marked rows of a larger marking, the window saying so (the bound and
  its unit are the owner's open question, plan.md §F's second marker;
  alternatives: a byte-based bound — the same 64 KiB — or copy
  restricted to the shown rows).
- The switch is a Text/Hex control in the hex window with hand-over
  (open the other face, close this one); from the text window, back to
  hex is Esc then `Shift+F3` (the owner's open question, plan.md §G;
  alternatives: leave both open; a switch in the text viewer too —
  touches `ViewerWindow`, EDIT-001's file).
- Go-to-offset stays out (`spec.md` §G; the brief's recommended
  default).
- Renderer spelling: lowercase hex, `'.'` placeholder, single space
  between pairs, offsets at least 8 digits (plan.md §C; the tests pin
  the behaviour, not the wording).

## Exclusions

- Any write path: no hex editor, no save, no patching.
- Go-to-offset; search inside hex; bookmarks; a status line; remembered
  positions.
- Word views, endianness, byte-value coloring, character-set columns,
  other row widths; any style-sheet block of its own.
- Changes to `ViewerWindow`, `Highlighter`, `Theme`, `Settings`,
  `Dialogs`, the panes, the operations, the tools; key-row / toolbar /
  context-menu buttons; a `hex` command-line word; find and replace in
  hex.
- Files beyond the ~32 GiB ceiling beyond refusing them; directories
  and special files; watching a file that changes while shown.
