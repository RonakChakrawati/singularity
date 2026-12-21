# Validation

Validation plan and verification record for the Singularity C++ exchange component (Member 2). Dates use IST (UTC+05:30). Basic assertion-based checks passed locally for Week 1 Day 5 and Day 6 scope; this is builder-run evidence (Day 6 user-reported), not independent teammate validation.

**Last updated:** 2026-12-21 (IST)
**Component:** C++ order model / limit order book (Member 2)
**Scope (through Day 6):** Day 5 resting-order insertion (including FIFO insertion via `std::deque<Order>` + `push_back()`) and best bid/ask snapshot; Day 6 FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID across BUY/SELL sides, empty price-level removal, and FIFO preservation after cancellation. Planned later (Day 7+): hand-worked verification (including the pending Day 7 cases below) and formal unit tests, FIFO trade execution/matching, partial fills, execution reports, rejection/validation, dedicated order-ID lookup index, full lifecycle transitions (including setting `CANCELLED`). Out of scope now: Python data pipeline, backtester, market-making bot, session runner, Python–C++ integration.
**Current implementation status:** Day 1 design outline (`7e1e616`); Day 2 scaffold (`b91f66c`); Day 4 core types/buildable target (`7ce2eac`, merged via PR #7 `d072347`); Day 5 `OrderBook` slice (`742c5a3`, `feature/trading-engine`) with `add_order()` (FIFO insertion using `std::deque<Order>` and `push_back()`), `best_bids()`, `best_asks()` using integer `price_ticks`; Day 6 local uncommitted working-tree changes on top of `d10b31c` add `get_order_ids(Side, int price_ticks)` (FIFO queue-order inspection), `cancel_order(int order_id)` (linear scan of bid/ask maps and deques, empty price-level removal, FIFO preservation after cancellation). The committed `d10b31c` (current `HEAD`) is a documentation and repository-hygiene update only and adds no C++ behavior. No FIFO trade execution/matching, partial fills, execution reports, lifecycle status transitions (cancellation does not set `OrderStatus::CANCELLED`), or dedicated order-ID lookup index implemented.
**Evidence quality note (Markdown Guide):** expected results below are pre-defined checks (not copied from program output). Actual results include command/output for the Day 5 builder-run smoke test and user-reported Day 6 local run; reviewer is not independent; tests are assertion-based checks in `main.cpp` (not a formal unit-test framework); no CI/log artifact committed.
**Build verification:** Day 4 build was user-reported on 2026-12-19 IST. Day 5 smoke test was re-run during this audit on 2026-12-21 IST on a working tree whose C++ sources matched `742c5a3`. Day 6 local build/run was user-reported on 2026-12-21 IST on the current working tree containing uncommitted Day 6 C++ changes; it was not independently re-run or validated during this documentation update. Details are in **Evidence / Run Record**.
**Independent validator:** Member 3 — not performed (user-reported scheduling constraint: heavily occupied, may begin contributing after Week 2; validation responsibility unchanged).

## Day-by-Day Validation Record (Days 1–6)

### Day 1 — Order model and design outline

| Field | Record |
|---|---|
| Expected to validate | Design outline covers required order fields, order states and price-time priority. |
| Actually checked | Inspected `docs/trading_engine/order_book_design.md` in commit `7e1e616` and the current design note (update committed in `d10b31c`); compared with the handbook lifecycle/concepts and the actual `Order` struct. |
| Commands executed | Documentation inspection: `git show 7e1e616:docs/trading_engine/order_book_design.md`; working-tree file read. No executable test exists for this day. |
| Observed results | Committed note covered order fields, lifecycle states/transitions, quantity invariant and terminal states. It used the field name `price` and did not include explicit price-time-priority steps, FIFO/order-ID design or rejected alternatives. The 21 Dec 2026 IST documentation update (committed in `d10b31c`) corrects the field to `price_ticks` and adds those design sections (design only). |
| Remains untested / gaps | No order-model code existed on Day 1; no executable priority/lifecycle test; no independent review. |
| Performed by / validation date | Documentation inspection during audit on 21 Dec 2026 IST; source commit dated 17 Dec 2026 IST. Independent validator: not performed. |
| Task status | Implementation: `Pending` (Day 1 is design-only). Testing: `Not Verified`. Documentation: `Partially Complete`. |

### Day 2 — C++ project setup and initial CMake scaffold

| Field | Record |
|---|---|
| Expected to validate | C++ project structure, initial CMake build system and Git workflow/branch structure. |
| Actually checked | Inspected commit `b91f66c`, the initial CMake file and directory scaffold, PR #2 and PR #3 metadata, and repository controls on `main`. |
| Commands executed | `git show --stat --oneline b91f66c`; `git show --stat --oneline 3e903ac`; `git show --stat --oneline efee2a6`; GitHub API inspection of PR #2/#3 dates and reviews. |
| Observed results | `b91f66c` (17 Dec 2026 00:01 IST) added `cpp/CMakeLists.txt` with 0 bytes, `.gitkeep` files in `cpp/include/exchange/`, `cpp/src/`, `cpp/tests/` and an empty design note. PR #2 created 17 Dec 2026 01:59 IST and merged 02:33 IST; PR #3 created 02:51 IST and merged 02:53 IST; branches and PRs were used. A buildable target did not exist until `7ce2eac` on 19 Dec 2026 IST. At the original Day 2 checkpoint, `.github/CODEOWNERS` and `.github/pull_request_template.md` were absent; both were added later and are committed in `d10b31c` (current `HEAD`). GitHub API reports one review record each on PR #2/#3, both by the PR author with state `COMMENTED`; no independent approval is recorded. `main` branch protection could not be read because the GitHub API requires authentication (HTTP 401). |
| Remains untested / gaps | Build at the Day 2 commit (no target); no CI; no independent reviewer; branch-protection setting unverified. |
| Performed by / validation date | Repository/GitHub history inspection during audit on 21 Dec 2026 IST; source commits/PRs dated 17 Dec 2026 IST. Independent validator: not performed. |
| Task status | Implementation: `Partially Complete` (skeleton and Git workflow exist; CMake target buildable only on Day 4). Testing: `Not Verified`. Documentation: `Partially Complete` at the Day 2 checkpoint (root docs exist; CODEOWNERS and PR template were absent then and were added later in `d10b31c`; component READMEs missing). Repository-control additions are not C++ functionality or independent validation. |

### Day 3 — Trading engine design note

| Field | Record |
|---|---|
| Expected to validate | Design note covers ordered price levels, FIFO queues, order-ID lookup, integer ticks/quantities and rejected alternatives, consistent with actual code and handbook; distinguish design from implementation. |
| Actually checked | Inspected original `7e1e616` design note, the updated design note (committed in `d10b31c`), `order_book.hpp/.cpp` and `types.hpp`. Checked each expected design item and compared it with actual implemented behavior. |
| Commands executed | Documentation/source inspection: `git show origin/main:docs/trading_engine/order_book_design.md`; `git diff -- docs/trading_engine/order_book_design.md` (run while the note update was still uncommitted; it was later committed in `d10b31c`); file read. No executable test exists for this day. |
| Observed results | Design note covers ordered bid/ask price levels, `std::deque` FIFO design, planned `std::unordered_map` order-ID lookup, integer `price_ticks`/quantities, price-time priority, invariants and rejected alternatives, and labels planned behavior as not implemented. At the Day 5 commit, code implements only price-level maps, deque append (`push_back`), `add_order()`, `best_bids()`/`best_asks()`; no FIFO removal, ID lookup, cancellation, matching, rejection, or lifecycle transitions. The later local Day 6 working-tree changes add `get_order_ids()` FIFO inspection and `cancel_order()` via linear scan, still with no lookup index, matching or lifecycle transitions. `OrderStatus` lacks `ACCEPTED`/`REJECTED`. |
| Remains untested / gaps | FIFO trade execution, order-ID lookup index, and matching have no code or tests (Day 8+); no independent review; no architecture/message-contract document. |
| Performed by / validation date | Documentation/source inspection during audit on 21 Dec 2026 IST; original note commit dated 17 Dec 2026 IST. Independent validator: not performed. |
| Task status | Implementation: `Pending` for FIFO trade execution, dedicated order-ID lookup and matching (local Day 6 working-tree code adds FIFO queue ordering/inspection and linear-scan cancellation). Testing: `Pending`. Documentation: `Partially Complete` (no independent review). |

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
| Expected to validate | Resting-order insertion (FIFO insertion existed on Day 5 via `std::deque<Order>` + `push_back()`, but FIFO ordering was not explicitly tested) and best bid/ask snapshot using integer `price_ticks`; this validates Day 5 scope only, not later Day 6 FIFO queue inspection or cancellation checks. |
| Actually checked | Inspected `cpp/include/exchange/order_book.hpp`, `cpp/src/order_book.cpp`, `cpp/src/main.cpp`, `cpp/CMakeLists.txt`; re-ran `cmake -S cpp -B cpp/build && cmake --build cpp/build && ./cpp/build/exchange` on 2026-12-21 IST (builder-run). |
| Commands executed | `cmake --build cpp/build` then `./cpp/build/exchange` (from repository root). |
| Observed results | Build output: `[ 33%] Building CXX object CMakeFiles/exchange.dir/src/main.cpp.o`, `[ 66%] Linking CXX executable exchange`, `[100%] Built target exchange`. Executable output: `All Day 5 tests passed!` Exit code 0. Source inspection confirms Day 5 `add_order()` appends with `push_back()` to `std::deque<Order>` per price level, implementing FIFO queue insertion. Assertion smoke tests check: empty book (`best_bids()` and `best_asks()` have no value), inserting two BUY orders at 15000/14800 and `best_bids() == 15000`, inserting two SELL orders at 15500/15200 and `best_asks() == 15200`. User reported the same successful commands/output on 21 Dec 2026 IST. |
| Remains untested / gaps | Tests are basic `assert` assertions: they do not check stored quantities/order presence, FIFO, cancellation, matching, partial fills, execution reports, duplicate/invalid rejection, lifecycle transitions or snapshot depth. `assert` checks are disabled in Release builds with `NDEBUG`. No saved log/CI artifact; no independent validation. At the Day 5 commit, FIFO and cancellation were not implemented; they were added later in local Day 6 working-tree changes (recorded below). |
| Performed by / validation date | Build and run re-executed during documentation audit on 21 Dec 2026 IST; user-reported local verification also 21 Dec 2026 IST. Independent validator Member 3: not performed. |
| Task status | Implementation: `Complete` for Day 5 scope only (`742c5a3`; not independently reviewed). Testing: `Partially Complete` (builder-run smoke only). Documentation: `Partially Complete` (this docs alignment is committed in `d10b31c`; no independent review recorded). |

### Day 6 — FIFO queue-order inspection, cancellation by order ID and FIFO preservation

| Field | Record |
|---|---|
| Expected to validate | Day 6 additions: FIFO queue-order inspection at a price level via `get_order_ids()` (on Day 5's existing `std::deque<Order>`/`push_back()` FIFO queues), cancellation by `order_id` across BUY and SELL sides, removal of empty price levels, and FIFO ordering preserved after cancellation. This does not validate FIFO trade execution, matching, partial fills, execution reports or lifecycle status transitions (including `OrderStatus::CANCELLED`). |
| Actually checked | Inspected current working-tree `cpp/include/exchange/order_book.hpp`, `cpp/src/order_book.cpp`, `cpp/src/main.cpp` and `cpp/CMakeLists.txt`; compared with the user-reported Day 6 local build/run output. Did not independently re-run the build/test during this documentation update. |
| Commands executed | User-reported command: `cmake --build cpp/build && ./cpp/build/exchange` (from repository root, 2026-12-21 IST). |
| Observed results | Source inspection confirms Day 5's FIFO insertion remains `push_back()` on `std::deque<Order>`. Day 6 `get_order_ids(Side, int price_ticks)` returns the level's `order_id`s in deque order, or an empty vector when the level is absent. Day 6 `cancel_order(int order_id)` scans `bids` price levels/deques then `asks` price levels/deques linearly, erases the matching order in place (preserving FIFO order of remaining orders), erases the price level if its deque becomes empty, and returns `true`; returns `false` when not found. It does not update an order status to `CANCELLED` or return the cancelled order. User-reported local build output: `[100%] Built target exchange`; executable output: `All Day 5 and Day 6 tests passed!`. `main.cpp` assertions cover: cancelling BUY `102` (best bid remains `15000`), cancelling SELL `103` (best ask remains `15200`), cancelling nonexistent `999` returns `false`, cancelling remaining BUY `101` leaves no best bid, cancelling remaining SELL `104` leaves no best ask, three BUY orders `105,106,107` at `15000` return `{105,106,107}` from `get_order_ids`, and cancelling middle order `106` leaves `{105,107}`. Empty-side checks via `best_bids()`/`best_asks()` returning no value also indirectly verify a price level is removed when its last order is cancelled. |
| Remains untested / gaps | No independent re-run or Member 3 validation; Day 6 changes are uncommitted working-tree edits with no commit hash or PR. Tests are still `assert` assertions in `main.cpp`, not a formal unit-test framework, and are disabled in Release builds with `NDEBUG`. No saved log/CI artifact. Pending Day 7 verification cases are listed below, including SELL-side FIFO ordering, FIFO preservation after middle SELL-order cancellation, cancellation isolation across price levels, and repeated cancellation returning `false`. Also untested: status transition to `CANCELLED`, cancellation of a partially filled order, duplicate IDs, invalid inputs, FIFO trade execution, matching, partial fills, execution reports, and dedicated order-ID lookup index (cancellation currently scans linearly). |
| Performed by / validation date | Source/documentation inspection during documentation update on 21 Dec 2026 IST; local build/test was user-reported on 21 Dec 2026 IST (builder-run, not independently validated). Independent validator Member 3: not performed (user-reported scheduling constraint: heavily occupied, may begin contributing after Week 2). |
| Task status | Implementation: `Complete` only for the local Day 6 implementation scope in the uncommitted working tree (uncommitted and independently unvalidated; not reviewed); Day 6 adds FIFO queue-order inspection, cancellation by order ID, empty price-level removal and FIFO preservation after cancellation; matching/partial fills/execution reports/lifecycle transitions remain future work. Testing: `Partially Complete` (user-reported builder-run assertion checks only; no formal framework/independent validation). Documentation: `Complete for the recorded Day 6 scope; pending independent review.` |

## Plan-Day Validation Coverage

Plan-day numbers follow `PDFS/dayByDayTasks.pdf`. This table summarises validation coverage; the detailed Day 1–6 records are above, and task/evidence records are in `PROGRESS.md` §D. Status labels: `Complete`, `Partially Complete`, `Pending`, `Not Verified`.

| Day | Validation evidence recorded here | Status |
|---|---|---|
| 1 | Design-note inspection only; no executable order-model test. | `Partially Complete` |
| 2 | C++/CMake scaffold, Git history and PR metadata inspected; initial `CMakeLists.txt` was empty; no build target at that commit. | `Partially Complete` |
| 3 | Design-note inspection against handbook and actual code; FIFO/order-ID lookup/rejected alternatives documented as planned (not implemented). | `Partially Complete` |
| 4 | Core types inspected; user-reported build 19 Dec 2026 IST; working-tree build re-run 21 Dec 2026 IST; no functional engine test. | `Partially Complete` |
| 5 | Assertion smoke tests for empty book, insertion and best bid/ask passed locally 2026-12-21 IST; exact commands/output below; Day 5 `add_order()` already implemented FIFO insertion with `std::deque<Order>` + `push_back()`; no FIFO queue inspection or cancellation/matching tests at that commit. | `Partially Complete` |
| 6 | Local working-tree additions implement FIFO queue-order inspection (`get_order_ids`), cancellation by order ID (`cancel_order`), empty price-level removal and FIFO preservation after cancellation, on top of Day 5 FIFO insertion; user-reported local `cmake --build cpp/build && ./cpp/build/exchange` output `[100%] Built target exchange` / `All Day 5 and Day 6 tests passed!`; assertions in `main.cpp` cover BUY/SELL cancellation, nonexistent ID, empty sides after cancellation, FIFO order and FIFO preservation after middle BUY-order cancellation. Complete only for local implementation scope; uncommitted and independently unvalidated. No formal unit-test framework, no FIFO trade execution/matching/partial fills/execution reports. | `Partially Complete` |
| 7 | Hand-worked insertion/best/FIFO/cancellation verification not recorded; pending Day 7 verification cases listed below (SELL-side FIFO ordering; FIFO preservation after middle SELL-order cancellation; cancellation at one price level not affecting another; repeated cancellation returning `false`); no independent validation. | `Pending` |
| 8–28 | No validation evidence recorded in this document. | `Not Verified` |

## Acceptance Criteria

These are design targets for the completed component. The Day 5 slice (`742c5a3`) and local Day 6 working-tree additions satisfy only basic insertion/best bid-ask, FIFO queue ordering/inspection, cancellation removal, empty price-level removal and FIFO preservation after cancellation; FIFO trade execution/matching, partial fills, execution reports, lifecycle transitions and validation remain unmet or untested. In particular, the cancellation/lifecycle requirement that a cancelled order become `CANCELLED` (`OrderStatus::CANCELLED`) is **not satisfied**: current `cancel_order()` removes the resting order without updating a stored order status.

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

The Day 5 checks in `cpp/src/main.cpp` are separate, smaller smoke assertions using the orders defined there; they do not substitute for the planned comprehensive cases. The Day 6 assertion checks likewise test FIFO queue ordering/inspection and cancellation removal only; they do not satisfy `LOB-FIFO-001` (trade execution), `LOB-MATCH-001/002` or `LOB-CANCEL-001` (which expects order status `CANCELLED` and remaining-quantity handling not yet implemented).

### Pending Day 7 Verification Cases (Not Run)

These cases are pending for Day 7 hand-worked verification; none is claimed as run or passed.

| ID | Pending Day 7 case | Verification to perform | Status |
|---|---|---|---|
| DAY7-FIFO-SELL-001 | SELL-side FIFO ordering | Insert multiple SELL orders at the same price level and verify `get_order_ids(Side::SELL, price)` returns IDs in arrival order; no trade execution is implied. | Pending (Day 7) |
| DAY7-FIFO-CANCEL-SELL-002 | FIFO preservation after middle SELL-order cancellation | Insert SELL orders A, B, C at the same price, cancel B, and verify remaining order IDs are A, C in order. | Pending (Day 7) |
| DAY7-CANCEL-LEVEL-ISOLATION-003 | Cancellation at one price level does not affect another | Rest unrelated orders at two different price levels, cancel an order at one level, and verify the other level's orders and best price are unchanged. | Pending (Day 7) |
| DAY7-CANCEL-REPEAT-004 | Repeated cancellation returns `false` | Cancel an existing order ID once (returns `true`), then cancel the same ID again and verify it returns `false` without changing book state. | Pending (Day 7) |

## Day 5 Smoke-Test Record

| ID | Smoke check | Actual assertion in `main.cpp` | Observed result | Status |
|---|---|---|---|---|
| SMOKE-EMPTY-001 | Empty book snapshot | `best_bids()` and `best_asks()` have no value on a new `OrderBook` | Assertions passed | Pass (smoke test) |
| SMOKE-INSERT-001 | Buy-order insertion / best bid | Insert two BUY orders (ticks 15000 and 14800); `best_bids().value() == 15000` | Assertion passed | Pass (smoke test) |
| SMOKE-INSERT-002 | Sell-order insertion / best ask | Insert two SELL orders (ticks 15500 and 15200); `best_asks().value() == 15200` | Assertion passed | Pass (smoke test) |

These assertions check basic empty-book, insertion, and best-price behaviour only. They do not verify stored quantities, FIFO execution, cancellation, matching, duplicate rejection, invalid-input rejection, quantity invariants, or lifecycle transitions.

## Day 6 Assertion-Check Record

These are `assert` checks in `cpp/src/main.cpp` (not a formal unit-test framework). They are part of the same executable and the current run prints `All Day 5 and Day 6 tests passed!`. The result below is the user-reported local run on 2026-12-21 IST.

| ID | Day 6 check | Actual assertion in `main.cpp` | Observed result | Status |
|---|---|---|---|---|
| CHK-CANCEL-BUY-001 | Cancel resting BUY order | Cancel order id `102` after inserting BUY `101`@15000 and `102`@14800; `cancel_order(102) == true`; `best_bids().value() == 15000` | Assertions reported passed | Pass (builder-run assertion) |
| CHK-CANCEL-SELL-001 | Cancel resting SELL order | Cancel order id `103` after inserting SELL `103`@15500 and `104`@15200; `cancel_order(103) == true`; `best_asks().value() == 15200` | Assertions reported passed | Pass (builder-run assertion) |
| CHK-CANCEL-MISSING-001 | Nonexistent order ID | `cancel_order(999) == false` | Assertion reported passed | Pass (builder-run assertion) |
| CHK-EMPTY-BUY-001 | Empty BUY side after cancellation | Cancel remaining BUY `101`; `cancel_order(101) == true`; `!best_bids().has_value()` (also implies empty bid price level removed) | Assertions reported passed | Pass (builder-run assertion) |
| CHK-EMPTY-SELL-001 | Empty SELL side after cancellation | Cancel remaining SELL `104`; `cancel_order(104) == true`; `!best_asks().has_value()` (also implies empty ask price level removed) | Assertions reported passed | Pass (builder-run assertion) |
| CHK-FIFO-BUY-001 | FIFO queue order at same BUY price | Insert BUY `105`, `106`, `107` at 15000; `get_order_ids(Side::BUY, 15000) == {105, 106, 107}` | Assertion reported passed | Pass (builder-run assertion) |
| CHK-FIFO-CANCEL-MIDDLE-001 | FIFO preservation after middle cancellation | Cancel `106`; `cancel_order(106) == true`; `get_order_ids(Side::BUY, 15000) == {105, 107}` | Assertions reported passed | Pass (builder-run assertion) |

These checks verify FIFO queue ordering/inspection and cancellation removal only. They do not verify FIFO trade execution, matching, partial fills, execution reports, `OrderStatus::CANCELLED` transitions, SELL-side FIFO ordering, cancellation isolation across price levels, repeated cancellation, duplicate/invalid-input rejection, or quantity invariants. The SELL-side FIFO, middle SELL-order cancellation preservation, cross-price-level cancellation isolation and repeated-cancellation cases are recorded above as pending Day 7 verification cases.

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

### Day 6 Local Build/Test Record (2026-12-21 IST, user-reported, builder-run)

| Field | Value |
|---|---|
| Date run | 2026-12-21 IST (user-reported local run) |
| Working directory | Repository root (user-reported run from the project repository) |
| Commands | `cmake --build cpp/build && ./cpp/build/exchange` |
| Observed output | `[100%] Built target exchange` / `All Day 5 and Day 6 tests passed!` |
| Commit reference | Uncommitted working-tree changes on `feature/trading-engine` on top of `d10b31c`; no Day 6 commit hash or PR yet |
| Scope | Assertion checks in `cpp/src/main.cpp`: Day 5 empty book/best bid-ask plus Day 6 BUY/SELL cancellation, nonexistent ID, empty sides after cancellation, FIFO queue order via `get_order_ids()`, FIFO preservation after middle-order cancellation |
| Independent validator | Member 3 — not performed (user-reported availability constraint: heavily occupied, may begin contributing after Week 2) |
| Evidence / gap | User-reported output only; not independently re-run or validated during this documentation update; no saved log/CI artifact; `assert` checks are disabled in Release builds with `NDEBUG`; no FIFO trade execution/matching/partial-fill/execution-report tests. |

## Notes

- Add new rows when tests are implemented; do not overwrite prior run records.
- Build-verification entries (compile and CMake configure/build) do not count as functional validation of order book behaviour.
- Day 5 and Day 6 checks are `assert`-based assertions in `main.cpp` only; they do not count as a formal unit-test framework, a comprehensive suite, or independent validation.
- Day 6 FIFO queue-order inspection, cancellation by order ID, empty price-level removal and FIFO preservation after cancellation are implemented in uncommitted working-tree additions; Day 6 is complete only for its local implementation scope and remains independently unvalidated. FIFO trade execution, matching, partial fills, execution reports, lifecycle status transitions (including `OrderStatus::CANCELLED` on cancellation) and a dedicated order-ID lookup index are not implemented.
- Pending Day 7 verification cases (SELL-side FIFO ordering; FIFO preservation after middle SELL-order cancellation; cancellation at one price level not affecting another; repeated cancellation returning `false`) remain not run until recorded with actual results.
- Member 3's availability (heavily occupied, may begin contributing after Week 2) is a user-reported scheduling constraint and does not reassign responsibilities or count as validation.
- Record actual command, output, commit and validator for every executed test.
- Any execution-price, time-in-force, or self-trade policy decision must be documented before related tests are marked passing.
- Exact completion dates for work before the recorded commits are not independently verified; commit/PR dates show when changes existed, not when work started or finished.
