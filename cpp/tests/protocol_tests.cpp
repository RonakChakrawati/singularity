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

// Portal regressions ME-08/27/28: unknown cancel never crashes and stays
// unknown after trades; 4096/4097 boundaries; 32-char client_id boundary.
void test_portal_regressions() {
    exchange::ProtocolHandler handler;
    handler.add_connection(1);

    // ME-08: unknown cancel on a fresh engine, then engine still answers.
    const auto unknown = handler.handle_line(R"({"type":"cancel","order_id":424242})", 1);
    assert(contains(output_for(unknown, 1), R"("reason":"unknown_order")"));
    assert(contains(output_for(unknown, 1), R"("seq":1)"));

    const auto alive = handler.handle_line(
        R"({"type":"new_order","client_id":"alive","side":"buy","price":100,"qty":1})", 1);
    assert(contains(output_for(alive, 1), R"("order_id":1)"));

    // ME-28: line of exactly 4096 bytes incl. newline is within transport
    // limit (4095 content + '\n'); padding field must be ignored.
    std::string padded =
        R"({"type":"new_order","client_id":"pad-4096","side":"buy","price":100,"qty":1,"pad":")";
    padded += std::string(4095 - padded.size() - 2, 'x');  // + closing '"}' = 4095
    padded += "\"}";
    assert(padded.size() == 4095);
    const auto at_limit = handler.handle_line(padded, 1);
    assert(contains(output_for(at_limit, 1), R"("status":"accepted")"));

    // 4096 content bytes (+newline = 4097) => exactly one malformed reply.
    std::string over =
        R"({"type":"new_order","client_id":"pad-4097","side":"buy","price":100,"qty":1,"pad":")";
    over += std::string(4096 - over.size() - 2, 'x');
    over += "\"}";
    assert(over.size() == 4096);
    const auto over_limit = handler.handle_line(over, 1);
    assert(contains(output_for(over_limit, 1), R"({"type":"error","reason":"malformed"})"));

    // ME-28 client_id boundary: 32 accepted, 33 malformed.
    const auto cid32 = handler.handle_line(
        R"({"type":"new_order","client_id":"cccccccccccccccccccccccccccccccc","side":"buy","price":100,"qty":1})", 1);
    assert(contains(output_for(cid32, 1), R"("status":"accepted")"));
    const auto cid33 = handler.handle_line(
        R"({"type":"new_order","client_id":"ddddddddddddddddddddddddddddddddd","side":"buy","price":100,"qty":1})", 1);
    assert(contains(output_for(cid33, 1), R"({"type":"error","reason":"malformed"})"));

    // ME-27: bad line, then a valid order on the SAME connection.
    const auto bad = handler.handle_line("not json at all", 1);
    assert(contains(output_for(bad, 1), R"({"type":"error","reason":"malformed"})"));
    const auto after_bad = handler.handle_line(
        R"({"type":"new_order","client_id":"after-bad","side":"buy","price":100,"qty":1})", 1);
    assert(contains(output_for(after_bad, 1), R"("status":"accepted")"));

    // ME-08 round 2: any integer order_id (negative/zero/huge) on cancel is
    // well-formed and must be rejected unknown_order, never malformed.
    for (const char* line : {
             R"({"type":"cancel","order_id":-5})",
             R"({"type":"cancel","order_id":0})",
             R"({"type":"cancel","order_id":2147483648})",
             R"({"type":"cancel","order_id":9999999999})",
         }) {
        const auto reply = handler.handle_line(line, 1);
        assert(contains(output_for(reply, 1), R"("reason":"unknown_order")"));
    }
    // Non-integer order_id stays malformed.
    const auto float_cancel = handler.handle_line(
        R"({"type":"cancel","order_id":1.0})", 1);
    assert(contains(output_for(float_cancel, 1),
                    R"({"type":"error","reason":"malformed"})"));

    // ME-28 round 3: client_id length counts CHARACTERS, not bytes.
    // 32x U+00E9 (2 bytes each = 64 bytes) must be accepted; 33 rejected.
    std::string cid32_text;
    for (int i = 0; i < 32; ++i) cid32_text += "\xC3\xA9";
    const auto mb32 = handler.handle_line(
        "{\"type\":\"new_order\",\"client_id\":\"" + cid32_text +
            "\",\"side\":\"buy\",\"price\":100,\"qty\":1}",
        1);
    assert(contains(output_for(mb32, 1), R"("status":"accepted")"));
    std::string cid33_text;
    for (int i = 0; i < 33; ++i) cid33_text += "\xC3\xA9";
    const auto mb33 = handler.handle_line(
        "{\"type\":\"new_order\",\"client_id\":\"" + cid33_text +
            "\",\"side\":\"buy\",\"price\":100,\"qty\":1}",
        1);
    assert(contains(output_for(mb33, 1),
                    R"({"type":"error","reason":"malformed"})"));

    // ME-27 round 3: invalid UTF-8 anywhere in the line is malformed and
    // must never be echoed back in an ack (strict harness decoders fail).
    std::string invalid = "{\"type\":\"new_order\",\"client_id\":\"bad";
    invalid.push_back(static_cast<char>(0xFF));
    invalid += "id\",\"side\":\"buy\",\"price\":100,\"qty\":1}";
    const auto bad_utf8 = handler.handle_line(invalid, 1);
    assert(contains(output_for(bad_utf8, 1),
                    R"({"type":"error","reason":"malformed"})"));
    assert(!contains(output_for(bad_utf8, 1), "bad\xFF"));

    // ME-27 round 4: \u escapes decode to real UTF-8 (echo must match the
    // decoded client_id, not '?' placeholders); lone surrogates malformed.
    const auto esc = handler.handle_line(
        R"({"type":"new_order","client_id":"caf\u00e9-1","side":"buy","price":100,"qty":1})", 1);
    assert(contains(output_for(esc, 1), R"("status":"accepted")"));
    assert(contains(output_for(esc, 1), "caf\xC3\xA9-1"));
    const auto pair = handler.handle_line(
        R"({"type":"new_order","client_id":"face-\ud83d\ude00","side":"buy","price":100,"qty":1})", 1);
    assert(contains(output_for(pair, 1), R"("status":"accepted")"));
    assert(contains(output_for(pair, 1), "\xF0\x9F\x98\x80"));
    const auto lone = handler.handle_line(
        R"({"type":"new_order","client_id":"lone-\ud83d","side":"buy","price":100,"qty":1})", 1);
    assert(contains(output_for(lone, 1), R"({"type":"error","reason":"malformed"})"));

    // Duplicate keys: standard parsers keep the LAST value (starters too).
    const auto dup = handler.handle_line(
        R"({"type":"cancel","type":"new_order","client_id":"dupk","side":"buy","price":100,"qty":1})", 1);
    assert(contains(output_for(dup, 1), R"("for":"new_order")"));

    // Strict number grammar: leading zeros / dangling dot are malformed.
    for (const char* line : {
             R"({"type":"new_order","client_id":"n1","side":"buy","qty":01,"price":100})",
             R"({"type":"cancel","order_id":01})",
             R"({"type":"new_order","client_id":"n2","side":"buy","qty":1,"price":100.})",
         }) {
        const auto reply = handler.handle_line(line, 1);
        assert(contains(output_for(reply, 1),
                        R"({"type":"error","reason":"malformed"})"));
    }

    // Non-string order_type is malformed, never silently a limit.
    const auto bad_ot = handler.handle_line(
        R"({"type":"new_order","client_id":"ot1","side":"buy","qty":1,"price":100,"order_type":5})", 1);
    assert(contains(output_for(bad_ot, 1),
                    R"({"type":"error","reason":"malformed"})"));

    // VT (0x0B) is not JSON whitespace: line is malformed, engine stays up.
    const auto vt = handler.handle_line(
        std::string("{\"type\":\"reset\"") + '\x0b' + "}", 1);
    assert(contains(output_for(vt, 1),
                    R"({"type":"error","reason":"malformed"})"));
}

}  // namespace

int main() {
    test_trades_and_broadcast();
    test_rejections_and_malformed();
    test_cancel_reasons_and_self_trade();
    test_portal_regressions();
    std::cout << "Protocol tests passed!\n";
    return 0;
}
