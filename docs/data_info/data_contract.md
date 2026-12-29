# Data Contract

Shared file formats for the team. Owned by Member 1. Agreed before parallel work.

## Contract 1: `data/processed/prices.csv`

This is the price file that the backtester, the strategy, the analytics code and the market-making side read.
One row for each stock and trading day.

### Columns (in this order)

| Column | Type | Rule |
|---|---|---|
| `date` | date | ISO-8601 text, `YYYY-MM-DD`, India trading date |
| `ticker` | text | NSE symbol, upper case, as in `data/raw/companies.csv` (for example `EICHERMOT`, `360ONE`, `JBM-AUTO`) |
| `open` | number | Positive price in INR |
| `high` | number | Positive; `high >= open`, `high >= close`, `high >= low` |
| `low` | number | Positive; `low <= open`, `low <= close`, `low <= high` |
| `close` | number | Positive price in INR |
| `volume` | integer | Non-negative number of shares |

### Rules

1. **Header row**: exactly `date,ticker,open,high,low,close,volume`.
2. **One row per stock per day.** No duplicate `(ticker, date)` pair.
3. **Order**: sorted by `ticker` (A to Z), then by `date` (old to new).
4. **Universe**: only the 50 symbols in `data/raw/companies.csv`. Series EQ only.
5. **Dates**: from 2021-12-20 to 2026-12-18. Dates are ISO text. No Excel dates.
6. **Number format**: dot as decimal mark. No currency symbol, no thousands separator. Volume has no decimal part.
7. **Price basis**: split-adjusted, not dividend-adjusted (`split_adjusted_no_dividend_adjustment`). For unadjusted sources, prices before the event date are divided by the factor and volume is multiplied by the factor.
8. **Missing days**: a missing trading day is left out, not filled. It is listed in the quality report. Gaps longer than 7 calendar days are flagged.
9. **Encoding**: UTF-8. Line end: `\n`. Comma separator, quoted fields only when needed.
10. **No silent edits.** Raw files in `data/raw/` stay unchanged. Every row dropped by cleaning goes to the quality report.

### Example rows

```csv
date,ticker,open,high,low,close,volume
2021-12-20,360ONE,485.00,488.90,478.10,481.25,412607
2021-12-20,ABB,2150.00,2174.50,2121.00,2158.35,90512
2021-12-20,EICHERMOT,2520.00,2549.00,2498.00,2528.15,349120
```

(Values above show the format only. Real values come from the generated file.)

### Provenance (kept next to the file, in reports)

| Item | Location |
|---|---|
| Raw files, unchanged | `data/raw/Historical/{SYMBOL}.csv` (local only, rebuilt by downloader) |
| Download log: symbol, URL, UTC time, status | `data/processed/reports/acquisition_log.csv` |
| Quality report: failed checks and dropped rows | `data/processed/reports/quality_report.csv` |
| Coverage report: per symbol first date, last date, rows, gaps | `data/processed/reports/coverage_report.csv` |
| Settings used | `config/data.yaml` |

### Validation rules for Contract 1 (checked by `validation/`)

| Check | File |
|---|---|
| Header and column order, type rules, ISO date | `schema_checks.py` |
| Positive prices, OHLC relations, non-negative volume | `price_checks.py` |
| No duplicate ticker-date rows | `duplicate_checks.py` |
| Date range, missing symbols, gaps > 7 days | `date_checks.py` |
| Report files | `quality_report.py` |

## Raw file formats (input, not a team contract)

- Raw JSON: Yahoo Finance chart API response. Fields: `timestamp[]`, `indicators.quote[0].{open,high,low,close,volume}`, optional `indicators.adjclose[0].adjclose`.
- Organiser list CSV: `Company Name,Industry,Symbol,Series,ISIN Code`.

## Open item

The organiser's Git + Data Guide is supplied in `PDFS/Singularity_Git_and_Data_Guide.pdf`; the team handbook and day-by-day plan are in `PDFS/`. If those documents conflict with this contract, update the contract first, then the code.

## Implementation status (25 December 2026)

The format rules above were observed in an audit rebuild on 25 Dec 2026 (61,997 rows, 50 symbols, 2021-12-20 to 2026-12-24; exact Contract 1 header, ISO dates, ticker/date ordering, no duplicate ticker-date rows, no OHLC/positivity violations — see `VALIDATION.md` Python section). The `validation/` modules and the three report files in the Provenance/Validation tables are **planned, not yet implemented**: `schema_checks.py` is a stub raising `NotImplementedError`, and the other check modules do not exist. Flags from the audit (Saturday session 2025-02-01, three symbols one row short, 11 moves beyond ±20%) are not yet recorded in any committed quality report. Treat the Provenance table as the target design until those modules land.

## Integration boundary note — 29 December 2026

The Contract 1 table is the intended input for the strategy and backtester.
The C++ exchange does not read this file at runtime. The bot is a separate
Contract 2 TCP client; no session runner or Python-to-C++ adapter is tracked.

## Remote-state clarification (30 December 2026)

Merged PR #17 adds `bots/` to the current tree. The Contract 1 pipeline still
has no committed §9 quality reports, corporate-action log or second-source
comparison. The Contract 1 table remains the format target; the 25 December
row-count evidence is an audit observation, not independent validation of the
data contract.
