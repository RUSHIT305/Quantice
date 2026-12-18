#include "tickforge/market_event.hpp"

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

void test_add_order_event()
{
    MarketEvent event = AddOrderEvent{
        Order{1, Side::Buy, 100, 10}
    };

    check(
        std::holds_alternative<AddOrderEvent>(event),
        "Add order event stores correct variant"
    );

    const auto* add = std::get_if<AddOrderEvent>(&event);

    check(
        add != nullptr && add->order.id == 1,
        "Add order event preserves order ID"
    );

    check(
        add != nullptr && add->order.price == 100,
        "Add order event preserves price"
    );

    check(
        event_type_name(event) == "ADD_ORDER",
        "Add order event type name"
    );
}

void test_cancel_order_event()
{
    MarketEvent event = CancelOrderEvent{42};

    check(
        std::holds_alternative<CancelOrderEvent>(event),
        "Cancel event stores correct variant"
    );

    const auto* cancel = std::get_if<CancelOrderEvent>(&event);

    check(
        cancel != nullptr && cancel->order_id == 42,
        "Cancel event preserves order ID"
    );

    check(
        event_type_name(event) == "CANCEL_ORDER",
        "Cancel event type name"
    );
}

void test_event_replacement()
{
    MarketEvent event = AddOrderEvent{
        Order{10, Side::Sell, 105, 5}
    };

    event = CancelOrderEvent{10};

    check(
        std::holds_alternative<CancelOrderEvent>(event),
        "Variant supports event replacement"
    );

    check(
        event_type_name(event) == "CANCEL_ORDER",
        "Event type name updates after replacement"
    );
}

int main()
{
    std::cout << "\nTickForge Market Event Tests\n\n";

    test_add_order_event();
    test_cancel_order_event();
    test_event_replacement();

    std::cout << "\n==========================\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}
