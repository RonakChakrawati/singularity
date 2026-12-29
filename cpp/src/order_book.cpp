#include "exchange/order_book.hpp"
#include <algorithm>
#include <optional>


namespace exchange{
    std::string to_string(Side side){
        return side == Side::BUY ? "BUY" : "SELL";
    }

    std::string to_string(OrderStatus status){
        switch (status){
            case OrderStatus::NEW: return "NEW";
            case OrderStatus::PARTIALLY_FILLED: return "PARTIALLY_FILLED";
            case OrderStatus::FILLED: return "FILLED";
            case OrderStatus::CANCELLED: return "CANCELLED";
            case OrderStatus::ACCEPTED: return "ACCEPTED";
            case OrderStatus::REJECTED: return "REJECTED";
        }
        return "UNKNOWN";
    }

    std::string to_string(RejectReason reason){
        switch (reason){
            case RejectReason::NONE: return "NONE";
            case RejectReason::INVALID_SIDE: return "INVALID_SIDE";
            case RejectReason::INVALID_PRICE: return "INVALID_PRICE";
            case RejectReason::INVALID_QUANTITY: return "INVALID_QUANTITY";
            case RejectReason::INVALID_ORDER_ID: return "INVALID_ORDER_ID";
            case RejectReason::DUPLICATE_ORDER_ID: return "DUPLICATE_ORDER_ID";
            case RejectReason::UNKNOWN_ORDER_ID: return "UNKNOWN_ORDER_ID";
            case RejectReason::ORDER_NOT_ACTIVE: return "ORDER_NOT_ACTIVE";
            case RejectReason::SELF_TRADE: return "SELF_TRADE";
            case RejectReason::INVALID_REQUEST: return "INVALID_REQUEST";
            case RejectReason::MALFORMED_JSON: return "MALFORMED_JSON";
            case RejectReason::UNSUPPORTED_VERSION: return "UNSUPPORTED_VERSION";
            case RejectReason::UNKNOWN_MESSAGE_TYPE: return "UNKNOWN_MESSAGE_TYPE";
            case RejectReason::DUPLICATE_CLIENT_ID: return "DUPLICATE_CLIENT_ID";
            case RejectReason::INVALID_TICK_SIZE: return "INVALID_TICK_SIZE";
            case RejectReason::OFF_TICK_PRICE: return "OFF_TICK_PRICE";
        }
        return "UNKNOWN";
    }

    void OrderBook::add_order(const Order &order){
        if (order.order_id <= 0 || order.original_quantity <= 0 ||
            order.remaining_quantity <= 0 ||
            order.remaining_quantity > order.original_quantity ||
            seen_ids.count(order.order_id) != 0){
            return;
        }
        if (order.type == OrderType::LIMIT && order.price_ticks <= 0){
            return;
        }
        if (order.type == OrderType::MARKET){
            return;
        }
        if (order.side == Side::BUY) bids[order.price_ticks].push_back(order);
        else asks[order.price_ticks].push_back(order);
        seen_ids.insert(order.order_id);
        ++active_count;
    }

    bool OrderBook::cancel_order(int order_id){
        return cancel_order_result(order_id).cancelled;
    }

    CancelResult OrderBook::cancel_order_result(int order_id){
        CancelResult result;
        result.order_id = order_id;

        for (auto price_level = bids.begin(); price_level != bids.end(); ++price_level){
            auto &order_at_price = price_level->second;
            for (auto order_it = order_at_price.begin(); order_it != order_at_price.end(); ++order_it){
                if (order_it->order_id == order_id){
                    result.previous_status = order_it->status;
                    result.cancelled_quantity = order_it->remaining_quantity;
                    order_at_price.erase(order_it);
                    if (order_at_price.empty())bids.erase(price_level);
                    terminal_statuses[order_id] = OrderStatus::CANCELLED;
                    --active_count;
                    result.cancelled = true;
                    result.status = OrderStatus::CANCELLED;
                    return result;
                }
            }
        }

        for (auto price_level = asks.begin(); price_level != asks.end(); ++price_level){
            auto &order_at_price = price_level->second;
            for (auto order_it = order_at_price.begin(); order_it != order_at_price.end(); ++order_it){
                if (order_it->order_id == order_id){
                    result.previous_status = order_it->status;
                    result.cancelled_quantity = order_it->remaining_quantity;
                    order_at_price.erase(order_it);
                    if (order_at_price.empty()) asks.erase(price_level);
                    terminal_statuses[order_id] = OrderStatus::CANCELLED;
                    --active_count;
                    result.cancelled = true;
                    result.status = OrderStatus::CANCELLED;
                    return result;
                }
            }
        }
        result.reason = seen_ids.count(order_id) != 0
                            ? RejectReason::ORDER_NOT_ACTIVE
                            : RejectReason::UNKNOWN_ORDER_ID;
        return result;
    }

    bool OrderBook::update_order(int order_id, int remaining_quantity){
        for (auto price_level = bids.begin(); price_level != bids.end(); ++price_level) {
            auto &orders = price_level->second;
            for (auto order_it = orders.begin(); order_it != orders.end(); ++order_it){
                if (order_it->order_id == order_id){
                    if (remaining_quantity < 0 ||remaining_quantity >= order_it->remaining_quantity)return false;
                    if (remaining_quantity == 0){
                        orders.erase(order_it);
                        if (orders.empty()) bids.erase(price_level);
                        terminal_statuses[order_id] = OrderStatus::FILLED;
                        --active_count;
                        return true;
                    }
                    order_it->remaining_quantity = remaining_quantity;
                    order_it->status =(remaining_quantity == order_it->original_quantity)? OrderStatus::NEW: OrderStatus::PARTIALLY_FILLED;return true;
                }
            }
        }

        for (auto price_level = asks.begin(); price_level != asks.end(); ++price_level){
            auto &orders = price_level->second;
            for (auto order_it = orders.begin(); order_it != orders.end(); ++order_it){
                if (order_it->order_id == order_id){
                    if (remaining_quantity < 0 ||remaining_quantity >= order_it->remaining_quantity) return false;
                    if (remaining_quantity == 0){
                        orders.erase(order_it);
                        if (orders.empty())asks.erase(price_level);
                        terminal_statuses[order_id] = OrderStatus::FILLED;
                        --active_count;
                        return true;
                    }
                    order_it->remaining_quantity = remaining_quantity;
                    order_it->status = (remaining_quantity == order_it->original_quantity) ? OrderStatus::NEW: OrderStatus::PARTIALLY_FILLED;
                    return true;
                }
            }
        }
        return false;
    }

    std::optional<int> OrderBook::best_bids() const{
        if (bids.empty()) return std::nullopt;
        return bids.begin()->first;
    }
    std::optional<int> OrderBook::best_asks() const{
        if (asks.empty()) return std::nullopt;
        return asks.begin()->first;
    }

    std::vector<int> OrderBook::get_order_ids(Side side, int price_ticks) const{
        std::vector<int> ids;
        if (side == Side::BUY){
            auto price_level = bids.find(price_ticks);
            if (price_level == bids.end())return ids;
            for (const auto &order : price_level->second){
                ids.push_back(order.order_id);
            }
        }
        else{
            auto price_level = asks.find(price_ticks);
            if (price_level == asks.end()) return ids;
            for (const auto &order : price_level->second){
                ids.push_back(order.order_id);
            }
        }
        return ids;
    }

    std::optional<Order> OrderBook::get_order(int order_id) const{
        for (auto price_level = bids.begin(); price_level != bids.end(); ++price_level){
            const auto &order_at_price = price_level->second;
            for (auto order_it = order_at_price.begin(); order_it != order_at_price.end(); ++order_it){
                if (order_it->order_id == order_id) return *order_it;
            }
        }

        for (auto price_level = asks.begin(); price_level != asks.end(); ++price_level){
            const auto &order_at_price = price_level->second;
            for (auto order_it = order_at_price.begin(); order_it != order_at_price.end(); ++order_it){
                if (order_it->order_id == order_id) return *order_it;
            }
        }
        return std::nullopt;
    }

    std::optional<Order> OrderBook::get_best_opposing_order(Side incoming_side) const{
        if (incoming_side == Side::BUY){
            if (asks.empty()) return std::nullopt;
            return asks.begin()->second.front();
        }
        else{
            if (bids.empty())return std::nullopt;
            return bids.begin()->second.front();
        }
    }

    int OrderBook::level_quantity(Side side, int price_ticks) const{
        int total = 0;
        for (const int id : get_order_ids(side, price_ticks)){
            auto order = get_order(id);
            if (order.has_value()) total += order->remaining_quantity;
        }
        return total;
    }

    OrderBookSnapshot OrderBook::snapshot() const{
        OrderBookSnapshot result;
        for (const auto& level : bids){
            BookLevel output;
            output.price_ticks = level.first;
            for (const auto& order : level.second) output.order_ids.push_back(order.order_id);
            result.bids.push_back(output);
        }
        for (const auto& level : asks){
            BookLevel output;
            output.price_ticks = level.first;
            for (const auto& order : level.second) output.order_ids.push_back(order.order_id);
            result.asks.push_back(output);
        }
        return result;
    }

    bool OrderBook::has_seen_id(int order_id) const{
        return seen_ids.count(order_id) != 0;
    }

    void OrderBook::mark_seen(int order_id){
        seen_ids.insert(order_id);
    }

    void OrderBook::set_terminal_status(int order_id, OrderStatus status){
        terminal_statuses[order_id] = status;
        seen_ids.insert(order_id);
    }

    OrderStatus OrderBook::status_of(int order_id) const{
        auto order = get_order(order_id);
        if (order.has_value()) return order->status;
        auto status = terminal_statuses.find(order_id);
        return status == terminal_statuses.end() ? OrderStatus::REJECTED : status->second;
    }

    bool OrderBook::has_crossing_owner(Side incoming_side, OrderType type,
                                       int price_ticks, int owner_id) const{
        if (owner_id == 0) return false;
        if (incoming_side == Side::BUY){
            for (const auto& level : asks){
                if (type == OrderType::LIMIT && level.first > price_ticks) break;
                for (const auto& order : level.second){
                    if (order.owner_id == owner_id) return true;
                }
            }
        } else {
            for (const auto& level : bids){
                if (type == OrderType::LIMIT && level.first < price_ticks) break;
                for (const auto& order : level.second){
                    if (order.owner_id == owner_id) return true;
                }
            }
        }
        return false;
    }

    bool OrderBook::check_invariants() const{
        std::size_t active = 0;
        for (const auto& level : bids){
            if (level.first <= 0 || level.second.empty()) return false;
            for (const auto& order : level.second){
                if (order.side != Side::BUY || order.price_ticks != level.first ||
                    order.remaining_quantity <= 0 ||
                    order.remaining_quantity > order.original_quantity){
                    return false;
                }
                ++active;
            }
        }
        for (const auto& level : asks){
            if (level.first <= 0 || level.second.empty()) return false;
            for (const auto& order : level.second){
                if (order.side != Side::SELL || order.price_ticks != level.first ||
                    order.remaining_quantity <= 0 ||
                    order.remaining_quantity > order.original_quantity){
                    return false;
                }
                ++active;
            }
        }
        if (best_bids().has_value() && best_asks().has_value() &&
            best_bids().value() >= best_asks().value()) return false;
        return active == active_count;
    }

}
