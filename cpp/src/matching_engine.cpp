#include "exchange/matching_engine.hpp"
#include <algorithm>
#include <vector>

namespace exchange {
    std::vector<Trade> MatchingEngine::match_order(Order incoming,OrderBook& book){
        auto resting = book.get_best_opposing_order(incoming.side);
    }

}