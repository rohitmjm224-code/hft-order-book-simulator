
#pragma once

#include "order_book.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>


// Represents a user's holding in one stock.
struct Position {

    std::string symbol;

    // Total shares currently owned.
    std::uint64_t quantity = 0;

    // Weighted average purchase price per share, in paise.
    std::int64_t average_price_paise = 0;

    // Total cost of currently held shares, in paise.
    std::int64_t invested_value_paise = 0;

    // Cumulative realized profit or loss, in paise.
    std::int64_t realized_pnl_paise = 0;
};


// Represents a user's complete stock portfolio.
class Portfolio {

private:

    std::string user_id_;

    // Maps stock symbols to their positions.
    std::unordered_map<std::string, Position> positions_;

    // Prevents the same executed trade from being applied twice.
    std::unordered_set<std::uint64_t> processed_trade_ids_;


public:

    // Create a portfolio for one user.
    explicit Portfolio(std::string user_id);

    // Retrieve the portfolio owner's ID.
    const std::string& get_user_id() const;

    // Retrieve a position for a stock.
    // Returns nullptr if the user does not own that stock.
    const Position* get_position(
        const std::string& symbol
    ) const;

    // Retrieve all stock positions.
    const std::unordered_map<std::string, Position>&
    get_all_positions() const;

    // Apply an executed trade to this user's portfolio.
    void apply_trade(const Trade& trade);

};
