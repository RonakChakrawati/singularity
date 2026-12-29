#include "exchange/protocol.hpp"

#include <cassert>
#include <iostream>
#include <string>

namespace {

const std::string& output_for(const exchange::ResponseBatch& batch, int id) {
    auto it = batch.find(id);
    assert(it != batch.end());
    return it->second;
}

void test_client_ids_and_broadcasts() {
    exchange::ProtocolHandler handler;
    for (int id = 1; id <= 4; ++id) handler.add_connection(id);

    const auto first = handler.handle_line(
        R"({"type":"connect","client_id":"alice"})", 1);
    assert(output_for(first, 1).find("\"type\":\"ack\"") != std::string::npos);

    const auto duplicate = handler.handle_line(
        R"({"type":"connect","client_id":"alice"})", 2);
    assert(output_for(duplicate, 2).find("DUPLICATE_CLIENT_ID") != std::string::npos);

    const auto ask = handler.handle_line(
        R"({"type":"new_order","client_id":"alice","order_id":10,"side":"SELL","price_ticks":100,"quantity":5})",
        1);
    assert(output_for(ask, 1).find("\"status\":\"ACCEPTED\"") != std::string::npos);
    for (int id = 1; id <= 4; ++id) {
        assert(output_for(ask, id).find("book_update") != std::string::npos);
    }

    const auto buy = handler.handle_line(
        R"({"type":"new_order","client_id":"bob","order_id":20,"side":"BUY","price_ticks":101,"quantity":3})",
        2);
    assert(output_for(buy, 2).find("\"type\":\"fill\"") != std::string::npos);
    assert(output_for(buy, 1).find("\"type\":\"fill\"") != std::string::npos);
    assert(output_for(buy, 3).find("book_update") != std::string::npos);
}

void test_validation_sequence_and_reset() {
    exchange::ProtocolHandler handler;
    handler.add_connection(1);
    handler.add_connection(2);

    const auto malformed = handler.handle_line("not json", 1);
    assert(output_for(malformed, 1).find("\"sequence\":1") != std::string::npos);
    const auto off_tick = handler.handle_line(
        R"({"type":"new_order","order_id":1,"side":"BUY","price_ticks":101,"quantity":1,"tick_size":5})",
        1);
    assert(output_for(off_tick, 1).find("OFF_TICK_PRICE") != std::string::npos);
    assert(output_for(off_tick, 1).find("\"sequence\":2") != std::string::npos);

    const auto reset = handler.handle_line(R"({"type":"reset"})", 1);
    assert(output_for(reset, 1).find("\"sequence\":0") != std::string::npos);
    assert(output_for(reset, 2).find("\"sequence\":0") != std::string::npos);
    assert(output_for(reset, 1).find("\"best_bid\":null") != std::string::npos);
    assert(output_for(reset, 1).find("\"last_trade_price\":null") != std::string::npos);
}

}  // namespace

int main() {
    test_client_ids_and_broadcasts();
    test_validation_sequence_and_reset();
    std::cout << "Protocol tests passed!\n";
    return 0;
}
