#include "exchange/matching_engine.hpp"
#include <vector>
#include <algorithm>

namespace exchange {
    std::vector<Trade> MatchingEngine::match_order(Order incoming,OrderBook& book) {

        // 1. Find the best opposing order.
        auto resting = book.get_best_opposing_order(incoming.side);

        // 2. Check whether an opposing order exists.
        if (!resting.has_value()) {
            return {};
        }

        // 3. Check whether the prices cross.
        if (incoming.side == Side::BUY) {
            if (incoming.price_ticks < resting->price_ticks) {
                return {};
            }
        }
        else {
            if (incoming.price_ticks > resting->price_ticks) {
                return {};
            }
        }

        // 4. Calculate executable quantity.
        int trade_quantity = std::min(
            incoming.remaining_quantity,
            resting->remaining_quantity
        );

        // 5. Create the trade record.
        Trade trade;

        if (incoming.side == Side::BUY) {
            trade.buy_order_id = incoming.order_id;
            trade.sell_order_id = resting->order_id;
        }
        else {
            trade.buy_order_id = resting->order_id;
            trade.sell_order_id = incoming.order_id;
        }

        trade.price_ticks = resting->price_ticks;
        trade.quantity = trade_quantity;

        // 6. Return the generated trade.
        std::vector<Trade> trades;
        trades.push_back(trade);
        return trades;
    }
}