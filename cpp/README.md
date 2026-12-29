# C++ exchange core

Member 2 owns the C++ exchange component. CMake builds four executables:

- `exchange` preserves the original 29 `assert`-based `OrderBook` checks.
- `matching_engine_tests` tests matching and lifecycle behavior.
- `protocol_tests` tests the in-process protocol handler.
- `engine` runs the TCP JSON Lines server.

## Build and test

From the repository root:

```bash
cmake -S cpp -B cpp/build -DCMAKE_BUILD_TYPE=Debug
cmake --build cpp/build --parallel
ctest --test-dir cpp/build --output-on-failure
```

CTest registers four tests. The TCP test binds localhost and may need socket
permission in a restricted sandbox.

Run the server manually with:

```bash
./cpp/build/engine --port 9000
```

Diagnostics go to stderr. Protocol responses go to client sockets.

## Order book and matching

`OrderBook` stores descending bid levels and ascending ask levels. Each price
level uses a FIFO `std::deque<Order>`. `MatchingEngine::submit()` repeatedly
selects the best opposing order, preserves FIFO at an equal price, executes at
the resting price, updates remaining quantities, removes filled orders, and
rests an unfilled limit remainder. An unfilled market remainder becomes
cancelled with reason `market_unfilled`.

The protocol handler assigns order IDs at the protocol layer. `ProtocolHandler`
starts `next_order_id_` at `1` and `reset` returns it to `1`; the
`MatchingEngine` does not generate protocol IDs. `MatchingEngine::submit()`
rejects invalid IDs, sides, quantities, prices, and duplicate IDs. The current
implementation's v1 behavior permits self-trades; the organiser's exact policy
is unverified. The `owner_id` field controls
cancellation ownership; it does not prevent a same-owner match.

The legacy `MatchingEngine::match_order()` helper remains a separate
multi-trade helper: it mutates resting quantities and returns `Trade` values,
but does not return full lifecycle results. The server and dedicated matching
tests use `submit()` for the stateful production path.

## TCP behavior

The server uses one `poll()` loop and an independent receive buffer per client.
It handles fragmented lines and multiple newline-delimited messages in one
read. A line may contain at most 4096 bytes including its newline. Oversized or
malformed input gets an `error` response for the sender followed by a
`book_update` broadcast.

Supported request types are `new_order`, `cancel`, and `reset`.

- `new_order` requires `client_id`, `side` (`buy` or `sell`), and integer `qty`.
  Limit orders require integer `price`; market orders use
  `"order_type":"market"` and omit `price`.
- `cancel` requires integer `order_id`. Unknown IDs, filled orders, cancelled
  orders, and non-owner requests are rejected with distinct reasons.
- `reset` accepts no tick or a tick of `1`, `5`, or `10`. It clears the book,
  trade history, client registrations, owner assignments, and last trade, then
  broadcasts `book_update` with `seq` zero.

For an accepted order, the sender receives `ack`, incoming fills, an optional
market-remainder `cancelled` message, and a final `book_update`. The resting
owner receives its fill with the same `trade_id`. Every connected client
receives each book update. The book update contains up to five bid and ask
levels with aggregated remaining quantity, a global sequence number, and
`last_trade`.

Rejected requests and malformed lines increment the global sequence and still
produce a book update. `reset` is the exception: it sets the sequence to zero
and emits only the reset book update.

Disconnecting a client does not remove its resting orders. Ownership is tied to
the connection, so a later connection does not regain the old owner assignment
by reusing a `client_id`.

## Validation boundary

The local 29 December 2026 audit built this branch on macOS arm64 with Apple
clang 21.0.0 and CMake 4.3.0. All four CTest entries passed with localhost
socket access. Hosted CI run `52581294018` on `77b2cda` passed its Ubuntu C++, Windows/MSVC
C++, and Python jobs.
These are builder/CI results, not independent validator sign-off.

The organiser-supplied `docs/contract2_v1.md` and `docs/schemas/` are absent
from the checkout and inspected local Git refs. The behavior above is therefore
documented from the implementation and tests, not presented as independently
confirmed exact Contract 2 compliance.

The engine is single-instrument. It has no persistence or fee model. The bot
component is present through merged PR #17 and has builder-reported
fake-simulator checks, but no recorded independent live-engine validation.
