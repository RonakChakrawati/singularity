#pragma once       // pre processor - file will compile only one time not multiple duplicate files

#include "exchange/types.hpp"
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
            std::optional<int> best_bids() const;
            std::optional<int> best_asks() const;
    };
}