#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace exchange {

enum class Side { BUY, SELL };

enum class OrderType { LIMIT, MARKET };

enum class OrderStatus {
    NEW,
    PARTIALLY_FILLED,
    FILLED,
    CANCELLED,
    ACCEPTED,
    REJECTED
};

enum class RejectReason {
    NONE,
    INVALID_SIDE,
    INVALID_PRICE,
    INVALID_QUANTITY,
    INVALID_ORDER_ID,
    DUPLICATE_ORDER_ID,
    UNKNOWN_ORDER_ID,
    ORDER_NOT_ACTIVE,
    SELF_TRADE,
    INVALID_REQUEST,
    MALFORMED_JSON,
    UNSUPPORTED_VERSION,
    UNKNOWN_MESSAGE_TYPE,
    DUPLICATE_CLIENT_ID,
    INVALID_TICK_SIZE,
    OFF_TICK_PRICE
};

std::string to_string(Side side);
std::string to_string(OrderStatus status);
std::string to_string(RejectReason reason);

// The first seven fields intentionally retain the original aggregate layout.
// The existing exchange executable constructs Orders positionally.
struct Order {
    int order_id = 0;
    Side side = Side::BUY;
    int price_ticks = 0;
    int original_quantity = 0;
    int remaining_quantity = 0;
    int sequence_number = 0;
    OrderStatus status = OrderStatus::NEW;

    OrderType type = OrderType::LIMIT;
    int owner_id = 0;
};

struct Trade {
    int buy_order_id = 0;
    int sell_order_id = 0;
    int price_ticks = 0;
    int quantity = 0;

    std::uint64_t trade_id = 0;
    int incoming_order_id = 0;
    int counterparty_order_id = 0;
};

struct Fill {
    std::uint64_t trade_id = 0;
    int buy_order_id = 0;
    int sell_order_id = 0;
    int incoming_order_id = 0;
    int counterparty_order_id = 0;
    int price_ticks = 0;
    int quantity = 0;
    int incoming_owner_id = 0;
    int counterparty_owner_id = 0;
};

struct OrderResult {
    int order_id = 0;
    OrderStatus status = OrderStatus::REJECTED;
    int remaining_quantity = 0;
    int expired_quantity = 0;
    std::vector<Fill> fills;
    RejectReason reason = RejectReason::NONE;
};

struct CancelResult {
    int order_id = 0;
    bool cancelled = false;
    int cancelled_quantity = 0;
    OrderStatus previous_status = OrderStatus::REJECTED;
    OrderStatus status = OrderStatus::REJECTED;
    RejectReason reason = RejectReason::NONE;
};

struct BookLevel {
    int price_ticks = 0;
    std::vector<int> order_ids;
};

struct OrderBookSnapshot {
    std::vector<BookLevel> bids;
    std::vector<BookLevel> asks;
};

}  // namespace exchange
