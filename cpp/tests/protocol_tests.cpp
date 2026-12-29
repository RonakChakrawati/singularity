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

bool contains(const std::string& text, const std::string& needle) {
    return text.find(needle) != std::string::npos;
}

// Contract 2 v1 happy path: resting ask, crossing buy from another client,
// ack/fill schemas, seq progression, book_update broadcast to all.
void test_trades_and_broadcast() {
    exchange::ProtocolHandler handler;
    for (int id = 1; id <= 4; ++id) handler.add_connection(id);

    const auto ask = handler.handle_line(
        R"({"type":"new_order","client_id":"alice-1","side":"sell","price":100,"qty":5})", 1);
    assert(contains(output_for(ask, 1),
                    R"({"type":"ack","for":"new_order","client_id":"alice-1","order_id":1,"status":"accepted"})"));
    assert(contains(output_for(ask, 1), R"("seq":1)"));
    assert(contains(output_for(ask, 1), R"("asks":[[100,5]])"));
    assert(contains(output_for(ask, 1), R"("last_trade":null)"));
    for (int id = 1; id <= 4; ++id) {
        assert(contains(output_for(ask, id), "\"book_update\""));
    }

    const auto buy = handler.handle_line(
        R"({"type":"new_order","client_id":"bob-1","side":"buy","price":101,"qty":3})", 2);
    const std::string& bob = output_for(buy, 2);
    const std::string& alice = output_for(buy, 1);
    // Sender: ack, own fill (incoming first), book_update.
    assert(contains(bob, R"("type":"ack","for":"new_order","client_id":"bob-1","order_id":2,"status":"accepted")"));
    assert(contains(bob, R"("type":"fill","order_id":2,"trade_id":1,"side":"buy","price":100,"qty":3,"remaining":0)"));
    assert(contains(bob, R"("seq":2)"));
    assert(contains(bob, R"("last_trade":100)"));
    // Resting party gets its fill with the same trade_id, then book_update.
    assert(contains(alice, R"("type":"fill","order_id":1,"trade_id":1,"side":"sell","price":100,"qty":3,"remaining":2)"));
    assert(contains(alice, R"("seq":2)"));
    // Bystanders get only the book_update.
    assert(!contains(output_for(buy, 3), "\"fill\""));
    assert(contains(output_for(buy, 3), "\"book_update\""));
}

// Reject precedence + malformed handling + seq on every book_update.
void test_rejections_and_malformed() {
    exchange::ProtocolHandler handler;
    handler.add_connection(1);
    handler.add_connection(2);

    const auto bad_side = handler.handle_line(
        R"({"type":"new_order","client_id":"c1","side":"hold","qty":1,"price":100})", 1);
    assert(contains(output_for(bad_side, 1), R"("status":"rejected","reason":"bad_side")"));
    assert(contains(output_for(bad_side, 1), R"("seq":1)"));
    assert(contains(output_for(bad_side, 2), "\"book_update\""));

    // client_id c1 was consumed by the rejected attempt above.
    const auto duplicate = handler.handle_line(
        R"({"type":"new_order","client_id":"c1","side":"buy","qty":1,"price":100})", 1);
    assert(contains(output_for(duplicate, 1), R"("reason":"duplicate_client_id")"));

    const auto bad_qty = handler.handle_line(
        R"({"type":"new_order","client_id":"c2","side":"buy","qty":0,"price":100})", 1);
    assert(contains(output_for(bad_qty, 1), R"("reason":"bad_qty")"));

    const auto bad_price = handler.handle_line(
        R"({"type":"new_order","client_id":"c3","side":"buy","qty":1})", 1);
    assert(contains(output_for(bad_price, 1), R"("reason":"bad_price")"));

    const auto malformed = handler.handle_line("not json", 1);
    assert(contains(output_for(malformed, 1), R"({"type":"error","reason":"malformed"})"));
    assert(contains(output_for(malformed, 1), R"("seq":5)"));
    assert(contains(output_for(malformed, 2), "\"book_update\""));

    // Off-tick after reset with tick=5 (price 101).
    const auto reset = handler.handle_line(R"({"type":"reset","tick":5})", 1);
    assert(contains(output_for(reset, 1), R"("seq":0)"));
    assert(contains(output_for(reset, 2), R"("seq":0)"));
    assert(contains(output_for(reset, 1), R"("last_trade":null)"));

    const auto off_tick = handler.handle_line(
        R"({"type":"new_order","client_id":"t1","side":"buy","qty":1,"price":101})", 1);
    assert(contains(output_for(off_tick, 1), R"("reason":"off_tick")"));
    assert(contains(output_for(off_tick, 1), R"("seq":1)"));

    // Bad tick value on reset is malformed and still emits a book_update.
    const auto bad_reset = handler.handle_line(R"({"type":"reset","tick":3})", 1);
    assert(contains(output_for(bad_reset, 1), R"({"type":"error","reason":"malformed"})"));
    assert(contains(output_for(bad_reset, 1), R"("seq":2)"));
}

// Cancel reasons + market remainder cancelled + self-trade allowed.
void test_cancel_reasons_and_self_trade() {
    exchange::ProtocolHandler handler;
    handler.add_connection(1);
    handler.add_connection(2);

    const auto ask = handler.handle_line(
        R"({"type":"new_order","client_id":"a1","side":"sell","price":100,"qty":5})", 1);
    assert(contains(output_for(ask, 1), R"("order_id":1)"));

    const auto unknown = handler.handle_line(R"({"type":"cancel","order_id":999})", 1);
    assert(contains(output_for(unknown, 1), R"("reason":"unknown_order")"));

    const auto not_owner = handler.handle_line(R"({"type":"cancel","order_id":1})", 2);
    assert(contains(output_for(not_owner, 2), R"("reason":"not_owner")"));

    // Self-trade: same connection buys against its own ask (v1 permits it).
    const auto self_buy = handler.handle_line(
        R"({"type":"new_order","client_id":"a2","side":"buy","price":100,"qty":2})", 1);
    assert(contains(output_for(self_buy, 1), R"("status":"accepted")"));
    assert(contains(output_for(self_buy, 1), R"("side":"buy")"));
    assert(contains(output_for(self_buy, 1), R"("side":"sell")"));

    // Fully fill order 1 with another client, then cancel => already_filled.
    const auto fill_buy = handler.handle_line(
        R"({"type":"new_order","client_id":"b1","side":"buy","price":100,"qty":3})", 2);
    assert(contains(output_for(fill_buy, 2), R"("status":"accepted")"));
    const auto already_filled = handler.handle_line(R"({"type":"cancel","order_id":1})", 1);
    assert(contains(output_for(already_filled, 1), R"("reason":"already_filled")"));

    // Market remainder => cancelled{market_unfilled} after ack+fills.
    const auto market = handler.handle_line(
        R"({"type":"new_order","client_id":"b2","side":"buy","qty":4,"order_type":"market"})", 2);
    assert(contains(output_for(market, 2), R"("status":"accepted")"));
    assert(contains(output_for(market, 2), R"("type":"cancelled")"));
    assert(contains(output_for(market, 2), R"("reason":"market_unfilled")"));
}

}  // namespace

int main() {
    test_trades_and_broadcast();
    test_rejections_and_malformed();
    test_cancel_reasons_and_self_trade();
    std::cout << "Protocol tests passed!\n";
    return 0;
}
