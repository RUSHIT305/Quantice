#pragma once

#include "quantice/execution.hpp"
#include "quantice/order_book.hpp"

namespace quantice {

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
