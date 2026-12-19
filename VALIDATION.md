# Validation

Validation plan and build-verification record for the Singularity C++ exchange component. No functional engine tests have been executed; no functional pass/fail result is claimed.

**Last updated:** 2026-12-19  
**Component:** C++ order model / limit order book (Member 2)  
**Scope:** Order lifecycle, insertion, best bid/ask, FIFO matching, cancellation, and rejection behavior as implemented in future C++ code. Out of scope for now: Python data pipeline, backtester, market-making bot, simulation session runner, and Python–C++ integration.  
**Current implementation status:** Scaffold and initial design documentation (`b91f66c`, `7e1e616`) plus Week 1 Day 1 C++ foundation (2026-12-19, uncommitted on `feature/trading-engine`): core `Side`, `OrderStatus` and `Order` types, initial `cpp/src/main.cpp`, and CMake 3.16 / C++17 `exchange` target with `include` directory. No limit order book, matching engine, cancellation, execution reports, functional test harness or unit tests exist.  
**Build verification:** Local direct compile and CMake configure/build were reported successful; details are in **Evidence / Run Record**. This is not functional validation.  
**Independent validator:** Member 3 (review not performed)

## Acceptance Criteria

- Behavior is deterministic for identical inputs and initial state.
- Order fields and lifecycle follow the documented design (`docs/trading_engine/order_book_design.md`) and any team-agreed updates.
- Quantity invariant holds: `original_quantity = executed_quantity + remaining_quantity`.
- Terminal orders (`FILLED`, `CANCELLED`) do not become active again.
- Best bid is highest buy price; best ask is lowest sell price.
- Matching follows price-time priority (FIFO within a price level) once implemented.
- Invalid inputs are rejected with clear errors and do not corrupt book state.

## Planned Test Cases

Expected results are derived from the design rules, not from program output.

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

## Evidence / Run Record

| Field | Value |
|---|---|
| Date run | 2026-12-19 (user-reported build verification) |
| Build environment | macOS (user-reported) |
| Compiler / toolchain | AppleClang `21.0.0.21000401`, C++17 (user-reported) |
| CMake / test command | Build only: `g++ -std=c++17 -I include src/main.cpp -o exchange`; `cmake -S . -B build`; `cmake --build build`. Functional tests: Not run |
| Commit reference | Scaffold/docs: `b91f66c`, `7e1e616`; Week 1 Day 1 work is uncommitted on `feature/trading-engine` as of 2026-12-19 (no commit reference) |
| Independent validator | Member 3 — review not performed; build verification was reported by the builder, not independently validated |
| Observed output | Direct compile and CMake configure/build reported successful; observed CMake output included `[100%] Built target exchange`. No functional engine output asserted |
| Evidence link / log | Not saved in the repository; user-reported command/output only |

## Notes

- Add new rows when tests are implemented; do not overwrite prior run records.
- Build-verification entries (compile and CMake configure/build) do not count as functional validation of order book behavior.
- Record actual command, output, commit, and validator for every executed test.
- Any execution-price, time-in-force, or self-trade policy decision must be documented before related tests are marked passing.
