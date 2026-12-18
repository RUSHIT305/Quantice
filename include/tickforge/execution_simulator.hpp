#pragma once

#include "tickforge/execution.hpp"
#include "tickforge/order_book.hpp"

namespace tickforge {

class ExecutionSimulator {
public:
    explicit ExecutionSimulator(OrderBook& book) noexcept;

    [[nodiscard]] ExecutionReport execute(
        const ExecutionRequest& request
    );

private:
    OrderBook& book_;
};

}
