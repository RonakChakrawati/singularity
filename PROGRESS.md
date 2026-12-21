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
| Current overall status | **Recorded plan days:** Day 1–5, with separate records in §D. **Member 2 (C++):** Day 1 design outline (`7e1e616`, 17 Dec 2026 IST), Day 2 C++/CMake scaffold (`b91f66c`, 17 Dec 2026 IST), Day 4 core types and buildable target (`7ce2eac`, 19 Dec 2026 IST; merged via PR #7, `d072347`), and Day 5 `OrderBook` resting insertion / best-price snapshot plus smoke tests (uncommitted working tree; local build and run re-executed on 21 Dec 2026 IST, output `All Day 5 tests passed!`). **Member 1:** base universe selection on `main` via PR #5 (`d97a719`, 18 Dec 2026 IST); additional draft pipeline work is only on unmerged `origin/ui`. **Member 3:** no files, commits or PRs found — `Not Verified`. **Gaps:** Day 3 design note content is updated in the uncommitted working tree; FIFO, cancellation, matching, execution reports, formal unit tests and independent validation are not implemented; `main` protection is not verifiable from this clone; no formal checkpoint date is confirmed. |

## B. Team Progress

| Member | Assigned Component | Work Completed | Current Status | Next Task |
|---|---|---|---|---|
| Member 1 | NSE data pipeline, cleaning, corporate actions, backtester, strategy research, analytics | **Merged to `main` via PR #5 (`d97a719`, merged 18 Dec 2026 IST):** stratified universe selection from NIFTY 500 (`python/Research/sampling.py`, `python/Research/sampling_methodology.md`, `python/data/nifty50_sample.csv`): 50 companies, seed 42, all Series `EQ`. **Unmerged draft on `origin/ui` (19 Dec 2026 IST, not on `main`):** `config/data.yaml`, `docs/data_info/data_contract.md`, `docs/data_info/decisions.md`, `python/design_note.md`, `python/VALIDATION.MD`, data source note, raw historical CSVs, `data/processed/prices.csv`, downloader scripts and a schema-check stub. These drafts are not reviewed or independently validated. | `Partially Complete` — base selection merged; further pipeline work unmerged and includes hard-coded Windows paths and committed raw/processed data. | Merge reviewed pipeline work through a PR; fix paths and non-ISO dates; verify Contract 1 on `main`; add source date/provenance and survivorship note. |
| Member 2 | Order model, limit order book, matching engine, order lifecycle, execution reports, C++ tests | **Day 1 (`7e1e616`, 17 Dec 2026 IST):** order fields, lifecycle states (`NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`), transitions and quantity invariant documented. **Day 2 (`b91f66c`, 17 Dec 2026 IST):** C++/CMake scaffold with empty `cpp/CMakeLists.txt`, component directories and `.gitkeep` files. **Day 4 (`7ce2eac`, 19 Dec 2026 IST; merged via PR #7 `d072347`):** `Side`, `OrderStatus`, `Order` types, initial `main.cpp`, CMake 3.16 / C++17 `exchange` target and build-artifact ignores. **Day 5 (uncommitted working tree; reported local verification 21 Dec 2026 IST):** `OrderBook` with bid/ask price-level maps keyed by integer `price_ticks`, `std::deque<Order>` per level, `add_order()`, `best_bids()`/`best_asks()` returning `std::optional<int>`, updated CMake target and assertion-based smoke tests in `main.cpp`. **Audit documentation update (21 Dec 2026 IST, uncommitted):** design note now documents price-time priority, FIFO queue design, order-ID lookup design, invariants and rejected alternatives while keeping planned and implemented functions separate. | `Partially Complete` — Days 1–5 C++ slice implemented; Day 5 uncommitted; testing is smoke-only; no independent validation. | Commit Day 5 work in a PR; obtain Member 3 review; implement Day 6 FIFO behavior and cancellation by order ID after the Day 5 boundary; choose and wire a formal C++ test framework. |
| Member 3 | Market-making bot, noise/informed traders, risk controls, session runner, Python–C++ integration | `Not Verified` — no Member 3 commits, files or merged PR are visible in the repository. | `Not Verified` | Report actual status; agree the exchange contract with Member 2; create the Python skeleton/environment. |

## C. 28-Day Plan Status

Plan-day numbers follow `PDFS/dayByDayTasks.pdf`; this is a status record, not a replacement for the agreed 28-day plan. `Not Verified` means no evidence is recorded here; it does not prove that no work happened elsewhere. Builder-run checks are not independent validation.

| Day | Focus from the 28-day plan | Recorded status | Evidence / gap |
|---|---|---|---|
| 1 | Shared repository, roles and validators; data source/universe selection; order fields/states/priority outline; bot/session sketch | `Partially Complete` | Repo initialization (`610cc87`, 14 Dec 2026 IST); roles/validators in project docs; Member 1 base universe selection merged via PR #5 (`d97a719`, 18 Dec 2026 IST); Member 2 order fields/lifecycle outline (`7e1e616`, 17 Dec 2026 IST). Member 3 sketch `Not Verified`; design note price-time-priority detail added only in uncommitted audit update. See §D Day 1. |
| 2 | C++/CMake skeleton and branch-based contribution; Python skeleton; component folders, README files, `.gitignore`, CODEOWNERS, PR template and protected `main` | `Partially Complete` | C++ skeleton (`b91f66c`, 17 Dec 2026 IST) had empty `CMakeLists.txt`; top-level docs/`VALIDATION.md`/`.gitignore` (`7e1e616`); Member 2 identity and branch workflow used. CODEOWNERS, PR template, branch-protection proof, per-component READMEs and Member 3 skeleton `Not Verified`. See §D Day 2. |
| 3 | Design notes for ordered price levels, FIFO queues, order-ID lookup and integer ticks; architecture/Python–C++ message contract; assigned issues | `Partially Complete` | `7e1e616` recorded order fields/states/invariants only. Audit update (21 Dec 2026 IST, uncommitted) adds ordered price levels, FIFO design, order-ID lookup design, price-time priority, invariants and rejected alternatives to `docs/trading_engine/order_book_design.md`; these designs are not implemented except price-level/deque storage. Message contract, issues and Member 3 note `Not Verified`. Unmerged Member 1 Contract 1 draft exists on `origin/ui`. See §D Day 3. |
| 4 | `Order`/`Side`/`Status` types and compilable C++ target; JSON Lines prototype; design review and Git hygiene | `Partially Complete` | `7ce2eac` (19 Dec 2026 IST, merged via PR #7 `d072347`) adds core types, initial `main.cpp`, CMake 3.16/C++17 `exchange` target and build ignores; user-reported build successful on 19 Dec 2026 IST and working-tree build re-run 21 Dec 2026 IST. `OrderStatus` lacks `REJECTED`; PR #7 has no GitHub review; Member 3 JSON Lines prototype, formal design review and CI `Not Verified`. See §D Day 4. |
| 5 | Resting-order insertion and best bid/ask snapshot with integer ticks; data-schema parsing; session loop/noise trader; data assumptions | `Partially Complete` | Member 2 Day 5 slice is complete for its scope in the uncommitted working tree and smoke tests pass locally (21 Dec 2026 IST); FIFO/cancellation/matching are Day 6+ and not implemented. Member 1 parser/assumptions are not on `main`; Member 3 session/noise-trader work `Not Verified`. See §D Day 5. |
| 6 | FIFO queues and cancellation by order ID; data checks; parser errors; small PR with independent validation | `Pending` | Not implemented or independently validated here. `std::deque<Order>` stores insertion order, but no FIFO execution or cancellation is implemented; preserve the Day 5/Day 6 boundary. |
| 7 | Hand-worked insertion/best/FIFO/cancellation tests; data quality report; Python→C++ demo; Week 1 gate and Progress PDF | `Pending` | Only Day 5 insertion/best-price smoke assertions exist. FIFO/cancellation cases, data quality report, integration demo, Week 1 tag and Progress PDF are not recorded. |
| 8–28 | Later planned days in `PDFS/dayByDayTasks.pdf` | `Not Verified` | No implementation, test or validation evidence recorded for Days 8–28 in the repository. |

## D. Day-by-Day Records — Days 1–5

These are separate records for Days 1–5 inside the team progress document (not separate daily Progress PDFs). Plan tasks are taken from `PDFS/dayByDayTasks.pdf`; handbook references use `PDFS/Singularity_Final_Team_Handbook.pdf`. Dates use IST (UTC+05:30). Commit and PR dates show when a change existed; they do not prove when work began or finished. Where that date is not known, the record says `Exact completion date not independently verified`.

### Day 1 — Order model and initial design outline

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** sketch order fields, states and price-time priority; outline the exchange design note.
- **Member 1 (Python):** read Git + Data Guide; choose 50+ stock universe, window, primary source and second-source validation; download one daily file manually and inspect it.
- **Member 3 (Python + integration):** sketch bot observations/actions, participant types and session flow.
- **Team:** create one shared GitHub repo and invite collaborators (no per-member fork needed); confirm roles and validators.

| Field | Record |
|---|---|
| Day | Day 1 |
| Actual work completed | **Member 2:** `docs/trading_engine/order_book_design.md` committed in `7e1e616` with order fields, lifecycle states/transitions, quantity invariant and terminal states; the working-tree audit update (21 Dec 2026 IST) corrects the price field to `price_ticks` and adds explicit price-time priority, FIFO/order-ID design, invariants and rejected alternatives (design only, not matching implementation). **Team/Member 1:** shared repo initialized in `610cc87` (14 Dec 2026 IST) with `LICENSE` and first `README.md`; roles and validation ring documented in project docs (`7e1e616`). Member 1 base universe selection later merged on `main` via PR #5 (`d97a719`, 18 Dec 2026 IST). Source/window drafts exist only on unmerged `origin/ui`. **Member 3:** no evidence (`Not Verified`). |
| Date and date confidence | `610cc87` created 14 Dec 2026 20:21 IST; `7e1e616` created 17 Dec 2026 01:55 IST; PR #2 created 17 Dec 2026 01:59 IST and merged 17 Dec 2026 02:33 IST. `Exact completion date not independently verified`; audit documentation update made 21 Dec 2026 IST in uncommitted working tree. |
| Files affected | `README.md`, `PROGRESS.md`, `VALIDATION.md`, `.gitignore`, `docs/trading_engine/order_book_design.md` (Day 1/2 docs commits); audit update touches `docs/trading_engine/order_book_design.md`. |
| Relevant commit / PR | `610cc87` (initial repo), `b91f66c` (scaffold, 17 Dec 2026 IST), `7e1e616` (design/docs, 17 Dec 2026 IST); PR #2 (`3e903ac`, merged 17 Dec 2026 IST). |
| Status | Implementation: `Pending` (no order-model code expected on Day 1; core types implemented on Day 4). Testing: `Not Verified` (no test evidence). Documentation: `Partially Complete` — committed note covered fields/states/invariants; detailed price-time priority and design alternatives were added only in the uncommitted 21 Dec 2026 IST audit update. |
| Remaining work | Commit and review the design note update; obtain Member 3 sketch and confirm team contract; merge/fix Member 1 source documentation; confirm repository collaborators and roles. |

### Day 2 — C++ project setup and initial CMake scaffold

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** create the C++/CMake skeleton; configure Git identity; make a small branch-based contribution.
- **Member 1 (Python):** record source, retrieval date, universe rationale and adjustment convention; check source terms/rate limits and inspect columns.
- **Member 3 (Python):** create Python skeleton/environment; configure Git identity; make a small branch-based contribution.
- **Team:** add component folders, README files, `.gitignore`, CODEOWNERS, PR template and top-level `VALIDATION.md`; protect `main` with PR + one approval.

| Field | Record |
|---|---|
| Day | Day 2 |
| Actual work completed | **Member 2:** commit `b91f66c` (17 Dec 2026 00:01 IST) added `cpp/CMakeLists.txt` (empty, 0 bytes), `cpp/include/exchange/.gitkeep`, `cpp/src/.gitkeep`, `cpp/tests/.gitkeep` and an empty `docs/trading_engine/order_book_design.md`; `7e1e616` (01:55 IST) added project docs, root `VALIDATION.md` and `.gitignore`. Commits use the configured GitHub noreply identity; work used branches and PRs (#2 and #3 merged 17 Dec 2026 IST). A buildable CMake target did not exist on Day 2; it arrived in `7ce2eac` on Day 4. **Other:** Member 1 base sampling files merged via PR #5 (`d97a719`, merged 18 Dec 2026 IST); source/retrieval docs only on unmerged `origin/ui`. Member 3 skeleton/environment `Not Verified`. Missing from `main`: `.github/CODEOWNERS`, `.github/pull_request_template.md`, per-component READMEs; `.gitignore` lacks Python venv/notebook/raw-data rules; `main` protection could not be verified from this clone. |
| Date and date confidence | `b91f66c` created 17 Dec 2026 00:01 IST; `7e1e616` created 17 Dec 2026 01:55 IST; PR #2 created 01:59 IST and merged 02:33 IST 17 Dec 2026; PR #3 created 02:51 IST and merged 02:53 IST 17 Dec 2026 (includes `061f76e` docs update at 02:41 IST). `Exact completion date not independently verified`; repository inspection performed 21 Dec 2026 IST. |
| Files affected | `cpp/CMakeLists.txt`, `cpp/include/exchange/.gitkeep`, `cpp/src/.gitkeep`, `cpp/tests/.gitkeep`, `docs/trading_engine/order_book_design.md`, `.gitignore`, `README.md`, `PROGRESS.md`, `VALIDATION.md`; later Day 4 commit `7ce2eac` made `cpp/CMakeLists.txt` buildable. |
| Relevant commit / PR | `b91f66c`, `7e1e616`; PR #2 (`3e903ac`), PR #3 (`efee2a6`). |
| Status | Implementation: `Partially Complete` — structure and Git workflow established; initial `CMakeLists.txt` was empty and the buildable target arrived on Day 4; repository controls incomplete. Testing: `Not Verified` — no build target at the Day 2 commit and no CI evidence. Documentation: `Partially Complete` — top-level docs exist; component READMEs, CODEOWNERS and PR template missing; audit updated root docs on 21 Dec 2026 IST. |
| Remaining work | Add CODEOWNERS, PR template and per-component READMEs; complete `.gitignore`; confirm `main` protection; merge reviewed Member 1 source docs; obtain Member 3 Python skeleton/environment. |

### Day 3 — Trading engine design note

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** write design note covering ordered price levels, FIFO queues, order-ID lookup, integer ticks/quantities; note rejected alternatives.
- **Member 1 (Python):** define schema: `date, ticker, open, high, low, close, volume`; ISO dates; `EQ` series; numeric types.
- **Member 3 (Python + integration):** write design note for JSON Lines interface, session runner and participant separation; bot must not edit the book directly.
- **Team:** agree architecture and Python↔C++ message contract before parallel implementation; create assigned issues.

| Field | Record |
|---|---|
| Day | Day 3 |
| Actual work completed | **Member 2:** original `docs/trading_engine/order_book_design.md` in `7e1e616` covered order fields, lifecycle states/transitions and invariants only. The audit update (21 Dec 2026 IST, uncommitted) adds the Day 3 design content: ordered bid/ask price levels, `std::deque` FIFO queue design, planned order-ID lookup (`std::unordered_map` design, not implemented), integer `price_ticks`/quantities, price-time priority, invariants and rejected alternatives, with implemented versus planned functions separated. **Other:** Member 1 draft Contract 1 and decisions exist only on unmerged `origin/ui` (`docs/data_info/data_contract.md`, `docs/data_info/decisions.md`, status `proposed`); the unmerged `data/processed/prices.csv` uses `DD-MM-YYYY` dates inconsistent with the ISO-date contract. Member 3 design note, agreed architecture/message contract and assigned issues are `Not Verified`. |
| Date and date confidence | Original design note committed in `7e1e616` created 17 Dec 2026 01:55 IST; audit design-note update made 21 Dec 2026 IST in the uncommitted working tree. `Exact completion date not independently verified`; the audit update is not yet committed or independently reviewed. |
| Files affected | `docs/trading_engine/order_book_design.md` (committed original in `7e1e616`; uncommitted working-tree update); unmerged `origin/ui` files `docs/data_info/data_contract.md`, `docs/data_info/decisions.md`, `config/data.yaml`, `python/data_pipeline/validation/schema_checks.py`. |
| Relevant commit / PR | `7e1e616`; PR #2 (`3e903ac`). The 21 Dec 2026 IST audit update has no commit or PR yet. |
| Status | Implementation: `Pending` for FIFO execution and order-ID lookup (only price-level storage and `std::deque` containers exist in Day 5 code; no lookup index or FIFO removal). Testing: `Pending` — no FIFO/order-ID tests run. Documentation: `Partially Complete` — design note now covers all expected Day 3 design sections in the uncommitted working tree; not committed or independently reviewed; message contract and Member 3 note missing. |
| Remaining work | Commit and review design note update; freeze architecture and Python↔C++ message contract with Member 3; create assigned issues; merge/fix Member 1 data contract and its date format; add Member 3 design note. |

### Day 4 — Core C++ types and compilable target

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** implement `Order`, `Side`, `OrderStatus`; establish a compilable C++ exchange target.
- **Member 1 (Python):** build small-sample downloader; preserve raw files unchanged; skip existing downloads, retry failures and log failures.
- **Member 3 (Python + integration):** prototype JSON Lines (Python request, C++ structured response); reserve `stdout` for protocol and `stderr` for diagnostics.
- **Team:** review design notes; keep secrets, raw downloads, build output and virtual environments out of Git.

| Field | Record |
|---|---|
| Day | Day 4 |
| Actual work completed | **Member 2:** commit `7ce2eac` (19 Dec 2026 02:11 IST; merged via PR #7 on 19 Dec 2026 02:32 IST) added `cpp/include/exchange/types.hpp` with `Side::BUY`/`Side::SELL`, `OrderStatus` (`NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`), `Order` with `int` fields (`order_id`, `side`, `price_ticks`, `original_quantity`, `remaining_quantity`, `sequence_number`, `status`), initial `cpp/src/main.cpp`, CMake 3.16 / C++17 `exchange` target with include directory, and `.gitignore` build-artifact ignores; it also changed `PROGRESS.md` and `VALIDATION.md`. User reported compile/build success on 19 Dec 2026 IST. Gaps: `OrderStatus` has no `REJECTED` state (the handbook lifecycle includes `NEW -> REJECTED`); fields use `int` rather than the handbook sketch's `int64_t`; PR #7 has 0 GitHub reviews; no formal test framework or CI. **Other:** only unmerged `origin/ui` has Member 1 downloader scripts (`python/data_pipeline/acquisition/downloader.py`, `downloader_sample.py`) with hard-coded Windows paths and committed raw/processed CSVs under `data/raw/Historical/` and `data/processed/prices.csv`, conflicting with the rule to keep raw downloads out of Git. Member 3 JSON Lines prototype `Not Verified`. PR #7 also added the duplicate `.github/.github/copilot-instructions.md` on `main`. |
| Date and date confidence | `7ce2eac` created 19 Dec 2026 02:11 IST; PR #7 created 19 Dec 2026 02:15 IST and merged 19 Dec 2026 02:32 IST (merge `d072347`). User-reported build verification date 19 Dec 2026 IST. `Exact completion date not independently verified`; audit build re-run on current working tree made 21 Dec 2026 IST (includes Day 5 files). |
| Files affected | `cpp/include/exchange/types.hpp`, `cpp/src/main.cpp`, `cpp/CMakeLists.txt`, `.gitignore`, `PROGRESS.md`, `VALIDATION.md`; unmerged `origin/ui` downloader/data files as listed above. |
| Relevant commit / PR | `7ce2eac`; PR #7 (`d072347`). |
| Status | Implementation: `Partially Complete` — `Order`, `Side`, `OrderStatus` and buildable target exist and compile; `OrderStatus` omits `REJECTED` and types use `int` rather than recommended `int64_t`. Testing: `Partially Complete` — user-reported build successful on 19 Dec 2026 IST; audit re-ran working-tree build 21 Dec 2026 IST, but that build includes Day 5 files; no unit tests, CI or independent validation. Documentation: `Partially Complete` — root docs updated; no formal design-review record or validation sign-off. |
| Remaining work | Add/review `REJECTED` state when editing the engine; choose and wire a formal C++ test framework; obtain Member 3 review and JSON Lines prototype; remove raw data/hard-coded paths from `origin/ui` before merging; clean duplicate `.github/.github/`. |

### Day 5 — Initial order book

**Official planned task (`dayByDayTasks.pdf`)**
- **Member 2 (C++):** implement resting-order insertion and best bid/ask snapshot using integer ticks. Day 6 FIFO execution and cancellation are outside Day 5 and remain pending.
- **Member 1 (Python):** parse old/new headers into the seven-column schema; keep `EQ` series; normalize symbol/date.
- **Member 3 (Python + integration):** create session loop/event-log format and one noise-trader action.
- **Team:** record split, bonus, dividend, ticker-change and date-coverage assumptions.

| Field | Record |
|---|---|
| Day | Day 5 |
| Actual work completed | **Member 2:** uncommitted working tree on `feature/trading-engine` adds `cpp/include/exchange/order_book.hpp` and `cpp/src/order_book.cpp` with `OrderBook` using `std::map<int, std::deque<Order>> asks` (ascending) and `std::map<int, std::deque<Order>, std::greater<int>> bids` (descending); `add_order()` appends an order to the side/price deque; `best_bids()` and `best_asks()` return `std::optional<int>` or `std::nullopt`. `cpp/CMakeLists.txt` adds `src/order_book.cpp`; `cpp/src/main.cpp` has assertion-based smoke tests for empty book, BUY insertion/highest bid and SELL insertion/lowest ask. Integer `price_ticks` are used as map keys. `add_order()` does not validate side, price, quantity or duplicate IDs; no FIFO execution, cancellation, matching, partial fills, execution reports, order-ID lookup, lifecycle updates, order types, time-in-force or self-trade policy is implemented. **Other:** Member 1 parser/normalizer is not on `main`; unmerged `origin/ui` has draft data contract/config/decisions and a `schema_checks.py` stub, with non-ISO dates in its processed CSV; Member 3 session/noise-trader work is `Not Verified`. Team data assumptions exist only as proposed decisions on unmerged `origin/ui`; ticker-change mapping is missing. |
| Date and date confidence | Reported local verification date: 21 Dec 2026 IST (user-reported build and run). Build and executable were re-run during the documentation audit on 21 Dec 2026 IST with output `All Day 5 tests passed!`. Day 5 files are uncommitted, so there is no GitHub commit date for this work; `Exact completion date not independently verified beyond the reported local verification date`. |
| Files affected | `cpp/include/exchange/order_book.hpp`, `cpp/src/order_book.cpp`, `cpp/src/main.cpp`, `cpp/CMakeLists.txt`, `docs/trading_engine/order_book_design.md`; uncommitted docs update in `PROGRESS.md`, `VALIDATION.md`, `README.md`. |
| Relevant commit / PR | No commit or PR exists for the Day 5 files (working tree on `feature/trading-engine`, branch tip `98d2390` already merged to `main` via PR #7 `d072347`). Day 4 predecessor `7ce2eac`; no PR for Day 5 or the 21 Dec 2026 IST documentation update. |
| Status | Implementation: `Complete` for the Day 5 scope only (resting insertion, best-price snapshots, integer ticks) in the uncommitted working tree; not committed or reviewed. Testing: `Partially Complete` — assertion smoke tests passed locally on 21 Dec 2026 IST; no formal unit tests, no independent validation, and FIFO/cancellation/matching tests are not implemented. Documentation: `Partially Complete` — design note, `VALIDATION.md`, `README.md` and `PROGRESS.md` updated in the uncommitted working tree; no saved log file and no commit reference. |
| Remaining work | Commit Day 5 work in a small PR and obtain Member 3 review; add a formal C++ test framework; complete Day 6 FIFO execution and cancellation by order ID next; merge/fix Member 1 parser and assumptions; obtain Member 3 session/noise-trader work. |

## E. Validation Record

Validation ring: Member 1 is validated by Member 2; Member 2 by Member 3; Member 3 by Member 1. `Not Verified` means no independent review or validation result has been recorded; builder-run checks are recorded separately in `VALIDATION.md`.

| Component | Built By | Validated By | Validation Result | Evidence |
|---|---|---|---|---|
| C++ exchange engine | Member 2 — Day 1 outline, Day 2 scaffold, Day 4 core types / CMake target, Day 5 resting insertion / best bid-ask snapshot with smoke checks; Day 3 design note updated in working tree | Member 3 — review not performed | `Not Verified` — builder-run build and Day 5 assertion smoke tests passed locally (21 Dec 2026 IST); no independent review and no comprehensive unit-test suite | Commits `b91f66c`, `7e1e616`, `7ce2eac`; PR #2, PR #7; uncommitted Day 5 files on `feature/trading-engine`; exact commands/output in `VALIDATION.md` |
| NSE data pipeline / backtester | Member 1 — base universe selection merged via PR #5 (`d97a719`); additional draft pipeline work only on unmerged `origin/ui` | Member 2 — review not performed | `Not Verified` — Member 1 self-checks recorded in unmerged `python/VALIDATION.MD`; no merged downloader/parser/checks, no independent review, no backtester | `d97a719` (`python/Research/sampling.py`, `python/Research/sampling_methodology.md`, `python/data/nifty50_sample.csv`); unmerged `origin/ui` draft files listed in §D |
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
| Week 1 Day 5 C++ order book slice (uncommitted on `feature/trading-engine`) | Reported local verification 21 Dec 2026 IST; audit re-run 21 Dec 2026 IST | Added `OrderBook` with bid/ask price-level maps keyed by `price_ticks`, `std::deque<Order>` queues, descending bids, ascending asks, `add_order()`, `best_bids()`/`best_asks()`, CMake update and assertion smoke tests; `cmake --build cpp/build` and `./cpp/build/exchange` output `All Day 5 tests passed!` | Commit/PR, independent review, formal tests; Day 6 FIFO behavior and cancellation by order ID; matching, execution reports, Python pipeline and simulation/integration | Not produced — not a formal checkpoint |
| No formal checkpoint recorded | `Not Verified` | — | Organiser checkpoint date and Progress PDF remain unconfirmed | Not produced |

## G. Current Blockers and Next Actions

| Blocker | Owner | Next Action |
|---|---|---|
| Execution-price, time-in-force/remainder and self-trade policies unresolved | Team | Record agreed decisions before implementing crossing logic |
| C++ test framework not chosen (GoogleTest or Catch2) | Member 2 | Choose one and wire it into CMake; current Day 5 checks are basic `assert`-based smoke tests in `main.cpp`, not a unit-test suite |
| Tick conversion and displayed price/quantity units not agreed | Member 1 with Member 2 | Agree and document the convention; implementation currently uses integer `price_ticks` as map keys |
| Python–C++ request/response contract not frozen | Member 3 with Member 2 | Document fields, errors, sequence ownership and protocol version |
| `main` protection, CODEOWNERS and PR template not verified/absent | Team | Add repository controls and verify `main` protection on GitHub |
| Member 3 progress `Not Verified`; Member 1 draft pipeline work unmerged | Member 3, Member 1 | Report Member 3 status; open a reviewed PR for Member 1's pipeline after fixing hard-coded paths, ISO date output and removing committed raw data |
| Formal checkpoint dates `Not Verified` | Team | Obtain them from the organiser or the 28-day plan before the next Progress PDF |

Next few actions: commit the Day 5 C++ work and documentation update in a small PR and get Member 3 review; then complete Day 6 (FIFO behavior at each price level and cancellation by order ID); choose and wire a formal C++ test framework into CMake; resolve the documented policy decisions before crossing logic; implement matching and execution reports; merge reviewed Member 1 pipeline work and fix its path/date/raw-data issues; obtain Member 3 status and freeze the exchange contract.

## Maintenance

- Update the relevant row when meaningful work is completed.
- Record who built and who independently validated each component.
- Add a checkpoint entry at every formal checkpoint.
- Export the updated document as a PDF at each checkpoint.
- Preserve previous checkpoint records.
