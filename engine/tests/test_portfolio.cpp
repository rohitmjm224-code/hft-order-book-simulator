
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

void test_large_number_partial_sale() {

    Portfolio portfolio("user1");

    // Buy 1 share at a very high price.
    portfolio.apply_trade(
        create_trade(
            1, "user1", "user2",
            "TEST", 3999999999LL, 1
        )
    );

    // Buy almost 4 billion additional shares at 1 paise each.
    portfolio.apply_trade(
        create_trade(
            2, "user1", "user2",
            "TEST", 1, 3999999999ULL
        )
    );

    // Total: 4 billion shares.
    // Total invested: 7,999,999,998 paise.

    // Sell 3,999,999,999 shares at 1 paise each.
    portfolio.apply_trade(
        create_trade(
            3, "user3", "user1",
            "TEST", 1, 3999999999ULL
        )
    );

    const Position* position =
        portfolio.get_position("TEST");

    assert(position != nullptr);

    assert(position->quantity == 1);

    // Remaining cost basis after proportional allocation.
    assert(position->invested_value_paise == 2);

    // Sale proceeds minus allocated cost basis.
    assert(position->realized_pnl_paise == -3999999997LL);

    std::cout << "PASS: Large-number partial sale\n";
}

void test_same_trade_id_different_symbols() {

    Portfolio portfolio("user1");

    // First trade: RELIANCE, trade ID 1.
    portfolio.apply_trade(
        create_trade(
            1, "user1", "user2",
            "RELIANCE", 10000, 10
        )
    );

    // Second trade: TCS, also trade ID 1.
    portfolio.apply_trade(
        create_trade(
            1, "user1", "user3",
            "TCS", 20000, 5
        )
    );

    const Position* reliance =
        portfolio.get_position("RELIANCE");

    const Position* tcs =
        portfolio.get_position("TCS");

    assert(reliance != nullptr);
    assert(tcs != nullptr);

    assert(reliance->quantity == 10);
    assert(tcs->quantity == 5);

    assert(reliance->invested_value_paise == 100000);
    assert(tcs->invested_value_paise == 100000);

    std::cout
        << "PASS: Same trade ID accepted for different symbols\n";
}

int main() {

    test_same_trade_id_different_symbols();
    test_large_number_partial_sale();

    test_buy_shares();
    test_weighted_average_price();
    test_sell_shares_and_realized_pnl();
    test_no_short_selling();
    test_duplicate_trade_rejection();

    std::cout << "\nAll portfolio tests passed!\n";

    return 0;
}
