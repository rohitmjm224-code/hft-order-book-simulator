
#include "order_book.hpp"

#include <iostream>
#include <string>


// Simple testing function.
int passed = 0;
int failed = 0;

void check(bool condition, const std::string& test_name) {

    if (condition) {
        std::cout << "[PASS] " << test_name << '\n';
        ++passed;
    }
    else {
        std::cout << "[FAIL] " << test_name << '\n';
        ++failed;
    }
}


int main() {

    OrderBook book;

    // ==================================
    // TEST 1: Empty order book
    // ==================================

    check(
        !book.get_best_bid().has_value(),
        "Empty book has no best bid"
    );

    check(
        !book.get_best_ask().has_value(),
        "Empty book has no best ask"
    );


    // ==================================
    // TEST 2: Add BUY orders
    // ==================================

    book.add_order(
        LimitOrder(1, "user1", "RELIANCE",
                   Side::Buy, 146000, 100)
    );

    book.add_order(
        LimitOrder(2, "user2", "RELIANCE",
                   Side::Buy, 145000, 200)
    );

    book.add_order(
        LimitOrder(3, "user3", "RELIANCE",
                   Side::Buy, 146000, 50)
    );

    check(
        book.get_best_bid().has_value(),
        "Buy orders are stored successfully"
    );


    // ==================================
    // TEST 3: Add SELL orders
    // ==================================

    book.add_order(
        LimitOrder(4, "user4", "RELIANCE",
                   Side::Sell, 147000, 100)
    );

    book.add_order(
        LimitOrder(5, "user5", "RELIANCE",
                   Side::Sell, 148000, 150)
    );

    check(
        book.get_best_ask().has_value(),
        "Sell orders are stored successfully"
    );


    // ==================================
    // TEST 4: Best bid
    // ==================================

    check(
        book.get_best_bid().value() == 146000,
        "Best bid is the highest buying price"
    );


    // ==================================
    // TEST 5: Best ask
    // ==================================

    check(
        book.get_best_ask().value() == 147000,
        "Best ask is the lowest selling price"
    );


    // ==================================
    // TEST 6: Quantity at a price
    // ==================================

    check(
        book.get_quantity_at_price(Side::Buy, 146000) == 150,
        "Buy quantity at 146000 paise is 150"
    );

    check(
        book.get_quantity_at_price(Side::Sell, 147000) == 100,
        "Sell quantity at 147000 paise is 100"
    );

    check(
        book.get_quantity_at_price(Side::Buy, 140000) == 0,
        "Non-existing price level returns zero"
    );


    // ==================================
    // FINAL TEST SUMMARY
    // ==================================

    std::cout << "\n============================\n";
    std::cout << "       TEST SUMMARY\n";
    std::cout << "============================\n";

    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    std::cout << "============================\n";

    if (failed == 0) {
        std::cout << "ALL TESTS PASSED!\n";
    }
    else {
        std::cout << "SOME TESTS FAILED!\n";
    }

    return failed == 0 ? 0 : 1;
}
