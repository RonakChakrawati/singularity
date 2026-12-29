# Data Pipeline Design Note (Member 1)

Status: draft for Week 1, written before code.
Date: 19 December 2026.

## 1. Goal

Give the team one repeatable command that builds `data/processed/prices.csv` from raw files.
The data must cover at least 50 NSE stocks, use EQ series only, use ISO dates, and pass the checks on the Day 6 list.

## 2. Inputs and outputs

Inputs:
- `data/raw/companies.csv`: approved 50-company NSE universe (tracked).
- `data/raw/Historical/{SYMBOL}.csv`: raw/local downloaded price files, one per symbol, rebuilt by the downloader and not committed.
- `config/data.yaml`: settings.

Outputs:
- `data/processed/prices.csv`: Contract 1 file.
- `data/processed/reports/quality_report.csv`, `coverage_report.csv`, `acquisition_log.csv`.

## 3. Universe

We start from the organiser NIFTY 500 list (kept locally, not committed).
We replace 12 companies that fail one of our rules (see `research/sampling_methodology.md`).
Result: `data/raw/companies.csv`, still 50 rows, all NSE 500, all series EQ, all with more than 5 years of daily data.

Normalise symbol and date. Keep the source identifier. Do not guess missing ISINs.

## 4. Pipeline steps

1. **Acquire** (`acquisition/downloader.py`, `source_client.py`):
   - Get daily OHLCV and split events from Yahoo Finance chart API for `{SYMBOL}.NS`.
   - Save the downloaded daily rows under `data/raw/Historical/{SYMBOL}.csv` locally (not committed).
   - Skip a symbol if the file already exists. Retry a failed call 3 times. Pause 0.3 s between calls.
   - Write one line per attempt to the acquisition log: symbol, file, URL, UTC time, status, error.

2. **Parse** (`preprocessing/parser.py`):
   - Read the local raw CSV(s) under `data/raw/Historical/` and the tracked sample/headers where needed.
   - Drop timestamps with no close. Return plain rows with source fields.

3. **Normalise** (`preprocessing/normalizer.py`):
   - Symbol: upper case, trim spaces. Keep as is (for example `EICHERMOT`, `360ONE`, `JBM-AUTO` stays `JBM-AUTO`).
   - Date: `YYYY-MM-DD` in UTC.
   - Numbers: float for open/high/low/close, int for volume.
   - Output keys in Contract 1 order: `date, ticker, open, high, low, close, volume`.

4. **Corporate actions** (`preprocessing/corporate_actions.py`):
   - Rule: before the event date, divide prices by the factor and multiply volume by the factor.
   - Yahoo gives split-adjusted prices and volume already. So the default actions file is empty and no factor is applied twice.
   - If we later use an unadjusted source (NSE bhavcopy), we load splits/bonuses into `config/corporate_actions.csv` and apply them. Each action is logged with date, symbol, kind and factor.

5. **Clean** (`preprocessing/cleaner.py`):
   - Drop a row only for a hard fault: missing price, price <= 0, negative volume.
   - Remove duplicate `(ticker, date)` rows and keep the last one. Log every removed row.
   - Never delete a row silently.

6. **Validate** (`validation/`):
   - `schema_checks.py`: columns present, types, ISO date, sorted order.
   - `price_checks.py`: open/high/low/close > 0, high >= low, high >= open and close, low <= open and close, volume >= 0.
   - `duplicate_checks.py`: no duplicate `(ticker, date)`.
   - `date_checks.py`: dates inside the window; flag a gap longer than 7 calendar days; flag a missing symbol.
   - `quality_report.py`: write `quality_report.csv` (one row per failed check) and `coverage_report.csv` (one row per symbol).

7. **Export**: write `data/processed/prices.csv`, sorted by `ticker` then `date`.

## 5. Schema

Canonical price row: `date, ticker, open, high, low, close, volume`.
Full rule set: `docs/data_info/data_contract.md` (Contract 1).

## 6. Error handling

- A failed download does not stop the run. The symbol gets status `failed` in the log, and the run reports it at the end.
- A validation failure is a report row, not a crash. A hard schema failure stops the run.
- Raw files are never edited. A rebuild only reads them again.

## 7. Rejected alternatives

- **NSE bhavcopy as primary source.** It gives unadjusted prices for all stocks in one file per day. But it needs one request per trading day (about 1,230 files) and the NSE site blocks some clients. We keep it as the second source for a 20-row spot check.
- **Storing data in SQLite now.** CSV is enough for 50 symbols x about 1,236 days (about 62,000 rows). Add SQLite only if query speed becomes a real problem.
- **Keeping the 11 new listings.** OLAELEC, DOMS, PREMIERENE, ACMESOLAR, SAILIFE, CPPLUS, RUBICON, LENSKART, CLEANMAX, VAML and JSWINFRA came to the market after 19 December 2021. They cannot give 5 years of daily data.
- **Keeping FORCEMOT.** It had a 63-day gap in daily data (6 Dec 2023 to 7 Feb 2024) because it traded on NSE only in the "permit to trade" category until 14 February 2024. We replaced it with EICHERMOT.

## 8. Open questions for the team

- Do we also adjust for dividends? Current choice: no. We record the price as split-adjusted and keep dividends out. Member 3 must use the same rule for the market-making price levels.
- Where do reports live: `data/processed/reports/` (current plan) or `reports/`? Decide on Day 2 with the team.

## 9. Status addendum (25 December 2026)

This note was written before the code (19 December 2026) and is preserved as the design record. Implementation diverged from it in the following recorded ways; see [README.md](README.md) and [VALIDATION.MD](VALIDATION.MD) for the current state:

- §4.1 Acquire: `acquisition/downloader.py` exists and downloads via `yfinance` with a 1.0 s pause. There is no `source_client.py`, no skip-existing behaviour, no retries, and no acquisition log. Settings are hard-coded in the script (`START_DATE="2021-12-19"`, `END_DATE=None`), not loaded from `config/data.yaml`.
- §4.2–4.5 Parse/Normalise/Corporate actions/Clean: no `preprocessing/` package exists. Parsing, renaming, ISO formatting and sorting happen inline in `downloader.py` (plus equivalent logic in `downloader_sample.py`). Corporate-action handling remains "source already split-adjusted; do not double-apply", with no actions file or event log.
- §4.6 Validate: only the `schema_checks.py` stub exists and raises `NotImplementedError`. `price_checks.py`, `duplicate_checks.py`, `date_checks.py` and `quality_report.py` do not exist; no quality/coverage reports are generated.
- §4.7 Export: implemented — combined file sorted by ticker then date in Contract 1 columns, observed 25 Dec 2026 (61,997 rows).
- §8 open questions: dividend basis recorded as no dividend adjustment (DEC-007, still `proposed`); report location (`data/processed/reports/`) recorded in the data contract but not implemented.

## 10. Remote-state clarification (30 December 2026)

This design note remains a historical pre-coding design record. The current
reconciliation branch is based on `origin/main` at `77b2cda`, which includes the
Member 3 bot component and does not replace this pipeline design. The pipeline's missing §9 validators, quality reports,
adjustment example and second-source comparison remain unverified. The
strategy and backtester are separate root-level components and are not proof
that this acquisition pipeline has been independently validated.
