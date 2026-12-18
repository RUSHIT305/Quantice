#include "tickforge/event_processor.hpp"

#include <stdexcept>
#include <type_traits>
#include <utility>

namespace tickforge
{

EventProcessor::EventProcessor(OrderBook& book) noexcept
    : book_(book)
{
}

EventResult EventProcessor::process(const MarketEvent& event)
{
    return std::visit(
        [this](const auto& current_event) -> EventResult
        {
            using T = std::decay_t<decltype(current_event)>;

            if constexpr (std::is_same_v<T, AddOrderEvent>)
            {
                try
                {
                    auto trades = book_.add_order(current_event.order);

                    return {
                        true,
                        {},
                        std::move(trades)
                    };
                }
                catch (const std::invalid_argument& exception)
                {
                    return {
                        false,
                        exception.what(),
                        {}
                    };
                }
            }
            else if constexpr (std::is_same_v<T, CancelOrderEvent>)
            {
                const bool cancelled =
                    book_.cancel_order(current_event.order_id);

                return {
                    cancelled,
                    cancelled ? "" : "Order not found or no longer active",
                    {}
                };
            }
        },
        event
    );
}

} // namespace tickforge
