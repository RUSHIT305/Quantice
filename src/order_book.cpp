#include "tickforge/order_book.hpp"

#include <algorithm>
#include <iterator>
#include <stdexcept>

namespace tickforge {

std::vector<Trade> OrderBook::add_order(const Order& order) {

    if (order.id == 0) {
        throw std::invalid_argument("Order ID cannot be zero");
    }

    if (order.price <= 0) {
        throw std::invalid_argument("Order price must be positive");
    }

    if (order.quantity == 0) {
        throw std::invalid_argument("Order quantity must be positive");
    }

    if (order.side != Side::Buy && order.side != Side::Sell) {
        throw std::invalid_argument("Invalid order side");
    }

    if (seen_order_ids_.contains(order.id)) {
        throw std::invalid_argument("Duplicate order ID");
    }

    seen_order_ids_.insert(order.id);

    return match(order);
}

std::vector<Trade> OrderBook::match(const Order& incoming) {

    std::vector<Trade> trades;

    Quantity remaining = incoming.quantity;

    if (incoming.side == Side::Buy) {

        while (remaining > 0 && !asks_.empty()) {

            auto level = asks_.begin();

            if (level->first > incoming.price) {
                break;
            }

            auto& queue = level->second;

            while (remaining > 0 && !queue.empty()) {

                Order& maker = queue.front();

                const Quantity executed =
                    std::min(remaining, maker.quantity);

                trades.push_back({
                    maker.id,
                    incoming.id,
                    maker.price,
                    executed
                });

                remaining -= executed;
                maker.quantity -= executed;

                if (maker.quantity == 0) {
                    order_index_.erase(maker.id);
                    queue.pop_front();
                }
            }

            if (queue.empty()) {
                asks_.erase(level);
            }
        }

        if (remaining > 0) {

            Order resting = incoming;
            resting.quantity = remaining;

            auto& queue = bids_[incoming.price];

            queue.push_back(resting);

            auto iterator = std::prev(queue.end());

            order_index_.emplace(
                incoming.id,
                OrderLocation{
                    Side::Buy,
                    incoming.price,
                    iterator
                }
            );
        }
    }

    else {

        while (remaining > 0 && !bids_.empty()) {

            auto level = bids_.begin();

            if (level->first < incoming.price) {
                break;
            }

            auto& queue = level->second;

            while (remaining > 0 && !queue.empty()) {

                Order& maker = queue.front();

                const Quantity executed =
                    std::min(remaining, maker.quantity);

                trades.push_back({
                    maker.id,
                    incoming.id,
                    maker.price,
                    executed
                });

                remaining -= executed;
                maker.quantity -= executed;

                if (maker.quantity == 0) {
                    order_index_.erase(maker.id);
                    queue.pop_front();
                }
            }

            if (queue.empty()) {
                bids_.erase(level);
            }
        }

        if (remaining > 0) {

            Order resting = incoming;
            resting.quantity = remaining;

            auto& queue = asks_[incoming.price];

            queue.push_back(resting);

            auto iterator = std::prev(queue.end());

            order_index_.emplace(
                incoming.id,
                OrderLocation{
                    Side::Sell,
                    incoming.price,
                    iterator
                }
            );
        }
    }

    return trades;
}

std::size_t OrderBook::active_order_count() const noexcept {
    return order_index_.size();
}

bool OrderBook::cancel_order(OrderId id) {

    auto location = order_index_.find(id);

    if (location == order_index_.end()) {
        return false;
    }

    const Side side = location->second.side;
    const Price price = location->second.price;

    if (side == Side::Buy) {
        auto level = bids_.find(price);

        if (level == bids_.end()) {
            return false;
        }

        level->second.erase(location->second.iterator);

        if (level->second.empty()) {
            bids_.erase(level);
        }
    }
    else {
        auto level = asks_.find(price);

        if (level == asks_.end()) {
            return false;
        }

        level->second.erase(location->second.iterator);

        if (level->second.empty()) {
            asks_.erase(level);
        }
    }

    order_index_.erase(location);
    return true;
}

bool OrderBook::best_bid(Price& price) const noexcept {
    if (bids_.empty()) {
        return false;
    }

    price = bids_.begin()->first;
    return true;
}

bool OrderBook::best_ask(Price& price) const noexcept {
    if (asks_.empty()) {
        return false;
    }

    price = asks_.begin()->first;
    return true;
}
bool OrderBook::spread(Price& value) const noexcept {
    if (bids_.empty() || asks_.empty()) {
        return false;
    }

    value = asks_.begin()->first - bids_.begin()->first;
    return true;
}

std::vector<DepthLevel> OrderBook::depth(
    Side side,
    std::size_t levels
) const {

    std::vector<DepthLevel> result;

    if (side == Side::Buy) {
        for (const auto& [price, orders] : bids_) {
            if (result.size() >= levels) {
                break;
            }

            Quantity total = 0;

            for (const auto& order : orders) {
                total += order.quantity;
            }

            result.push_back({price, total});
        }
    }
    else if (side == Side::Sell) {
        for (const auto& [price, orders] : asks_) {
            if (result.size() >= levels) {
                break;
            }

            Quantity total = 0;

            for (const auto& order : orders) {
                total += order.quantity;
            }

            result.push_back({price, total});
        }
    }

    return result;
}
bool OrderBook::validate() const {

    std::unordered_set<OrderId> active_ids;
    std::size_t resting_order_count = 0;

    for (const auto& [price, queue] : bids_) {

        if (price <= 0 || queue.empty()) {
            return false;
        }

        for (auto iterator = queue.begin();
             iterator != queue.end(); ++iterator) {

            const Order& order = *iterator;

            if (order.id == 0 ||
                order.side != Side::Buy ||
                order.price != price ||
                order.quantity == 0) {
                return false;
            }

            if (!active_ids.insert(order.id).second) {
                return false;
            }

            if (!seen_order_ids_.contains(order.id)) {
                return false;
            }

            auto indexed = order_index_.find(order.id);

            if (indexed == order_index_.end() ||
                indexed->second.side != Side::Buy ||
                indexed->second.price != price ||
                indexed->second.iterator != iterator) {
                return false;
            }

            ++resting_order_count;
        }
    }

    for (const auto& [price, queue] : asks_) {

        if (price <= 0 || queue.empty()) {
            return false;
        }

        for (auto iterator = queue.begin();
             iterator != queue.end(); ++iterator) {

            const Order& order = *iterator;

            if (order.id == 0 ||
                order.side != Side::Sell ||
                order.price != price ||
                order.quantity == 0) {
                return false;
            }

            if (!active_ids.insert(order.id).second) {
                return false;
            }

            if (!seen_order_ids_.contains(order.id)) {
                return false;
            }

            auto indexed = order_index_.find(order.id);

            if (indexed == order_index_.end() ||
                indexed->second.side != Side::Sell ||
                indexed->second.price != price ||
                indexed->second.iterator != iterator) {
                return false;
            }

            ++resting_order_count;
        }
    }

    if (resting_order_count != order_index_.size()) {
        return false;
    }

    if (!bids_.empty() &&
        !asks_.empty() &&
        bids_.begin()->first >= asks_.begin()->first) {
        return false;
    }

    return true;
}
} // namespace tickforge



