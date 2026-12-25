#include "exchange/order_book.hpp"

#include <cassert>
#include <iostream>
#include <vector>


int main(){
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


    // Test 4: Cancel an existing BUY order
    assert(book.cancel_order(102) == true);


    // Best bid should still be 15000
    assert(book.best_bids().value() == 15000);


    // Test 5: Cancel an existing SELL order
    assert(book.cancel_order(103) == true);
    assert(book.best_asks().value() == 15200);


    // Test 6: Cancel a nonexistent order
    assert(book.cancel_order(999) == false);


    // Test 7: Cancel the remaining BUY order
    assert(book.cancel_order(101) == true);
    assert(!book.best_bids().has_value());


    // Test 8: Cancel the remaining SELL order
    assert(book.cancel_order(104) == true);
    assert(!book.best_asks().has_value());


    // Test 9: FIFO order at the same BUY price
    exchange::Order buy3{
        105, exchange::Side::BUY, 15000,
        10, 10, 5, exchange::OrderStatus::NEW
    };
    exchange::Order buy4{
        106, exchange::Side::BUY, 15000,
        10, 10, 6, exchange::OrderStatus::NEW
    };
    exchange::Order buy5{
        107, exchange::Side::BUY, 15000,
        10, 10, 7, exchange::OrderStatus::NEW
    };
    book.add_order(buy3);
    book.add_order(buy4);
    book.add_order(buy5);
    std::vector<int> expected_ids = {105, 106, 107};
    assert(book.get_order_ids(exchange::Side::BUY, 15000) == expected_ids);
 
    // Test 10: FIFO order remains correct after cancellation
    assert(book.cancel_order(106) == true);
    std::vector<int> expected_after_cancel = {105, 107};
    assert(book.get_order_ids(exchange::Side::BUY, 15000) == expected_after_cancel);


    // Test 11: FIFO order at the same SELL price
    exchange::Order sell3{
        201, exchange::Side::SELL, 15500,
        10, 10, 8, exchange::OrderStatus::NEW
    };
    exchange::Order sell4{
        202, exchange::Side::SELL, 15500,
        10, 10, 9, exchange::OrderStatus::NEW
    };
    exchange::Order sell5{
        203, exchange::Side::SELL, 15500,
        10, 10, 10, exchange::OrderStatus::NEW
    };
    book.add_order(sell3);
    book.add_order(sell4);
    book.add_order(sell5);
    std::vector<int> expected_sell_ids = {201, 202, 203};
    assert(book.get_order_ids(exchange::Side::SELL, 15500) == expected_sell_ids);


    // Test 12: FIFO preservation after middle SELL-order cancellation
    assert(book.cancel_order(202) == true);
    std::vector<int> expected_sell_after_cancel = {201, 203};
    assert(
        book.get_order_ids(exchange::Side::SELL, 15500)
        == expected_sell_after_cancel
    );


    // Test 13: Cancellation isolation across price levels
    exchange::Order sell6{
        204, exchange::Side::SELL, 15600,
        10, 10, 11, exchange::OrderStatus::NEW
    };
    exchange::Order sell7{
        205, exchange::Side::SELL, 15700,
        10, 10, 12, exchange::OrderStatus::NEW
    };
    book.add_order(sell6);
    book.add_order(sell7);
    assert(book.cancel_order(204) == true);
    std::vector<int> expected_15700 = {205};
    assert(book.get_order_ids(exchange::Side::SELL, 15700)== expected_15700);
    assert(book.best_asks().value() == 15500);


    // Test 14: Repeated cancellation returns false
    assert(book.cancel_order(205) == true);
    assert(book.cancel_order(205) == false);
    assert(!book.get_order_ids(exchange::Side::SELL, 15700).size());

    exchange::OrderBook opposing_book;

    // Test 15: BUY incoming -> lowest ASK returned
    exchange::Order sell8{
        301, exchange::Side::SELL, 16000,
        10, 10, 13, exchange::OrderStatus::NEW
    };
    exchange::Order sell9{
        302, exchange::Side::SELL, 15800,
        10, 10, 14, exchange::OrderStatus::NEW
    };

    opposing_book.add_order(sell8);
    opposing_book.add_order(sell9);

    auto best_ask_order = opposing_book.get_best_opposing_order(exchange::Side::BUY);

    assert(best_ask_order.has_value());
    assert(best_ask_order->order_id == 302);
    assert(best_ask_order->price_ticks == 15800);


    // Test 16: SELL incoming -> highest BID returned
    exchange::Order buy6{
        401, exchange::Side::BUY, 14500,
        10, 10, 15, exchange::OrderStatus::NEW
    };
    exchange::Order buy7{
        402, exchange::Side::BUY, 14900,
        10, 10, 16, exchange::OrderStatus::NEW
    };

    opposing_book.add_order(buy6);
    opposing_book.add_order(buy7);

    auto best_bid_order = opposing_book.get_best_opposing_order(exchange::Side::SELL);

    assert(best_bid_order.has_value());
    assert(best_bid_order->order_id == 402);
    assert(best_bid_order->price_ticks == 14900);


    // Test 17: FIFO selection at the best opposing price
    exchange::Order sell10{
        303, exchange::Side::SELL, 15800,
        5, 5, 17, exchange::OrderStatus::NEW
    };

    opposing_book.add_order(sell10);

    auto fifo_order = opposing_book.get_best_opposing_order(exchange::Side::BUY);

    assert(fifo_order.has_value());
    assert(fifo_order->order_id == 302);


    // Test 18: Empty opposing book
    exchange::OrderBook empty_book;

    auto no_opposing_order =
        empty_book.get_best_opposing_order(exchange::Side::BUY);

    assert(!no_opposing_order.has_value());


    // Test 19: Partial update of an existing BUY order
    exchange::Order buy8{
        501, exchange::Side::BUY, 15100,
        10, 10, 18, exchange::OrderStatus::NEW
    };

    book.add_order(buy8);

    assert(book.update_order(501, 6) == true);

    auto updated_buy = book.get_order(501);
    assert(updated_buy.has_value());
    assert(updated_buy->remaining_quantity == 6);
    assert(updated_buy->status == exchange::OrderStatus::PARTIALLY_FILLED);


    // Test 20: Partial update of an existing SELL order
    exchange::Order sell11{
        502, exchange::Side::SELL, 16100,
        10, 10, 19, exchange::OrderStatus::NEW
    };

    book.add_order(sell11);

    assert(book.update_order(502, 4) == true);

    auto updated_sell = book.get_order(502);
    assert(updated_sell.has_value());
    assert(updated_sell->remaining_quantity == 4);
    assert(updated_sell->status == exchange::OrderStatus::PARTIALLY_FILLED);


    // Test 21: Unchanged quantity is invalid
    assert(book.update_order(501, 6) == false);

    // Test 22: Increasing remaining quantity is invalid
    assert(book.update_order(501, 8) == false);

        // Test 23: Negative remaining quantity is invalid
    assert(book.update_order(501, -1) == false);

        // Test 24: Updating nonexistent order
    assert(book.update_order(9999, 5) == false);

        // Test 25: Fully filled BUY order is removed
    assert(book.update_order(501, 0) == true);

    assert(!book.get_order(501).has_value());
    assert(book.get_order_ids(exchange::Side::BUY, 15100).empty());

        // Test 26: Fully filled SELL order is removed
    assert(book.update_order(502, 0) == true);

    assert(!book.get_order(502).has_value());
    assert(book.get_order_ids(exchange::Side::SELL, 16100).empty());

        // Test 27: Partial update must preserve FIFO position
    exchange::Order buy9{
        503, exchange::Side::BUY, 15200,
        10, 10, 20, exchange::OrderStatus::NEW
    };

    exchange::Order buy10{
        504, exchange::Side::BUY, 15200,
        10, 10, 21, exchange::OrderStatus::NEW
    };

    exchange::Order buy11{
        505, exchange::Side::BUY, 15200,
        10, 10, 22, exchange::OrderStatus::NEW
    };

    book.add_order(buy9);
    book.add_order(buy10);
    book.add_order(buy11);

    assert(book.update_order(504, 5) == true);

    std::vector<int> expected_after_update = {503, 504, 505};

    assert(
        book.get_order_ids(exchange::Side::BUY, 15200)
        == expected_after_update
    );

        // Test 28: Removing one order must not erase the entire price level
    assert(book.update_order(504, 0) == true);

    std::vector<int> expected_after_removal = {503, 505};

    assert(
        book.get_order_ids(exchange::Side::BUY, 15200)
        == expected_after_removal
    );

        // Test 29: Removing last order at a price level
    assert(book.update_order(503, 0) == true);
    assert(book.update_order(505, 0) == true);

    assert(book.get_order_ids(exchange::Side::BUY, 15200).empty());


    std::cout << "All Day 5, Day 6, Day 7 and Day 8 OrderBook tests passed!" << std::endl;
    return 0;
}