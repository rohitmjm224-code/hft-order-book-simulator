
#include "order.hpp"

#include <stdexcept>
#include <utility>

LimitOrder::LimitOrder(
    std::uint64_t id,
    std::string user,
    std::string stock,
    Side order_side,
    std::int64_t price,
    std::uint64_t qty,
    std::chrono::system_clock::time_point submitted_at
)
    : order_id(id),
      user_id(std::move(user)),
      symbol(std::move(stock)),
      status(OrderStatus::New),
      side(order_side),
      price_paise(price),
      quantity(qty),
      remaining_quantity(qty),
      timestamp(submitted_at)
{
    // Validate order information.

    if (order_id == 0) {
        throw std::invalid_argument("Order ID cannot be zero");
    }

    if (user_id.empty()) {
        throw std::invalid_argument("User ID cannot be empty");
    }

    if (symbol.empty()) {
        throw std::invalid_argument("Stock symbol cannot be empty");
    }

    if (price_paise <= 0) {
        throw std::invalid_argument("Order price must be positive");
    }

    if (quantity == 0) {
        throw std::invalid_argument("Order quantity must be positive");
    }
}
