# Singularity

Singularity is a Genesis 2.0 fintech project with a Python research and
backtesting workflow and a C++ simulated exchange. This README describes the documentation reconciliation branch, based on the
latest fetched `origin/main` at `77b2cda`.

The exchange and Python research components are separate. The exchange does
not consume the data pipeline output at runtime, and a passing backtest does
not validate exchange behavior.

## Components

| Component | Responsibility | Current status |
|---|---|---|
| `cpp/` | Order book, matching engine, TCP JSON Lines server, and C++ tests | Implemented and present at `77b2cda`; exact organiser Contract 2 compliance remains unverified because its specification and schemas are unavailable in inspected refs. |
| `python/` | NSE universe research, Yahoo Finance acquisition, and Contract 1 export | Acquisition and export are implemented. Guide §9 checks, reports, and second-source validation remain pending. |
| `strategy/` and `backtester/` | Horizon strategy and backtest entrypoints | Source files and tests are present. Independent validation is pending. |
| `bots/` | Market-making bot | `bots/main.py` and `bots/README.md` are present through merged PR #17. Builder-reported fake-simulator evidence exists; independent and live-engine validation remain pending. |

See [PROGRESS.md](PROGRESS.md) for the dated project record and
[VALIDATION.md](VALIDATION.md) for test provenance and known gaps.

## C++ exchange

Requirements: CMake 3.16 or newer and a C++17 compiler.

```bash
cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Debug
cmake --build cpp/build --parallel
ctest --test-dir cpp/build --output-on-failure
```

The CMake project builds four targets:

- `exchange` runs the original 29 `assert`-based `OrderBook` checks.
- `matching_engine_tests` covers FIFO, partial and multi-level fills, market
  remainder expiry, duplicate IDs, cancellation, and the current same-owner
  matching behavior. The organiser's self-trade policy is unverified.
- `protocol_tests` covers protocol validation, routing, sequencing, tick sizes,
  reset, and cancellation ownership.
- `engine` runs the TCP server. CTest invokes
  `cpp/tests/tcp_integration.py` against this executable as the fourth test.

Run the server manually with:

```bash
./cpp/build/engine --port 9000
```

The server accepts newline-delimited JSON requests. It supports `new_order`,
`cancel`, and `reset`. It matches limit and market orders with price-time
priority, reports fills at the resting price, broadcasts top-five book levels,
and preserves resting orders when a client disconnects. See
[cpp/README.md](cpp/README.md) for the current wire behavior and
[docs/trading_engine/order_book_design.md](docs/trading_engine/order_book_design.md)
for the data structures and lifecycle rules.

The local audit on 29 December 2026 used macOS arm64, Apple clang 21.0.0, CMake
4.3.0, and Python 3.15.2. All four CTest entries passed when localhost socket
access was available. This is builder/integration evidence; no independent
validator sign-off is recorded.

## Python data pipeline

The downloader reads the tracked 50-symbol universe and writes local,
git-ignored files:

```bash
python -m pip install pandas yfinance
python python/data_pipeline/acquisition/downloader.py
```

The combined output is `data/processed/prices.csv` with Contract 1 columns:
`date,ticker,open,high,low,close,volume`. The downloader uses `yfinance`,
NSE symbols with the `.NS` suffix, and a split-adjusted, non-dividend-adjusted
price basis. The observed 25 December 2026 rebuild produced 61,997 rows for
50 symbols with no failed downloads. The generated files were removed after
that audit.

The schema-check module is still a stub, and the quality, coverage, acquisition,
corporate-action, and second-source reports are not produced by repository
code. See [python/README.md](python/README.md) and the Python section of
[VALIDATION.md](VALIDATION.md).

## Strategy and backtester

After `data/processed/prices.csv` exists, the current entrypoints can be run
from the repository root:

```bash
python strategy/main.py --data data/processed/prices.csv --out /tmp/weights.csv
python backtester/main.py \
  --prices data/processed/prices.csv \
  --weights /tmp/weights.csv \
  --cash 100000 \
  --cost 0.001 \
  --out /tmp/equity.csv
```

The strategy reads Contract 1 `date,ticker,open,high,low,close,volume` rows
and writes `date,ticker,weight`; the backtester writes `date,equity`. The
backtester uses weights dated `d` at the first trading open after `d`, applies
the supplied cost rate to buy and sell notional, marks holdings at the latest
valid close, and lets the latest weights date win when several map to one open.
Invalid or missing rows are skipped by the current parser and missing closes
fall back to the last valid close. The implementation uses floating-point
share quantities and does not enforce the Week 1 whole-share/non-negative-cash
requirement; those behaviours are therefore not documented as complete. Run
the test command below only in an environment with pytest installed:

```bash
python -m pytest python -q
```

Expected test output is a pytest summary, not a committed golden log. The
29 December local audit could not start pytest because the module was absent;
the hosted CI Python job passed after installing its dependencies.

## Submission configuration

`Dockerfile` builds the C++ engine in a `gcc:14` stage and copies the resulting
`build/` directory into a Python 3.11 runtime image. `horizon.yaml` defines the
Docker, strategy, backtest, engine, bot, and reported entries. Its bot command
references `bots/main.py`, which is present in this tree. No Docker build or
Horizon execution is recorded in this audit.

## Repository layout

```text
.
├── cpp/                  # C++ exchange and CTest targets
├── python/               # data pipeline and Python validation pointer
├── strategy/             # strategy entrypoint
├── backtester/           # backtester entrypoint
├── bots/                 # market-making bot
├── session_runner/       # planned integration boundary; not tracked
├── docs/                 # data, exchange, and compliance documentation
├── config/data.yaml      # pipeline settings record, not consumed by code
├── horizon.yaml          # submission commands
├── Dockerfile            # submission image build
├── PROGRESS.md           # dated project status
└── VALIDATION.md         # canonical validation record
```

The organiser files `docs/contract2_v1.md` and `docs/schemas/` are not present
in the checkout or the inspected local Git refs. The exchange documentation
therefore records implemented behavior and the exact comparison gap instead
of claiming independent Contract 2 compliance. See [PROGRESS.md](PROGRESS.md),
[VALIDATION.md](VALIDATION.md), [docs/documentation_compliance_matrix.md](docs/documentation_compliance_matrix.md),
and [LICENSE](LICENSE) for project status, evidence, requirements and licence.
