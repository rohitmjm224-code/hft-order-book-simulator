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

    void reserve_cash(std::int64_t amount_paise);

    void release_cash(std::int64_t amount_paise);
};