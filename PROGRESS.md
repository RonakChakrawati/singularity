# Progress

Status record against `PDFS/dayByDayTasks.pdf` (28-day plan), `PDFS/Singularity_Final_Team_Handbook.pdf`, and the organiser guides in `PDFS/`. Dates are IST (UTC+05:30). Commit dates do not prove when work began or finished. Builder-run local checks are not independent validation.

**Last updated:** 2026-12-22 IST
**Baseline:** `origin/main` `ca7e22e` (PR #8 `d40c796` merged; PR #11 `34086ea` cleanup merged)

## A. Overall status

`Partially Complete` — plan Days 1–7 C++ slice and merged Python data acquisition exist; Week 0 and Week 1 organiser gates are not fully met.

| Gate (Git + Data Guide §11) | Status | Evidence / gap |
|---|---|---|
| One shared repo, 3 collaborators | Done | `RonakChakrawati`, `gangesh3`, `Sudarshan-code-lab` |
| `main` ruleset: PR + one approval + no force push | Partial | PR, `deletion`, `non_fast_forward` active; `required_approving_review_count: 0`, no required CI check |
| CODEOWNERS + PR template | Done in this PR | `.github/CODEOWNERS`, `.github/pull_request_template.md`; need extension to `/data/`, `/config/`, `/docs/data_info/` |
| `.gitignore` before data | Partial (historically failed) | PR #8 committed 54 bulk artifacts; PR #11 untracked them; `.gitignore` now ignores raw downloads/generated outputs |
| One merged PR from every member | **Not met** | Member 1 (#5, #8), Member 2 (#2, #3, #7, #9), **Member 3: 0 commits / 0 PRs** |
| 50+ NSE stocks, Contract 1 `prices.csv` | Partial | 50 EQ symbols, 61,797 rows, 2021-12-20 → 2026-12-18 in PR #8; now local-only per PR #11; rebuild/quality logs missing |
| Splits/bonuses adjusted, one worked by hand | Not met | yfinance split-adjusted source; no adjustment log or hand-worked example |
| Guide §9 checks run and logged | Not met | `schema_checks.py` stub; no quality/coverage/acquisition logs |
| Validator's signed `VALIDATION.md` entry | Not met | Builder-run checks only; no independent sign-off on `main` |

## B. Member progress

| Member | Work merged on `main` | Status |
|---|---|---|
| Member 1 (`@Sudarshan-code-lab`) | PR #5 universe sampling; PR #8 `config/data.yaml`, `docs/data_info/`, `python/data_pipeline/` (60+ files after PR #11 cleanup) | `Partially Complete` — data acquisition partly implemented, checks/evidence incomplete |
| Member 2 (`@RonakChakrawati`) | PR #2/#3 docs, PR #7 core types/CMake, PR #9 Day 5 `OrderBook`; this PR adds Day 6 cancel/FIFO inspection and Day 7 checks | `Partially Complete` — resting book + cancel work; matching/execution reports/test framework pending |
| Member 3 (`@gangesh3`) | None | `Not Verified` — no commits or PRs; hard Week 0 gap |

## C. 28-day plan status

| Day | Requirement | Status | Evidence |
|---|---|---|---|
| 1–2 | Repo, roles, C++/CMake skeleton, design outline, repo controls | Partial | `610cc87`, `7e1e616`, `b91f66c`, `7ce2eac` (PR #2/#3/#7); Member 3 absent; approval rule not yet enforced |
| 3 | Design notes, architecture + message contract, assigned issues | Partial | `docs/trading_engine/order_book_design.md`; Contract 2 protocol not frozen; no issues |
| 4 | Core types/CMake target; downloader; JSON Lines prototype | Partial | `7ce2eac` (PR #7); PR #8 downloader; Member 3 prototype missing |
| 5 | Resting insertion, best bid/ask; parser; session loop/noise trader | Partial | `742c5a3` (PR #9); PR #8 parser draft; Member 3 missing |
| 6 | FIFO queues, cancellation by ID; data checks; parser errors; independent validation | Partial | This PR: `cancel_order`, `get_order_ids`; Guide §9 checks and independent validation missing |
| 7 | Hand-worked tests; quality report; Python→C++ demo; Week 1 gate | Partial | This PR adds Day 7 assertion checks; quality report, integration demo, `week1` tag and Progress PDF missing |
| 8–28 | Matching, bot, backtester, experiments, paper trading, demo | Pending | Not implemented |

## D. Day-by-day records (Days 1–7)

### Days 1–2 — Repo and scaffold

- `610cc87` initialized the shared repo; `7e1e616` recorded roles and validation ring; `b91f66c` added the C++ scaffold; `7ce2eac` (PR #7, `d072347`) added `Side`, `OrderStatus`, `Order` and the CMake `exchange` target.
- Collaborators: `RonakChakrawati`, `gangesh3`, `Sudarshan-code-lab`. Member 3 made no branch-based contribution.
- `.github/CODEOWNERS` and `.github/pull_request_template.md` arrive in this PR; `main` ruleset approval requirement still needs to be set.

### Days 3–4 — Design and core types

- `docs/trading_engine/order_book_design.md` documents ordered price levels, `std::deque` FIFO insertion, integer ticks, planned order-ID index and rejected alternatives.
- `cpp/include/exchange/types.hpp` uses `int`; the handbook sketch recommends `int64_t`. `OrderStatus` lacks `ACCEPTED`/`REJECTED`.
- Member 1 Contract 1 configuration/docs landed via PR #8; Member 3 JSON Lines prototype missing.

### Day 5 — Resting order book (`742c5a3`, PR #9)

- `OrderBook` with `std::map<int, std::deque<Order>> asks`, `std::map<int, std::deque<Order>, std::greater<int>> bids`, `add_order()`, `best_bids()`, `best_asks()`, and `assert` smoke tests in `main.cpp`.

### Day 6 — Cancellation and FIFO inspection (this PR)

- `cancel_order(int order_id)` removes an order across BUY/SELL levels, erases empty price levels and preserves FIFO order; `get_order_ids(Side, int)` exposes level FIFO order. Lookup is a linear scan (no ID index yet); `OrderStatus` is not transitioned.

### Day 7 — Hand-worked checks (this PR)

- Extended `cpp/src/main.cpp` with SELL-side FIFO order, FIFO preservation after middle SELL cancellation, cross-level cancellation isolation, and repeated cancellation returning `false`.
- Builder-run on 2026-12-22 IST: `cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/exchange` → `[100%] Built target exchange`, `All Day 5, Day 6 and Day 7 tests passed!`. Independent validation: not performed.

## E. Validation summary

| Component | Built by | Validated by | Result |
|---|---|---|---|
| C++ exchange core | Member 2 | Member 3 | `Not Verified` (builder-run assertions only) |
| NSE data pipeline | Member 1 | Member 2 | `Not Verified` (PR #11 documents observed cleanup only; no clean rebuild/§9 logs) |
| Bot / integration | Member 3 | Member 1 | `Not Verified` (no files) |

## F. Blockers and next actions

1. Extend `CODEOWNERS`, enforce `main` approval + code-owner review + required CI, restrict merges to merge commits.
2. Member 3's first merged PR (hard Week 0 gate).
3. Implement Guide §9 checks and logs, align downloader to `config/data.yaml`, document decisions, run clean rebuild, obtain independent sign-off.
4. Freeze Contract 2 with Member 3, replace `assert` checks with a C++/CTest framework, implement full matching and order lifecycle, create `week1` tag and Progress PDF.
