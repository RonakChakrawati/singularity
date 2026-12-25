# Decisions Log

Short record of team choices. Add new choices at the bottom. Do not delete old ones.
Status values: `proposed`, `agreed`, `replaced`.

| ID | Date | Owner | Decision | Reason | Status |
|---|---|---|---|---|---|
| DEC-001 | 2026-12-19 | Member 1 | Universe = 50 companies from the organiser list, with 12 same-sector swaps | 11 companies listed after 19 Dec 2021 and cannot give 5 years of data; FORCEMOT has a 63-day data gap | proposed |
| DEC-002 | 2026-12-19 | Member 1 | Primary source = Yahoo Finance chart API; second source = NSE bhavcopy for a 20-row spot check | Public, daily OHLCV, split-adjusted, one file per symbol | proposed |
| DEC-003 | 2026-12-19 | Member 1 | Date window = 2021-12-20 to 2026-12-18; listing cutoff = 19 Dec 2021 | 5 years back from the project date 19 Dec 2026 | proposed |
| DEC-004 | 2026-12-19 | Member 1 | One-to-one same-Industry swap for each removed company | Keeps 50 rows and keeps sector weights close to the original list | proposed |
| DEC-005 | 2026-12-19 | Member 1 | Replace FORCEMOT with EICHERMOT (Automobile and Auto Components) | FORCEMOT data gap 6 Dec 2023 to 7 Feb 2024; NSE full listing only from 14 Feb 2024; EICHERMOT is the closest same-sector peer with a long history | proposed |
| DEC-006 | 2026-12-19 | Member 1 | Contract 1 columns = `date,ticker,open,high,low,close,volume`, sorted by ticker then date, ISO dates | Matches the data rules in the plan and the handbook schema | proposed |
| DEC-007 | 2026-12-19 | Member 1 | Price basis = split-adjusted, no dividend adjustment; for unadjusted sources divide pre-event prices by the factor and multiply volume by the factor | Consistent treatment of splits and bonuses; source already adjusts splits | proposed |
| DEC-008 | 2026-12-19 | Member 1 | Keep EQ series only; drop other series during parsing | Plan rule: EQ series only | proposed |
| DEC-009 | 2026-12-22 | Member 2 | Raw downloads and generated outputs (incl. `data/processed/prices.csv`) stay local and untracked; rebuild via the documented downloader command; only `data/raw/companies.csv` is tracked under `data/` | PR #8 committed 54 bulk/generated artifacts; Git + Data Guide requires raw downloads out of Git and rebuildable | agreed (implemented in PR #11 `34086ea`) |

## Notes on each decision

- **DEC-001.** Full swap table: see `python/data_pipeline/research/sampling_methodology.md`. Approved final universe is tracked at `data/raw/companies.csv`; raw source lists/downloads remain local and are not committed.
- **DEC-002.** If the organiser's Git + Data Guide names a different source, DEC-002 is replaced. The parser and Contract 1 stay the same.
- **DEC-005.** Backups considered: MOTHERSON, BHARATFORG, MARUTI. EICHERMOT was chosen first.
- **DEC-007.** Dividend adjustment is out of scope for now. Record this limit in the research note. Member 3 must use the same price convention for the market-making session data.

- **DEC-009.** Implemented by PR #11: `.gitignore` ignores `data/raw/*` (except `companies.csv`) and `data/processed/*` (except `.gitkeep`). Earlier PR #8 blobs remain in git history; only the current tree is clean. Note the Git + Data Guide (§8) also says "commit the clean table if it's a few MB" — the team chose rebuild-locally instead; this decision records that choice for the organiser checkpoint and should be confirmed by Member 1.
- **Status note (25 Dec 2026):** DEC-001…DEC-008 remain `proposed` in this log. No record in the repository marks them agreed; Member 1 confirmation is pending. Do not cite them as team-agreed until updated here.
