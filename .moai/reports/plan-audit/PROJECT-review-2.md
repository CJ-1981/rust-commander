# SPEC Review Report: PROJECT (project documents — product.md / structure.md / tech.md)
Iteration: 2/3
Verdict: PASS
Overall Score: 0.94

Audit subject: `.moai/project/product.md`, `.moai/project/structure.md`, `.moai/project/tech.md` (document type `project`). Scope per the Retry Loop Contract: the ten defects of `PROJECT-review-1.md`, plus a check that the revised text introduced no new factual errors.

Reasoning context ignored per M1 Context Isolation. The owner decision that the documents carry no constraints / known-issues section and exclude the Rust/egui version and Linux support is not graded.

Evidence was taken from the current `src/` `#include` lines, `resources/`, `tests/`, `scripts/upgrade.sh`, `.github/workflows/ci.yml` and the repository root listing. No audited document was modified.

## Must-Pass Results
- [N/A] MP-1 REQ number consistency: no `REQ-XXX` entries in project documents.
- [N/A] MP-2 EARS/GEARS format compliance: no requirement layer; nothing to grade.
- [N/A] MP-3 YAML frontmatter validity: project documents carry no frontmatter.
- [N/A] MP-4 Section 22 language neutrality: single-language project (C++20 / Qt 6).
- [PASS] MP-5 D7 cross-SPEC reconciliation: no `SPEC-...` reference in the three documents; `product.md:72` still states the roadmap items have no SPEC.
- [PASS] MP-6 D8 cross-platform discipline: the literal `syscall` does not occur in the three documents.
- [N/A] MP-7 clarification gate: no `plan.md` / `research.md`; no `[NEEDS CLARIFICATION` marker.

## Category Scores (0.0-1.0, rubric-anchored)
| Dimension | Score | Rubric Band | Evidence |
|-----------|-------|-------------|----------|
| Clarity | 1.00 | 1.0 | Unchanged text and the revisions are each singular in meaning; `structure.md:85` now names each window file and what it includes, `tech.md:9` separates the local requirement from the CI runner. |
| Completeness | 1.00 | 1.0 | No section removed; `structure.md:3` gained the scope note that D9 asked for, `tech.md:65` gained the helpers-header count. |
| Testability (claim verifiability) | 0.75 | 0.75 | Counts are now exact (35 icons, 236 test functions, 8548 + 125 lines, 18 `QSKIP`). Two statements remain loosely worded, not wrong in effect: `tech.md:36` on `gh` / `curl` (D11) and `structure.md:190` on what the 18 skips guard (D12). |
| Traceability (claims vs. code) | 1.00 | 1.0 | Every row of the include table (`structure.md:82-89`) and every rule at `structure.md:92-96` now matches the `#include` lines, including the `ChecksumWindow.h` → `tools/Checksums.h` claim and the `Theme.cpp` → `Icons.h` claim. |

Aggregate: (1.00 + 1.00 + 0.75 + 1.00) / 4 = 0.94. The score rose from 0.88; no STOP signal.

## Defects Found (structured defect-list)
D11. ENV-2 — tech.md:L36 — "`scripts/upgrade.sh` uses `gh` when installed, otherwise `curl` plus `/usr/bin/python3` (to parse the Releases API)" — reads as "either `gh`, or `curl` + `python3`". The script uses `curl` + `/usr/bin/python3` unconditionally for the digest step (`scripts/upgrade.sh:52`), even when `gh` is installed; `gh` only replaces the release lookup (`upgrade.sh:34`) and the download (`upgrade.sh:43`). Residual of D7, reworded but not fully accurate. Both tools are part of a standard macOS installation, the only platform the script targets, so no reader's setup changes. — Severity: minor — Class: optional — Required fix: "`gh` when installed for the release lookup and the download; `curl` plus `/usr/bin/python3` always, for the digest".
D12. COUNT-4 — structure.md:L190 — "18 other `QSKIP` statements guard platform conditions (links, folder permissions, firmlinks, Windows file locking)" — the count is right (19 `QSKIP` statements in `tests/*.cpp` minus the Trash one at `tests/fileops.cpp:413`). "Platform conditions" is slightly broad: three are "folder permissions don't apply to this user" / "root reads every folder" (`tests/filemodel.cpp:212`, `tests/duplicates.cpp:485`, `tests/filesearch.cpp:313, 318`), which depend on the account, and one is "the temp volume tells cases apart" (`tests/fileops.cpp:690`), which depends on the machine's volume layout. — Severity: minor — Class: optional — Required fix: "guard platform or environment conditions".
D13. TREE-2 — structure.md:L3, L7-34 — the root listing `aqtinstall.log` (git-ignored via `*.log`) and `.github/actions/`, `.github/labels.yml`, `.github/branch-protection.json.gtmpl` are not in the tree and not named in the exclusion note, which says "other workflow files under `.github/workflows/`" and "for example `label-sync.yml`". — Severity: minor — Class: optional — Required fix: none needed; if wanted, widen the note to "the rest of `.github/`".

No blocking defects remain.

## Regression Check (Iteration 2)
Defects from iteration 1:
- D1: `PaneWidget.cpp` listed as including `app/Theme.h` — RESOLVED: `structure.md:83` now lists exactly the eleven quoted includes of `src/panels/PaneWidget.cpp` and adds "(no `app/Theme.h`)"; `PaneWidget.h` includes only Qt headers.
- D2: "every `tools/*Window.cpp`" includes `Dialogs`; theme header over-generalised — RESOLVED: `structure.md:85` lists the five window files with `app/Dialogs.h` and restricts `app/Theme.h` to Compare, MultiRename and Duplicates (matches `CompareWindow.cpp:4`, `MultiRenameWindow.cpp:4`, `DuplicatesWindow.cpp:4`); `ChecksumWindow.cpp` has only `ChecksumWindow.h`, `app/Dialogs.h`, `panels/FileModel.h`. `structure.md:86` gives `PropertiesWindow.cpp` its own row. `structure.md:95` now says "every tool window except `PropertiesWindow.cpp`".
- D2 (engine-header claim, checked as new text): `structure.md:85` "`ChecksumWindow.h` includes `tools/Checksums.h`" — confirmed at `src/tools/ChecksumWindow.h:13`. The other four get their engine header through their window header too (`CompareWindow.h:8`, `DuplicatesWindow.h:11`, `MultiRenameWindow.h:10`, `SearchWindow.h:21`); "either directly or through their window header" holds.
- D3: "`Theme` depends on nothing else in `src/`" — RESOLVED: `structure.md:96` now says `Theme.cpp` includes only `app/Icons.h` besides its own header and that `Icons` includes nothing else in `src/`; confirmed (`Theme.cpp:1-2`, `Icons.cpp:1`, `Icons.h:3` is `<QString>`).
- D4: 36 Lucide SVGs — RESOLVED: `structure.md:23` says 35; `resources/icons/*.svg` = 35.
- D5: "about 8.8k lines" — RESOLVED: `tech.md:65` says 236 test functions in about 8.5k lines, `tests/helpers.h` adds 125; confirmed 236 / 8548 / 125.
- D6: "about 20 other `QSKIP`s" — RESOLVED as to count: `structure.md:190` says 18; confirmed 18. Wording residual recorded as D12 (optional).
- D7: `upgrade.sh` requirements — PARTLY RESOLVED: `/usr/bin/python3` is now named (`tech.md:36`). The `gh`-versus-`curl` split is not accurate; recorded as D11 (optional).
- D8: VS 2022 versus the CI runner — RESOLVED: `tech.md:9` now states VS 2022 as the documented local requirement (`README.md:201, 227`) and that CI's `windows-latest` ships Visual Studio 2026 with a binary-compatible toolset for the `msvc2022_64` Qt package, and that CI sets up the MSVC environment before configuring; matches the comment and steps at `.github/workflows/ci.yml:295-299`. The statement rests on the workflow's own comment, which is the only record of the runner image in the repository.
- D9: tree omissions — RESOLVED: `structure.md:3` names the tooling and agent-configuration entries left out and the workflow-file omission; `structure.md:12-13` marks the omitted workflows in the tree. All nine named entries exist at the root. Residual recorded as D13 (optional).
- D10: `## §Roadmap` — RESOLVED: `product.md:70` is `## Roadmap`; the cross-reference at `structure.md:11` now reads "the Roadmap section of product.md".

New-text check (no further findings): `structure.md:83, 85, 86, 95, 96` match the include lines; `tech.md:9` matches CI; `tech.md:36` see D11; `tech.md:65` counts confirmed; `structure.md:23` confirmed. The rest of the three documents is unchanged from iteration 1 apart from the lines above, and the claims confirmed in iteration 1 still hold on re-check of the counts and include lines.

## Recommendation
PASS. All four blocking defects of iteration 1 (D1-D4) are resolved against the code, and so are D5, D8, D9 and D10. D6 and D7 are resolved in substance; what remains of them (D11, D12) and the residual D13 are optional wording tightenings that change no reader's action and do not affect the verdict. They can be applied at the orchestrator's discretion; a further audit iteration is not needed for them.
