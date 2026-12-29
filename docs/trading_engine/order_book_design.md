# Order Book Design

## 1. Purpose and Scope

The order book stores active resting buy and sell limit orders for one financial instrument.

It organizes orders by price and arrival time so that a matching engine can execute compatible orders according to price-time priority. This note preserves the agreed exchange architecture and separates:

- **Implemented in Day 5 scope (commit `742c5a3`, `feature/trading-engine`):** price-level storage, resting-order insertion including FIFO insertion via `std::deque<Order>` and `push_back()`, and best bid/ask retrieval.
- **Implemented in Day 6 scope (PR #10 `fe64605`, merged from `feature/trading-engine`):** FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID across BUY and SELL sides, removal of empty price levels, and preservation of FIFO ordering after cancellation.
- **Implemented in Day 8 scope (PR #12 `5009539`/`b5ceb39`/`c6481e4`; PR #13 `447e5ce`):** `OrderBook::get_order()` (lookup by ID, returns a copy), `OrderBook::update_order()` (remaining-quantity updates with rejection of negative/unchanged/increased values; zero removes the order and any empty level), `OrderBook::get_best_opposing_order()` (front order of the best opposite level), `Trade` struct, and `MatchingEngine::match_order()` — an initial single-trade matcher (best opposing order, crossing check, executable quantity, trade at the resting price).
- **Not implemented (future work):** updating resting/incoming quantities after a match (the matcher never calls `update_order`), removing fully consumed resting orders during matching, matching against multiple orders/levels, inserting remainders, market orders, execution reports beyond the returned `Trade`, full lifecycle transitions (`cancel_order` erases without setting `CANCELLED`; `FILLED` is never assigned), input validation/rejection, duplicate-ID prevention, and the dedicated order-ID lookup index. All book lookups currently scan levels/queues linearly.

Day 7 adds five hand-worked assertion checks in `cpp/src/main.cpp` (SELL-side FIFO, FIFO preservation after middle SELL cancellation, cross-level cancellation isolation, repeated cancellation returning `false`). Day 8 adds Tests 15–29 for best-opposing retrieval and `update_order`. `MatchingEngine` has no cases in `main.cpp` yet (see §9).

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

**Implementation gap:** the current enum has no `ACCEPTED` or `REJECTED` state. The only status transition in code is `update_order()` setting `PARTIALLY_FILLED` on a partial quantity update (Day 8). `cancel_order()` removes a resting order from the book (and removes an empty price level) but does not mutate a stored `OrderStatus` to `CANCELLED` or return the cancelled order, and `FILLED` is never assigned anywhere. A terminal order (`FILLED` or `CANCELLED`) must not become active again.

### Lifecycle invariant

`Original quantity = Executed quantity + Remaining quantity`

An order becomes `FILLED` when `remaining_quantity` reaches zero. A cancellation removes only the unexecuted quantity.

## 4. Price-Time Priority and Matching

### Implemented (`MatchingEngine::match_order`, PR #13)

`match_order(Order incoming, OrderBook& book)` returns `std::vector<Trade>` with **zero or one** element:

1. `book.get_best_opposing_order(incoming.side)` — lowest ask (front/FIFO-first at that price) for a BUY, highest bid for a SELL; empty opposing side returns no trade.
2. Crossing check: BUY trades only if `incoming.price_ticks >= resting.price_ticks`; SELL only if `incoming.price_ticks <= resting.price_ticks`.
3. Executable quantity `trade_quantity = min(incoming.remaining_quantity, resting.remaining_quantity)` (implemented with `std::fmin` on the integer fields).
4. One `Trade{buy_order_id, sell_order_id, price_ticks, quantity}` at the **resting** order's price, with buy/sell IDs assigned correctly for both orientations.

### Not yet implemented (planned rules)

Steps 1 (validation/rejection), 3's loop ("while marketable and quantity remains"), 6 (update both remaining quantities), 7 (remove fully filled resting orders), 8 (rest/cancel remainder) and 9 (final order-state event) from the original design list are **not** implemented: the resting order is left unchanged in the book, the incoming order is passed by value so the caller learns only the traded quantity from the `Trade`, and no second resting order is considered. There are no market orders (no `OrderType`), no self-trade policy, and no time-in-force rule in code; tick-size conversion is also unsettled (section 8). Do not describe `match_order` as a complete matching loop until quantity updates, consumed-order removal and multi-order matching exist with tests.

## 5. Data Structures: Design and Implementation

### Ordered price levels

| Side | Container | Ordering | Status |
|---|---|---|---|
| Bids | `std::map<int, std::deque<Order>, std::greater<int>> bids` | Descending by `price_ticks`; highest bid first | Implemented in `742c5a3` (Day 5 scope) |
| Asks | `std::map<int, std::deque<Order>> asks` | Ascending by `price_ticks`; lowest ask first | Implemented in `742c5a3` (Day 5 scope) |

The ordered `std::map` gives the best price at `bids.begin()` or `asks.begin()` and keeps levels sorted as new prices arrive.

### FIFO queues per price level

Each price level stores a `std::deque<Order>`. Day 5 implemented FIFO queue insertion: `add_order()` appends with `push_back()`, so orders are stored in arrival order within a price level. Day 6 (`fe64605`, PR #10) adds `get_order_ids(Side, int price_ticks)` to inspect the `order_id`s at a level in that FIFO queue order, and adds `cancel_order()`, which erases a matching order from the deque in place and preserves the relative order of the remaining orders (with empty price-level removal). Day 8 (PR #12) adds `get_best_opposing_order()`, which reads (but does not consume) the front order of the best opposing level, and `update_order()` for quantity changes. **Matching does not yet consume orders:** `MatchingEngine::match_order` computes one trade and leaves book quantities unchanged (see §4).

### Order-ID lookup (design, not implemented)

Cancellation and duplicate-ID checks need fast lookup by `order_id`. The planned design is an `std::unordered_map` from `order_id` to the order's book location (side, price level and iterator/position in the deque), so cancellation can remove an active order without scanning every level. The index must stay consistent with the price-level queues. **This dedicated lookup index is not implemented.** Current `cancel_order()` searches the `bids` map and each bid level's deque linearly, then the `asks` map and each ask level's deque linearly, and returns `true` if an order was found and removed or `false` otherwise. Empty price levels are erased after removal.

### Implemented `OrderBook` API (Day 5 PR #9 + Day 6 PR #10 + Day 8 PR #12)

Declared in `cpp/include/exchange/order_book.hpp`, implemented in `cpp/src/order_book.cpp`:

- `void add_order(const Order& order)`: Day 5 method; appends the order with `push_back()` to `bids[order.price_ticks]` if `side == Side::BUY`, otherwise to `asks[order.price_ticks]`, implementing FIFO queue insertion. It does not validate side, price, quantity or duplicate IDs; any non-`BUY` side is treated as an ask.
- `bool cancel_order(int order_id)`: Day 6 method; linearly searches BUY (bid) price levels and their deques, then SELL (ask) price levels and their deques; removes the first matching order, preserves FIFO order of the remaining orders, erases the price level if its deque becomes empty, and returns `true`; returns `false` if no matching resting order exists. It does not update order status to `CANCELLED` or return the cancelled order.
- `std::optional<int> best_bids() const`: returns `bids.begin()->first` or `std::nullopt` when bids are empty.
- `std::optional<int> best_asks() const`: returns `asks.begin()->first` or `std::nullopt` when asks are empty.
- `std::vector<int> get_order_ids(Side side, int price_ticks) const`: Day 6 method; returns the `order_id`s at the requested side/price level in `std::deque` FIFO order, or an empty vector if the level does not exist.
- `std::optional<Order> get_order(int order_id) const`: Day 8 (PR #12) method; linear scan of bids then asks returning a **copy** of the first matching order, or `std::nullopt`. Mutating the copy does not affect the book.
- `bool update_order(int order_id, int remaining_quantity)`: Day 8 (PR #12) method; linear scan. Returns `false` when the order is absent or `remaining_quantity` is negative or greater than or equal to the current `remaining_quantity` (unchanged/increased quantities are rejected). On `0` it erases the order and any empty price level; otherwise it sets `remaining_quantity` and `status` (`PARTIALLY_FILLED` in all reachable cases, since the new value is strictly smaller) while preserving FIFO position. Note the `remaining == original ? NEW : PARTIALLY_FILLED` ternary in code: the `NEW` branch is unreachable under the strict-decrease guard.
- `std::optional<Order> get_best_opposing_order(Side incoming_side) const`: Day 8 (PR #12) method; for `BUY` returns a copy of `asks.begin()`'s front order (lowest ask, FIFO-first), for any other side a copy of `bids.begin()`'s front order (highest bid); `std::nullopt` when that side is empty. This is the retrieval primitive used by `MatchingEngine`.

Method names are plural (`best_bids()`, `best_asks()`) as defined in the actual header and source. Each level stores a `std::deque<Order>`; cancellation, lookup and updates are implemented by linear scan, while trade-driven quantity updates inside matching, removal of filled orders **by the matcher**, order-ID lookup index, market orders, execution reports and full lifecycle transitions are not implemented.

## 6. Required Invariants (Design Targets)

These conditions must hold after every valid operation once the related functionality exists. Current code enforces only some of them (FIFO order, empty-level removal, best-price correctness, strictly-decreasing quantities via `update_order`); validation and full lifecycle handling are not implemented, and matching does not yet maintain the fill-related invariants:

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
- Supported order types beyond resting limit orders (market orders need an `OrderType` and expiry rule).
- Time-in-force and remainder policy (what happens to an unmatched incoming remainder).
- Self-trade prevention policy.
- Order-ID validation, duplicate handling and cancellation semantics (status transition to `CANCELLED`, partial-fill cancellation, dedicated lookup-index design); linear-scan cancellation with middle-of-deque removal is implemented in Day 6 (PR #10), quantity updates in Day 8 (PR #12).
- `ACCEPTED`/`REJECTED` states and full status-transition rules in code (`FILLED`/`CANCELLED` exist in the enum but are never assigned by current code).
- Error/response schema for Python–C++ integration (Contract 2 freeze with Member 3).
- Formal C++ test framework and dedicated `MatchingEngine` tests (current checks are `assert` in `main.cpp` and never call the matcher).
- Execution-price policy is **settled in code** for the single-trade case (resting price, §4); it still needs a recorded team decision before multi-level matching is built on it.

## 9. Verification Scope

The executable `exchange` target in `cpp/src/main.cpp` uses `assert` checks (not a formal unit-test framework) for:

- Day 5: Empty book (no best bid or best ask).
- Day 5: Inserting two BUY orders and checking the highest bid (`15000`).
- Day 5: Inserting two SELL orders and checking the lowest ask (`15200`).
- Day 6: Cancelling BUY order `102` and checking best bid remains `15000`; cancelling SELL order `103` and checking best ask remains `15200`.
- Day 6: Cancelling nonexistent order `999` returns `false`; cancelling remaining BUY/SELL orders leaves no best bid/ask (also checking empty price-level cleanup indirectly).
- Day 6: FIFO queue order for BUY IDs `105,106,107` at `15000` via `get_order_ids()`, and FIFO preservation `{105,107}` after cancelling middle order `106`.

Day 7 adds SELL-side FIFO ordering (`201,202,203`), FIFO preservation after middle SELL cancellation (`201,203`), cancellation isolation across price levels (`{205}` at `15700` while best ask remains `15500`), and repeated cancellation returning `false`.

Day 8 (PR #12) adds Tests 15–18 for `get_best_opposing_order` (lowest ask for BUY, highest bid for SELL, FIFO-first at the best price, empty side) and Tests 19–29 for `update_order`/`get_order` (partial BUY/SELL updates with `PARTIALLY_FILLED`, rejection of unchanged/increased/negative/nonexistent updates, removal at zero, FIFO preservation, empty-level removal).

These are assertion-based checks, not a comprehensive unit-test suite. **They do not call `MatchingEngine::match_order` at all:** crossing behaviour, trade fields, and post-trade book state have no repository tests (an uncommitted audit probe on 25 Dec 2026 observed correct trade fields with book quantities unchanged; see `VALIDATION.md` M1–M6). They also do not test duplicate rejection, invalid inputs, or lifecycle status transitions (including `OrderStatus::CANCELLED`). In a Release build with `NDEBUG`, `assert` checks are disabled. Builder/audit output on 25 Dec 2026 IST was `All Day 5, Day 6, Day 7 and Day 8 OrderBook tests passed!` (exit 0, clean build); this is builder self-testing, not independent validation. Exact commands and observed results are recorded in `VALIDATION.md`.

## 10. Current implementation addendum — 29 December 2026

The current working tree has implemented the previously planned matching and
server layers while retaining the original `exchange` executable:

- `MatchingEngine::submit()` validates IDs, sides, quantities, limit/market
  prices, duplicate IDs and same-owner crossing orders.
- Matching loops over the best opposing level, preserves FIFO at equal prices,
  emits fills at resting prices, updates remaining quantities, removes filled
  orders and empty levels, rests a limit remainder, and expires a market
  remainder.
- `MatchingEngine::cancel_owned()` rejects cancellation by a different owner;
  successful cancellation records `CANCELLED` and removes the active order.
- `ProtocolHandler` and `tcp_server.cpp` implement newline-delimited JSON
  routing with per-client buffers, four-or-more-client polling, fill routing,
  book-update broadcasts, 4096-byte rejection, global message sequencing and
  reset-to-sequence-zero behavior.
- The C++ test suite now includes the original OrderBook checks, matching
  behavior, protocol routing/validation, and a black-box TCP integration test.

The organiser file `docs/contract2_v1.md` is not present in this checkout or
any inspected Git ref. Therefore the protocol implementation is recorded as
task-aligned working behavior, not as independently confirmed exact Contract
2 compliance. The missing file must be compared before submission.
