#include "exchange/order_book.hpp"

#include <cassert>
#include <iostream>

int main() {

    exchange::OrderBook book;

    // Test 1: Empty order book
    assert(!book.best_bids().has_value());
    assert(!book.best_asks().has_value());

    // Test 2: Insert buy orders
    exchange::Order buy1{
        101, exchange::Side::BUY, 15000,
        10, 10, 1, exchange::OrderStatus::NEW
    };

    exchange::Order buy2{
        102, exchange::Side::BUY, 14800,
        20, 20, 2, exchange::OrderStatus::NEW
    };

    book.add_order(buy1);
    book.add_order(buy2);

    assert(book.best_bids().value() == 15000);

    // Test 3: Insert sell orders
    exchange::Order sell1{
        103, exchange::Side::SELL, 15500,
        15, 15, 3, exchange::OrderStatus::NEW
    };

    exchange::Order sell2{
        104, exchange::Side::SELL, 15200,
        10, 10, 4, exchange::OrderStatus::NEW
    };

    book.add_order(sell1);
    book.add_order(sell2);

    assert(book.best_asks().value() == 15200);

    std::cout << "All Day 5 tests passed!" << std::endl;

    return 0;
}