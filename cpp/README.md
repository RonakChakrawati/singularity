# C++ Exchange Core (Member 2)

Component owner: Member 2 `@RonakChakrawati` (Trading Systems Engineer). Independent validator: Member 3 `@gangesh3` — **not yet performed** (see [../VALIDATION.md](../VALIDATION.md)).

## What this component does

`cpp/` is the simulated exchange core: an in-memory limit order book plus an initial matching function. It holds resting orders, finds the best opposing order, and can produce a single `Trade` record for a crossing incoming order. It is **not** a complete exchange simulator: it has no networking protocol, no market orders, no session runner, no fees, and no persistence.

## Responsibilities and boundaries

| Part | Responsibility | Boundary |
|---|---|---|
| `OrderBook` (`include/exchange/order_book.hpp`, `src/order_book.cpp`) | Store resting orders by side and price level (FIFO within a level); insert, cancel, look up and update quantities; report best bid/ask and the best opposing order | Owns book state only. Does not decide whether orders cross or what trades. |
| `MatchingEngine` (`include/exchange/matching_engine.hpp`, `src/matching_engine.cpp`) | Given one incoming order and a book, find the best opposing order, check price crossing, compute executable quantity, and return a `Trade` | Stateless helper. Does **not** update quantities in the book, insert remainders, or emit lifecycle reports (see Limitations). |
| `types.hpp` | `Side`, `OrderStatus`, `Order`, `Trade` structs | Plain data; integer `int` fields, integer `price_ticks`. |
| `src/main.cpp` | Executable demo/self-check program with 29 `assert` checks (Tests 1–29) | Not a unit-test framework. Does not call `MatchingEngine`. |

The market-making bot, traders and session runner (Member 3) and the Python research pipeline (Member 1) are separate components; nothing in `cpp/` depends on them.

## Inputs and outputs

- Input: `Order` structs constructed by the caller (`order_id`, `side`, `price_ticks`, `original_quantity`, `remaining_quantity`, `sequence_number`, `status`). There is no CLI, file, or network input.
- Output: the executable prints only `All Day 5, Day 6, Day 7 and Day 8 OrderBook tests passed!` on success (or aborts on a failed `assert`). `MatchingEngine::match_order` returns `std::vector<Trade>` with zero or one element in the current implementation.

## Important files

```text
cpp/
├── CMakeLists.txt              # C++17, builds the single `exchange` executable
├── README.md                   # this file
├── include/exchange/
│   ├── types.hpp               # Side, OrderStatus, Order, Trade
│   ├── order_book.hpp          # OrderBook API
│   └── matching_engine.hpp     # MatchingEngine::match_order
├── src/
│   ├── main.cpp                # assertion self-checks (Tests 1–29, OrderBook only)
│   ├── order_book.cpp          # OrderBook implementation
│   └── matching_engine.cpp     # initial single-trade matching logic
└── tests/                      # placeholder (.gitkeep) — no formal tests yet
```

## Dependencies and prerequisites

- CMake 3.16 or later, C++17 compiler (standard library only; no external dependencies).
- Tested 25 Dec 2026: macOS 27.2.1 (arm64), CMake 4.3.0, Apple clang 21.0.0.

## Build, run and test

From the repository root:

```bash
cmake -S cpp -B cpp/build
cmake --build cpp/build
./cpp/build/exchange
```

Expected output: `All Day 5, Day 6, Day 7 and Day 8 OrderBook tests passed!`

What the checks cover (all in `cpp/src/main.cpp`, builder-run self-testing):

- Tests 1–3: empty book; buy/sell insertion; best bid/ask.
- Tests 4–8: cancellation (BUY, SELL, nonexistent ID, empty sides).
- Tests 9–14: FIFO order at a price (BUY and SELL), FIFO preservation after middle cancellation, cross-level isolation, repeated cancellation.
- Tests 15–18: `get_best_opposing_order` — lowest ask for an incoming BUY, highest bid for an incoming SELL, FIFO first at the best price, empty opposing side.
- Tests 19–29: `update_order` — partial quantity updates (BUY/SELL) with `PARTIALLY_FILLED` status, rejection of unchanged/increased/negative/nonexistent updates, removal at zero quantity, FIFO preservation, and empty-level removal.

`MatchingEngine::match_order` is compiled but **not exercised** by these checks. Compilation success must not be read as matching-engine test evidence.

Troubleshooting: if the build is stale, remove `cpp/build/` and rerun. `assert` checks are compiled out in Release builds (`NDEBUG`) — use a default (Debug) build for the checks above.

## Current implementation status

| Functionality | Status | Evidence |
|---|---|---|
| Bid/ask price levels, ordered maps + FIFO `std::deque` queues | Implemented | Tests 1–14 |
| Insertion (`add_order`), best bid/ask (`best_bids`/`best_asks`) | Implemented | Tests 1–3 |
| Cancellation by ID (`cancel_order`), empty-level removal | Implemented | Tests 4–8, 12–14 |
| Order lookup (`get_order`), FIFO listing (`get_order_ids`) | Implemented | Tests 9–11, 19–29 (via `get_order`) |
| Quantity updates (`update_order`) | Implemented | Tests 19–29 |
| Best opposing order (`get_best_opposing_order`) | Implemented | Tests 15–18 |
| Price-crossing check + single `Trade` (`MatchingEngine::match_order`) | Implemented, initial scope | Code inspection; observed in a throwaway audit probe 25 Dec 2026 (not committed). No repository tests. |
| CMake compilation (incl. `matching_engine.cpp`) | Compiled successfully | PR #13; audit rebuild 25 Dec 2026 |
| Independent validation by Member 3 | Not performed | No sign-off in [../VALIDATION.md](../VALIDATION.md); PRs #12/#13 have no reviews |

## Known limitations and unfinished work

- `match_order` does **not** update the resting order's `remaining_quantity` (via `update_order` or otherwise), does not update the incoming order (it is passed by value; the caller only receives the `Trade`), and does not remove fully consumed resting orders.
- `match_order` returns at most **one** trade against the single best opposing order. It does not walk multiple orders at a level, multiple price levels, insert the incoming remainder as a resting order, or handle market orders (there is no `OrderType`).
- No input validation or rejection in `add_order`/`match_order`: non-positive prices/quantities, duplicate order IDs, and unknown sides are not checked (`add_order` treats any non-BUY side as SELL). Duplicate IDs in the book are therefore possible.
- Lifecycle is partial: `update_order` sets `PARTIALLY_FILLED` on partial updates; `cancel_order` erases the order without setting `CANCELLED`; `FILLED` is never assigned by current code. `OrderStatus` has no `ACCEPTED`/`REJECTED` states. All ID/price/quantity fields are `int`, not the handbook sketch's `int64_t`.
- Lookups (`get_order`, `cancel_order`, `update_order`) are linear scans; there is no order-ID index. `sequence_number` is stored but never generated or used for priority (FIFO comes from `push_back` order).
- No execution reports beyond the returned `Trade` vector, no self-trade policy, no tick-size conversion, no fees, no protocol/network layer, no CI, and no formal test framework (no Catch2/GoogleTest/CTest in this tree; `cpp/tests/` is a placeholder).

Design background, alternatives considered and open decisions: [../docs/trading_engine/order_book_design.md](../docs/trading_engine/order_book_design.md).
