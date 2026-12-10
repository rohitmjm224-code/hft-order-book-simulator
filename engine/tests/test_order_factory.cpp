#include "order_factory.hpp"

#include <iostream>

int main()
{
    OrderIdGenerator generator;
    OrderFactory factory(generator);

    LimitOrder order1 = factory.create_limit_order(
        "USER001",
        "RELIANCE",
        Side::Buy,
        150000,
        10
    );

    LimitOrder order2 = factory.create_limit_order(
        "USER002",
        "TCS",
        Side::Sell,
        250000,
        5
    );

    std::cout << "Order 1 ID: " << order1.order_id << '\n';
    std::cout << "Order 2 ID: " << order2.order_id << '\n';

    if (order1.order_id != 1 || order2.order_id != 2) {
        std::cout << "FAIL: Incorrect order IDs.\n";
        return 1;
    }

    if (order1.user_id != "USER001" ||
        order1.symbol != "RELIANCE" ||
        order1.side != Side::Buy ||
        order1.price_paise != 150000 ||
        order1.quantity != 10) {
        std::cout << "FAIL: Order 1 data is incorrect.\n";
        return 1;
    }

    std::cout << "PASS: Order factory created valid orders.\n";

    return 0;
}