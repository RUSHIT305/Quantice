#include "tickforge/market_event_store.hpp"

#include <charconv>
#include <fstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <variant>
#include <vector>

namespace tickforge {
namespace {

constexpr std::string_view HEADER =
    "event_type,order_id,side,price,quantity";

std::vector<std::string_view> split_fields(std::string_view line) {
    std::vector<std::string_view> fields;
    std::size_t start = 0;

    while (true) {
        const auto comma = line.find(',', start);

        if (comma == std::string_view::npos) {
            fields.push_back(line.substr(start));
            break;
        }

        fields.push_back(line.substr(start, comma - start));
        start = comma + 1;
    }

    return fields;
}

template <typename T>
T parse_integer(std::string_view value,
                std::size_t row,
                std::string_view field_name) {
    T result{};

    const auto [ptr, error] =
        std::from_chars(value.data(), value.data() + value.size(), result);

    if (value.empty() || error != std::errc{} ||
        ptr != value.data() + value.size()) {
        throw std::runtime_error(
            "CSV row " + std::to_string(row) +
            ": invalid " + std::string(field_name)
        );
    }

    return result;
}

} // namespace

void MarketEventStore::write_csv(
    const std::filesystem::path& path,
    const std::vector<MarketEvent>& events) {

    std::ofstream file(path, std::ios::out | std::ios::trunc);

    if (!file) {
        throw std::runtime_error("Unable to open CSV file for writing");
    }

    file << HEADER << '\n';

    for (const auto& event : events) {
        std::visit([&file](const auto& value) {
            using T = std::decay_t<decltype(value)>;

            if constexpr (std::is_same_v<T, AddOrderEvent>) {
                const auto& order = value.order;

                file << "ADD,"
                     << order.id << ','
                     << (order.side == Side::Buy ? "BUY" : "SELL") << ','
                     << order.price << ','
                     << order.quantity << '\n';
            } else {
                file << "CANCEL,"
                     << value.order_id
                     << ",,,\n";
            }
        }, event);
    }

    if (!file) {
        throw std::runtime_error("Failed while writing CSV file");
    }
}

std::vector<MarketEvent> MarketEventStore::read_csv(
    const std::filesystem::path& path) {

    std::ifstream file(path);

    if (!file) {
        throw std::runtime_error("Unable to open CSV file for reading");
    }

    std::string line;

    if (!std::getline(file, line) || line != HEADER) {
        throw std::runtime_error("Invalid or missing CSV header");
    }

    std::vector<MarketEvent> events;
    std::size_t row = 1;

    while (std::getline(file, line)) {
        ++row;

        if (line.empty()) {
            continue;
        }

        const auto fields = split_fields(line);

        if (fields.size() != 5) {
            throw std::runtime_error(
                "CSV row " + std::to_string(row) +
                ": expected exactly 5 fields"
            );
        }

        const auto order_id =
            parse_integer<OrderId>(fields[1], row, "order_id");

        if (fields[0] == "ADD") {
            Side side;

            if (fields[2] == "BUY") {
                side = Side::Buy;
            } else if (fields[2] == "SELL") {
                side = Side::Sell;
            } else {
                throw std::runtime_error(
                    "CSV row " + std::to_string(row) +
                    ": invalid side"
                );
            }

            const auto price =
                parse_integer<Price>(fields[3], row, "price");

            const auto quantity =
                parse_integer<Quantity>(fields[4], row, "quantity");

            events.emplace_back(
                AddOrderEvent{Order{order_id, side, price, quantity}}
            );
        } else if (fields[0] == "CANCEL") {
            if (!fields[2].empty() ||
                !fields[3].empty() ||
                !fields[4].empty()) {
                throw std::runtime_error(
                    "CSV row " + std::to_string(row) +
                    ": CANCEL events must have empty side, price and quantity"
                );
            }

            events.emplace_back(CancelOrderEvent{order_id});
        } else {
            throw std::runtime_error(
                "CSV row " + std::to_string(row) +
                ": unknown event type"
            );
        }
    }

    if (file.bad()) {
        throw std::runtime_error("Failed while reading CSV file");
    }

    return events;
}

} // namespace tickforge
