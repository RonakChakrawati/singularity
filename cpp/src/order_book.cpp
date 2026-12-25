#include "exchange/order_book.hpp"
#include <optional>


namespace exchange{
    void OrderBook::add_order(const Order &order){
        if (order.side == Side::BUY) bids[order.price_ticks].push_back(order);
        else asks[order.price_ticks].push_back(order);
    }

    bool OrderBook::cancel_order(int order_id){
        for (auto price_level = bids.begin(); price_level != bids.end(); ++price_level){
            auto &order_at_price = price_level->second;
            for (auto order_it = order_at_price.begin(); order_it != order_at_price.end(); ++order_it){
                if (order_it->order_id == order_id){
                    order_at_price.erase(order_it);
                    if (order_at_price.empty())bids.erase(price_level);
                    return true;
                }
            }
        }

        for (auto price_level = asks.begin(); price_level != asks.end(); ++price_level){
            auto &order_at_price = price_level->second;
            for (auto order_it = order_at_price.begin(); order_it != order_at_price.end(); ++order_it){
                if (order_it->order_id == order_id){
                    order_at_price.erase(order_it);
                    if (order_at_price.empty()) asks.erase(price_level);
                    return true;
                }
            }
        }
        return false;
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

}