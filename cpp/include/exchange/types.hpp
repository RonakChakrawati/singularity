#pragma once
namespace exchange{
    enum class Side{
        BUY,
        SELL
    };
    enum class OrderStatus{
        NEW,
        PARTIALLY_FILLED,
        FILLED,
        CANCELLED
    };
    struct Order{
        int order_id;
        Side side;
        int price_ticks;
        int original_quantity;
        int remaining_quantity;
        int sequence_number;
        OrderStatus status;
    };
    struct Trade{
        int buy_order_id;
        int sell_order_id;
        int price_ticks;
        int quantity;
    };
}