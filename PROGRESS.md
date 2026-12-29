# Singularity — Team Progress

**Genesis 2.0 · Fintech Track · 4-week / 28-day plan**

> Organiser requirement: at every formal checkpoint, produce a **Progress PDF** showing what the team has done so far, who built each component, and who validated each component. No daily Progress PDF or separate daily progress report is required.

**Last updated:** 2026-12-30 (IST) — documentation reconciled on `docs/reconcile-main-2026-12-30`, based on `origin/main` at `77b2cda`. Sections D, H and I retain their dated historical records; §J records the latest-main evidence reviewed for this reconciliation.
**Status labels:** `Complete`, `Partially Complete`, `Pending`, `Not Verified`. `Not Verified` means no evidence is recorded in this repository; it does not prove that work did not happen elsewhere. Implementation completion, testing completion and documentation completion are recorded separately in §D.

## A. Project Overview

| Item | Detail |
|---|---|
| Project name | Singularity |
| Team members | Member 1 — Quant Research Engineer (Python); Member 2 — Trading Systems Engineer (C++); Member 3 — Quant Execution Engineer (Python + integration) |
| Project objective | Research/backtesting half (NSE data, strategy, backtester, statistics) and a separate exchange/execution half (limit order book, matching engine, market-making bot, simulated traders, repeatable sessions). The existing 28-day plan is preserved. |
| Current overall status | **The project is partially complete.** This branch starts at latest fetched `origin/main` `77b2cda`, which includes PRs #17–#22 after PR #18. **Member 2 (C++):** order book, stateful matching, protocol handling, TCP server, Windows/MSVC workflow and four CTest targets are present; latest-main local CTest and compile checks are recorded in `VALIDATION.md`, and hosted run `52581294018` passed all three jobs on this exact base `77b2cda`. **Member 1 (Python):** acquisition, Contract 1 export, strategy and backtester source/tests are present; Guide §9 checks/reports, adjustment evidence, second-source validation and independent sign-off remain pending. **Member 3:** `bots/main.py` and `bots/README.md` are present; builder-reported fake-simulator evidence exists, but independent validation and live-engine/session validation are not recorded. Exact organiser Contract 2 compliance remains unverified because `docs/contract2_v1.md` and `docs/schemas/` are absent from inspected refs. No independent validator sign-off is recorded. |

## B. Team Progress

| Member | Assigned Component | Work Completed (verified in this checkout) | Current Status | Next Task |
|---|---|---|---|---|
| Member 1 `@Sudarshan-code-lab` | NSE data pipeline, cleaning, corporate actions, backtester, strategy research, analytics | Universe, downloader, Contract 1 docs, strategy, and backtester files are tracked. The 25 December rebuild produced 61,997 rows for 50 symbols. | `Partially Complete` — acquisition and export work; §9 checks/reports, adjustment evidence, second-source check, analytics, and independent sign-off remain pending. | Implement the pending data checks and reports, record adjustment evidence, and obtain validation. |
| Member 2 `@RonakChakrawati` | Order model, LOB, matching engine, lifecycle, execution reports, C++ tests | OrderBook, `MatchingEngine::submit()`, protocol handler, TCP server, Windows socket shim, matching/protocol tests, and TCP integration test are tracked. | `Partially Complete` — local CTest passed all four entries. Exact organiser Contract 2 compliance and independent validation remain unverified. | Compare the implementation with the missing organiser spec and schemas, then obtain independent validation. |
| Member 3 `@gangesh3` | Market-making bot, noise/informed traders, risk controls, session runner, Python–C++ integration | `bots/main.py` and `bots/README.md` are tracked in the current tree through merged PR #17. | `Partially Complete` — builder-reported fake-simulator evidence exists; independent validation and live-engine/session evidence are not recorded. | Validate the bot against the C++ engine and organiser simulator, then record Member 1 sign-off. |

## C. 28-Day Plan Status

Plan-day numbers follow `PDFS/dayByDayTasks.pdf`; this is a status record, not a replacement for the agreed 28-day plan. `Not Verified` means no evidence is recorded here; it does not prove that no work happened elsewhere. Builder-run checks are not independent validation.

| Day | Focus from the 28-day plan | Recorded status | Evidence / gap |
|---|---|---|---|
| 1 | Shared repository, roles and validators; data source/universe selection; order fields/states/priority outline; bot/session sketch | `Partially Complete` | Repo initialization (`610cc87`, 14 Dec 2026 IST); roles/validators in project docs; Member 2 order fields/lifecycle outline (`7e1e616`, 17 Dec 2026 IST). Member 1 universe since merged via PR #5 and pipeline via PR #8. Member 3 sketch `Not Verified`. See §D Day 1 (contemporaneous record; §A supersedes merge status). |
| 2 | C++/CMake skeleton and branch-based contribution; Python skeleton; component folders, README files, `.gitignore`, CODEOWNERS, PR template and protected `main` | `Partially Complete` | C++ skeleton (`b91f66c`, 17 Dec 2026 IST); root docs/`.gitignore` (`7e1e616`); branch workflow used. `.github/CODEOWNERS` and `.github/pull_request_template.md` were not present during the original Day 2 work; both were added later in `d10b31c` (21 Dec 2026 IST). Ruleset verified via GitHub API 25 Dec 2026: PR required but 0 approvals, squash allowed, no CI check. Component READMEs added in this audit (cpp/README.md created); Member 3 skeleton `Not Verified`. See §D Day 2. |
| 3 | Design notes for ordered price levels, FIFO queues, order-ID lookup and integer ticks; architecture/Python–C++ message contract; assigned issues | `Partially Complete` | Design note covers price levels, FIFO queues, planned order-ID lookup, integer ticks, invariants and rejected alternatives; at the Day 3 checkpoint FIFO/cancel/matching were unimplemented. FIFO queue ordering/inspection and cancellation implemented Day 6 (PR #10); initial single-trade matching implemented Day 8 (PR #13, no quantity updates/tests). Message contract, issues and Member 3 note `Not Verified`. Member 1 pipeline since merged via PR #8. See §D Day 3. |
| 4 | `Order`/`Side`/`Status` types and compilable C++ target; JSON Lines prototype; design review and Git hygiene | `Partially Complete` | `7ce2eac` (19 Dec 2026 IST, merged via PR #7 `d072347`) adds core types, initial `main.cpp`, CMake 3.16/C++17 `exchange` target and build ignores; local build re-run this audit (2026-12-21 IST). `OrderStatus` lacks `REJECTED`; PR #7 has no independent review evidence; Member 3 JSON Lines prototype, formal design review and CI `Not Verified`. See §D Day 4. |
| 5 | Resting-order insertion and best bid/ask snapshot with integer ticks; data-schema parsing; session loop/noise trader; data assumptions | `Partially Complete` | Member 2 Day 5 slice is complete for its scope in `742c5a3` (including FIFO insertion via `std::deque<Order>` and `push_back()`) and smoke tests pass locally when re-run (this audit); FIFO queue-order inspection, cancellation and empty price-level removal were added later in Day 6 changes (locally committed as `fe64605`, not confirmed pushed/merged), while FIFO trade execution/matching remain pending. Member 1 parser/assumptions since merged via PR #8 (checks still stub); Member 3 session/noise-trader work `Not Verified`. See §D Day 5. |
| 6 | FIFO queues and cancellation by order ID; data checks; parser errors; independent validation | `Partially Complete` | Member 2: `fe64605` merged via PR #10 (`cancel_order`, `get_order_ids`, empty-level removal). Member 1 §9 checks: not implemented. Independent validation: none. See §D Day 6 + §A superseding note. |
| 7 | Hand-worked insertion/best/FIFO/cancellation tests; data quality report; Python→C++ demo; Week 1 gate | `Partially Complete` | Member 2 assert checks merged via PR #12 (Tests 11–14). Data quality report, Python→C++ demo, `week1` tag: not done (Progress PDF created 25 Dec 2026 in this audit, uncommitted). See §D Day 7 + §H. |
| 8 | Crossing orders (best opposing first, then earliest); related engine work | `Partially Complete` | PR #12: `get_best_opposing_order` (Tests 15–18), `update_order`/`get_order` (Tests 19–29). PR #13: initial `match_order` (crossing check, `std::min` quantity via `fmin`, resting-price `Trade`); no quantity updates, no multi-order matching, no repo tests for MatchingEngine. Days 9–28: not started on `main`. |

## D. Day-by-Day Records — Days 1–8

> **Superseding note (25 Dec 2026):** the Day 6/Day 7 records below were written before PRs #10/#12 merged. Their "not confirmed pushed/merged" statements are superseded by §A and §H. The Day 8 record was added 25 Dec 2026.

These are separate records for Days 1–7 inside the team progress document (not separate daily Progress PDFs). Plan tasks are taken from `PDFS/dayByDayTasks.pdf`; handbook references use `PDFS/Singularity_Final_Team_Handbook.pdf`. Dates use IST (UTC+05:30). Commit and PR dates show when a change existed; they do not prove when work began or finished. Where that date is not known, the record says `Exact completion date not independently verified`.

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
| Status | Implementation: `Pending` for FIFO trade execution and dedicated order-ID lookup (Day 5 code had price-level storage and FIFO insertion via `std::deque` + `push_back()`, but no FIFO queue-order inspection/cancellation; Day 6 code, locally committed as `fe64605`, adds `get_order_ids()` inspection and cancellation via linear scan, still no lookup index/FIFO execution/matching). Testing: `Pending`. Documentation: `Partially Complete` — design note covers Day 3 sections but no independent review; message contract/Member 3 note missing. |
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
- **Member 2 (C++):** implement resting-order insertion and best bid/ask snapshot using integer ticks. Day 5 implemented FIFO insertion with `std::deque<Order>` and `push_back()`; FIFO queue-order inspection/cancellation work was outside Day 5 scope and remained pending at the Day 5 checkpoint (later added in Day 6 changes, locally committed as `fe64605`; not confirmed pushed/merged).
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
| Actual work completed | **Member 2 (implementation, locally committed as `fe64605`):** building on Day 5's already-implemented FIFO insertion (`std::deque<Order>` + `push_back()`), added `std::vector<int> OrderBook::get_order_ids(Side side, int price_ticks) const` in `cpp/include/exchange/order_book.hpp` and `cpp/src/order_book.cpp` returning resting order IDs in deque FIFO order at a side/price level (empty vector if the level is absent). Added `bool OrderBook::cancel_order(int order_id)`: it searches BUY (bid) price levels and their `std::deque<Order>` queues, then SELL (ask) levels/queues, erases the first matching `order_id`, removes the price level when its deque becomes empty, and returns `true`/`false` for found/not found. Cancellation erases in place and preserves FIFO ordering of the remaining orders. **Day 6 additions:** FIFO queue-order inspection through `get_order_ids()`, cancellation by order ID, empty price-level removal, and preservation of FIFO ordering after cancellation. **Not implemented:** FIFO trade execution/matching, partial fills, execution reports, full lifecycle status transitions (cancellation removes the resting order but does not update a stored order status to `CANCELLED`), validation/rejection, or a dedicated order-ID lookup index (cancellation is a linear scan). **Member 1/3:** no merged Day 6 evidence in this branch (`Not Verified`). Member 3 availability is a user-reported tentative scheduling constraint: heavily occupied and may begin contributing after Week 2; responsibilities are unchanged and this is not recorded as a failure. |
| Date and date confidence | Day 6 C++ changes were locally committed as `fe64605 feat(cpp): add order cancellation and FIFO inspection` on `feature/trading-engine` (not confirmed pushed or merged; no PR recorded). Commit date not independently verified; reported by the user during the 22 Dec 2026 IST documentation update. User-reported local build/test evidence dated 2026-12-21 IST: `cmake --build cpp/build && ./cpp/build/exchange` => `[100%] Built target exchange` / `All Day 5 and Day 6 tests passed!`. Documentation updated 2026-12-21 IST. No independent validation date recorded. |
| Files affected | `cpp/include/exchange/order_book.hpp`, `cpp/src/order_book.cpp`, `cpp/src/main.cpp`, `README.md`, `PROGRESS.md`, `VALIDATION.md`, `docs/trading_engine/order_book_design.md` (Day 6 C++ changes locally committed as `fe64605`; later documentation updates not confirmed committed). |
| Relevant commit / PR | `fe64605` (`feat(cpp): add order cancellation and FIFO inspection`, local commit on `feature/trading-engine`; not confirmed pushed or merged; no PR recorded). Predecessor `d10b31c`; Day 5 commit `742c5a3`. No independent review recorded. |
| Status | Implementation: `Complete` only for the local Day 6 implementation scope, locally committed as `fe64605` (not confirmed pushed/merged; independently unvalidated; not reviewed); Day 5 FIFO insertion (`std::deque<Order>`/`push_back()`) retained, and Day 6 adds FIFO queue-order inspection, cancellation by order ID, empty price-level removal and FIFO preservation after cancellation; matching/partial fills/execution reports/lifecycle transitions remain future work. Testing: `Partially Complete` — builder-run local assertions in `main.cpp` reported passing (`All Day 5 and Day 6 tests passed!`), including BUY/SELL cancellation, nonexistent ID, empty BUY/SELL sides after cancellation, FIFO order at one BUY price and FIFO preservation after middle-order cancellation; this is not a formal unit-test framework and is not independently validated. Documentation: `Partially Complete` (Day 6 docs updated; no independent review or sign-off). |
| Remaining work | Open a small PR for the locally committed Day 6 changes (`fe64605`) and obtain independent Member 3 validation when available per the scheduling constraint; the four local Day 7 assertion cases are recorded in the Day 7 record below but still need independent validation; choose and wire a formal C++ test framework; add Member 1 Day 6 data checks and Member 3 request/response/execution-report work evidence; merge/fix Member 1 pipeline work. |

### Day 7 — Hand-worked verification of insertion, best-price selection, FIFO and cancellation

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** test insertion, best-price selection, FIFO and cancellation with hand-worked examples.
- **Member 1 (Python):** run sample pipeline and create coverage/quality report; prove raw-data rebuild is repeatable.
- **Member 3 (Python + integration):** demonstrate Python→C++ request/response with a fixed test order.
- **Team:** Week 1 gate — repo due Week 0, including one merged PR per member; 50+ stock pipeline, split/bonus adjustment, logged checks and `prices.csv` export due end of Week 1; tag checkpoint and create Progress PDF.

| Field | Record |
|---|---|
| Day | Day 7 |
| Actual work completed | **Member 2 (local assertion checks in `cpp/src/main.cpp`, working-tree changes not confirmed committed):** source inspection confirms four Day 7 assertion checks covering (1) SELL-side FIFO ordering: SELL orders `201`, `202`, `203` at price `15500` return IDs `{201, 202, 203}`; (2) FIFO preservation after middle SELL-order cancellation: cancel `202` returns `true`, remaining IDs `{201, 203}`; (3) cross-price-level cancellation isolation: SELL `204` at `15600` and `205` at `15700`; cancel `204` returns `true`, `205` remains at `15700`, best ask remains `15500`; (4) repeated cancellation: `205` first returns `true`, second returns `false`, price level `15700` is empty. User-reported local command `cmake --build cpp/build && ./cpp/build/exchange` produced `All Day 5, Day 6 and Day 7 tests passed!` on 22 Dec 2026 IST. **Not done / not implemented:** independent validation by Member 3; formal C++ unit-test framework (`assert` checks only; may be disabled in Release builds when `NDEBUG` is defined); matching/FIFO trade execution; partial fills; execution reports; full cancellation lifecycle (cancel removes the resting order but does not set `OrderStatus::CANCELLED`); order-ID lookup index; Member 1 data quality report/sample pipeline evidence; Member 3 Python→C++ demo; Week 1 tag and Progress PDF. Member 3 availability is a tentative user-reported scheduling constraint (heavily occupied, may begin contributing after Week 2); responsibilities are unchanged and this is not recorded as a failure. |
| Date and date confidence | 2026-12-22 IST (user-reported local builder-run verification and documentation update). Day 7 test changes are not confirmed committed. Day 6 base is locally committed as `fe64605` on `feature/trading-engine` (not confirmed pushed or merged; no PR recorded). Independent validation date: not recorded. Exact completion date not independently verified. |
| Files affected | `cpp/src/main.cpp` (local Day 7 working-tree assertion checks, not confirmed committed); `VALIDATION.md`, `README.md`, `PROGRESS.md` (documentation updated 2026-12-22 IST). |
| Relevant commit / PR | No Day 7 commit or PR is confirmed. Day 6 base is local commit `fe64605` on `feature/trading-engine`; no push, merge or PR is claimed. No independent review recorded. |
| Status | Implementation: `Partially Complete` for team-level Day 7 scope; Member 2's four local Day 7 assertion checks are present in `main.cpp` and passed locally for builder-run assertion scope. Testing: `Partially Complete` (user-reported local builder-run `assert` checks only; not a formal unit-test framework; not independently validated). Documentation: `Partially Complete` (Day 7 records added to docs; no independent review/sign-off). Entire Week 1 gate: **not complete**. |
| Remaining work | Commit the local Day 7 test changes and open a PR together with the local Day 6 commit (`fe64605`) for independent Member 3 validation when available; add independent sign-off in `VALIDATION.md`; choose and wire a formal C++ test framework; complete remaining team-level Day 7/Week 1 items (Member 1 data quality report/sample pipeline evidence, Member 3 Python→C++ demo, Week 1 tag and Progress PDF); after execution-price, time-in-force/remainder and self-trade policies are agreed, implement matching/FIFO trade execution, partial fills, execution reports and full lifecycle transitions. |

### Day 8 — Best opposing order, quantity updates, initial matching (PRs #12–#13)

| Field | Record |
|---|---|
| Actual work completed | **Member 2:** `get_best_opposing_order(Side)` returns the front order of the best opposing level (copy; `nullopt` when empty) — `5009539`, merged via PR #12 (24 Dec 2026). `OrderBook::get_order(int)` and `update_order(int,int)` (rejects negative/unchanged/increased remaining qty; zero removes order + empty level; otherwise sets `PARTIALLY_FILLED`) added in the same PR #12 integration (`b5ceb39`, `c6481e4` adds `matching_engine.cpp` to CMake). `MatchingEngine::match_order(Order, OrderBook&)` (`447e5ce`, PR #13 merged 25 Dec 2026): best-opposing lookup, BUY/SELL crossing checks, executable quantity `min(incoming.remaining, resting.remaining)` via `fmin`, `Trade` at resting price. **Not implemented:** updating resting/incoming quantities after a trade, removing fully consumed orders, multi-order/multi-level matching, market orders, execution reports, validation/rejection, ID index. |
| Tests/evidence | `main.cpp` Tests 15–18 (best opposing) and 19–29 (`update_order`) are builder `assert` self-checks. Audit rebuild 25 Dec 2026: clean build + run exit 0, `All Day 5, Day 6, Day 7 and Day 8 OrderBook tests passed!`. MatchingEngine has **no** cases in `main.cpp`; an uncommitted audit probe observed correct single-trade fields and unchanged book quantities (see `VALIDATION.md` M1–M6). PRs #12/#13: 0 reviews. Independent validation: not performed. |
| Status | Implementation `Partially Complete` (initial matching scope only); Testing `Partially Complete` for OrderBook, `NOT RUN` for MatchingEngine; Validation `Not Verified`. |
| Remaining work | Quantity updates via `update_order` inside matching; consumed-order handling; loop over resting orders/levels; remainder insertion policy; dedicated MatchingEngine tests; test framework + CI; Member 3 validation and Contract 2 freeze. |

## E. Validation Record

Validation ring: Member 1 is validated by Member 2; Member 2 by Member 3; Member 3 by Member 1. Detail: [VALIDATION.md](VALIDATION.md) — one canonical file with C++ and Python sections.

| Component | Built By | Validated By | Validation Result | Evidence |
|---|---|---|---|---|
| C++ OrderBook | Member 2 | Member 3 — not performed | Self-tested only. Tests 1–29 `assert` checks pass builder/audit runs (latest observed 25 Dec 2026, exit 0). | PRs #7/#9/#10/#12; `VALIDATION.md` T1–T29 |
| C++ MatchingEngine | Member 2 | Member 3 — not performed | Implemented through `submit()`; current-tree automated tests pass, but independent validation is pending. | PR #18 `bca8aed`; `VALIDATION.md` latest-main verification |
| NSE data pipeline | Member 1 | Member 2 — audit run 25 Dec 2026, sign-off Pending confirmation | Rebuild observed (61,997 rows, 50/50); §9 repository checks NOT RUN (stub). | PRs #5/#8/#11; `VALIDATION.md` (Python section) |
| Bot / simulation / integration | Member 3 — bot tracked in current tree | Member 1 — not performed | `Partial`; no independent or live-engine validation recorded. | PR #17 `d0256b1`; bot README builder-reported harness evidence |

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
| Week 1 Day 6 local commit (`fe64605`, `feature/trading-engine`) | Commit date not independently verified; reported during 22 Dec 2026 IST documentation update | Day 6 changes committed locally as `fe64605 feat(cpp): add order cancellation and FIFO inspection`: FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID, empty price-level removal, FIFO preservation after cancellation and Day 6 assertion checks in `main.cpp`; user-reported local run 21 Dec 2026 IST produced `All Day 5 and Day 6 tests passed!` | Not confirmed pushed or merged; no PR; independent Member 3 validation not performed; formal C++ test framework; Day 7 team-level work; matching/FIFO trade execution, partial fills, execution reports, full cancellation lifecycle; Python pipeline/integration | Not produced — not a formal checkpoint |
| Week 1 Day 7 local assertion verification (working-tree changes on `fe64605`, `feature/trading-engine`) | 2026-12-22 IST (user-reported local build/run; docs updated same date) | Local `cpp/src/main.cpp` Day 7 assertion checks cover SELL-side FIFO ordering (`201, 202, 203` at `15500`), FIFO preservation after middle SELL-order cancellation (cancel `202`; remaining `{201, 203}`), cross-price-level cancellation isolation (cancel `204` at `15600`; `205` at `15700` remains; best ask `15500`) and repeated cancellation (`205` first `true`, second `false`; `15700` level empty); user-reported local command `cmake --build cpp/build && ./cpp/build/exchange` output `All Day 5, Day 6 and Day 7 tests passed!`. Day 7 verification cases complete for local builder-run assertion scope only. | Day 7 test changes not confirmed committed; no PR/push/merge; independent Member 3 validation not performed; formal C++ unit-test framework not implemented; matching/FIFO trade execution, partial fills, execution reports, full cancellation lifecycle pending; remaining team-level Day 7/Week 1 gate items (data quality report, Python→C++ demo, Week 1 tag, Progress PDF) not recorded | Not produced — not a formal checkpoint |
| PR #10 merged (Day 6) + PR #11 merged (cleanup) | 2026-12-22 | Day 6 cancellation/FIFO inspection; bulk-data untracking | Matching, §9 checks, Member 3 work, independent validation | Not produced at the time |
| PR #12 merged (Day 7 checks + Day 8 OrderBook retrieval/updates) | 2026-12-24 IST | Tests 11–29; `get_best_opposing_order`, `get_order`, `update_order`; MatchingEngine source in build | MatchingEngine tests/behaviour; Week 1 gate items | Not produced at the time |
| PR #13 merged (initial MatchingEngine) | 2026-12-25 IST | `match_order`: crossing check, single Trade at resting price | Quantity updates, multi-order matching, dedicated tests, independent validation | Not produced at the time |
| Documentation audit for checkpoint review | 2026-12-25 IST | This update: root/component READMEs, design note Day 8 sections, VALIDATION consolidation, compliance matrix, `reports/Progress.pdf` (uncommitted working-tree changes at audit time) | Team must commit/push docs; Member 3 PR; §9 checks; ruleset/CI; `week1` tag still pending | `reports/Progress.pdf` created in this audit |
| No formal checkpoint recorded | `Not Verified` | — | Organiser checkpoint date and Progress PDF remain unconfirmed | Not produced |

## G. Current Blockers and Next Actions

| Blocker | Owner | Next Action |
|---|---|---|
| Exact organiser Contract 2 compliance is unverified | Member 2 / Team | Compare the implementation with `docs/contract2_v1.md` and `docs/schemas/` when the missing artifacts are supplied. |
| C++ test programs use `assert` checks | Member 2 / Team | Keep Debug validation enabled and consider a non-assert test framework. The current workflow runs four CTest entries. |
| Required-check enforcement is not recorded | Team | Hosted run `52581294018` passed all three jobs on `77b2cda`; configure and verify the required status check in the GitHub ruleset. |
| `main` ruleset allows merge with 0 approvals + squash; CODEOWNERS present but not enforced by approval rule | Team (repo owner) | Set 1 required approval + code-owner review, merge-commit only, required CI check (Git + Data Guide §2/§4) |
| Bot is implemented, but session runner/traders and live-engine validation are not evidenced; Member 2 still has no independent validator sign-off | Member 3 / team | Validate the bot against the engine and organiser simulator; record the C++ sign-off |
| Python Guide §9 checks/reports not implemented; hand-worked split adjustment and 20-row second-source check not evidenced; DEC-001…008 still `proposed` | Member 1 (+ Member 2 validator) | Implement checks + logs, adjustment example/log, second-source comparison; mark decisions agreed/replaced; sign off in `VALIDATION.md` (Python section) |
| Bot source is present, but trader/session runner and Python–C++ integration evidence are not recorded | Member 3 | Validate the bot boundary against the C++ server and organiser simulator. |
| Exact Contract 2 schema comparison is blocked by missing organiser files | Member 3 + Member 2 | Preserve the implemented behavior record and compare it with the organiser files when available. |
| Time-in-force beyond the current limit and market remainder rules, fee model, persistence, and multi-instrument support remain out of scope | Team | Record any future scope change in the design note and decisions log. |
| No `week1` annotated tag; no GitHub issues used for cross-team audit | Team | Create tag at Week 1 checkpoint once gate items are honestly met; use issues for bugs |
| Local-only branches exist (`feat/engine-matching-ci`, `docs/compliance-audit`) and are **not** on `origin`/`main` | Member 2 | Decide whether to submit or discard; documentation in this audit does not count them as project state |
| Formal organiser checkpoint dates `Not Verified` | Team | Confirm from organiser; do not invent dates |

Immediate next actions: (1) compare the C++ wire behavior with the missing organiser Contract 2 files; (2) Member 1 implements §9 checks and logs; (3) Member 3 adds the bot/session/integration component; (4) the repo owner runs CI remotely and configures required checks; (5) record independent sign-offs before claiming completion.

## H. Chronological Execution Record (auditable)

Actual execution progress, separate from the plan in §C. Dates are commit/PR dates (IST) unless marked user-reported; they show when changes existed, not when work began/finished.

| Date | Member | Component | Work completed | Tests/evidence | Status |
|---|---|---|---|---|---|
| 2026-12-14 | Team | Repo | Shared repo initialised (`610cc87`); collaborators added | Files on `main` | Done |
| 2026-12-17 | Member 2 | C++ | Design outline (`7e1e616`, PR #2); CMake scaffold (`b91f66c`, PR #3) | Inspection only at the time | Done (historical) |
| 2026-12-18 | Member 1 | Python | 50-stock stratified universe selection (PR #5 `d97a719`) | Builder-reported; seed 42 | Done (historical) |
| 2026-12-19 | Member 2 | C++ | Core types + buildable `exchange` target (`7ce2eac`, PR #7) | User-reported build; `OrderStatus` lacks `REJECTED` | Done (historical) |
| 2026-12-19…22 | Member 1 | Python | Pipeline/config/Contract 1/downloader (PR #8 `d40c796`); bulk artifacts committed then untracked (PR #11 `34086ea`); CODEOWNERS/PR template (PR #10 part) | `VALIDATION.md` (Python section); §9 checks NOT RUN | Partially Complete |
| 2026-12-21 | Member 2 | C++ | Day 5 OrderBook insertion/best bid-ask (`742c5a3`, PR #9) | Builder `assert` smoke tests (T1–T3) | Done for Day 5 scope |
| 2026-12-21/22 | Member 2 | C++ | Day 6 cancel/FIFO inspection (`fe64605`, PR #10); Day 7 assert checks (PR #12) | Builder asserts T4–T14 | Done for stated scopes; self-tested only |
| 2026-12-24 | Member 2 | C++ | Best-opposing retrieval, `get_order`, `update_order` (`5009539`, `b5ceb39`, `c6481e4`, PR #12) | Builder asserts T15–T29 | Done for OrderBook scope; self-tested only |
| 2026-12-25 | Member 2 | C++ | Initial `MatchingEngine::match_order` (`447e5ce`, PR #13) | Compiled; no repo tests; audit probe only | Implemented (initial); quantity updates Pending |
| 2026-12-25 | Member 2 (audit) | Python | Rebuild verification run (no code change) | 61,997 rows; §9 ad-hoc results in `VALIDATION.md` (Python section) | Evidence recorded; sign-off Pending confirmation |
| 2026-12-25 | Member 2 (audit) | Docs | Documentation audit: READMEs, VALIDATION, design note, compliance matrix, Progress PDF | This file + `reports/Progress.pdf` (uncommitted at audit time) | In progress (working tree) |
| 2026-12-29 local snapshot | Member 3 | Integration | **Absent from the checked-out branch**; later merged PR #17 on `origin/main` adds the bot | No local files; PR #17 builder evidence is recorded separately | Historical local snapshot; remote now Partial |
| 2026-12-25 local snapshot | Member 1 | Backtester | Source was not included in the earlier checkpoint description; current checkout tracks `strategy/main.py`, `backtester/main.py` and tests | Later source inspection and CI evidence supersede this row | Historical record; current implementation Partial |
| 2026-12-29 local snapshot | All | Validation | No independent sign-offs recorded | PR #18 review found issues; no completed re-review | Still Pending |

## I. Current branch correction — 29 December 2026

This section records the state of `integration/week1-engine` at `f3b18d1`.
It supersedes the older C++ status summaries above when they describe the
25 December pre-matching implementation. It does not rewrite the historical
Day 1–8 records.

| Area | Current evidence | Status |
|---|---|---|
| OrderBook | The original 29 `assert` checks cover insertion, best prices, FIFO order, cancellation, opposing-order selection, quantity updates, and empty-level removal. | Locally passed |
| MatchingEngine | `submit()` validates orders, matches across price levels in price-time order, records resting-price fills, updates quantities, removes filled orders, rests limit remainders, expires market remainders, tracks terminal status, and rejects duplicate IDs. | Implemented; locally tested |
| Ownership | `cancel_owned()` checks the connection owner. The current implementation allows same-owner matches; the organiser's self-trade policy is unverified because the supplied Contract 2 specification is absent. | Implemented; locally tested |
| Protocol | `new_order`, `cancel`, and `reset` use newline-delimited JSON. The handler emits acknowledgements, fills, cancellations, errors, and top-five book updates with sequence numbers. | Implemented; locally tested |
| TCP server | The server uses per-client buffers, polling, fragmented-line handling, oversized-line rejection, disconnect persistence, and Windows Winsock support. | Implemented; local TCP test passed |
| CI | `.github/workflows/ci.yml` defines Ubuntu C++, Windows/MSVC C++, and Python jobs; hosted run `52581294018` passed all three jobs on `77b2cda`. | Workflow and hosted result recorded; required-check enforcement unverified |
| Python | Acquisition and Contract 1 export remain implemented. The 25 December rebuild produced 61,997 rows for 50 symbols. | Partially complete |
| Strategy and backtester | `strategy/main.py`, `backtester/main.py`, and their tests are tracked. | Present; local pytest unavailable |
| Bot and session integration | `bots/` is tracked; a session runner/trader component remains unverified. | Partial | Builder-reported bot harness evidence exists; no live-engine/session validation or independent sign-off. | PR #17 `d0256b1`; bot README |
| Contract 2 evidence | `docs/contract2_v1.md` and `docs/schemas/` are absent from the checkout and inspected local refs. | Exact compliance unverified |
| Independent validation | No independent validator sign-off is recorded for any component. | Pending |

Local C++ verification used macOS arm64, Apple clang 21.0.0, CMake 4.3.0, and
localhost socket access. All four CTest entries passed. Python compileall passed;
pytest could not start because the module is not installed in the audit
environment.

## J. Latest remote-state audit — 30 December 2026

This dated addendum records the latest-main state reviewed on 30 December 2026.
Historical branch-specific observations remain in §I and the dated validation
rows.

| Reference | State observed | Interpretation |
|---|---|---|
| Reconciliation branch | `docs/reconcile-main-2026-12-30` based on `77b2cda` | Current documentation working branch created from latest fetched `origin/main`. |
| Latest `origin/main` | `77b2cda` | Includes merged PRs #17–#22 after PR #18: bot files plus four exchange-hardening rounds. |
| PR #18 | Merged 29 Dec 2026 as `bca8aed`; 5 commits, 22 files | The implementation landed, but its recorded Member 3 review identified Contract 2/protocol and CI gaps. No later independent re-review is recorded in the PR comments. |
| PR #17 | Merged 29 Dec 2026 as `d0256b1` | Adds Member 3's `bots/main.py` and `bots/README.md`; builder-reported fake-simulator checks are not independent validation. |
| PRs #19–#22 | Merged 29 Dec 2026 | Harden cancel-ID semantics, 4096-byte framing, UTF-8/character counting and strict JSON behavior. |
| Hosted CI | Run `52581294018` on `77b2cda` | Ubuntu C++, Windows/MSVC C++, and Python jobs all completed successfully on the base commit. This is hosted CI evidence, not independent component sign-off. |

Fresh audit evidence from an archive of `origin/main` at `77b2cda`:

- `cmake -S <archived>/cpp -B <archived>/cpp/build` and `cmake --build <archived>/cpp/build --parallel` completed with all four targets: `exchange`, `engine`, `matching_engine_tests`, and `protocol_tests`.
- `ctest --test-dir <archived>/cpp/build --output-on-failure` passed all four registered tests after the TCP test was rerun with localhost socket access.
- `python3 -m compileall -q <archived>/python <archived>/strategy <archived>/backtester <archived>/bots` passed.

The latest remote source still has these boundaries: `ProtocolHandler` assigns
sequential IDs beginning at 1 and reset returns the counter to 1; the engine
permits same-owner matches; `seen_ids` and `terminal_statuses` are present;
there is no dedicated active-order location index; and `match_order()` remains
a separate helper from stateful `submit()`. These are implementation facts,
not proof of exact organiser-contract compliance. The organiser's self-trade
policy and the exact Contract 2 schemas remain unverified because
`docs/contract2_v1.md` and `docs/schemas/` are absent from the checkout and
all inspected reachable refs.

Current blockers and owners:

| Blocker | Owner | Status / next step |
|---|---|---|
| Session runner/trader implementation and live bot-engine validation are not evidenced | Member 3 / team | Validate the bot against the engine and organiser simulator; document any session component when available. |
| Exact Contract 2 specification/schema comparison | Member 2 + team | Obtain the organiser artifacts and compare the final wire behavior before claiming compliance. |
| Independent sign-off | Assigned validators | Member 3 must independently validate C++; Member 1 must validate the bot; Member 2 must sign off Python when evidence is rerun. |
| Week 1 evidence | Member 1 / Member 2 / team | Add missing worksheet/scenario fixtures, Guide §9 logs, adjustment example and second-source check, or document the agreed equivalent. |
| Submission readiness | Team | Test the final Docker image and every Horizon entrypoint; no Docker build or Horizon execution is evidenced in this audit. |

## Maintenance

- Update the relevant row when meaningful work is completed.
- Record who built and who independently validated each component.
- Add a checkpoint entry at every formal checkpoint.
- Export the updated document as a PDF at each checkpoint.
- Preserve previous checkpoint records.
