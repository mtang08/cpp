# Learning goals and background

Last updated 2026-12-01.

Develop the judgment to design, build, measure and evolve data-intensive systems independently. C++20 is the implementation language. Operating systems, networking, concurrency, distributed systems and architecture support that work. Relevant settings include engineering at Bloomberg, a future trading-infrastructure role and a startup.

## Background and preferences

- New grad SWE with professional Go and React experience. Comfortable with C++ classes, pointers and basic STL. Keep explanations C++-native.
- Already read the virtualization and concurrency portions of *Operating Systems: Three Easy Pieces*. Previously did well in a course using *Computer Networking: A Top-Down Approach* and plans to revisit its first five chapters.
- Enjoys infrastructure ownership, especially market-data correctness, order handling, disconnects, recovery and behavior under load. Exchange connectivity and platform engineering are particularly appealing. Trading-facing execution work is also of interest.
- Usually more interested in application behavior at millisecond scales than in nanosecond tuning. Let a workload establish the performance target. Kernel programming and hardware interfaces can be explored later.
- Prefers a complete problem up front, independent implementation, and specific feedback on request. Keep learner instructions concise. ChatGPT Instant serves quick concept discussions. Codex handles repository work, builds and reviews.

## Study direction

Start the C++ project with single-instrument order-book replay. It draws on an existing contract and keeps the learner responsible for design and implementation from the first session. Use a structured progression with flexible execution. The mentor proposes one engineering objective and one parallel reading objective, then adapts them using evidence from the work. The learner owns design and implementation. The current plan sets the foundation time box, book priorities and weekly rhythm. [Curriculum](../curriculum.md) · [Progress and evidence](../progress.md) · [Mentorship instructions](../AGENTS.md)

## November project decisions

The earlier plan targeted a move into a C++ systems role at a quant firm around February 2028. The internal team switch had its own preparation workflow. HRT's Core Markets and Options Trading Accel roles illustrated two areas of interest. Interview practice was mostly paused until about July 2027 in that plan. The current [weekly rhythm](../docs/LEARNING_PLAYBOOK.md#weekly-rhythm) includes NeetCode topic blocks, contests and flexible Sunday practice. The learner brings substantial LeetCode and competitive programming experience.

The October and November roadmap envisioned replay after the C++ modules, then a thin crypto paper-trading system, simulated exchange connectivity, order entry, recovery and eventually a second asset class. These remain possible scenarios. Choose among them as a real need emerges. C++ remains central, and Python is available for offline analysis if needed.
