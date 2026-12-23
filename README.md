# Singularity

**Genesis 2.0 · Fintech Track** — a 4-week team project combining a Python NSE research/backtesting workflow with a separate C++ simulated exchange (limit order book, matching engine) intended for a market-making and simulated-trader environment.

| Project fact | Detail |
|---|---|
| Track | Genesis 2.0 Fintech |
| Team size | 3 members |
| Duration | 4 weeks (28-day plan) |
| Languages | Python and C++ |
| Repository | https://github.com/RonakChakrawati/singularity |
| Status | In development |

## Project Overview

Singularity has two related but separate systems:

- **Research and backtesting (Python):** acquire and validate historical NSE data for an agreed universe, research a strategy, run a backtest with explicit assumptions, and report performance metrics.
- **Exchange and execution simulation (C++ + Python integration):** simulate a limit order book and matching engine, then drive it with a market-making bot and simulated traders in repeatable sessions.

A successful historical backtest does not by itself validate the exchange simulator or bot behavior.

## Architecture Summary

- **`cpp/` — exchange core (planned scope):** order model, limit order book, matching engine, order lifecycle, and execution reports. C++ is used for explicit state control and deterministic matching logic. Currently implemented order-book functionality is resting insertion with FIFO queues, best bid/ask snapshots, FIFO queue-order inspection and cancellation by order ID; matching/execution, full lifecycle transitions and execution reports remain future work.
- **`python/` — research and simulation:** local draft files may exist in a working tree, but no Python pipeline is tracked on this branch. Member 1 draft pipeline work exists on unmerged `origin/ui` and is not merged into this branch.
- **`docs/` — design notes:** component design decisions, including the order book design note.
- **`README.md`, `PROGRESS.md`, `VALIDATION.md`:** project overview, team progress/checkpoint record, and test/validation evidence.

Current implementation reality follows the official 28-day plan through Day 7 at local assertion-check scope only; separate Day 1–6 records are currently in [PROGRESS.md](PROGRESS.md) §D. Days 1–4 produced the shared repository, C++/CMake scaffold, order model/design note, core types and compilable `exchange` target. Plan Day 5 added `OrderBook` with integer-price-level maps, FIFO insertion using `std::deque<Order>` and `push_back()`, `add_order()`, best-price snapshots, and basic assertion-based smoke tests in `main.cpp`. Plan Day 6 additions were locally committed as `fe64605 feat(cpp): add order cancellation and FIFO inspection` on `feature/trading-engine` (not confirmed pushed or merged; no PR recorded) and add FIFO queue-order inspection via `get_order_ids(Side, int price_ticks)`, cancellation by order ID via `cancel_order(int order_id)` across BUY/SELL sides, empty price-level removal, preservation of FIFO ordering after cancellation, and additional assertion checks in `main.cpp`. Local Day 7 working-tree additions to `cpp/src/main.cpp` (not confirmed committed) add assertion checks for SELL-side FIFO ordering, FIFO preservation after middle SELL-order cancellation, cancellation isolation across price levels, and repeated cancellation returning `false` with the emptied price level removed; the user-reported local run on 22 Dec 2026 IST reported `All Day 5, Day 6 and Day 7 tests passed!`. The Day 5 C++ slice is committed in `742c5a3` on `feature/trading-engine`; `d10b31c` is an earlier documentation and repository-hygiene commit that adds no C++ behavior. Day 6 and Day 7 changes remain independently unvalidated by Member 3; Day 6 is complete only for its local implementation scope, and Day 7 is complete only for these four local Member 2 assertion checks (the full team-level Day 7 scope and Week 1 gate are not complete). Implemented order-book functionality is resting insertion (including FIFO insertion via `std::deque<Order>` and `push_back()`), best bid/ask snapshots, FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID with empty price-level removal, and FIFO preservation after cancellation. FIFO trade execution/matching is not implemented, nor are partial fills, execution reports, full lifecycle status transitions (including `OrderStatus::CANCELLED` on cancellation), validation/rejection, formal C++ unit tests, Python research/backtesting, bot/session integration, or independent validation. Days 8–28 work is not implemented/recorded as complete.

## Team Responsibilities

Ownership is fixed by the team plan (validation ring: Member 1 validated by Member 2; Member 2 by Member 3; Member 3 by Member 1).

| Member | Role | Responsibility |
|---|---|---|
| Member 1 | Quant Research Engineer (Python) | NSE data pipeline, cleaning/normalization, corporate-action handling, strategy research, backtester, analytics/reporting |
| Member 2 | Trading Systems Engineer (C++) | Order model, limit order book, matching engine, lifecycle, execution reports, C++ tests, exchange design notes |
| Member 3 | Quant Execution Engineer (Python + integration) | Market-making bot, noise/informed traders, risk controls, session runner, Python–C++ integration, simulation metrics |

## Actual Repository Structure

Main tracked paths in the local `feature/trading-engine` branch (with Day 6 locally committed as `fe64605`; reference PDFs under `PDFS/` are also tracked and omitted here for brevity):

```text
.
├── .github/
│   ├── CODEOWNERS                      # component ownership / review routing
│   ├── copilot-instructions.md
│   └── pull_request_template.md
├── .gitignore
├── LICENSE
├── PROGRESS.md
├── README.md
├── VALIDATION.md
├── cpp/
│   ├── CMakeLists.txt                  # builds the `exchange` target
│   ├── include/
│   │   └── exchange/
│   │       ├── types.hpp               # core order types
│   │       └── order_book.hpp          # OrderBook declaration
│   ├── src/
│   │   ├── main.cpp                    # build target + Day 5/Day 6 assertion checks (local Day 7 checks in working tree)
│   │   └── order_book.cpp              # add_order/cancel_order/best-price/get_order_ids
│   └── tests/                          # placeholder (.gitkeep)
└── docs/
    └── trading_engine/
        └── order_book_design.md        # order model/lifecycle/design
```

Notes:
- The branch is `feature/trading-engine`; Day 6 was committed locally as `fe64605 feat(cpp): add order cancellation and FIFO inspection` (not confirmed pushed or merged; no PR recorded). `python/` is not tracked; a local untracked `python/` directory is present in the working tree.
- Day 4 core types and the initial CMake target came from `7ce2eac` (merged via PR #7 `d072347` on `main`). The Day 5 order-book slice and its docs updates are in `742c5a3` on this branch.
- The local Day 7 assertion checks in `cpp/src/main.cpp` are working-tree changes and are not confirmed committed. Day 6 C++ changes (`cancel_order()`, `get_order_ids()`, additional `main.cpp` assertion checks) are locally committed as `fe64605`.
- The documentation and repository-hygiene update `d10b31c` (earlier commit on this branch) adds `.github/CODEOWNERS` and `.github/pull_request_template.md`, updates `.gitignore`, and aligns the docs with the Git state at that time. `CODEOWNERS` and the PR template were not present during the original Day 2 work and are now committed.
- No formal C++ test framework or `cpp/tests/` implementation is present; the current checks are assertion-based checks in `cpp/src/main.cpp` (Day 5, Day 6 and local Day 7 checks; not a unit-test framework).

## C++ Build and Test Run

Component owner: Member 2 (Trading Systems Engineer, C++). Independent validator: Member 3 (validation not yet performed; user-reported tentative availability constraint: heavily occupied, may begin contributing after Week 2). Current input: fixed test orders defined in `cpp/src/main.cpp` (no JSON Lines or CLI input yet). Current output: `assert` checks plus the final summary line below.

Prerequisites (tested in recorded local runs): macOS, AppleClang 21.0.0, CMake 3.16+ compatible build, C++17.

From the repository root:

```bash
cmake -S cpp -B cpp/build
cmake --build cpp/build
./cpp/build/exchange
```

Successful recorded output includes (Day 5 committed slice):

```text
[100%] Built target exchange
All Day 5 tests passed!
```

For the user-reported Day 6 local run (21 Dec 2026 IST), using `cmake --build cpp/build && ./cpp/build/exchange`:

```text
[100%] Built target exchange
All Day 5 and Day 6 tests passed!
```

For the user-reported Day 7 local run (22 Dec 2026 IST), using `cmake --build cpp/build && ./cpp/build/exchange`:

```text
All Day 5, Day 6 and Day 7 tests passed!
```

The executable runs `assert`-based checks for the empty book, buy/sell insertion and best bid/ask retrieval, plus Day 6 cancellation across BUY/SELL sides, nonexistent order IDs, empty sides after cancellation, FIFO queue order via `get_order_ids()`, FIFO preservation after cancelling a middle BUY order, and local Day 7 checks for SELL-side FIFO ordering (`201, 202, 203` at `15500`), FIFO preservation after middle SELL-order cancellation (cancel `202`; remaining `201, 203`), cancellation isolation across price levels (cancel `204` at `15600`; `205` at `15700` remains; best ask remains `15500`), and repeated cancellation (`205` first returns `true`, second returns `false`; `15700` level empty). These are assertion-based checks in `main.cpp`, not a formal unit-test framework or comprehensive suite, and `assert` checks are disabled in Release builds with `NDEBUG`. Build output is ignored by Git. Passing local assertions are builder-run evidence only, not independent validation. Matching/FIFO trade execution, partial fills, execution reports, full cancellation lifecycle including `OrderStatus::CANCELLED`, validation/rejection rules, and a dedicated order-ID lookup index are not implemented. See [VALIDATION.md](VALIDATION.md) for case records and known gaps.

Troubleshooting:
- If build files are stale, remove `cpp/build/` and rerun the commands.
- If CMake or a C++17 compiler is missing, install Xcode Command Line Tools / CMake first.
- A passing local run is not independent validation and does not cover matching/FIFO trade execution, partial fills, execution reports, full order lifecycle transitions or rejection.

## Contribution Workflow

- Work on a feature branch; do not push unfinished work directly to `main`.
- Keep commits small and descriptive (for example `feat:`, `fix:`, `docs:`, `test:`, `refactor:`).
- Open a pull request with a short summary, test/validation notes, and any risks or follow-up items.
- A PR should be reviewed before merge; Member 2's C++ work is validated independently by Member 3 (validation ring: M1→M2, M2→M3, M3→M1).
- Use `.github/CODEOWNERS` and `.github/pull_request_template.md` (committed in `d10b31c`); enable `main` branch protection / required review on GitHub (repo setting, not provable from this clone).
- Do not commit raw/private data, credentials, or generated binaries. Follow the organiser's Git + Data Guide and applicable data-access terms.

## Current Project Status (through Day 7)

- **Recorded plan days:** Day 1 repository/order-outline foundation (`610cc87`, `7e1e616`), Day 2 C++/CMake scaffold (`b91f66c`), Day 3 design note (partial), Day 4 core types and compilable exchange target (`7ce2eac`, merged via PR #7), Day 5 resting insertion including FIFO insertion with `std::deque<Order>` + `push_back()` / best bid-ask snapshot with smoke tests (`742c5a3`), Day 6 locally committed as `fe64605` (`feat(cpp): add order cancellation and FIFO inspection`) on `feature/trading-engine` (not confirmed pushed or merged; no PR recorded) adding FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID, empty price-level removal and FIFO preservation after cancellation, and Day 7 local assertion checks in `cpp/src/main.cpp` (working-tree changes not confirmed committed; user-reported local build/run 22 Dec 2026 IST, output `All Day 5, Day 6 and Day 7 tests passed!`) for SELL-side FIFO ordering, FIFO preservation after middle SELL-order cancellation, cancellation isolation across price levels and repeated cancellation returning `false` with the emptied price level removed.
- **Implemented C++ order-book slice (Day 5 committed; Day 6 locally committed; Day 7 local checks):** Day 5 `OrderBook`, `add_order()` (FIFO insertion via `push_back()` on `std::deque<Order>`), `best_bids()`/`best_asks()`, CMake integration; Day 6 `get_order_ids()` FIFO queue-order inspection, `cancel_order()` across BUY/SELL sides with empty price-level removal and FIFO preservation after cancellation; assertion-based checks in `main.cpp`, with recorded local passing output for Day 5 and user-reported passing output for Day 6 and Day 7. Day 6 is complete only for its local implementation scope; Day 7 verification cases are complete only for local builder-run assertion scope. Both remain independently unvalidated; these are not independent validation.
- **Pending (Day 7+):** Independent Member 3 validation (availability constraint unchanged); formal C++ test framework; team-level Day 7 work (data quality report, Python→C++ demo, Week 1 gate tag/Progress PDF); FIFO trade execution, matching, partial fills, execution reports, full lifecycle transitions (including `OrderStatus::CANCELLED` on cancellation), order-ID lookup index, validation/rejection; NSE data pipeline/backtester; market-making bot, simulated traders and Python–C++ integration.
- **Not reported / not evidenced:** Member 3 implementation progress (tentative user-reported scheduling constraint: heavily occupied and may begin contributing after Week 2; responsibilities unchanged; not evidence of failed contribution); formal organiser checkpoint dates; GitHub branch-protection settings (cannot be verified from clone); PR/push/merge confirmation for `fe64605`; commit status of Day 7 test changes. Member 1 draft pipeline work exists on unmerged `origin/ui` (not merged here).

See [PROGRESS.md](PROGRESS.md) for team progress records, the full 28-day status table and checkpoint history, and [VALIDATION.md](VALIDATION.md) for the validation plan/evidence record including Day 7.
