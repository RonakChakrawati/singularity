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
- **`python/` (planned) — research and simulation:** data pipeline/backtester (Member 1) and bot/simulated traders/session runner (Member 3).
- **`docs/` — design notes:** component design decisions, including the order book design note.
- **`README.md`, `PROGRESS.md`, `VALIDATION.md`:** project overview, team progress/checkpoint record, and test/validation evidence.

Current implementation reality: only the C++ workspace scaffold and initial order lifecycle design documentation are in place. No working C++ matching engine, tests, Python pipeline, or bot integration are implemented yet.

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
│   ├── CMakeLists.txt                  # present, currently empty
│   ├── include/
│   │   └── exchange/                   # placeholder (.gitkeep)
│   ├── src/                            # placeholder (.gitkeep)
│   └── tests/                          # placeholder (.gitkeep)
└── docs/
    └── trading_engine/
        └── order_book_design.md        # initial order model/lifecycle design
```

Notes:
- `README.md`, `PROGRESS.md`, `VALIDATION.md`, `.gitignore`, `cpp/`, and `docs/trading_engine/order_book_design.md` are tracked in Git.
- There are currently no C++ source/header/test implementation files and no Python implementation directories.

## Contribution Workflow

- Work on a feature branch; do not push unfinished work directly to `main`.
- Keep commits small and descriptive (for example `feat:`, `fix:`, `docs:`, `test:`, `refactor:`).
- Open a pull request with a short summary, test/validation notes, and any risks or follow-up items.
- A PR should be reviewed before merge; Member 2's C++ work is validated independently by Member 3.
- Do not commit raw/private data, credentials, or generated binaries. Follow the organiser's Git + Data Guide and applicable data-access termss.

## Current Project Status

- **Completed:** repository initialized (`610cc87`), C++ workspace scaffold (`b91f66c`), and initial order lifecycle design documentation committed (`7e1e616`). PR #2 merged into `main` (user-confirmed).
- **Pending:** C++ order model/book/matching implementation, CMake/test harness, C++ tests, independent validation, NSE data pipeline/backtester, market-making bot, simulated traders, and Python–C++ integration.
- **Not reported:** Member 1 and Member 3 implementation progress; formal organiser checkpoint dates.

See [PROGRESS.md](PROGRESS.md) for checkpoint history and [VALIDATION.md](VALIDATION.md) for the validation plan/evidence record.
