#include "order_book.hpp"
#include "order_factory.hpp"

#include <iostream>

int main()
{
    // 1. Initialize the ID generator and factory.
    OrderIdGenerator generator;
    OrderFactory factory(generator);

    // 2. Create an order book.
    OrderBook book;

    // 3. Create a BUY order automatically.
    LimitOrder buy_order = factory.create_limit_order(
        "USER001",
        "RELIANCE",
        Side::Buy,
        150000,
        10
    );

    std::cout << "Generated Order ID: "
              << buy_order.order_id << '\n';

    // 4. Submit the order to the order book.
    auto trades = book.add_order(buy_order);

    // 5. Verify that the order was stored.
    if (book.get_best_bid() != 150000) {
        std::cout << "FAIL: Buy order was not stored.\n";
        return 1;
    }

    std::cout << "PASS: Order successfully submitted.\n";

    // 6. Cancel the order using its generated ID.
    bool cancelled = book.cancel_order(buy_order.order_id);

    if (!cancelled) {
        std::cout << "FAIL: Order cancellation failed.\n";
        return 1;
    }

    std::cout << "PASS: Order successfully cancelled.\n";

    // 7. Verify that the order book is empty.
    if (book.get_best_bid().has_value()) {
        std::cout << "FAIL: Order still exists in the book.\n";
        return 1;
    }

    std::cout << "PASS: Order book is empty.\n";
    std::cout << "\nALL INTEGRATION TESTS PASSED!\n";

    return 0;
}