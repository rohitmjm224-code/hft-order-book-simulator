#include "account.hpp"

#include <stdexcept>
#include <utility>

namespace {

constexpr std::int64_t INITIAL_CASH_PAISE = 10'000'000;

}

Account::Account(std::string user_id)
    : user_id_(std::move(user_id)),
      available_cash_paise_(INITIAL_CASH_PAISE)
{
    if (user_id_.empty()) {
        throw std::invalid_argument("User ID cannot be empty");
    }
}

const std::string& Account::get_user_id() const {
    return user_id_;
}

std::int64_t Account::get_available_cash() const {
    return available_cash_paise_;
}

std::int64_t Account::get_reserved_cash() const {
    return reserved_cash_paise_;
}

std::int64_t Account::get_total_cash() const {
    return available_cash_paise_ + reserved_cash_paise_;
}

void Account::reserve_cash(std::int64_t amount_paise) {

    if (amount_paise <= 0) {
        throw std::invalid_argument("Reservation amount must be positive");
    }

    if (amount_paise > available_cash_paise_) {
        throw std::runtime_error("Insufficient available cash");
    }

    available_cash_paise_ -= amount_paise;
    reserved_cash_paise_ += amount_paise;
}

void Account::release_cash(std::int64_t amount_paise) {

    if (amount_paise <= 0) {
        throw std::invalid_argument("Release amount must be positive");
    }

    if (amount_paise > reserved_cash_paise_) {
        throw std::runtime_error("Insufficient reserved cash");
    }

    reserved_cash_paise_ -= amount_paise;
    available_cash_paise_ += amount_paise;
}
