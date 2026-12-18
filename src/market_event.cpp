#include "tickforge/market_event.hpp"

namespace tickforge
{

std::string_view event_type_name(const MarketEvent& event) noexcept
{
    if (std::holds_alternative<AddOrderEvent>(event))
    {
        return "ADD_ORDER";
    }

    return "CANCEL_ORDER";
}

} // namespace tickforge
