# SPEC Review Report: PROJECT (project documents — product.md / structure.md / tech.md)
Iteration: 1/3
Verdict: FAIL
Overall Score: 0.88

Audit subject: `.moai/project/product.md`, `.moai/project/structure.md`, `.moai/project/tech.md` (document type `project`). Other files in `.moai/project/` were out of scope and not read.

Reasoning context ignored per M1 Context Isolation. The only author-side input used is the recorded owner decision that the documents carry no constraints / known-issues section and exclude the Rust/egui version and Linux support; that omission is not graded.

Method: every checkable factual claim was compared against `CMakeLists.txt`, `src/`, `tests/`, `.github/workflows/ci.yml`, `installer/windows.nsi`, `scripts/`, `resources/` and `README.md`. `build/`, `build-icons/`, `out/`, `target/` were not entered.

## Must-Pass Results
- [N/A] MP-1 REQ number consistency: the documents contain no `REQ-XXX` entries (project documents, not a SPEC). No numbering to check.
- [N/A] MP-2 EARS/GEARS format compliance: no requirement layer exists; judged against the project-document layer, which is descriptive. Nothing to grade.
- [N/A] MP-3 YAML frontmatter validity: none of the three documents has YAML frontmatter; the 12-field SPEC schema does not apply to project documents.
- [N/A] MP-4 Section 22 language neutrality: single-language project (C++20 / Qt 6); `tech.md:7` "C++20 (`CMAKE_CXX_STANDARD 20`, required)", `CMakeLists.txt:11-12`.
- [PASS] MP-5 D7 cross-SPEC reconciliation: no `SPEC-([A-Z][A-Z0-9]+-)+[0-9]+` reference occurs in any of the three documents (full read); `product.md:72` states the roadmap items "have no SPEC". No BLOCKING finding.
- [PASS] MP-6 D8 cross-platform discipline: the literal `syscall` does not occur in any of the three documents (full read). Auto-PASS per D8-4.
- [N/A] MP-7 clarification gate: no `plan.md` or `research.md` exists for this audit subject. No `[NEEDS CLARIFICATION` marker in the three documents.

## Category Scores (0.0-1.0, rubric-anchored)
| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 1.00 | 1.0 | Statements are specific and singular in meaning: `product.md:39` names `src/viewer/ViewerWindow.{h,cpp}`; `structure.md:41-43` gives target types and contents; `tech.md:62` gives the exact test command. No pronoun or scope ambiguity found. |
| Completeness | 1.00 | 1.0 | For a project document set: identity (`product.md:5-14`), audience (`product.md:22-26`), features (`product.md:28-58`), use cases (`product.md:60-68`), roadmap (`product.md:70-79`), directory tree, layering, module map, threading, persistence, tests, change guide (`structure.md:5-201`), stack, rationale, environment, build, test, packaging, CI, services, configuration (`tech.md:3-112`). The absent constraints section is an owner decision and not counted. |
| Testability (claim verifiability) | 0.75 | 0.75 | Most claims carry a file path or symbol and were confirmed (e.g. `structure.md:119` guard at `FileProxyModel.cpp:35` confirmed; `structure.md:188` `tests/fileops.cpp:412` confirmed; `tech.md:93` `RC_QT_VERSION: '6.10.3'` confirmed). One exact count is wrong and several approximations are loose (D4-D7). |
| Traceability (claims vs. code) | 0.75 | 0.75 | The great majority of code claims hold, but the table explicitly titled "verified from `#include` lines" (`structure.md:77`) holds three statements that the `#include` lines contradict (D1-D3). |

Aggregate: (1.00 + 1.00 + 0.75 + 0.75) / 4 = 0.875, reported as 0.88. No tier-specific PASS threshold is defined for document type `project` (the tier table in `spec-workflow.md` keys on the SPEC `tier:` field, which project documents do not have), so the verdict below rests on the blocking findings, not on the score.

## What Was Confirmed Correct
- Version 0.3.0 in all three places (`CMakeLists.txt:9`, `CFBundleVersion` / `CFBundleShortVersionString` in `resources/Info.plist`); bundle id `io.github.CJ-1981.rust-commander`; `LSMinimumSystemVersion` 13.0.
- CMake ≥ 3.21, C++20 required, `find_package(Qt6 6.5 REQUIRED ...)`, `app_core` as `STATIC` with the explicit file list, `PUBLIC` links, `qt_add_resources` reading `<file>` entries from the `.qrc`, `CTEST_TEST_TIMEOUT 60`, `APP_TESTS` with exactly the 16 names listed (`CMakeLists.txt`).
- `src/` top-level directories `app`, `panels`, `ops`, `tools`, `viewer`; every file named in the module tables exists; `Existing` enum order Cancel / Skip / Overwrite / SkipAll / OverwriteAll (`FileOps.h:14-20`); `FileOps`/`Shell` are namespaces; `OperationRunner` uses `QList<Job>`, `std::atomic<bool>`, `std::mutex` + `condition_variable`, `m_answered` / `m_abandoned`, `steady_clock` throttle, `waitForFinished` in the destructor (`OperationRunner.h:71-83`, `OperationRunner.cpp:32-219`).
- `FileModel` pools capped at 2 and 1 threads; all 11 settings keys and their accessor names (`Settings.cpp:22-142`); nine schemes in `kSchemes` (`Theme.cpp:192-225`); `--render` at 1180x660 and the organisation / domain / application names (`main.cpp:26, 63-71`).
- 16 test programs, 236 test functions, `QTEST_MAIN` in each, `ScriptedDialogs` in `tests/helpers.h:90`.
- CI triggers, `RC_QT_VERSION`, `jurplel/install-qt-action@v4` with archives `qtbase qtsvg`, the `release` job's two-zip / four-package checks, `gh release upload`; NSIS `VERSION` / `STAGE` / `SETUP` defines; `MACOS_CERT_P12` fed by `scripts/gen-cert.sh`; `upgrade.sh` / `upgrade.ps1` query the Releases API.
- Updater: `.zip` asset matched by platform token, SHA-256 compared against the asset `digest`, `rust-commander-update` folder, detached `/bin/bash` / `powershell` helper (`Updater.cpp:118-131, 214-215, 228, 258, 275`).
- README staleness claims in `product.md:79` hold: README says "nine test programs" (`README.md:245`), describes two archives (`README.md:259`), and says the Rust version "is on the `main` branch" (`README.md:5`) while `main` holds the Qt code.

## Defects Found (structured defect-list)
D1. INC-MAP-1 — structure.md:L82 — "`panels/PaneWidget.cpp` | `app/Dialogs.h`, `app/Icons.h`, `app/Settings.h`, `app/Theme.h`, ..." — `src/panels/PaneWidget.cpp` does not include `app/Theme.h` (directly or through `PaneWidget.h`, which includes only Qt headers). The table is headed "verified from `#include` lines" (L77), so this is a wrong statement, not an abbreviation. — Severity: minor — Class: blocking — Required fix: remove `app/Theme.h` from the `PaneWidget.cpp` row.
D2. INC-MAP-2 — structure.md:L93 — "The abstract `Dialogs` seam ... is included by ... `panels/PaneWidget.cpp`, every `tools/*Window.cpp` and `viewer/ViewerWindow.cpp`" — `src/tools/PropertiesWindow.cpp` includes only `PropertiesWindow.h` and `panels/FileModel.h`; it does not include `app/Dialogs.h`. Related, same row family (L84): `ChecksumWindow.cpp` does not include `app/Theme.h`, and `PropertiesWindow.cpp` includes neither `app/Dialogs.h`, `app/Theme.h`, an `ops/` header nor an engine header (it has no engine). — Severity: minor — Class: blocking — Required fix: change "every `tools/*Window.cpp`" to "every tool window except `PropertiesWindow.cpp`", and qualify the L84 row (theme header in Compare / MultiRename / Duplicates only; `PropertiesWindow.cpp` includes only `panels/FileModel.h`).
D3. DEP-1 — structure.md:L94 — "`Theme` depends on nothing else in `src/`." — `src/app/Theme.cpp:2` is `#include "Icons.h"`, so `Theme` depends on `app/Icons`. — Severity: minor — Class: blocking — Required fix: rewrite as "`Theme.cpp` includes only `Icons.h` besides its own header; `Icons` includes nothing else in `src/`" (confirmed: `Icons.h` includes only `<QString>`).
D4. COUNT-1 — structure.md:L22 — "`icons/`  # 36 Lucide SVGs + LICENSE.lucide + README.md" — `resources/icons/` holds 35 `.svg` files, and `resources/resources.qrc` lists 35 `<file>icons/...` entries. — Severity: minor — Class: blocking — Required fix: change 36 to 35.
D5. COUNT-2 — tech.md:L65 — "roughly 240 test functions in about 8.8k lines" — `tests/*.cpp` count 236 test functions in 8548 lines (8.5k). 240 is fine for "roughly"; 8.8k overstates by about 3%. — Severity: minor — Class: optional — Required fix: "about 8.5k lines".
D6. COUNT-3 — structure.md:L188 — "about 20 other `QSKIP`s guard platform conditions" — there are 18 `QSKIP` statements outside the Trash test; of these, 6 are in `tests/fileops.cpp` after L412, and the remainder are platform guards. — Severity: minor — Class: optional — Required fix: "about 18 other `QSKIP`s".
D7. ENV-1 — tech.md:L36 — "Optional: `gh` and `curl` for `scripts/upgrade.sh`" — `upgrade.sh` also requires `/usr/bin/python3` (`scripts/upgrade.sh:36, 52`) when `gh` is absent, and `curl` is only needed without `gh`. — Severity: minor — Class: optional — Required fix: "`gh` or `curl` plus `/usr/bin/python3` for `scripts/upgrade.sh`".
D8. CI-1 — tech.md:L9 — "Visual Studio 2022 MSVC (Windows)" — accurate for the required local environment (`tech.md:35`, `README.md:201`), but the CI comment at `.github/workflows/ci.yml` (Windows job, "Set up the MSVC build environment") says `windows-latest` ships Visual Studio 2026 and relies on toolset compatibility. The Generator row may be read as describing CI. — Severity: minor — Class: optional — Required fix: add "(CI's runner currently has VS 2026; its toolset is binary compatible)" or leave the row as the local requirement and say so.
D9. TREE-1 — structure.md:L7-33 — the directory tree lists only `.github/workflows/ci.yml` though `label-sync.yml` exists, and omits `.moai/` (the location of these documents) and the other tooling directories at the root. Only `build/`, `build-icons/`, `out/`, `target/` are excluded by the scope line (L3), so the tree is not a complete top-level map. — Severity: minor — Class: optional — Required fix: either list `.moai/`, `.github/workflows/label-sync.yml` and the other root entries, or extend the L3 scope note to say tooling / agent-configuration directories are left out.
D10. HEAD-1 — product.md:L70 — "## §Roadmap" is the only heading with a `§` prefix; the other H2s in the same file and in `structure.md` / `tech.md` use plain names, and `structure.md` uses `§` only for cross-references into named sections. — Severity: minor — Class: optional — Required fix: rename to "## Roadmap" (and update the reference at `structure.md:11`, which says "product.md §Roadmap").

## Regression Check (Iteration 2+ only)
Not applicable (iteration 1).

## Recommendation
The verdict is FAIL on the strength of D1-D4 only: each is a statement the documents present as verified fact that the repository contradicts. None is a design or scope problem, and the three documents are otherwise accurate and well grounded; the remaining six findings are optional and do not affect the verdict.

Fix route for the author (structure.md only, for the blocking items):
1. L82: drop `app/Theme.h` from the `PaneWidget.cpp` row (D1).
2. L84 and L93: except `PropertiesWindow.cpp` from "every `tools/*Window.cpp`" and qualify the tool-window include row (D2).
3. L94: state the `Theme.cpp` → `Icons.h` include (D3).
4. L22: 36 → 35 (D4).

The confirming re-audit (iteration 2) is scoped to D1-D4 plus a regression check over them.
