#pragma once

#include "tickforge/market_event.hpp"

#include <filesystem>
#include <vector>

namespace tickforge {

class MarketEventStore {
public:
    static void write_csv(
        const std::filesystem::path& path,
        const std::vector<MarketEvent>& events
    );

    [[nodiscard]] static std::vector<MarketEvent> read_csv(
        const std::filesystem::path& path
    );
};

}
