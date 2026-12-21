# Order Book Design

## 1. Purpose and Scope

The order book stores active resting buy and sell limit orders for one financial instrument.

It organizes orders by price and arrival time so that a matching engine can execute compatible orders according to price-time priority. This note preserves the agreed exchange architecture and separates:

- **Implemented in Day 5 scope (commit `742c5a3`, `feature/trading-engine`):** price-level storage, resting-order insertion including FIFO insertion via `std::deque<Order>` and `push_back()`, and best bid/ask retrieval.
- **Implemented in local Day 6 working-tree additions (uncommitted on top of `d10b31c`, no commit hash/PR yet):** FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID across BUY and SELL sides, removal of empty price levels, and preservation of FIFO ordering after cancellation.
- **Designed but not implemented (future work):** FIFO trade execution/matching, partial fills, execution reports, full lifecycle transitions (including `OrderStatus::CANCELLED` on cancellation), validation/rejection, and the dedicated order-ID lookup index. Cancellation currently scans the bid and ask maps/queues linearly. These are future work, not current functionality.

The 21 Dec 2026 IST documentation update was committed in `d10b31c`; the later Day 6 working-tree documentation update (same date) records the uncommitted Day 6 C++ changes and does not add exchange behavior.

## 2. Order Data Model

An order is a request to buy or sell a quantity of an asset at a limit price.

### Fields in the current `Order` struct

`Order` is defined in `cpp/include/exchange/types.hpp`.

| Field | Current C++ type | Description |
|---|---|---|
| `order_id` | `int` | Identifier supplied by the caller. Uniqueness is not yet enforced. |
| `side` | `Side` | `Side::BUY` or `Side::SELL`. |
| `price_ticks` | `int` | Integer limit price in ticks; also the price-level map key. This is the actual field name (not `price`). |
| `original_quantity` | `int` | Initial quantity submitted. |
| `remaining_quantity` | `int` | Quantity not yet executed. |
| `sequence_number` | `int` | Arrival sequence intended for time priority. Not generated or used in Day 5/Day 6 code. |
| `status` | `OrderStatus` | Current order state. The current enum has `NEW`, `PARTIALLY_FILLED`, `FILLED` and `CANCELLED`. |

**Implementation gap:** the handbook design sketch uses `int64_t` for IDs, price ticks and quantities; the current code uses `int`. The current `Order` has no `executed_quantity` field, so the quantity invariant is documented but not directly checkable yet.

### Integer price representation

Prices are stored as integer `price_ticks` rather than floating-point numbers to avoid equality and rounding problems at price levels. Tick-size conversion and the displayed price/quantity units are not yet agreed and are listed as open in section 8.

## 3. Order Lifecycle

### Current `OrderStatus` enum

`OrderStatus` currently contains: `NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`.

### Planned lifecycle from the handbook

The handbook and team reference describe the full lifecycle as:

- `NEW -> ACCEPTED -> PARTIALLY_FILLED -> FILLED`
- `ACCEPTED -> CANCELLED` (remaining quantity removed; prior fills preserved)
- `PARTIALLY_FILLED -> CANCELLED`
- `NEW -> REJECTED` (invalid side, price, quantity or duplicate active ID)

**Implementation gap:** the current enum has no `ACCEPTED` or `REJECTED` state, and Day 5/Day 6 code does not transition statuses. `cancel_order()` removes a resting order from the book (and removes an empty price level) but does not mutate a stored `OrderStatus` to `CANCELLED` or return the cancelled order. A terminal order (`FILLED` or `CANCELLED`) must not become active again.

### Lifecycle invariant

`Original quantity = Executed quantity + Remaining quantity`

An order becomes `FILLED` when `remaining_quantity` reaches zero. A cancellation removes only the unexecuted quantity.

## 4. Price-Time Priority and Matching Rules (Design Only)

These rules are planned for the matching engine and are **not implemented** in Day 5 or Day 6 code:

1. Validate incoming order fields and reject invalid side, price, quantity or duplicate active order ID.
2. For a buy order, compare its limit price with the best ask; for a sell order, compare with the best bid.
3. While the incoming order is marketable and quantity remains, match the best opposing price level first.
4. At equal price, match the oldest resting order first (FIFO).
5. Trade quantity is `min(incoming_remaining, resting_remaining)`.
6. Emit a fill event and update both remaining quantities.
7. Remove fully filled resting orders and empty price levels.
8. If incoming quantity remains, rest it if the order type permits; otherwise cancel or reject the remainder according to the agreed policy.
9. Emit the final order state.

Execution price, order types, time-in-force/remainder and self-trade policies are not settled yet (section 8). Do not treat any of these matching behaviours as implemented until code and tests exist.

## 5. Data Structures: Design and Implementation

### Ordered price levels

| Side | Container | Ordering | Status |
|---|---|---|---|
| Bids | `std::map<int, std::deque<Order>, std::greater<int>> bids` | Descending by `price_ticks`; highest bid first | Implemented in `742c5a3` (Day 5 scope) |
| Asks | `std::map<int, std::deque<Order>> asks` | Ascending by `price_ticks`; lowest ask first | Implemented in `742c5a3` (Day 5 scope) |

The ordered `std::map` gives the best price at `bids.begin()` or `asks.begin()` and keeps levels sorted as new prices arrive.

### FIFO queues per price level

Each price level stores a `std::deque<Order>`. Day 5 implemented FIFO queue insertion: `add_order()` appends with `push_back()`, so orders are stored in arrival order within a price level. Day 6 adds `get_order_ids(Side, int price_ticks)` to inspect the `order_id`s at a level in that FIFO queue order, and adds `cancel_order()`, which erases a matching order from the deque in place and preserves the relative order of the remaining orders (with empty price-level removal). **No FIFO trade execution or matching is implemented:** nothing consumes orders from the front and no fills occur. Day 8+ owns crossing/matching behaviour.

### Order-ID lookup (design, not implemented)

Cancellation and duplicate-ID checks need fast lookup by `order_id`. The planned design is an `std::unordered_map` from `order_id` to the order's book location (side, price level and iterator/position in the deque), so cancellation can remove an active order without scanning every level. The index must stay consistent with the price-level queues. **This dedicated lookup index is not implemented.** Current `cancel_order()` searches the `bids` map and each bid level's deque linearly, then the `asks` map and each ask level's deque linearly, and returns `true` if an order was found and removed or `false` otherwise. Empty price levels are erased after removal.

### Implemented `OrderBook` API (Day 5 committed + Day 6 working tree)

Declared in `cpp/include/exchange/order_book.hpp`, implemented in `cpp/src/order_book.cpp`:

- `void add_order(const Order& order)`: Day 5 method; appends the order with `push_back()` to `bids[order.price_ticks]` if `side == Side::BUY`, otherwise to `asks[order.price_ticks]`, implementing FIFO queue insertion. It does not validate side, price, quantity or duplicate IDs; any non-`BUY` side is treated as an ask.
- `bool cancel_order(int order_id)`: Day 6 method; linearly searches BUY (bid) price levels and their deques, then SELL (ask) price levels and their deques; removes the first matching order, preserves FIFO order of the remaining orders, erases the price level if its deque becomes empty, and returns `true`; returns `false` if no matching resting order exists. It does not update order status to `CANCELLED` or return the cancelled order.
- `std::optional<int> best_bids() const`: returns `bids.begin()->first` or `std::nullopt` when bids are empty.
- `std::optional<int> best_asks() const`: returns `asks.begin()->first` or `std::nullopt` when asks are empty.
- `std::vector<int> get_order_ids(Side side, int price_ticks) const`: Day 6 method; returns the `order_id`s at the requested side/price level in `std::deque` FIFO order, or an empty vector if the level does not exist.

Method names are plural (`best_bids()`, `best_asks()`) as defined in the actual header and source. Each level stores a `std::deque<Order>`; cancellation is implemented by linear scan, while matching, FIFO trade execution, removal of filled orders, order-ID lookup index, partial fills, execution reports and full lifecycle transitions are not implemented.

## 6. Required Invariants (Design Targets)

These conditions must hold after every valid operation once the related functionality exists. Day 5/Day 6 code does not yet enforce or test all of them because validation, matching and lifecycle handling are not implemented; cancellation removes resting orders and empty price levels but does not update statuses:

- Active orders have positive `remaining_quantity`.
- Active order IDs are unique.
- `remaining_quantity` never exceeds `original_quantity`.
- Filled or cancelled orders are not active in the book.
- Empty price levels are removed.
- FIFO order is preserved at each price level.
- Best bid is the highest resting bid and best ask is the lowest resting ask.
- The resting book is not crossed after a matching operation under the agreed continuous-matching rules.
- Fill quantities reconcile with order quantity changes.
- Fill records identify valid buy and sell orders and follow the agreed execution-price rule.
- The order-ID index and price-level queues agree.

## 7. Design Decisions and Rejected Alternatives

### Chosen design decisions

- **Separate bid and ask ordered maps** with opposite comparators (`std::greater<int>` for bids, default ascending for asks) so both best prices are at `begin()`.
- **Integer `price_ticks`** as map keys instead of floating-point prices, to avoid equality and rounding errors.
- **`std::deque<Order>` per price level** to preserve arrival order and allow queue operations at the ends without shifting the whole container.
- **Order-ID lookup via `std::unordered_map`** (planned, not implemented) for expected O(1) lookup and cancellation without scanning the book. Current Day 6 cancellation uses a linear scan across levels/deques instead.
- **Explicit validation and lifecycle rules** (planned) before an order touches the book.

### Rejected alternatives

- **One unsorted list for all orders with linear scans:** simple for ten orders, but each best-price search or fill is O(N) and too slow for larger books. Replaced by price-level maps plus FIFO queues.
- **`std::vector<Order>` per price level:** insertion at the front or removal from the middle is O(N) and shifts other orders. Rejected in favor of `std::deque<Order>`.
- **`std::map` for order-ID lookup:** O(log N) lookup; accepted correctness-wise but rejected as the primary design because `std::unordered_map` is expected O(1). A map remains an acceptable fallback if ordered iteration is needed.
- **Floating-point prices:** rejected because equality and rounding errors make price-level grouping and tick comparisons unreliable.
- **A sorted vector for price levels:** insertion and deletion are O(N) per level change; rejected in favor of `std::map` O(log P) operations.

## 8. Open Design Decisions

The following remain unresolved and are not implied by the current implementation:

- Tick-size conversion and displayed price/quantity units.
- Execution-price policy for matching.
- Supported order types beyond resting limit orders.
- Time-in-force and remainder policy.
- Self-trade prevention.
- Order-ID validation, duplicate handling and cancellation semantics (status transition, partial-fill cancellation, and dedicated lookup-index design); linear-scan cancellation with middle-of-deque removal is implemented in local Day 6 working-tree code.
- `ACCEPTED`/`REJECTED` states and exact status transitions in code.
- Error/response schema for Python–C++ integration.
- Formal C++ test framework and comprehensive unit-test coverage.

## 9. Verification Scope

The executable `exchange` target in `cpp/src/main.cpp` uses `assert` checks (not a formal unit-test framework) for:

- Day 5: Empty book (no best bid or best ask).
- Day 5: Inserting two BUY orders and checking the highest bid (`15000`).
- Day 5: Inserting two SELL orders and checking the lowest ask (`15200`).
- Day 6: Cancelling BUY order `102` and checking best bid remains `15000`; cancelling SELL order `103` and checking best ask remains `15200`.
- Day 6: Cancelling nonexistent order `999` returns `false`; cancelling remaining BUY/SELL orders leaves no best bid/ask (also checking empty price-level cleanup indirectly).
- Day 6: FIFO queue order for BUY IDs `105,106,107` at `15000` via `get_order_ids()`, and FIFO preservation `{105,107}` after cancelling middle order `106`.

These are assertion-based checks, not a comprehensive unit-test suite. They do not test FIFO trade execution, matching, partial fills, execution reports, quantities, duplicate rejection, invalid inputs, lifecycle status transitions (including `OrderStatus::CANCELLED`), or SELL-side FIFO ordering. Pending Day 7 verification cases in `VALIDATION.md` include SELL-side FIFO ordering, FIFO preservation after middle SELL-order cancellation, cancellation at one price level not affecting another, and repeated cancellation returning `false`. In a Release build with `NDEBUG`, `assert` checks are disabled. User-reported local output on 21 Dec 2026 IST was `[100%] Built target exchange` / `All Day 5 and Day 6 tests passed!`; this is builder-run evidence, not independent validation. Exact commands and observed results are recorded in `VALIDATION.md`.
