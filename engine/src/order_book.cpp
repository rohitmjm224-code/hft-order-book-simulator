
#include "order_book.hpp"

#include <stdexcept>
#include <utility>


// ==========================================
// Add an order to the appropriate order book
// ==========================================

void OrderBook::add_order(LimitOrder order) {

    switch (order.side) {

        case Side::Buy:

            buy_orders_[order.price_paise].push_back(
                std::move(order)
            );

            break;


        case Side::Sell:

            sell_orders_[order.price_paise].push_back(
                std::move(order)
            );

            break;


        default:

            throw std::invalid_argument(
                "Invalid order side"
            );
    }
}


// ==========================================
// Get the best bid (highest buying price)
// ==========================================

std::optional<std::int64_t> OrderBook::get_best_bid() const {

    if (buy_orders_.empty()) {
        return std::nullopt;
    }

    return buy_orders_.begin()->first;
}


// ==========================================
// Get the best ask (lowest selling price)
// ==========================================

std::optional<std::int64_t> OrderBook::get_best_ask() const {

    if (sell_orders_.empty()) {
        return std::nullopt;
    }

    return sell_orders_.begin()->first;
}


// ==========================================
// Get total remaining quantity at a price
// ==========================================

std::int64_t OrderBook::get_quantity_at_price(
    Side side,
    std::int64_t price_paise
) const {

    std::int64_t total_quantity = 0;


    // Search inside the BUY order book.
    if (side == Side::Buy) {

        auto it = buy_orders_.find(price_paise);

        if (it == buy_orders_.end()) {
            return 0;
        }

        for (const auto& order : it->second) {

            total_quantity += order.remaining_quantity;

        }

    }


    // Search inside the SELL order book.
    else if (side == Side::Sell) {

        auto it = sell_orders_.find(price_paise);

        if (it == sell_orders_.end()) {
            return 0;
        }

        for (const auto& order : it->second) {

            total_quantity += order.remaining_quantity;

        }

    }

    return total_quantity;
}
