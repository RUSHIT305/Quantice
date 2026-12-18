#include "tickforge/event_processor.hpp"

#include <iostream>
#include <string_view>

using namespace tickforge;

int passed = 0;
int failed = 0;

void check(bool condition, std::string_view name)
{
    if (condition)
    {
        ++passed;
        std::cout << "[PASS] " << name << '\n';
    }
    else
    {
        ++failed;
        std::cout << "[FAIL] " << name << '\n';
    }
}

void test_add_order()
{
    OrderBook book;
    EventProcessor processor(book);

    MarketEvent event = AddOrderEvent{
        Order{1, Side::Buy, 100, 10}
    };

    const auto result = processor.process(event);

    check(result.accepted, "Valid add event accepted");
    check(result.error.empty(), "Successful event has no error");
    check(book.active_order_count() == 1, "Order inserted into book");
    check(result.trades.empty(), "Non-crossing order generates no trades");
}

void test_matching()
{
    OrderBook book;
    EventProcessor processor(book);

    processor.process(AddOrderEvent{
        Order{1, Side::Sell, 100, 10}
    });

    const auto result = processor.process(AddOrderEvent{
        Order{2, Side::Buy, 100, 5}
    });

    check(result.accepted, "Matching event accepted");
    check(result.trades.size() == 1, "Matching generates one trade");

    if (!result.trades.empty())
    {
        check(result.trades[0].price == 100, "Trade has correct price");
        check(result.trades[0].quantity == 5, "Trade has correct quantity");
    }

    check(book.active_order_count() == 1, "Partial maker quantity remains");
}

void test_invalid_order()
{
    OrderBook book;
    EventProcessor processor(book);

    MarketEvent event = AddOrderEvent{
        Order{0, Side::Buy, 100, 10}
    };

    const auto result = processor.process(event);

    check(!result.accepted, "Invalid order rejected");
    check(!result.error.empty(), "Rejection contains error message");
    check(book.active_order_count() == 0, "Invalid order does not enter book");
}

void test_duplicate_order()
{
    OrderBook book;
    EventProcessor processor(book);

    processor.process(AddOrderEvent{
        Order{1, Side::Buy, 100, 10}
    });

    const auto result = processor.process(AddOrderEvent{
        Order{1, Side::Sell, 105, 10}
    });

    check(!result.accepted, "Duplicate order rejected");
    check(!result.error.empty(), "Duplicate rejection has reason");
    check(book.active_order_count() == 1, "Original order remains intact");
}

void test_cancellation()
{
    OrderBook book;
    EventProcessor processor(book);

    processor.process(AddOrderEvent{
        Order{10, Side::Buy, 100, 10}
    });

    const auto result = processor.process(
        CancelOrderEvent{10}
    );

    check(result.accepted, "Valid cancellation accepted");
    check(book.active_order_count() == 0, "Order removed from book");
}

void test_missing_cancellation()
{
    OrderBook book;
    EventProcessor processor(book);

    const auto result = processor.process(
        CancelOrderEvent{999}
    );

    check(!result.accepted, "Unknown cancellation rejected");
    check(!result.error.empty(), "Cancellation rejection has reason");
}

int main()
{
    std::cout << "\nTickForge Event Processor Tests\n\n";

    test_add_order();
    test_matching();
    test_invalid_order();
    test_duplicate_order();
    test_cancellation();
    test_missing_cancellation();

    std::cout << "\n==========================\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}
