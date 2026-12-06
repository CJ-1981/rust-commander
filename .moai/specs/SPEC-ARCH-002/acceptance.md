# SPEC-ARCH-002 — Acceptance Criteria

Format: Given-When-Then, binary-testable. Requirements live in `spec.md` §C.

## §A AC Matrix

| AC | Given | When | Then | Requirement |
|---|---|---|---|---|
| AC-001 | A pane showing a folder containing `.zip`, `.tar`, `.7z`, and `.rar` archives | The user activates each archive | The pane enters each archive as a virtual folder and lists its top-level entries | REQ-ARCH2-001, REQ-ARCH2-002 |
| AC-002 | A pane inside an archive virtual folder with subdirectories | The user enters a subdirectory, then triggers `Up`, `Back`, and `Forward` | Subdirectory contents load; `Up` from root returns to the host folder; `Back`/`Forward` restore history | REQ-ARCH2-003 |
| AC-003 | A pane inside an archive with selected files and a subfolder | The user copies the selection to a real folder in the other pane | Only the selected entries and subfolder tree are extracted via `OperationRunner`; safety checks and clash prompts apply | REQ-ARCH2-004 |
| AC-004 | A writable archive (`.zip`, `.tar`, `.7z`) open in a pane and real files in the other pane | The user copies the real files into the archive | The archive is rebuilt atomically via a temp file, contains both old and new entries, and the pane reloads | REQ-ARCH2-005 |
| AC-005 | A read-only archive (`.rar`) open in a pane | The user attempts to copy files into it | The write is refused with a clear message and the `.rar` file is untouched | REQ-ARCH2-005 |
| AC-006 | A copy-in job in progress or a corrupt/encrypted archive | The user stops the job or opens the corrupt/encrypted archive | Temporary files are cleaned up, the original archive is intact, and the error is reported | REQ-ARCH2-006 |

## §B Traceability

| REQ | AC |
|---|---|
| REQ-ARCH2-001 | AC-001 |
| REQ-ARCH2-002 | AC-001 |
| REQ-ARCH2-003 | AC-002 |
| REQ-ARCH2-004 | AC-003 |
| REQ-ARCH2-005 | AC-004, AC-005 |
| REQ-ARCH2-006 | AC-006 |
