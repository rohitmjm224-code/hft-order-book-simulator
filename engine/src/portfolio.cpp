
#include "portfolio.hpp"

#include <limits>
#include <stdexcept>
#include <utility>

namespace {

std::uint64_t multiply_divide_floor(
    std::uint64_t a,
    std::uint64_t b,
    std::uint64_t denominator
) {
    if (denominator == 0 || a >= denominator) {
        throw std::invalid_argument(
            "Invalid multiply-divide arguments"
        );
    }

    std::uint64_t quotient = 0;
    std::uint64_t remainder = 0;

    // Process b one bit at a time, from most significant to least.
    for (int bit = 63; bit >= 0; --bit) {

        quotient *= 2;

        // Double the current remainder.
        // Safe here because denominator is bounded by INT64_MAX.
        std::uint64_t carry = 0;
        remainder *= 2;

        if (remainder >= denominator) {
            remainder -= denominator;
            ++carry;
        }

        // Add a if the current bit of b is 1.
        if ((b >> bit) & 1ULL) {
            remainder += a;

            if (remainder >= denominator) {
                remainder -= denominator;
                ++carry;
            }
        }

        quotient += carry;
    }

    return quotient;
}

} // namespace


Portfolio::Portfolio(std::string user_id)
    : user_id_(std::move(user_id)) {

    if (user_id_.empty()) {
        throw std::invalid_argument(
            "Portfolio user ID cannot be empty"
        );
    }
}


const std::string& Portfolio::get_user_id() const {
    return user_id_;
}


const Position* Portfolio::get_position(
    const std::string& symbol
) const {

    auto it = positions_.find(symbol);

    if (it == positions_.end()) {
        return nullptr;
    }

    return &it->second;
}


const std::unordered_map<std::string, Position>&
Portfolio::get_all_positions() const {
    return positions_;
}


void Portfolio::add_initial_position(
    const std::string& symbol,
    std::uint64_t quantity,
    std::int64_t price_paise
) {
    if (symbol.empty() || quantity == 0 || price_paise <= 0) {
        throw std::invalid_argument("Invalid initial position");
    }

    const auto max_value = static_cast<std::uint64_t>(
        std::numeric_limits<std::int64_t>::max()
    );

    if (quantity > max_value ||
        quantity > max_value / static_cast<std::uint64_t>(price_paise)) {
        throw std::overflow_error("Initial position value overflow");
    }

    if (positions_.find(symbol) != positions_.end()) {
        throw std::invalid_argument(
            "Initial position already exists for this symbol"
        );
    }

    const std::int64_t invested =
        price_paise * static_cast<std::int64_t>(quantity);

    Position position;
    position.symbol = symbol;
    position.quantity = quantity;
    position.invested_value_paise = invested;
    position.average_price_paise =
        invested / static_cast<std::int64_t>(quantity);

    positions_.emplace(symbol, std::move(position));
}


void Portfolio::apply_trade(const Trade& trade) {

    // Validate trade information.
    if (trade.trade_id == 0 ||
        trade.symbol.empty() ||
        trade.price_paise <= 0 ||
        trade.quantity == 0 ||
        trade.quantity >
            static_cast<std::uint64_t>(
                std::numeric_limits<std::int64_t>::max()
            )) {

        throw std::invalid_argument(
            "Invalid trade information"
        );
    }

    // Identify this portfolio's role in the trade.
    const bool is_buyer =
        trade.buyer_user_id == user_id_;

    const bool is_seller =
        trade.seller_user_id == user_id_;

    if (is_buyer == is_seller) {
        throw std::invalid_argument(
            "Trade must involve this user exactly once"
        );
    }

    // Identify a trade using its symbol and trade ID.
    const ProcessedTradeKey trade_key{
        trade.symbol,
        trade.trade_id
    };

    // Reject a trade that has already been processed.
    if (processed_trade_ids_.count(trade_key) > 0) {
        throw std::invalid_argument(
            "Trade has already been processed"
        );
    }

    const std::int64_t max_value =
        std::numeric_limits<std::int64_t>::max();

    const std::int64_t min_value =
        std::numeric_limits<std::int64_t>::min();

    const std::uint64_t quantity = trade.quantity;

    // Check the total execution value.
    if (quantity >
        static_cast<std::uint64_t>(
            max_value / trade.price_paise
        )) {

        throw std::overflow_error(
            "Trade value overflow"
        );
    }

    const std::int64_t trade_value =
        trade.price_paise *
        static_cast<std::int64_t>(quantity);

    auto it = positions_.find(trade.symbol);

    if (is_buyer) {

        const std::uint64_t current_quantity =
            (it == positions_.end())
                ? 0
                : it->second.quantity;

        const std::int64_t current_invested =
            (it == positions_.end())
                ? 0
                : it->second.invested_value_paise;

        // Check quantity overflow.
        if (quantity >
            std::numeric_limits<std::uint64_t>::max()
                - current_quantity) {

            throw std::overflow_error(
                "Portfolio quantity overflow"
            );
        }

        // Check invested value overflow.
        if (trade_value > max_value - current_invested) {
            throw std::overflow_error(
                "Portfolio invested value overflow"
            );
        }

        const std::uint64_t new_quantity =
            current_quantity + quantity;

        const std::int64_t new_invested =
            current_invested + trade_value;

        // Create or update the position.
        if (it == positions_.end()) {

            Position new_position;

            new_position.symbol = trade.symbol;
            new_position.quantity = new_quantity;
            new_position.invested_value_paise = new_invested;

            new_position.average_price_paise =
                new_invested /
                static_cast<std::int64_t>(new_quantity);

            positions_.emplace(
                trade.symbol,
                std::move(new_position)
            );
        }
        else {

            Position& position = it->second;

            position.quantity = new_quantity;
            position.invested_value_paise = new_invested;

            position.average_price_paise =
                new_invested /
                static_cast<std::int64_t>(new_quantity);
        }
    }

    else {

        // Seller must own enough shares.
        if (it == positions_.end() ||
            it->second.quantity < quantity) {

            throw std::invalid_argument(
                "Insufficient shares: short selling is not allowed"
            );
        }

        Position& position = it->second;


        // Allocate the existing cost basis proportionally.
        const std::uint64_t old_quantity =
            position.quantity;

        const std::int64_t old_invested =
            position.invested_value_paise;

        std::int64_t cost_basis = old_invested;

        if (quantity < old_quantity) {

            const std::uint64_t denominator =
                old_quantity;

            const std::uint64_t quotient =
                static_cast<std::uint64_t>(old_invested) /
                denominator;

            const std::uint64_t remainder =
                static_cast<std::uint64_t>(old_invested) %
                denominator;

            const std::uint64_t whole_cost =
                quotient * quantity;

            const std::uint64_t fractional_cost =
                multiply_divide_floor(
                    remainder,
                    quantity,
                    denominator
                );

            cost_basis = static_cast<std::int64_t>(
                whole_cost + fractional_cost
            );
        }


        // Calculate realized profit or loss.
        const std::int64_t realized_pnl =
            trade_value - cost_basis;

        if ((realized_pnl > 0 &&
             position.realized_pnl_paise >
                 max_value - realized_pnl) ||
            (realized_pnl < 0 &&
             position.realized_pnl_paise <
                 min_value - realized_pnl)) {

            throw std::overflow_error(
                "Cumulative realized P&L overflow"
            );
        }

        position.quantity -= quantity;
        position.invested_value_paise -= cost_basis;
        position.realized_pnl_paise += realized_pnl;

        // Remove the position when all shares are sold.
        if (position.quantity == 0) {
            positions_.erase(it);
        }
        else {
            position.average_price_paise =
                position.invested_value_paise /
                static_cast<std::int64_t>(position.quantity);
        }
    }

    // Record the trade only after the portfolio update succeeds.
    processed_trade_ids_.insert(trade_key);
}
