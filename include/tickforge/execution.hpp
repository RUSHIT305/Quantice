#pragma once

#include "tickforge/order_book.hpp"

#include <cstdint>
#include <vector>

namespace tickforge {

struct ExecutionRequest {
    OrderId order_id;
    Side side;
    Price limit_price;
    Quantity quantity;
};

struct Fill {
    OrderId order_id;
    Price price;
    Quantity quantity;
};

struct ExecutionReport {
    OrderId order_id = 0;
    Quantity requested_quantity = 0;
    Quantity filled_quantity = 0;
    Quantity remaining_quantity = 0;

    double average_fill_price = 0.0;

    std::vector<Fill> fills;

    [[nodiscard]] bool fully_filled() const noexcept {
        return remaining_quantity == 0;
    }

    [[nodiscard]] bool partially_filled() const noexcept {
        return filled_quantity > 0 && remaining_quantity > 0;
    }
};

}

