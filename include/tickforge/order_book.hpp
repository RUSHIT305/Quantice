#pragma once

#include <cstdint>
#include <map>
#include <unordered_map>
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

class OrderBook {
public:
    std::vector<Trade> add_order(const Order& order);

private:
    using OrderQueue = std::vector<Order>;

    std::map<Price, OrderQueue, std::greater<Price>> bids_;
    std::map<Price, OrderQueue> asks_;

    std::unordered_map<OrderId, bool> active_orders_;

    std::vector<Trade> match(const Order& order);
};

} // namespace tickforge
