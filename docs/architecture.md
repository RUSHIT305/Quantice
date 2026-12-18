# Quantice Architecture

## Overview

Quantice is a deterministic, single-instrument limit order book and
market microstructure simulator.

The system separates order-book state management, market-event
processing, event replay, CSV persistence, and execution simulation.

## Component diagram

```mermaid
flowchart TD
    A[Order Input] --> B[OrderBook]
    B --> C[Price Levels]
    C --> D[Bid Side]
    C --> E[Ask Side]

    F[Market Events] --> G[EventProcessor]
    G --> B

    H[Historical Events] --> I[EventReplay]
    I --> G

    J[CSV Event Data] <--> K[MarketEventStore]
    K --> I

    B --> L[Trade Results]
    L --> M[ExecutionSimulator]
    M --> N[Execution Reports and VWAP]
```

## Core components

| Component | Responsibility |
|---|---|
| OrderBook | Maintains bids, asks, matching, cancellation and book invariants |
| MarketEvent | Represents add-order and cancel-order events |
| EventProcessor | Applies market events to the order book |
| EventReplay | Replays an ordered sequence of events deterministically |
| MarketEventStore | Reads and writes market events in CSV format |
| ExecutionSimulator | Produces execution reports and calculates VWAP |

## Order-book data structures

The order book uses:

- `std::map` for ordered price levels.
- `std::list` for FIFO order queues at each price level.
- `std::unordered_map` for locating active orders by ID.
- `std::unordered_set` for tracking previously used order IDs.

Bid levels are ordered from highest to lowest price.
Ask levels are ordered from lowest to highest price.

At the same price level, orders retain arrival order.

## Matching semantics

1. Incoming buy orders match the lowest available ask when prices cross.
2. Incoming sell orders match the highest available bid when prices cross.
3. Better prices have priority.
4. Earlier orders have priority at equal prices.
5. Trades execute at the resting maker order's price.
6. Partial quantities remain available until filled or cancelled.

## Complexity considerations

Let:

- `P` be the number of distinct price levels.
- `K` be the number of resting orders visited during an operation.

| Operation | Data-structure consideration |
|---|---|
| Price-level lookup or insertion | O(log P) |
| Append to an existing FIFO queue | O(1) |
| Active order lookup | Average O(1) |
| Locate and erase an order from its list | Average O(1), once located |
| Remove an empty price level | O(log P) |
| Best-price lookup | O(1) using the ordered map's first element |

These are data-structure costs, not complete worst-case complexity guarantees
for every public operation. Matching cost depends on the number of resting
orders and price levels traversed.

## Processing model

Event processing and replay are sequential and deterministic.
The project does not currently implement concurrent matching or live exchange
connectivity.

## Design constraints

- Integer price ticks and quantities.
- One instrument.
- Deterministic event ordering.
- FIFO priority within each price level.
- Explicit validation of order-book invariants.

See [order-book-specification.md](order-book-specification.md) for matching
rules and acceptance criteria.