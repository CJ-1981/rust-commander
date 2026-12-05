# SPEC-ARCH-001 — Compact (for the run phase)

Compress and extract archives. Tier L, `depends_on: [SPEC-OPS-002]`
(on `main` at `5316d24`, `status: implemented` — the strict pre-flight
waits for `completed` or a logged override). The run waits for
`SPEC-THUMB-001` and `SPEC-TABS-001` to merge (shared files, textual
conflicts only — `plan.md` §0). Re-read every cited line on the run's
`main` first; M0 probes the vendored build before M1 (plan.md §J).
Full form: `spec.md`, `plan.md`, `acceptance.md`.

## Requirements

- **REQ-ARCH-001** — Compress to .zip beside the selection, named
  after it (one item: its base; several: the folder shown; taken:
  "name 2"), written under a temp name, complete before it carries the
  real one, selected when ready.
- **REQ-ARCH-002** — Compress to .tar by the same rules.
- **REQ-ARCH-003** — the archive holds the selection (folders walked,
  links as links, items at the root), never itself; measured before
  anything is written; reports input bytes.
- **REQ-ARCH-004** — Extract here into the folder shown; per-entry
  clash questions (Replace/Skip/Keep both/Rename/all), the folder
  question once per folder.
- **REQ-ARCH-005** — Extract to its own folder (per archive, several
  fine), named after the archive's base, taken names numbered without
  asking, built under a temp folder renamed complete, no questions
  inside.
- **REQ-ARCH-006** — Extract to the other pane (`transfer`'s other
  pane); disabled while both panes show one folder.
- **REQ-ARCH-007** — every entry checked before anything is written:
  `..`, absolute paths, symlink/hardlink entries refuse the job, the
  error names the entry.
- **REQ-ARCH-008** — free space < uncompressed total + 64 MiB refuses
  before writing; a mid-job shortage fails the job and removes what
  it wrote (whole temp for own-folder, the job's write set for here).
- **REQ-ARCH-009** — >200×, ≥10 GB, >1,000,000 entries refuse before
  writing; unknown sizes enforce the same bounds on the running totals.
- **REQ-ARCH-010** — nothing replaced without the clash question on
  the GUI thread; own-folder mode asks nothing inside.
- **REQ-ARCH-011** — jobs through `OperationRunner` (queue, Pause,
  Stop, bytes on every report); stopped compress leaves no archive;
  stopped/failed own-folder extract leaves nothing at the real name;
  stopped extract-here keeps what is done (house rule); failed
  extract-here rolls back its own writes.
- **REQ-ARCH-012** — suffixes `.zip` `.tar` `.tar.gz` `.tgz`
  (case-insensitive) recognised; the extract actions enabled by the
  suffix rules; double-click still opens with the application.

## Library (the open choice is marked in plan.md §B)

libarchive + zlib, vendored under `third_party/`, compiled static into
`app_core` (shared CRT on MSVC; universal on macOS by building from
source). Write: zip (deflate), tar (restricted pax). Read: zip, tar,
`.tar.gz` (gzip filter). 7-Zip/RAR readers compiled in but out of
scope — `ARCH-002`. No CI, deployer or installer change. The closest
alternative: system `bsdtar`/`tar.exe` via `QProcess` — lost on owned
path-escape refusal, byte progress and version drift. M0 pins the
version and option names; H-2 has the compile-into-our-CMake fallback.

## Acceptance criteria

Twelve criteria over twenty-three tests (16 archives slots, +2
operationrunner, +5 mainwindow). AC-001 naming+selection · AC-002 tar
· AC-003 contents+measured bytes · AC-004 extract here and its
questions · AC-005 own folder(s) under a temp name · AC-006 other pane
· AC-007 path escapes refused · AC-008 space refused/rolled back ·
AC-009 bomb limits · AC-010 own-folder asks nothing · AC-011 runner
jobs, bytes, the three stop behaviours · AC-012 suffix rule, enabled
actions, `.tar.gz`. Given-When-Then in `acceptance.md` §D; plan.md §I
maps each to its slot and milestone.

Expected totals (deltas are the claim; absolutes re-measured at M0):
`test_archives` new, 16 slots → `Totals: 18 passed, 0 failed, 0
skipped` on macOS/Linux (Windows 17/0/1 — AC-003's link face is a
Unix face); `test_operationrunner` +2 (23 → 25/0/1); `test_mainwindow`
+5 (52 → 57/0/0); `test_fileops` 47/0/1, `test_panewidget` 48/0/0,
`test_operationswindow` 10/0/1 unchanged; suite 19 programs,
`0 tests failed`. QtTest's `Totals` counts `initTestCase`/
`cleanupTestCase`. Baselines measured 2026-12-05 at `main` `f36c839`,
suite 18/18.

## Files to modify

- `[ADD] third_party/zlib/`, `third_party/libarchive/` (pinned trees)
- `[ADD] src/ops/Archives.{h,cpp}` — the engine: naming, compress,
  the listing/validation pass, extract (fresh-folder and extract-here),
  the clash rules, the rollback, `Limits`
- `[ADD] tests/archives.cpp`
- `[ADD] resources/icons/file-archive.svg`,
  `resources/licenses/libarchive.txt`, `resources/licenses/zlib.txt`
- `[MODIFY] src/ops/OperationRunner.{h,cpp}` — `compress`/`extract`
  enqueue methods
- `[MODIFY] src/app/MainWindow.{h,cpp}` — five actions, the context
  menu list, the File menu, `refreshActions` rules
- `[MODIFY] src/panels/PaneWidget.{h,cpp}` — `compressSelected`,
  `extractSelected`
- `[MODIFY] CMakeLists.txt` — the third-party glue, `Archives.cpp`,
  `archives` in `APP_TESTS`
- `[MODIFY] resources/resources.qrc` — the licence texts
- `[MODIFY] tests/operationrunner.cpp` (+2), `tests/mainwindow.cpp` (+5)

Not modified: `FileOps.*`, `Dialogs.*`, `Settings.*`, `FileModel`,
`FileProxyModel`, `FileView`, `Theme`, `Shell`, the Updater, CI,
installer, scripts, `README.md` (sync phase).

## Exclusions

- No writing gzip/bzip2/xz/zstd; no 7-Zip or RAR commands; no
  encrypted, split or password archives; no format dialog or
  compression-level choice.
- No archives as folders, no in-pane browsing, no drag-out
  (`ARCH-002`); double-click keeps `Shell::open`.
- No undo; no extract preview or per-entry log; no Settings keys; no
  shortcut keys (recommended; owner may name some).
