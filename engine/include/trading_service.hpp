
#pragma once

#include "account.hpp"
#include "order_book.hpp"
#include "order_factory.hpp"
#include "order_id_generator.hpp"
#include "portfolio.hpp"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <optional>
#include <vector>

struct OpenOrder {
    std::uint64_t order_id;
    std::string user_id;
    std::string symbol;
    Side side;
    std::int64_t price_paise;
    std::uint64_t remaining_quantity;
    OrderStatus status;
};

class TradingService {
private:


    // Stores the details and reservation associated with an order.
    struct OrderRecord {
    std::string user_id;
    std::string symbol;
    Side side;
    std::int64_t limit_price_paise;
    std::uint64_t remaining_quantity;
    std::int64_t remaining_reserved_cash_paise = 0;
    };

    // Tracks shares reserved by a user's open sell orders.
    struct ShareReservationKey {
        std::string user_id;
        std::string symbol;

        bool operator==(const ShareReservationKey&) const = default;
    };

    struct ShareReservationKeyHash {
        std::size_t operator()(
            const ShareReservationKey& key
        ) const noexcept {
            const std::size_t user_hash =
                std::hash<std::string>{}(key.user_id);

            const std::size_t symbol_hash =
                std::hash<std::string>{}(key.symbol);

            return user_hash ^
                (symbol_hash + 0x9e3779b9U +
                 (user_hash << 6) + (user_hash >> 2));
        }
    };


    // Generates unique order IDs across the service.
    OrderIdGenerator order_id_generator_;

    // Creates orders using the shared ID generator.
    OrderFactory order_factory_;

    // Stores one account per user.
    std::unordered_map<std::string, Account> accounts_;

    // Stores one portfolio per user.
    std::unordered_map<std::string, Portfolio> portfolios_;

    // Stores one order book per stock symbol.
    std::unordered_map<std::string, std::unique_ptr<OrderBook>>
        order_books_;

    
    // Tracks every outstanding order by its unique order ID.
    std::unordered_map<std::uint64_t, OrderRecord> orders_;

    // Tracks total shares reserved for each user and symbol.
    std::unordered_map<
        ShareReservationKey,
        std::uint64_t,
        ShareReservationKeyHash
    > reserved_shares_;


public:

    // Initialize the trading service.
    TradingService();

    // Register a new user with an initial virtual cash balance.
    void register_user(const std::string& user_id);

    // Register a stock symbol and create its order book.
    void register_symbol(const std::string& symbol);

    // Retrieve a user's account.
    const Account& get_account(const std::string& user_id) const;

    // Retrieve a user's portfolio.
    const Portfolio& get_portfolio(const std::string& user_id) const;

    // Check whether a user is registered.
    bool has_user(const std::string& user_id) const;

    // Check whether a stock symbol is registered.
    bool has_symbol(const std::string& symbol) const;

    // Allocate an initial holding by purchasing it with virtual cash.
    void seed_inventory(
        const std::string& user_id,
        const std::string& symbol,
        std::int64_t price_paise,
        std::uint64_t quantity
    );

    // Submit a BUY or SELL limit order.
    // Returns the generated order ID.
    std::uint64_t submit_limit_order(
        const std::string& user_id,
        const std::string& symbol,
        Side side,
        std::int64_t price_paise,
        std::uint64_t quantity
    );

    std::vector<PriceLevel> get_market_depth(
        const std::string& symbol,
        Side side
    ) const;

    std::vector<Trade> get_trade_history(
        const std::string& symbol
    ) const;

    std::optional<OrderStatus> get_order_status(
        std::uint64_t order_id
    ) const;

    std::vector<OpenOrder> get_open_orders(
    const std::string& user_id
    ) const;

    // Cancel an outstanding order and release its remaining reservations.
    bool cancel_order(
    std::uint64_t order_id,
    const std::string& user_id
    );
};
