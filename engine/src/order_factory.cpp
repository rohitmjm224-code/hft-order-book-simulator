#include "order_factory.hpp"

#include <utility>

OrderFactory::OrderFactory(OrderIdGenerator& generator)
    : id_generator_(generator)
{
}

LimitOrder OrderFactory::create_limit_order(
    std::string user_id,
    std::string symbol,
    Side side,
    std::int64_t price_paise,
    std::uint64_t quantity
)
{
    const std::uint64_t new_id = id_generator_.generate();

    return LimitOrder(
        new_id,
        std::move(user_id),
        std::move(symbol),
        side,
        price_paise,
        quantity
    );
}