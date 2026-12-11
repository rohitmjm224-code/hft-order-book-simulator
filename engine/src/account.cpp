#include "account.hpp"

#include <stdexcept>
#include <utility>
#include <limits>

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

    const std::int64_t max_cash =
        std::numeric_limits<std::int64_t>::max();

    if (amount_paise > max_cash - available_cash_paise_) {
        throw std::overflow_error("Available cash overflow");
    }

    reserved_cash_paise_ -= amount_paise;
    available_cash_paise_ += amount_paise;
}


void Account::settle_buy(
    std::int64_t execution_cost_paise,
    std::int64_t reservation_to_consume_paise
) {
    if (execution_cost_paise <= 0 ||
        reservation_to_consume_paise <= 0) {
        throw std::invalid_argument(
            "Settlement amounts must be positive"
        );
    }

    if (execution_cost_paise > reservation_to_consume_paise) {
        throw std::invalid_argument(
            "Execution cost cannot exceed reservation consumed"
        );
    }

    if (reservation_to_consume_paise > reserved_cash_paise_) {
        throw std::runtime_error(
            "Insufficient reserved cash for settlement"
        );
    }

    const std::int64_t refund =
        reservation_to_consume_paise - execution_cost_paise;

    const std::int64_t max_cash =
    std::numeric_limits<std::int64_t>::max();

    if (refund > max_cash - available_cash_paise_) {
        throw std::overflow_error("Available cash overflow");
    }

    // Consume the reservation and return any price improvement.
    reserved_cash_paise_ -= reservation_to_consume_paise;
    available_cash_paise_ += refund;
}


void Account::credit_cash(std::int64_t amount_paise)
{
    if (amount_paise <= 0) {
        throw std::invalid_argument(
            "Credit amount must be positive"
        );
    }

    const std::int64_t max_cash =
        std::numeric_limits<std::int64_t>::max();

    // Preserve the invariant that total cash fits in int64_t.
    if (amount_paise > max_cash - get_total_cash()) {
        throw std::overflow_error(
            "Account cash balance overflow"
        );
    }

    available_cash_paise_ += amount_paise;
}

