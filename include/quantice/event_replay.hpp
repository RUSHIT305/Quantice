#pragma once

#include "quantice/event_processor.hpp"
#include "quantice/order_book.hpp"

#include <cstddef>
#include <vector>

namespace quantice
{

struct ReplaySummary
{
    std::size_t total_events = 0;
    std::size_t accepted_events = 0;
    std::size_t rejected_events = 0;
    std::size_t total_trades = 0;
    std::size_t active_orders = 0;
};

class EventReplay
{
public:
    EventReplay(EventProcessor& processor, const OrderBook& book) noexcept;

    [[nodiscard]]
    ReplaySummary replay(const std::vector<MarketEvent>& events);

private:
    EventProcessor& processor_;
    const OrderBook& book_;
};

} // namespace quantice
