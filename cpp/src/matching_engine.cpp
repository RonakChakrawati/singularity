#include "exchange/matching_engine.hpp"

#include <algorithm>

namespace exchange {

namespace {

Side opposite(Side side) {
    return side == Side::BUY ? Side::SELL : Side::BUY;
}

bool crosses(const Order& incoming, const Order& resting) {
    if (incoming.type == OrderType::MARKET) return true;
    return incoming.side == Side::BUY
               ? resting.price_ticks <= incoming.price_ticks
               : resting.price_ticks >= incoming.price_ticks;
}

Fill make_fill(std::uint64_t trade_id, const Order& incoming,
               const Order& resting, int quantity) {
    Fill fill;
    fill.trade_id = trade_id;
    fill.buy_order_id = incoming.side == Side::BUY
                            ? incoming.order_id : resting.order_id;
    fill.sell_order_id = incoming.side == Side::SELL
                             ? incoming.order_id : resting.order_id;
    fill.incoming_order_id = incoming.order_id;
    fill.counterparty_order_id = resting.order_id;
    fill.price_ticks = resting.price_ticks;
    fill.quantity = quantity;
    fill.incoming_owner_id = incoming.owner_id;
    fill.counterparty_owner_id = resting.owner_id;
    return fill;
}

}  // namespace

std::vector<Trade> MatchingEngine::match_order(Order incoming, OrderBook& book) {
    std::vector<Trade> trades;
    if (incoming.original_quantity <= 0 || incoming.remaining_quantity <= 0) {
        return trades;
    }

    while (incoming.remaining_quantity > 0) {
        auto resting = book.get_best_opposing_order(incoming.side);
        if (!resting.has_value() || !crosses(incoming, resting.value())) break;

        const int quantity = std::min(incoming.remaining_quantity,
                                      resting->remaining_quantity);
        Trade trade;
        trade.buy_order_id = incoming.side == Side::BUY
                                 ? incoming.order_id : resting->order_id;
        trade.sell_order_id = incoming.side == Side::SELL
                                  ? incoming.order_id : resting->order_id;
        trade.price_ticks = resting->price_ticks;
        trade.quantity = quantity;
        trades.push_back(trade);

        incoming.remaining_quantity -= quantity;
        book.update_order(resting->order_id,
                          resting->remaining_quantity - quantity);
    }
    return trades;
}

OrderResult MatchingEngine::submit(const Order& order) {
    OrderResult result;
    result.order_id = order.order_id;
    result.status = OrderStatus::REJECTED;

    if (order.order_id <= 0) {
        result.reason = RejectReason::INVALID_ORDER_ID;
        return result;
    }
    if (order.side != Side::BUY && order.side != Side::SELL) {
        result.reason = RejectReason::INVALID_SIDE;
        return result;
    }
    if (order.original_quantity <= 0) {
        result.reason = RejectReason::INVALID_QUANTITY;
        return result;
    }
    if (order.type == OrderType::LIMIT && order.price_ticks <= 0) {
        result.reason = RejectReason::INVALID_PRICE;
        return result;
    }
    if (order.type == OrderType::MARKET && order.price_ticks != 0) {
        result.reason = RejectReason::INVALID_PRICE;
        return result;
    }
    if (book_.has_seen_id(order.order_id)) {
        result.reason = RejectReason::DUPLICATE_ORDER_ID;
        return result;
    }

    Order working = order;
    working.remaining_quantity = working.original_quantity;
    working.status = OrderStatus::ACCEPTED;
    working.sequence_number = static_cast<int>(next_sequence_++);

    // Contract 2 v1 permits self-trades; no owner-based rejection here.

    while (working.remaining_quantity > 0) {
        auto resting = book_.get_best_opposing_order(working.side);
        if (!resting.has_value() || !crosses(working, resting.value())) break;

        const int quantity = std::min(working.remaining_quantity,
                                      resting->remaining_quantity);
        Fill fill = make_fill(next_trade_id_++, working, resting.value(), quantity);
        working.remaining_quantity -= quantity;
        result.fills.push_back(fill);
        trades_.push_back(fill);

        const int new_remaining = resting->remaining_quantity - quantity;
        book_.update_order(resting->order_id, new_remaining);
        if (new_remaining == 0) {
            book_.set_terminal_status(resting->order_id, OrderStatus::FILLED);
        }
    }

    result.remaining_quantity = working.remaining_quantity;
    if (working.remaining_quantity == 0) {
        result.status = OrderStatus::FILLED;
        book_.mark_seen(working.order_id);
        book_.set_terminal_status(working.order_id, OrderStatus::FILLED);
    } else if (working.type == OrderType::MARKET) {
        result.status = OrderStatus::CANCELLED;
        result.expired_quantity = working.remaining_quantity;
        book_.mark_seen(working.order_id);
        book_.set_terminal_status(working.order_id, OrderStatus::CANCELLED);
    } else {
        working.status = result.fills.empty()
                             ? OrderStatus::ACCEPTED
                             : OrderStatus::PARTIALLY_FILLED;
        book_.add_order(working);
        result.status = working.status;
    }
    return result;
}

CancelResult MatchingEngine::cancel(int order_id) {
    return book_.cancel_order_result(order_id);
}

CancelResult MatchingEngine::cancel_owned(int order_id, int owner_id) {
    auto order = book_.get_order(order_id);
    if (!order.has_value()) return book_.cancel_order_result(order_id);
    if (order->owner_id != owner_id) {
        CancelResult result;
        result.order_id = order_id;
        result.reason = RejectReason::ORDER_NOT_ACTIVE;
        return result;
    }
    return book_.cancel_order_result(order_id);
}

int MatchingEngine::order_owner(int order_id) const {
    auto order = book_.get_order(order_id);
    return order.has_value() ? order->owner_id : 0;
}

OrderBookSnapshot MatchingEngine::snapshot() const {
    return book_.snapshot();
}

OrderStatus MatchingEngine::status_of(int order_id) const {
    return book_.status_of(order_id);
}

bool MatchingEngine::has_seen_order(int order_id) const {
    if (order_id <= 0) return false;
    return book_.has_seen_id(order_id) ||
           book_.status_of(order_id) != OrderStatus::REJECTED;
}

int MatchingEngine::order_remaining_quantity(int order_id) const {
    auto order = book_.get_order(order_id);
    return order.has_value() ? order->remaining_quantity : 0;
}

std::optional<int> MatchingEngine::best_bids() const { return book_.best_bids(); }
std::optional<int> MatchingEngine::best_asks() const { return book_.best_asks(); }

std::vector<int> MatchingEngine::get_order_ids(Side side, int price_ticks) const {
    return book_.get_order_ids(side, price_ticks);
}

int MatchingEngine::level_quantity(Side side, int price_ticks) const {
    return book_.level_quantity(side, price_ticks);
}

bool MatchingEngine::check_invariants() const { return book_.check_invariants(); }

std::uint64_t MatchingEngine::trade_count() const { return next_trade_id_ - 1; }

const std::vector<Fill>& MatchingEngine::trade_history() const { return trades_; }

void MatchingEngine::reset() {
    book_ = OrderBook{};
    next_trade_id_ = 1;
    next_sequence_ = 1;
    trades_.clear();
}

}  // namespace exchange
