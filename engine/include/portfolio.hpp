
#pragma once

#include "order_book.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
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

// Identifies a processed trade uniquely within a stock symbol.
struct ProcessedTradeKey {
    std::string symbol;
    std::uint64_t trade_id;

    bool operator==(const ProcessedTradeKey&) const = default;
};

// Hash function for ProcessedTradeKey.
struct ProcessedTradeKeyHash {
    std::size_t operator()(
        const ProcessedTradeKey& key
    ) const noexcept {
        const std::size_t symbol_hash =
            std::hash<std::string>{}(key.symbol);

        const std::size_t id_hash =
            std::hash<std::uint64_t>{}(key.trade_id);

        return symbol_hash ^
            (id_hash + 0x9e3779b9U +
             (symbol_hash << 6) + (symbol_hash >> 2));
    }
};

// Represents a user's complete stock portfolio.
class Portfolio {
private:
    std::string user_id_;

    // Maps stock symbols to their positions.
    std::unordered_map<std::string, Position> positions_;

    // Prevents the same trade from being processed twice.
    std::unordered_set<
        ProcessedTradeKey,
        ProcessedTradeKeyHash
    > processed_trade_ids_;

public:
    // Creates a portfolio for one user.
    explicit Portfolio(std::string user_id);

    // Returns the portfolio owner's ID.
    const std::string& get_user_id() const;

    // Returns a position, or nullptr if no position exists.
    const Position* get_position(
        const std::string& symbol
    ) const;

    // Returns all stock positions.
    const std::unordered_map<std::string, Position>&
    get_all_positions() const;

    // Adds an initial holding purchased with virtual cash.
    void add_initial_position(
        const std::string& symbol,
        std::uint64_t quantity,
        std::int64_t price_paise
    );

    // Applies an executed trade to this user's portfolio.
    void apply_trade(const Trade& trade);
};
