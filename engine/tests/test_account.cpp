#include "account.hpp"

#include <cassert>
#include <iostream>
#include <limits>
#include <stdexcept>

void test_account_creation() {
    Account account("user1");

    assert(account.get_user_id() == "user1");
    assert(account.get_available_cash() == 10'000'000);
    assert(account.get_reserved_cash() == 0);
    assert(account.get_total_cash() == 10'000'000);

    std::cout << "PASS: Account creation\n";
}

void test_empty_user_id_rejected() {
    bool exception_thrown = false;

    try {
        Account account("");
    }
    catch (const std::invalid_argument&) {
        exception_thrown = true;
    }

    assert(exception_thrown);

    std::cout << "PASS: Empty user ID rejected\n";
}

void test_reserve_cash() {
    Account account("user1");

    account.reserve_cash(2'000'000);

    assert(account.get_available_cash() == 8'000'000);
    assert(account.get_reserved_cash() == 2'000'000);
    assert(account.get_total_cash() == 10'000'000);

    std::cout << "PASS: Cash reservation\n";
}

void test_release_cash() {
    Account account("user1");

    account.reserve_cash(2'000'000);
    account.release_cash(1'000'000);

    assert(account.get_available_cash() == 9'000'000);
    assert(account.get_reserved_cash() == 1'000'000);
    assert(account.get_total_cash() == 10'000'000);

    std::cout << "PASS: Cash release\n";
}

void test_insufficient_available_cash() {
    Account account("user1");

    bool exception_thrown = false;

    try {
        account.reserve_cash(11'000'000);
    }
    catch (const std::runtime_error&) {
        exception_thrown = true;
    }

    assert(exception_thrown);
    assert(account.get_available_cash() == 10'000'000);
    assert(account.get_reserved_cash() == 0);

    std::cout << "PASS: Insufficient available cash rejected\n";
}

void test_invalid_reservation_amount() {
    Account account("user1");

    bool exception_thrown = false;

    try {
        account.reserve_cash(0);
    }
    catch (const std::invalid_argument&) {
        exception_thrown = true;
    }

    assert(exception_thrown);

    std::cout << "PASS: Invalid reservation amount rejected\n";
}

void test_invalid_release_amount() {
    Account account("user1");

    bool exception_thrown = false;

    try {
        account.release_cash(1'000);
    }
    catch (const std::runtime_error&) {
        exception_thrown = true;
    }

    assert(exception_thrown);

    std::cout << "PASS: Release beyond reserved cash rejected\n";
}

int main() {
    test_account_creation();
    test_empty_user_id_rejected();
    test_reserve_cash();
    test_release_cash();
    test_insufficient_available_cash();
    test_invalid_reservation_amount();
    test_invalid_release_amount();

    std::cout << "\nAll account tests passed!\n";


    // Test 8: Successful BUY settlement with price improvement.
    {
        Account account("buyer_001");

        account.reserve_cash(500'000);

        account.settle_buy(
            480'000,  // Actual execution cost: ₹4,800
            500'000   // Reservation consumed: ₹5,000
        );

        assert(account.get_reserved_cash() == 0);
        assert(account.get_available_cash() == 9'520'000);
        assert(account.get_total_cash() == 9'520'000);

        std::cout << "Test 8 passed: BUY settlement and refund.\n";
    }


    // Test 9: Successful SELL proceeds credit.
    {
        Account account("seller_001");

        account.credit_cash(250'000);

        assert(account.get_available_cash() == 10'250'000);
        assert(account.get_total_cash() == 10'250'000);

        std::cout << "Test 9 passed: SELL proceeds credited.\n";
    }


    // Test 10: Execution cost greater than reservation rejected.
    {
        Account account("buyer_002");

        account.reserve_cash(100'000);

        bool rejected = false;

        try {
            account.settle_buy(120'000, 100'000);
        }
        catch (const std::invalid_argument&) {
            rejected = true;
        }

        assert(rejected);
        assert(account.get_reserved_cash() == 100'000);

        std::cout << "Test 10 passed: Invalid settlement rejected.\n";
    }


    // Test 11: Insufficient reserved cash rejected.
    {
        Account account("buyer_003");

        bool rejected = false;

        try {
            account.settle_buy(100'000, 100'000);
        }
        catch (const std::runtime_error&) {
            rejected = true;
        }

        assert(rejected);
        assert(account.get_reserved_cash() == 0);

        std::cout << "Test 11 passed: Insufficient reservation rejected.\n";
    }


    // Test 12: Cash credit overflow rejected.
    {
        Account account("seller_002");

        const std::int64_t max_cash =
            std::numeric_limits<std::int64_t>::max();

        account.credit_cash(
            max_cash - account.get_total_cash()
        );

        bool rejected = false;

        try {
            account.credit_cash(1);
        }
        catch (const std::overflow_error&) {
            rejected = true;
        }

        assert(rejected);

        std::cout << "Test 12 passed: Cash overflow rejected.\n";
    }


    return 0;
}