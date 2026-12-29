# Order Book Design

## 1. Purpose and Scope

The order book stores active resting buy and sell limit orders for one financial instrument.

It organizes orders by price and arrival time so that a matching engine can execute compatible orders according to price-time priority. This note preserves the agreed exchange architecture and separates:

> Historical baseline note: the dated Day 5, Day 6, Day 8, and 25 December
> implementation-gap entries below preserve the state recorded before the
> current matching and protocol implementation. The current source files and
> Sections 10–11 are authoritative for the checked-out branch and the recorded
> remote-main comparison.

- **Implemented in Day 5 scope (commit `742c5a3`, `feature/trading-engine`):** price-level storage, resting-order insertion including FIFO insertion via `std::deque<Order>` and `push_back()`, and best bid/ask retrieval.
- **Implemented in Day 6 scope (PR #10 `fe64605`, merged from `feature/trading-engine`):** FIFO queue-order inspection via `get_order_ids()`, cancellation by order ID across BUY and SELL sides, removal of empty price levels, and preservation of FIFO ordering after cancellation.
- **Historical Day 8 scope (PR #12 `5009539`/`b5ceb39`/`c6481e4`; PR #13 `447e5ce`):** `OrderBook::get_order()` (lookup by ID, returns a copy), `OrderBook::update_order()` (remaining-quantity updates with rejection of negative/unchanged/increased values; zero removes the order and any empty level), `OrderBook::get_best_opposing_order()` (front order of the best opposite level), `Trade` struct, and the first `MatchingEngine::match_order()` implementation. The Day 8 record described that implementation as a single-trade matcher. The current source now loops across matching resting orders, as described below.
- **Historical 25 December gap:** updating resting/incoming quantities after a match, removing fully consumed resting orders during matching, matching against multiple orders/levels, inserting remainders, market orders, execution reports beyond the returned `Trade`, full lifecycle transitions, input validation/rejection, and duplicate-ID prevention were not implemented at that checkpoint. The current branch implements matching through `MatchingEngine::match_order()` and `MatchingEngine::submit()`, with lifecycle and wire behavior in the protocol layer. The dedicated order-ID location index remains unimplemented; book lookups still scan levels and queues linearly.

At the 25 December baseline, Day 7 added five hand-worked assertion checks in
`cpp/src/main.cpp`, and Day 8 added Tests 15–29 for best-opposing retrieval and
`update_order`. That baseline had no `MatchingEngine` cases in `main.cpp`. The
current branch adds dedicated matching and protocol tests, as described in
Section 10.

## 2. Order Data Model

An order is a request to buy or sell a quantity of an asset as a limit or market order.

### Fields in the current `Order` struct

`Order` is defined in `cpp/include/exchange/types.hpp`.

| Field | Current C++ type | Description |
|---|---|---|
| `order_id` | `int` | `MatchingEngine::submit()` requires a positive ID and rejects duplicates. `ProtocolHandler` assigns sequential IDs through `next_order_id_`, starting at `1` and resetting to `1` on reset. |
| `side` | `Side` | `Side::BUY` or `Side::SELL`. |
| `price_ticks` | `int` | Integer limit price in ticks; also the price-level map key. This is the actual field name (not `price`). |
| `original_quantity` | `int` | Initial quantity submitted. |
| `remaining_quantity` | `int` | Quantity not yet executed. |
| `sequence_number` | `int` | Arrival sequence assigned by `MatchingEngine::submit()` for accepted orders. |
| `status` | `OrderStatus` | Current state. The enum has `NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`, `ACCEPTED`, and `REJECTED`. |
| `type` | `OrderType` | `LIMIT` or `MARKET`. Market orders have no resting price. |
| `owner_id` | `int` | Connection owner propagated into fills and used by cancellation checks. The current implementation permits same-owner matches. |

**Implementation gap:** the handbook design sketch uses `int64_t` for IDs, price ticks and quantities; the current code uses `int`. The current `Order` has no `executed_quantity` field, so the quantity invariant is derived from original and remaining quantities rather than stored directly.

### Integer price representation

Prices are stored as integer `price_ticks` rather than floating-point numbers to avoid equality and rounding problems at price levels. The protocol accepts tick sizes `1`, `5`, and `10` and rejects limit prices that are not divisible by the selected tick size. The repository does not define a conversion from ticks to displayed currency units.

## 3. Order Lifecycle

### Current `OrderStatus` enum

`OrderStatus` currently contains: `NEW`, `PARTIALLY_FILLED`, `FILLED`, `CANCELLED`, `ACCEPTED`, and `REJECTED`.

### Planned lifecycle from the handbook

The handbook and team reference describe the full lifecycle as:

- `NEW -> ACCEPTED -> PARTIALLY_FILLED -> FILLED`
- `ACCEPTED -> CANCELLED` (remaining quantity removed; prior fills preserved)
- `PARTIALLY_FILLED -> CANCELLED`
- `NEW -> REJECTED` (invalid side, price, quantity or duplicate active ID)

`MatchingEngine::submit()` copies a valid input order, sets its working status to
`ACCEPTED`, and then returns `FILLED`, `PARTIALLY_FILLED`, or `CANCELLED` after
matching. A resting limit remainder is stored as `ACCEPTED` or
`PARTIALLY_FILLED`. Rejected protocol requests return a rejected acknowledgement.
`OrderBook::cancel_order_result()` removes active orders and records terminal
status `CANCELLED`. A terminal order cannot become active again.

### Current `RejectReason` enum

`RejectReason` contains `NONE`, `INVALID_SIDE`, `INVALID_PRICE`,
`INVALID_QUANTITY`, `INVALID_ORDER_ID`, `DUPLICATE_ORDER_ID`,
`UNKNOWN_ORDER_ID`, `ORDER_NOT_ACTIVE`, `SELF_TRADE`, `INVALID_REQUEST`,
`MALFORMED_JSON`, `UNSUPPORTED_VERSION`, `UNKNOWN_MESSAGE_TYPE`,
`DUPLICATE_CLIENT_ID`, `INVALID_TICK_SIZE`, and `OFF_TICK_PRICE`.

### Lifecycle invariant

`Original quantity = Executed quantity + Remaining quantity`

An order becomes `FILLED` when `remaining_quantity` reaches zero. A cancellation removes only the unexecuted quantity.

## 4. Price-Time Priority and Matching

### Legacy matching helper: `MatchingEngine::match_order`

`match_order(Order incoming, OrderBook& book)` returns a `std::vector<Trade>`
with zero or more elements. It takes the incoming order by value and mutates
the supplied `OrderBook` when it consumes resting orders:

1. `book.get_best_opposing_order(incoming.side)` — lowest ask (front/FIFO-first at that price) for a BUY, highest bid for a SELL; empty opposing side returns no trade.
2. Crossing check: BUY trades only if `incoming.price_ticks >= resting.price_ticks`; SELL only if `incoming.price_ticks <= resting.price_ticks`.
3. Executable quantity `trade_quantity = min(incoming.remaining_quantity, resting.remaining_quantity)`.
4. One `Trade{buy_order_id, sell_order_id, price_ticks, quantity}` at the
   resting order's price, with buy and sell IDs assigned for both orientations.
5. The incoming copy loses the executed quantity. The helper calls
   `OrderBook::update_order()` for each resting order, so partial quantities are
   updated and fully consumed resting orders are removed.

The helper does not validate the full order lifecycle, assign trade IDs, return
an `OrderResult`, rest a limit remainder, or record the incoming order's final
status. `MatchingEngine::submit()` is the stateful production path used by the
protocol and dedicated matching tests.

### Historical 25 December baseline

At the 25 December 2026 checkpoint, the repository had not yet added the
stateful matching implementation or dedicated matching tests. The current
branch now has both `match_order()` and `submit()` implementations. The dated
gap is historical and does not describe the current source.

## 5. Data Structures: Design and Implementation

### Ordered price levels

| Side | Container | Ordering | Status |
|---|---|---|---|
| Bids | `std::map<int, std::deque<Order>, std::greater<int>> bids` | Descending by `price_ticks`; highest bid first | Implemented in `742c5a3` (Day 5 scope) |
| Asks | `std::map<int, std::deque<Order>> asks` | Ascending by `price_ticks`; lowest ask first | Implemented in `742c5a3` (Day 5 scope) |

The ordered `std::map` gives the best price at `bids.begin()` or `asks.begin()` and keeps levels sorted as new prices arrive.

### FIFO queues per price level

Each price level stores a `std::deque<Order>`. Day 5 implemented FIFO queue insertion: `add_order()` appends with `push_back()`, so orders are stored in arrival order within a price level. Day 6 (`fe64605`, PR #10) adds `get_order_ids(Side, int price_ticks)` to inspect the `order_id`s at a level in FIFO order, and adds cancellation with empty price-level removal. Day 8 (PR #12) adds `get_best_opposing_order()`, which reads the front order of the best opposing level, and `update_order()` for quantity changes. Both matching paths use `update_order()` to reduce or remove resting orders. `submit()` also records fills, terminal statuses, and the incoming remainder policy.

### Order-ID lookup (design, not implemented)

Cancellation and duplicate-ID checks need fast lookup by `order_id`. The
planned design is an `std::unordered_map` from `order_id` to the order's book
location. **This dedicated location index is not implemented.** The current
`OrderBook` uses `std::unordered_set<int> seen_ids` for duplicate and terminal
ID tracking and `std::unordered_map<int, OrderStatus> terminal_statuses` for
statuses after an order leaves the active queues. Active-order lookup and
cancellation still scan the bid and ask maps and their deques linearly.

### Implemented `OrderBook` API (Day 5 PR #9 + Day 6 PR #10 + Day 8 PR #12)

Declared in `cpp/include/exchange/order_book.hpp`, implemented in `cpp/src/order_book.cpp`:

- `void add_order(const Order& order)`: appends a resting limit order with `push_back()` to `bids[order.price_ticks]` if `side == Side::BUY`, otherwise to `asks[order.price_ticks]`. It rejects non-positive IDs or quantities, quantities above the original quantity, duplicate seen IDs, invalid limit prices, and market orders. It does not validate `side`; any non-`BUY` value goes to `asks`. The protocol and `MatchingEngine::submit()` perform the higher-level request validation.
- `bool cancel_order(int order_id)`: linearly searches BUY (bid) price levels and their deques, then SELL (ask) price levels and their deques; removes the first matching order, preserves FIFO order of the remaining orders, records terminal status `CANCELLED`, erases the price level if its deque becomes empty, and returns `true`; returns `false` if no matching resting order exists. It does not return the cancelled order.
- `std::optional<int> best_bids() const`: returns `bids.begin()->first` or `std::nullopt` when bids are empty.
- `std::optional<int> best_asks() const`: returns `asks.begin()->first` or `std::nullopt` when asks are empty.
- `std::vector<int> get_order_ids(Side side, int price_ticks) const`: Day 6 method; returns the `order_id`s at the requested side/price level in `std::deque` FIFO order, or an empty vector if the level does not exist.
- `std::optional<Order> get_order(int order_id) const`: Day 8 (PR #12) method; linear scan of bids then asks returning a **copy** of the first matching order, or `std::nullopt`. Mutating the copy does not affect the book.
- `bool update_order(int order_id, int remaining_quantity)`: Day 8 (PR #12) method; linear scan. Returns `false` when the order is absent or `remaining_quantity` is negative or greater than or equal to the current `remaining_quantity` (unchanged/increased quantities are rejected). On `0` it erases the order and any empty price level; otherwise it sets `remaining_quantity` and `status` (`PARTIALLY_FILLED` in all reachable cases, since the new value is strictly smaller) while preserving FIFO position. Note the `remaining == original ? NEW : PARTIALLY_FILLED` ternary in code: the `NEW` branch is unreachable under the strict-decrease guard.
- `std::optional<Order> get_best_opposing_order(Side incoming_side) const`: Day 8 (PR #12) method; for `BUY` returns a copy of `asks.begin()`'s front order (lowest ask, FIFO-first), for any other side a copy of `bids.begin()`'s front order (highest bid); `std::nullopt` when that side is empty. This is the retrieval primitive used by `MatchingEngine`.

### Cancellation methods

The headers expose these cancellation methods:

- `OrderBook::cancel_order(int)` calls `cancel_order_result()` and returns only
  whether an active order was removed.
- `OrderBook::cancel_order_result(int)` scans bids and asks, removes the first
  matching active order, preserves the remaining FIFO order, removes an empty
  price level, decrements `active_count`, and records terminal status
  `CANCELLED`. It returns `CancelResult` with the cancelled quantity and prior
  status. For a missing ID, it returns `UNKNOWN_ORDER_ID` when the ID was never
  seen and `ORDER_NOT_ACTIVE` when the ID was already seen.
- `MatchingEngine::cancel(int)` delegates to `OrderBook::cancel_order_result()`.
  `MatchingEngine::cancel_owned(int, int)` first checks the active order's
  `owner_id`; a mismatch returns `ORDER_NOT_ACTIVE`, and a match delegates to
  `OrderBook::cancel_order_result()`.

`ProtocolHandler` does not call `cancel_owned()`. It checks the order status and
owner through `status_of()` and `order_owner()`, maps protocol reasons such as
`unknown_order`, `already_filled`, `already_cancelled`, and `not_owner`, then
calls `MatchingEngine::cancel()` for an authorized active order.

Method names are plural (`best_bids()`, `best_asks()`) as defined in the actual header and source. Each level stores a `std::deque<Order>`. Cancellation, lookup, and updates use linear scans. The dedicated order-ID location index remains unimplemented. The matching engine, protocol, and lifecycle behavior are implemented in `MatchingEngine::submit()` and `ProtocolHandler`; `match_order()` is a separate multi-trade helper that mutates resting book quantities but does not return lifecycle results.

## 6. Required Invariants (Design Targets)

These conditions must hold after every valid operation. `OrderBook::check_invariants()` checks active quantity bounds, side and price consistency, empty levels, crossed best prices, and active-count accounting. The matching tests cover fill reconciliation and terminal status transitions. The order-ID location index is still absent.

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
- **Explicit validation and lifecycle rules** in `MatchingEngine::submit()` and
  `ProtocolHandler` before an order touches the book. Direct `OrderBook` APIs
  remain lower-level primitives.

### Rejected alternatives

- **One unsorted list for all orders with linear scans:** simple for ten orders, but each best-price search or fill is O(N) and too slow for larger books. Replaced by price-level maps plus FIFO queues.
- **`std::vector<Order>` per price level:** insertion at the front or removal from the middle is O(N) and shifts other orders. Rejected in favor of `std::deque<Order>`.
- **`std::map` for order-ID lookup:** O(log N) lookup; accepted correctness-wise but rejected as the primary design because `std::unordered_map` is expected O(1). A map remains an acceptable fallback if ordered iteration is needed.
- **Floating-point prices:** rejected because equality and rounding errors make price-level grouping and tick comparisons unreliable.
- **A sorted vector for price levels:** insertion and deletion are O(N) per level change; rejected in favor of `std::map` O(log P) operations.

## 8. Open Design Decisions

The following remain outside the current implementation or require organiser confirmation:

- Tick-size conversion and displayed price/quantity units.
- Time-in-force beyond the current limit remainder and market-expiry behavior.
- Self-trade policy. The current implementation permits same-owner matches;
  organiser policy is unverified.
- A dedicated order-ID location index. Current cancellation and lookup use linear scans.
- Exact organiser confirmation of the JSON Lines response schema. The implementation and tests exist, but `docs/contract2_v1.md` and `docs/schemas/` are absent.
- A non-assert C++ test framework. The repository has four CTest executables, and the test programs use `assert` checks.
- Fee, persistence, and multi-instrument behavior.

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

These original checks are assertion-based and remain focused on `OrderBook` behavior. At the 25 December baseline they did not call the matcher. The current branch adds `matching_engine_tests`, `protocol_tests`, and the TCP integration test. The test programs still use `assert`, which is disabled when `NDEBUG` is defined. The 29 December local audit passed all four CTest entries with localhost socket access. This is builder and integration evidence, not independent validation. Exact commands and observed results are recorded in `VALIDATION.md`.

## 10. Current implementation addendum — 29 December 2026

The current branch retains the original `exchange` executable and adds the
stateful matching and server layers.

### Implementation status

- `MatchingEngine::submit()` requires a positive order ID, valid side and
  quantity, a positive limit price or a zero market price, and a unique ID. It
  sets the working order to `ACCEPTED` before matching.
- `submit()` walks the best opposing order repeatedly, preserves FIFO at equal
  prices, emits `Fill` records at resting prices, updates remaining quantities,
  removes filled orders and empty levels, rests a limit remainder, and marks an
  unfilled market remainder as `CANCELLED`.
- `MatchingEngine::match_order()` is a separate helper. It can return multiple
  `Trade` records and updates the supplied book's resting orders, but it takes
  the incoming order by value and does not return `OrderResult` lifecycle data.
- `ProtocolHandler` assigns `order_id` values with `next_order_id_`, beginning
  at `1`. It resets the counter to `1` when it handles `reset`. The
  `MatchingEngine` itself does not generate IDs.
- `MatchingEngine::cancel()` delegates to `OrderBook::cancel_order_result()`.
  `cancel_owned()` performs a direct owner check, but the protocol handler uses
  its own owner check and then calls `cancel()`.
- `ProtocolHandler` and `tcp_server.cpp` implement newline-delimited JSON,
  per-client buffers, multi-client polling, fill routing, book-update
  broadcasts, 4096-byte line rejection, message sequencing, ownership checks,
  and reset-to-sequence-zero behavior.
- Same-owner crossing is permitted by the current implementation. The
  organiser's self-trade requirement is not confirmed because the organiser
  specification is absent.

### Automated test status

The repository contains the original `OrderBook` assertions,
`matching_engine_tests`, `protocol_tests`, and a black-box TCP integration test.
The 29 December 2026 local audit passed all four CTest entries with localhost
socket access. This proves the checked-in automated test cases passed. It is
not an independent review.

### Organiser-contract status

`docs/contract2_v1.md` and the `docs/schemas/` directory are absent from the
checkout. A search of all reachable Git objects and refs also found no such
file or directory. The source history contains implementation commits that
refer to Contract 2, but it does not contain the organiser specification or
schemas. The protocol behavior is therefore documented as implemented and
automated-tested behavior, not as exact organiser-contract compliance.

## 11. Remote-main correction — 30 December 2026

The reconciliation branch is based on `origin/main` at `77b2cda`. PRs #19–#22
preserve the matching/data structures described above and harden the protocol's
cancel-ID, 4096-byte framing, UTF-8, Unicode character-counting and strict-JSON
behavior. The implementation facts in Sections 2–10 were checked against this
same source tree.

The distinction between implementation and compliance is intentional:

- **Implemented:** the source permits same-owner crossing, `ProtocolHandler`
  allocates sequential IDs from 1 and resets to 1, `seen_ids` and
  `terminal_statuses` are present, and no active-order location index exists.
- **Automated-tested:** the repository's four CTest entries pass on the latest
  remote tree in a fresh archive audit, and hosted CI run `52581294018` on `77b2cda` passed its Linux, Windows/MSVC
  and Python jobs.
- **Independently validated:** no completed validator sign-off is recorded.
- **Organiser-contract compliance:** unverified. The organiser's self-trade
  policy and exact JSON schemas cannot be confirmed because
  `docs/contract2_v1.md` and `docs/schemas/` are absent from the checkout and
  all inspected reachable refs. A source comment or passing local test is not
  evidence that the organiser permits same-owner trades.
