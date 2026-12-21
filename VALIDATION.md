# Validation

Validation plan and verification record for the Singularity C++ exchange component (Member 2). Dates use IST (UTC+05:30). Basic assertion-based smoke tests passed locally for Week 1 Day 5 scope; this is builder-run evidence, not independent teammate validation.

**Last updated:** 2026-12-21 (IST)
**Component:** C++ order model / limit order book (Member 2)
**Scope (through Day 5):** resting-order insertion and best bid/ask snapshot. Planned later (Day 6+): FIFO same-price execution, cancellation by order ID, matching, partial fills, execution reports, rejection/validation, order-ID lookup, lifecycle transitions. Out of scope now: Python data pipeline, backtester, market-making bot, session runner, Python–C++ integration.
**Current implementation status:** Day 1 design outline (`7e1e616`); Day 2 scaffold (`b91f66c`); Day 4 core types/buildable target (`7ce2eac`, merged via PR #7 `d072347`); Day 5 `OrderBook` slice (`742c5a3`, `feature/trading-engine`) with `add_order()`, `best_bids()`, `best_asks()` using integer `price_ticks`. No FIFO execution/cancellation/matching/reporting/lookup/lifecycle updates implemented.
**Evidence quality note (Markdown Guide):** expected results below are pre-defined checks (not copied from program output). Actual results include command/output for the builder-run smoke test; reviewer is not independent; no CI/log artifact committed.
**Build verification:** Day 4 build was user-reported on 2026-12-19 IST. Day 5 smoke test was re-run during this audit on 2026-12-21 IST on the current working tree (`742c5a3` baseline + this docs-only audit). Details are in **Evidence / Run Record**.
**Independent validator:** Member 3 — not performed.

## Day-by-Day Validation Record (Days 1–5)

### Day 1 — Order model and design outline

| Field | Record |
|---|---|
| Expected to validate | Design outline covers required order fields, order states and price-time priority. |
| Actually checked | Inspected `docs/trading_engine/order_book_design.md` in commit `7e1e616` and in the current working tree; compared with the handbook lifecycle/concepts and the actual `Order` struct. |
| Commands executed | Documentation inspection: `git show 7e1e616:docs/trading_engine/order_book_design.md`; working-tree file read. No executable test exists for this day. |
| Observed results | Committed note covered order fields, lifecycle states/transitions, quantity invariant and terminal states. It used the field name `price` and did not include explicit price-time-priority steps, FIFO/order-ID design or rejected alternatives. The 21 Dec 2026 IST working-tree update corrects the field to `price_ticks` and adds those design sections (design only). |
| Remains untested / gaps | No order-model code existed on Day 1; no executable priority/lifecycle test; no independent review. |
| Performed by / validation date | Documentation inspection during audit on 21 Dec 2026 IST; source commit dated 17 Dec 2026 IST. Independent validator: not performed. |
| Task status | Implementation: `Pending` (Day 1 is design-only). Testing: `Not Verified`. Documentation: `Partially Complete`. |

### Day 2 — C++ project setup and initial CMake scaffold

| Field | Record |
|---|---|
| Expected to validate | C++ project structure, initial CMake build system and Git workflow/branch structure. |
| Actually checked | Inspected commit `b91f66c`, the initial CMake file and directory scaffold, PR #2 and PR #3 metadata, and repository controls on `main`. |
| Commands executed | `git show --stat --oneline b91f66c`; `git show --stat --oneline 3e903ac`; `git show --stat --oneline efee2a6`; GitHub API inspection of PR #2/#3 dates and reviews. |
| Observed results | `b91f66c` (17 Dec 2026 00:01 IST) added `cpp/CMakeLists.txt` with 0 bytes, `.gitkeep` files in `cpp/include/exchange/`, `cpp/src/`, `cpp/tests/` and an empty design note. PR #2 created 17 Dec 2026 01:59 IST and merged 02:33 IST; PR #3 created 02:51 IST and merged 02:53 IST; branches and PRs were used. A buildable target did not exist until `7ce2eac` on 19 Dec 2026 IST. `.github/CODEOWNERS` and `.github/pull_request_template.md` are absent. GitHub API reports one review record each on PR #2/#3, both by the PR author with state `COMMENTED`; no independent approval is recorded. `main` branch protection could not be read because the GitHub API requires authentication (HTTP 401). |
| Remains untested / gaps | Build at the Day 2 commit (no target); no CI; no independent reviewer; branch-protection setting unverified. |
| Performed by / validation date | Repository/GitHub history inspection during audit on 21 Dec 2026 IST; source commits/PRs dated 17 Dec 2026 IST. Independent validator: not performed. |
| Task status | Implementation: `Partially Complete` (skeleton and Git workflow exist; CMake target buildable only on Day 4). Testing: `Not Verified`. Documentation: `Partially Complete` (root docs exist; missing CODEOWNERS, PR template and component READMEs). |

### Day 3 — Trading engine design note

| Field | Record |
|---|---|
| Expected to validate | Design note covers ordered price levels, FIFO queues, order-ID lookup, integer ticks/quantities and rejected alternatives, consistent with actual code and handbook; distinguish design from implementation. |
| Actually checked | Inspected original `7e1e616` design note, working-tree design note, `order_book.hpp/.cpp` and `types.hpp`. Checked each expected design item and compared it with actual implemented behavior. |
| Commands executed | Documentation/source inspection: `git show origin/main:docs/trading_engine/order_book_design.md`; `git diff -- docs/trading_engine/order_book_design.md`; working-tree file read. No executable test exists for this day. |
| Observed results | Design note covers ordered bid/ask price levels, `std::deque` FIFO design, planned `std::unordered_map` order-ID lookup, integer `price_ticks`/quantities, price-time priority, invariants and rejected alternatives, and labels planned behavior as not implemented. Actual Day 5 code implements only price-level maps, deque append (`push_back`), `add_order()`, `best_bids()`/`best_asks()`; no FIFO removal, ID lookup, cancellation, matching, rejection, or lifecycle transitions. `OrderStatus` lacks `ACCEPTED`/`REJECTED`. |
| Remains untested / gaps | FIFO execution, order-ID lookup, cancellation and matching have no code or tests (Day 6+); no independent review; no architecture/message-contract document. |
| Performed by / validation date | Documentation/source inspection during audit on 21 Dec 2026 IST; original note commit dated 17 Dec 2026 IST. Independent validator: not performed. |
| Task status | Implementation: `Pending` (FIFO/order-ID/cancel/matching are Day 6+). Testing: `Pending`. Documentation: `Partially Complete` (no independent review). |

### Day 4 — Core types and compilable target

| Field | Record |
|---|---|
| Expected to validate | `Order`, `Side`, `OrderStatus` types exist and the C++ `exchange` target compiles. |
| Actually checked | Inspected `types.hpp`, `main.cpp`, `CMakeLists.txt` at `7ce2eac` and in the working tree; checked commit/PR dates; user-reported 19 Dec 2026 IST build success; re-ran build/executable on current working tree on 21 Dec 2026 IST. |
| Commands executed | `git show --stat --oneline 7ce2eac`; `cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/exchange` (audit re-run on 2026-12-21 IST). |
| Observed results | Confirmed `Side::BUY`, `Side::SELL`; `OrderStatus` has `NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED` (no `REJECTED`/`ACCEPTED`); `Order` fields use `int` (`order_id`, `price_ticks`, `original_quantity`, `remaining_quantity`, `sequence_number`, `status`). `7ce2eac` created 19 Dec 2026 02:11 IST; PR #7 created 02:15 IST, merged 02:32 IST (merge `d072347`); GitHub API shows 0 reviews on PR #7. Build on working tree 21 Dec 2026 IST succeeded and printed `All Day 5 tests passed!` (this includes Day 5 files, not only Day 4). |
| Remains untested / gaps | Exact `7ce2eac` commit not rebuilt in isolation during audit; no unit-test framework, no CI, no independent validation; `OrderStatus` lacks `REJECTED` required by the handbook lifecycle; fields use `int` instead of recommended `int64_t`. |
| Performed by / validation date | Build/run originally user-reported 19 Dec 2026 IST; working-tree build re-run during documentation audit 21 Dec 2026 IST. Independent validator: not performed. |
| Task status | Implementation: `Partially Complete` (types and target exist; `REJECTED` state missing). Testing: `Partially Complete` (build verified; no unit tests/independent validation). Documentation: `Partially Complete`. |

### Day 5 — Initial order book

| Field | Record |
|---|---|
| Expected to validate | Resting-order insertion, best bid/ask snapshot using integer `price_ticks`; this validates Day 5 scope only, not Day 6 FIFO or cancellation. |
| Actually checked | Inspected `cpp/include/exchange/order_book.hpp`, `cpp/src/order_book.cpp`, `cpp/src/main.cpp`, `cpp/CMakeLists.txt`; re-ran `cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/exchange` on 2026-12-21 IST (builder-run). |
| Commands executed | `cmake --build cpp/build` then `./cpp/build/exchange` (from repository root). |
| Observed results | Build output: `[ 33%] Building CXX object CMakeFiles/exchange.dir/src/main.cpp.o`, `[ 66%] Linking CXX executable exchange`, `[100%] Built target exchange`. Executable output: `All Day 5 tests passed!` Exit code 0. Assertion smoke tests check: empty book (`best_bids()` and `best_asks()` have no value), inserting two BUY orders at 15000/14800 and `best_bids() == 15000`, inserting two SELL orders at 15500/15200 and `best_asks() == 15200`. User reported the same successful commands/output on 21 Dec 2026 IST. |
| Remains untested / gaps | Tests are basic `assert` assertions: they do not check stored quantities/order presence, FIFO, cancellation, matching, partial fills, execution reports, duplicate/invalid rejection, lifecycle transitions or snapshot depth. `assert` checks are disabled in Release builds with `NDEBUG`. No saved log/CI artifact; no independent validation. FIFO and cancellation are Day 6 and not implemented. |
| Performed by / validation date | Build and run re-executed during documentation audit on 21 Dec 2026 IST; user-reported local verification also 21 Dec 2026 IST. Independent validator Member 3: not performed. |
| Task status | Implementation: `Complete` for Day 5 scope only (`742c5a3`; not independently reviewed). Testing: `Partially Complete` (builder-run smoke only). Documentation: `Partially Complete` (this docs alignment is a local working-tree change, not committed/reviewed). |

## Plan-Day Validation Coverage

Plan-day numbers follow `PDFS/dayByDayTasks.pdf`. This table summarises validation coverage; the detailed Day 1–5 records are above, and task/evidence records are in `PROGRESS.md` §D. Status labels: `Complete`, `Partially Complete`, `Pending`, `Not Verified`.

| Day | Validation evidence recorded here | Status |
|---|---|---|
| 1 | Design-note inspection only; no executable order-model test. | `Partially Complete` |
| 2 | C++/CMake scaffold, Git history and PR metadata inspected; initial `CMakeLists.txt` was empty; no build target at that commit. | `Partially Complete` |
| 3 | Design-note inspection against handbook and actual code; FIFO/order-ID lookup/rejected alternatives documented as planned (not implemented). | `Partially Complete` |
| 4 | Core types inspected; user-reported build 19 Dec 2026 IST; working-tree build re-run 21 Dec 2026 IST; no functional engine test. | `Partially Complete` |
| 5 | Assertion smoke tests for empty book, insertion and best bid/ask passed locally 2026-12-21 IST; exact commands/output below; no FIFO/cancellation/matching tests. | `Partially Complete` |
| 6 | FIFO execution and cancellation by order ID not implemented; no tests run. | `Pending` |
| 7 | Hand-worked insertion/best/FIFO/cancellation tests not completed; only Day 5 smoke checks exist. | `Pending` |
| 8–28 | No validation evidence recorded in this document. | `Not Verified` |

## Acceptance Criteria

These are design targets for the completed component. The Day 5 working-tree slice satisfies only the best-bid/ask and basic insertion checks; the remaining criteria are not yet met or tested.

- Behavior is deterministic for identical inputs and initial state.
- Order fields and lifecycle follow the documented design (`docs/trading_engine/order_book_design.md`) and any team-agreed updates.
- Quantity invariant holds: `original_quantity = executed_quantity + remaining_quantity`.
- Terminal orders (`FILLED`, `CANCELLED`) do not become active again.
- Best bid is highest buy price; best ask is lowest sell price.
- Matching follows price-time priority (FIFO within a price level) once implemented.
- Invalid inputs are rejected with clear errors and do not corrupt book state.

## Planned Test Cases

Expected results are derived from the design rules, not from program output. These cases remain unrun.

| ID | Case | Input / Action | Expected Result | Actual Result | Status |
|---|---|---|---|---|---|
| LOB-EMPTY-001 | Empty book snapshot | Query best bid/ask on a new book | No best bid, no best ask, no active orders | Not run | Not run |
| LOB-INSERT-001 | Resting buy insertion | Insert BUY `id=1, price=100, qty=10` into empty book | Order accepted as `NEW`; best bid = 100/10; best ask = none | Not run | Not run |
| LOB-INSERT-002 | Resting sell insertion | Insert SELL `id=2, price=105, qty=7` after LOB-INSERT-001 | Best bid remains 100/10; best ask = 105/7 | Not run | Not run |
| LOB-MATCH-001 | Full match | Resting SELL 10 @ 100, incoming BUY 10 @ 100 | One fill of 10 @ 100; both orders `FILLED`; book empty | Not run | Not run |
| LOB-MATCH-002 | Partial match | Resting SELL 6 @ 100, incoming BUY 10 @ 100 | Fill 6 @ 100; sell `FILLED`; buy `PARTIALLY_FILLED` with remaining 4 | Not run | Not run |
| LOB-FIFO-001 | FIFO at same price | Resting SELL `id=1` 5 @ 100, then SELL `id=2` 5 @ 100; incoming BUY 6 @ 100 | Fills: `id=1` for 5, then `id=2` for 1; `id=2` remaining 4 | Not run | Not run |
| LOB-CANCEL-001 | Cancel resting order | Resting BUY 10 @ 99, then cancel it | Order becomes `CANCELLED`; remaining unexecuted qty removed; book has no best bid | Not run | Not run |
| LOB-REJECT-001 | Invalid order rejected | Submit order with non-positive price or quantity (exact validation rule TBD) | Order rejected; no book state change | Not run | Not run |

The Day 5 checks in `cpp/src/main.cpp` are separate, smaller smoke assertions using the orders defined there; they do not substitute for the planned comprehensive cases.

## Day 5 Smoke-Test Record

| ID | Smoke check | Actual assertion in `main.cpp` | Observed result | Status |
|---|---|---|---|---|
| SMOKE-EMPTY-001 | Empty book snapshot | `best_bids()` and `best_asks()` have no value on a new `OrderBook` | Assertions passed | Pass (smoke test) |
| SMOKE-INSERT-001 | Buy-order insertion / best bid | Insert two BUY orders (ticks 15000 and 14800); `best_bids().value() == 15000` | Assertion passed | Pass (smoke test) |
| SMOKE-INSERT-002 | Sell-order insertion / best ask | Insert two SELL orders (ticks 15500 and 15200); `best_asks().value() == 15200` | Assertion passed | Pass (smoke test) |

These assertions check basic empty-book, insertion, and best-price behaviour only. They do not verify stored quantities, FIFO execution, cancellation, matching, duplicate rejection, invalid-input rejection, quantity invariants, or lifecycle transitions.

## Evidence / Run Record

### Day 4 Build Record (2026-12-19 IST, user-reported)

| Field | Value |
|---|---|
| Date run | 2026-12-19 (IST, user-reported) |
| Environment | macOS (user-reported), AppleClang 21.0.0, C++17 |
| Commands reported | `g++ -std=c++17 -I include src/main.cpp -o exchange`; `cmake -S . -B build`; `cmake --build build` |
| Commit reference | `7ce2eac` (merged via PR #7 `d072347`) |
| Independent validator | Member 3 — not performed |
| Observed output | User reported successful build; `[100%] Built target exchange` observed. No functional test output. |
| Evidence / gap | No saved log/CI artifact; builder-reported only. |

### Day 5 Smoke Run (2026-12-21 IST, builder-run, re-executed this audit)

| Field | Value |
|---|---|
| Date run | 2026-12-21 IST |
| Working directory | Repository root (`/Users/ronakchakrawati/Desktop/CODES/PROJECTS /singularity`) |
| Commands | `cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/exchange` |
| Observed output | `[100%] Built target exchange` / `All Day 5 tests passed!` (exit code 0) |
| Commit reference | `742c5a3` (`feature/trading-engine`), Day 5 scope |
| Scope | Assertion smoke tests in `cpp/src/main.cpp`: empty book, BUY insertion/best bid, SELL insertion/best ask |
| Independent validator | Member 3 — not performed |
| Evidence / gap | No saved log/CI artifact; smoke-only (no FIFO/cancel/matching/rejection tests). |

## Notes

- Add new rows when tests are implemented; do not overwrite prior run records.
- Build-verification entries (compile and CMake configure/build) do not count as functional validation of order book behaviour.
- Day 5 `assert`-based checks are smoke tests only; they do not count as a comprehensive unit-test suite or independent validation.
- Record actual command, output, commit and validator for every executed test.
- Any execution-price, time-in-force, or self-trade policy decision must be documented before related tests are marked passing.
- Exact completion dates for work before the recorded commits are not independently verified; commit/PR dates show when changes existed, not when work started or finished.
