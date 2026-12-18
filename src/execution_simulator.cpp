#include "tickforge/execution_simulator.hpp"

#include <stdexcept>

namespace tickforge {

ExecutionSimulator::ExecutionSimulator(OrderBook& book) noexcept
    : book_(book) {}

ExecutionReport ExecutionSimulator::execute(
    const ExecutionRequest& request
) {
    if (request.order_id == 0 ||
        request.limit_price <= 0 ||
        request.quantity == 0) {
        throw std::invalid_argument("Invalid execution request");
    }

    ExecutionReport report;
    report.order_id = request.order_id;
    report.requested_quantity = request.quantity;
    report.remaining_quantity = request.quantity;

    Order order{
        request.order_id,
        request.side,
        request.limit_price,
        request.quantity
    };

    const auto trades = book_.add_order(order);

    for (const auto& trade : trades) {
        report.fills.push_back({
            request.order_id,
            trade.price,
            trade.quantity
        });

        report.filled_quantity += trade.quantity;
        report.remaining_quantity -= trade.quantity;
    }

    if (report.filled_quantity > 0) {
        long double weighted_total = 0.0L;

        for (const auto& fill : report.fills) {
            weighted_total +=
                static_cast<long double>(fill.price) *
                static_cast<long double>(fill.quantity);
        }

        report.average_fill_price = static_cast<double>(
            weighted_total /
            static_cast<long double>(report.filled_quantity)
        );
    }

    return report;
}

}

