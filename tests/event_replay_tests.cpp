#include "tickforge/event_replay.hpp"

#include <iostream>
#include <string_view>
#include <vector>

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

std::vector<MarketEvent> create_test_events()
{
    return {
        AddOrderEvent{Order{1, Side::Sell, 100, 10}},
        AddOrderEvent{Order{2, Side::Buy, 100, 4}},
        CancelOrderEvent{1},
        CancelOrderEvent{99},
        AddOrderEvent{Order{0, Side::Buy, 100, 5}}
    };
}

void test_replay_summary()
{
    OrderBook book;
    EventProcessor processor(book);
    EventReplay replay(processor, book);

    const auto events = create_test_events();
    const ReplaySummary summary = replay.replay(events);

    check(summary.total_events == 5, "Total event count");
    check(summary.accepted_events == 3, "Accepted event count");
    check(summary.rejected_events == 2, "Rejected event count");
    check(summary.total_trades == 1, "Generated trade count");
    check(summary.active_orders == 0, "Final active order count");
}

void test_empty_replay()
{
    OrderBook book;
    EventProcessor processor(book);
    EventReplay replay(processor, book);

    const std::vector<MarketEvent> events;
    const ReplaySummary summary = replay.replay(events);

    check(summary.total_events == 0, "Empty replay processes zero events");
    check(summary.accepted_events == 0, "Empty replay accepts zero events");
    check(summary.rejected_events == 0, "Empty replay rejects zero events");
    check(summary.total_trades == 0, "Empty replay generates zero trades");
    check(summary.active_orders == 0, "Empty replay leaves book empty");
}

void test_deterministic_replay()
{
    const auto events = create_test_events();

    OrderBook first_book;
    EventProcessor first_processor(first_book);
    EventReplay first_replay(first_processor, first_book);

    OrderBook second_book;
    EventProcessor second_processor(second_book);
    EventReplay second_replay(second_processor, second_book);

    const ReplaySummary first = first_replay.replay(events);
    const ReplaySummary second = second_replay.replay(events);

    check(
        first.total_events == second.total_events &&
        first.accepted_events == second.accepted_events &&
        first.rejected_events == second.rejected_events &&
        first.total_trades == second.total_trades &&
        first.active_orders == second.active_orders,
        "Identical event sequences produce identical summaries"
    );

    check(
        first_book.validate() && second_book.validate(),
        "Both replayed books satisfy invariants"
    );
}

void test_replay_preserves_event_order()
{
    OrderBook book;
    EventProcessor processor(book);
    EventReplay replay(processor, book);

    const std::vector<MarketEvent> events = {
        AddOrderEvent{Order{10, Side::Buy, 100, 5}},
        CancelOrderEvent{10},
        CancelOrderEvent{10}
    };

    const ReplaySummary summary = replay.replay(events);

    check(summary.total_events == 3, "All ordered events processed");
    check(summary.accepted_events == 2, "First add and cancel accepted");
    check(summary.rejected_events == 1, "Second cancellation rejected");
    check(summary.active_orders == 0, "Final book is empty");
}

int main()
{
    std::cout << "\nTickForge Event Replay Tests\n\n";

    test_replay_summary();
    test_empty_replay();
    test_deterministic_replay();
    test_replay_preserves_event_order();

    std::cout << "\n==========================\n";
    std::cout << "Passed: " << passed << '\n';
    std::cout << "Failed: " << failed << '\n';

    return failed == 0 ? 0 : 1;
}
