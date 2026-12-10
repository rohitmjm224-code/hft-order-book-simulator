#pragma once

#include "order.hpp"
#include "order_id_generator.hpp"

#include <cstdint>
#include <string>

class OrderFactory {

private:
    OrderIdGenerator& id_generator_;

public:
    explicit OrderFactory(OrderIdGenerator& generator);

    LimitOrder create_limit_order(
        std::string user_id,
        std::string symbol,
        Side side,
        std::int64_t price_paise,
        std::uint64_t quantity
    );
};