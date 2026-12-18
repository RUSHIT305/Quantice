#include "tickforge/execution_simulator.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace tickforge;

namespace {
int passed = 0;
int failed = 0;

void check(bool condition, const char* name) {
    if (condition) {
        ++passed;
        std::cout << "[PASS] " << name << '\n';
    } else {
        ++failed;
        std::cout << "[FAIL] " << name << '\n';
    }
}
}

int main() {
    {
        OrderBook book;
        ExecutionSimulator simulator(book);

        book.add_order({1, Side::Sell, 100, 3});
        book.add_order({2, Side::Sell, 101, 4});

        const auto report = simulator.execute(
            {3, Side::Buy, 101, 5}
        );

        check(report.fully_filled(), "Fully filled execution");
        check(report.filled_quantity == 5, "Filled quantity");
        check(report.remaining_quantity == 0, "No remaining quantity");
        check(report.fills.size() == 2, "Multiple execution fills");
        check(report.fills[0].price == 100, "First maker price");
        check(report.fills[0].quantity == 3, "First fill quantity");
        check(report.fills[1].price == 101, "Second maker price");
        check(report.fills[1].quantity == 2, "Second fill quantity");
        check(std::abs(report.average_fill_price - 100.4) < 1e-9,
              "VWAP preserves fractional tick precision");
        check(book.validate(), "Book valid after full execution");
    }

    {
        OrderBook book;
        ExecutionSimulator simulator(book);

        book.add_order({10, Side::Sell, 100, 2});

        const auto report = simulator.execute(
            {11, Side::Buy, 100, 5}
        );

        check(report.partially_filled(), "Partial execution");
        check(report.filled_quantity == 2, "Partial filled quantity");
        check(report.remaining_quantity == 3, "Partial remaining quantity");
        check(book.active_order_count() == 1,
              "Unfilled remainder rests in book");
        check(book.validate(), "Book valid after partial execution");
    }

    {
        OrderBook book;
        ExecutionSimulator simulator(book);

        book.add_order({20, Side::Sell, 100, 5});

        const auto report = simulator.execute(
            {21, Side::Buy, 99, 4}
        );

        check(report.filled_quantity == 0, "Non-marketable order has no fills");
        check(report.remaining_quantity == 4, "Unfilled quantity preserved");
        check(report.fills.empty(), "No execution records created");
        check(book.validate(), "Book valid after non-marketable order");
    }

    {
        OrderBook book;
        ExecutionSimulator simulator(book);

        bool rejected = false;

        try {
            (void)simulator.execute({0, Side::Buy, 100, 5});
        } catch (const std::invalid_argument&) {
            rejected = true;
        }

        check(rejected, "Zero order ID rejected");

        rejected = false;

        try {
            (void)simulator.execute({30, Side::Buy, 0, 5});
        } catch (const std::invalid_argument&) {
            rejected = true;
        }

        check(rejected, "Non-positive limit price rejected");

        rejected = false;

        try {
            (void)simulator.execute({31, Side::Buy, 100, 0});
        } catch (const std::invalid_argument&) {
            rejected = true;
        }

        check(rejected, "Zero quantity rejected");
    }

    std::cout << "\n==========================\n"
              << "Passed: " << passed << '\n'
              << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}

