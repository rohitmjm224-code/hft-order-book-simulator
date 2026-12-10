
#include "order.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

int main() {

    // Test 1: Create a valid BUY order.
    LimitOrder order(
        1001,
        "user_01",
        "RELIANCE",
        Side::Buy,
        145000,
        10
    );

    assert(order.order_id == 1001);
    assert(order.user_id == "user_01");
    assert(order.symbol == "RELIANCE");
    assert(order.side == Side::Buy);
    assert(order.price_paise == 145000);
    assert(order.quantity == 10);
    assert(order.remaining_quantity == 10);

    std::cout << "Test 1 passed: Valid order created.\n";


    // Test 2: Negative price must be rejected.
    bool invalid_price_rejected = false;

    try {
        LimitOrder invalid_order(
            1002,
            "user_02",
            "RELIANCE",
            Side::Buy,
            -100,
            10
        );
    }
    catch (const std::invalid_argument&) {
        invalid_price_rejected = true;
    }

    assert(invalid_price_rejected);

    std::cout << "Test 2 passed: Invalid price rejected.\n";


    // Test 3: Zero quantity must be rejected.
    bool zero_quantity_rejected = false;

    try {
        LimitOrder invalid_order(
            1003,
            "user_03",
            "RELIANCE",
            Side::Sell,
            145000,
            0
        );
    }
    catch (const std::invalid_argument&) {
        zero_quantity_rejected = true;
    }

    assert(zero_quantity_rejected);

    std::cout << "Test 3 passed: Zero quantity rejected.\n";


    std::cout << "\nAll tests passed successfully!\n";

    return 0;
}
