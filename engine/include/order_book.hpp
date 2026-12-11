
#pragma once

#include "order.hpp"

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>
#include <chrono>
#include <unordered_set>
#include <unordered_map>

// Represents an executed trade.
struct Trade {
    std::uint64_t trade_id;

    std::uint64_t buy_order_id;
    std::uint64_t sell_order_id;

    std::string buyer_user_id;
    std::string seller_user_id;

    std::string symbol;

    std::int64_t price_paise;

    std::uint64_t quantity;

    std::chrono::system_clock::time_point executed_at;
};

// Represents one aggregated price level in the order book.
struct PriceLevel {
    std::int64_t price_paise;
    std::uint64_t quantity;
};

class OrderBook {

private:

    // Tracks IDs of orders currently resting in the book.
    std::unordered_set<std::uint64_t> active_order_ids_;

    // Stores the latest status of every accepted order.
    std::unordered_map<std::uint64_t, OrderStatus> order_statuses_;

    // Stores the complete trade history of this stock.
    std::vector<Trade> trade_history_;

    // Generates sequential trade IDs within this OrderBook.
    std::uint64_t next_trade_id_ = 1;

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

    // One OrderBook handles one stock symbol.
    std::string symbol_;

public:

    // Add an order and return all trades generated.
    std::vector<Trade> add_order(LimitOrder order);

    // Cancel an existing order using its unique order ID.
    bool cancel_order(std::uint64_t order_id);

    // Retrieve the latest status of an order.
    std::optional<OrderStatus> get_order_status(
        std::uint64_t order_id
    ) const;

    // Retrieve the complete trade history.
    std::vector<Trade> get_trade_history() const;

    // Retrieve all trades involving a particular order.
    std::vector<Trade> get_trade_history_by_order_id(
        std::uint64_t order_id
    ) const;

    // Return the highest buying price.
    std::optional<std::int64_t> get_best_bid() const;

    // Return the lowest selling price.
    std::optional<std::int64_t> get_best_ask() const;

    // Return total remaining quantity at a price.
    std::int64_t get_quantity_at_price(
        Side side,
        std::int64_t price_paise
    ) const;

    // Retrieve all aggregated price levels for one side.
    std::vector<PriceLevel> get_market_depth(
        Side side
    ) const;
};
