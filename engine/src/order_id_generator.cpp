#include "order_id_generator.hpp"

#include <limits>
#include <stdexcept>

OrderIdGenerator::OrderIdGenerator(std::uint64_t first_id)
    : next_id_(first_id)
{
    if (first_id == 0) {
        throw std::invalid_argument(
            "First order ID cannot be zero"
        );
    }
}

std::uint64_t OrderIdGenerator::generate()
{
    std::uint64_t current = next_id_.load(
        std::memory_order_relaxed
    );

    while (true) {

        if (current == std::numeric_limits<std::uint64_t>::max()) {
            throw std::overflow_error("Order ID limit reached");
        }

        if (next_id_.compare_exchange_weak(
                current,
                current + 1,
                std::memory_order_relaxed
            )) {
            return current;
        }
    }
}