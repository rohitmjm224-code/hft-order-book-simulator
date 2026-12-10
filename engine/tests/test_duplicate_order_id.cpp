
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

    // Duplicate active ID should be rejected.
    try {
        book.add_order(order2);

        std::cout << "FAIL: Duplicate active ID was accepted.\n";
        return 1;
    }
    catch (const std::invalid_argument&) {
        std::cout << "PASS: Duplicate active ID rejected.\n";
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

    // Its historical ID must still be reserved.
    try {
        book.add_order(order2);

        std::cout << "FAIL: Previously used ID was reused.\n";
        return 1;
    }
    catch (const std::invalid_argument&) {
        std::cout << "PASS: Previously used ID rejected after cancellation.\n";
    }

    // Verify the original cancellation status remains recorded.
    if (book.get_order_status(100) != OrderStatus::Cancelled) {
        std::cout << "FAIL: Historical cancellation status was lost.\n";
        return 1;
    }

    std::cout << "PASS: Historical cancellation status preserved.\n";

    std::cout << "\nALL DUPLICATE ID TESTS PASSED!\n";

    return 0;
}
