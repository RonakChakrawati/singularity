# C++ Exchange Core

Member 2 owns the C++ exchange component. It has two executables:

- `exchange` preserves the original 29 assertion-based `OrderBook` checks.
- `engine` runs the TCP JSON Lines exchange server used by the submission harness.

## Build and test

From the repository root:

```bash
cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Debug
cmake --build cpp/build --parallel
ctest --test-dir cpp/build --output-on-failure
```

The suite currently runs the original `exchange` checks, matching-engine
tests, protocol-handler tests, and a four-client TCP integration test. The
TCP test needs permission to bind localhost when run in a restricted sandbox.

Run the server manually with:

```bash
./cpp/build/engine --port 9000
```

Diagnostics are written to stderr. Protocol responses are written to client
sockets; stdout is not used for protocol data.

## Current design

`OrderBook` keeps descending bid price levels and ascending ask price levels.
Each level is a FIFO `std::deque<Order>`. `MatchingEngine::submit()` walks the
best opposing order repeatedly, executes at the resting order's price, updates
both remaining quantities, removes filled levels, and rests an unfilled limit
remainder. An unfilled market remainder is cancelled/expired. Orders from the
same non-zero owner are rejected atomically when they would self-trade.

The existing `exchange` API and aggregate `Order` field order remain intact so
the original executable continues to compile and run. New stateful methods
are additive (`submit`, `cancel_owned`, `snapshot`, and lifecycle helpers).

## TCP behaviour implemented

The server uses one `poll()` loop and supports multiple simultaneous clients.
Each client has an independent receive buffer, so fragmented lines and several
newline-delimited messages in one read are handled independently. Messages
larger than 4096 bytes are rejected without crashing the process.

Supported request types are `connect`, `new_order`, `cancel`, and `reset`.
Orders use `order_id`, `side` (`BUY`/`SELL`), `quantity`, `price_ticks` for
limit orders, optional `order_type` (`LIMIT`/`MARKET`), and optional
`client_id`. `tick_size` accepts only 1, 5, or 10; limit prices must be
positive and divisible by the selected tick size.

For an accepted order, the sender receives `ack`, then its incoming `fill`
messages, then `book_update`. Resting-order owners receive their fill event;
all connected clients receive the final book update. Rejected and malformed
messages still consume a global sequence number. `reset` clears the book,
order/trade history, client registrations, and last trade, then broadcasts a
`book_update` at sequence zero.

## Important limitation

The repository does not currently contain the organiser-supplied
`docs/contract2_v1.md` file; it is absent from all local branches and refs.
The implementation above follows the protocol requirements recorded in the
current task and the earlier `feat/engine-matching-ci` implementation, but an
exact organiser schema comparison remains required when that file is supplied.
Do not describe this as independently verified Contract 2 compliance yet.

The engine is single-instrument and has no persistence or fee model. Client
disconnects do not delete resting orders; a disconnected owner must reconnect
with its client ID before it can cancel its own order.
