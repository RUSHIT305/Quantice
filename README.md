# Quantice

**A C++20 limit order book and market microstructure simulator.**

[![C++ CI](https://github.com/RUSHIT305/Quantice/actions/workflows/ci.yml/badge.svg)](https://github.com/RUSHIT305/Quantice/actions/workflows/ci.yml)

Quantice is a deterministic, single-instrument market microstructure
simulator built to explore exchange-style order matching, event processing,
historical replay, persistence, and execution simulation.

The project focuses on correctness, explicit invariants, data-structure
selection, and reproducible performance measurement.

## Features

- Price-time priority limit order book.
- Order insertion and cancellation.
- Partial and multi-level order matching.
- Maker-price trade execution.
- Best bid, best ask, spread, and market depth.
- Market event processing.
- Deterministic event replay.
- CSV event persistence.
- Execution reports and VWAP calculation.
- Order-book invariant validation.
- Performance benchmarks.
- Automated tests using CTest.

## Technology

- C++20
- Standard Template Library
- CMake
- CTest
- MSVC / GCC-compatible CMake build configuration

## Architecture

The codebase separates order-book state management from event processing,
event replay, persistence, and execution simulation.

```text
Quantice/
├── .github/
│   └── workflows/
│       └── ci.yml
├── benchmarks/
├── docs/
│   ├── architecture.md
│   └── order-book-specification.md
├── include/
│   └── quantice/
├── src/
├── tests/
├── CMakeLists.txt
└── README.md
```

See [Architecture and Design](docs/architecture.md) for the component diagram,
data structures, processing model, and complexity considerations.

## Build

Requirements:

- CMake 3.20 or newer
- A compiler with C++20 support
- Git

### Configure

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

### Build

```bash
cmake --build build --config Release --parallel
```

### Run tests

```bash
ctest --test-dir build -C Release --output-on-failure
```

## Test coverage

The project contains six CTest suites.

| Test suite | Coverage |
|---|---|
| OrderBookTests | Matching, cancellation, priority and invariants |
| MarketEventTests | Event representation |
| EventProcessorTests | Event processing |
| EventReplayTests | Deterministic event replay |
| MarketEventStoreTests | CSV persistence |
| ExecutionSimulatorTests | Full fills, partial fills and VWAP |

Latest locally verified result before CI integration: **6/6 test suites passed**.

GitHub Actions is configured to build and test the project on Ubuntu and
Windows for pushes and pull requests to `main`.

## Performance benchmarks

Latest observed local benchmark:

- 100,000 operations per workload
- 1 warm-up run
- 5 measured runs
- Throughput reported in operations per second

| Workload | Median ops/s | Minimum ops/s | Maximum ops/s |
|---|---:|---:|---:|
| Order insertion | 1,574,431 | 1,194,471 | 1,602,980 |
| Order cancellation | 4,661,722 | 4,485,311 | 4,939,540 |
| Order matching | 1,536,896 | 1,356,287 | 1,631,707 |
| Mixed order flow | 1,783,949 | 1,382,426 | 1,823,034 |

Mixed workload observations:

- Trades generated: 73,814
- Resting orders: 18,417
- Book invariants: PASS

These are machine-specific local measurements, not universal performance
guarantees. Results depend on hardware, compiler, build configuration, and
system load. Throughput does not represent end-to-end exchange latency.

### Run benchmark

Windows:

```powershell
.\build\Release\order_book_benchmark.exe
```

Linux:

```bash
./build/order_book_benchmark
```

## Design decisions

- Integer-based price and quantity accounting.
- Ordered price levels using `std::map`.
- FIFO order queues using `std::list`.
- Hash-based active-order indexing.
- Tracking of previously used order IDs.
- Sequential deterministic event processing.
- Explicit order-book invariant validation.

## Scope and limitations

Quantice is a portfolio-scale market microstructure simulator.

Current scope:

- One instrument.
- Sequential event processing.
- Limit orders and cancellations.
- Deterministic matching and event replay.

Not implemented:

- Live exchange connectivity.
- Network protocols.
- Multi-instrument trading.
- Multithreaded matching.
- Advanced market impact models.
- Production exchange latency guarantees.

## Documentation

- [Order Book Specification](docs/order-book-specification.md)
- [Architecture and Design](docs/architecture.md)

## Author

C++ quantitative development and systems programming portfolio project.