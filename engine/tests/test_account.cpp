#include "account.hpp"

#include <cassert>
#include <iostream>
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

    return 0;
}