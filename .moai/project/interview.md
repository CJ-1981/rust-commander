# Project Interview

## Stage A Round 1: Ownership, Purpose, and Goal
Question: Round 1 — Ownership, purpose and goal: who maintains this project and what is the primary goal going forward?
Answer: Active product being developed further — the codebase is actively developed and the documentation should reflect its current trajectory and roadmap.
Domain: desktop-file-manager (auto-populated from codebase analysis)
Goal: Actively develop the C++20 / Qt 6 dual-pane file manager, with documentation reflecting its current trajectory and roadmap.

## Stage A Round 2: Constraints and Non-Goals
Question: Round 2 — Constraints and non-goals: what is known to constrain the project, or what does it intentionally not do?
Answer: No known critical constraints — document the codebase as-is without constraint annotations.
Constraints: none known

## Stage A Round 3: Scope, Boundaries, and Documentation Priority
Question: Round 3 — Which aspect must the documentation capture most accurately?
Answer: Architecture and module boundaries.
Question: Round 3 — What is explicitly IN scope and what is explicitly OUT of scope for this project?
Answer: C++/Qt app only.
Scope: In scope — src/, tests/, the CMake build and the Qt 6.5+ dependency. Out of scope — the Rust/egui version and Linux support.
Documentation priority: Architecture and module boundaries (additional context for Phase 3).

## Stage B Round 4: Verification, Surfaces, and Sharing
Verification: RC_TEST_TRASH=1 ctest --test-dir build --output-on-failure --timeout 120
UI surface: has-ui
External systems: GitHub Releases API (api.github.com/repos/CJ-1981/rust-commander/releases) — used by the self-updater and upgrade scripts; no databases, settings persist via QSettings
Team sharing: solo
