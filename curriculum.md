# C++ systems engineering curriculum

Start with one instrument and one question. Given its recorded order events in arrival order, which orders are still active and how much remains on each? The first problem gives a small trace you can check by hand. You choose the representation, interface and tests. [First engineering problem](projects/order-book-replay/README.md) · [Current progress](progress.md)

## How the project advances

Work on one engineering problem at a time. Before starting, agree on the user or operational need, required behavior, relevant constraints, failure cases and what observable result would settle the question. For performance work, define the workload and the quantity being measured.

Make a prediction and try your design. Compare what happened with what you expected. When the difference exposes a gap, consult a focused resource, change the implementation or experiment, and check again. At review, discuss a decision that mattered, the evidence behind it, and where the conclusion might change. A hand-checked example can settle a correctness question. A throughput claim needs a reproducible measurement. Use as much of the cycle as the problem warrants.

At each handoff, the mentor proposes the next engineering objective and the evidence that would demonstrate it. Use the progression below as the default. Change the order or size of a problem when an observed limitation, an important gap or the learner’s interest gives a better reason to work on something else.

<a id="project-expansion-after-the-capstone"></a>

## Engineering progression

| Capability | Scenario and observable outcome |
|---|---|
| 1. Reconstruct state correctly | Start with typed events for one instrument. After each accepted or rejected event, explain and verify which orders remain. |
| 2. Make replay usable by someone else | Once the state behavior holds, take a short recorded input from an operator. Reproduce the result on a second run and identify where a bad record affected replay. |
| 3. Characterize capacity | An operator has a larger recording or a time budget. Establish throughput, memory use and variability on a stated workload. Use the evidence to evaluate one change. |
| 4. Handle live input and load | A feed arrives in fragments and bursts. Show what happens when the consumer falls behind or disconnects. If shared or concurrent work becomes worthwhile, check ordering and shutdown against the single-threaded behavior. |
| 5. Recover across failures | A producer and consumer can fail independently. State which events a recovering consumer may have missed or seen twice, then test the guarantee under interruption and retry. |
| 6. Operate and evolve the system | Another engineer must distinguish a slow feed from a slow consumer and safely change one component. Use an incident scenario and a compatibility check to show they can do both. |

Each row gives the mentor a direction for a future problem. Specify the immediate problem when its starting state is known. Trading scenarios, including simulated order entry, can supply the motivating workload when useful.

## First two weeks and weekly rhythm

Begin replay in the first engineering session. Use up to two 90-minute foundation sessions over these first two weeks to refresh whichever basics the work brings into question. Good first candidates are object lifetime when data changes, standard container operations and invalidation, and how a caller observes an error. Use a normal and sanitized test run to revisit build tooling, undefined behavior and debugging on code you wrote. At the end of the second week, carry open questions into project work or the regular reading block. The bridge ends there.

Budget roughly **6–8 hours per week**. A 6½-hour week could hold two 2-hour engineering sessions, 90 minutes of foundations, and an hour of algorithms or interview practice. Scale loosely around 60/25/15. On a busy week, keep whichever project session fits and resume at your usual pace. Change the maintenance share when an interview or another concrete need warrants it.

## Foundational reading

The mentor supplies one reading objective alongside the engineering problem. Start with the first row during the two-week bridge, then follow the sequence below. Move on when you can explain the behavior in a fresh example. A brief discussion is enough. Skip familiar material and redirect a block when a project result raises a more consequential question.

| Default order | Reading objective |
|---|---|
| 1. C++ state and lifetime | Use *A Tour of C++* on containers and resource management. For an ordinary container operation, predict which previously obtained references are still safe to use and explain why. |
| 2. Event streams | Use *Kafka: The Definitive Guide* chapters 1 and 4. Given two consumers and a recorded position, explain what each can replay and what ordering it can observe. |
| 3. System requirements and cost | Use *Designing Data-Intensive Applications* (DDIA) chapters 2 and 4. Turn a vague request for faster replay into a workload and measurement, then explain one storage trade-off it exposes. |
| 4. Networking and operating systems | Revisit *Computer Networking: A Top-Down Approach* chapters 1–5 selectively. Trace a delayed message from application to receiver. Revisit scheduling or persistence in *Operating Systems: Three Easy Pieces* when the explanation depends on host behavior. |
| 5. Reliability across components | Draw on remaining priority Kafka and DDIA selections. Given an acknowledgment followed by a crash, explain what the sender can conclude, what might recur after retry, and which guarantee would matter to a consumer. |

**Retained chapter priorities.** Kafka, 2nd ed. — P0 chapters 1, 3, 4, 6–8 and P1 chapters 9, 13, 14. DDIA, 2nd ed. — P0 chapters 2, 4–10, 12 and P1 chapters 1, 3, 13. Use these selections from the local systems-practice reading packs when choosing the next topic.

**Just-in-time references.** Use *Effective C++* for resource management and interface decisions, *Effective Modern C++* for deduction and move semantics, and *C++ Concurrency in Action* when shared work raises an ordering or shutdown question. Advanced templates, lock-free structures and hardware tuning can wait for a problem that merits depth.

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
