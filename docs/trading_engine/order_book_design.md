# Order Book Design

## 1. Purpose and Scope

The order book stores active resting buy and sell limit orders for one financial instrument.

It organizes orders by price and arrival time so that a matching engine can execute compatible orders according to price-time priority. This note preserves the agreed exchange architecture and separates:

- **Implemented in Day 5 scope (commit `742c5a3`, `feature/trading-engine`):** price-level storage, resting-order insertion, and best bid/ask retrieval.
- **Designed but not implemented (Day 6+):** FIFO execution, order-ID lookup, cancellation, matching, partial fills, execution reports and lifecycle updates. These are future work, not current functionality.

This audit (2026-12-21 IST) updates documentation for git-state/evidence consistency only; it does not add exchange behavior.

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
| `sequence_number` | `int` | Arrival sequence intended for time priority. Not generated or used in Day 5 code. |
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

**Implementation gap:** the current enum has no `ACCEPTED` or `REJECTED` state, and Day 5 code does not transition statuses. A terminal order (`FILLED` or `CANCELLED`) must not become active again.

### Lifecycle invariant

`Original quantity = Executed quantity + Remaining quantity`

An order becomes `FILLED` when `remaining_quantity` reaches zero. A cancellation removes only the unexecuted quantity.

## 4. Price-Time Priority and Matching Rules (Design Only)

These rules are planned for the matching engine and are **not implemented** in Day 5 code:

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
| Bids | `std::map<int, std::deque<Order>, std::greater<int>> bids` | Descending by `price_ticks`; highest bid first | Implemented in working tree |
| Asks | `std::map<int, std::deque<Order>> asks` | Ascending by `price_ticks`; lowest ask first | Implemented in working tree |

The ordered `std::map` gives the best price at `bids.begin()` or `asks.begin()` and keeps levels sorted as new prices arrive.

### FIFO queues per price level (design)

Each price level stores a `std::deque<Order>`. The intended design is that `add_order()` appends to the back and matching consumes from the front, so the oldest resting order at a price has priority. The Day 5 code appends with `push_back()`, but **no FIFO execution or removal is implemented**. Day 6 owns FIFO execution behaviour.

### Order-ID lookup (design, not implemented)

Cancellation and duplicate-ID checks need fast lookup by `order_id`. The planned design is an `std::unordered_map` from `order_id` to the order's book location (side, price level and iterator/position in the deque), so cancellation can remove an active order without scanning every level. The index must stay consistent with the price-level queues. The deque must support removal from the middle without disturbing the order of other orders; the exact cancellation design is still open. No lookup map exists in Day 5 code.

### Implemented Day 5 `OrderBook` API

Declared in `cpp/include/exchange/order_book.hpp`, implemented in `cpp/src/order_book.cpp`:

- `void add_order(const Order& order)`: appends the order to `bids[order.price_ticks]` if `side == Side::BUY`, otherwise to `asks[order.price_ticks]`. It does not validate side, price, quantity or duplicate IDs; any non-`BUY` side is treated as an ask.
- `std::optional<int> best_bids() const`: returns `bids.begin()->first` or `std::nullopt` when bids are empty.
- `std::optional<int> best_asks() const`: returns `asks.begin()->first` or `std::nullopt` when asks are empty.

Method names are plural (`best_bids()`, `best_asks()`) as defined in the actual header and source. Each level stores a `std::deque<Order>`, but cancellation, order-ID lookup, matching and removal of filled orders or empty levels are not implemented.

## 6. Required Invariants (Design Targets)

These conditions must hold after every valid operation once the related functionality exists. Day 5 code does not yet enforce or test all of them because validation, cancellation and matching are not implemented:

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
- **Order-ID lookup via `std::unordered_map`** (planned) for expected O(1) lookup and cancellation without scanning the book.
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
- Order-ID validation, duplicate handling and cancellation semantics (including middle-of-deque removal design).
- `ACCEPTED`/`REJECTED` states and exact status transitions in code.
- Error/response schema for Python–C++ integration.
- Formal C++ test framework and comprehensive unit-test coverage.

## 9. Verification Scope

The executable `exchange` target in `cpp/src/main.cpp` uses `assert` smoke checks for:

- Empty book (no best bid or best ask).
- Inserting two BUY orders and checking the highest bid (`15000`).
- Inserting two SELL orders and checking the lowest ask (`15200`).

These are basic assertion-based smoke tests, not a comprehensive unit-test suite. They do not test quantities, order presence, FIFO, cancellation, matching, duplicate rejection, invalid inputs or lifecycle transitions. In a Release build with `NDEBUG`, `assert` checks are disabled. Exact commands and observed results are recorded in `VALIDATION.md`.
