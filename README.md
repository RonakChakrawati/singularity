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
- **`python/` — research and simulation:** local draft files may exist in a working tree, but no Python pipeline is tracked in the current `HEAD` commit. Member 1 draft pipeline work exists on unmerged `origin/ui` and is not merged into this branch.
- **`docs/` — design notes:** component design decisions, including the order book design note.
- **`README.md`, `PROGRESS.md`, `VALIDATION.md`:** project overview, team progress/checkpoint record, and test/validation evidence.

Current implementation reality follows the official 28-day plan through Day 5 only; separate Day 1–5 records are in [PROGRESS.md](PROGRESS.md) §D. Days 1–4 produced the shared repository, C++/CMake scaffold, order model/design note, core types and compilable `exchange` target. Plan Day 5 added `OrderBook` with integer-price-level maps, `std::deque<Order>` queues, `add_order()`, best-price snapshots, and basic assertion-based smoke tests in `main.cpp`. The Day 5 C++ slice is present in the current `HEAD` commit (`742c5a3` on `feature/trading-engine`), but it has not been independently validated by Member 3. Days 6–28 work (FIFO execution, cancellation by order ID, matching, execution reports, formal unit tests, Python research/backtesting, bot integration, and independent validation) is not implemented/recorded as complete.

## Team Responsibilities

Ownership is fixed by the team plan (validation ring: Member 1 validated by Member 2; Member 2 by Member 3; Member 3 by Member 1).

| Member | Role | Responsibility |
|---|---|---|
| Member 1 | Quant Research Engineer (Python) | NSE data pipeline, cleaning/normalization, corporate-action handling, strategy research, backtester, analytics/reporting |
| Member 2 | Trading Systems Engineer (C++) | Order model, limit order book, matching engine, lifecycle, execution reports, C++ tests, exchange design notes |
| Member 3 | Quant Execution Engineer (Python + integration) | Market-making bot, noise/informed traders, risk controls, session runner, Python–C++ integration, simulation metrics |

## Actual Repository Structure

Tracked in the current `HEAD` commit (`742c5a3` on `feature/trading-engine`):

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
└── docs/
    └── trading_engine/
        └── order_book_design.md        # order model/lifecycle/design
```

Notes:
- The current branch is `feature/trading-engine` (`HEAD` `742c5a3`). `python/` is not tracked in this commit; a local untracked `python/` draft may exist in the working tree.
- Day 4 core types and the initial CMake target came from `7ce2eac` (merged via PR #7 `d072347` on `main`). The Day 5 order-book slice and docs are in `742c5a3` on this branch.
- This docs-only update also adds `.github/CODEOWNERS` and `.github/pull_request_template.md` in the working tree; they are not committed yet.
- No formal C++ test framework or `cpp/tests/` implementation is present; the current checks are assertion-based smoke tests in `cpp/src/main.cpp`.

## C++ Build and Smoke-Test Run

Prerequisites (tested in recorded local runs): macOS, AppleClang 21.0.0, CMake 3.16+ compatible build, C++17.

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

Troubleshooting:
- If build files are stale, remove `cpp/build/` and rerun the commands.
- If CMake or a C++17 compiler is missing, install Xcode Command Line Tools / CMake first.
- A passing smoke run is not independent validation and does not cover Day 6+ behavior (FIFO, cancellation, matching, rejection).

## Contribution Workflow

- Work on a feature branch; do not push unfinished work directly to `main`.
- Keep commits small and descriptive (for example `feat:`, `fix:`, `docs:`, `test:`, `refactor:`).
- Open a pull request with a short summary, test/validation notes, and any risks or follow-up items.
- A PR should be reviewed before merge; Member 2's C++ work is validated independently by Member 3 (validation ring: M1→M2, M2→M3, M3→M1).
- Use `.github/CODEOWNERS` and `.github/pull_request_template.md` when present; enable `main` branch protection / required review on GitHub (repo setting, not provable from this clone).
- Do not commit raw/private data, credentials, or generated binaries. Follow the organiser's Git + Data Guide and applicable data-access terms.

## Current Project Status (through Day 5)

- **Recorded plan days:** Day 1 repository/order-outline foundation (`610cc87`, `7e1e616`), Day 2 C++/CMake scaffold (`b91f66c`), Day 3 design note (partial), Day 4 core types and compilable exchange target (`7ce2eac`, merged via PR #7), and Day 5 resting insertion / best bid-ask snapshot with smoke tests (`742c5a3`).
- **Completed C++ slice (Day 5 scope only):** `OrderBook`, `add_order()`, `best_bids()`/`best_asks()`, CMake integration, and passing local smoke-test commands documented below. This is not independent validation.
- **Pending (Day 6+):** FIFO behavior and cancellation by order ID, then matching, execution reports, formal C++ unit tests, independent validation, NSE data pipeline/backtester, market-making bot, simulated traders and Python–C++ integration.
- **Not reported / not evidenced:** Member 3 implementation progress; formal organiser checkpoint dates; GitHub branch-protection settings (cannot be verified from clone). Member 1 draft pipeline work exists on unmerged `origin/ui` (not merged here).

See [PROGRESS.md](PROGRESS.md) for the separate Day 1–5 records, full 28-day status table and checkpoint history, and [VALIDATION.md](VALIDATION.md) for the validation plan/evidence record.
