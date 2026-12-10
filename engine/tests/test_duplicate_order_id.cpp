#include "order_book.hpp"

#include <iostream>
#include <stdexcept>

int main()
{
    OrderBook book;

    LimitOrder order1(
        100, "USER001", "RELIANCE",
        Side::Buy, 150000, 10
    );

    LimitOrder order2(
        100, "USER002", "RELIANCE",
        Side::Buy, 140000, 5
    );

    // First order should be accepted.
    book.add_order(order1);

    std::cout << "PASS: First order accepted.\n";

    // Second order has the same ID.
    try {
        book.add_order(order2);

        std::cout << "FAIL: Duplicate ID was accepted.\n";
        return 1;
    }
    catch (const std::invalid_argument&) {
        std::cout << "PASS: Duplicate ID rejected.\n";
    }

    // Confirm the original order remains untouched.
    if (book.get_quantity_at_price(Side::Buy, 150000) != 10) {
        std::cout << "FAIL: Original order was changed.\n";
        return 1;
    }

    std::cout << "PASS: Original order remains intact.\n";

    // Cancel the original order.
    if (!book.cancel_order(100)) {
        std::cout << "FAIL: Original order cancellation failed.\n";
        return 1;
    }

    std::cout << "PASS: Original order cancelled.\n";

    // Reuse ID 100 after the original order is no longer active.
    book.add_order(order2);

    std::cout << "PASS: ID reused after cancellation.\n";

    std::cout << "\nALL DUPLICATE ID TESTS PASSED!\n";

    return 0;
}