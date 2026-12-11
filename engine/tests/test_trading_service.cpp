#include "trading_service.hpp"

#include <cassert>
#include <iostream>
#include <stdexcept>

int main()
{
    TradingService service;

    // Register users and stock.
    service.register_user("user_001");
    service.register_user("user_002");
    service.register_user("user_003");
    service.register_symbol("RELIANCE");

    assert(service.has_user("user_001"));
    assert(service.has_symbol("RELIANCE"));

    // Registration validation.
    bool empty_user_rejected = false;
    try {
        service.register_user("");
    }
    catch (const std::invalid_argument&) {
        empty_user_rejected = true;
    }
    assert(empty_user_rejected);

    bool duplicate_user_rejected = false;
    try {
        service.register_user("user_001");
    }
    catch (const std::invalid_argument&) {
        duplicate_user_rejected = true;
    }
    assert(duplicate_user_rejected);

    bool empty_symbol_rejected = false;
    try {
        service.register_symbol("");
    }
    catch (const std::invalid_argument&) {
        empty_symbol_rejected = true;
    }
    assert(empty_symbol_rejected);

    bool duplicate_symbol_rejected = false;
    try {
        service.register_symbol("RELIANCE");
    }
    catch (const std::invalid_argument&) {
        duplicate_symbol_rejected = true;
    }
    assert(duplicate_symbol_rejected);

    assert(service.get_account("user_001").get_available_cash()
           == 10'000'000);

    assert(service.get_portfolio("user_001").get_user_id()
           == "user_001");

    bool unknown_user_rejected = false;
    try {
        service.get_account("unknown_user");
    }
    catch (const std::out_of_range&) {
        unknown_user_rejected = true;
    }
    assert(unknown_user_rejected);

    std::cout << "PASS: Registration and retrieval tests\n";

    // Give user_002 10 shares at ₹90 per share.
    // 10 shares * 9,000 paise = 90,000 paise.
    service.seed_inventory(
        "user_002",
        "RELIANCE",
        9'000,
        10
    );

    assert(service.get_account("user_002").get_available_cash()
           == 9'910'000);

    const Position* initial_position =
        service.get_portfolio("user_002")
            .get_position("RELIANCE");

    assert(initial_position != nullptr);
    assert(initial_position->quantity == 10);
    assert(initial_position->average_price_paise == 9'000);

    std::cout << "PASS: Initial inventory allocation\n";

    // Test 1: BUY matches SELL.
    const auto sell_order_id = service.submit_limit_order(
        "user_002",
        "RELIANCE",
        Side::Sell,
        9'000,
        10
    );

    assert(sell_order_id != 0);

    const auto buy_order_id = service.submit_limit_order(
        "user_001",
        "RELIANCE",
        Side::Buy,
        10'000,
        10
    );

    assert(buy_order_id != 0);

    // Execution price is the resting seller's price: 9,000 paise.
    const Account& buyer_account =
        service.get_account("user_001");

    const Account& seller_account =
        service.get_account("user_002");

    assert(buyer_account.get_available_cash() == 9'910'000);
    assert(buyer_account.get_reserved_cash() == 0);

    // Seller paid 90,000 paise for inventory and received 90,000 paise.
    assert(seller_account.get_available_cash() == 10'000'000);

    const Position* buyer_position =
        service.get_portfolio("user_001")
            .get_position("RELIANCE");

    assert(buyer_position != nullptr);
    assert(buyer_position->quantity == 10);
    assert(buyer_position->average_price_paise == 9'000);

    const Position* seller_position =
        service.get_portfolio("user_002")
            .get_position("RELIANCE");

    assert(seller_position == nullptr);

    std::cout << "PASS: BUY matching, settlement and price improvement\n";

    // Test 2: User_003 buys 5 shares from user_001.
    service.submit_limit_order(
        "user_003",
        "RELIANCE",
        Side::Buy,
        12'000,
        5
    );

    service.submit_limit_order(
        "user_001",
        "RELIANCE",
        Side::Sell,
        12'000,
        5
    );

    const Position* user_three_position =
        service.get_portfolio("user_003")
            .get_position("RELIANCE");

    assert(user_three_position != nullptr);
    assert(user_three_position->quantity == 5);

    assert(service.get_account("user_003").get_available_cash()
           == 9'940'000);

    assert(service.get_account("user_001").get_available_cash()
           == 9'970'000);

    // Test 3: User_003 sells 3 shares to user_002.
    // The resting BUY limit is 13,000 paise, so execution is at 13,000.
    service.submit_limit_order(
        "user_002",
        "RELIANCE",
        Side::Buy,
        13'000,
        3
    );

    service.submit_limit_order(
        "user_003",
        "RELIANCE",
        Side::Sell,
        12'000,
        3
    );

    const Position* remaining_position =
        service.get_portfolio("user_003")
            .get_position("RELIANCE");

    assert(remaining_position != nullptr);
    assert(remaining_position->quantity == 2);

    assert(service.get_account("user_003").get_available_cash()
           == 9'979'000);

    assert(service.get_account("user_002").get_available_cash()
           == 9'961'000);

    const Position* user_two_position =
        service.get_portfolio("user_002")
            .get_position("RELIANCE");

    assert(user_two_position != nullptr);
    assert(user_two_position->quantity == 3);

    std::cout << "PASS: SELL matching, proceeds and portfolio updates\n";

    // Test 4: Partial fill.
    // User_001 owns 5 shares remaining, so they can sell 4.
    service.register_user("user_004");

    service.submit_limit_order(
        "user_001",
        "RELIANCE",
        Side::Sell,
        15'000,
        4
    );

    service.submit_limit_order(
        "user_004",
        "RELIANCE",
        Side::Buy,
        15'000,
        10
    );

    const Account& partial_buyer =
        service.get_account("user_004");

    // 10 shares reserved = 150,000 paise.
    // 4 shares filled = 60,000 paise.
    // 6 shares remain reserved = 90,000 paise.
    assert(partial_buyer.get_available_cash() == 9'850'000);
    assert(partial_buyer.get_reserved_cash() == 90'000);

    const Position* partial_position =
        service.get_portfolio("user_004")
            .get_position("RELIANCE");

    assert(partial_position != nullptr);
    assert(partial_position->quantity == 4);
    assert(partial_position->average_price_paise == 15'000);

    std::cout << "PASS: Partial fill and remaining cash reservation\n";

    // Test 5: Insufficient cash must reject a BUY order.
    service.register_user("user_005");

    const auto cash_before =
        service.get_account("user_005").get_available_cash();

    bool insufficient_cash_rejected = false;

    try {
        service.submit_limit_order(
            "user_005",
            "RELIANCE",
            Side::Buy,
            1'000'000,
            20
        );
    }
    catch (const std::runtime_error&) {
        insufficient_cash_rejected = true;
    }

    assert(insufficient_cash_rejected);

    assert(service.get_account("user_005").get_available_cash()
           == cash_before);

    std::cout << "PASS: Insufficient cash rejected\n";

    // Test 6: Insufficient shares must reject a SELL order.
    bool insufficient_shares_rejected = false;

    try {
        service.submit_limit_order(
            "user_005",
            "RELIANCE",
            Side::Sell,
            15'000,
            1
        );
    }
    catch (const std::invalid_argument&) {
        insufficient_shares_rejected = true;
    }

    assert(insufficient_shares_rejected);

    std::cout << "PASS: Insufficient shares rejected\n";

    std::cout << "\nALL TRADING SERVICE TESTS PASSED!\n";

    return 0;
}
