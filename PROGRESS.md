# Singularity — Team Progress

**Genesis 2.0 · Fintech Track · 4-week / 28-day plan**

> Organiser requirement: at every formal checkpoint, produce a **Progress PDF** showing what the team has done so far, who built each component, and who validated each component. No daily Progress PDF or separate daily progress report is required.

**Last updated:** 2026-12-19

## A. Project Overview

| Item | Detail |
|---|---|
| Project name | Singularity |
| Team members | Member 1 — Quant Research Engineer (Python); Member 2 — Trading Systems Engineer (C++); Member 3 — Quant Execution Engineer (Python + integration) |
| Project objective | Research/backtesting half (NSE data, strategy, backtester, statistics) and a separate exchange/execution half (limit order book, matching engine, market-making bot, simulated traders, repeatable sessions). The existing 28-day plan is preserved. |
| Current overall status | **Completed:** repository initialization (`610cc87`), C++ workspace scaffold (`b91f66c`), initial order lifecycle design documentation (`7e1e616`), and Week 1 Day 1 C++ foundation on `feature/trading-engine`: core `Side`, `OrderStatus` and `Order` types, initial `main.cpp`, CMake configuration (3.16 / C++17, `exchange` target, include directory), and `.gitignore` build-artifact exclusion. Local direct compile and CMake configure/build were reported successful (evidence in `VALIDATION.md`). PR #2 has been merged into `main` (user-confirmed). **In progress:** build verification recorded; independent review pending. **Pending:** limit order book, matching, cancellation, execution reports, C++ tests, independent validation, Python research/backtesting pipeline, and simulation/integration. Member 1 and Member 3 progress is `Not reported`. No formal checkpoint date is confirmed. |

## B. Team Progress

| Member | Assigned Component | Work Completed | Current Status | Next Task |
|---|---|---|---|---|
| Member 1 | NSE data pipeline, cleaning, corporate actions, backtester, strategy research, analytics | `Not reported` | `Not reported` | Report actual status, data source and universe |
| Member 2 | Order model, limit order book, matching engine, order lifecycle, execution reports, C++ tests | C++ workspace scaffold committed (`b91f66c`, 2026-12-17): `cpp/CMakeLists.txt`, `cpp/include/exchange/`, `cpp/src/`, `cpp/tests/`, `docs/trading_engine/`. Initial order lifecycle design documentation committed (`7e1e616`, 2026-12-17): order fields (`order_id`, `side`, `price`, `original_quantity`, `remaining_quantity`, `sequence_number`, `status`), lifecycle states (`NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`), transitions, quantity invariant, and terminal states. Project docs (`README.md`, `PROGRESS.md`, `VALIDATION.md`, `.gitignore`) also included in `7e1e616`. Week 1 Day 1 work (2026-12-19, uncommitted on `feature/trading-engine`): `cpp/include/exchange/types.hpp` adds `Side`, `OrderStatus` and `Order` (with `price_ticks`); `cpp/src/main.cpp` is the initial executable entry point; `cpp/CMakeLists.txt` configures CMake 3.16 / C++17, extensions off, `exchange` target and `include` directory; `.gitignore` excludes generated build artifacts. Direct compile and CMake configure/build were reported successful; see `VALIDATION.md`. | `In progress` on Week 1 Day 1 — core types and build target complete; no book, matching, cancellation, execution reports, tests or Python–C++ interface | Choose and wire a test framework; add insertion and best bid/ask with tests; then FIFO matching and cancellation; obtain Member 3 validation |
| Member 3 | Market-making bot, noise/informed traders, risk controls, session runner, Python–C++ integration | `Not reported` | `Not reported` | Report actual status and agree the exchange contract with Member 2 |

**Member 2 implementation status:** Core `Side`, `OrderStatus` and `Order` types and an initial `main.cpp` now exist; the CMake `exchange` target configures and builds locally. No limit order book, matching engine, cancellation, execution reports, order-ID lookup, functional engine test, or C++ unit-test suite exists. No test harness is implemented. No working Python–C++ exchange interface exists.

## C. Validation Record

Validation ring: Member 1 is validated by Member 2; Member 2 by Member 3; Member 3 by Member 1. `Not validated` means no independent review and no passing test result has been recorded.

| Component | Built By | Validated By | Validation Result | Evidence |
|---|---|---|---|---|
| C++ exchange engine | Member 2 — scaffold, design docs and Week 1 Day 1 core types / CMake build target; no book or matching implementation | Member 3 — review not performed | `Not validated` — local build verification recorded, but no functional tests written or executed | Commits `b91f66c`, `7e1e616`; uncommitted 2026-12-19 work on `feature/trading-engine`: `cpp/include/exchange/types.hpp`, `cpp/src/main.cpp`, `cpp/CMakeLists.txt`, `.gitignore`; reported compile/CMake output in `VALIDATION.md` |
| NSE data pipeline / backtester | `Not reported` | Member 2 — review not performed | `Not validated` | `Not reported` |
| Bot / simulation / Python–C++ integration | `Not reported` | Member 1 — review not performed | `Not validated` | `Not reported` |

## D. Checkpoint History

Only meaningful milestones are recorded below, with dates/refs verified from Git where available. No formal organiser checkpoint date is confirmed in the repository; do not invent dates. Historical entries are retained even after current status changes.

| Checkpoint | Date | Completed Work | Pending Work | Progress PDF |
|---|---|---|---|---|
| Initial repository setup (commit `610cc87`) | 2026-12-14 | Added `LICENSE` and the first `README.md` | C++ engine, research pipeline, simulation and validation | Not produced — not a formal checkpoint |
| C++ workspace scaffold (commit `b91f66c`) | 2026-12-17 | Added empty `cpp/CMakeLists.txt`, `cpp/include/exchange/.gitkeep`, `cpp/src/.gitkeep`, `cpp/tests/.gitkeep` and initial empty `docs/trading_engine/order_book_design.md` | Working C++ code, build target, tests and validation | Not produced — not a formal checkpoint |
| Design/docs committed on `feature/trading-engine` (commit `7e1e616`, PR #2) | 2026-12-17 | Committed scaffold/design docs and project docs (`README.md`, `PROGRESS.md`, `VALIDATION.md`, `.gitignore`, updated design note). PR #2 merged into `main` (user-confirmed; merge date not verified in local Git) | C++ implementation, tests, validation, data pipeline, simulation/integration | Not produced — not a formal checkpoint |
| Week 1 Day 1 C++ foundation (uncommitted on `feature/trading-engine`) | 2026-12-19 | Added core `Side`, `OrderStatus` and `Order` types, initial `main.cpp`, CMake 3.16 / C++17 `exchange` target with include directory, and `.gitignore` build-artifact exclusion. Direct compile and CMake configure/build reported successful; build evidence recorded in `VALIDATION.md` | Limit order book, matching, cancellation, execution reports, test framework/unit tests, independent validation, Python pipeline and simulation/integration | Not produced — not a formal checkpoint |
| No formal checkpoint recorded | `Not reported` | — | Organiser checkpoint date and Progress PDF remain unconfirmed | Not produced |

## E. Current Blockers and Next Actions

| Blocker | Owner | Next Action |
|---|---|---|
| Execution-price, time-in-force/remainder and self-trade policies unresolved | Team | Record agreed decisions before implementing crossing logic |
| C++ test framework not chosen (GoogleTest or Catch2) | Member 2 | Choose one and wire it into CMake |
| Tick conversion and price/quantity units not agreed | Member 1 with Member 2 | Agree and document the convention |
| Python–C++ request/response contract not frozen | Member 3 with Member 2 | Document fields, errors, sequence ownership and protocol version |
| Member 1 and Member 3 progress is `Not reported` | Member 1, Member 3 | Report status at the next team review |
| Formal checkpoint dates are `Not reported` | Team | Obtain them from the organiser or the 28-day plan before the next Progress PDF |

Next few actions: choose and wire a test framework into CMake; add a first book slice (insert + best bid/ask) with tests; resolve the documented policy decisions before crossing logic; implement FIFO matching and cancellation; collect Member 1 and Member 3 status reports; freeze the exchange contract and obtain Member 3 validation.

## Maintenance

- Update the relevant row when meaningful work is completed.
- Record who built and who independently validated each component.
- Add a checkpoint entry at every formal checkpoint.
- Export the updated document as a PDF at each checkpoint.
- Preserve previous checkpoint records.
