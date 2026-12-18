#include "tickforge/order_book.hpp"

#include <iostream>

int main() {

    tickforge::OrderBook book;

    using namespace tickforge;

    const auto sell_trades = book.add_order({
        1, Side::Sell, 10100, 100
    });

    const auto buy_trades = book.add_order({
        2, Side::Buy, 10200, 60
    });

    std::cout << "TickForge Market Simulator\n";
    std::cout << "===========================\n";

    std::cout << "Sell orders resting: "
              << sell_trades.size() << '\n';

    std::cout << "Trades executed: "
              << buy_trades.size() << '\n';

    for (const auto& trade : buy_trades) {

        std::cout << "Trade: Maker=" << trade.maker_id
                  << " Taker=" << trade.taker_id
                  << " Price=" << trade.price
                  << " Quantity=" << trade.quantity
                  << '\n';
    }

    std::cout << "Active orders: "
              << book.active_order_count() << '\n';

    return 0;
}
