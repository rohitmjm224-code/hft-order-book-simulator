#pragma once

#include <cstdint>
#include <atomic>

// Generates unique numeric IDs for orders.
class OrderIdGenerator {

private:
    std::atomic<std::uint64_t> next_id_;

public:
    // The first generated ID will be 1 by default.
    explicit OrderIdGenerator(std::uint64_t first_id = 1);

    // Generate and return the next unique order ID.
    std::uint64_t generate();
};