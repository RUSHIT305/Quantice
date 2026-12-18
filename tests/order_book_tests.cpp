#include "tickforge/order_book.hpp"

#include <functional>
#include <iostream>
#include <algorithm>
#include <map>
#include <random>
#include <vector>
#include <random>
#include <vector>
#include <stdexcept>
#include <string>

using namespace tickforge;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++failed;
        std::cout << "[FAIL] " << name << '\n';
    }
}

void expect_invalid_order(
    OrderBook& book,
    const Order& order,
    const std::string& name
) {
    bool rejected = false;

    try {
        book.add_order(order);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }

    check(rejected, name);
}

void test_partial_fill() {
    OrderBook book;

    book.add_order({1, Side::Sell, 100, 100});

    const auto trades =
        book.add_order({2, Side::Buy, 100, 60});

    check(
        trades.size() == 1 &&
        trades[0].quantity == 60 &&
        trades[0].price == 100 &&
        book.active_order_count() == 1,
        "Partial fill preserves remaining quantity"
    );
}

void test_price_priority() {
    OrderBook book;

    book.add_order({1, Side::Sell, 102, 50});
    book.add_order({2, Side::Sell, 101, 50});

    const auto trades =
        book.add_order({3, Side::Buy, 102, 50});

    check(
        trades.size() == 1 &&
        trades[0].maker_id == 2 &&
        trades[0].price == 101,
        "Best ask receives execution priority"
    );
}

void test_time_priority() {
    OrderBook book;

    book.add_order({1, Side::Sell, 100, 30});
    book.add_order({2, Side::Sell, 100, 40});

    const auto trades =
        book.add_order({3, Side::Buy, 100, 50});

    check(
        trades.size() == 2 &&
        trades[0].maker_id == 1 &&
        trades[0].quantity == 30 &&
        trades[1].maker_id == 2 &&
        trades[1].quantity == 20,
        "FIFO priority at equal prices"
    );
}

void test_multiple_price_levels() {
    OrderBook book;

    book.add_order({1, Side::Sell, 101, 20});
    book.add_order({2, Side::Sell, 102, 30});
    book.add_order({3, Side::Sell, 103, 40});

    const auto trades =
        book.add_order({4, Side::Buy, 102, 60});

    check(
        trades.size() == 2 &&
        trades[0].maker_id == 1 &&
        trades[1].maker_id == 2 &&
        trades[0].quantity == 20 &&
        trades[1].quantity == 30 &&
        book.active_order_count() == 2,
        "Matching across multiple price levels"
    );
}

void test_no_crossing() {
    OrderBook book;

    book.add_order({1, Side::Sell, 110, 50});

    const auto trades =
        book.add_order({2, Side::Buy, 100, 50});

    check(
        trades.empty() &&
        book.active_order_count() == 2,
        "Non-crossing orders rest independently"
    );
}

void test_maker_price() {
    OrderBook book;

    book.add_order({1, Side::Sell, 105, 50});

    const auto trades =
        book.add_order({2, Side::Buy, 110, 50});

    check(
        trades.size() == 1 &&
        trades[0].price == 105,
        "Execution uses resting maker price"
    );
}

void test_duplicate_id() {
    OrderBook book;

    book.add_order({1, Side::Sell, 100, 50});

    expect_invalid_order(
        book,
        {1, Side::Buy, 100, 50},
        "Duplicate order IDs are rejected"
    );
}

void test_invalid_orders() {
    OrderBook book;

    expect_invalid_order(
        book, {0, Side::Buy, 100, 10},
        "Zero order ID rejected"
    );

    expect_invalid_order(
        book, {1, Side::Buy, 0, 10},
        "Non-positive price rejected"
    );

    expect_invalid_order(
        book, {2, Side::Buy, 100, 0},
        "Zero quantity rejected"
    );
}


void test_cancel_buy_order() {
    OrderBook book;
    book.add_order({1, Side::Buy, 100, 50});

    check(
        book.cancel_order(1) && book.active_order_count() == 0,
        "Buy order cancellation"
    );
}

void test_cancel_sell_order() {
    OrderBook book;
    book.add_order({1, Side::Sell, 105, 50});

    check(
        book.cancel_order(1) && book.active_order_count() == 0,
        "Sell order cancellation"
    );
}

void test_cancel_unknown_order() {
    OrderBook book;

    check(
        !book.cancel_order(999),
        "Unknown order cancellation rejected"
    );
}

void test_cancel_preserves_fifo() {
    OrderBook book;

    book.add_order({1, Side::Sell, 100, 30});
    book.add_order({2, Side::Sell, 100, 40});
    book.add_order({3, Side::Sell, 100, 50});

    book.cancel_order(2);

    const auto trades = book.add_order({4, Side::Buy, 100, 80});

    check(
        trades.size() == 2 &&
        trades[0].maker_id == 1 &&
        trades[0].quantity == 30 &&
        trades[1].maker_id == 3 &&
        trades[1].quantity == 50,
        "Cancellation preserves FIFO priority"
    );
}

void test_cancelled_id_cannot_be_reused() {
    OrderBook book;

    book.add_order({1, Side::Buy, 100, 50});
    book.cancel_order(1);

    expect_invalid_order(
        book,
        {1, Side::Buy, 100, 50},
        "Cancelled order ID cannot be reused"
    );
}

void test_best_bid_ask() {
    OrderBook book;

    book.add_order({1, Side::Buy, 99, 50});
    book.add_order({2, Side::Buy, 101, 30});
    book.add_order({3, Side::Sell, 105, 40});
    book.add_order({4, Side::Sell, 103, 60});

    Price bid = 0;
    Price ask = 0;

    check(
        book.best_bid(bid) && bid == 101 &&
        book.best_ask(ask) && ask == 103,
        "Best bid and ask selection"
    );
}

void test_empty_book_quotes() {
    OrderBook book;

    Price bid = 0;
    Price ask = 0;

    check(
        !book.best_bid(bid) && !book.best_ask(ask),
        "Empty book has no best bid or ask"
    );
}

void test_quotes_after_cancellation() {
    OrderBook book;

    book.add_order({1, Side::Buy, 100, 50});
    book.add_order({2, Side::Buy, 99, 50});
    book.add_order({3, Side::Sell, 105, 50});
    book.add_order({4, Side::Sell, 106, 50});

    book.cancel_order(1);
    book.cancel_order(3);

    Price bid = 0;
    Price ask = 0;

    check(
        book.best_bid(bid) && bid == 99 &&
        book.best_ask(ask) && ask == 106,
        "Best quotes update after cancellation"
    );
}

void test_market_depth() {
    OrderBook book;

    book.add_order({1, Side::Buy, 100, 30});
    book.add_order({2, Side::Buy, 100, 20});
    book.add_order({3, Side::Buy, 99, 40});

    const auto depth = book.depth(Side::Buy, 5);

    check(
        depth.size() == 2 &&
        depth[0].price == 100 &&
        depth[0].quantity == 50 &&
        depth[1].price == 99 &&
        depth[1].quantity == 40,
        "Market depth aggregates quantities by price"
    );
}

void test_depth_limit() {
    OrderBook book;

    book.add_order({1, Side::Sell, 101, 10});
    book.add_order({2, Side::Sell, 102, 20});
    book.add_order({3, Side::Sell, 103, 30});

    const auto depth = book.depth(Side::Sell, 2);

    check(
        depth.size() == 2 &&
        depth[0].price == 101 &&
        depth[1].price == 102,
        "Market depth respects requested level limit"
    );
}

void test_spread() {
    OrderBook book;

    book.add_order({1, Side::Buy, 99, 10});
    book.add_order({2, Side::Sell, 105, 10});

    Price spread = 0;

    check(
        book.spread(spread) && spread == 6,
        "Bid-ask spread calculation"
    );
}

void test_spread_empty_side() {
    OrderBook book;

    book.add_order({1, Side::Buy, 99, 10});

    Price spread = 0;

    check(
        !book.spread(spread),
        "Spread unavailable when one side is empty"
    );
}

void test_order_book_integrity() {
    OrderBook book;

    check(
        book.validate(),
        "Empty order book satisfies invariants"
    );

    book.add_order({1, Side::Buy, 99, 50});
    book.add_order({2, Side::Buy, 100, 30});
    book.add_order({3, Side::Sell, 105, 40});

    check(
        book.validate(),
        "Resting orders satisfy invariants"
    );

    book.add_order({4, Side::Buy, 105, 20});

    check(
        book.validate(),
        "Partially matched book satisfies invariants"
    );

    book.cancel_order(1);

    check(
        book.validate(),
        "Cancelled book satisfies invariants"
    );
}

void test_randomized_order_flow() {
    OrderBook book;

    constexpr std::uint64_t seed = 0x5449434B464F5247ULL;
    constexpr int operation_count = 10000;

    std::mt19937_64 rng(seed);

    std::uniform_int_distribution<int> action_dist(0, 99);
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<int> price_dist(90, 110);
    std::uniform_int_distribution<int> quantity_dist(1, 100);

    std::vector<OrderId> submitted_ids;

    OrderId next_id = 1;
    bool invariants_valid = true;
    int completed_operations = 0;

    for (int i = 0; i < operation_count; ++i) {

        const int action = action_dist(rng);

        if (action < 70) {

            const Side side =
                side_dist(rng) == 0 ? Side::Buy : Side::Sell;

            const Price price = price_dist(rng);
            const Quantity quantity = quantity_dist(rng);

            book.add_order({
                next_id,
                side,
                price,
                quantity
            });

            submitted_ids.push_back(next_id);
            ++next_id;
        }
        else if (!submitted_ids.empty()) {

            std::uniform_int_distribution<std::size_t> id_dist(
                0,
                submitted_ids.size() - 1
            );

            const OrderId id = submitted_ids[id_dist(rng)];
            book.cancel_order(id);
        }
        else {
            book.cancel_order(999999);
        }

        ++completed_operations;

        if (!book.validate()) {
            invariants_valid = false;
            break;
        }
    }

    check(
        invariants_valid &&
        completed_operations == operation_count,
        "Randomized order flow preserves invariants across 10000 operations"
    );
}

class ReferenceOrderBook {
private:
    std::vector<Order> orders_;

public:
    std::vector<Trade> add_order(const Order& incoming) {

        Quantity remaining = incoming.quantity;
        std::vector<Trade> trades;

        while (remaining > 0) {

            std::size_t best = orders_.size();

            for (std::size_t i = 0; i < orders_.size(); ++i) {

                const Order& candidate = orders_[i];

                const bool eligible =
                    incoming.side == Side::Buy
                    ? candidate.side == Side::Sell &&
                      candidate.price <= incoming.price
                    : candidate.side == Side::Buy &&
                      candidate.price >= incoming.price;

                if (!eligible) {
                    continue;
                }

                if (best == orders_.size()) {
                    best = i;
                    continue;
                }

                const Price current_best = orders_[best].price;

                const bool better =
                    incoming.side == Side::Buy
                    ? candidate.price < current_best
                    : candidate.price > current_best;

                if (better) {
                    best = i;
                }
            }

            if (best == orders_.size()) {
                break;
            }

            Order& maker = orders_[best];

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
                orders_.erase(orders_.begin() + best);
            }
        }

        if (remaining > 0) {
            Order resting = incoming;
            resting.quantity = remaining;
            orders_.push_back(resting);
        }

        return trades;
    }

    bool cancel_order(OrderId id) {

        for (auto it = orders_.begin(); it != orders_.end(); ++it) {
            if (it->id == id) {
                orders_.erase(it);
                return true;
            }
        }

        return false;
    }

    std::vector<DepthLevel> depth(Side side) const {

        std::map<Price, Quantity> aggregated;

        for (const auto& order : orders_) {
            if (order.side == side) {
                aggregated[order.price] += order.quantity;
            }
        }

        std::vector<DepthLevel> result;

        if (side == Side::Buy) {
            for (auto it = aggregated.rbegin();
                 it != aggregated.rend(); ++it) {
                result.push_back({it->first, it->second});
            }
        }
        else {
            for (const auto& [price, quantity] : aggregated) {
                result.push_back({price, quantity});
            }
        }

        return result;
    }
};

bool trades_equal(
    const std::vector<Trade>& actual,
    const std::vector<Trade>& expected
) {

    if (actual.size() != expected.size()) {
        return false;
    }

    for (std::size_t i = 0; i < actual.size(); ++i) {

        if (actual[i].maker_id != expected[i].maker_id ||
            actual[i].taker_id != expected[i].taker_id ||
            actual[i].price != expected[i].price ||
            actual[i].quantity != expected[i].quantity) {
            return false;
        }
    }

    return true;
}

bool depth_equal(
    const std::vector<DepthLevel>& actual,
    const std::vector<DepthLevel>& expected
) {

    if (actual.size() != expected.size()) {
        return false;
    }

    for (std::size_t i = 0; i < actual.size(); ++i) {

        if (actual[i].price != expected[i].price ||
            actual[i].quantity != expected[i].quantity) {
            return false;
        }
    }

    return true;
}

void test_differential_order_flow() {

    OrderBook actual;
    ReferenceOrderBook reference;

    constexpr std::uint64_t seed = 0xD1FF3A71A1ULL;
    constexpr int operation_count = 10000;

    std::mt19937_64 rng(seed);

    std::uniform_int_distribution<int> action_dist(0, 99);
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<int> price_dist(90, 110);
    std::uniform_int_distribution<int> quantity_dist(1, 100);

    std::vector<OrderId> submitted_ids;

    OrderId next_id = 1;
    bool equivalent = true;
    int completed_operations = 0;

    for (int i = 0; i < operation_count; ++i) {

        if (action_dist(rng) < 70) {

            const Order order{
                next_id,
                side_dist(rng) == 0 ? Side::Buy : Side::Sell,
                price_dist(rng),
                static_cast<Quantity>(quantity_dist(rng))
            };

            const auto actual_trades = actual.add_order(order);
            const auto reference_trades = reference.add_order(order);

            if (!trades_equal(actual_trades, reference_trades)) {
                equivalent = false;
                break;
            }

            submitted_ids.push_back(next_id);
            ++next_id;
        }
        else if (!submitted_ids.empty()) {

            std::uniform_int_distribution<std::size_t> id_dist(
                0,
                submitted_ids.size() - 1
            );

            const OrderId id = submitted_ids[id_dist(rng)];

            const bool actual_cancelled = actual.cancel_order(id);
            const bool reference_cancelled =
                reference.cancel_order(id);

            if (actual_cancelled != reference_cancelled) {
                equivalent = false;
                break;
            }
        }

        if (!actual.validate()) {
            equivalent = false;
            break;
        }

        const auto actual_bids = actual.depth(Side::Buy, 1000);
        const auto expected_bids = reference.depth(Side::Buy);

        const auto actual_asks = actual.depth(Side::Sell, 1000);
        const auto expected_asks = reference.depth(Side::Sell);

        if (!depth_equal(actual_bids, expected_bids) ||
            !depth_equal(actual_asks, expected_asks)) {
            equivalent = false;
            break;
        }

        ++completed_operations;
    }

    check(
        equivalent && completed_operations == operation_count,
        "Differential test matches reference model across 10000 operations"
    );

    if (!equivalent) {
        std::cout << "Differential test stopped near operation "
                  << completed_operations + 1 << '\n';
    }
}

} // namespace

int main() {
    std::cout << "\nTickForge Order Book Tests\n";
    std::cout << "==========================\n\n";

    test_partial_fill();
    test_price_priority();
    test_time_priority();
    test_multiple_price_levels();
    test_no_crossing();
    test_maker_price();
    test_duplicate_id();
    test_invalid_orders();
    test_cancel_buy_order();
    test_cancel_sell_order();
    test_cancel_unknown_order();
    test_cancel_preserves_fifo();
    test_cancelled_id_cannot_be_reused();
    test_best_bid_ask();
    test_empty_book_quotes();
    test_quotes_after_cancellation();
    test_market_depth();
    test_depth_limit();
    test_spread();
    test_spread_empty_side();
    test_order_book_integrity();
    test_randomized_order_flow();
    test_differential_order_flow();

    std::cout << "\n==========================\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}








