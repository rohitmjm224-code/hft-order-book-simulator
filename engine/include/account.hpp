
#pragma once

#include <cstdint>
#include <string>

// Represents a user's virtual trading account.
class Account {

private:
    std::string user_id_;
    std::int64_t available_cash_paise_;
    std::int64_t reserved_cash_paise_ = 0;

public:
    explicit Account(std::string user_id);

    const std::string& get_user_id() const;

    std::int64_t get_available_cash() const;

    std::int64_t get_reserved_cash() const;

    std::int64_t get_total_cash() const;

    // Move available cash into reserved cash.
    void reserve_cash(std::int64_t amount_paise);

    // Return reserved cash to available cash.
    void release_cash(std::int64_t amount_paise);

    // Deduct an executed BUY cost and release unused reservation.
    void settle_buy(
        std::int64_t execution_cost_paise,
        std::int64_t reservation_to_consume_paise
    );

    // Add proceeds from an executed SELL trade.
    void credit_cash(std::int64_t amount_paise);
};
