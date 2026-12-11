
#include "portfolio.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>
#include <chrono>


Trade create_trade(
    std::uint64_t trade_id,
    const std::string& buyer,
    const std::string& seller,
    const std::string& symbol,
    std::int64_t price_paise,
    std::uint64_t quantity
) {
    return Trade{
        trade_id,
        1,
        2,
        buyer,
        seller,
        symbol,
        price_paise,
        quantity,
        std::chrono::system_clock::now()
    };
}


void test_buy_shares() {

    Portfolio portfolio("user1");

    Trade trade = create_trade(
        1, "user1", "user2", "RELIANCE", 10000, 10
    );

    portfolio.apply_trade(trade);

    const Position* position =
        portfolio.get_position("RELIANCE");

    assert(position != nullptr);
    assert(position->quantity == 10);
    assert(position->average_price_paise == 10000);
    assert(position->invested_value_paise == 100000);

    std::cout << "PASS: Buy shares\n";
}


void test_weighted_average_price() {

    Portfolio portfolio("user1");

    portfolio.apply_trade(
        create_trade(1, "user1", "user2", "RELIANCE", 10000, 10)
    );

    portfolio.apply_trade(
        create_trade(2, "user1", "user3", "RELIANCE", 12000, 10)
    );

    const Position* position =
        portfolio.get_position("RELIANCE");

    assert(position != nullptr);
    assert(position->quantity == 20);
    assert(position->invested_value_paise == 220000);
    assert(position->average_price_paise == 11000);

    std::cout << "PASS: Weighted average price\n";
}


void test_sell_shares_and_realized_pnl() {

    Portfolio portfolio("user1");

    portfolio.apply_trade(
        create_trade(1, "user1", "user2", "RELIANCE", 10000, 10)
    );

    portfolio.apply_trade(
        create_trade(2, "user1", "user2", "RELIANCE", 12000, 10)
    );

    portfolio.apply_trade(
        create_trade(3, "user3", "user1", "RELIANCE", 13000, 5)
    );

    const Position* position =
        portfolio.get_position("RELIANCE");

    assert(position != nullptr);
    assert(position->quantity == 15);
    assert(position->invested_value_paise == 165000);
    assert(position->average_price_paise == 11000);
    assert(position->realized_pnl_paise == 10000);

    std::cout << "PASS: Sell shares and realized P&L\n";
}


void test_no_short_selling() {

    Portfolio portfolio("user1");

    Trade sell_trade = create_trade(
        1, "user2", "user1", "RELIANCE", 12000, 5
    );

    bool exception_thrown = false;

    try {
        portfolio.apply_trade(sell_trade);
    }
    catch (const std::invalid_argument&) {
        exception_thrown = true;
    }

    assert(exception_thrown);
    assert(portfolio.get_position("RELIANCE") == nullptr);

    std::cout << "PASS: No short selling\n";
}


void test_duplicate_trade_rejection() {

    Portfolio portfolio("user1");

    Trade trade = create_trade(
        1, "user1", "user2", "RELIANCE", 10000, 10
    );

    portfolio.apply_trade(trade);

    bool exception_thrown = false;

    try {
        portfolio.apply_trade(trade);
    }
    catch (const std::invalid_argument&) {
        exception_thrown = true;
    }

    assert(exception_thrown);

    const Position* position =
        portfolio.get_position("RELIANCE");

    assert(position != nullptr);
    assert(position->quantity == 10);

    std::cout << "PASS: Duplicate trade rejection\n";
}


int main() {

    test_buy_shares();
    test_weighted_average_price();
    test_sell_shares_and_realized_pnl();
    test_no_short_selling();
    test_duplicate_trade_rejection();

    std::cout << "\nAll portfolio tests passed!\n";

    return 0;
}
