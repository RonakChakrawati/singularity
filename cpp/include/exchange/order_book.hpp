#pragma once

#include "exchange/types.hpp"
#include <vector>
#include <map>
#include <deque>
#include <optional>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <cstddef>

namespace exchange{
    class OrderBook{
        private:
            std::map<int,std::deque<Order>> asks;
            std::map<int,std::deque<Order>,std::greater<int>> bids;
            std::unordered_set<int> seen_ids;
            std::unordered_map<int, OrderStatus> terminal_statuses;
            std::size_t active_count = 0;
        public:
            void add_order(const Order& order);
            bool cancel_order(int order_id);
            CancelResult cancel_order_result(int order_id);
            bool update_order(int order_id,int remaining_quantity);
            std::optional<int> best_bids() const;
            std::optional<int> best_asks() const;
            std::optional<Order> get_order(int order_id) const;
            std::optional<Order> get_best_opposing_order(Side incoming_side) const;
            std::vector<int> get_order_ids(Side side, int price_ticks) const;
            int level_quantity(Side side, int price_ticks) const;
            OrderBookSnapshot snapshot() const;
            bool has_seen_id(int order_id) const;
            void mark_seen(int order_id);
            void set_terminal_status(int order_id, OrderStatus status);
            OrderStatus status_of(int order_id) const;
            bool has_crossing_owner(Side incoming_side, OrderType type,
                                    int price_ticks, int owner_id) const;
            bool check_invariants() const;
    };
}
