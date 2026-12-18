#pragma once

#include "quantice/market_event.hpp"
#include "quantice/order_book.hpp"

#include <string>
#include <vector>

namespace quantice
{

struct EventResult
{
    bool accepted = false;
    std::string error;
    std::vector<Trade> trades;
};

class EventProcessor
{
public:
    explicit EventProcessor(OrderBook& book) noexcept;

    [[nodiscard]]
    EventResult process(const MarketEvent& event);

private:
    OrderBook& book_;
};

} // namespace quantice
