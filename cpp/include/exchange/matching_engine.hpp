#pragma once

#include "exchange/types.hpp"
#include "exchange/order_book.hpp"

namespace exchange {
    class MatchingEngine {
        public:
        std::vector<Trade> match_order(Order incoming,OrderBook& book);
        OrderResult submit(const Order& order);
        CancelResult cancel(int order_id);
        CancelResult cancel_owned(int order_id, int owner_id);
        int order_owner(int order_id) const;
        OrderBookSnapshot snapshot() const;
        OrderStatus status_of(int order_id) const;
        bool has_seen_order(int order_id) const;
        int order_remaining_quantity(int order_id) const;
        std::optional<int> best_bids() const;
        std::optional<int> best_asks() const;
        std::vector<int> get_order_ids(Side side, int price_ticks) const;
        int level_quantity(Side side, int price_ticks) const;
        bool check_invariants() const;
        std::uint64_t trade_count() const;
        const std::vector<Fill>& trade_history() const;

        void reset();

        private:
        OrderBook book_;
        std::uint64_t next_trade_id_ = 1;
        std::uint64_t next_sequence_ = 1;
        std::vector<Fill> trades_;
    };
}
