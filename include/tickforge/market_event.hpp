#pragma once

#include "tickforge/order_book.hpp"

#include <string_view>
#include <variant>

namespace tickforge
{

struct AddOrderEvent
{
    Order order;
};

struct CancelOrderEvent
{
    OrderId order_id;
};

using MarketEvent = std::variant<AddOrderEvent, CancelOrderEvent>;

[[nodiscard]] std::string_view event_type_name(
    const MarketEvent& event) noexcept;

} // namespace tickforge
