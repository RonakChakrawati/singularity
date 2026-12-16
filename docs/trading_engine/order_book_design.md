# Order Book Design

## 1. Purpose

The order book stores active buy and sell limit orders for a financial instrument.

It organizes orders by price and arrival time so that the matching engine can execute compatible orders according to price-time priority.

## 2. Order Data Model

An order represents a request to buy or sell a specified quantity of an asset at a specified price.

### Required fields

| Field | Description |
|---|---|
| order_id | Unique identifier for the order |
| side | BUY or SELL |
| price | Limit price of the order |
| original_quantity | Initial quantity submitted |
| remaining_quantity | Quantity not yet executed |
| sequence_number | Arrival sequence used for time priority |
| status | Current lifecycle state of the order |


## 3. Order Lifecycle

An order moves through different states during its lifetime.

| Status | Description |
|---|---|
| NEW | Order has been accepted. |
| PARTIALLY_FILLED | Part of the order has executed. |
| FILLED | Entire order quantity has executed. |
| CANCELLED | Remaining quantity has been cancelled. |

### State transitions

- NEW -> PARTIALLY_FILLED
- NEW -> FILLED
- NEW -> CANCELLED
- PARTIALLY_FILLED -> FILLED
- PARTIALLY_FILLED -> CANCELLED

A cancellation only removes the unexecuted quantity. Previously executed trades remain valid.

### Lifecycle invariant

Original quantity = Executed quantity + Remaining quantity.

An order is FILLED when remaining quantity becomes zero.

### Terminal States

- FILLED: The entire order quantity has been executed.
- CANCELLED: The unexecuted quantity has been removed from the order book.

Both are terminal states. A terminal order cannot become active again.