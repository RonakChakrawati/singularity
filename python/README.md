# Data Pipeline (Member 1)

This folder holds the NSE daily price pipeline for the Singularity / Genesis 2.0 project.

## Purpose

Turn raw daily price files into one clean, checked file: `data/processed/prices.csv`.
The file follows Contract 1 in `docs/data_contract.md`.

## Inputs

- `data/raw/universe_50.csv`: the 50 NSE 500 companies we use. Columns: Company Name, Industry, Symbol, Series, ISIN Code.
- `data/raw/nifty500_companies.csv`: the first version of the list, kept for provenance.
- `data/raw/reliance_original.csv`: one raw daily file (RELIANCE), kept unchanged. This is the Day 1 sample file.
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

## How to run (from Day 4 onward)

```bash
pip install -r requirements.txt
python -m python.data_pipeline.run_pipeline        # placeholder; added on Day 4
pytest python/data_pipeline/tests -q
```

## Status

| Day | State |
|---|---|
| Day 1 | Universe selected, sample file saved, source noted |
| Day 2 | Design note, sampling note, data source note written |
| Day 3 | Schema and Contract 1 written; `validation/schema_checks.py` is a stub |
| Day 4+ | Downloader, parser, checks and reports |

## Limits

- The organiser's Git + Data Guide was not supplied. Source choice may change if the guide sets other rules.
- The universe uses today's NSE 500 list. This has survivorship bias: failed or delisted stocks are not in it.
- Yahoo Finance price history is a public free source. Check its terms before heavy use.
