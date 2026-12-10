#include "order_id_generator.hpp"

#include <iostream>
#include <stdexcept>

int main()
{
    OrderIdGenerator generator;

    const auto id1 = generator.generate();
    const auto id2 = generator.generate();
    const auto id3 = generator.generate();

    std::cout << "Generated IDs:\n";
    std::cout << id1 << '\n';
    std::cout << id2 << '\n';
    std::cout << id3 << '\n';

    if (id1 == 1 && id2 == 2 && id3 == 3) {
        std::cout << "\nPASS: IDs are sequential.\n";
    } else {
        std::cout << "\nFAIL: IDs are incorrect.\n";
        return 1;
    }

    try {
        OrderIdGenerator invalid_generator(0);
        std::cout << "FAIL: Zero should not be accepted.\n";
        return 1;
    }
    catch (const std::invalid_argument&) {
        std::cout << "PASS: Zero is rejected.\n";
    }

    return 0;
}