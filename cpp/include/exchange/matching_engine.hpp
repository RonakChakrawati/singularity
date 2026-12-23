#pragma once

#include "exchange/types.hpp"
#include "exchange/order_book.hpp"

namespace exchange {
    class MatchingEngine {
        public:
        std::vector<Trade> match_order(Order incoming,OrderBook& book);
    };
}