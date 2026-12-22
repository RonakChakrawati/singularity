# Data Pipeline (Member 1)

This folder holds the NSE daily price pipeline for the Singularity / Genesis 2.0 project.

## Purpose

Turn raw daily price files into one clean, checked file: `data/processed/prices.csv`.
The file follows Contract 1 in `docs/data_info/data_contract.md`.

## Inputs

- `data/raw/companies.csv`: approved 50-company NSE universe (tracked). Columns: Company Name, Industry, Symbol, Series, ISIN Code.
- Raw downloaded price files stay local in `data/raw/Historical/` and are rebuilt by the downloader; they are not committed.
- `config/data.yaml`: all settings (universe, dates, source, adjustment, paths).

## Outputs

- `data/processed/prices.csv`: clean daily data, Contract 1 format.
- `data/processed/reports/quality_report.csv`: one row for each failed check.
- `data/processed/reports/coverage_report.csv`: per symbol: first date, last date, row count, gap count.
- `data/processed/reports/acquisition_log.csv`: per symbol: source, retrieval time, status.

## Folder map

| Folder | Work |
|---|---|
| `research/` | Why this universe, which source, how we sample and adjust |
| `acquisition/` | Download raw files, skip existing files, retry, log |
| `preprocessing/` | Parse, normalise, adjust corporate actions, clean |
| `validation/` | Schema, price, duplicate and date checks; quality report |
| `tests/` | pytest tests for the pipeline |
| `../../tests/` | Project-level tests, fixtures and integration tests |

## How to run (from repo root)

```bash
pip install pandas yfinance
python python/data_pipeline/acquisition/downloader.py
```

This downloads daily OHLCV for the 50 symbols in `data/raw/companies.csv`, writes local files under `data/raw/Historical/`, and builds `data/processed/prices.csv` in Contract 1 format (ISO dates, sorted by ticker then date). Raw downloads and generated outputs stay local and are ignored by Git.

Planned for later days (not implemented yet):

```bash
python -m python.data_pipeline.run_pipeline        # placeholder; added on Day 4
pytest python/data_pipeline/tests -q
```

## Status

| Day | State |
|---|---|
| Day 1 | Universe selected, sample file saved, source noted |
| Day 2 | Design note, sampling note, data source note written |
| Day 3 | Schema and Contract 1 written; `validation/schema_checks.py` is a stub |
| Day 4+ | Downloader for Contract 1 `prices.csv`; parser, checks and reports pending |

## Limits

- The organiser's Git + Data Guide is supplied in `PDFS/Singularity_Git_and_Data_Guide.pdf`; source choice remains subject to team/organiser confirmation.
- The universe uses today's NSE 500 list. This has survivorship bias: failed or delisted stocks are not in it.
- Yahoo Finance price history is a public free source. Check its terms before heavy use.
