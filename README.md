# Singularity

**Genesis 2.0 · Fintech Track** — a 4-week team project with two separate halves: a Python NSE research/backtesting workflow and a C++ simulated exchange (limit order book, matching engine) intended for a market-making and simulated-trader environment.

| Project fact | Detail |
|---|---|
| Track | Genesis 2.0 Fintech |
| Team | Member 1: Quant Research Engineer (Python) · Member 2: Trading Systems Engineer (C++) · Member 3: Quant Execution Engineer (Python + integration) |
| Repository | https://github.com/RonakChakrawati/singularity |
| Plan | 28-day team plan (`PDFS/dayByDayTasks.pdf`), final handbook (`PDFS/Singularity_Final_Team_Handbook.pdf`), organiser guides in `PDFS/` |
| Status (25 Dec 2026) | In development — plan Days 1–8 partially implemented; Week 0/Week 1 organiser gates not fully met (see [PROGRESS.md](PROGRESS.md)) |

A successful historical backtest does not by itself validate the exchange simulator or bot behavior.

## Components

| Component | Owner | First run | Status |
|---|---|---|---|
| C++ exchange core (`cpp/`) | Member 2 `@RonakChakrawati` | See below and [cpp/README.md](cpp/README.md) | OrderBook implemented and assertion-checked; MatchingEngine initial single-trade logic implemented, not yet covered by repository tests, quantity updates pending |
| Python data pipeline (`python/data_pipeline/`) | Member 1 `@Sudarshan-code-lab` | See [python/README.md](python/README.md) | Downloader builds Contract 1 `prices.csv` locally; validation checks/reports are planned, not implemented |
| Market-making bot, traders, session runner | Member 3 `@gangesh3` | Not started in this repository | **Absent — no contribution yet** as of 25 Dec 2026 (no Member 3 files, commits or PRs on `main`) |

Design notes: [docs/trading_engine/order_book_design.md](docs/trading_engine/order_book_design.md) (exchange), [python/design_note.md](python/design_note.md) (data pipeline). Data contract: [docs/data_info/data_contract.md](docs/data_info/data_contract.md). Documentation-to-requirement map: [docs/documentation_compliance_matrix.md](docs/documentation_compliance_matrix.md). Progress PDF: [reports/Progress.pdf](reports/Progress.pdf).

## C++ exchange: first run

Requirements: CMake 3.16+, C++17 compiler. Verified 25 Dec 2026 on macOS 27.2.1 (arm64), CMake 4.3.0, Apple clang 21.0.0.

```bash
cmake -S cpp -B cpp/build
cmake --build cpp/build
./cpp/build/exchange
```

Expected output: `All Day 5, Day 6, Day 7 and Day 8 OrderBook tests passed!`

The executable runs 29 `assert`-based checks in `cpp/src/main.cpp` covering empty book, insertion and best bid/ask, FIFO order, cancellation, best-opposing-order retrieval, and `update_order` quantity updates. These are builder-run self-checks, not a formal unit-test framework, and `assert` checks are disabled in Release builds (`NDEBUG`). The MatchingEngine is compiled into the same target but is not exercised by `main.cpp`; see [cpp/README.md](cpp/README.md) for its exact current scope and limits, and [VALIDATION.md](VALIDATION.md) for expected-vs-observed evidence.

Troubleshooting: if the build is stale, remove `cpp/build/` and rerun. If CMake or a C++17 compiler is missing, install Xcode Command Line Tools / CMake first.

## Python data pipeline: first run

Requirements: Python 3.11+, `pandas`, `yfinance` (no pinned `requirements.txt` exists yet — versions are not recorded in the repository).

```bash
pip install pandas yfinance
python python/data_pipeline/acquisition/downloader.py
```

This reads the approved 50-symbol universe at `data/raw/companies.csv`, downloads daily OHLCV from Yahoo Finance, and writes local files under `data/raw/Historical/` plus the combined `data/processed/prices.csv` in Contract 1 format (`date,ticker,open,high,low,close,volume`, ISO dates, sorted by ticker then date). Raw downloads and generated outputs are git-ignored and must be rebuilt locally. A rebuild was observed during the 25 Dec 2026 documentation audit (61,997 rows, 50/50 symbols, 2021-12-20 to 2026-12-24); see the Python section of [VALIDATION.md](VALIDATION.md). The Guide §9 validation checks and quality/coverage/acquisition reports described in the design note are **not yet implemented** — `python/data_pipeline/validation/schema_checks.py` is a stub that raises `NotImplementedError`.

## Repository layout

```text
.
├── .github/                  # CODEOWNERS, pull request template (no CI workflow on main yet)
├── config/data.yaml          # Member 1 pipeline configuration (values only)
├── cpp/                      # Member 2 exchange core: include/, src/, tests/ (placeholder)
├── data/                     # raw/companies.csv tracked; downloads/outputs local only
├── docs/
│   ├── data_info/            # Contract 1 data contract, decisions log
│   ├── documentation_compliance_matrix.md
│   └── trading_engine/       # exchange design note
├── PDFS/                     # organiser guides and team handbook/plan (reference)
├── strategy/main.py          # past-only momentum strategy (horizon entrypoint)
├── backtester/main.py        # Contract 1 weights backtester (horizon entrypoint)
├── horizon.yaml              # submission entrypoint config
├── python/
│   ├── README.md, design_note.md, VALIDATION.MD
│   ├── tests/                # backtester/strategy pytest suite
│   └── data_pipeline/        # Research/, acquisition/, validation/
├── reports/Progress.pdf      # checkpoint progress report
├── PROGRESS.md               # auditable team progress record
└── VALIDATION.md             # canonical validation record (C++ and Python entries)
```

## Team responsibilities and validation ring

| Member | Owns | Validated by |
|---|---|---|
| Member 1 `@Sudarshan-code-lab` | Python research/data pipeline, backtesting, statistics | Member 2 `@RonakChakrawati` |
| Member 2 `@RonakChakrawati` | C++ exchange engine, order lifecycle, tests | Member 3 `@gangesh3` |
| Member 3 `@gangesh3` | Market-making bot, noise/informed traders, session runner, Python–C++ integration | Member 1 `@Sudarshan-code-lab` |

No component has a completed independent validator sign-off as of 25 Dec 2026; see [VALIDATION.md](VALIDATION.md).

## Current status and known gaps (25 Dec 2026)

- **Implemented on `main`:** C++ core types and CMake target (PR #7), `OrderBook` with FIFO queues, best bid/ask, cancellation, `get_order`, `update_order` and best-opposing-order retrieval (PRs #9, #10, #12), initial `MatchingEngine::match_order` single-trade logic (PR #13); Member 1 universe, `config/data.yaml`, Contract 1 docs and downloader (PRs #5, #8, cleanup PR #11); repo controls `.github/CODEOWNERS` and PR template (PR #10).
- **Implemented but not tested in the repository:** `MatchingEngine::match_order` returns at most one `Trade` and does **not** update the resting or incoming order quantities, consume fully filled orders, walk multiple orders/levels, insert remainders, or emit lifecycle reports. It has no dedicated tests in `cpp/src/main.cpp`.
- **Not yet met (Week 0 / Week 1 gates):** one merged PR from Member 3; `main` approval/code-owner/CI enforcement (ruleset currently requires 0 approvals; no Actions workflow); split/bonus hand-worked adjustment example and Guide §9 check logs; independent validator sign-offs; `week1` tag; Contract 2 protocol on `main`; backtester, bot/session runner.

See [PROGRESS.md](PROGRESS.md) for the day-by-day record and [VALIDATION.md](VALIDATION.md) for verification evidence.
