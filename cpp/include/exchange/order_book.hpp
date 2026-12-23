#pragma once

#include "exchange/types.hpp"
#include <vector>
#include <map>
#include <deque>
#include <optional>
#include <functional>

namespace exchange{
    class OrderBook{
        private:
            std::map<int,std::deque<Order>> asks;
            std::map<int,std::deque<Order>,std::greater<int>> bids;
        public:
            void add_order(const Order& order);
            bool cancel_order(int order_id);
            bool update_order(int order_id,int remaining_quantity);
            std::optional<int> best_bids() const;
            std::optional<int> best_asks() const;
            std::optional<Order> get_order(int order_id) const;
            std::optional<Order> get_best_opposing_order(Side incoming_side) const;
            std::vector<int> get_order_ids(Side side, int price_ticks) const;
    };
}