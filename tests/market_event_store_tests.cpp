#include "tickforge/market_event_store.hpp"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <variant>
#include <vector>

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
    const auto path =
        std::filesystem::temp_directory_path() / "tickforge_event_store_test.csv";

    const std::vector<MarketEvent> events{
        AddOrderEvent{Order{1, Side::Buy, 100, 10}},
        AddOrderEvent{Order{2, Side::Sell, 105, 5}},
        CancelOrderEvent{1}
    };

    try {
        MarketEventStore::write_csv(path, events);
        const auto loaded = MarketEventStore::read_csv(path);

        check(loaded.size() == events.size(), "CSV round-trip event count");

        bool first_valid = false;
        bool second_valid = false;
        bool third_valid = false;

        if (loaded.size() == 3) {
            if (const auto* event = std::get_if<AddOrderEvent>(&loaded[0])) {
                first_valid = event->order.id == 1 &&
                    event->order.side == Side::Buy &&
                    event->order.price == 100 &&
                    event->order.quantity == 10;
            }

            if (const auto* event = std::get_if<AddOrderEvent>(&loaded[1])) {
                second_valid = event->order.id == 2 &&
                    event->order.side == Side::Sell &&
                    event->order.price == 105 &&
                    event->order.quantity == 5;
            }

            if (const auto* event = std::get_if<CancelOrderEvent>(&loaded[2])) {
                third_valid = event->order_id == 1;
            }
        }

        check(first_valid, "BUY order CSV round-trip");
        check(second_valid, "SELL order CSV round-trip");
        check(third_valid, "Cancellation CSV round-trip");

        std::filesystem::remove(path);

        std::cout << "\nPassed: " << passed
                  << "\nFailed: " << failed << '\n';

        return failed == 0 ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << "[ERROR] " << error.what() << '\n';
        return 1;
    }
}
