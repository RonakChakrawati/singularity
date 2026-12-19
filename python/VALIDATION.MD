# Data Pipeline Validation Log (Member 1)

Each row is a check we ran, with the command, result, date and sign-off.
Later PRs are validated by an independent team member.

| Date | Check | Command or method | Result | Sign-off |
|---|---|---|---|---|
| 2026-12-19 | Universe row count | read `data/raw/universe_50.csv` | Pass: 50 rows, 50 unique symbols, header has 5 columns | Member 1 |
| 2026-12-19 | Series and index membership | compare symbols with the NSE 500 list (`ind_nifty500list.csv`, Dec 2026) | Pass: all 50 symbols in NSE 500, all Series = EQ | Member 1 |
| 2026-12-19 | Sector match for each swap | compare `Industry` of old and new row | Pass: all 12 swaps keep the same Industry label | Member 1 |
| 2026-12-19 | 5-year history, Yahoo Finance chart API (`range=max`) | first history date per symbol | Pass: all 50 start before 19 Dec 2021 | Member 1 |
| 2026-12-19 | Daily coverage, 19 Dec 2021 to 19 Dec 2026, interval 1d | count rows and gaps per symbol | Pass after swap: all 50 have daily rows from 2021-12-20 to 2026-12-18, max gap 5 days | Member 1 |
| 2026-12-19 | FORCEMOT gap | same check | Fail: 63-day gap 2023-12-06 to 2024-02-07. Replaced with EICHERMOT | Member 1 |
| 2026-12-19 | EICHERMOT history | chart API `range=max` and `interval=1d` | Pass: history from 1995-12-31; 1,236 rows from 2021-12-20 to 2026-12-18; max gap 5 days | Member 1 |

## Notes

- The checks above cover the universe list and the source data on the sample and daily range. They do not cover the pipeline code. The pipeline code comes on Day 4-7.
- The NSE 500 list is current (December 2026). Past index membership is not checked.
- A second-source spot check (20 random rows against NSE bhavcopy) is planned for Day 9. It is not done yet.

## Pending for Week 1 (Day 4-7)

| Check | Day |
|---|---|
| Downloader skips existing files, retries failures, logs status | Day 4 |
| Parser handles old and new CSV headers; keeps EQ only | Day 5 |
| Positive prices, non-negative volume, OHLC relations, unique ticker-date, trading dates and gaps | Day 6 |
| Sample pipeline run produces coverage and quality reports; raw data rebuild is repeatable | Day 7 |
