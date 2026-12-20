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

- **`cpp/` — exchange core:** order model, limit order book, matching engine, order lifecycle, and execution reports. C++ is used for explicit state control and deterministic matching logic.
- **`python/` — research and simulation:** universe selection is on `main` (Member 1); data pipeline/backtester work and bot/simulated traders/session runner (Member 3) are not yet merged.
- **`docs/` — design notes:** component design decisions, including the order book design note.
- **`README.md`, `PROGRESS.md`, `VALIDATION.md`:** project overview, team progress/checkpoint record, and test/validation evidence.

Current implementation reality follows the official 28-day plan; separate Day 1–5 records are in [PROGRESS.md](PROGRESS.md) §D. Days 1–4 produced the shared repository, C++/CMake scaffold, order model/design note, core types and compilable `exchange` target. Member 1's base universe selection was merged through PR #5; further draft pipeline work exists only on the unmerged `origin/ui` branch. Plan Day 5 added `OrderBook` with integer-price-level maps, `std::deque<Order>` queues, `add_order()`, best-price snapshots, and basic assertion-based smoke tests in `main.cpp`; these Day 5 files are uncommitted. Days 6–28, including FIFO execution, matching, cancellation, execution reports, formal unit tests, Python research/backtesting, bot integration and independent validation, have no recorded implementation evidence in this document.

## Team Responsibilities

Ownership is fixed by the team plan (validation ring: Member 1 validated by Member 2; Member 2 by Member 3; Member 3 by Member 1).

| Member | Role | Responsibility |
|---|---|---|
| Member 1 | Quant Research Engineer (Python) | NSE data pipeline, cleaning/normalization, corporate-action handling, strategy research, backtester, analytics/reporting |
| Member 2 | Trading Systems Engineer (C++) | Order model, limit order book, matching engine, lifecycle, execution reports, C++ tests, exchange design notes |
| Member 3 | Quant Execution Engineer (Python + integration) | Market-making bot, noise/informed traders, risk controls, session runner, Python–C++ integration, simulation metrics |

## Actual Repository Structure

```text
.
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
│   │   ├── main.cpp                    # build target + Day 5 smoke tests
│   │   └── order_book.cpp              # add_order/best-price implementation
│   └── tests/                          # placeholder (.gitkeep)
├── python/                             # Member 1 base universe selection on `main`
│   ├── README.md
│   ├── Research/
│   │   ├── sampling.py
│   │   └── sampling_methodology.md
│   └── data/
│       └── nifty50_sample.csv
└── docs/
    └── trading_engine/
        └── order_book_design.md        # order model/lifecycle/design
```

Notes:
- `README.md`, `PROGRESS.md`, `VALIDATION.md`, `.gitignore`, `cpp/`, `docs/trading_engine/order_book_design.md`, and the `python/` base sampling files are tracked in Git on `main`.
- Day 4 core types and the initial CMake target are committed on `feature/trading-engine` (`7ce2eac`) and merged to `main` via PR #7 (`d072347`); Day 5 `OrderBook` files and the updated build target are uncommitted in the current working tree.
- Member 1 draft data-pipeline files exist only on the unmerged `origin/ui` branch and are not part of the current working tree.
- No formal C++ test framework or `cpp/tests/` implementation is present; the current checks are assertion-based smoke tests in `cpp/src/main.cpp`.

## C++ Build and Smoke-Test Run

From the repository root:

```bash
cmake -S cpp -B cpp/build
cmake --build cpp/build
./cpp/build/exchange
```

Successful verified output includes:

```text
[100%] Built target exchange
All Day 5 tests passed!
```

The executable runs assertion-based checks for the empty book, buy/sell insertion, and best bid/ask retrieval. These are smoke tests, not a comprehensive unit-test suite. Build output is ignored by Git.

## Contribution Workflow

- Work on a feature branch; do not push unfinished work directly to `main`.
- Keep commits small and descriptive (for example `feat:`, `fix:`, `docs:`, `test:`, `refactor:`).
- Open a pull request with a short summary, test/validation notes, and any risks or follow-up items.
- A PR should be reviewed before merge; Member 2's C++ work is validated independently by Member 3.
- Do not commit raw/private data, credentials, or generated binaries. Follow the organiser's Git + Data Guide and applicable data-access terms.

## Current Project Status

- **Recorded plan days:** Day 1 repository/order-outline foundation (`610cc87`, `7e1e616`), Day 2 C++/CMake scaffold (`b91f66c`), Day 3 design note (`7e1e616`, partial), Day 4 core types and compilable exchange target (`7ce2eac`), and Day 5 resting insertion / best bid-ask snapshot with smoke tests (uncommitted). Member 1 base universe selection merged via PR #5 (`d97a719`); PRs #2, #3, #5 and #7 are merged into `main`.
- **Completed C++ slice through plan Day 5:** `OrderBook`, `add_order()`, `best_bids()`/`best_asks()`, CMake integration, and passing build/smoke-test commands documented below.
- **Pending:** Days 6–28 work recorded in the official plan, starting with Day 6 FIFO behavior and cancellation by order ID; then matching, execution reports, formal C++ unit tests, independent validation, NSE data pipeline/backtester, market-making bot, simulated traders and Python–C++ integration.
- **Not reported in this record:** Member 3 day-by-day implementation progress; formal organiser checkpoint dates. Member 1 has base selection on `main` and draft pipeline work on unmerged `origin/ui`.

See [PROGRESS.md](PROGRESS.md) for the separate Day 1–5 records, full 28-day status table and checkpoint history, and [VALIDATION.md](VALIDATION.md) for the validation plan/evidence record.
