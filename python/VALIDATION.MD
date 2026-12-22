# Data Pipeline Validation Record (Member 1 / Sudarshan-code-lab)

This file records validation evidence for the Python data-pipeline work in PR #8. It follows the Markdown Guide evidence format as closely as possible.

## Scope
- Universe/config/docs/downloader draft work on branch `ui` (PR #8).
- Not validated here: backtester, analytics, bot/simulation, C++ exchange.

## Environment (reported by builder, not independently re-run by validator)
- Date: 2026-12-21 (IST) (record update date)
- Builder: Sudarshan (Member 1)
- Validator: Ronak (Member 2) — `Not Verified` (no independent rerun recorded)
- OS/runtime: not recorded in PR evidence (must be filled when rerun)
- Input source: Yahoo Finance via `yfinance` (`.NS` tickers), local raw files not committed

## Checks / Evidence

| Date | Check | Command / method | Expected | Actual (reported) | Status | Reviewer | Notes / evidence gap |
|---|---|---|---|---|---|---|---|
| 2026-12-19 | Universe row count | Read `data/raw/companies.csv` and count rows/symbols | 50 rows, 50 unique symbols, required columns present | Reported: 50 rows, 50 unique symbols | Not independently verified | Member 1 | No saved command output/log committed |
| 2026-12-19 | Series/index membership | Compare symbols with `ind_nifty500list.csv` (Dec 2026) used locally | All symbols in NIFTY 500 and Series `EQ` | Reported: pass | Not independently verified | Member 1 | Source list/date provenance should be recorded in PR text |
| 2026-12-19 | 5-year history window | Inspect downloaded history range per symbol (`yfinance`) | Coverage from 2021-12-20 to 2026-12-18 (or documented gaps) | Reported: pass after swaps; FORCEMOT gap found and replaced by EICHERMOT | Not independently verified | Member 1 | Raw downloads/logs not committed; rerun required |
| 2026-12-21 | Downloader script portability | Code inspection of `python/data_pipeline/acquisition/downloader.py` | No hard-coded machine-specific paths; repo-relative paths | Uses `Path(__file__).resolve().parents[3]` and repo-relative `data/raw`, `data/processed` | Pass (inspection) | Member 2 (inspection only) | Not executed in this audit |
| 2026-12-21 | Contract 1 output format in code | Code inspection of downloader output block | ISO `YYYY-MM-DD`, schema `date,ticker,open,high,low,close,volume`, sorted by ticker then date | Code now formats date as ISO and sorts by `ticker,date` with contract column order | Pass (inspection) | Member 2 (inspection only) | Needs actual run evidence |
| 2026-12-21 | Raw/generated data not committed (PR #8 audit) | `git status` / PR file review | No bulk raw CSVs, no generated `prices.csv`, no `__pycache__` | PR #8 committed 50 raw CSVs, `prices.csv`, `ind_nifty500list.csv`, 2 `.pyc` | Fail | Member 2 | Cleanup applied on 2026-12-22 after merge |
| 2026-12-22 | Post-merge Git cleanup | `git rm -r --cached data/raw/Historical data/processed/prices.csv data/raw/ind_nifty500list.csv python/data_pipeline/acquisition/__pycache__` then `git ls-files` | 0 tracked raw CSVs, 0 tracked `prices.csv`, 0 tracked `.pyc`; `data/raw/companies.csv` + `data/processed/.gitkeep` tracked | Observed: `tracked raw Historical: 0`, `tracked prices.csv: 0`, `tracked pyc: 0`, `tracked ind_nifty500list: 0`, `tracked universe: data/raw/companies.csv`, `tracked gitkeep: data/processed/.gitkeep` | Pass (git index check) | Member 2 | Data blobs remain in earlier PR #8 commits in git history; only the current tree is cleaned |

## Not Run / Pending (required before sign-off)
- Rebuild `prices.csv` locally from clean environment using the one-command instruction in `python/README.md` and capture exact command + output (not executed here: `pandas`/`yfinance` not installed in the cleanup environment).
- Validate schema/duplicates/OHLC/date gaps on generated `prices.csv` and save report/log evidence.
- Independent validator rerun with commit SHA, OS, Python version, and observed output.
- Confirm source terms/rate-limit compliance and document download date/provenance.

## Notes
- Do not mark checks as `Pass` without observed output/evidence.
- Raw downloads and generated datasets should remain local unless the team explicitly approves versioning and documents why.
