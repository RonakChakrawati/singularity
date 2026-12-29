#include "exchange/protocol.hpp"

#include <algorithm>
#include <optional>
#include <sstream>

namespace exchange {

namespace {

using simple_json::Object;
using simple_json::Type;
using simple_json::Value;

const Value* field(const Object& object, const std::string& name) {
    auto it = object.find(name);
    return it == object.end() ? nullptr : &it->second;
}

std::optional<long long> integer_field(const Object& object, const std::string& name) {
    const Value* value = field(object, name);
    if (value == nullptr || !value->is_integer()) return std::nullopt;
    return value->integer;
}

std::optional<std::string> string_field(const Object& object, const std::string& name) {
    const Value* value = field(object, name);
    if (value == nullptr || !value->is_string()) return std::nullopt;
    return value->string;
}

std::string fill_line(const Fill& fill, int order_id, const char* side, int remaining) {
    std::ostringstream out;
    out << "{\"type\":\"fill\",\"order_id\":" << order_id
        << ",\"trade_id\":" << fill.trade_id
        << ",\"side\":\"" << side << "\""
        << ",\"price\":" << fill.price_ticks
        << ",\"qty\":" << fill.quantity
        << ",\"remaining\":" << remaining << "}\n";
    return out.str();
}

}  // namespace

void ProtocolHandler::add_connection(int connection_id) {
    connections_.try_emplace(connection_id);
}

void ProtocolHandler::remove_connection(int connection_id) {
    connections_.erase(connection_id);
}

std::string ProtocolHandler::book_update_line() const {
    const OrderBookSnapshot snapshot = engine_.snapshot();
    std::ostringstream out;
    out << "{\"type\":\"book_update\",\"seq\":" << seq_ << ",\"bids\":[";
    const std::size_t bid_count = std::min<std::size_t>(snapshot.bids.size(), 5);
    for (std::size_t i = 0; i < bid_count; ++i) {
        if (i != 0) out << ',';
        out << '[' << snapshot.bids[i].price_ticks << ','
            << engine_.level_quantity(Side::BUY, snapshot.bids[i].price_ticks) << ']';
    }
    out << "],\"asks\":[";
    const std::size_t ask_count = std::min<std::size_t>(snapshot.asks.size(), 5);
    for (std::size_t i = 0; i < ask_count; ++i) {
        if (i != 0) out << ',';
        out << '[' << snapshot.asks[i].price_ticks << ','
            << engine_.level_quantity(Side::SELL, snapshot.asks[i].price_ticks) << ']';
    }
    out << "],\"last_trade\":";
    if (has_last_trade_) out << last_trade_price_;
    else out << "null";
    out << "}\n";
    return out.str();
}

void ProtocolHandler::append_book_update(ResponseBatch& batch) const {
    const std::string update = book_update_line();
    for (const auto& entry : connections_) {
        batch[entry.first] += update;
    }
}

ResponseBatch ProtocolHandler::malformed(int connection_id) {
    ResponseBatch batch;
    batch[connection_id] += "{\"type\":\"error\",\"reason\":\"malformed\"}\n";
    ++seq_;
    append_book_update(batch);
    return batch;
}

ResponseBatch ProtocolHandler::reject_new_order(int connection_id,
                                                const std::string& client_id,
                                                const char* reason) {
    ResponseBatch batch;
    std::ostringstream out;
    out << "{\"type\":\"ack\",\"for\":\"new_order\",\"client_id\":"
        << simple_json::quote(client_id)
        << ",\"status\":\"rejected\",\"reason\":\"" << reason << "\"}\n";
    batch[connection_id] += out.str();
    ++seq_;
    append_book_update(batch);
    return batch;
}

ResponseBatch ProtocolHandler::reject_cancel(int connection_id, int order_id,
                                             const char* reason) {
    ResponseBatch batch;
    std::ostringstream out;
    out << "{\"type\":\"ack\",\"for\":\"cancel\",\"order_id\":" << order_id
        << ",\"status\":\"rejected\",\"reason\":\"" << reason << "\"}\n";
    batch[connection_id] += out.str();
    ++seq_;
    append_book_update(batch);
    return batch;
}

ResponseBatch ProtocolHandler::handle_line(const std::string& line_text,
                                           int connection_id) {
    if (connections_.find(connection_id) == connections_.end()) {
        add_connection(connection_id);
    }
    ConnectionState& state = connections_[connection_id];

    // Transport rule (spec + starter engines): a line is at most 4096 bytes
    // newline included, i.e. content must be < 4096 bytes. The TCP layer has
    // stripped the newline (and any trailing '\r'), so judge content here:
    // 4095 content bytes is the largest valid line (ME-28 boundary).
    {
        std::size_t judged = line_text.size();
        if (judged > 0 && line_text.back() == '\r') --judged;
        if (judged >= 4096) {
            return malformed(connection_id);
        }
    }

    Object request;
    std::string parse_error;
    if (!simple_json::parse_object(line_text, request, parse_error)) {
        return malformed(connection_id);
    }

    const auto type = string_field(request, "type");
    if (!type.has_value()) {
        return malformed(connection_id);
    }

    if (*type == "reset") {
        int new_tick = tick_size_;
        if (const Value* value = field(request, "tick"); value != nullptr) {
            if (!value->is_integer() ||
                (value->integer != 1 && value->integer != 5 && value->integer != 10)) {
                return malformed(connection_id);
            }
            new_tick = static_cast<int>(value->integer);
        }
        engine_.reset();
        tick_size_ = new_tick;
        has_last_trade_ = false;
        last_trade_price_ = 0;
        seq_ = 0;
        next_order_id_ = 1;
        issued_order_ids_.clear();
        for (auto& entry : connections_) {
            entry.second.client_ids.clear();
        }
        // Owner ids restart too: client_ids were cleared, and order_ids may
        // be reused after reset per the clarified rule.
        next_owner_id_ = 1;
        for (auto& entry : connections_) {
            entry.second.owner_id = 0;
        }
        ResponseBatch batch;
        append_book_update(batch);
        return batch;
    }

    if (*type == "new_order") {
        // client_id: missing/not a string of 1..32 CHARACTERS => malformed.
        // Length counts Unicode characters, not bytes (starter rule; ME-28).
        const auto client_id = string_field(request, "client_id");
        if (!client_id.has_value() || client_id->empty() ||
            simple_json::character_count(*client_id) > 32) {
            return malformed(connection_id);
        }
        // order_type (if present) must be the STRING limit|market, else
        // malformed — a non-string order_type is not silently a limit.
        const Value* raw_order_type = field(request, "order_type");
        const auto order_type = string_field(request, "order_type");
        if (raw_order_type != nullptr && !order_type.has_value()) {
            return malformed(connection_id);
        }
        const bool is_market =
            order_type.has_value() && *order_type == "market";
        if (order_type.has_value() && *order_type != "limit" && *order_type != "market") {
            return malformed(connection_id);
        }

        // Reject precedence (v1): bad_side, bad_qty, bad_price, off_tick,
        // duplicate_client_id. The client_id is consumed by every new_order
        // attempt (accepted or rejected for any reason after this point).
        const bool duplicate = state.client_ids.count(*client_id) > 0;
        state.client_ids.insert(*client_id);

        const auto side = string_field(request, "side");
        if (!side.has_value() || (*side != "buy" && *side != "sell")) {
            return reject_new_order(connection_id, *client_id, "bad_side");
        }
        const auto qty = integer_field(request, "qty");
        if (!qty.has_value() || *qty < 1 || *qty > 2147483647LL) {
            return reject_new_order(connection_id, *client_id, "bad_qty");
        }
        std::optional<long long> price;
        if (!is_market) {
            price = integer_field(request, "price");
            if (!price.has_value() || *price < 1 || *price > 2147483647LL) {
                return reject_new_order(connection_id, *client_id, "bad_price");
            }
            if (*price % tick_size_ != 0) {
                return reject_new_order(connection_id, *client_id, "off_tick");
            }
        }
        if (duplicate) {
            return reject_new_order(connection_id, *client_id, "duplicate_client_id");
        }

        if (state.owner_id == 0) {
            state.owner_id = next_owner_id_++;
        }

        Order order;
        order.order_id = next_order_id_++;
        order.side = (*side == "buy") ? Side::BUY : Side::SELL;
        order.type = is_market ? OrderType::MARKET : OrderType::LIMIT;
        order.price_ticks = is_market ? 0 : static_cast<int>(*price);
        order.original_quantity = static_cast<int>(*qty);
        order.remaining_quantity = static_cast<int>(*qty);
        order.owner_id = state.owner_id;

        const OrderResult result = engine_.submit(order);
        // submit() can only reject here on duplicate/validation races that the
        // protocol layer already screened; map defensively to a v1 rejection.
        if (result.status == OrderStatus::REJECTED) {
            return reject_new_order(connection_id, *client_id, "bad_qty");
        }
        issued_order_ids_.insert(result.order_id);

        ResponseBatch batch;
        {
            std::ostringstream ack;
            ack << "{\"type\":\"ack\",\"for\":\"new_order\",\"client_id\":"
                << simple_json::quote(*client_id)
                << ",\"order_id\":" << result.order_id
                << ",\"status\":\"accepted\"}\n";
            batch[connection_id] += ack.str();
        }

        // Fills in trade order: incoming order's fill first, then resting's.
        // Both parties get a fill with the same trade_id; remaining is what
        // that order has left after this trade.
        for (const Fill& fill : result.fills) {
            last_trade_price_ = fill.price_ticks;
            has_last_trade_ = true;
            const bool incoming_is_buy = fill.incoming_order_id == fill.buy_order_id;
            const char* incoming_side = incoming_is_buy ? "buy" : "sell";

            // Incoming remainder: fills are sequential, so use cumulative qty.
            int incoming_filled = 0;
            for (const Fill& prior : result.fills) {
                if (&prior == &fill) break;
                incoming_filled += prior.quantity;
            }
            const int incoming_remaining =
                order.original_quantity - incoming_filled - fill.quantity;
            batch[connection_id] +=
                fill_line(fill, fill.incoming_order_id, incoming_side, incoming_remaining);

            // Resting party: deliver to every connection owning that order
            // (normally exactly one; self-trades deliver to the same one).
            const int resting_id = fill.counterparty_order_id;
            const char* resting_side = incoming_is_buy ? "sell" : "buy";
            const int resting_remaining = engine_.order_remaining_quantity(resting_id);
            for (const auto& entry : connections_) {
                if (entry.second.owner_id != 0 &&
                    entry.second.owner_id == fill.counterparty_owner_id) {
                    batch[entry.first] +=
                        fill_line(fill, resting_id, resting_side, resting_remaining);
                }
            }
        }

        if (is_market && result.remaining_quantity > 0) {
            std::ostringstream cancelled;
            cancelled << "{\"type\":\"cancelled\",\"order_id\":" << result.order_id
                      << ",\"remaining\":" << result.remaining_quantity
                      << ",\"reason\":\"market_unfilled\"}\n";
            batch[connection_id] += cancelled.str();
        }

        ++seq_;
        append_book_update(batch);
        return batch;
    }

    if (*type == "cancel") {
        // Spec: malformed only when order_id is missing or not an integer.
        // Any integer (0, negative, huge) is a well-formed cancel that the
        // engine has never issued => rejected/unknown_order (ME-08).
        const Value* raw_order_id = field(request, "order_id");
        if (raw_order_id == nullptr || !raw_order_id->is_integer()) {
            return malformed(connection_id);
        }
        const long long raw_id = raw_order_id->integer;
        if (raw_id < -2147483648LL || raw_id > 2147483647LL ||
            issued_order_ids_.count(static_cast<int>(raw_id)) == 0) {
            // Echo the exact integer the sender supplied.
            ResponseBatch batch;
            std::ostringstream out;
            out << "{\"type\":\"ack\",\"for\":\"cancel\",\"order_id\":" << raw_id
                << ",\"status\":\"rejected\",\"reason\":\"unknown_order\"}\n";
            batch[connection_id] += out.str();
            ++seq_;
            append_book_update(batch);
            return batch;
        }
        const int oid = static_cast<int>(raw_id);

        // Reason precedence: unknown_order, already_filled, already_cancelled,
        // not_owner. "Known" means this engine issued the id since reset
        // (ME-08) — never infer it from current book status.
        const OrderStatus status = engine_.status_of(oid);
        const bool known = issued_order_ids_.count(oid) > 0;
        if (!known) {
            return reject_cancel(connection_id, oid, "unknown_order");
        }
        if (status == OrderStatus::FILLED) {
            return reject_cancel(connection_id, oid, "already_filled");
        }
        if (status == OrderStatus::CANCELLED || status == OrderStatus::REJECTED) {
            return reject_cancel(connection_id, oid, "already_cancelled");
        }
        if (state.owner_id == 0 || engine_.order_owner(oid) != state.owner_id) {
            return reject_cancel(connection_id, oid, "not_owner");
        }

        const CancelResult result = engine_.cancel(oid);
        if (!result.cancelled) {
            return reject_cancel(connection_id, oid, "already_cancelled");
        }

        ResponseBatch batch;
        std::ostringstream ack;
        ack << "{\"type\":\"ack\",\"for\":\"cancel\",\"order_id\":" << result.order_id
            << ",\"status\":\"cancelled\",\"remaining\":" << result.cancelled_quantity
            << "}\n";
        batch[connection_id] += ack.str();
        ++seq_;
        append_book_update(batch);
        return batch;
    }

    // Missing/unknown type, or a type participants do not send to the engine.
    return malformed(connection_id);
}

}  // namespace exchange
