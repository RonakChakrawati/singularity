# Data Source Note (Member 1)

Date: 19 December 2026.

## Source we use now

| Item | Value |
|---|---|
| Provider | Yahoo Finance |
| Access | Public chart API, endpoint `https://query1.finance.yahoo.com/v8/finance/chart/{SYMBOL}.NS` |
| Symbol form | NSE symbol + `.NS` (for example `RELIANCE.NS`) |
| Interval | Daily (`interval=1d`) |
| Settings | `period1` = 19 Dec 2021, `period2` = 19 Dec 2026, UTC |
| Raw output | Local CSV under `data/raw/Historical/{SYMBOL}.csv`, rebuilt by the downloader (not committed) |
| Retrieval date | 19 December 2026 |
| Pause between calls | 0.3 seconds |
| Identification | `User-Agent: Mozilla/5.0` header |

## Sample file

The sample CSV from the provider uses:

`date, ticker, open, high, low, close, volume`

It shows that the provider gives:
- Date as `YYYY-MM-DD`.
- Prices with two decimal places or more.
- Volume as a whole number.
- A separate `Adj Close` column.

## Columns in the raw JSON

The chart response has `timestamp[]` (UTC seconds) and three parallel arrays: `indicators.quote[0]` with `open, high, low, close, volume`, and `indicators.adjclose[0].adjclose` if present. Rows with a null close are dropped in parsing.

## Adjustment convention

- Yahoo Finance **closes are split-adjusted** and **volume is split-adjusted** (multiplied by the split factor). Prices are **not** dividend-adjusted in the `close` column.
- Our file uses the split-adjusted `close` (not `adjclose`). Basis label in the data: `split_adjusted_no_dividend_adjustment`.
- Rule for unadjusted sources (bhavcopy) and for logged events: divide prices before the event date by the factor; multiply volume by the factor. Because the primary source is already split-adjusted, we do not apply the factor a second time.

## What we checked on this source (19 December 2026)

- All 50 symbols in `data/raw/companies.csv` return data.
- Each symbol has history before 19 December 2021. The oldest go back to 1995.
- For 19 December 2021 to 19 December 2026, each symbol has about 1,236 daily closes, from 20 December 2021 to 18 December 2026, with a largest gap of 5 days.
- FORCEMOT failed this check (63-day gap, 6 December 2023 to 7 February 2024). It was replaced by EICHERMOT, which passes (1,236 rows, max gap 5 days, history from 31 December 1995).

## Second source (for spot checks)

Plan for Day 9: compare 20 random rows against NSE historical data (bhavcopy) for the same symbol and date. Compare close and volume. Use the factor rule above to explain splits or bonuses.

## Terms and limits

- The organiser's Git + Data Guide is supplied in `PDFS/Singularity_Git_and_Data_Guide.pdf`; source choice remains subject to team/organiser confirmation.
- Yahoo Finance is a free public source. Do not send many requests at the same time. Respect its terms of use.
- Timestamps are UTC. India trades in IST (UTC+5:30). A UTC date of the daily bar matches the IST trading date for this API; confirm on the first parsed rows.
- Prices from a free source can have late corrections or missing sessions. Every gap and odd row must appear in the quality report.

---

## Addendum (25 December 2026, documentation audit)

The table above records the source plan as assessed on 19 December 2026. Current code (`python/data_pipeline/acquisition/downloader.py`) differs in these particulars, verified by inspection and a rebuild run on 25 Dec 2026:

- Access is via `yfinance` `Ticker(...).history(start="2021-12-19", end=None, interval="1d", auto_adjust=False, actions=False)`; there is no hand-set `User-Agent` header in repository code, and no fixed `period2` (downloads run to the latest available date).
- Pause between symbols is 1.0 s (not 0.3 s); there are no retries and no skip-existing logic.
- Audit rebuild observed: 61,997 rows, 50/50 symbols succeeded, 2021-12-20 to 2026-12-24. Generated files are git-ignored and were removed after the audit run.
- The planned Day 9 second-source comparison (20 random rows vs NSE bhavcopy) has not been run; no comparison log is committed.
