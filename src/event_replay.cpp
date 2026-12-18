#include "tickforge/event_replay.hpp"

namespace tickforge
{

EventReplay::EventReplay(
    EventProcessor& processor,
    const OrderBook& book) noexcept
    : processor_(processor),
      book_(book)
{
}

ReplaySummary EventReplay::replay(
    const std::vector<MarketEvent>& events)
{
    ReplaySummary summary;

    for (const MarketEvent& event : events)
    {
        ++summary.total_events;

        const EventResult result = processor_.process(event);

        if (result.accepted)
        {
            ++summary.accepted_events;
        }
        else
        {
            ++summary.rejected_events;
        }

        summary.total_trades += result.trades.size();
    }

    summary.active_orders = book_.active_order_count();

    return summary;
}

} // namespace tickforge
