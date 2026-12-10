
#include "order_book.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>


// ==========================================
// ADD ORDER AND MATCH AGAINST EXISTING ORDERS
// ==========================================

std::vector<Trade> OrderBook::add_order(LimitOrder order) {

    std::vector<Trade> trades;

    // Reject duplicate IDs of currently active orders.
    if (active_order_ids_.count(order.order_id) > 0) {
    throw std::invalid_argument(
        "Duplicate active order ID"
    );
}


    // This order book supports one stock symbol.
    if (symbol_.empty()) {
        symbol_ = order.symbol;
    }
    else if (symbol_ != order.symbol) {
        throw std::invalid_argument(
            "OrderBook cannot contain different stock symbols"
        );
    }


    if (order.remaining_quantity == 0 ||
        order.remaining_quantity > order.quantity) {

        throw std::invalid_argument(
            "Invalid remaining order quantity"
        );
    }


    // ======================================
    // CASE 1: INCOMING BUY ORDER
    // ======================================

    if (order.side == Side::Buy) {

        while (
            order.remaining_quantity > 0 &&
            !sell_orders_.empty()
        ) {

            auto best_ask_it = sell_orders_.begin();


            // Buyer's limit must be >= seller's price.
            if (best_ask_it->first > order.price_paise) {
                break;
            }


            auto& resting_orders = best_ask_it->second;

            LimitOrder& resting_order = resting_orders.front();


            // Determine executable quantity.
            std::uint64_t executed_quantity = std::min(
                order.remaining_quantity,
                resting_order.remaining_quantity
            );


            // Record the trade at the resting SELL price.
            trades.push_back({

                order.order_id,
                resting_order.order_id,

                order.user_id,
                resting_order.user_id,

                order.symbol,

                resting_order.price_paise,

                executed_quantity,

                std::chrono::system_clock::now()

            });


            // Update remaining quantities.
            order.remaining_quantity -= executed_quantity;

            resting_order.remaining_quantity -= executed_quantity;


            // Remove fully executed resting order.
            if (resting_order.remaining_quantity == 0) {

                resting_orders.pop_front();

            }


            // Remove empty price level.
            if (resting_orders.empty()) {

                sell_orders_.erase(best_ask_it);

            }

        }


        // Store any unexecuted BUY quantity.
        if (order.remaining_quantity > 0) {

            active_order_ids_.insert(order.order_id);

            buy_orders_[order.price_paise].push_back(
                std::move(order)
            );

        }

    }


    // ======================================
    // CASE 2: INCOMING SELL ORDER
    // ======================================

    else if (order.side == Side::Sell) {

        while (
            order.remaining_quantity > 0 &&
            !buy_orders_.empty()
        ) {

            auto best_bid_it = buy_orders_.begin();


            // Seller's limit must be <= buyer's price.
            if (best_bid_it->first < order.price_paise) {
                break;
            }


            auto& resting_orders = best_bid_it->second;

            LimitOrder& resting_order = resting_orders.front();


            // Determine executable quantity.
            std::uint64_t executed_quantity = std::min(
                order.remaining_quantity,
                resting_order.remaining_quantity
            );


            // Record the trade at the resting BUY price.
            trades.push_back({

                resting_order.order_id,
                order.order_id,

                resting_order.user_id,
                order.user_id,

                order.symbol,

                resting_order.price_paise,

                executed_quantity,

                std::chrono::system_clock::now()

            });


            // Update remaining quantities.
            order.remaining_quantity -= executed_quantity;

            resting_order.remaining_quantity -= executed_quantity;


            // Remove fully executed resting order.
            if (resting_order.remaining_quantity == 0) {

                active_order_ids_.erase(resting_order.order_id);

                resting_orders.pop_front();

            }


            // Remove empty price level.
            if (resting_orders.empty()) {

                buy_orders_.erase(best_bid_it);

            }

        }


        // Store any unexecuted SELL quantity.
        if (order.remaining_quantity > 0) {

            active_order_ids_.insert(order.order_id);

            sell_orders_[order.price_paise].push_back(
                std::move(order)
            );

        }

    }

    else {

        throw std::invalid_argument("Invalid order side");

    }


    return trades;
}

// ==========================================
// CANCEL AN EXISTING ORDER
// ==========================================

bool OrderBook::cancel_order(std::uint64_t order_id) {

    // ======================================
    // SEARCH BUY ORDERS
    // ======================================

    for (auto price_it = buy_orders_.begin();
         price_it != buy_orders_.end();
         ++price_it) {

        auto& orders = price_it->second;

        for (auto order_it = orders.begin();
             order_it != orders.end();
             ++order_it) {

            if (order_it->order_id == order_id) {

                // Remove the matching order.
                orders.erase(order_it);
                active_order_ids_.erase(order_id);

                // Remove the price level if no orders remain.
                if (orders.empty()) {
                    buy_orders_.erase(price_it);
                }

                return true;
            }
        }
    }


    // ======================================
    // SEARCH SELL ORDERS
    // ======================================

    for (auto price_it = sell_orders_.begin();
         price_it != sell_orders_.end();
         ++price_it) {

        auto& orders = price_it->second;

        for (auto order_it = orders.begin();
             order_it != orders.end();
             ++order_it) {

            if (order_it->order_id == order_id) {

                // Remove the matching order.
                orders.erase(order_it);
                active_order_ids_.erase(order_id);

                // Remove the price level if no orders remain.
                if (orders.empty()) {
                    sell_orders_.erase(price_it);
                }

                return true;
            }
        }
    }

    // Order ID was not found.
    return false;
}



// ==========================================
// GET BEST BID
// ==========================================

std::optional<std::int64_t> OrderBook::get_best_bid() const {

    if (buy_orders_.empty()) {
        return std::nullopt;
    }

    return buy_orders_.begin()->first;
}


// ==========================================
// GET BEST ASK
// ==========================================

std::optional<std::int64_t> OrderBook::get_best_ask() const {

    if (sell_orders_.empty()) {
        return std::nullopt;
    }

    return sell_orders_.begin()->first;
}


// ==========================================
// GET TOTAL QUANTITY AT A PRICE
// ==========================================

std::int64_t OrderBook::get_quantity_at_price(
    Side side,
    std::int64_t price_paise
) const {

    std::int64_t total_quantity = 0;


    if (side == Side::Buy) {

        auto it = buy_orders_.find(price_paise);

        if (it == buy_orders_.end()) {
            return 0;
        }

        for (const auto& order : it->second) {

            total_quantity += order.remaining_quantity;

        }

    }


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
