# C++ systems engineering curriculum

Start with one instrument and one question. Given its recorded order events in arrival order, which orders are still active and how much remains on each? The first problem gives a small trace you can check by hand. You choose the representation, interface and tests. [First engineering problem](projects/order-book-replay/README.md) · [Current progress](progress.md)

## How the project advances

Work on one engineering problem at a time. Before starting, agree on the user or operational need, required behavior, relevant constraints, failure cases and what observable result would settle the question. For performance work, define the workload and the quantity being measured.

Make a prediction and try your design. Compare what happened with what you expected. When the difference exposes a gap, consult a focused resource, change the implementation or experiment, and check again. At review, discuss a decision that mattered, the evidence behind it, and where the conclusion might change. A hand-checked example can settle a correctness question. A throughput claim needs a reproducible measurement. Use as much of the cycle as the problem warrants.

At each handoff, the mentor proposes the next engineering objective and the evidence that would demonstrate it. Use the progression below as the default. Change the order or size of a problem when an observed limitation, an important gap or the learner’s interest gives a better reason to work on something else.

<a id="project-expansion-after-the-capstone"></a>

## Engineering progression

**Current objective.** Reconstruct open orders from typed events for one instrument. Its [problem contract](projects/order-book-replay/README.md) sets the acceptance criteria. The three candidates below build on that state. At handoff the mentor can split, reorder or replace them. For example, bring independent checking forward if two traces disagree about which order is open.

### Candidate 1 · What quantity is available at the best price?

A consumer wants the highest bid and lowest ask after each event, with the total remaining quantity at each quoted price. An empty side needs a recognizable result. This makes consistency between individual orders and price-level observations testable.

**Evidence.** With two bids of 3 and 5 units at 100 ticks and one at 99, the best bid shows 8 units at 100. Execute 2 units against the first bid and expect 6. Remove both bids at 100 and the best price moves to 99. Check what the other side shows throughout.

**Revisit at pickup.** Decide whether the consumer needs deeper levels and what should happen if a level total exceeds the supported quantity range. The original capstone has examples for both. [Replay queries](exercises/module-15-order-book-replay/README.md#queries)

### Candidate 2 · Can an operator replay a recording and locate a bad record?

An operator has a file from an incident. They need a reproducible final state and enough context to locate a rejected record. This introduces external input, the lifetime of parsed data, and the distinction between a bad event and an interrupted read.

**Evidence.** Replay a short recording with a malformed line between valid events. Check the reported line and reason, the treatment of later events, and the final counts and state. Try an unreadable file and verify the operator can distinguish that outcome from processing a recording to its end.

**Revisit at pickup.** Choose the smallest useful input format and settle the policy for continuing after an error. The archived parser and CLI contracts supply examples of diagnostics and exit behavior. [Parsing](exercises/module-12-error-handling/README.md) · [CLI integration](exercises/module-14-testable-maintainable-cpp/README.md)

### Candidate 3 · Would a replay error show up in a longer recording?

Two faulty replays can end with the same order count. Compare per-event outcomes and query results with an independent account of the expected state. Use repeatable workloads with different event mixes and active-order counts. This develops judgment about independent checks, coverage and how to reproduce a discrepancy.

**Evidence.** Repeat a sequence with partial fills, cancellations, ID reuse and rejected events. Check agreement after each event. Show that a changed expectation produces a mismatch and that someone else can reproduce the first disagreement from the input prefix.

**Revisit at pickup.** Identify which invariants the short examples already cover and which interactions justify a longer workload. Choose its size and mix from that gap. Save a representative workload for later capacity measurements. [Capstone checks](exercises/module-15-order-book-replay/README.md#check) · [Workload comparisons](exercises/module-08-memory-layout-cache-performance/README.md)

### Medium-term directions

| Capability | Scenario that would justify it | Evidence to look for |
|---|---|---|
| Multi-instrument correctness | An operator wants several instruments in one recording. | Interleave updates and verify that a change for one instrument leaves the others’ queries correct. [Event analytics](exercises/module-07-stl-algorithms-lambdas/README.md) |
| Capacity and data layout | Memory use or processing time exceeds a stated budget on a representative recording. | Measure throughput, memory and run-to-run variability. Locate the cost, evaluate a change and recheck equivalent results. |
| Live input and backpressure | A feed arrives in fragments and bursts that outpace the consumer. | Explain observed behavior during a burst, at disconnect and on shutdown. If concurrency helps meet the budget, verify ordering and resource bounds under load. |
| Persistence and recovery | Replay must resume after interruption, or a sender retries an event whose outcome it missed. | Interrupt at a known point and compare the recovered state with the intended history. Account for missing and repeated events. |
| Observability and maintainability | Another engineer must diagnose a delayed book or change the recording format. | Give them an incident to distinguish upstream delay from slow processing, or an older recording against which to check compatibility. |
| Distributed behavior | Independent consumers, failure isolation or a measured single-host limit motivates multiple processes or hosts. | Define the order and freshness a client can rely on. Interrupt communication and check client observations during the outage and after recovery. |

### Long-term capabilities

Aim to specify the guarantees a consumer needs, show that a system meets them on a representative workload, explain where time and memory go, and operate it through changes and partial failures. Eventually, use those skills to decide when work can safely run concurrently or across machines. Simulated trading infrastructure is one possible setting: follow market data through exchange connectivity and simulated order entry, then reconcile outstanding orders after a disconnect. The same capabilities apply to a recording service or another data-intensive system.

## First two weeks and weekly rhythm

Begin replay in the first engineering session. During the first two weeks, use Sunday reading or a focused investigation during engineering to revisit object lifetime, container invalidation, error handling or build tooling when the work calls for it. Carry remaining questions forward with the checkpoint.

The dashboard schedules Engineering, Foundations and Algorithms. The playbook gives the recurring week and its rationale. A scheduled block picks up the current objective and can end with an experiment, finding or open question. [Weekly rhythm](docs/LEARNING_PLAYBOOK.md#weekly-rhythm)

## Foundational reading

Start with the first reading objective. The mentor can redirect a reading block when a project result raises a more consequential question. Skip familiar material and keep building while a reading question is open.

**Starting point.** C++ work already provides evidence about RAII, value semantics and object lifetime. In Module 4, for example, the learner explained why a reference to a buffer object survives replacement of its storage while a pointer into the old allocation becomes invalid. The first objective extends that reasoning to standard containers. [Engineering evidence](progress.md#engineering-evidence)

The learner has read OSTEP’s virtualization and concurrency sections and previously studied networking with *A Top-Down Approach*. Use that background to investigate host and network behavior as replay expands. Revisiting networking chapters 1–5 remains planned. For Kafka and DDIA, the record establishes chapter priorities and leaves reading progress open. [Study background](context/README.md#background-and-preferences)

| Default order | Reading objective |
|---|---|
| 1. C++ state and lifetime | Use *A Tour of C++* on containers and resource management. For an ordinary container operation, predict which previously obtained references are still safe to use and explain why. |
| 2. Event streams | Use *Kafka: The Definitive Guide* chapters 1 and 4. Given two consumers and a recorded position, explain what each can replay and what ordering it can observe. |
| 3. System requirements and cost | Use *Designing Data-Intensive Applications* (DDIA) chapters 2 and 4. Turn a vague request for faster replay into a workload and measurement, then explain one storage trade-off it exposes. |
| 4. Networking and operating systems | Revisit *Computer Networking: A Top-Down Approach* chapters 1–5 selectively. Trace a delayed message from application to receiver. Revisit scheduling or persistence in *Operating Systems: Three Easy Pieces* when the explanation depends on host behavior. |
| 5. Reliability across components | Draw on remaining priority Kafka and DDIA selections. Given an acknowledgment followed by a crash, explain what the sender can conclude, what might recur after retry, and which guarantee would matter to a consumer. |

**Retained chapter priorities.** Kafka, 2nd ed. — P0 chapters 1, 3, 4, 6–8 and P1 chapters 9, 13, 14. DDIA, 2nd ed. — P0 chapters 2, 4–10, 12 and P1 chapters 1, 3, 13. Use these selections from the local systems-practice reading packs when choosing the next topic.

**Just-in-time references.** Use *Effective C++* for resource management and interface decisions, *Effective Modern C++* for deduction and move semantics, and *C++ Concurrency in Action* when shared work raises an ordering or shutdown question. Advanced templates, lock-free structures and hardware tuning can wait for a problem that merits depth.

**Retention.** Use brief spaced review for mechanisms worth recalling later. A verified engineering finding can become a question about a different workload or failure scenario. Keep an active blocker with the project until the learner has investigated it. [Practice from engineering work](../systems-practice/AUTHORING.md#practice-from-engineering-work)

## Modules

The old route placed fourteen modules before replay. It offered concrete contracts, useful sanitizer practice and review history, but also scheduled a second container implementation, separate replay components and a debugging/quiz cycle for most modules. The project can exercise these decisions on the same evolving code. Existing exercises, briefs and debugging materials stay available in their original directories.

| Earlier module | Evidence at transition and disposition |
|---|---|
| 1–3 · References, RAII, value semantics | Completed and archived in place. The progress log records ownership and lifetime practice, the owning array, reviewed fixes and debugging. Reuse those lessons when reasoning about replay state. |
| 4 · Moves and forwarding | Retain the accepted implementation checkpoint. Debugging and quiz finished. M04-006 remains deferred test evidence. |
| 5 · Templates and deduction | Park the unfinished formatter and its review findings. The recorded snapshot passed limited checks. Reopen the exercise by choice or consult its material for a concrete generic-programming problem. |
| 6–7 · Containers, iterators and algorithms | Integrate standard-library choices and lifetime reasoning into replay and its queries. Archive the bounded-vector and analytics assignments as references. |
| 8 · Layout and measurement | Integrate when a realistic workload makes cost worth investigating. Keep its measurement guidance for that comparison. |
| 9–10 · Compile-time computation and dispatch | Defer until a real constraint or variation in behavior makes a comparison useful. |
| 11 · Undefined behavior and debugging | Integrate into project failures and sanitizer investigations. Retain the standalone challenge spec for an explicitly requested debugging session. |
| 12–14 · Parsing, ownership APIs, build and test | Integrate error behavior and test/build basics from the first problem. Return to parser, component lifetime and packaging requirements when the project acquires those boundaries. |
| 15 · Replay capstone | Replace with the sustained project. The old spec supplies recorded-event semantics and candidate future workloads. Its file format, differential testing and performance study can each become a later problem. |

At the transition, Modules 6–15 contain plans and study material. The repository has no recorded implementations for those modules. The dated [progress record](progress.md) preserves the earlier reviews and open findings.

## Build rules

Use C++20 with `-Wall -Wextra -Wpedantic`. Run ordinary tests and an ASan/UBSan build for memory and undefined-behavior checks. Use optimized, unsanitized builds for performance comparisons and checks that work with `NDEBUG` in release tests. Legacy Modules 7–15 also specify `-Wconversion -Wshadow` and separation of reusable code from tests.
