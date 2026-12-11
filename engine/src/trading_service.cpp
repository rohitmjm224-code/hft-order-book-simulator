
#include "trading_service.hpp"

#include <limits>
#include <stdexcept>
#include <unordered_set>

namespace {

std::int64_t calculate_order_value(
    std::int64_t price_paise,
    std::uint64_t quantity
)
{
    if (price_paise <= 0 || quantity == 0) {
        throw std::invalid_argument(
            "Price and quantity must be positive"
        );
    }

    const auto max_value = static_cast<std::uint64_t>(
        std::numeric_limits<std::int64_t>::max()
    );

    const auto unsigned_price =
        static_cast<std::uint64_t>(price_paise);

    if (quantity > max_value / unsigned_price) {
        throw std::overflow_error(
            "Order value exceeds the supported range"
        );
    }

    return static_cast<std::int64_t>(
        unsigned_price * quantity
    );
}

}

TradingService::TradingService()
    : order_id_generator_(),
      order_factory_(order_id_generator_)
{
}

void TradingService::register_user(
    const std::string& user_id
)
{
    if (user_id.empty()) {
        throw std::invalid_argument(
            "User ID cannot be empty"
        );
    }

    if (has_user(user_id)) {
        throw std::invalid_argument(
            "User is already registered"
        );
    }

    accounts_.try_emplace(user_id, user_id);
    portfolios_.try_emplace(user_id, user_id);
}

void TradingService::register_symbol(
    const std::string& symbol
)
{
    if (symbol.empty()) {
        throw std::invalid_argument(
            "Stock symbol cannot be empty"
        );
    }

    if (has_symbol(symbol)) {
        throw std::invalid_argument(
            "Stock symbol is already registered"
        );
    }

    order_books_.try_emplace(
        symbol,
        std::make_unique<OrderBook>()
    );
}

const Account& TradingService::get_account(
    const std::string& user_id
) const
{
    auto it = accounts_.find(user_id);

    if (it == accounts_.end()) {
        throw std::out_of_range(
            "User is not registered"
        );
    }

    return it->second;
}

const Portfolio& TradingService::get_portfolio(
    const std::string& user_id
) const
{
    auto it = portfolios_.find(user_id);

    if (it == portfolios_.end()) {
        throw std::out_of_range(
            "User is not registered"
        );
    }

    return it->second;
}

bool TradingService::has_user(
    const std::string& user_id
) const
{
    return accounts_.find(user_id) != accounts_.end();
}

bool TradingService::has_symbol(
    const std::string& symbol
) const
{
    return order_books_.find(symbol) != order_books_.end();
}

void TradingService::seed_inventory(
    const std::string& user_id,
    const std::string& symbol,
    std::int64_t price_paise,
    std::uint64_t quantity
) {
    if (!has_user(user_id)) {
        throw std::out_of_range("User is not registered");
    }

    if (!has_symbol(symbol)) {
        throw std::out_of_range("Stock symbol is not registered");
    }

    const std::int64_t cost =
        calculate_order_value(price_paise, quantity);

    Portfolio& portfolio = portfolios_.at(user_id);

    if (portfolio.get_position(symbol) != nullptr) {
        throw std::invalid_argument(
            "User already has a position in this symbol"
        );
    }

    // Do not seed inventory while this user has an outstanding order
    // for the same symbol.
    for (const auto& [order_id, record] : orders_) {
        (void)order_id;

        if (record.user_id == user_id && record.symbol == symbol) {
            throw std::invalid_argument(
                "Cannot seed inventory while an order is outstanding"
            );
        }
    }

    Account& account = accounts_.at(user_id);

    // Pay for the initial shares using the user's virtual cash.
    account.reserve_cash(cost);
    account.settle_buy(cost, cost);

    try {
        portfolio.add_initial_position(symbol, quantity, price_paise);
    }
    catch (...) {
        // Restore the account if the portfolio allocation fails.
        account.credit_cash(cost);
        throw;
    }
}

std::uint64_t TradingService::submit_limit_order(
    const std::string& user_id,
    const std::string& symbol,
    Side side,
    std::int64_t price_paise,
    std::uint64_t quantity
)
{
    // 1. Validate the request.
    if (!has_user(user_id)) {
        throw std::out_of_range(
            "User is not registered"
        );
    }

    if (!has_symbol(symbol)) {
        throw std::out_of_range(
            "Stock symbol is not registered"
        );
    }

    if (side != Side::Buy && side != Side::Sell) {
        throw std::invalid_argument(
            "Invalid order side"
        );
    }

    const std::int64_t order_value =
        calculate_order_value(price_paise, quantity);

    // 2. Create the order and obtain its unique ID.
    LimitOrder order = order_factory_.create_limit_order(
        user_id,
        symbol,
        side,
        price_paise,
        quantity
    );

    const std::uint64_t order_id = order.order_id;

    // 3. Reserve cash for BUY orders or shares for SELL orders.
    ShareReservationKey share_key{user_id, symbol};

    bool shares_reserved = false;
    bool cash_reserved = false;

    if (side == Side::Buy) {
        accounts_.at(user_id).reserve_cash(order_value);
        cash_reserved = true;
    }
    else {
        const Position* position =
            portfolios_.at(user_id).get_position(symbol);

        const std::uint64_t owned_quantity =
            position == nullptr ? 0 : position->quantity;

        auto reservation_it = reserved_shares_.find(share_key);

        const std::uint64_t already_reserved =
            reservation_it == reserved_shares_.end()
                ? 0
                : reservation_it->second;

        if (already_reserved > owned_quantity ||
            quantity > owned_quantity - already_reserved) {
            throw std::invalid_argument(
                "Insufficient available shares"
            );
        }

        if (quantity >
            std::numeric_limits<std::uint64_t>::max()
                - already_reserved) {
            throw std::overflow_error(
                "Share reservation overflow"
            );
        }

        reserved_shares_[share_key] =
            already_reserved + quantity;

        shares_reserved = true;
    }

    // 4. Store the order record before matching.
    OrderRecord record{
        user_id,
        symbol,
        side,
        price_paise,
        quantity,
        side == Side::Buy ? order_value : 0
    };

    try {
        auto [record_it, inserted] =
            orders_.emplace(order_id, std::move(record));

        if (!inserted) {
            throw std::logic_error(
                "Generated order ID already exists"
            );
        }

        // 5. Submit to the matching engine.
        OrderBook& book = *order_books_.at(symbol);

        const std::vector<Trade> trades =
            book.add_order(std::move(order));

        // Track orders that become completely filled.
        std::unordered_set<std::uint64_t> completed_orders;

        // 6. Settle every trade returned by the matching engine.
        for (const Trade& trade : trades) {
            auto buy_it = orders_.find(trade.buy_order_id);
            auto sell_it = orders_.find(trade.sell_order_id);

            if (buy_it == orders_.end() ||
                sell_it == orders_.end()) {
                throw std::logic_error(
                    "Trade references an unknown order"
                );
            }

            OrderRecord& buy_record = buy_it->second;
            OrderRecord& sell_record = sell_it->second;

            if (buy_record.side != Side::Buy ||
                sell_record.side != Side::Sell ||
                buy_record.symbol != trade.symbol ||
                sell_record.symbol != trade.symbol ||
                trade.quantity == 0) {
                throw std::logic_error(
                    "Trade and order records are inconsistent"
                );
            }

            const std::int64_t execution_cost =
                calculate_order_value(
                    trade.price_paise,
                    trade.quantity
                );

            const std::int64_t reservation_consumed =
                calculate_order_value(
                    buy_record.limit_price_paise,
                    trade.quantity
                );

            if (trade.quantity > buy_record.remaining_quantity ||
                trade.quantity > sell_record.remaining_quantity ||
                reservation_consumed >
                    buy_record.remaining_reserved_cash_paise) {
                throw std::logic_error(
                    "Trade exceeds an order's remaining reservation"
                );
            }

            // BUY: consume reserved cash and refund price improvement.
            accounts_.at(buy_record.user_id).settle_buy(
                execution_cost,
                reservation_consumed
            );

            buy_record.remaining_reserved_cash_paise -=
                reservation_consumed;

            // SELL: credit the proceeds.
            accounts_.at(sell_record.user_id).credit_cash(
                execution_cost
            );

            // Release the shares consumed by this SELL fill.
            ShareReservationKey seller_key{
                sell_record.user_id,
                trade.symbol
            };

            auto seller_reservation =
                reserved_shares_.find(seller_key);

            if (seller_reservation == reserved_shares_.end() ||
                seller_reservation->second < trade.quantity) {
                throw std::logic_error(
                    "Insufficient reserved shares during settlement"
                );
            }

            seller_reservation->second -= trade.quantity;

            if (seller_reservation->second == 0) {
                reserved_shares_.erase(seller_reservation);
            }

            // Update portfolios. A self-trade has no net position change.
            if (trade.buyer_user_id != trade.seller_user_id) {
                portfolios_.at(trade.buyer_user_id).apply_trade(trade);
                portfolios_.at(trade.seller_user_id).apply_trade(trade);
            }

            // Update both order records.
            buy_record.remaining_quantity -= trade.quantity;
            sell_record.remaining_quantity -= trade.quantity;

            if (buy_record.remaining_quantity == 0) {
                completed_orders.insert(trade.buy_order_id);
            }

            if (sell_record.remaining_quantity == 0) {
                completed_orders.insert(trade.sell_order_id);
            }
        }

        // 7. Remove records for completely filled orders.
        for (const std::uint64_t completed_id : completed_orders) {
            orders_.erase(completed_id);
        }

        // 8. Return the submitted order's ID.
        return order_id;
    }
    catch (...) {
        // Roll back reservations if submission fails.
        // This is intended for failures before successful matching;
        // it cannot reverse trades already committed by OrderBook.
        auto current_record = orders_.find(order_id);

        if (current_record != orders_.end()) {
            orders_.erase(current_record);
        }

        if (cash_reserved) {
            accounts_.at(user_id).release_cash(order_value);
        }

        if (shares_reserved) {
            auto reservation_it = reserved_shares_.find(share_key);

            if (reservation_it != reserved_shares_.end()) {
                if (reservation_it->second == quantity) {
                    reserved_shares_.erase(reservation_it);
                }
                else if (reservation_it->second > quantity) {
                    reservation_it->second -= quantity;
                }
            }
        }

        throw;
    }
}

// ============================================================
// MARKET DATA METHODS
// ============================================================

std::vector<PriceLevel> TradingService::get_market_depth(
    const std::string& symbol,
    Side side
) const
{
    auto it = order_books_.find(symbol);

    if (it == order_books_.end()) {
        throw std::invalid_argument("Symbol is not registered");
    }

    return it->second->get_market_depth(side);
}

std::vector<Trade> TradingService::get_trade_history(
    const std::string& symbol
) const
{
    auto it = order_books_.find(symbol);

    if (it == order_books_.end()) {
        throw std::invalid_argument("Symbol is not registered");
    }

    return it->second->get_trade_history();
}

std::optional<OrderStatus> TradingService::get_order_status(
    std::uint64_t order_id
) const
{
    for (const auto& [symbol, order_book] : order_books_) {
        (void)symbol;

        auto status = order_book->get_order_status(order_id);

        if (status.has_value()) {
            return status;
        }
    }

    return std::nullopt;
}

bool TradingService::cancel_order(
    std::uint64_t order_id,
    const std::string& user_id
)
{
    // Find the outstanding order.
    auto record_it = orders_.find(order_id);

    if (record_it == orders_.end()) {
        return false;
    }

    OrderRecord& record = record_it->second;

    // Verify that the order belongs to the requesting user.
    if (record.user_id != user_id) {
        return false;
    }

    // Find the corresponding order book.
    auto book_it = order_books_.find(record.symbol);

    if (book_it == order_books_.end()) {
        throw std::logic_error("Order book not found");
    }

    // Validate reservations before changing the order book.
    auto account_it = accounts_.end();
    auto reservation_it = reserved_shares_.end();

    if (record.side == Side::Buy) {
        account_it = accounts_.find(record.user_id);

        if (account_it == accounts_.end()) {
            throw std::logic_error("Order account not found");
        }

        if (
            record.remaining_reserved_cash_paise <= 0 ||
            account_it->second.get_reserved_cash() <
                record.remaining_reserved_cash_paise
        ) {
            throw std::logic_error("Invalid reserved cash");
        }
    } else {
        ShareReservationKey key{
            record.user_id,
            record.symbol
        };

        reservation_it = reserved_shares_.find(key);

        if (
            reservation_it == reserved_shares_.end() ||
            reservation_it->second < record.remaining_quantity
        ) {
            throw std::logic_error("Invalid share reservation");
        }
    }

    // Cancel the order in the order book.
    if (!book_it->second->cancel_order(order_id)) {
        return false;
    }

    // Release the remaining reservation.
    if (record.side == Side::Buy) {
        account_it->second.release_cash(
            record.remaining_reserved_cash_paise
        );
    } else {
        reservation_it->second -= record.remaining_quantity;

        if (reservation_it->second == 0) {
            reserved_shares_.erase(reservation_it);
        }
    }

    // Remove the outstanding order record.
    orders_.erase(record_it);

    return true;
}

std::vector<OpenOrder> TradingService::get_open_orders(
    const std::string& user_id
) const {
    std::vector<OpenOrder> result;

    for (const auto& [order_id, record] : orders_) {
        if (record.user_id != user_id) {
            continue;
        }

        auto book_it = order_books_.find(record.symbol);

        if (book_it == order_books_.end()) {
            continue;
        }

        auto status = book_it->second->get_order_status(order_id);

        if (!status.has_value()) {
            continue;
        }

        result.push_back({
            order_id,
            record.user_id,
            record.symbol,
            record.side,
            record.limit_price_paise,
            record.remaining_quantity,
            status.value()
        });
    }

    return result;
}
