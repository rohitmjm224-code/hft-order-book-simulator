
#include "order_book.hpp"

#include <iostream>
#include <string>


int passed = 0;
int failed = 0;


void check(bool condition, const std::string& name) {

    if (condition) {

        std::cout << "[PASS] " << name << '\n';

        ++passed;

    }
    else {

        std::cout << "[FAIL] " << name << '\n';

        ++failed;

    }
}


int main() {


    // ======================================
    // TEST 1: EMPTY ORDER BOOK
    // ======================================

    OrderBook empty_book;

    check(
        !empty_book.get_best_bid().has_value(),
        "Empty book has no best bid"
    );

    check(
        !empty_book.get_best_ask().has_value(),
        "Empty book has no best ask"
    );


    // ======================================
    // TEST 2: BASIC BUY AND SELL STORAGE
    // ======================================

    OrderBook basic_book;

    basic_book.add_order(
        LimitOrder(1, "user1", "RELIANCE",
                   Side::Buy, 146000, 100)
    );

    basic_book.add_order(
        LimitOrder(2, "user2", "RELIANCE",
                   Side::Buy, 145000, 200)
    );

    basic_book.add_order(
        LimitOrder(3, "user3", "RELIANCE",
                   Side::Sell, 147000, 100)
    );

    check(
        basic_book.get_best_bid().value() == 146000,
        "Best bid is correct"
    );

    check(
        basic_book.get_best_ask().value() == 147000,
        "Best ask is correct"
    );

    check(
        basic_book.get_quantity_at_price(
            Side::Buy, 146000
        ) == 100,
        "Buy quantity is correct"
    );


    // ======================================
    // TEST 3: PRICE IMPROVEMENT
    // ======================================

    OrderBook improvement_book;

    improvement_book.add_order(
        LimitOrder(10, "seller", "RELIANCE",
                   Side::Sell, 146000, 100)
    );

    auto improvement_trades = improvement_book.add_order(
        LimitOrder(11, "buyer", "RELIANCE",
                   Side::Buy, 147000, 60)
    );


    check(
        improvement_trades.size() == 1,
        "Price improvement produces one trade"
    );

    check(
        improvement_trades[0].price_paise == 146000,
        "Trade executes at resting seller price"
    );

    check(
        improvement_trades[0].quantity == 60,
        "Correct quantity executed"
    );

    check(
        improvement_book.get_quantity_at_price(
            Side::Sell, 146000
        ) == 40,
        "Seller has 40 shares remaining"
    );


    // ======================================
    // TEST 4: COMPLETE EXECUTION
    // ======================================

    OrderBook complete_book;

    complete_book.add_order(
        LimitOrder(20, "seller", "RELIANCE",
                   Side::Sell, 146000, 50)
    );

    auto complete_trades = complete_book.add_order(
        LimitOrder(21, "buyer", "RELIANCE",
                   Side::Buy, 146000, 50)
    );


    check(
        complete_trades.size() == 1,
        "Complete execution produces one trade"
    );

    check(
        !complete_book.get_best_ask().has_value(),
        "Fully executed sell order is removed"
    );


    // ======================================
    // TEST 5: FIFO PRIORITY
    // ======================================

    OrderBook fifo_book;

    fifo_book.add_order(
        LimitOrder(30, "seller1", "RELIANCE",
                   Side::Sell, 146000, 100)
    );

    fifo_book.add_order(
        LimitOrder(31, "seller2", "RELIANCE",
                   Side::Sell, 146000, 100)
    );

    auto fifo_trades = fifo_book.add_order(
        LimitOrder(32, "buyer", "RELIANCE",
                   Side::Buy, 146000, 150)
    );


    check(
        fifo_trades.size() == 2,
        "FIFO order produces two trade records"
    );

    check(
        fifo_trades[0].sell_order_id == 30,
        "First seller receives execution priority"
    );

    check(
        fifo_trades[1].sell_order_id == 31,
        "Second seller executes after first seller"
    );

    check(
        fifo_book.get_quantity_at_price(
            Side::Sell, 146000
        ) == 50,
        "FIFO matching leaves 50 shares"
    );


    // ======================================
    // TEST 6: MULTIPLE PRICE LEVELS
    // ======================================

    OrderBook levels_book;

    levels_book.add_order(
        LimitOrder(40, "seller1", "RELIANCE",
                   Side::Sell, 146000, 50)
    );

    levels_book.add_order(
        LimitOrder(41, "seller2", "RELIANCE",
                   Side::Sell, 147000, 50)
    );

    auto levels_trades = levels_book.add_order(
        LimitOrder(42, "buyer", "RELIANCE",
                   Side::Buy, 148000, 80)
    );


    check(
        levels_trades.size() == 2,
        "Order matches across two price levels"
    );

    check(
        levels_trades[0].price_paise == 146000,
        "Best ask executes first"
    );

    check(
        levels_trades[1].price_paise == 147000,
        "Second price level executes next"
    );

    check(
        levels_book.get_quantity_at_price(
            Side::Sell, 147000
        ) == 20,
        "Remaining quantity at second level is 20"
    );


    // ======================================
    // TEST 7: SELL ORDER MATCHING
    // ======================================

    OrderBook sell_book;

    sell_book.add_order(
        LimitOrder(50, "buyer", "RELIANCE",
                   Side::Buy, 146000, 100)
    );

    auto sell_trades = sell_book.add_order(
        LimitOrder(51, "seller", "RELIANCE",
                   Side::Sell, 145000, 30)
    );


    check(
        sell_trades.size() == 1,
        "Incoming sell order matches existing buy order"
    );

    check(
        sell_trades[0].price_paise == 146000,
        "Sell executes at resting buyer price"
    );

    check(
        sell_book.get_quantity_at_price(
            Side::Buy, 146000
        ) == 70,
        "Buyer has 70 shares remaining"
    );


    // ======================================
    // TEST 8: NON-MARKETABLE ORDER
    // ======================================

    OrderBook waiting_book;

    waiting_book.add_order(
        LimitOrder(60, "seller", "RELIANCE",
                   Side::Sell, 146000, 100)
    );

    auto waiting_trades = waiting_book.add_order(
        LimitOrder(61, "buyer", "RELIANCE",
                   Side::Buy, 145000, 100)
    );


    check(
        waiting_trades.empty(),
        "Non-marketable order does not execute"
    );

    check(
        waiting_book.get_best_bid().value() == 145000,
        "Non-marketable buy order rests in book"
    );


    // ======================================
    // TEST 9: SYMBOL VALIDATION
    // ======================================

    bool symbol_rejected = false;

    try {

        waiting_book.add_order(
            LimitOrder(62, "another_user", "TCS",
                       Side::Buy, 140000, 100)
        );

    }
    catch (const std::invalid_argument&) {

        symbol_rejected = true;

    }


    check(
        symbol_rejected,
        "Different stock symbol is rejected"
    );


    // ======================================
    // TEST 10: CANCEL BUY ORDER
    // ======================================

    OrderBook cancel_buy_book;

    cancel_buy_book.add_order(
        LimitOrder(70, "buyer", "RELIANCE",
                   Side::Buy, 146000, 100)
    );

    bool buy_cancelled = cancel_buy_book.cancel_order(70);

    check(
        buy_cancelled,
        "Existing buy order is cancelled successfully"
    );

    check(
        !cancel_buy_book.get_best_bid().has_value(),
        "Cancelled buy order is removed from book"
    );


    // ======================================
    // TEST 11: CANCEL SELL ORDER
    // ======================================

    OrderBook cancel_sell_book;

    cancel_sell_book.add_order(
        LimitOrder(71, "seller", "RELIANCE",
                   Side::Sell, 147000, 100)
    );

    bool sell_cancelled = cancel_sell_book.cancel_order(71);

    check(
        sell_cancelled,
        "Existing sell order is cancelled successfully"
    );

    check(
        !cancel_sell_book.get_best_ask().has_value(),
        "Cancelled sell order is removed from book"
    );


    // ======================================
    // TEST 12: CANCEL PARTIALLY FILLED ORDER
    // ======================================

    OrderBook partial_cancel_book;

    // Add a sell order for 100 shares.
    partial_cancel_book.add_order(
        LimitOrder(72, "seller", "RELIANCE",
                   Side::Sell, 146000, 100)
    );

    // Buy 40 shares, leaving 60 shares in the book.
    partial_cancel_book.add_order(
        LimitOrder(73, "buyer", "RELIANCE",
                   Side::Buy, 146000, 40)
    );

    check(
        partial_cancel_book.get_quantity_at_price(
            Side::Sell, 146000
        ) == 60,
        "Partial execution leaves 60 shares"
    );

    bool partial_cancelled =
        partial_cancel_book.cancel_order(72);

    check(
        partial_cancelled,
        "Partially filled order can be cancelled"
    );

    check(
        partial_cancel_book.get_quantity_at_price(
            Side::Sell, 146000
        ) == 0,
        "Cancellation removes remaining 60 shares"
    );

    check(
        !partial_cancel_book.get_best_ask().has_value(),
        "Partially filled cancelled order is removed"
    );


    // ======================================
    // TEST 13: CANCEL NON-EXISTING ORDER
    // ======================================

    OrderBook missing_cancel_book;

    missing_cancel_book.add_order(
        LimitOrder(74, "buyer", "RELIANCE",
                   Side::Buy, 145000, 100)
    );

    bool missing_cancelled =
        missing_cancel_book.cancel_order(999);

    check(
        !missing_cancelled,
        "Non-existing order cancellation returns false"
    );

    check(
        missing_cancel_book.get_quantity_at_price(
            Side::Buy, 145000
        ) == 100,
        "Non-existing cancellation does not affect other orders"
    );


    // ======================================
    // TEST 14: CANCEL ONE ORDER AT SHARED PRICE
    // ======================================

    OrderBook shared_price_book;

    shared_price_book.add_order(
        LimitOrder(75, "buyer1", "RELIANCE",
                   Side::Buy, 146000, 100)
    );

    shared_price_book.add_order(
        LimitOrder(76, "buyer2", "RELIANCE",
                   Side::Buy, 146000, 200)
    );

    bool shared_cancelled =
        shared_price_book.cancel_order(75);

    check(
        shared_cancelled,
        "Order at shared price level is cancelled"
    );

    check(
        shared_price_book.get_quantity_at_price(
            Side::Buy, 146000
        ) == 200,
        "Other orders at the same price remain untouched"
    );



    // ======================================
    // FINAL TEST SUMMARY
    // ======================================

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
