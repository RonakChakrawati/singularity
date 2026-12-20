#include "exchange/order_book.hpp"
#include <optional>

namespace exchange{
    void OrderBook::add_order(const Order& order){
        if(order.side == Side::BUY){
            bids[order.price_ticks].push_back(order);
        }
        else{
            asks[order.price_ticks].push_back(order);
        }
    }
    std::optional<int>OrderBook::best_bids() const{
        if(bids.empty()){
            return std::nullopt;
        }
        return bids.begin()->first;
    }
    std::optional<int>OrderBook::best_asks() const{
        if(asks.empty()){
            return std::nullopt;
        }
        return asks.begin()->first;
    }
}
