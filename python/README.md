# Python Data Pipeline (Member 1)

Component owner: Member 1 `@Sudarshan-code-lab` (Quant Research Engineer). Assigned validator: Member 2 `@RonakChakrawati` — a rebuild audit run was executed 25 Dec 2026; formal sign-off is **Pending confirmation** (see [../VALIDATION.md](../VALIDATION.md)).

## What this component does

It acquires daily NSE prices for an approved 50-stock universe and builds one clean Contract 1 table, `data/processed/prices.csv`, for downstream backtesting research. The strategy and backtester entrypoints live at the repo root (`strategy/main.py`, `backtester/main.py`, configured in `horizon.yaml`), with tests in `python/tests/`.

## Responsibilities and boundaries

| Part | Responsibility | Boundary |
|---|---|---|
| `data_pipeline/acquisition/downloader.py` | Read `data/raw/companies.csv`, download daily OHLCV per symbol (Yahoo Finance via `yfinance`, `.NS` suffix), write per-symbol local CSVs and the combined Contract 1 file | Acquisition + combined export only. Runs at import time (no `main` guard); does not read `config/data.yaml` |
| `data_pipeline/acquisition/downloader_sample.py` | Reusable single-symbol download function + RELIANCE 5-year demo | Standalone utility; not used by the main downloader |
| `data_pipeline/Research/` | Universe sampling methodology and data-source notes (documents, plus the original sampling script) | Research notes; `sampling.py` is the historical one-off sampler, not part of the rebuild path |
| `data_pipeline/validation/schema_checks.py` | Contract 1 schema checks | **Stub only** — `check_schema()` raises `NotImplementedError` |
| `config/data.yaml` (repo root) | Recorded pipeline settings (universe, dates, source, adjustment basis, paths) | Documentation of intent; the downloader currently hard-codes equivalent settings in Python instead of loading this file |

## Inputs and outputs

Inputs:

- `data/raw/companies.csv` — tracked 50-symbol universe (`Company Name, Industry, Symbol, Series, ISIN Code`; all Series `EQ`).
- `config/data.yaml` — settings record (not consumed by code yet, see Limitations).

Outputs (all local and git-ignored; rebuild with the command below):

- `data/raw/Historical/{SYMBOL}.csv` — per-symbol parsed daily rows written by the downloader.
- `data/processed/prices.csv` — Contract 1 file: columns `date,ticker,open,high,low,close,volume`, ISO `YYYY-MM-DD` dates, sorted by ticker then date. Prices are written with `float_format="%.4f"`.
- `data/processed/failed_downloads.csv` — written only when at least one symbol fails.

Planned but **not produced by current code**: `data/processed/reports/quality_report.csv`, `coverage_report.csv`, `acquisition_log.csv` (described in [design_note.md](design_note.md) and [../docs/data_info/data_contract.md](../docs/data_info/data_contract.md)).

## Important files

```text
python/
├── README.md                  # this file
├── design_note.md             # pipeline design (written before code; see its 25 Dec status addendum)
├── VALIDATION.MD              # pointer to canonical root VALIDATION.md
└── data_pipeline/
    ├── Research/              # sampling_methodology.md, data_source.md, sampling.py
    ├── acquisition/           # downloader.py (50-symbol build), downloader_sample.py (single-symbol demo)
    └── validation/            # schema_checks.py (stub)
```

There are no `preprocessing/`, `source_client.py` or `run_pipeline` modules in this tree, despite earlier design-note plans for them (`python/tests/` holds backtester/strategy tests only).

## Dependencies and prerequisites

- Python 3.11+, `pandas`, `yfinance`. There is no pinned `requirements.txt`; versions used in the 25 Dec 2026 audit run were pandas 3.1.2 and yfinance 1.9.0 on Python 3.15.2.
- `data/raw/companies.csv` must exist (tracked). Internet access to Yahoo Finance is required for a rebuild.

## Build/run and test

From the repository root:

```bash
pip install pandas yfinance
python python/data_pipeline/acquisition/downloader.py
```

Observed 25 Dec 2026 (audit run): exit 0, `Total records: 61997`, `Companies downloaded: 50`, dates 2021-12-20 to 2026-12-24, `Failed: 0`. Generated files were removed after the audit; a fresh clone must rerun the command. Backtester/strategy tests (stdlib-only) live in `python/tests/`; run `python -m pytest python -q` from the repo root. Importing `downloader.py` executes the download (top-level script code) — do not import it as a library.

Troubleshooting: `FileNotFoundError` for `companies.csv` means the command was not run from the expected layout (paths resolve from the script location, so run the file path as above). Empty downloads are reported per symbol and listed in `failed_downloads.csv` if any occur.

## Current implementation status

| Functionality | Status | Evidence |
|---|---|---|
| 50-symbol EQ universe file | Implemented (tracked) | Inspected 25 Dec 2026: 50 rows, 50 unique symbols, all `EQ` |
| 50-symbol download + Contract 1 export | Implemented | Audit rebuild 25 Dec 2026 (above); format checks in [../VALIDATION.md](../VALIDATION.md) |
| Config-driven settings | Not implemented (file records intent only) | Downloader hard-codes `START_DATE="2021-12-19"`, `END_DATE=None`, 1 s pause |
| Guide §9 checks + quality/coverage/acquisition reports | Not implemented | `schema_checks.py` stub raises `NotImplementedError` (verified 25 Dec 2026); other check modules do not exist |
| Split/bonus adjustment by this codebase | Relies on source adjustment | `auto_adjust=False, actions=False`; basis recorded as split-adjusted/no dividend adjustment. No action log or hand-worked example committed |
| Second-source 20-row spot check | Planned, not run | Design notes only |
| Backtester / strategy | Implemented (branch `feature/backtester-strategy`) | `strategy/main.py` + `backtester/main.py` + `horizon.yaml`; pytest in `python/tests/` (header-only weights, next-open+cost hand calc, R10 missing-close, latest-weights-before-same-open, strategy truncation) |

## Known limitations and unfinished work

- Documentation/code mismatches to resolve: design notes describe a 0.3 s pause, 3 retries, skip-existing behaviour, a `User-Agent` chart-API client and `config/data.yaml`-driven settings; current code sleeps 1.0 s, has no retries or skip logic, uses `yfinance` defaults, and fixes `END_DATE=None` (downloads to latest) rather than the config window ending 2026-12-18.
- `sampling.py` reads a hard-coded Windows path (`C:\Users\Sudarshan\Downloads\ind_nifty500list.csv`) and writes a different output path than its methodology note states; it is a historical one-off, not the reproducible rebuild path. The tracked rebuild input is `data/raw/companies.csv`.
- Raw per-symbol files written by the downloader are parsed/renamed CSVs, not untouched provider responses, and are overwritten on rerun (no skip-existing). Treat `data/raw/Historical/` as rebuildable cache, not an immutable raw archive, until the planned acquisition log exists.
- Survivorship bias: the universe comes from today's NIFTY 500 list; delisted/failed stocks are absent by construction.
- Decisions DEC-001…DEC-008 in [../docs/data_info/decisions.md](../docs/data_info/decisions.md) are still marked `proposed`.

## Status note — 30 December 2026

The current tree also contains `strategy/main.py`, `backtester/main.py`, and
their tests. Those entrypoints are separate from the acquisition pipeline and
are configured in `horizon.yaml`. The latest-main audit compiled these modules;
pytest was unavailable in that local environment. The hosted workflow installs
pytest on its Ubuntu runner. Merged PR #17 adds `bots/main.py` and
`bots/README.md`; its builder-reported fake-simulator checks are not independent
validation, and no live C++ engine test is recorded. The data pipeline does not
provide a Python-to-C++ exchange client or session runner.

The backtester source uses floating-point share quantities when targeting
weights. It applies a cost rate to both buy and sell notional and uses next
trading-day open execution, but it does not enforce whole-share sizing or a
non-negative cash constraint. These Week 1 requirements remain `Not Verified`
or incomplete rather than being inferred from the presence of tests.
