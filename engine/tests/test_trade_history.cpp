
#include "order_book.hpp"

#include <cassert>
#include <iostream>

int main() {

    OrderBook book;

    // Initially, trade history must be empty.
    assert(book.get_trade_history().empty());

    // Add two SELL orders at different prices.
    book.add_order(
        LimitOrder(1, "seller_1", "RELIANCE", Side::Sell, 10000, 100)
    );

    book.add_order(
        LimitOrder(2, "seller_2", "RELIANCE", Side::Sell, 10100, 100)
    );

    // Submit a BUY order that matches both SELL orders.
    auto executed_trades = book.add_order(
        LimitOrder(3, "buyer_1", "RELIANCE", Side::Buy, 10200, 150)
    );

    // Verify that two trades were executed.
    assert(executed_trades.size() == 2);

    // Verify that both trades were saved in history.
    auto history = book.get_trade_history();

    assert(history.size() == 2);

    // Verify sequential trade IDs.
    assert(history[0].trade_id == 1);
    assert(history[1].trade_id == 2);

    // Verify first trade details.
    assert(history[0].buy_order_id == 3);
    assert(history[0].sell_order_id == 1);
    assert(history[0].price_paise == 10000);
    assert(history[0].quantity == 100);

    // Verify second trade details.
    assert(history[1].buy_order_id == 3);
    assert(history[1].sell_order_id == 2);
    assert(history[1].price_paise == 10100);
    assert(history[1].quantity == 50);

    // Verify trade history by incoming BUY order ID.
    auto buyer_trades = book.get_trade_history_by_order_id(3);

    assert(buyer_trades.size() == 2);

    // Verify trade history by first SELL order ID.
    auto seller_trades = book.get_trade_history_by_order_id(1);

    assert(seller_trades.size() == 1);
    assert(seller_trades[0].trade_id == 1);

    // Unknown order ID should return an empty result.
    auto unknown_trades = book.get_trade_history_by_order_id(999);

    assert(unknown_trades.empty());

    std::cout << "All trade history tests passed!\n";

    return 0;
}
