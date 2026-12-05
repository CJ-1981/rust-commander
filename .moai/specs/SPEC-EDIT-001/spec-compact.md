# SPEC-EDIT-001 (compact)

Full text: `spec.md`, `plan.md`. Re-read every cited line on the run's
`main` first (plan.md §0, §L H-7); M0 probes the Qt facts before any
edit (research.md §8). The reload tests rewrite files through a local
truncating helper — the shared `writeFile` does not truncate
(plan.md §L H-1).

## Requirements

- **REQ-EDIT-001** — While a text file is shown (viewer and editor), the window shall draw the line numbers in the left margin, from 1, always, no setting; painted only, in the scheme's colors; none when the file is not text.
- **REQ-EDIT-002** — The cursor's line's number shall be painted in `accent()`, every other in `muted()`; it follows the cursor.
- **REQ-EDIT-003** — `Ctrl+F` shows the search bar and puts the keyboard in its field; Esc with the bar open closes the bar, runs nothing, and gives the keyboard back to the text; the window's close-on-Esc stays for when the text has the keyboard.
- **REQ-EDIT-004** — While the field holds text, every match is washed in the background (case-insensitive unless REQ-EDIT-006 says otherwise); an empty field washes none; the washes never change the text or the flag.
- **REQ-EDIT-005** — Return / next moves to the following match (wrapping to the first), Shift+Return / previous to the one before (wrapping to the last); the current match is marked apart from the others.
- **REQ-EDIT-006** — The bar carries a case-sensitivity and a whole-word choice; on, they narrow the matches; together they compose.
- **REQ-EDIT-007** — In the editor only, the bar also holds a replace field with Replace (current match, then on) and Replace All (every match, one undo step), editing through the document so the flag is set and `save()` keeps the encoding and line endings; the viewer's bar has no replace row.
- **REQ-EDIT-008** — When another program changes the file while there is no unsaved change, the window loads the new version the same way it loads at open, puts the cursor back on its line (the last line when the new text is shorter), and asks nothing.
- **REQ-EDIT-009** — When another program changes the file while there is an unsaved change, the window asks first: loading replaces the text and clears the flag, keeping leaves both; asked again for a later change.
- **REQ-EDIT-010** — The window's own save raises no question and changes no text; the file is treated as the window left it.
- **REQ-EDIT-011** — The SPEC-VIEW-001 protections hold throughout: text and flag untouched by washing, numbers or opening; `save()` writes the same bytes as before for the same text; a reload passes through the same `decode()` and the highlighter recolours; a non-text file is shown as today (no numbers, no bar, no watching).

## Acceptance criteria

Twelve, Given-When-Then in `acceptance.md` §D; plan.md §I maps each to
its slot and milestone. Scope check:
`git diff --name-only -- src tests CMakeLists.txt`.

| AC | Requirement | Test (viewer) |
|---|---|---|
| AC-001 | 001 | `lineNumbersShowInViewAndEdit` |
| AC-002 | 002 | `theCursorLinesNumberIsBrighter` |
| AC-003 | 001, 011 | `aFileThatIsNotTextShowsNoNumbersAndNoBar` |
| AC-004 | 003 | `findOpensAndEscapeGivesTheKeyboardBack` |
| AC-005 | 004 | `typingHighlightsEveryMatchAndClearingClearsThem` |
| AC-006 | 005 | `nextAndPreviousMoveAndWrap` |
| AC-007 | 006 | `caseAndWholeWordsChoicesNarrowTheMatches` |
| AC-008 | 007 | `replaceKeepsTheEncodingAndTheEndings` |
| AC-009 | 008 | `aFileChangedOutsideReloadsAndKeepsThePlace` |
| AC-010 | 009 | `aChangeOutsideAsksWhenThereAreUnsavedChanges` |
| AC-011 | 010 | `theWindowsOwnSaveAsksNothing` |
| AC-012 | 008, 011 | `theViewerProtectionsHold` |

Expected totals (the delta is the claim; absolutes re-measured at M0):
`test_viewer` +12 slots -> `Totals: 37 passed, 0 failed, 0 skipped`
(measured before on 2026-12-05, re-measured unchanged: 25);
`test_mainwindow` 58 and `test_fileview` 25 unchanged (re-measured
2026-12-05 after the TABS merge); suite 18 programs on today's
`main`.

## Files to modify

- `[ADD] src/viewer/NumberedTextEdit.h` — the text edit with the margin.
- `[ADD] src/viewer/NumberedTextEdit.cpp`
- `[MODIFY] src/viewer/ViewerWindow.h` — the bar, watcher, timer, handler members.
- `[MODIFY] src/viewer/ViewerWindow.cpp` — the constructor swap, the margin's visibility switch, the bar, the find key, the reload handler.
- `[MODIFY] CMakeLists.txt` (`:63-64`, two added lines).
- `[MODIFY] tests/viewer.cpp` (+12).

Not modified: `Highlighter.{h,cpp}`, `Theme.{h,cpp}`, `MainWindow`, the
panes, `Settings`, `Dialogs`, `src/ops`, `src/tools`, `resources/`,
other test programs, `README.md` (sync phase).

## Decisions taken on recommended defaults (owner may overrule)

- Line numbers always on for text files, no setting (`plan.md` §E —
  the owner's open question; alternative: a `Settings` key, default on).
- Regular expressions out of the find bar (`plan.md` §F — the owner's
  open question; alternative: a third toggle in the bar).
- The reload question's No and Cancel both keep the text and both
  re-ask (`plan.md` §D — the owner's open question; alternative:
  Cancel silences re-asking until the window closes).
- Washes: matches in `Theme::hover()`, the current match in
  `Theme::accent()`; margin in `muted()`/`accent()` at paint time
  (`plan.md` §B, §G).
- The bar sits under the text edit; the key is `Ctrl+F`
  (`QKeySequence::Find`), free inside this window (`plan.md` §C, §G).
- Reload: 150 ms debounce (the pane's constant), a one-direction
  compare of the bytes the window would save against the file's bytes,
  through `save()`'s own encoding and line-ending rules — so the
  window's own save is a no-op that clears no undo history, honest for
  `\r\n` and Latin-1 files too; cursor-line keep with a clamp, watcher
  re-armed after every handled change (`plan.md` §D).

## Exclusions

- Regex find; wildcards; find-in-selection; `\1` replacements; a match
  counter; persisted find choices or history.
- A line-number setting; any new `Settings` key.
- Reload diff/merge/backup; deletion markers; watching any other file;
  reloading non-text files or other tools' windows.
- Any change to `MainWindow`, the panes, the F3/F4 path, `Settings`,
  `Dialogs`, `Highlighter`, the non-text branch; a third presentation
  mode (HEX-001); find across windows.
