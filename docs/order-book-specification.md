# TickForge: Order Book Specification

## 1. Objective

Implement a deterministic, single-instrument continuous limit
order book using price-time priority.

## 2. Order Model

Each order contains:

- Unique order ID
- Side (BUY or SELL)
- Limit price in integer ticks
- Positive quantity

## 3. Matching Rules

### Buy Order
Matches the lowest available ask when:
incoming buy price >= best ask price.

### Sell Order
Matches the highest available bid when:
incoming sell price <= best bid price.

### Priority
1. Better price has priority.
2. At equal prices, earlier arrival has priority.

### Execution Price
Trades execute at the resting maker order's price.

## 4. Partial Execution

An incoming order may execute against multiple resting orders.

The resting order quantity decreases by the executed quantity.

The incoming order continues until:
- Its remaining quantity becomes zero, or
- No compatible resting order remains.

## 5. Core Invariants

- No order has zero quantity.
- Order IDs are unique.
- No resting order has zero remaining quantity.
- Bid prices are maintained in descending order.
- Ask prices are maintained in ascending order.
- FIFO priority is preserved at each price level.
- Executed quantity never exceeds either order's remaining quantity.
- A trade executes at the maker's price.

## 6. Initial Scope

Included:
- Limit orders
- Partial fills
- Price-time priority
- Single instrument
- Deterministic processing

Excluded:
- Order cancellation
- Multiple instruments
- Exchange connectivity
- Network protocols
- Multi-threaded matching

## 7. Acceptance Criteria

- Correctly matches crossing orders.
- Preserves price-time priority.
- Supports multiple fills.
- Preserves unfilled quantity.
- Rejects invalid and duplicate orders.
- Passes automated unit tests.
