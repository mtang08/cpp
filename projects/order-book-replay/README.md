# Order-book replay

## Problem 1 — Reconstruct the open orders

A market-data recording tells you when orders arrived, traded, or were canceled. Someone investigating a discrepancy wants to stop the replay after any event and ask, “Was order 41 still open? If so, how much was left?” Build the C++20 component that can answer that question for one instrument.

### Event contract

Start empty. Process a sequence of typed events in the order supplied. You may construct the events directly in a test. Assume IDs, prices in ticks, and quantities in units are positive integers representable in 64 unsigned bits. Each side is buy or sell.

| Event | Effect |
|---|---|
| Add an ID, side, price and quantity | Open an order with those values. Reject an ID already active. A removed ID can be used again. |
| Execute a quantity against an ID | Subtract that quantity from the order. Remove the order when fully executed. Reject an unknown ID or a quantity greater than the amount remaining. |
| Cancel an ID | Remove the order and its entire remaining quantity. Reject an unknown ID. |

Each event has an observable accepted or rejected outcome. A rejection preserves every active order, and replay continues. Trades occur only on recorded executions, even when buy and sell prices overlap.

After any prefix, including an empty one, a caller can obtain the active order count and look up any ID. A lookup yields the side, price and remaining quantity, or an explicit indication that the ID is absent. Replaying the same prefix from empty must give the same outcomes and answers. Choose the interface and representation yourself.

### Milestones

1. **Two open orders.** Get a runnable check to pass for the first three rows below. From empty through both adds, verify each outcome, count and lookup.
2. **Partial execution and rejection.** Reproduce the next two rows. After the attempted execution of six units, order 41 still has five and order 72 still has three.
3. **Removal and reuse.** Reproduce the last three rows, then check the remaining rejection cases below. Run the full set in normal and sanitized builds.

### Acceptance

This small recording illustrates the expected observations. The descriptions are fixture data you can express directly in C++.

| Event | Outcome | Active | Order 41 | Order 72 |
|---|---|---:|---|---|
| Start | — | 0 | absent | absent |
| Add 41, buy, 100 ticks, 8 units | Accepted | 1 | buy 100 × 8 | absent |
| Add 72, sell, 100 ticks, 3 units | Accepted | 2 | buy 100 × 8 | sell 100 × 3 |
| Execute 3 against 41 | Accepted | 2 | buy 100 × 5 | sell 100 × 3 |
| Execute 6 against 41 | Rejected | 2 | buy 100 × 5 | sell 100 × 3 |
| Cancel 72 | Accepted | 1 | buy 100 × 5 | absent |
| Execute 5 against 41 | Accepted | 0 | absent | absent |
| Add 41, sell, 99 ticks, 1 unit | Accepted | 1 | sell 99 × 1 | absent |

Use runnable checks to reproduce these observations. Also exercise a duplicate add with different order details, an execution against an unknown ID, and a cancellation of an already removed order. Check the affected and unaffected orders across rejections. Run the checks in a normal build and with ASan/UBSan. This first workload fits in memory and has no latency target.

### Retrospective

Which check would catch a replay that got the final count right but corrupted an order earlier? What did your choice of representation make easy, and what change in the workload would make you reconsider it?
