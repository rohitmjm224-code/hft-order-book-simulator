
#pragma once

#include "order.hpp"

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>

class OrderBook {

private:

    // Buy orders: highest price first.
    std::map<
        std::int64_t,
        std::deque<LimitOrder>,
        std::greater<std::int64_t>
    > buy_orders_;

    // Sell orders: lowest price first.
    std::map<
        std::int64_t,
        std::deque<LimitOrder>
    > sell_orders_;

public:

    // Add a new order to the order book.
    void add_order(LimitOrder order);

    // Return the highest buying price.
    std::optional<std::int64_t> get_best_bid() const;

    // Return the lowest selling price.
    std::optional<std::int64_t> get_best_ask() const;

    // Return total remaining quantity at a given price.
    std::int64_t get_quantity_at_price(
        Side side,
        std::int64_t price_paise
    ) const;

};
