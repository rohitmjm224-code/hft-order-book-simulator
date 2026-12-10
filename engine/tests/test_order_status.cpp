
#include "order_book.hpp"

#include <iostream>
#include <stdexcept>

int passed = 0;
int failed = 0;

void check(bool condition, const char* description)
{
    if (condition) {
        std::cout << "[PASS] " << description << '\n';
        ++passed;
    }
    else {
        std::cout << "[FAIL] " << description << '\n';
        ++failed;
    }
}

int main()
{
    // ======================================
    // TEST 1: NEW ORDER BECOMES OPEN
    // ======================================

    OrderBook open_book;

    LimitOrder open_order(
        101, "USER001", "RELIANCE",
        Side::Buy, 90000, 10
    );

    open_book.add_order(open_order);

    check(
        open_book.get_order_status(101) == OrderStatus::Open,
        "Unmatched order receives OPEN status"
    );


    // ======================================
    // TEST 2: PARTIALLY FILLED ORDER
    // ======================================

    OrderBook partial_book;

    LimitOrder sell_order(
        201, "SELLER", "TCS",
        Side::Sell, 100000, 4
    );

    LimitOrder buy_order(
        202, "BUYER", "TCS",
        Side::Buy, 100000, 10
    );

    partial_book.add_order(sell_order);

    auto partial_trades = partial_book.add_order(buy_order);

    check(
        partial_trades.size() == 1,
        "Partial execution produces one trade"
    );

    check(
        partial_book.get_order_status(202) ==
            OrderStatus::PartiallyFilled,
        "Incoming order receives PARTIALLY_FILLED status"
    );

    check(
        partial_book.get_order_status(201) ==
            OrderStatus::Filled,
        "Completely executed resting order receives FILLED status"
    );


    // ======================================
    // TEST 3: FULLY FILLED INCOMING ORDER
    // ======================================

    OrderBook filled_book;

    LimitOrder resting_sell(
        301, "SELLER", "INFY",
        Side::Sell, 150000, 5
    );

    LimitOrder incoming_buy(
        302, "BUYER", "INFY",
        Side::Buy, 150000, 5
    );

    filled_book.add_order(resting_sell);
    filled_book.add_order(incoming_buy);

    check(
        filled_book.get_order_status(302) == OrderStatus::Filled,
        "Completely executed incoming order receives FILLED status"
    );


    // ======================================
    // TEST 4: CANCELLED ORDER
    // ======================================

    OrderBook cancel_book;

    LimitOrder cancel_order(
        401, "USER004", "WIPRO",
        Side::Buy, 50000, 20
    );

    cancel_book.add_order(cancel_order);

    check(
        cancel_book.cancel_order(401),
        "Active order is cancelled successfully"
    );

    check(
        cancel_book.get_order_status(401) ==
            OrderStatus::Cancelled,
        "Cancelled order receives CANCELLED status"
    );


    // ======================================
    // TEST 5: UNKNOWN ORDER ID
    // ======================================

    check(
        !cancel_book.get_order_status(999).has_value(),
        "Unknown order ID returns no status"
    );


    // ======================================
    // TEST 6: DUPLICATE HISTORICAL ID
    // ======================================

    bool duplicate_rejected = false;

    try {
        LimitOrder reused_order(
            401, "USER004", "WIPRO",
            Side::Buy, 50000, 10
        );

        cancel_book.add_order(reused_order);
    }
    catch (const std::invalid_argument&) {
        duplicate_rejected = true;
    }

    check(
        duplicate_rejected,
        "Previously used order ID cannot be reused"
    );


    // ======================================
    // TEST SUMMARY
    // ======================================

    std::cout << "\n============================\n";
    std::cout << "   ORDER STATUS TEST SUMMARY\n";
    std::cout << "============================\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';
    std::cout << "============================\n";

    if (failed == 0) {
        std::cout << "ALL ORDER STATUS TESTS PASSED!\n";
        return 0;
    }

    std::cout << "SOME TESTS FAILED!\n";
    return 1;
}
