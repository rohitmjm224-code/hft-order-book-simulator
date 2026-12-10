
#pragma once

#include <cstdint>
#include <chrono>
#include <string>

// Represents the direction of an order.
enum class Side {
    Buy,
    Sell
};

// Represents the lifecycle status of an order.
enum class OrderStatus {
    New,
    Open,
    PartiallyFilled,
    Filled,
    Cancelled
};

// Represents an individual limit order.
struct LimitOrder {

    // Order information
    std::uint64_t order_id;
    std::string user_id;
    std::string symbol;

    // Current order lifecycle status.
    OrderStatus status = OrderStatus::New;

    // Trading information
    Side side;
    std::int64_t price_paise;

    // Quantity information
    std::uint64_t quantity;
    std::uint64_t remaining_quantity;

    // Order submission time
    std::chrono::system_clock::time_point timestamp;

    // Constructor
    LimitOrder(
        std::uint64_t id,
        std::string user,
        std::string stock,
        Side order_side,
        std::int64_t price,
        std::uint64_t qty,
        std::chrono::system_clock::time_point submitted_at =
            std::chrono::system_clock::now()
    );
};
