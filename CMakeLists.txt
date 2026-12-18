cmake_minimum_required(VERSION 3.20)

project(TickForge
    VERSION 0.1.0
    DESCRIPTION "A C++20 market microstructure and execution simulator"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(tickforge_core
    src/order_book.cpp
)

target_include_directories(tickforge_core
    PUBLIC include
)

add_executable(tickforge
    src/main.cpp
)

target_link_libraries(tickforge
    PRIVATE tickforge_core
)
