# Interview: SPEC-WORK-001 — Workspaces

## Interview Round 1: Scope

Question: What should a saved workspace contain?
Answer: Not answered by the owner. Taken as the recommended option, to be
confirmed at the plan review: for each pane, the list of tabs as folder
path and tab name. Nothing else. The active tab, the active pane, the
divider position and the filter text keep their current behaviour.

Question: Where does the user save, open and remove workspaces?
Answer: Not answered. Taken as recommended: inline in the Go menu, filled
like Favorites. One item to save the current tabs, one item per saved
workspace, and a Remove submenu. No dialog beyond the one that asks for
the name. No rename.

## Interview Round 2: Applying and shortcuts

Question: What happens to the tabs that are open when a workspace is
opened?
Answer: Not answered. Taken as recommended: the tabs of both panes are
replaced in one step, without a question, as the hotlist does today.

Question: Should workspaces have keyboard shortcuts?
Answer: Not answered. Taken as recommended: none. The app has no shortcut
conflict check, Ctrl+1 is claimed by the plan of SPEC-THUMB-001, and
SETTINGS-001 will add a shortcut editor.

## Defaults chosen by the orchestrator

- Saving under a name that exists asks whether to overwrite it.
- Opening a workspace leaves the filter text of each pane as it is.
- The session restore at restart keeps storing folder paths only, so a
  tab name still does not survive a restart. That is the state before
  this SPEC and is left out of it; see `plan.md` §A.

## Clarity Score

Initial: 7/10 (the roadmap brief names the files, the scope and what it
closes).
Final: 8/10 (research closed the code questions; the six decisions above
are recommendations the owner has not confirmed).
Rounds completed: 2 (both rounds were put to the owner; neither was
answered, so every answer above is an assumption, not a choice).
