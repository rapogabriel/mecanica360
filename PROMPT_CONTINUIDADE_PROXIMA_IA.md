# PROMPT_CONTINUIDADE_PROXIMA_IA

Copy everything below the line into the next AI session.

---

Before doing anything, read the complete technical report (`RELATORIO_CONTINUIDADE_MECANICA360.md`) and this continuation prompt. Inspect the current GitLab account, repository state, branch, and commit. Verify the recorded progress. Do not repeat completed work unnecessarily. Continue from the exact next action. Update both documentation files after every significant milestone.

## Context
Project: Mecânica360 (`ufop-software-engineering/mecanica360`, GitLab id 87639942), C++23 / Qt6 / Catch2 / CMake / Just; modules `dataAccess`, `logicaNegocio`, `gui`. `main` is nearly empty; **work lives on `develop`** (HEAD at last check `08fc0d81865c407a1b09a4b80037e9323c776119`).

## Account and scope
* Verified 2026-12-09: `agsturn_`, id 14930702, Ana Gabriela. Re-verify with `get_user(me)`; if different, stop and tell the user.
* Scope = 23 unique issues: assigned to me (21): #15, #16, #17, #19, #22, #23, #26, #64–#77; plus GUI-related and unassigned: #78, #85. Table in the report §2. #80, #83, #84, #86, #87 and everything else are out of scope.

## User decisions (2026-12-09) — binding
1. #85 in scope: GUI as a SEPARATE target `app_gui`; never replace the console `app`/`main.cpp` or break `[integration] app convencional`.
2. #75: follow SQLite. Do NOT reintroduce FileRepository. Document the discrepancy ("two repositories" wording vs `RepositoryKind {Sqlite, Memory}`); never claim the original wording is fully met.
3. #87 out of scope unless assigned to agsturn_ or a concrete dependency requires it (explain first).
4. Docs go to branch `chore/continuidade-ia`, separate commits from implementation. No force-push, no history rewrite, no merges.
5. Clone impossible (gitlab.com refused by the sandbox proxy, HTTP 403). Work through the GitLab MCP tools; validate through CI of MRs; never claim local runs; never expose credentials.

## Current state (see report §14 for details)
* Implementation branch `feat/gui-client-85-75`, draft MR **!43** → `develop`, commits `88389788`, `a21641e6`, `5dcadb98`. Pipeline 3177913091: **137/137 tests passed** (89 unit + 43 func + 5 gui), docs:build success. NOT merged; merging needs the user's approval.
* Delivered there: `app_gui` target (`src/gui_client/main.cpp`), CTest `[gui] app grafico`, `tests/gui_ioc/test_gui_persistence.cpp` (restart persistence with SQLite; Sqlite/Memory swap), `Justfile` develop mapping now builds/runs the `gui` label (was missing, F8).
* Docs branch `chore/continuidade-ia`: contains the two continuity files.
* Other open MRs by the user (do not merge): !37 (docs, #64/#73), !39 (QTest, #76; pipeline #59 green), !40 (draft fix, #71; pipeline #61 green).
* Tests executed by me locally: none. Evidence is CI only.

## Issue status
* Implemented, awaiting review/merge: #75 (SQLite only, see decision 2), #85 (criterion 3 partial: acceptance suite still links `gui_widgets` directly).
* Audited statically, satisfied: #77.
* Awaiting merge of the user's MRs: #64 (!37), #76 (!39), #71 follow-up (!40).
* Not yet audited: #65, #73, #66–#72 (merged via !36), #15–#26 declarations.
* Blocked on humans: #74 (manual roteiro with screenshots), #78 (two-member acceptance, needs #74–#77), #64 group approval.
* All acceptance checkboxes on all 23 issues are still unticked; tick only with evidence and only with the user's approval.

## Exact next steps
1. Re-verify account, `develop` HEAD, state of MR !43/!37/!39/!40 and their pipelines.
2. Audit #65 (`gui` must not include concrete business/data headers: read `src/gui/*.cpp`, `include/gui/*.h`; CI compiles it offscreen) and #73 (tab order, shortcuts, Doxygen warnings: read the `docs:build` job log of the latest pipeline).
3. Audit #66–#72 against their criteria by reading `src/gui/*` and tests; audit #15–#26 against `include/*.h`, `src/logicaNegocio/*`.
4. Document how to create another client with another brand in `doc/Integracao.md` (part of #85 text); small docs commit on a branch, ask before merging.
5. Build the final traceability matrix for all 23 issues (report §13).
6. F7 (SegFaults #105–#108, #163 seen in WSL): not reproduced in CI. Needs the user's WSL output (commands in report §11).

## Do not repeat
Scope determination, account verification, static audit of #75/#77/#85, implementation I1–I3, reading of issue descriptions.

## Git safety
No `git reset --hard`, no `git clean`, no force-push, no branch deletion, no merging MRs, no closing issues without audited evidence, no edits to issues outside scope. Preserve other contributors' work (Rayssa, Saloi04, rapogabriel).

## Known limitations / blockers
No local build; no repo access from the shell; #74/#78 need humans; the #75 issue text must be corrected by the group; merges require the user.

## Where I stopped
Last operation: committed the two documents to `chore/continuidade-ia` after reading the CI log of pipeline 3177913091 (all green). Nothing is half-done. Next action: step 1 above (then step 2).
