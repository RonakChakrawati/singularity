#include "exchange/matching_engine.hpp"

#include <cassert>
#include <iostream>

namespace {

exchange::Order limit(int id, exchange::Side side, int price, int quantity,
                      int owner = 0) {
    exchange::Order order;
    order.order_id = id;
    order.side = side;
    order.type = exchange::OrderType::LIMIT;
    order.price_ticks = price;
    order.original_quantity = quantity;
    order.remaining_quantity = quantity;
    order.owner_id = owner;
    return order;
}

exchange::Order market(int id, exchange::Side side, int quantity,
                       int owner = 0) {
    exchange::Order order = limit(id, side, 0, quantity, owner);
    order.type = exchange::OrderType::MARKET;
    return order;
}

void test_multiple_levels_and_fifo() {
    exchange::MatchingEngine engine;
    assert(engine.submit(limit(1, exchange::Side::SELL, 100, 2)).status ==
           exchange::OrderStatus::ACCEPTED);
    assert(engine.submit(limit(2, exchange::Side::SELL, 100, 3)).status ==
           exchange::OrderStatus::ACCEPTED);
    assert(engine.submit(limit(3, exchange::Side::SELL, 105, 3)).status ==
           exchange::OrderStatus::ACCEPTED);

    const auto result = engine.submit(limit(4, exchange::Side::BUY, 110, 7));
    assert(result.status == exchange::OrderStatus::FILLED);
    assert(result.fills.size() == 3);
    assert(result.fills[0].counterparty_order_id == 1);
    assert(result.fills[0].price_ticks == 100);
    assert(result.fills[0].quantity == 2);
    assert(result.fills[1].counterparty_order_id == 2);
    assert(result.fills[1].quantity == 3);
    assert(result.fills[2].counterparty_order_id == 3);
    assert(result.fills[2].price_ticks == 105);
    assert(result.fills[2].quantity == 2);
    assert(engine.order_remaining_quantity(3) == 1);
    assert(engine.status_of(1) == exchange::OrderStatus::FILLED);
    assert(engine.status_of(2) == exchange::OrderStatus::FILLED);
    assert(engine.status_of(3) == exchange::OrderStatus::PARTIALLY_FILLED);
    assert(engine.check_invariants());
}

void test_market_remainder_and_cancel() {
    exchange::MatchingEngine engine;
    engine.submit(limit(10, exchange::Side::BUY, 100, 2));
    const auto result = engine.submit(market(11, exchange::Side::SELL, 5));
    assert(result.fills.size() == 1);
    assert(result.fills[0].price_ticks == 100);
    assert(result.expired_quantity == 3);
    assert(result.status == exchange::OrderStatus::CANCELLED);
    assert(engine.status_of(11) == exchange::OrderStatus::CANCELLED);
    assert(engine.check_invariants());
}

void test_rejection_and_ownership() {
    exchange::MatchingEngine engine;
    assert(engine.submit(limit(20, exchange::Side::SELL, 100, 4, 7)).status ==
           exchange::OrderStatus::ACCEPTED);
    assert(engine.submit(limit(21, exchange::Side::BUY, 101, 1, 7)).reason ==
           exchange::RejectReason::SELF_TRADE);
    assert(engine.submit(limit(21, exchange::Side::BUY, 101, 1, 8)).status ==
           exchange::OrderStatus::FILLED);
    assert(engine.submit(limit(21, exchange::Side::BUY, 101, 1, 8)).reason ==
           exchange::RejectReason::DUPLICATE_ORDER_ID);
    assert(engine.cancel(20).cancelled);
    assert(engine.cancel(20).reason == exchange::RejectReason::ORDER_NOT_ACTIVE);
    assert(engine.cancel(999).reason == exchange::RejectReason::UNKNOWN_ORDER_ID);
    assert(engine.check_invariants());
}

}  // namespace

int main() {
    test_multiple_levels_and_fifo();
    test_market_remainder_and_cancel();
    test_rejection_and_ownership();
    std::cout << "MatchingEngine tests passed!\n";
    return 0;
}
