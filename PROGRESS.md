# Singularity — Team Progress

**Genesis 2.0 · Fintech Track · 4-week / 28-day plan**

> Organiser requirement: at every formal checkpoint, produce a **Progress PDF** showing what the team has done so far, who built each component, and who validated each component. No daily Progress PDF or separate daily progress report is required.

**Last updated:** 2026-12-17

## A. Project Overview

| Item | Detail |
|---|---|
| Project name | Singularity |
| Team members | Member 1 — Quant Research Engineer (Python); Member 2 — Trading Systems Engineer (C++); Member 3 — Quant Execution Engineer (Python + integration) |
| Project objective | Research/backtesting half (NSE data, strategy, backtester, statistics) and a separate exchange/execution half (limit order book, matching engine, market-making bot, simulated traders, repeatable sessions). The existing 28-day plan is preserved. |
| Current overall status | **Completed:** repository initialization (`610cc87`, `b91f66c`) and `feature/trading-engine` workspace scaffold. **In progress:** Member 2's order model/lifecycle design note (uncommitted). **Pending:** all working C++ implementation, tests, validation, data pipeline and simulation/integration; Member 1 and Member 3 progress is `Not reported`. [VALIDATION.md](VALIDATION.md) is empty and untracked; no formal checkpoint dates are confirmed. |

## B. Team Progress

| Member | Assigned Component | Work Completed | Current Status | Next Task |
|---|---|---|---|---|
| Member 1 | NSE data pipeline, cleaning, corporate actions, backtester, strategy research, analytics | `Not reported` | `Not reported` | Report actual status, data source and universe |
| Member 2 | Order model, limit order book, matching engine, order lifecycle, execution reports, C++ tests | Repository initialized (`610cc87`); local `feature/trading-engine` scaffold commit `b91f66c` added an empty `cpp/CMakeLists.txt`, three `.gitkeep` placeholders and an empty design note. The uncommitted design note now documents 7 order fields, 4 lifecycle states, transitions, the quantity invariant and terminal states. `README.md` is tracked/modified; `REFERENCE.md`, `VALIDATION.md` (empty) and `PROGRESS.md` are untracked. Conceptual study is user-reported learning, not code. | `In progress` — scaffold and design documentation only; no working C++ code, tests or Python–C++ interface | Finish design note; configure CMake and tests; implement `Order`/`Side`/`OrderStatus`; add insertion and best bid/ask with tests; then FIFO matching and cancellation |
| Member 3 | Market-making bot, noise/informed traders, risk controls, session runner, Python–C++ integration | `Not reported` | `Not reported` | Report actual status and agree the exchange contract with Member 2 |

**Member 2 implementation status:** No working C++ order model, limit order book, matching engine, cancellation or order-ID lookup exists. No C++ test suite has been created or executed; CMake build configuration and test harness are not implemented. No working Python–C++ exchange interface exists. None of the conceptual study listed above counts as implemented functionality.

## C. Validation Record

Validation ring: Member 1 is validated by Member 2; Member 2 by Member 3; Member 3 by Member 1. `Not validated` means no independent review and no passing test result has been recorded.

| Component | Built By | Validated By | Validation Result | Evidence |
|---|---|---|---|---|
| C++ exchange engine | Member 2 — scaffold and design note only, no working implementation | Member 3 — review not performed | `Not validated` — no tests written or executed | Commit `b91f66c` (empty scaffold); design note modified but uncommitted; `cpp/CMakeLists.txt` is empty; `cpp/tests/` contains only `.gitkeep` |
| NSE data pipeline / backtester | `Not reported` | Member 2 — review not performed | `Not validated` | `Not reported` |
| Bot / simulation / Python–C++ integration | `Not reported` | Member 1 — review not performed | `Not validated` | `Not reported` |

## D. Checkpoint History

Only genuine committed milestones are recorded below, with dates verified from Git. No formal organiser checkpoint has been announced or recorded in the repository; do not invent checkpoint dates. Historical entries are retained even after the current status changes.

| Checkpoint | Date | Completed Work | Pending Work | Progress PDF |
|---|---|---|---|---|
| Initial repository setup (commit `610cc87`) | 2026-12-14 | Added `LICENSE` and the first `README.md` | C++ engine, research pipeline, simulation and validation | Not produced — not a formal checkpoint |
| C++ workspace scaffold (commit `b91f66c`) | 2026-12-17 | Added empty `cpp/CMakeLists.txt`, `cpp/include/exchange/.gitkeep`, `cpp/src/.gitkeep`, `cpp/tests/.gitkeep` and an empty `docs/trading_engine/order_book_design.md` | Working C++ code, build target, tests and validation | Not produced — not a formal checkpoint |
| No formal checkpoint recorded | `Not reported` | — | Organiser checkpoint date and Progress PDF remain unconfirmed | Not produced |

## E. Current Blockers and Next Actions

| Blocker | Owner | Next Action |
|---|---|---|
| Execution-price, time-in-force/remainder and self-trade policies unresolved | Team | Record the agreed decisions before implementing crossing logic |
| C++ test framework not chosen (GoogleTest or Catch2) | Member 2 | Choose one and wire it into CMake |
| Tick conversion and price/quantity units not agreed | Member 1 with Member 2 | Agree and document the convention |
| Python–C++ request/response contract not frozen | Member 3 with Member 2 | Document fields, errors, sequence ownership and protocol version |
| Member 1 and Member 3 progress is `Not reported` | Member 1, Member 3 | Report status at the next team review |
| Formal checkpoint dates are `Not reported` | Team | Obtain them from the organiser or the 28-day plan before the next Progress PDF |

Next few actions: finish the design note and CMake/test setup; add a book slice that inserts resting orders and reports best bid/ask with its first tests; collect Member 1 and Member 3 status reports; freeze the exchange contract.

## Maintenance

- Update the relevant row when meaningful work is completed.
- Record who built and who independently validated each component.
- Add a checkpoint entry at every formal checkpoint.
- Export the updated document as a PDF at each checkpoint.
- Preserve previous checkpoint records.
