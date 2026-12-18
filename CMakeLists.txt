cmake_minimum_required(VERSION 3.20)

project(TickForge
    VERSION 0.1.0
    DESCRIPTION "C++20 Market Microstructure Simulator"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(tickforge_core
    src/order_book.cpp
    src/market_event.cpp
    src/event_processor.cpp
    src/event_replay.cpp
    src/market_event_store.cpp
    src/execution_simulator.cpp
)

target_include_directories(tickforge_core
    PUBLIC include
)

add_executable(tickforge
    src/main.cpp
)

target_link_libraries(tickforge PRIVATE tickforge_core)

add_executable(order_book_benchmark
    benchmarks/order_book_benchmark.cpp
)

target_link_libraries(order_book_benchmark
    PRIVATE tickforge_core
)
enable_testing()

add_executable(order_book_tests
    tests/order_book_tests.cpp
)

target_link_libraries(order_book_tests
    PRIVATE tickforge_core
)

add_test(NAME OrderBookTests COMMAND order_book_tests)


add_executable(market_event_tests
    tests/market_event_tests.cpp
)

target_link_libraries(market_event_tests
    PRIVATE tickforge_core
)

add_test(NAME MarketEventTests COMMAND market_event_tests)

add_executable(event_processor_tests
    tests/event_processor_tests.cpp
)

target_link_libraries(event_processor_tests
    PRIVATE tickforge_core
)

add_test(NAME EventProcessorTests COMMAND event_processor_tests)

add_executable(event_replay_tests
    tests/event_replay_tests.cpp
)

target_link_libraries(event_replay_tests
    PRIVATE tickforge_core
)

add_test(NAME EventReplayTests COMMAND event_replay_tests)

add_executable(market_event_store_tests
    tests/market_event_store_tests.cpp
)

target_link_libraries(market_event_store_tests
    PRIVATE tickforge_core
)

add_test(NAME MarketEventStoreTests COMMAND market_event_store_tests)


add_executable(execution_simulator_tests
    tests/execution_simulator_tests.cpp
)

target_link_libraries(execution_simulator_tests
    PRIVATE tickforge_core
)

add_test(NAME ExecutionSimulatorTests COMMAND execution_simulator_tests)
