#pragma once

#include "tickforge/market_event.hpp"
#include "tickforge/order_book.hpp"

#include <string>
#include <vector>

namespace tickforge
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

} // namespace tickforge
