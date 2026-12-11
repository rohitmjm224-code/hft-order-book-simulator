
#include "order_book.hpp"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>


// ==========================================
// ADD ORDER AND MATCH AGAINST EXISTING ORDERS
// ==========================================

std::vector<Trade> OrderBook::add_order(LimitOrder order) {

    std::vector<Trade> trades;

    // Reject IDs that have already been used in this OrderBook.
    if (order_statuses_.count(order.order_id) > 0) {
        throw std::invalid_argument("Duplicate order ID");
    }

    // Only new orders can be submitted.
    if (order.status != OrderStatus::New) {
        throw std::invalid_argument(
            "Only NEW orders can be submitted"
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

    if (order.side != Side::Buy && order.side != Side::Sell) {
        throw std::invalid_argument("Invalid order side");
    }

    // Record the order's initial status.
    order_statuses_[order.order_id] = OrderStatus::New;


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

            // Prevent trade ID overflow.
            if (next_trade_id_ ==
                std::numeric_limits<std::uint64_t>::max()) {

                throw std::overflow_error("Trade ID limit reached");
            }

            // Create the executed trade at the resting SELL price.
            Trade trade{
                next_trade_id_++,

                order.order_id,
                resting_order.order_id,

                order.user_id,
                resting_order.user_id,

                order.symbol,

                resting_order.price_paise,

                executed_quantity,

                std::chrono::system_clock::now()
            };

            // Return the trade and save it permanently in history.
            trades.push_back(trade);
            trade_history_.push_back(trade);

            // Update remaining quantities.
            order.remaining_quantity -= executed_quantity;

            resting_order.remaining_quantity -= executed_quantity;

            // Update the resting order's status.
            if (resting_order.remaining_quantity == 0) {

                resting_order.status = OrderStatus::Filled;

                order_statuses_[resting_order.order_id] =
                    OrderStatus::Filled;

                active_order_ids_.erase(resting_order.order_id);

                resting_orders.pop_front();
            }
            else {

                resting_order.status = OrderStatus::PartiallyFilled;

                order_statuses_[resting_order.order_id] =
                    OrderStatus::PartiallyFilled;
            }

            // Remove empty price level.
            if (resting_orders.empty()) {
                sell_orders_.erase(best_ask_it);
            }
        }
    }


    // ======================================
    // CASE 2: INCOMING SELL ORDER
    // ======================================

    else {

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

            // Prevent trade ID overflow.
            if (next_trade_id_ ==
                std::numeric_limits<std::uint64_t>::max()) {

                throw std::overflow_error("Trade ID limit reached");
            }

            // Create the executed trade at the resting BUY price.
            Trade trade{
                next_trade_id_++,

                resting_order.order_id,
                order.order_id,

                resting_order.user_id,
                order.user_id,

                order.symbol,

                resting_order.price_paise,

                executed_quantity,

                std::chrono::system_clock::now()
            };

            // Return the trade and save it permanently in history.
            trades.push_back(trade);
            trade_history_.push_back(trade);

            // Update remaining quantities.
            order.remaining_quantity -= executed_quantity;

            resting_order.remaining_quantity -= executed_quantity;

            // Update the resting order's status.
            if (resting_order.remaining_quantity == 0) {

                resting_order.status = OrderStatus::Filled;

                order_statuses_[resting_order.order_id] =
                    OrderStatus::Filled;

                active_order_ids_.erase(resting_order.order_id);

                resting_orders.pop_front();
            }
            else {

                resting_order.status = OrderStatus::PartiallyFilled;

                order_statuses_[resting_order.order_id] =
                    OrderStatus::PartiallyFilled;
            }

            // Remove empty price level.
            if (resting_orders.empty()) {
                buy_orders_.erase(best_bid_it);
            }
        }
    }


    // ======================================
    // UPDATE INCOMING ORDER STATUS
    // ======================================

    if (order.remaining_quantity == 0) {

        order.status = OrderStatus::Filled;
    }
    else if (order.remaining_quantity < order.quantity) {

        order.status = OrderStatus::PartiallyFilled;
    }
    else {

        order.status = OrderStatus::Open;
    }

    order_statuses_[order.order_id] = order.status;


    // ======================================
    // STORE ANY REMAINING QUANTITY
    // ======================================

    if (order.remaining_quantity > 0) {

        active_order_ids_.insert(order.order_id);

        if (order.side == Side::Buy) {

            buy_orders_[order.price_paise].push_back(
                std::move(order)
            );
        }
        else {

            sell_orders_[order.price_paise].push_back(
                std::move(order)
            );
        }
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

                order_it->status = OrderStatus::Cancelled;

                order_statuses_[order_id] = OrderStatus::Cancelled;

                orders.erase(order_it);

                active_order_ids_.erase(order_id);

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

                order_it->status = OrderStatus::Cancelled;

                order_statuses_[order_id] = OrderStatus::Cancelled;

                orders.erase(order_it);

                active_order_ids_.erase(order_id);

                if (orders.empty()) {
                    sell_orders_.erase(price_it);
                }

                return true;
            }
        }
    }

    // Order ID was not found or is no longer active.
    return false;
}


// ==========================================
// GET ORDER STATUS
// ==========================================

std::optional<OrderStatus> OrderBook::get_order_status(
    std::uint64_t order_id
) const {

    auto it = order_statuses_.find(order_id);

    if (it == order_statuses_.end()) {
        return std::nullopt;
    }

    return it->second;
}


// ==========================================
// GET COMPLETE TRADE HISTORY
// ==========================================

std::vector<Trade> OrderBook::get_trade_history() const {

    return trade_history_;
}


// ==========================================
// GET TRADE HISTORY BY ORDER ID
// ==========================================

std::vector<Trade> OrderBook::get_trade_history_by_order_id(
    std::uint64_t order_id
) const {

    std::vector<Trade> matching_trades;

    for (const auto& trade : trade_history_) {

        if (trade.buy_order_id == order_id ||
            trade.sell_order_id == order_id) {

            matching_trades.push_back(trade);
        }
    }

    return matching_trades;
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


// ==========================================
// GET AGGREGATED MARKET DEPTH
// ==========================================

std::vector<PriceLevel> OrderBook::get_market_depth(
    Side side
) const {

    std::vector<PriceLevel> depth;

    if (side == Side::Buy) {

        // Buy levels are already sorted from highest to lowest.
        for (const auto& [price, orders] : buy_orders_) {

            std::uint64_t total_quantity = 0;

            for (const auto& order : orders) {

                if (order.remaining_quantity >
                    UINT64_MAX - total_quantity) {

                    throw std::overflow_error(
                        "Market depth quantity overflow"
                    );
                }

                total_quantity += order.remaining_quantity;
            }

            if (total_quantity > 0) {
                depth.push_back({
                    price,
                    total_quantity
                });
            }
        }
    }
    else if (side == Side::Sell) {

        // Sell levels are already sorted from lowest to highest.
        for (const auto& [price, orders] : sell_orders_) {

            std::uint64_t total_quantity = 0;

            for (const auto& order : orders) {

                if (order.remaining_quantity >
                    UINT64_MAX - total_quantity) {

                    throw std::overflow_error(
                        "Market depth quantity overflow"
                    );
                }

                total_quantity += order.remaining_quantity;
            }

            if (total_quantity > 0) {
                depth.push_back({
                    price,
                    total_quantity
                });
            }
        }
    }

    return depth;
}
