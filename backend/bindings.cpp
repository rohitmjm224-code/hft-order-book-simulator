
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>
#include <pybind11/chrono.h>

#include "trading_service.hpp"
#include "account.hpp"
#include "portfolio.hpp"
#include "order.hpp"
#include "order_book.hpp"

#include <vector>
#include <optional>
#include <string>

namespace py = pybind11;

PYBIND11_MODULE(trading_engine, m) {

    m.doc() = "Python bindings for the C++ HFT trading engine";

    // BUY / SELL enum
    py::enum_<Side>(m, "Side")
        .value("BUY", Side::Buy)
        .value("SELL", Side::Sell)
        .export_values();

    // Order status enum
    py::enum_<OrderStatus>(m, "OrderStatus")
        .value("NEW", OrderStatus::New)
        .value("OPEN", OrderStatus::Open)
        .value("PARTIALLY_FILLED", OrderStatus::PartiallyFilled)
        .value("FILLED", OrderStatus::Filled)
        .value("CANCELLED", OrderStatus::Cancelled)
        .export_values();

    // Stock position
    py::class_<Position>(m, "Position")
        .def_readonly("symbol", &Position::symbol)
        .def_readonly("quantity", &Position::quantity)
        .def_readonly("average_price_paise", &Position::average_price_paise)
        .def_readonly("invested_value_paise", &Position::invested_value_paise)
        .def_readonly("realized_pnl_paise", &Position::realized_pnl_paise);

    // Market depth price level
    py::class_<PriceLevel>(m, "PriceLevel")
        .def_readonly("price_paise", &PriceLevel::price_paise)
        .def_readonly("quantity", &PriceLevel::quantity);

    py::class_<OpenOrder>(m, "OpenOrder")
    .def_readonly("order_id", &OpenOrder::order_id)
    .def_readonly("user_id", &OpenOrder::user_id)
    .def_readonly("symbol", &OpenOrder::symbol)
    .def_readonly("side", &OpenOrder::side)
    .def_readonly("price_paise", &OpenOrder::price_paise)
    .def_readonly("remaining_quantity", &OpenOrder::remaining_quantity)
    .def_readonly("status", &OpenOrder::status);

    // Executed trade
    py::class_<Trade>(m, "Trade")
        .def_readonly("trade_id", &Trade::trade_id)
        .def_readonly("buy_order_id", &Trade::buy_order_id)
        .def_readonly("sell_order_id", &Trade::sell_order_id)
        .def_readonly("buyer_user_id", &Trade::buyer_user_id)
        .def_readonly("seller_user_id", &Trade::seller_user_id)
        .def_readonly("symbol", &Trade::symbol)
        .def_readonly("price_paise", &Trade::price_paise)
        .def_readonly("quantity", &Trade::quantity)
        .def_readonly("executed_at", &Trade::executed_at);

    // User trading account
    py::class_<Account>(m, "Account")
        .def_property_readonly("user_id", &Account::get_user_id)
        .def_property_readonly(
            "available_cash_paise",
            &Account::get_available_cash
        )
        .def_property_readonly(
            "reserved_cash_paise",
            &Account::get_reserved_cash
        )
        .def_property_readonly(
            "total_cash_paise",
            &Account::get_total_cash
        );

    // User portfolio
    py::class_<Portfolio>(m, "Portfolio")
        .def_property_readonly("user_id", &Portfolio::get_user_id)
        .def(
            "get_position",
            [](const Portfolio& portfolio, const std::string& symbol)
                -> py::object {
                const Position* position = portfolio.get_position(symbol);

                if (position == nullptr) {
                    return py::none();
                }

                return py::cast(*position);
            }
        )
        .def(
            "get_all_positions",
            [](const Portfolio& portfolio) {
                std::vector<Position> result;

                for (const auto& entry : portfolio.get_all_positions()) {
                    result.push_back(entry.second);
                }

                return result;
            }
        );

    // Main C++ trading service
    py::class_<TradingService>(m, "TradingService")
        .def(py::init<>())
        .def("register_user", &TradingService::register_user)
        .def("register_symbol", &TradingService::register_symbol)
        .def("has_user", &TradingService::has_user)
        .def("has_symbol", &TradingService::has_symbol)
        .def("seed_inventory", &TradingService::seed_inventory)
        .def("submit_limit_order", &TradingService::submit_limit_order)

        .def(
            "get_account",
            &TradingService::get_account,
            py::return_value_policy::reference_internal
        )
        .def(
            "get_portfolio",
            &TradingService::get_portfolio,
            py::return_value_policy::reference_internal
        )

        // Market depth
        .def(
            "get_market_depth",
            &TradingService::get_market_depth
        )

        // Executed trades for a symbol
        .def(
            "get_trade_history",
            &TradingService::get_trade_history
        )

        // Status of an order
        .def(
            "get_order_status",
            &TradingService::get_order_status
        )

        .def(
            "get_open_orders",
            &TradingService::get_open_orders
        )

        // Cancel an outstanding order
        .def(
            "cancel_order",
            &TradingService::cancel_order
        );

}
