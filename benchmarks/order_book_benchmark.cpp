#include "tickforge/order_book.hpp"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

using namespace tickforge;

constexpr std::uint64_t ORDER_COUNT = 100000;
constexpr int WARMUP_RUNS = 1;
constexpr int MEASURED_RUNS = 5;

using Clock = std::chrono::steady_clock;

struct Sample
{
    double seconds;
    bool valid;
    std::uint64_t trade_count = 0;
    std::size_t resting_orders = 0;
};

void benchmark(const std::string& name, auto workload)
{
    for (int i = 0; i < WARMUP_RUNS; ++i)
    {
        workload();
    }

    std::vector<double> throughputs;
    Sample last_sample{};

    for (int i = 0; i < MEASURED_RUNS; ++i)
    {
        last_sample = workload();

        throughputs.push_back(
            static_cast<double>(ORDER_COUNT) / last_sample.seconds
        );
    }

    std::sort(throughputs.begin(), throughputs.end());

    const double minimum = throughputs.front();
    const double maximum = throughputs.back();
    const double median = throughputs[throughputs.size() / 2];

    std::cout << std::left << std::setw(22) << name
              << " | Median: " << std::setw(12) << std::fixed
              << std::setprecision(0) << median
              << " | Min: " << std::setw(12) << minimum
              << " | Max: " << std::setw(12) << maximum
              << " | Invariants: "
              << (last_sample.valid ? "PASS" : "FAIL");

    if (last_sample.trade_count > 0)
    {
        std::cout << " | Trades: " << last_sample.trade_count
                  << " | Resting: " << last_sample.resting_orders;
    }

    std::cout << '\n';
}

Sample insertion_workload()
{
    OrderBook book;

    const auto start = Clock::now();

    for (std::uint64_t i = 1; i <= ORDER_COUNT; ++i)
    {
        book.add_order({
            i, Side::Buy,
            90 + static_cast<Price>(i % 10), 1
        });
    }

    const auto end = Clock::now();

    return {
        std::chrono::duration<double>(end - start).count(),
        book.validate()
    };
}

Sample cancellation_workload()
{
    OrderBook book;

    for (std::uint64_t i = 1; i <= ORDER_COUNT; ++i)
    {
        book.add_order({
            i, Side::Buy,
            90 + static_cast<Price>(i % 10), 1
        });
    }

    const auto start = Clock::now();

    for (std::uint64_t i = 1; i <= ORDER_COUNT; ++i)
    {
        book.cancel_order(i);
    }

    const auto end = Clock::now();

    return {
        std::chrono::duration<double>(end - start).count(),
        book.validate()
    };
}

Sample matching_workload()
{
    OrderBook book;

    for (std::uint64_t i = 1; i <= ORDER_COUNT; ++i)
    {
        book.add_order({i, Side::Sell, 100, 1});
    }

    const auto start = Clock::now();

    for (std::uint64_t i = 1; i <= ORDER_COUNT; ++i)
    {
        book.add_order({
            ORDER_COUNT + i, Side::Buy, 100, 1
        });
    }

    const auto end = Clock::now();

    return {
        std::chrono::duration<double>(end - start).count(),
        book.validate()
    };
}

Sample mixed_order_flow_workload()
{
    OrderBook book;
    std::vector<Order> orders;
    orders.reserve(ORDER_COUNT);

    std::mt19937_64 generator(0x71CF04EULL);

    std::uniform_int_distribution<int> side_distribution(0, 1);
    std::uniform_int_distribution<int> price_distribution(95, 105);
    std::uniform_int_distribution<int> quantity_distribution(1, 10);

    for (std::uint64_t i = 1; i <= ORDER_COUNT; ++i)
    {
        const Side side = side_distribution(generator) == 0
            ? Side::Buy
            : Side::Sell;

        orders.push_back({
            i,
            side,
            price_distribution(generator),
            static_cast<Quantity>(quantity_distribution(generator))
        });
    }

    std::uint64_t trade_count = 0;

    const auto start = Clock::now();

    for (const Order& order : orders)
    {
        const auto trades = book.add_order(order);
        trade_count += trades.size();
    }

    const auto end = Clock::now();

    return {
        std::chrono::duration<double>(end - start).count(),
        book.validate(),
        trade_count,
        book.active_order_count()
    };
}

int main()
{
    std::cout << "TickForge Performance Benchmark\n";
    std::cout << "Orders per workload: " << ORDER_COUNT << '\n';
    std::cout << "Warm-up runs: " << WARMUP_RUNS << '\n';
    std::cout << "Measured runs: " << MEASURED_RUNS << "\n\n";

    benchmark("Order insertion", insertion_workload);
    benchmark("Order cancellation", cancellation_workload);
    benchmark("Order matching", matching_workload);
    benchmark("Mixed order flow", mixed_order_flow_workload);

    return 0;
}
