# Validation

Builder-run verification record for the C++ exchange core. **Independent validator sign-off: not performed.** Independent validation for the C++ component is assigned to Member 3 (`@gangesh3`) under the team validation ring.

## Scope and acceptance

Checks in `cpp/src/main.cpp` cover Day 5 (resting insertion, best bid/ask), Day 6 (cancellation by ID, empty price-level removal, FIFO queue inspection), and Day 7 (SELL-side FIFO, middle-order cancellation, cross-level isolation, repeated cancel). Acceptance for each case is the expected value computed by hand before the run; a mismatch aborts the process with a failed `assert`. These are `assert`-based checks, disabled in Release builds with `NDEBUG`; they are not a formal unit-test suite.

## Run record

- **Date:** 2026-12-22 IST
- **Reviewer:** Ronak Chakrawati (component owner / builder — *not* an independent validator)
- **Commit:** this PR head (`.gitignore` conflict-resolution merge `3c63322` + Day 7 checks commit recorded below)
- **OS / toolchain:** macOS 27.2.1 (arm64, Darwin 27.2.0), CMake 4.3.0, Apple clang 21.0.0, C++17
- **Commands:**
  ```bash
  cmake -S cpp -B cpp/build
  cmake --build cpp/build
  ./cpp/build/exchange
  ```
- **Observed combined output:** `[100%] Built target exchange` and `All Day 5, Day 6 and Day 7 tests passed!`
- **Saved log:** none committed; output above was observed directly in the terminal.
- **Independent validator / date / signature:** `Not signed` — awaiting Member 3.

## Expected vs observed cases

| ID | Case | Expected (by hand) | Observed | Status |
|---|---|---|---|---|
| D5-1 | Empty book | `best_bids()` and `best_asks()` have no value | Assertion passed | Pass (builder) |
| D5-2 | BUY 101 @15000, BUY 102 @14800 | best bid = `15000` | Assertion passed | Pass (builder) |
| D5-3 | SELL 103 @15500, SELL 104 @15200 | best ask = `15200` | Assertion passed | Pass (builder) |
| D6-1 | Cancel BUY 102 | returns `true`; best bid stays `15000` | Assertion passed | Pass (builder) |
| D6-2 | Cancel SELL 103 | returns `true`; best ask stays `15200` | Assertion passed | Pass (builder) |
| D6-3 | Cancel unknown ID 999 | returns `false` | Assertion passed | Pass (builder) |
| D6-4 | Cancel remaining BUY 101 / SELL 104 | returns `true`; both sides empty | Assertion passed | Pass (builder) |
| D6-5 | BUY 105,106,107 @15000 | `get_order_ids(BUY,15000)` = `{105,106,107}` | Assertion passed | Pass (builder) |
| D6-6 | Cancel middle BUY 106 | `get_order_ids(BUY,15000)` = `{105,107}` | Assertion passed | Pass (builder) |
| D7-1 | SELL 201,202,203 @15500 | `get_order_ids(SELL,15500)` = `{201,202,203}` | Assertion passed | Pass (builder) |
| D7-2 | Cancel middle SELL 202 | `get_order_ids(SELL,15500)` = `{201,203}` | Assertion passed | Pass (builder) |
| D7-3 | SELL 204 @15600, 205 @15700; cancel 204 | `get_order_ids(SELL,15700)` = `{205}`; best ask still `15500` | Assertion passed | Pass (builder) |
| D7-4 | Cancel 205 once, then again | first `true`, second `false`; level 15700 empty | Assertion passed | Pass (builder) |

## Limits and untested assumptions

- No FIFO trade execution, crossing/matching, partial fills, execution reports, `ACCEPTED`/`REJECTED`/`CANCELLED` status transitions, duplicate-ID or invalid-input rejection, or order-ID lookup index.
- Cancellation is a linear scan; time priority is stored by `std::deque` insertion order, not generated from `sequence_number`.
- `assert` checks are disabled under `NDEBUG`. No formal C++ test framework, no CTest registration, no CI workflow yet.
- No Python data pipeline rebuild, Guide §9 quality logs, or Python→C++ integration test is covered here. See `python/VALIDATION.MD` for Member 1's separate evidence (not independently verified).

## Independent sign-off (to be completed by Member 3)

- **Date:** Not run
- **Reviewer:** `@gangesh3` (Member 3)
- **Commit tested:**
- **Commands and observed output:**
- **Result / issues filed:**
