#pragma once

#include <cstdint>
#include <functional>
#include <list>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace tickforge {

using OrderId = std::uint64_t;
using Price = std::int64_t;
using Quantity = std::uint64_t;

enum class Side {
    Buy,
    Sell
};

struct Order {
    OrderId id;
    Side side;
    Price price;
    Quantity quantity;
};

struct Trade {
    OrderId maker_id;
    OrderId taker_id;
    Price price;
    Quantity quantity;
};

struct DepthLevel {
    Price price;
    Quantity quantity;
};

class OrderBook {
private:
    using OrderQueue = std::list<Order>;

    using BidLevels =
        std::map<Price, OrderQueue, std::greater<Price>>;

    using AskLevels =
        std::map<Price, OrderQueue>;

    struct OrderLocation {
        Side side;
        Price price;
        OrderQueue::iterator iterator;
    };

    BidLevels bids_;
    AskLevels asks_;

    std::unordered_map<OrderId, OrderLocation> order_index_;
    std::unordered_set<OrderId> seen_order_ids_;

    std::vector<Trade> match(const Order& incoming);

public:
    std::vector<Trade> add_order(const Order& order);

    bool cancel_order(OrderId id);

    [[nodiscard]]
    std::size_t active_order_count() const noexcept;

    [[nodiscard]]
    bool best_bid(Price& price) const noexcept;

    [[nodiscard]]
    bool best_ask(Price& price) const noexcept;

    [[nodiscard]]
    bool spread(Price& value) const noexcept;

    [[nodiscard]]
    std::vector<DepthLevel> depth(Side side, std::size_t levels) const;

    [[nodiscard]]
    bool validate() const;
};

} // namespace tickforge







