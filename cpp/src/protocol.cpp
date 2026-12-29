#include "exchange/protocol.hpp"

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

std::optional<int> integer_field(const Object& object, const std::string& name) {
    const Value* value = field(object, name);
    if (value == nullptr || !value->is_integer()) return std::nullopt;
    if (value->integer < -2147483648LL || value->integer > 2147483647LL) {
        return std::nullopt;
    }
    return static_cast<int>(value->integer);
}

std::optional<std::string> string_field(const Object& object,
                                        const std::string& name) {
    const Value* value = field(object, name);
    if (value == nullptr || !value->is_string()) return std::nullopt;
    return value->string;
}

std::string line(std::ostringstream& output) {
    output << '\n';
    return output.str();
}

std::string client_json(const std::string& key) {
    bool numeric = !key.empty();
    for (char value : key) {
        if (value < '0' || value > '9') numeric = false;
    }
    return numeric ? key : simple_json::quote(key);
}

}  // namespace

void ProtocolHandler::add_connection(int connection_id) {
    connections_.try_emplace(connection_id);
}

void ProtocolHandler::remove_connection(int connection_id) {
    auto it = connections_.find(connection_id);
    if (it == connections_.end()) return;
    if (it->second.registered) client_connections_.erase(it->second.client_key);
    connections_.erase(it);
}

ResponseBatch ProtocolHandler::reject(int connection_id, std::uint64_t sequence,
                                      RejectReason reason, int order_id,
                                      const std::string& message) const {
    std::ostringstream output;
    output << "{\"type\":\"reject\",\"sequence\":" << sequence;
    if (order_id != 0) output << ",\"order_id\":" << order_id;
    output << ",\"reason\":" << simple_json::quote(to_string(reason));
    if (!message.empty()) {
        output << ",\"message\":" << simple_json::quote(message);
    }
    output << "}\n";
    return {{connection_id, output.str()}};
}

std::string ProtocolHandler::book_update(std::uint64_t sequence) const {
    const OrderBookSnapshot snapshot = engine_.snapshot();
    std::ostringstream output;
    output << "{\"type\":\"book_update\",\"sequence\":" << sequence;
    output << ",\"best_bid\":";
    if (snapshot.bids.empty()) output << "null";
    else output << snapshot.bids.front().price_ticks;
    output << ",\"best_ask\":";
    if (snapshot.asks.empty()) output << "null";
    else output << snapshot.asks.front().price_ticks;
    output << ",\"last_trade_price\":";
    if (has_last_trade_) output << last_trade_price_;
    else output << "null";
    output << ",\"bids\":[";
    for (std::size_t i = 0; i < snapshot.bids.size(); ++i) {
        if (i != 0) output << ',';
        const auto& level = snapshot.bids[i];
        output << "{\"price_ticks\":" << level.price_ticks
               << ",\"total_quantity\":"
               << engine_.level_quantity(Side::BUY, level.price_ticks)
               << ",\"order_count\":" << level.order_ids.size() << '}';
    }
    output << "],\"asks\":[";
    for (std::size_t i = 0; i < snapshot.asks.size(); ++i) {
        if (i != 0) output << ',';
        const auto& level = snapshot.asks[i];
        output << "{\"price_ticks\":" << level.price_ticks
               << ",\"total_quantity\":"
               << engine_.level_quantity(Side::SELL, level.price_ticks)
               << ",\"order_count\":" << level.order_ids.size() << '}';
    }
    output << "]}\n";
    return output.str();
}

void ProtocolHandler::append_book_update(ResponseBatch& batch,
                                         std::uint64_t sequence) const {
    const std::string update = book_update(sequence);
    for (const auto& [connection_id, session] : connections_) {
        (void)session;
        batch[connection_id] += update;
    }
}

bool ProtocolHandler::register_client(int connection_id, const std::string& key,
                                      int& owner_id, RejectReason& reason) {
    auto& session = connections_[connection_id];
    auto current = client_connections_.find(key);
    if (current != client_connections_.end() && current->second != connection_id) {
        reason = RejectReason::DUPLICATE_CLIENT_ID;
        return false;
    }

    if (session.registered && session.client_key != key) {
        client_connections_.erase(session.client_key);
    }

    if (!session.registered || session.client_key != key) {
        auto owner = client_owner_ids_.find(key);
        if (owner == client_owner_ids_.end()) {
            session.owner_id = next_owner_id_++;
            client_owner_ids_[key] = session.owner_id;
        } else {
            session.owner_id = owner->second;
        }
        session.client_key = key;
        session.registered = true;
        client_connections_[key] = connection_id;
    }
    owner_id = session.owner_id;
    return true;
}

bool ProtocolHandler::owner_for_request(int connection_id, const Object& request,
                                        int& owner_id, RejectReason& reason) {
    std::string key;
    if (const Value* value = field(request, "client_id"); value != nullptr) {
        if (value->type == Type::Integer) key = std::to_string(value->integer);
        else if (value->type == Type::String) key = value->string;
        else {
            reason = RejectReason::INVALID_REQUEST;
            return false;
        }
        if (key.empty()) {
            reason = RejectReason::INVALID_REQUEST;
            return false;
        }
    } else {
        key = "@connection:" + std::to_string(connection_id);
    }
    return register_client(connection_id, key, owner_id, reason);
}

ResponseBatch ProtocolHandler::handle_line(const std::string& line_text,
                                           int connection_id) {
    if (connections_.find(connection_id) == connections_.end()) {
        add_connection(connection_id);
    }

    Object request;
    std::string parse_error;
    const std::uint64_t message_sequence = ++sequence_;
    if (line_text.size() > 4096 ||
        !simple_json::parse_object(line_text, request, parse_error)) {
        return reject(connection_id, message_sequence, RejectReason::MALFORMED_JSON,
                      0, "Request must be one JSON object no larger than 4096 bytes");
    }

    const auto type = string_field(request, "type");
    if (!type.has_value()) {
        return reject(connection_id, message_sequence, RejectReason::INVALID_REQUEST,
                      0, "Missing string field: type");
    }

    if (*type == "reset") {
        int new_tick_size = tick_size_;
        if (const Value* value = field(request, "tick_size"); value != nullptr) {
            if (!value->is_integer() ||
                (value->integer != 1 && value->integer != 5 && value->integer != 10)) {
                return reject(connection_id, message_sequence,
                              RejectReason::INVALID_TICK_SIZE);
            }
            new_tick_size = static_cast<int>(value->integer);
        }
        engine_.reset();
        tick_size_ = new_tick_size;
        has_last_trade_ = false;
        last_trade_price_ = 0;
        client_connections_.clear();
        client_owner_ids_.clear();
        for (auto& [id, session] : connections_) {
            (void)id;
            session = ClientSession{};
        }
        sequence_ = 0;
        ResponseBatch batch;
        append_book_update(batch, 0);
        return batch;
    }

    if (*type == "connect") {
        const Value* value = field(request, "client_id");
        if (value == nullptr ||
            (value->type != Type::Integer && value->type != Type::String)) {
            return reject(connection_id, message_sequence, RejectReason::INVALID_REQUEST,
                          0, "connect requires client_id");
        }
        const std::string key = value->type == Type::Integer
                                    ? std::to_string(value->integer)
                                    : value->string;
        int owner_id = 0;
        RejectReason reason = RejectReason::NONE;
        if (!register_client(connection_id, key, owner_id, reason)) {
            return reject(connection_id, message_sequence, reason);
        }
        std::ostringstream output;
        output << "{\"type\":\"ack\",\"sequence\":" << message_sequence
               << ",\"client_id\":" << client_json(key)
               << ",\"status\":\"ACCEPTED\"}\n";
        return {{connection_id, output.str()}};
    }

    if (*type == "new_order") {
        const auto order_id = integer_field(request, "order_id");
        const auto quantity = integer_field(request, "quantity");
        const auto side = string_field(request, "side");
        if (!order_id.has_value() || !quantity.has_value() || !side.has_value()) {
            return reject(connection_id, message_sequence, RejectReason::INVALID_REQUEST,
                          0, "new_order requires integer order_id, string side and integer quantity");
        }
        Order order;
        order.order_id = *order_id;
        order.original_quantity = *quantity;
        order.remaining_quantity = *quantity;
        if (*side == "BUY") order.side = Side::BUY;
        else if (*side == "SELL") order.side = Side::SELL;
        else return reject(connection_id, message_sequence, RejectReason::INVALID_SIDE,
                           *order_id);

        const auto order_type = string_field(request, "order_type");
        if (order_type.has_value() && *order_type == "MARKET") order.type = OrderType::MARKET;
        else if (order_type.has_value() && *order_type != "LIMIT") {
            return reject(connection_id, message_sequence, RejectReason::INVALID_REQUEST,
                          *order_id, "order_type must be LIMIT or MARKET");
        }
        const auto price = integer_field(request, "price_ticks");
        order.price_ticks = price.value_or(0);
        if (order.type == OrderType::LIMIT && !price.has_value()) {
            return reject(connection_id, message_sequence, RejectReason::INVALID_PRICE,
                          *order_id);
        }

        int tick_size = tick_size_;
        if (const Value* value = field(request, "tick_size"); value != nullptr) {
            if (!value->is_integer() ||
                (value->integer != 1 && value->integer != 5 && value->integer != 10)) {
                return reject(connection_id, message_sequence,
                              RejectReason::INVALID_TICK_SIZE, *order_id);
            }
            tick_size = static_cast<int>(value->integer);
        }
        if (order.type == OrderType::LIMIT &&
            (order.price_ticks <= 0 || order.price_ticks % tick_size != 0)) {
            return reject(connection_id, message_sequence,
                          order.price_ticks <= 0 ? RejectReason::INVALID_PRICE
                                                 : RejectReason::OFF_TICK_PRICE,
                          *order_id);
        }

        int owner_id = 0;
        RejectReason owner_reason = RejectReason::NONE;
        if (!owner_for_request(connection_id, request, owner_id, owner_reason)) {
            return reject(connection_id, message_sequence, owner_reason, *order_id);
        }
        order.owner_id = owner_id;
        const OrderResult result = engine_.submit(order);
        if (result.status == OrderStatus::REJECTED) {
            return reject(connection_id, message_sequence, result.reason, *order_id);
        }

        ResponseBatch batch;
        std::ostringstream ack;
        ack << "{\"type\":\"ack\",\"sequence\":" << message_sequence
            << ",\"order_id\":" << result.order_id
            << ",\"status\":" << simple_json::quote(to_string(result.status))
            << ",\"remaining_qty\":" << result.remaining_quantity
            << ",\"expired_qty\":" << result.expired_quantity << "}\n";
        batch[connection_id] += ack.str();
        for (const Fill& fill : result.fills) {
            last_trade_price_ = fill.price_ticks;
            has_last_trade_ = true;
            std::ostringstream fill_line;
            fill_line << "{\"type\":\"fill\",\"sequence\":" << message_sequence
                      << ",\"trade_id\":" << fill.trade_id
                      << ",\"buy_order_id\":" << fill.buy_order_id
                      << ",\"sell_order_id\":" << fill.sell_order_id
                      << ",\"incoming_order_id\":" << fill.incoming_order_id
                      << ",\"counterparty_order_id\":" << fill.counterparty_order_id
                      << ",\"price_ticks\":" << fill.price_ticks
                      << ",\"quantity\":" << fill.quantity << "}\n";
            batch[connection_id] += fill_line.str();

            for (const auto& [other_id, session] : connections_) {
                if (session.registered && session.owner_id == fill.counterparty_owner_id &&
                    other_id != connection_id) {
                    batch[other_id] += fill_line.str();
                }
            }
        }
        append_book_update(batch, message_sequence);
        return batch;
    }

    if (*type == "cancel") {
        const auto order_id = integer_field(request, "order_id");
        if (!order_id.has_value()) {
            return reject(connection_id, message_sequence, RejectReason::INVALID_REQUEST);
        }
        int owner_id = 0;
        RejectReason owner_reason = RejectReason::NONE;
        if (!owner_for_request(connection_id, request, owner_id, owner_reason)) {
            return reject(connection_id, message_sequence, owner_reason, *order_id);
        }
        const CancelResult result = engine_.cancel_owned(*order_id, owner_id);
        ResponseBatch batch;
        if (!result.cancelled) {
            batch = reject(connection_id, message_sequence, result.reason, *order_id);
        } else {
            std::ostringstream ack;
            ack << "{\"type\":\"ack\",\"sequence\":" << message_sequence
                << ",\"order_id\":" << result.order_id
                << ",\"status\":\"CANCELLED\",\"cancelled_qty\":"
                << result.cancelled_quantity << "}\n";
            batch[connection_id] = ack.str();
        }
        append_book_update(batch, message_sequence);
        return batch;
    }

    return reject(connection_id, message_sequence, RejectReason::UNKNOWN_MESSAGE_TYPE,
                  0, "Supported types: connect, new_order, cancel, reset");
}

}  // namespace exchange
