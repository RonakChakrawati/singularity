# Singularity — Team Progress

**Genesis 2.0 · Fintech Track · 4-week / 28-day plan**

> Organiser requirement: at every formal checkpoint, produce a **Progress PDF** showing what the team has done so far, who built each component, and who validated each component. No daily Progress PDF or separate daily progress report is required.

**Last updated:** 2026-12-21 (IST)
**Status labels:** `Complete`, `Partially Complete`, `Pending`, `Not Verified`. `Not Verified` means no evidence is recorded in this repository; it does not prove that work did not happen elsewhere. Implementation completion, testing completion and documentation completion are recorded separately in §D.

## A. Project Overview

| Item | Detail |
|---|---|
| Project name | Singularity |
| Team members | Member 1 — Quant Research Engineer (Python); Member 2 — Trading Systems Engineer (C++); Member 3 — Quant Execution Engineer (Python + integration) |
| Project objective | Research/backtesting half (NSE data, strategy, backtester, statistics) and a separate exchange/execution half (limit order book, matching engine, market-making bot, simulated traders, repeatable sessions). The existing 28-day plan is preserved. |
| Current overall status | **Recorded plan days (through Day 6):** see §D. **Member 2 (C++):** Day 1 design outline (`7e1e616`, 17 Dec 2026 IST), Day 2 C++/CMake scaffold (`b91f66c`, 17 Dec 2026 IST), Day 4 core types and buildable target (`7ce2eac`, 19 Dec 2026 IST; merged via PR #7 `d072347`), Day 5 `OrderBook` resting insertion (including FIFO insertion via `std::deque<Order>` and `push_back()`) / best-price snapshot plus smoke tests (`742c5a3`, 21 Dec 2026 IST, `feature/trading-engine`), and Day 6 additions in the local working tree: FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID, empty price-level removal, and FIFO-order preservation after cancellation (uncommitted on top of `d10b31c`, no commit hash or PR yet; user-reported local build/run on 21 Dec 2026 IST produced `[100%] Built target exchange` and `All Day 5 and Day 6 tests passed!`). **Docs/repository hygiene (committed):** `d10b31c` (21 Dec 2026 IST, current `HEAD`) commits the documentation alignment and adds `.github/CODEOWNERS`, `.github/pull_request_template.md` and `.gitignore` hygiene; it adds no C++ behavior. **Member 1:** draft pipeline/universe work exists on unmerged `origin/ui`; not merged into this branch. **Member 3:** no files/commits/PRs found — `Not Verified`; user-reported scheduling constraint is that Member 3 is heavily occupied and may begin contributing after Week 2 (responsibilities unchanged; not treated as failure). **Gaps:** Day 6 changes are uncommitted and not independently validated; Day 7 hand-worked verification, FIFO trade execution/matching, execution reports, formal unit tests, and Member 3 validation are not done; GitHub `main` protection is not verifiable from this clone; no formal checkpoint date is confirmed. |

## B. Team Progress

| Member | Assigned Component | Work Completed | Current Status | Next Task |
|---|---|---|---|---|
| Member 1 | NSE data pipeline, cleaning, corporate actions, backtester, strategy research, analytics | **Merged to `main` via PR #5 (`d97a719`, merged 18 Dec 2026 IST):** stratified universe selection from NIFTY 500 (`python/Research/sampling.py`, `python/Research/sampling_methodology.md`, `python/data/nifty50_sample.csv`): 50 companies, seed 42, all Series `EQ`. **Unmerged draft on `origin/ui` (19 Dec 2026 IST, not on `main`):** `config/data.yaml`, `docs/data_info/data_contract.md`, `docs/data_info/decisions.md`, `python/design_note.md`, `python/VALIDATION.MD`, data source note, raw historical CSVs, `data/processed/prices.csv`, downloader scripts and a schema-check stub. These drafts are not reviewed or independently validated. | `Partially Complete` — base selection merged; further pipeline work unmerged and includes hard-coded Windows paths and committed raw/processed data. | Merge reviewed pipeline work through a PR; fix paths and non-ISO dates; verify Contract 1 on `main`; add source date/provenance and survivorship note. |
| Member 2 | Order model, limit order book, matching engine, order lifecycle, execution reports, C++ tests | **Day 1 (`7e1e616`, 17 Dec 2026 IST):** order fields, lifecycle states (`NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`), transitions and quantity invariant documented. **Day 2 (`b91f66c`, 17 Dec 2026 IST):** C++/CMake scaffold (empty `CMakeLists.txt`, component dirs). **Day 4 (`7ce2eac`, 19 Dec 2026 IST; merged via PR #7 `d072347`):** `Side`, `OrderStatus`, `Order` types, initial `main.cpp`, CMake 3.16/C++17 `exchange` target. **Day 5 (`742c5a3`, 21 Dec 2026 IST, `feature/trading-engine`):** `OrderBook` with bid/ask price-level maps keyed by integer `price_ticks`, `std::deque<Order>` per level with FIFO insertion via `push_back()`, `add_order()`, `best_bids()`/`best_asks()` returning `std::optional<int>`, CMake update and assertion-based smoke tests in `main.cpp`. **Day 6 (local uncommitted working-tree changes on top of `d10b31c`, 21 Dec 2026 IST, no commit/PR yet):** building on the Day 5 `std::deque<Order>`/`push_back()` FIFO insertion, added `OrderBook::get_order_ids(Side, int price_ticks)` for FIFO queue-order inspection, `OrderBook::cancel_order(int order_id)` across BUY and SELL sides, empty price-level removal, and preservation of FIFO ordering after cancellation; extended `main.cpp` assertion checks for BUY/SELL cancellation, nonexistent order IDs, empty sides after cancellation, FIFO order at one price and FIFO preservation after middle-order cancellation. User-reported local build/run on 21 Dec 2026 IST: `cmake --build cpp/build && ./cpp/build/exchange` => `[100%] Built target exchange` / `All Day 5 and Day 6 tests passed!`. No FIFO trade execution/matching, partial fills, execution reports, lifecycle transitions, or order-ID lookup index. **Docs/repository hygiene (`d10b31c`, 21 Dec 2026 IST, current `HEAD`):** commits the README/PROGRESS/VALIDATION alignment with actual git state and adds `.github/CODEOWNERS`, `.github/pull_request_template.md` and `.gitignore` hygiene (documentation only; no C++ behavior change). | `Partially Complete` — Day 5 committed slice plus Day 6 working-tree additions (FIFO queue-order inspection, cancellation by order ID, empty price-level removal and FIFO preservation after cancellation; Day 5 FIFO insertion retained); Day 6 changes are uncommitted and independently unvalidated; testing remains assertion-based checks in `main.cpp` with user-reported local pass only. | Commit Day 6 changes on a branch and open a small PR for independent validation; complete Day 7 hand-worked verification, including the pending SELL-side FIFO ordering, middle SELL-order cancellation preservation, cross-price-level cancellation isolation and repeated-cancellation-returns-false cases; choose/wire a formal C++ test framework. |
| Member 3 | Market-making bot, noise/informed traders, risk controls, session runner, Python–C++ integration | `Not Verified` — no Member 3 commits, files or merged PR are visible in the repository. User-reported scheduling constraint: Member 3 is heavily occupied and may begin contributing after Week 2; this is recorded as availability, not as a failure or reassignment of responsibilities. | `Not Verified` | Report actual status when available; agree the exchange contract with Member 2; create the Python skeleton/environment once available; continue assigned independent validation of Member 2's work when available. |

## C. 28-Day Plan Status

Plan-day numbers follow `PDFS/dayByDayTasks.pdf`; this is a status record, not a replacement for the agreed 28-day plan. `Not Verified` means no evidence is recorded here; it does not prove that no work happened elsewhere. Builder-run checks are not independent validation.

| Day | Focus from the 28-day plan | Recorded status | Evidence / gap |
|---|---|---|---|
| 1 | Shared repository, roles and validators; data source/universe selection; order fields/states/priority outline; bot/session sketch | `Partially Complete` | Repo initialization (`610cc87`, 14 Dec 2026 IST); roles/validators in project docs; Member 2 order fields/lifecycle outline (`7e1e616`, 17 Dec 2026 IST). Member 1 draft universe/pipeline work exists on unmerged `origin/ui` (not merged here). Member 3 sketch `Not Verified`. See §D Day 1. |
| 2 | C++/CMake skeleton and branch-based contribution; Python skeleton; component folders, README files, `.gitignore`, CODEOWNERS, PR template and protected `main` | `Partially Complete` | C++ skeleton (`b91f66c`, 17 Dec 2026 IST); root docs/`.gitignore` (`7e1e616`); branch workflow used. `.github/CODEOWNERS` and `.github/pull_request_template.md` were not present during the original Day 2 work; both were added later in `d10b31c` (21 Dec 2026 IST). `main` branch-protection setting is not verifiable from clone; per-component READMEs and Member 3 skeleton `Not Verified`. See §D Day 2. |
| 3 | Design notes for ordered price levels, FIFO queues, order-ID lookup and integer ticks; architecture/Python–C++ message contract; assigned issues | `Partially Complete` | Design note covers price levels, FIFO queues, planned order-ID lookup, integer ticks, invariants and rejected alternatives; at the Day 3 checkpoint FIFO/cancel/matching were unimplemented. FIFO queue ordering/inspection and cancellation are now implemented in local Day 6 working-tree code; matching remains unimplemented. Message contract, issues and Member 3 note `Not Verified`. Unmerged Member 1 draft exists on `origin/ui`. See §D Day 3. |
| 4 | `Order`/`Side`/`Status` types and compilable C++ target; JSON Lines prototype; design review and Git hygiene | `Partially Complete` | `7ce2eac` (19 Dec 2026 IST, merged via PR #7 `d072347`) adds core types, initial `main.cpp`, CMake 3.16/C++17 `exchange` target and build ignores; local build re-run this audit (2026-12-21 IST). `OrderStatus` lacks `REJECTED`; PR #7 has no independent review evidence; Member 3 JSON Lines prototype, formal design review and CI `Not Verified`. See §D Day 4. |
| 5 | Resting-order insertion and best bid/ask snapshot with integer ticks; data-schema parsing; session loop/noise trader; data assumptions | `Partially Complete` | Member 2 Day 5 slice is complete for its scope in `742c5a3` (including FIFO insertion via `std::deque<Order>` and `push_back()`) and smoke tests pass locally when re-run (this audit); FIFO queue-order inspection, cancellation and empty price-level removal were added later in local Day 6 working-tree changes, while FIFO trade execution/matching remain pending. Member 1 parser/assumptions not merged into this branch; Member 3 session/noise-trader work `Not Verified`. See §D Day 5. |
| 6 | FIFO queues and cancellation by order ID; data checks; parser errors; small PR with independent validation | `Partially Complete` | Member 2 Day 6 additions exist in the local working tree (uncommitted on top of `d10b31c`; no commit hash or PR yet) on top of Day 5 FIFO insertion (`std::deque<Order>` + `push_back()`): `get_order_ids(Side, int price_ticks)` FIFO queue-order inspection, `cancel_order(int order_id)` across BUY/SELL, empty price-level removal, FIFO-order preservation after cancellation, and assertion checks in `main.cpp`. User-reported local build/run 21 Dec 2026 IST: `[100%] Built target exchange` / `All Day 5 and Day 6 tests passed!`. This is uncommitted and not independent validation; no FIFO trade execution/matching, partial fills or execution reports. Member 1 data checks and Member 3 parser errors/PR validation `Not Verified`. See §D Day 6. |
| 7 | Hand-worked insertion/best/FIFO/cancellation tests; data quality report; Python→C++ demo; Week 1 gate and Progress PDF | `Pending` | Day 5/Day 6 assertion-based checks exist in `main.cpp`, but Day 7 hand-worked verification (including independent validation) is not recorded. Pending Day 7 verification cases include SELL-side FIFO ordering, FIFO preservation after middle SELL-order cancellation, cancellation at one price level not affecting another, and repeated cancellation returning `false` (listed in `VALIDATION.md`). Data quality report, integration demo, Week 1 tag and Progress PDF are not recorded. Member 3 availability is a user-reported scheduling constraint (may begin after Week 2); responsibilities are not reassigned. |
| 8–28 | Later planned days in `PDFS/dayByDayTasks.pdf` | `Not Verified` | No implementation, test or validation evidence recorded for Days 8–28 in the repository. |

## D. Day-by-Day Records — Days 1–6

These are separate records for Days 1–6 inside the team progress document (not separate daily Progress PDFs). Plan tasks are taken from `PDFS/dayByDayTasks.pdf`; handbook references use `PDFS/Singularity_Final_Team_Handbook.pdf`. Dates use IST (UTC+05:30). Commit and PR dates show when a change existed; they do not prove when work began or finished. Where that date is not known, the record says `Exact completion date not independently verified`.

### Day 1 — Order model and initial design outline

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** sketch order fields, states and price-time priority; outline the exchange design note.
- **Member 1 (Python):** read Git + Data Guide; choose 50+ stock universe, window, primary source and second-source validation; download one daily file manually and inspect it.
- **Member 3 (Python + integration):** sketch bot observations/actions, participant types and session flow.
- **Team:** create one shared GitHub repo and invite collaborators (no per-member fork needed); confirm roles and validators.

| Field | Record |
|---|---|
| Day | Day 1 |
| Actual work completed | **Member 2:** `docs/trading_engine/order_book_design.md` in `7e1e616` records order fields, lifecycle states/transitions, quantity invariant and terminal states (later expanded for Day 3/5 context). **Team:** repo initialized (`610cc87`, 14 Dec 2026 IST) with `LICENSE`/README; roles/validation ring documented. **Member 1/3:** no Day 1 evidence merged into this branch (`Not Verified`); Member 1 draft work exists on unmerged `origin/ui`. |
| Date and date confidence | `610cc87` 14 Dec 2026 20:21 IST; `7e1e616` 17 Dec 2026 01:55 IST; PR #2 merged 17 Dec 2026 02:33 IST. `Exact completion date not independently verified`. |
| Files affected | `README.md`, `PROGRESS.md`, `VALIDATION.md`, `.gitignore`, `docs/trading_engine/order_book_design.md`. |
| Relevant commit / PR | `610cc87`, `b91f66c`, `7e1e616`; PR #2 (`3e903ac`). |
| Status | Implementation: `N/A for Day 1 code` (core types landed Day 4). Testing: `Not Verified`. Documentation: `Partially Complete`. |
| Remaining work | Confirm GitHub collaborators/roles/protection settings; obtain Member 3 sketch; merge/review Member 1 source documentation through PR. |

### Day 2 — C++ project setup and initial CMake scaffold

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** create the C++/CMake skeleton; configure Git identity; make a small branch-based contribution.
- **Member 1 (Python):** record source, retrieval date, universe rationale and adjustment convention; check source terms/rate limits and inspect columns.
- **Member 3 (Python):** create Python skeleton/environment; configure Git identity; make a small branch-based contribution.
- **Team:** add component folders, README files, `.gitignore`, CODEOWNERS, PR template and top-level `VALIDATION.md`; protect `main` with PR + one approval.

| Field | Record |
|---|---|
| Day | Day 2 |
| Actual work completed | **Member 2:** `b91f66c` (17 Dec 2026 00:01 IST) added `cpp/CMakeLists.txt` (initial scaffold), component dirs and `.gitkeep` files; root docs/`.gitignore` added in `7e1e616`. Work used branches/PRs (#2/#3). Buildable target arrived on Day 4 (`7ce2eac`). **Team controls:** `.github/CODEOWNERS` and `.github/pull_request_template.md` were not present during the original Day 2 work; both were added later in `d10b31c` (21 Dec 2026 IST) and are committed there. `main` protection is a GitHub setting and cannot be proven from this clone. **Member 1/3:** no merged Python skeleton/source-record evidence in this branch (`Not Verified`). |
| Date and date confidence | `b91f66c` 17 Dec 2026 00:01 IST; `7e1e616` 17 Dec 2026 01:55 IST; PRs #2/#3 merged 17 Dec 2026. `Exact completion date not independently verified`. |
| Files affected | Original Day 2 work: `cpp/CMakeLists.txt`, `cpp/*/.gitkeep`, `.gitignore`, `README.md`, `PROGRESS.md`, `VALIDATION.md`. Added later in `d10b31c` (not part of the original Day 2 work): `.github/CODEOWNERS`, `.github/pull_request_template.md`. |
| Relevant commit / PR | `b91f66c`, `7e1e616`; PR #2, PR #3. |
| Status | Implementation: `Partially Complete` (scaffold/branch workflow present; controls incomplete). Testing: `Not Verified` (no CI/protection evidence). Documentation: `Partially Complete`. |
| Remaining work | Enable/confirm `main` protection in GitHub (CODEOWNERS/PR template are committed in `d10b31c`); add per-component READMEs when components land; obtain Member 1/3 skeleton evidence. |

### Day 3 — Trading engine design note

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** write design note covering ordered price levels, FIFO queues, order-ID lookup, integer ticks/quantities; note rejected alternatives.
- **Member 1 (Python):** define schema: `date, ticker, open, high, low, close, volume`; ISO dates; `EQ` series; numeric types.
- **Member 3 (Python + integration):** write design note for JSON Lines interface, session runner and participant separation; bot must not edit the book directly.
- **Team:** agree architecture and Python↔C++ message contract before parallel implementation; create assigned issues.

| Field | Record |
|---|---|
| Day | Day 3 |
| Actual work completed | **Member 2:** `docs/trading_engine/order_book_design.md` (base `7e1e616`, expanded in `742c5a3` and in the documentation update `d10b31c`) covers ordered bid/ask price levels, `std::deque` FIFO queue design, planned `std::unordered_map` order-ID lookup (not implemented), integer `price_ticks`/quantities, price-time priority, invariants and rejected alternatives, with implemented vs planned behavior separated. **Other:** Member 1 draft Contract 1/decisions exist only on unmerged `origin/ui` (`proposed`; sample processed CSV uses `DD-MM-YYYY`, inconsistent with ISO-date contract). Member 3 design note, agreed architecture/message contract and assigned issues are `Not Verified`. |
| Date and date confidence | Base note `7e1e616` (17 Dec 2026 IST); Day 5 commit `742c5a3` (2026-12-21 IST). The documentation alignment is committed in `d10b31c` (2026-12-21 IST); no independent review recorded. |
| Files affected | `docs/trading_engine/order_book_design.md`; unmerged `origin/ui` files `docs/data_info/data_contract.md`, `docs/data_info/decisions.md`, `config/data.yaml`, `python/data_pipeline/validation/schema_checks.py`. |
| Relevant commit / PR | `7e1e616`; PR #2 (`3e903ac`). The 21 Dec 2026 IST documentation update is committed in `d10b31c`; no PR or independent review recorded for it. |
| Status | Implementation: `Pending` for FIFO trade execution and dedicated order-ID lookup (Day 5 code had price-level storage and FIFO insertion via `std::deque` + `push_back()`, but no FIFO queue-order inspection/cancellation; local Day 6 working-tree additions add `get_order_ids()` inspection and cancellation via linear scan, still no lookup index/FIFO execution/matching). Testing: `Pending`. Documentation: `Partially Complete` — design note covers Day 3 sections but no independent review; message contract/Member 3 note missing. |
| Remaining work | Independently review the design note update committed in `d10b31c`; freeze architecture and Python↔C++ message contract with Member 3; create assigned issues; merge/fix Member 1 data contract and its date format; add Member 3 design note. |

### Day 4 — Core C++ types and compilable target

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** define `Order`, `Side`, `Status`; make the C++ target compile in a clean build.
- **Member 1 (Python):** start raw downloader with a small universe test first; save raw files unchanged and write a manifest.
- **Member 3 (Python):** build JSON Lines message prototype and a basic exchange-process wrapper.
- **Team:** review design notes and confirm no generated files/secrets are tracked.

| Field | Record |
|---|---|
| Day | Day 4 |
| Actual work completed | **Member 2:** `7ce2eac` (19 Dec 2026 IST; merged via PR #7 `d072347`) added `Side`, `OrderStatus` (`NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`), `Order` (`order_id`, `side`, `price_ticks`, original/remaining quantity, `sequence_number`, `status`), initial `main.cpp`, and CMake 3.16/C++17 `exchange` target. Build artifacts ignored via `.gitignore`. **Missing vs plan:** no `REJECTED` status, no JSON Lines prototype, no merged Member 1 downloader/manifest, no independent review evidence. |
| Date and date confidence | `7ce2eac` 19 Dec 2026 02:11 IST; PR #7 merged 19 Dec 2026 02:32 IST (`d072347`). Local build re-run during this audit (2026-12-21 IST) succeeded (`[100%] Built target exchange`). |
| Files affected | `cpp/include/exchange/types.hpp`, `cpp/src/main.cpp`, `cpp/CMakeLists.txt`, `.gitignore`. |
| Relevant commit / PR | `7ce2eac`; PR #7 (`d072347`). |
| Status | Implementation: `Partially Complete`. Testing: `Partially Complete` (builder-run local build; no CI/independent validation). Documentation: `Partially Complete`. |
| Remaining work | Add later-day order lifecycle/validation behavior in code (not Day 5 scope); add JSON Lines contract/prototype; add independent review evidence. |

### Day 5 — Initial order book

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** implement resting-order insertion and best bid/ask snapshot using integer ticks. Day 5 implemented FIFO insertion with `std::deque<Order>` and `push_back()`; FIFO queue-order inspection/cancellation work was outside Day 5 scope and remained pending at the Day 5 checkpoint (later added in local Day 6 working-tree changes).
- **Member 1 (Python):** finish raw downloader and manifest; parse raw files into normalized schema.
- **Member 3 (Python):** implement session loop and one random noise trader.
- **Team:** record data assumptions: split/bonus, missing days, ticker changes, volume anomalies.

| Field | Record |
|---|---|
| Day | Day 5 |
| Actual work completed | **Member 2 (`742c5a3`):** added `cpp/include/exchange/order_book.hpp` and `cpp/src/order_book.cpp` with `OrderBook` using `std::map<int, std::deque<Order>> asks` (ascending) and `std::map<int, std::deque<Order>, std::greater<int>> bids` (descending); `add_order()` appends with `push_back()` to the side/price `std::deque<Order>` (implementing FIFO queue insertion on Day 5); `best_bids()`/`best_asks()` return `std::optional<int>` or `std::nullopt`. `cpp/CMakeLists.txt` includes `order_book.cpp`; `cpp/src/main.cpp` contains assertion-based smoke tests (empty book, BUY/highest bid, SELL/lowest ask). **Not implemented (by design for later days):** FIFO queue-order inspection, FIFO execution, cancellation by order ID, order-ID lookup, matching, partial fills, execution reports, lifecycle updates, validation/rejection, time-in-force, self-trade policy. **Member 1/3:** no merged Day 5 evidence in this branch (`Not Verified`); Member 1 draft data work remains on unmerged `origin/ui`. |
| Date and date confidence | Commit `742c5a3` — 2026-12-21 03:17:32 +0530 (IST). Smoke tests re-run during this audit on 2026-12-21 IST: `cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/exchange` => `[100%] Built target exchange` / `All Day 5 tests passed!`. Independent validation date: not recorded. |
| Files affected | `cpp/include/exchange/order_book.hpp`, `cpp/src/order_book.cpp`, `cpp/src/main.cpp`, `cpp/CMakeLists.txt`, `docs/trading_engine/order_book_design.md`, `README.md`, `PROGRESS.md`, `VALIDATION.md`. |
| Relevant commit / PR | `742c5a3` (`feature/trading-engine`), predecessor `7ce2eac` / PR #7 `d072347`. No PR/independent review recorded for Day 5. |
| Status | Implementation: `Complete` for Day 5 scope only (resting insertion + best bid/ask snapshot). Testing: `Partially Complete` (builder-run smoke tests only; no formal unit tests / no independent validation). Documentation: `Partially Complete` (docs updated and committed in `d10b31c`; no saved log artifact/CI). |
| Remaining work | Open/review PR for Day 5 changes with Member 3; implement Day 6 FIFO queue-order inspection and cancellation by order ID next (FIFO insertion was already implemented on Day 5); add formal C++ tests; merge/fix Member 1 pipeline work; obtain Member 3 session/noise-trader evidence. |

### Day 6 — FIFO queue-order inspection, cancellation by order ID and FIFO preservation

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** add FIFO queues at each price level and cancellation by order ID.
- **Member 1 (Python):** add checks for positive prices, non-negative volume, OHLC relationships, unique ticker-date, trading dates and gaps.
- **Member 3 (Python + integration):** add request/response parsing, structured errors and execution-report handling.
- **Team:** each member opens a small PR; another member validates it; log results/sign-off in `VALIDATION.md`.

| Field | Record |
|---|---|
| Day | Day 6 |
| Actual work completed | **Member 2 (implementation, local working tree):** building on Day 5's already-implemented FIFO insertion (`std::deque<Order>` + `push_back()`), added `std::vector<int> OrderBook::get_order_ids(Side side, int price_ticks) const` in `cpp/include/exchange/order_book.hpp` and `cpp/src/order_book.cpp` returning resting order IDs in deque FIFO order at a side/price level (empty vector if the level is absent). Added `bool OrderBook::cancel_order(int order_id)`: it searches BUY (bid) price levels and their `std::deque<Order>` queues, then SELL (ask) levels/queues, erases the first matching `order_id`, removes the price level when its deque becomes empty, and returns `true`/`false` for found/not found. Cancellation erases in place and preserves FIFO ordering of the remaining orders. **Day 6 additions:** FIFO queue-order inspection through `get_order_ids()`, cancellation by order ID, empty price-level removal, and preservation of FIFO ordering after cancellation. **Not implemented:** FIFO trade execution/matching, partial fills, execution reports, full lifecycle status transitions (cancellation removes the resting order but does not update a stored order status to `CANCELLED`), validation/rejection, or a dedicated order-ID lookup index (cancellation is a linear scan). **Member 1/3:** no merged Day 6 evidence in this branch (`Not Verified`). Member 3 availability is a user-reported scheduling constraint: heavily occupied and may begin contributing after Week 2; responsibilities are unchanged and this is not recorded as a failure. |
| Date and date confidence | No Day 6 commit or PR exists yet; the changes are uncommitted working-tree edits on top of `d10b31c` (`feature/trading-engine`). User-reported local build/test evidence dated 2026-12-21 IST: `cmake --build cpp/build && ./cpp/build/exchange` => `[100%] Built target exchange` / `All Day 5 and Day 6 tests passed!`. Documentation updated 2026-12-21 IST. Exact start/completion date not independently verified; no independent validation date recorded. |
| Files affected | `cpp/include/exchange/order_book.hpp`, `cpp/src/order_book.cpp`, `cpp/src/main.cpp`, `README.md`, `PROGRESS.md`, `VALIDATION.md`, `docs/trading_engine/order_book_design.md` (Day 6 C++ changes and docs are uncommitted working-tree changes). |
| Relevant commit / PR | None yet for Day 6 (no commit hash or PR number exists); working tree is based on `d10b31c` (`feature/trading-engine`), after Day 5 commit `742c5a3`. No independent review recorded. |
| Status | Implementation: `Complete` only for the local Day 6 implementation scope in the uncommitted working tree (no commit/PR; uncommitted and independently unvalidated); Day 5 FIFO insertion (`std::deque<Order>`/`push_back()`) retained, and Day 6 adds FIFO queue-order inspection, cancellation by order ID, empty price-level removal and FIFO preservation after cancellation; matching/partial fills/execution reports/lifecycle transitions remain future work. Testing: `Partially Complete` — builder-run local assertions in `main.cpp` reported passing (`All Day 5 and Day 6 tests passed!`), including BUY/SELL cancellation, nonexistent ID, empty BUY/SELL sides after cancellation, FIFO order at one BUY price and FIFO preservation after middle-order cancellation; this is not a formal unit-test framework and is not independently validated. Documentation: `Partially Complete` (Day 6 docs updated in working tree; not committed or reviewed). |
| Remaining work | Commit Day 6 changes on the branch and open a small PR for independent validation (Member 3 when available per the scheduling constraint); complete Day 7 hand-worked verification of insertion, best-price selection, FIFO and cancellation, including the pending cases in `VALIDATION.md` (SELL-side FIFO ordering, FIFO preservation after middle SELL-order cancellation, cancellation at one price level not affecting another, repeated cancellation returning `false`); choose and wire a formal C++ test framework; add Member 1 Day 6 data checks and Member 3 request/response/execution-report work evidence; merge/fix Member 1 pipeline work. |

## E. Validation Record

Validation ring: Member 1 is validated by Member 2; Member 2 by Member 3; Member 3 by Member 1. `Not Verified` means no independent review or validation result has been recorded; builder-run checks are recorded separately in `VALIDATION.md`.

| Component | Built By | Validated By | Validation Result | Evidence |
|---|---|---|---|---|
| C++ exchange engine | Member 2 — Day 1 outline, Day 2 scaffold, Day 4 core types/CMake target, Day 5 resting insertion (including FIFO insertion via `std::deque<Order>` + `push_back()`) / best bid-ask snapshot (Day 5 scope), Day 6 local working-tree additions (FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID, empty price-level removal, FIFO preservation after cancellation) | Member 3 — review not performed (user-reported scheduling constraint: heavily occupied, may begin contributing after Week 2) | `Not Verified` — builder-run local build/checks passed (Day 5 audit re-run 2026-12-21 IST; Day 6 user-reported local run 2026-12-21 IST, output `All Day 5 and Day 6 tests passed!`); Day 6 complete only for local implementation scope, uncommitted and independently unvalidated; no independent review and no formal unit-test suite; matching/partial fills/execution reports are not implemented | `b91f66c`, `7e1e616`, `7ce2eac`, `742c5a3`; uncommitted Day 6 working-tree changes; PRs #2/#3/#7; see `VALIDATION.md` |
| NSE data pipeline / backtester | Member 1 — draft pipeline/universe work only on unmerged `origin/ui` (not merged into this branch) | Member 2 — review not performed | `Not Verified` — no merged pipeline on current HEAD, no independent review, no backtester | Unmerged `origin/ui` draft files; no tracked pipeline evidence on current HEAD |
| Bot / simulation / Python–C++ integration | `Not Verified` | Member 1 — review not performed | `Not Verified` | No files, commits or PRs found |

## F. Checkpoint History

Only meaningful milestones are recorded below; dates are IST. No formal organiser checkpoint date is confirmed in the repository; do not invent dates. Historical entries are retained even after current status changes.

| Checkpoint | Date | Completed Work | Pending Work | Progress PDF |
|---|---|---|---|---|
| Week 0 / shared repository initialization (commit `610cc87`) | 14 Dec 2026 20:21 IST | Added `LICENSE` and first `README.md` | C++ engine, research pipeline, simulation and validation | Not produced — not a formal checkpoint |
| Week 1 Day 2 C++ workspace scaffold (commit `b91f66c`) | 17 Dec 2026 00:01 IST | Added empty `cpp/CMakeLists.txt`, `cpp/include/exchange/.gitkeep`, `cpp/src/.gitkeep`, `cpp/tests/.gitkeep` and empty `docs/trading_engine/order_book_design.md` | Working C++ code, build target, tests and validation | Not produced — not a formal checkpoint |
| Week 1 Days 1/3 design and project docs (commit `7e1e616`; PR #2 `3e903ac`) | 17 Dec 2026 01:55 IST (commit); PR #2 merged 02:33 IST | Committed project docs (`README.md`, `PROGRESS.md`, `VALIDATION.md`, `.gitignore`) and design note with order fields/lifecycle/invariants | Detailed priority/FIFO/order-ID design, implementation, tests, validation, data pipeline, simulation/integration | Not produced — not a formal checkpoint |
| Week 1 Day 1–2 Member 1 base universe selection (commit `d97a719`, PR #5 merged as `5e51961`) | Commit 18 Dec 2026 21:53 IST; PR merged 22:08 IST | Added `python/Research/sampling.py`, `python/Research/sampling_methodology.md`, `python/README.md` and `python/data/nifty50_sample.csv` (50 NIFTY 500 companies, seed 42, all `EQ`) | Downloader, parser, checks, `prices.csv`, backtester; independent validation; Member 3 work | Not produced — not a formal checkpoint |
| Week 1 Day 4 C++ core types and build target (commit `7ce2eac`; PR #7 merged as `d072347`) | Commit 19 Dec 2026 02:11 IST; PR merged 02:32 IST | Added `Side`, `OrderStatus`, `Order`, initial `main.cpp`, CMake 3.16 / C++17 `exchange` target and build-artifact ignores; user-reported build successful same date | Limit order book, matching, cancellation, execution reports, test framework/unit tests, independent validation, Python pipeline and simulation/integration | Not produced — not a formal checkpoint |
| Week 1 Day 5 C++ order book slice (`742c5a3`, `feature/trading-engine`) | 2026-12-21 03:17:32 IST commit; smoke run re-executed during audit 2026-12-21 IST | Added `OrderBook` (bid/ask maps, FIFO insertion via `std::deque<Order>` + `push_back()`), `add_order()`, `best_bids()`/`best_asks()`, CMake update, assertion smoke tests; `cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/exchange` => `[100%] Built target exchange` / `All Day 5 tests passed!` | Independent PR review, formal tests; Day 6 FIFO queue-order inspection/cancel by order ID; matching/reports; Python pipeline/integration | Not produced — not a formal checkpoint |
| Week 1 Day 6 local working-tree changes (uncommitted on `d10b31c`, `feature/trading-engine`) | 2026-12-21 IST (user-reported local build/test and documentation update) | Building on Day 5 FIFO insertion, added `get_order_ids(Side, int price_ticks)` FIFO queue-order inspection, `cancel_order(int order_id)` across BUY/SELL with empty price-level removal and FIFO preservation after cancellation, and Day 6 assertion checks in `main.cpp`; user-reported local run `cmake --build cpp/build && ./cpp/build/exchange` => `[100%] Built target exchange` / `All Day 5 and Day 6 tests passed!` | Commit and small PR; independent validation; Day 7 hand-worked tests (including SELL-side FIFO, middle SELL-order cancellation preservation, cross-level cancellation isolation, repeated cancellation returning `false`); formal test framework; FIFO trade execution/matching, partial fills, execution reports, lifecycle transitions; Python pipeline/integration | Not produced — not a formal checkpoint |
| No formal checkpoint recorded | `Not Verified` | — | Organiser checkpoint date and Progress PDF remain unconfirmed | Not produced |

## G. Current Blockers and Next Actions

| Blocker | Owner | Next Action |
|---|---|---|
| Execution-price, time-in-force/remainder and self-trade policies unresolved | Team | Record agreed decisions before implementing crossing logic |
| C++ test framework not chosen (GoogleTest or Catch2) | Member 2 | Choose one and wire it into CMake; current Day 5/Day 6 checks are basic `assert` assertions in `main.cpp` (not a unit-test framework or comprehensive suite) |
| Day 6 changes are uncommitted and have no independent validation | Member 2 with Member 3 | Commit Day 6 on a branch, open a small PR, and obtain independent validation/sign-off in `VALIDATION.md` when Member 3 is available (scheduling constraint: heavily occupied, may begin after Week 2; responsibilities unchanged) |
| Tick conversion and displayed price/quantity units not agreed | Member 1 with Member 2 | Agree and document the convention; implementation currently uses integer `price_ticks` as map keys |
| Python–C++ request/response contract not frozen | Member 3 with Member 2 | Document fields, errors, sequence ownership and protocol version |
| `main` protection not verifiable from clone; CODEOWNERS/PR template were missing during Day 2 | Team | `.github/CODEOWNERS` and `.github/pull_request_template.md` are committed in `d10b31c`; enable/verify `main` protection + required review in GitHub settings |
| Member 3 progress `Not Verified`; Member 1 draft pipeline work unmerged | Member 3, Member 1 | Report Member 3 status (user-reported availability constraint: heavily occupied, may begin contributing after Week 2); open a reviewed PR for Member 1's pipeline after fixing hard-coded paths, ISO date output and removing committed raw data |
| Formal checkpoint dates `Not Verified` | Team | Obtain them from the organiser or the 28-day plan before the next Progress PDF |

Next few actions (Day 6 boundary): commit the Day 6 C++ changes on `feature/trading-engine` and open a small PR for Member 3 independent validation when available; complete Day 7 hand-worked verification of insertion, best-price selection, FIFO queue ordering and cancellation, including SELL-side FIFO ordering, FIFO preservation after middle SELL-order cancellation, cancellation at one price level not affecting another, and repeated cancellation returning `false`, and record results in `VALIDATION.md`. Day 6 remains complete only for its local implementation scope and is uncommitted/independently unvalidated. After that boundary, add a formal C++ test framework, then implement Day 8+ crossing/matching only after execution-price, time-in-force/remainder and self-trade policies are agreed; continue Member 1 pipeline review and Python↔C++ contract work without reassigning Member 3's responsibilities.

## Maintenance

- Update the relevant row when meaningful work is completed.
- Record who built and who independently validated each component.
- Add a checkpoint entry at every formal checkpoint.
- Export the updated document as a PDF at each checkpoint.
- Preserve previous checkpoint records.
