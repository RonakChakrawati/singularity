# Singularity

**Genesis 2.0 · Fintech Track** — a 4-week team project with two separate halves: a Python NSE research/backtesting workflow and a C++ simulated exchange (limit order book, matching engine) intended for a market-making and simulated-trader environment.

| Project fact | Detail |
|---|---|
| Track | Genesis 2.0 Fintech |
| Team | Member 1: Quant Research Engineer (Python) · Member 2: Trading Systems Engineer (C++) · Member 3: Quant Execution Engineer (Python + integration) |
| Repository | https://github.com/RonakChakrawati/singularity |
| Plan | 28-day team plan (`PDFS/dayByDayTasks.pdf`), final handbook (`PDFS/Singularity_Final_Team_Handbook.pdf`), organiser guides in `PDFS/` |
| Status | In development — plan Day 1–7 C++ slice and merged Python data acquisition (PR #8 + cleanup PR #11); Week 1 gate not yet met |

A successful historical backtest does not by itself validate the exchange simulator or bot behavior.

## Repository layout

```text
.
├── .github/                  # CODEOWNERS, PR template, CI workflow, review instructions
├── config/data.yaml          # Member 1 data-pipeline configuration
├── cpp/                      # Member 2 exchange core (C++17, CMake, CTest)
│   ├── include/exchange/
│   ├── src/
│   └── tests/
├── data/                     # raw/companies.csv tracked; raw downloads and generated outputs local only
├── docs/
│   ├── data_info/            # Contract 1 data contract, decisions
│   └── trading_engine/       # order book design note
├── python/data_pipeline/     # Member 1 acquisition, research and validation modules
├── PROGRESS.md               # 28-day status record
└── VALIDATION.md             # validation evidence and sign-offs
```

## C++ exchange: first run

Requirements: CMake 3.16+, C++17 compiler. Tested on macOS 27.2.1 (arm64), CMake 4.3.0, Apple clang 21.0.0.

```bash
cmake -S cpp -B cpp/build
cmake --build cpp/build
./cpp/build/exchange
```

Expected output for the current Day 5–7 assertion checks: `All Day 5, Day 6 and Day 7 tests passed!`

The executable checks the empty book, resting insertion, best bid/ask, cancellation by order ID, empty price-level removal, and BUY/SELL FIFO order preservation. These are `assert`-based checks in `cpp/src/main.cpp` (disabled in `NDEBUG` builds), not a formal unit-test suite. See [VALIDATION.md](VALIDATION.md) for expected vs observed cases and known gaps.

## Python data pipeline: first run

See [python/README.md](python/README.md) for the acquisition commands and [docs/data_info/data_contract.md](docs/data_info/data_contract.md) for Contract 1 (`date,ticker,open,high,low,close,volume`). Raw downloads and generated `data/processed/prices.csv` are intentionally not tracked; `data/raw/companies.csv` is the approved 50-symbol universe.

## Team responsibilities and validation ring

| Member | Owns | Validated by |
|---|---|---|
| Member 1 `@Sudarshan-code-lab` | Python research/data pipeline, backtesting, statistics | Member 2 `@RonakChakrawati` |
| Member 2 `@RonakChakrawati` | C++ exchange engine, order lifecycle, tests | Member 3 `@gangesh3` |
| Member 3 `@gangesh3` | Market-making bot, noise/informed traders, session runner, Python–C++ integration | Member 1 `@Sudarshan-code-lab` |

## Current status and known gaps

- **Merged:** C++ core types and CMake target (PR #7), C++ Day 5 order book (PR #9), Member 1 Python pipeline and 50-stock universe (PR #5, PR #8), bulk-data cleanup (PR #11).
- **This PR (#10):** Day 6 cancellation and FIFO queue inspection (`cancel_order`, `get_order_ids`), Day 7 hand-worked checks, `.github/CODEOWNERS`, `.github/pull_request_template.md`, refreshed root docs.
- **Not yet met (Week 0 / Week 1 gates):** one merged PR from Member 3; `main` approval/code-owner/CI enforcement; split/bonus hand-worked adjustment and Guide §9 check logs; independent validator sign-off; `week1` tag and Progress PDF; Contract 2 protocol and matching/execution reports.

See [PROGRESS.md](PROGRESS.md) for the day-by-day record and [VALIDATION.md](VALIDATION.md) for verification evidence.
