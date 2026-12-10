# RELATORIO_CONTINUIDADE_MECANICA360

> Source of truth for continuity. Update after every milestone. Last update: 2026-12-09, after the first green CI of MR !43 (session 2, Claude Sonnet 5.5).

## 1. Identification

| Item | Value |
|---|---|
| Project | Mecânica360 — `ufop-software-engineering/mecanica360` (project id 87639942, public) |
| URL | https://gitlab.com/ufop-software-engineering/mecanica360 |
| Default branch | `main` (only 4 files: .gitignore, Doxyfile, Justfile, README). **All real work is on `develop`.** |
| `develop` HEAD (verified via API 2026-12-09) | `08fc0d81865c407a1b09a4b80037e9323c776119` — merge of !38 (Rayssa, SQLite + IoC) |
| Authenticated GitLab account | **`agsturn_`, id 14930702, "Ana Gabriela"** (verified with `get_user(me)`; same as previous session, now confirmed, not assumed) |
| Local clone | **NONE.** The workspace shell cannot reach gitlab.com (proxy returned HTTP 403, host not allowlisted). No Qt/CMake build against the repo was possible. g++, cmake and docker binaries exist in the sandbox, but there are no sources. |
| Access method used | GitLab MCP tools. Reads: issues, MRs, files, pipelines. Writes authorised by the user on 2026-12-09: commits to branch `chore/continuidade-ia` (docs only) and to a feature branch for implementation, plus a DRAFT MR into `develop` to get CI evidence. No merges, no issue edits/closing without audited evidence. |

## 2. Scope definition (verified 2026-12-09)

* Total project issues: **70** (iids 15–27, 29–38, 40, 41, 43–87; iid 28, 39, 42 are not issues).
* Assigned to `agsturn_` (Group A): **21** (iids 15, 16, 17, 19, 22, 23, 26, 64–77).
* GUI-related (Group B): **16** (iids 64–78, 85).
* Both groups: **14** (iids 64–77).
* **Unique in scope: 23** = 21 (A) + #78 + #85 (GUI, unassigned).
* Labels were used only as evidence; each GUI issue's description/acceptance criteria was read.

### 2.1 Scope table

| Issue | Title | Assignee | Assigned to me? | GUI-related? | Reason |
|---|---|---|---|---|---|
| #15 (T#1) | Declarar OrderStatus, OrderError, Role | agsturn_ | Yes | No | Group A (assigned) |
| #16 (T#2) | Declarar classes de valor e User | agsturn_ | Yes | No | Group A |
| #17 (T#3) | Declarar struct OpeningData | agsturn_ | Yes | No | Group A |
| #19 (T#5) | Declarar ServiceOrder e atribuição de ID | agsturn_ | Yes | No | Group A |
| #22 (T#8) | Declarar interface ServiceOrderRepository | agsturn_ | Yes | No | Group A |
| #23 (T#9) | Declarar FakeRepository | agsturn_ | Yes | No | Group A |
| #26 (T#12) | Declarar ServiceOrderService com as 7 operações | agsturn_ | Yes | No | Group A |
| #64 | [S10-E1-03] Contrato da GUI: mapa de telas | agsturn_ | Yes | Yes | Both |
| #65 | [S10-E3-04] Estrutura da app gráfica e navegação | agsturn_ | Yes | Yes | Both |
| #66 | [S10-E3-09] Tela de identificação/perfil | agsturn_ | Yes | Yes | Both |
| #67 | [S10-E3-15] Tratamento/apresentação de erros | agsturn_ | Yes | Yes | Both |
| #68 | [S10-E3-10] Mecânico: openSO | agsturn_ | Yes | Yes | Both |
| #69 | [S10-E3-11] Almoxarife: searchNewSO/sendBudget | agsturn_ | Yes | Yes | Both |
| #70 | [S10-E3-12] Almoxarife: rejectDueLackOfStock | agsturn_ | Yes | Yes | Both |
| #71 | [S10-E3-13] Consulta de OS por perfil | agsturn_ | Yes | Yes | Both |
| #72 | [S10-E3-14] Gerente: listRejectedDueLackOfStock | agsturn_ | Yes | Yes | Both |
| #73 | [S10-E4-02] Revisão visual/usabilidade/doc GUI | agsturn_ | Yes | Yes | Both |
| #74 | [S10-CP4] Checkpoint 4 – GUI concluída | agsturn_ | Yes | Yes | Both |
| #75 | [S10-E3-16] Integração GUI com negócio e persistência | agsturn_ | Yes | Yes | Both |
| #76 | [S10-E2-01] Aceitação GUI (Catch2+QTest): Mecânico/Almoxarife | agsturn_ | Yes | Yes | Both |
| #77 | [S10-E2-02] Aceitação GUI: consulta, Gerente, erros | agsturn_ | Yes | Yes | Both |
| #78 | [S10-CP5] Checkpoint 5 – Integração GUI/negócio/persistência | none | No | Yes | Acceptance criteria: GUI data persists after restart; acceptance suites pass |
| #85 | [S10-E3-08] main.cpp como cliente do framework | none | No | Yes | Criteria: "operations work through the GUI, with persistence", acceptance tests pass with the client |

### 2.2 Excluded issues (not assigned to me, not GUI per their actual requirements)

* #80, #83, #84 (closed, assignee RayssaER): public API/factories, three DLLs, IoC. `gui.dll` is mentioned in #83, but the requirement is packaging, not GUI behaviour. **Excluded**; they are dependencies of #85.
* #86 (CP8, unassigned): DLLs/API/IoC/client checkpoint. Not GUI-specific. **Excluded**; its criteria overlap #85 (dependency).
* #87 (Doxygen final/README/evidence, unassigned): partly mentions GUI execution evidence, but it is documentation of the whole project. **Excluded** by user decision (2026-12-09) unless assigned to agsturn_ or a concrete dependency requires it.
* #43–#63, #79, #81, #82 and all of the old numbering #18, #20, #21, #24–#27 etc.: backend, infra, tests, patterns, checkpoints. Not assigned to me and not GUI.
* #62 / MR !41/!42 (Saloi04, compile-time customization): out of scope.

### 2.3 Clarifications (resolved by the user on 2026-12-09)

1. #85 stays in scope.
2. #87 stays out of scope.
3. #75 says persistence "with the two repositories" (file or SQLite), but commit `1bc7e891` (Rayssa) *retired the binary FileRepository in favour of SQLite*. User decision: follow SQLite; document the discrepancy. See §7.1 and §14.

## 3. Findings per issue (read-only investigation; evidence = GitLab API 2026-12-09)

Important: **every acceptance-criteria checkbox in all 23 in-scope issues is unchecked**, including the closed ones (#66–#72). Closure is not backed by ticked criteria.

| Issue | State | Key evidence |
|---|---|---|
| #15,16,17,19,22,23,26 | Closed (Nov) | Early declarations; MRs !14–!20 merged. Not yet audited against code (need file read). |
| #64 | Open | Map in `include/gui/MapaDeTelas.md`, MR !37 (open, MERGEABLE, no reviewer). Pipelines #51/#55/#56 SUCCESS. Criteria all pending; "group approved the map" needs the group. `IServiceOrderView` documented as composition boundary (`run`), not per-screen view. |
| #65 | Open | GUI module exists in `src/gui`, `include/gui`, merged via !36. Criteria not ticked. Needs audit: CI offscreen compile, "no concrete includes in gui". |
| #66 | Closed 12-06 | `IdentificationScreen`, `NavigationMap` (`menuFor`/`isAllowed`); tests `test_gui_navigation_map`, `test_gui_user_switch`. |
| #67 | Closed 12-06 | `ErrorMessages`, `ErrorPresenter`; `test_gui_error_messages.cpp`. |
| #68 | Closed 12-06 | `OpenOrderScreen`; `test_gui_open_order_screen.cpp`. |
| #69 | Closed 12-06 | `PendingOrdersScreen`, `SendBudgetScreen`. |
| #70 | Closed 12-06 | Reject flow in pending screen; `test_gui_stockroom_flow.cpp`. |
| #71 | Closed 12-06 | Description documents a divergence: closed without search-by-id; delivered later (P2-B, no group approval). CI: #50 FAILED (113/117), #53 SUCCESS 117/117, #54 SUCCESS 132/132. Draft MR !40 (fix: clear search field on user switch), pipeline #61 SUCCESS (commit 7b7c57e7), earlier #60 FAILED. Root cause of #50 failure is a hypothesis only. |
| #72 | Closed 12-06 | `RejectedOrdersScreen`; `test_gui_rejected_orders.cpp`. |
| #73 | Open | Depends on MR !37 (Doxygen). Criteria "keyboard navigation" and "0 Doxygen warnings" NOT verified (previous note admits the job log was not read). |
| #74 | Open | Manual roteiro by profile with screenshots required. **Not done** (needs a human running the GUI). |
| #75 | Open | See §13 and §14. `OrderGatewayAdapter` (`src/presentation/QtViewFactory.cpp`) is the production adapter. Only `Sqlite` and `Memory` repositories exist. |
| #76 | Open | Only `test_acceptance_search_by_id.cpp` used QTest on develop. MR !39 converts mechanic/stockroom flows to QTest; pipeline #59 SUCCESS (commit 6436b1d4), not merged. |
| #77 | Open | Audited, all criteria satisfied statically (§13). |
| #78 | Open | Depends on #74–#77. Needs two-member acceptance: human action. |
| #85 | Open | Audited (§13): no built GUI client target before MR !43. Implementation in §14. |

## 4. Issue tracking table

| Issue | Implementation | Tests | Audit | Corrections | Status |
|---|---|---|---|---|---|
| #15,#16,#17,#19,#22,#23,#26 | Merged (Nov) | Not reviewed | Not started | None | Investigating |
| #64 | Doc done in !37 (unmerged) | CI docs:build green | Pending | None | Awaiting validation |
| #65 | Merged in !36 | CI green | Not started | None | Investigating |
| #66–#72 | Merged in !36 | CI green (132/132 on !38) | Not started | #71: !40 draft | Investigating |
| #73 | Partial (!37) | Not verified | Not started | None | In progress (by others/earlier session) |
| #74 | Not done | n/a | n/a | None | Not started (needs human) |
| #75 | SQLite restart persistence + Sqlite/Memory swap proven by `tests_gui_persistence`; the console `main.cpp` intentionally still has no GUI (user decision: GUI lives in `app_gui`) | CI green (!43, 137/137) | Criterion 1: satisfied for SQLite only; the "file repository" wording is obsolete (retired in !38), NOT claimed as satisfied. Criterion 2: satisfied (swap test) | None | Implemented, awaiting MR review (wording must be fixed by the group) |
| #76 | !39 open | CI green (#59) | Not started | None | Awaiting validation |
| #77 | Done (query/manager + search_by_id suites) | CI green on develop (pipelines #53/#54) | Audited statically: all criteria satisfied (§13); evidence is CI for the pre-!39/!40 code | None | Audited (needs human closure check) |
| #78 | n/a (checkpoint) | n/a | n/a | None | Blocked (deps) |
| #85 | `app_gui` client target (MR !43) | `[gui] app grafico`, `tests_gui_persistence`, `tests_gui_ioc` CI green | Criteria 1 and 2: satisfied by `app_gui` (public headers + DLLs; GUI with persistence); 3 "acceptance tests pass with the client": partial (acceptance suite `tests_func` still links `gui_widgets` directly; the client path is covered by the IoC tests); 4 brand/company without recompiling: satisfied via `--company/--brand` (verified: title contains them in `tests_gui_persistence`) | None | Implemented, awaiting MR review; criterion 3 partial; #85 text says "transform main.cpp", the user chose a separate target |

## 5. Related MRs (all verified via API)

| MR | Branch → target | Author | State | Notes |
|---|---|---|---|---|
| !36 | feat/gui → develop | agsturn_ | merged 12-08 | Whole GUI + acceptance tests |
| !37 | docs/73-doxygen-mapa-telas → develop | agsturn_ | open, mergeable, no reviewer | Map of screens + Doxygen (#64,#73); pipeline #56 SUCCESS |
| !38 | revisao/rayssa-integracao → develop | RayssaER | merged 12-08 | SQLite, IoC, DLLs |
| !39 | test/76-qtest-acceptance → develop | agsturn_ | open | QTest in mechanic/stockroom flows (#76); pipeline #59 SUCCESS |
| !40 | fix/gui-limpar-busca-ao-trocar-usuario → develop | agsturn_ | open DRAFT | #71 fix; pipeline #61 SUCCESS |
| !41/!42 | feat/aplication_Rules_customization → main/develop | Saloi04 | open | #62, out of scope |
| !43 | feat/gui-client-85-75 → develop | agsturn_ (this work) | open DRAFT | `app_gui`, persistence tests, CI mapping; pipeline 3177913091 SUCCESS 137/137 |

## 6. Tests

* **Executed locally by me: NONE.** No clone, no Qt toolchain against the project.
* **CI evidence for MR !43 (pipeline 3177913091, head `5dcadb98`): 137/137 passed = 89 unit + 43 func + 5 gui, including the new `tests_gui_persistence` (2 tests) and `[gui] app grafico`.** Before that change, CI never ran `gui`-labelled tests on develop MRs (F8).
* **Older CI evidence (GitLab pipelines):** #53: 117/117 (74 unit + 43 func); #54 (develop merge base): 132/132 (89 unit + 43 func); #59 (!39) SUCCESS; #61 (!40) SUCCESS; #62/#63/#64 (!41/!42) SUCCESS. Test counts for #59/#61 not read.
* **Historical WSL result (previous session, user-reported):** 161 passed, 5 SegFaults (#105–#108, #163), GDB for #105 pointed at Qt input-device destruction on shutdown. Hypothesis only. Cannot be reproduced from here. CI numbers (132) differ from the WSL run (166), so CI may not run the same set of tests: investigate the difference.

## 7. Decisions on record (not invented here)

* P1-C: acceptance tests hybrid Catch2 + QTest (by GUI owner, group review pending).
* P2-B: direct search by OS number in T4 using `checkSOById` (no group approval).
* `IServiceOrderView` = composition boundary (`run`), not a per-screen interface.
* SQLite replaced the binary FileRepository (Rayssa, !38). See 7.1 for the #75 consequence.

## 7.1 Decisions from the user (2026-12-09, after the first audit)

1. **#85 stays in scope.** Implement the GUI as a **separate application target** (`app_gui`); keep the console `app` target, its entry point and the test `[integration] app convencional` untouched.
2. **#75 follows the SQLite architecture.** The binary FileRepository is NOT reintroduced. The discrepancy (issue text: "with the two repositories" vs. repositories that exist today: `Sqlite` and `Memory`, see `RepositoryKind` in `include/AppConfig.h`) must be documented, and the original wording must not be claimed as fully satisfied. Evidence: commit `1bc7e891` (S10-E3-01, Rayssa, "aposenta persistência binária e adota SQLite"), MR !38, `include/AppConfig.h` comment "O valor 0 pertencia ao backend binário aposentado".
3. **#85 in scope, #87 out of scope** unless it is assigned to `agsturn_` or a concrete dependency requires it (currently: unassigned, no dependency of an in-scope issue points at it; it depends on #86). Any scope change must be explained before implementation.
4. Authorised: commit the two continuity files to branch `chore/continuidade-ia`, separately from implementation commits. No force-push, no history rewrite, no merges.
5. Network: clone still impossible (gitlab.com refused by the sandbox proxy, re-tested 2026-12-09). Work goes through the GitLab API; implementation is validated only through CI pipelines of a draft MR. Never claim local execution.

## 8. Blockers

1. No repository access in the shell (gitlab.com not allowlisted). Need either the host allowed on claude.ai Settings > Capabilities, or the user running the commands in §11 locally.
2. Merges, issue edits and issue closing remain forbidden without explicit approval and audited evidence.
3. Group/human items: #64 map approval; #74 / #78 need human manual validation (screenshots) and two-member acceptance; the #75 wording ("two repositories") needs the group to edit the issue text.

## 9. Next actions (ordered)

1. Audit #65 (`gui` includes no concrete business/data headers; CI offscreen) and #73 (tab order, shortcuts, Doxygen warnings) by reading `src/gui/*`, `include/gui/*` and the `docs:build` log.
2. Audit #66–#72 and the 7 early declaration issues (#15–#26) against `include/*.h`, `src/logicaNegocio/*`, `src/gui/*`.
3. Document how to create another client with another brand (`doc/Integracao.md`), part of the #85 text.
4. Review MRs !37, !39, !40 (do not merge); report their status.
5. Investigate the SegFault hypothesis (F7) once tests can run.
6. Final traceability matrix for all 23 issues.

## 11. Commands for the user to run locally (WSL / Docker), results go back into this report

```bash
git fetch --all && git status && git log --oneline -5 develop
git checkout develop && git pull
# build + full suite (project uses Just; see Justfile and docker/CMakeLists.txt)
just --list
just teste            # per issue #76 text: runs the Catch2 suites; CI sets QT_QPA_PLATFORM=offscreen
QT_QPA_PLATFORM=offscreen ctest --output-on-failure   # inside the build dir
# SegFault investigation (tests #105-#108, #163):
QT_QPA_PLATFORM=offscreen ctest -R <name> --output-on-failure
gdb -batch -ex run -ex bt --args <test-binary> "<test name>"
```
Record the actual output in §6 before claiming anything passed.

## 12. Approvals still needed from the user

* Merging any MR (!37, !39, !40, !43).
* Posting comments, ticking criteria or closing issues.
* Allowing gitlab.com in the sandbox (optional; would enable a local build).
* Human tasks: #74 manual roteiro with screenshots; #78 two-member acceptance; #64 group approval of the map; editing the #75 text.

## 13. Audit findings (static, from files at `develop` 08fc0d81; nothing executed locally)

### 13.1 Traceability matrix (audited issues only)

> This matrix records the state of `develop` BEFORE MR !43. For #75/#85 the post-implementation results are in §4 and §14.

| Issue | Acceptance criterion | Implementation | Evidence | Audit result |
|---|---|---|---|---|
| #85 | `.exe` compiles using only public headers and the DLLs | `doc/exemplos/cliente_qt.cpp` does (`GuiViewFactory.h` + `ServiceOrderApi.h`, `runApplication(qtViewFactory(), settings)`), but it is an example; `docker/CMakeLists.txt` has no target for it | `docker/CMakeLists.txt` read in full: only `app` (= `src/main.cpp` + `Console.cpp`, console) | **Not satisfied** (no built Qt client target) |
| #85 | Operations work through the GUI, with persistence | `src/main.cpp` is a console client using `defaultRepositoryFactory()`/`defaultServiceFactory()`/`runConsole`; it never starts the GUI and does not use `runApplication` | `src/main.cpp` (40 lines) read | **Not satisfied** for the shipped `app`. `tests/gui_ioc/test_gui_ioc.cpp` proves GUI→`runApplication`→SQLite for one flow (open OS) |
| #85 | Acceptance tests pass with the client | Acceptance suite (`tests_func`) links `gui_widgets` directly, not the client/DLLs | `docker/CMakeLists.txt` | **Not satisfied** |
| #85 | Changing company name/brand changes the GUI without recompiling DLLs | `ApplicationSettings.companyName/brand` reach the window title (`test_gui_ioc` checks `title`) | `test_gui_ioc.cpp` | **Partially satisfied** (verified in a test, but needs two clients, see #86) |
| #75 | Data created by the GUI persists after restart, with both repositories | SQLite path covered by `test_gui_ioc` (order created via the form is read back through a fresh repository from the same `.db`). The binary `FileRepository` no longer exists (commit `1bc7e891`) | `test_gui_ioc.cpp`; `test_app.cmake` tests persistence of the **console** app only | **Partially satisfied**: SQLite only; "both repositories" is obsolete or needs a group decision; no real process restart |
| #75 | Swapping the repository changes neither GUI nor business | `runApplication` takes `IRepositoryFactory` | `include/Application.h` | **Satisfied by design, not verified by a test** that runs the GUI with both `Memory` and `Sqlite` |
| #75 | "Compose in main.cpp the repository, service and GUI" (text) | `main.cpp` composes repository+service only | `src/main.cpp` | **Not satisfied** (see #85) |
| #77 | One flow per consulting profile | Customer, Mechanic, Manager lists; detail; history; Manager rejected list; cycle between profiles | `test_acceptance_query_manager.cpp` (607 lines, fully read) | **Satisfied** (static reading; Stockroom has no access, covered as denial) |
| #77 | One flow per error type (`AcessDenied`, `InvalidData`, `InvalidTransition`) | `AcessDenied`: many scenarios; `ServiceOrderNotFound`: yes; `InvalidTransition`: two scenarios (reject after budget, budget after reject). `InvalidData`: not in this file, but in `test_acceptance_search_by_id.cpp` (read in full) | files read | **Satisfied** (static reading) |
| #77 | Suite runs in CI and is green | `tests_func` via `just teste` on MRs; pipelines #53/#54 SUCCESS | pipelines API | **Satisfied** for the version before !39/!40 |
| #76 | Interaction simulated with QTest | Only `search_by_id` on `develop`; !39 converts the rest (pipeline #59 SUCCESS) | #76 text; MR list | **Partially satisfied on develop**, pending merge of !39 |

### 13.2 Findings

| ID | Prio | Finding | Evidence | Root cause | Proposed correction | Status |
|---|---|---|---|---|---|---|
| F1 | P1 | The only user-facing executable (`app`) is the console client; the GUI is not launchable from the main build. #85 and the "main.cpp" part of #75 cannot be met | `src/main.cpp`, `docker/CMakeLists.txt` | Framework conversion done for the library side (!38) but no GUI executable; the existing integration test `[integration] app convencional` locks `app` to the console CLI | Decision taken by the user: new target `app_gui`; console `app` untouched | Implemented in !43 (draft) |
| F2 | P1 (RESOLVED, no defect) | #77: `InvalidData` is not in `test_acceptance_query_manager.cpp`, but IS covered in the same suite by `test_acceptance_search_by_id.cpp` (empty, blank, abc, -5, 0, 12x, 1.5, 99999999999 all assert the InvalidData message) | both files read | Flows were split across files | None | Closed: no defect |
| F3 | P2 | #75 criterion references two repositories; only SQLite (and Memory) exist | commit `1bc7e891`, `docker/CMakeLists.txt` | Scope changed by !38 | User decision: follow SQLite, do not reintroduce FileRepository. Document the discrepancy; GUI restart-persistence test for `Sqlite` and repository-swap test for `Memory`. The issue text itself can only be changed by the group | Implemented in !43; wording still to be fixed by the group |
| F4 | P2 | #66–#72 closed with every acceptance checkbox unticked | Issue descriptions | Process | After audit, tick criteria only with evidence and the user's approval | Open |
| F5 | P2 | `.gitlab-ci.yml` runs tests only on merge-request pipelines (`rules: merge_request_event`), none on push to `develop`/`main` | `.gitlab-ci.yml` | By design | None in scope (belongs to #51); noted for #78 "green pipeline" evidence | Informational |
| F6 | P2 | CI test count (132 at #54) differs from the WSL count (166 tests) | pipelines vs earlier session | Largely explained by F8 (gui-labelled tests did not run in develop CI); not fully verified | Compare `ctest -N` output in WSL | Open |
| F7 | P2 | Known SegFaults #105–#108, #163 (WSL) not reproduced in CI | Earlier session | Hypothesis: Qt object/QApplication destruction at exit. **Unconfirmed**. In CI (pipeline 3177913091) `test_gui_ioc` and `tests_gui_persistence` ran without crashing | Reproduce with commands in §11 | Open |
| F8 | P1 (FIXED in MR !43, pending merge) | `just teste develop` (used by CI for MRs targeting `develop`) built only `tests_unit tests_func` and ran only labels `unit|func`; `tests_gui_ioc` (label `gui`) and `[integration] app convencional` never ran on develop MRs. Pipeline #54 (132 = 89 unit + 43 func) confirms it | `Justfile`, pipelines | CI mapping per branch predates the GUI/IoC tests | Add the GUI test targets to the `develop` mapping | Done in `5dcadb98`; pipeline 3177913091: 137/137 |

## 14. Implementation log (update after every step)

Base: `develop` `08fc0d81865c407a1b09a4b80037e9323c776119`.

| Step | Branch | Content | Status | Evidence |
|---|---|---|---|---|
| D1 | `chore/continuidade-ia` | The two continuity documents (own commit; later updates use small `update` commits) | Committed | branch `chore/continuidade-ia` |
| I1 | `feat/gui-client-85-75` | `src/gui_client/main.cpp` (target `app_gui`: Qt client using only public headers `GuiViewFactory.h`, `ServiceOrderApi.h`; options `--sqlite PATH`, `--memory`, `--company`, `--brand`, `--smoke`, `--help`; exit 2 on invalid option); CMake target + CTest `[gui] app grafico` driven by `tests/integration/test_app_gui.cmake` | Implemented, CI green | pipeline 3177913091: Test #139 `[gui] app grafico` Passed |
| I2 | same | `tests/gui_ioc/test_gui_persistence.cpp` (new executable `tests_gui_persistence`, label `gui`): (a) mechanic creates an OS through the real GUI via `runApplication`, application ends, a second `runApplication` on the same SQLite file lets the Manager see that OS in `ordersTable`; (b) same GUI/company/brand with `RepositoryKind::Memory` and `Sqlite`; Memory leaves no database file | Implemented, CI green | pipeline 3177913091: #137 and #138 Passed |
| I3 | same | `Justfile`: `develop` mapping also builds `tests_gui_ioc tests_gui_persistence app_gui` and runs label `gui`; recipes `build-gui`, `run-gui` | Implemented, CI green | same pipeline: 137/137 = 89 unit + 43 func + 5 gui (before: 132 = 89 + 43) |

#75 wording vs reality: the issue asks for persistence "with the two repositories (file or SQLite)". Only `Sqlite` (persistent) and `Memory` (volatile) exist; the binary file repository was retired in !38 by group member RayssaER. The work proves persistence for SQLite and repository interchangeability (SQLite/Memory); it does **not** prove persistence for a file repository, because none exists. The #75 criterion 1 is therefore at best "Satisfied for SQLite; obsolete wording for the file repository", never "fully satisfied as written".

Commits on `feat/gui-client-85-75` (base `08fc0d81`):
* `88389788` feat(gui): app_gui + `tests/integration/test_app_gui.cmake` + CMake target and CTest (I1)
* `a21641e6` test(gui): `tests/gui_ioc/test_gui_persistence.cpp` + CMake target `tests_gui_persistence` (I2)
* `5dcadb98` ci: `Justfile` develop mapping + `build-gui`/`run-gui` recipes (I3)

Draft MR: **!43** (`feat/gui-client-85-75` → `develop`), https://gitlab.com/ufop-software-engineering/mecanica360/-/merge_requests/43 . NOT merged (merging needs the user's approval).

**CI evidence (real execution, not local):** pipeline 3177913091 (iid 65) on MR !43 head `5dcadb98`: `run-tests` SUCCESS, **137/137 passed** (89 unit, 43 func, 5 gui), `docs:build` SUCCESS. Log tail read: Test #135 and #136 (pre-existing `test_gui_ioc.cpp`) Passed, #137 and #138 (new persistence tests) Passed, #139 `[gui] app grafico` Passed. The pre-existing GUI IoC tests ran in CI for the first time on a develop-targeted MR and did not crash.

Not verified: tests have not been run in the user's WSL; the WSL SegFaults (F7) are unexplained and not reproduced in CI by these tests.

## 10. Update history

* 2026-12-09 (implementation): branch `feat/gui-client-85-75`, draft MR !43, pipeline 3177913091 green (137/137). Docs committed to `chore/continuidade-ia`. §14.
* 2026-12-09 (decisions): user decisions recorded (§7.1). F2 closed, F8 added. Implementation plan in §14.
* 2026-12-09 (later): static audit of #75, #77, #85 (read `src/main.cpp`, `Application.h`, `GuiViewFactory.h`, `docker/CMakeLists.txt`, `.gitlab-ci.yml`, `test_gui_ioc.cpp`, `test_acceptance_query_manager.cpp`, `test_app.cmake`, `cliente_qt.cpp`). Findings F1–F8 in §13.
* 2026-12-09 21:50–: Session 2. Account verified; 70 issues listed; scope fixed at 23; PRs/pipelines/tree read; this report and the continuation prompt created.
