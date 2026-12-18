# TickForge

**A C++20 Limit Order Book and Market Execution Simulator**

TickForge is a deterministic, single-instrument market microstructure simulator built to explore exchange-style order matching, event processing, historical replay, and execution simulation.

## Features

- Price-time priority limit order book.
- Order insertion and cancellation.
- Partial and multi-level order matching.
- Market event processing.
- Deterministic event replay.
- CSV event persistence.
- Execution simulator with fill reports and VWAP.
- Performance benchmarking.
- Automated testing using CTest.

## Technology Stack

- C++20
- Standard Template Library (STL)
- CMake
- MSVC
- CTest

## Build

```powershell
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

## Test Results

**Latest verified result: 6/6 test suites passed.**

| Test suite | Coverage |
|---|---|
| OrderBookTests | Matching, cancellation, priority and invariants |
| MarketEventTests | Event representation |
| EventProcessorTests | Event processing |
| EventReplayTests | Event replay |
| MarketEventStoreTests | CSV persistence |
| ExecutionSimulatorTests | Full fills, partial fills and VWAP |

## Performance Benchmarks

Latest observed local benchmark:

- 100,000 operations per workload
- 1 warm-up run
- 5 measured runs
- Throughput measured in operations per second

| Workload | Median ops/s | Minimum ops/s | Maximum ops/s |
|---|---:|---:|---:|
| Order insertion | 1,162,135 | 856,255 | 1,506,031 |
| Order cancellation | 4,280,510 | 3,504,616 | 4,847,075 |
| Order matching | 1,596,643 | 1,585,412 | 1,634,438 |
| Mixed order flow | 1,304,242 | 1,092,255 | 1,739,230 |

### Mixed Workload

- Trades generated: 73,814
- Resting orders: 18,417
- Book invariants: PASS

These are machine-specific local measurements, not universal performance guarantees. Results depend on hardware, compiler, build configuration and system load. Throughput does not represent end-to-end exchange latency.

Run the benchmark:

```powershell
.\build\Release\order_book_benchmark.exe
```

## Architecture

- **OrderBook:** Maintains bid and ask levels and performs matching.
- **MarketEvent:** Represents add and cancel events.
- **EventProcessor:** Applies events to the order book.
- **EventReplay:** Replays ordered event sequences.
- **MarketEventStore:** Reads and writes CSV event data.
- **ExecutionSimulator:** Generates execution reports and calculates VWAP.

## Design Decisions

- Integer-based price and quantity accounting.
- FIFO queues within each price level.
- Ordered price levels for best-price selection.
- Hash-based order indexing for cancellation.
- Sequential deterministic event processing.

## Scope and Limitations

TickForge is a portfolio-scale market microstructure simulator.

It currently supports one instrument and sequential event processing. It does not implement live exchange connectivity, networking, multi-instrument trading, multithreaded matching or advanced market impact models.

## Author

C++ quantitative development and systems programming portfolio project.cd C:\Users\Anuj\tickforge
