# Module 15 brief — Order-Book Replay Application (capstone)

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

This is the first version of the project the rest of the roadmap grows from: the feed simulator, order entry, concurrency and recovery milestones in [curriculum.md](../../curriculum.md#project-expansion-after-the-capstone) all build on the book, its error contract and its tests. The skill is integration. You choose the containers and interfaces, state the invariants and complexity, and then show they hold with transition tests, a differential test against a reference model, sanitizers and measurements. Most of Modules 6–14 come back: container tradeoffs (6), algorithms and borrowed views (7), measurement (8), dispatch choices (10), debugging method (11), result types and parsing (12), ownership (13) and packaging (14). The README asks you to defend your choices in a short design note. This brief asks the questions that note has to answer and does not answer them.

### The task in brief

- **Design note first** ([Goal](README.md#goal)): public operations, storage and index choices, ownership, invariants, expected complexity and errors, written before implementation. At the end, cut it down to choices, complexity, measured results, limitations and one next extension ([Performance and completion](README.md#performance-and-completion)).
- **Input** ([Input contract](README.md#input-contract)): three record kinds (`ADD`, `CANCEL`, `EXECUTE`), whitespace and line-ending rules, numeric range `[1, UINT64_MAX]`, one-based line numbers, owning parsed records. The grammar is the one Module 12 parsed.
- **State** ([State transitions](README.md#state-transitions)): add, remove and reduce orders. Track aggregate remaining quantity per side and price, reject level overflow, remove empty levels. Invalid events change nothing and produce a diagnostic. Crossed books are allowed. No matching.
- **Queries** ([Queries](README.md#queries)): active count, lookup by ID, best bid and best ask with aggregate quantity, and top N levels per side. Each needs an explicit result for "unknown" or "empty". You choose value or view returns and document invalidation for views.
- **CLI and packaging** ([CLI and packaging](README.md#cli-and-packaging)): `replay <input-file>`, a deterministic summary in a format you document, diagnostics on stderr, exit codes 0/1/2 with operational failure taking precedence. A library, CLI and tests built with CMake/CTest in debug, ASan/UBSan and release configurations, with test checks still active in release.
- **Evidence** ([Check](README.md#check)): transition and boundary tests, parser and CLI fixtures, a reference model with seeded differential tests that record failing seeds and prefixes, and workloads measured in two parts (state processing alone, then end to end), followed by one change backed by profiling evidence.

### Decisions you own

No recommendation here; the review and the design note will ask you to justify your choices.

1. **Book interface.** How events enter the book (one operation taking a typed event, or one per kind) and what each returns. Dimensions: how the CLI and the differential test drive it, how you add a fourth event kind later, how readable the call sites are.
2. **Order storage by ID.** Container and the contents of an order record. Dimensions: lookup cost, memory per order, what CANCEL and EXECUTE must find from an ID alone, ID reuse.
3. **Price-level storage per side.** Container, ordering, and what a level holds (aggregate only, or its orders too). Dimensions: best-price cost, top-N cost, insert and removal cost, memory, what later milestones might need.
4. **Keeping order and level data consistent.** How the structures refer to each other (keys, iterators, pointers or nothing) and which invariants you state. Dimensions: invalidation exposure, update cost, how you check the invariants in tests.
5. **Arithmetic and types.** Types for IDs, prices, quantities, aggregates and counts, and when the overflow check runs relative to any mutation. Dimensions: correctness at `UINT64_MAX`, `-Wconversion` noise, clarity.
6. **Outcomes and diagnostics for invalid events.** Representation (enum, struct, variant, exception) and what a diagnostic carries. Who formats the text: the library or the CLI. Which reason you report when more than one applies.
7. **Query results.** Value or borrowed returns, how you represent "unknown ID" and "empty side", and the shape of top N. Dimensions: copying cost, lifetime and invalidation, whether internals leak through the interface.
8. **Resource-failure behavior.** The exception guarantee you document for each book operation, what happens to processing after an allocation failure partway through an update, and where `noexcept` goes.
9. **Ownership and reuse.** Who owns the book, parser, line source and output. Whether your Module 12 parser and Module 13 session fit this contract as they are, need changes, or get replaced.
10. **CLI output and exit status.** Summary format, how the exit code is computed, how you detect input and output failures, and what (if anything) is printed after an operational failure.
11. **Project layout and build.** Targets and dependency direction, configuration instructions, how test checks survive `NDEBUG`, and how CLI tests assert an exact exit code.
12. **Reference model.** How simple it is, how it stays independent of the production code, and what it derives on demand.
13. **Differential test design.** Event and value distributions, how invalid typed events are produced, what is compared after each event, how seeds and prefixes are recorded and replayed, and across which platforms results must reproduce.
14. **Workloads and measurement.** Sizes, mixes, how active-order count is controlled, what each timed region contains, which memory figure you report, and how you show variability.
15. **The one change you investigate.** How you pick it from evidence, how you recheck equivalence, and what result makes you keep or reject it.
16. **The design note's explanations.** Invariants, complexity per operation, ownership, error and exception guarantees, measured results, limitations and the next extension. You should be able to explain each one without looking at the code.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- After an operational failure partway through a file (exit code 2), should the CLI print a partial summary to stdout, print nothing, or is that yours to define? The README says only "do not claim successful replay".
- What must a state-transition diagnostic contain? The README requires line and field/reason for syntax and range failures, but says only "a diagnostic" for invalid events.
- Which memory figure does "report memory" mean: process peak resident set size, an estimate of the book's data-structure bytes, or both?
- Are external test frameworks fetched by CMake acceptable, or should tests stay framework-free? This README does not say; Module 14 only put *mandatory* external test packages out of scope.

### Suggested first step

Write the design note's first draft and settle the contract questions. Then write typed-event transition tests from the README's [Check](README.md#check) list against a minimal book interface, before any parsing or CLI work. The order of the remaining pieces (reference model, parser, CLI, packaging, measurement) is yours to plan.

### Tools for this module

- **Warnings:** `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` (curriculum build rules from Module 7 on).
- **ASan/UBSan:** `-fsanitize=address,undefined` at both compile and link. Keep sanitized builds separate from measured ones.
- **Leak checks on macOS:** ASan's leak detection is not supported with Apple Clang 17 on arm64. On a normal, unsanitized build, `leaks --atExit -- ./your-binary args` reports leaks and exits nonzero when it finds any.
- **Wraparound detection (Clang extension):** `-fsanitize=unsigned-integer-overflow` reports unsigned wraparound, which is well-defined and not reported by `undefined`. It reports every wrap, including intentional ones.
- **libc++ hardening:** `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG` (or `_FAST`, `_EXTENSIVE`) makes libc++ stop the program on precondition violations such as out-of-range `vector::operator[]`. Verified with Apple libc++ 20.1. It is libc++-specific. [Module 11's brief](../module-11-undefined-behavior-debugging/BRIEF.md), Hint 2, lists how each mode reports.
- **lldb:** `breakpoint set -E c++` stops where an exception is thrown. Watchpoints help when a value changes unexpectedly.
- **CTest:** `ctest --output-on-failure`, `ctest -R <regex>`, `ctest --repeat until-fail:<n>` (CMake 3.17+). The Command Line Tools do not include CMake, so install it before the packaging step if Module 14 did not.
- **Measurement:** `std::chrono::steady_clock`; `/usr/bin/time -l` (peak resident set size in bytes on macOS); `sample <pid> <seconds>` for a quick CPU profile; `footprint`, `heap` and `vmmap` for memory. Instruments and `xctrace` need full Xcode; the Command Line Tools alone are not enough.
- **Compiler Explorer** (godbolt.org) to see what an optimized hot loop compiles to.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. One state, several access paths

The README's operations reach the book in different ways. CANCEL, EXECUTE and lookup arrive with an ID. Best price and top N ask for levels in price order on one side. Counts ask for totals. When one fact (an order's remaining quantity, say) is reflected in more than one structure, every accepted event must update all of them together, and every rejected event must update none.

- An **invariant** is a statement that is true between operations, for example "every entry in A has a corresponding entry in B with an equal key". You write yours down, keep them true in every mutating operation, and check them in tests.
- A value can be **stored and updated incrementally** or **derived on demand** from other stored data. Stored values cost work on every update. Derived values cost work on every query. The README suggests derivation for the reference model.

#### 2. Standard container refresher

[Module 6's brief](../module-06-stl-containers-iterators/BRIEF.md) (Hint 1 §10) has the basics. Facts to reason from, with no row tied to a particular book role:

| Container | Element access | Iteration order | Insert / erase | Layout | References and iterators survive... |
|---|---|---|---|---|---|
| `std::vector` | O(1) by index; O(log n) search if kept sorted (`std::lower_bound`) | By position | O(n) in the middle (elements shift); O(1) amortized at the end | Contiguous | Until reallocation (all) or insert/erase at or before them |
| `std::deque` | O(1) by index | By position | O(1) at the ends; O(n) in the middle | Fixed-size blocks | References survive insertion at the ends; iterators do not |
| `std::list` | O(n) search | By position | O(1) given an iterator | One node per element | Everything except the erased element |
| `std::map` / `std::set` | O(log n) by key | Sorted by the comparator | O(log n); O(1) amortized erase given an iterator | One node per element | Everything except the erased element |
| `std::unordered_map` / `std::unordered_set` | O(1) average, O(n) worst, by key | Unspecified | O(1) average | Buckets plus nodes in common implementations | References, except to erased elements; iterators until a rehash |

Ordered associative containers:
- The comparator template argument (default `std::less<Key>`) defines the order. `begin()` is the first element under that order and `rbegin()` the last.
- C++20 adds `contains`. `find` and `contains` never insert; `operator[]` does (Hint 2).
- `std::flat_map` (a sorted-vector map) is C++23 and not available at `-std=c++20`.

#### 3. Complexity you will be asked to state

State costs per operation (ADD, CANCEL, EXECUTE, lookup, best, top N, count) in terms of the quantities that vary: active orders, levels per side, and the N requested. Say which figures are average, amortized or worst case. Big-O hides constant factors such as one heap allocation per node, pointer chasing, and hashing. Measurement (§12) is where those show up.

#### 4. Unsigned arithmetic and overflow checks

- `std::uint64_t` arithmetic wraps modulo 2^64. It is well-defined behavior, so `-fsanitize=undefined` does not report it.
- Clang and GCC provide `__builtin_add_overflow(a, b, &out)`, which returns whether the result wrapped. It is a compiler extension; C++20 has no standard checked-add function.
- `std::numeric_limits<std::uint64_t>::max()` equals `UINT64_MAX`.
- Module 7 covered aggregate overflow on sums; see its [brief](../module-07-stl-algorithms-lambdas/BRIEF.md).

#### 5. Representing outcomes and absent values

Module 12's [brief](../module-12-error-handling/BRIEF.md) covers result types without `std::expected`. The building blocks:

| Tool | Expresses |
|---|---|
| `std::optional<T>` | A value or nothing, with no reason |
| `enum class` | One of a closed set of reasons or statuses |
| A struct with a status and payload | Outcome plus details (line, field, reason) |
| `std::variant<A, B, ...>` | Exactly one of several typed alternatives |
| An exception | A failure that unwinds to a handler |

`[[nodiscard]]` on a function or type makes the compiler warn when a caller ignores the result. A sentinel value inside the normal type (a reserved number meaning "none") is a different kind of choice from a separate "no value" state in the type. Each has consequences for callers and tests.

#### 6. Value versus borrowed query results

- A **value** result (a struct, a `std::vector` of levels) owns its data and stays valid after later events. It may allocate or copy.
- A **borrowed** result (reference, pointer, iterator pair, `std::span`, a range view) refers to the book's storage. It is valid only until something you specify happens, usually the next mutation of the relevant structure. Its invalidation rules come from the container underneath (§2 and Hint 2). `std::span` requires contiguous storage.
- Module 7's [brief](../module-07-stl-algorithms-lambdas/BRIEF.md) covers borrowed views and their lifetimes. Module 13's [brief](../module-13-smart-pointer-api-design/BRIEF.md) covers observers.
- Returning a reference to an internal container exposes the representation: callers can then depend on it. The README asks you not to do that merely so tests can see inside.

#### 7. Error categories and exception guarantees

- **Recoverable input errors** (syntax, range, and state-invalid events) and **operational failures** (allocation, I/O) are handled differently, and the README fixes how each is handled. The design question is how the code keeps them apart.
- Exception-safety levels: **nothrow** (never throws), **strong** (on throw, as if never called), **basic** (on throw, no leaks and invariants hold, but state may have changed). The [Module 6 brief](../module-06-stl-containers-iterators/BRIEF.md) has the table.
- Any container operation that allocates can throw `std::bad_alloc`. An exception that leaves a `noexcept` function calls `std::terminate`.
- Objects owned by containers and RAII members are destroyed exactly once by construction. Leaks and double destruction come from manual ownership. The Rule of Zero from the [Module 13 brief](../module-13-smart-pointer-api-design/BRIEF.md) applies.
- An update that touches more than one structure can fail between steps.

#### 8. Reading lines and the CLI boundary

[Module 12's brief](../module-12-error-handling/BRIEF.md) (Hint 1 §10) and [Module 14's brief](../module-14-testable-maintainable-cpp/BRIEF.md) (Hint 1 §8) cover these in more depth.

- `std::ifstream` opens a file, and `is_open()` (or the stream's boolean state) reports whether that worked.
- `std::getline(stream, line)` reads up to `'\n'` and discards it. Stream state bits: **eofbit** (end of input reached), **failbit** (an operation failed, including "no characters extracted at end of input"), **badbit** (an irrecoverable stream error, such as a read error). `while (std::getline(...))` stops on failbit, and you can inspect the bits after the loop.
- `std::cout` is buffered; `std::cerr` is unit-buffered (flushes after each output operation). Output failures can stay hidden until a flush (Hint 2).
- The value returned from `main` becomes the exit status. `std::exit` ends the program without unwinding the stack, so destructors of local (automatic) objects do not run. Static objects are still destroyed.
- Determinism: the summary must not depend on anything unspecified, such as hash-container iteration order or uninitialized values.

#### 9. Packaging with CMake and CTest

Module 14's [brief](../module-14-testable-maintainable-cpp/BRIEF.md) covers this in depth. Reminders:
- `add_library`, `add_executable`, `target_link_libraries(... PUBLIC|PRIVATE ...)` and `target_include_directories` express the target graph and dependency direction.
- `enable_testing()` and `add_test(NAME ... COMMAND ...)` register tests. `ctest` runs them from the build directory, and `WORKING_DIRECTORY` changes that. `${CMAKE_CURRENT_SOURCE_DIR}` expands to the absolute path of the source directory being processed.
- With single-configuration generators (Makefiles, Ninja), `CMAKE_BUILD_TYPE` selects flags. Each configuration (debug, sanitized, release) normally gets its own out-of-tree build directory. `CMakePresets.json` is one way to record configurations; written instructions are another.
- Sanitizer flags must reach both compile and link steps (`target_compile_options` and `target_link_options`, or the equivalent global variables).
- CTest's pass/fail rules (Hint 2) decide how a test can assert "exit code is exactly 1".
- Build directories stay out of source control (`.gitignore`).

#### 10. Reference models and differential testing

- A **reference model** (test oracle) is a second implementation built for obvious correctness, not speed. You run the production book and the model on the same events and compare their observable behavior. A disagreement means at least one of them is wrong.
- **Independence matters.** Shared helper code, a shared container wrapper or a shared overflow check makes a shared bug invisible to the comparison.
- **Model-based** or **property-based testing** generates many event sequences instead of hand-writing them. Its value depends on the generator reaching interesting states: duplicates, reuse after removal, full and partial executions, levels emptying, overflow.
- **Comparing after every event** locates the first divergence.
- **Minimization (shrinking)**, cutting a failing sequence down to a short one that still fails, is a common technique. The README does not require it.
- The README keeps parser tests separate from typed-state differential tests. The differential tests run on typed events, not text.

#### 11. Reproducible pseudo-random sequences

- A random **engine** (such as `std::mt19937_64`) turns a seed into a sequence of raw integers. A **distribution** (such as `std::uniform_int_distribution`) maps raw integers into a range or shape.
- `std::random_device` is meant to be nondeterministic and cannot be seeded.
- `std::seed_seq` spreads one or more seed values across an engine's state.
- Hint 2 covers which of these the standard pins down exactly.

#### 12. Measuring throughput, memory and variability

Module 8's [brief](../module-08-memory-layout-cache-performance/BRIEF.md) covers benchmark validity in depth.
- **Throughput** is events per second over a timed region. **Latency** is the time per individual event, described by a distribution (median, p99 and so on). The README does not require percentiles.
- **Timed regions:** decide exactly what work runs between the two clock reads. Use an optimized, unsanitized build (curriculum build rules). Warm-up runs and repetition are common tools for exposing variability; which statistics you report is your choice. Make results observable (print or check them) so the optimizer cannot delete the work.
- **Memory:** process peak resident set size includes everything resident (code, libraries, input buffers, the book). A data-structure estimate counts element sizes, per-node overhead and allocator rounding. The two answer different questions.
- **Profiling:** a sampling profiler shows where time goes in an optimized build. Build with `-g` (and optionally `-fno-omit-frame-pointer`) so the samples are symbolized. Profile before choosing a change.
- **Reporting:** the README lists workload size, seed, compiler, machine and build options ([Performance and completion](README.md#performance-and-completion)).

#### 13. The design note

The README asks for a note before implementation (public operations, storage and index choices, ownership, invariants, expected complexity, errors) and a short final version (choices, complexity, measured results, limitations, one next extension). Hint 3, Decision 16, lists the questions it should answer. A note that records why you chose something, and what you rejected, is more useful later than one that restates the code.

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

**Line input and numeric parsing**
- `std::getline` on a CRLF file leaves the `'\r'` at the end of the line. A final line with no trailing newline is still returned successfully with eofbit set; the next call then fails. (Verified with libc++.)
- In the default "C" locale, `std::isspace` accepts `' '`, `'\t'`, `'\n'`, `'\v'`, `'\f'` and `'\r'`. Passing a negative `char` (possible with non-ASCII bytes) to `std::isspace` is undefined behavior unless it is converted to `unsigned char` first.
- `std::from_chars` for an unsigned type rejects a leading `+`, a leading `-` and leading whitespace (`errc::invalid_argument`), and accepts leading zeros. It stops at the first non-digit and still reports success: `"12abc"` yields 12 and consumes 2 characters. On overflow it returns `errc::result_out_of_range` with `ptr` past all the digits, and the output value is left unmodified. (All verified with libc++.)
- `"0"` and `"000"` both parse successfully, as zero.
- The README defines line numbers and event counts separately ([Input contract](README.md#input-contract)).
- [Module 12's brief](../module-12-error-handling/BRIEF.md), Hint 2, has the full list of parsing facts.

**Arithmetic and types**
- Unsigned wraparound is silent under `-fsanitize=address,undefined`. Clang's separate `-fsanitize=unsigned-integer-overflow` reports it (verified).
- On macOS arm64, `std::uint64_t` is `unsigned long long` and `std::size_t` is `unsigned long`. They are the same width but distinct types, which shows up in overloads, template specializations and `printf` format specifiers (verified).
- Each quantity is at most `UINT64_MAX`, but a sum of two can exceed it.

**Containers**
- `std::map::operator[]` and `std::unordered_map::operator[]` insert a value-initialized element when the key is missing, and they cannot be called on a `const` container (verified: compile error). `find`, `contains` and `at` do not insert.
- Hash-container iteration order is unspecified. It can change after a rehash and differs between standard-library implementations.
- `std::vector::reserve(n)` throws `std::length_error` when `n > max_size()`, and can throw `std::bad_alloc` for large values below that (verified: `reserve(SIZE_MAX)` threw `length_error`, `reserve(2^50)` threw `bad_alloc`).
- Single-element insertion into `std::map` or `std::unordered_map` has the strong guarantee: if it throws (other than from the hash function itself), nothing changes. The library offers no guarantee that spans two separate containers.
- Erasing from `std::map` invalidates only the erased element. A rehash of `std::unordered_map` invalidates iterators but not references or pointers to elements. Vector insertion or erasure invalidates elements at or after the position, and reallocation invalidates all of them.

**Errors, exceptions and I/O**
- An exception escaping a `noexcept` function calls `std::terminate`. Clang warns when it can see the throw (verified).
- `std::cout` write failures can stay invisible until a flush. With stdout closed, the stream still reported good after `std::cout << "hello\n"` and went bad only after `flush()`. A program that never checked exited 0 (verified with Apple Clang 17 and libc++).

**Build and test**
- With CMake's default flags for Clang, the `Release`, `RelWithDebInfo` and `MinSizeRel` build types add `-DNDEBUG`, so `assert` compiles to nothing in those builds. (Probed with CMake 4.4 for the [Module 14 brief](../module-14-testable-maintainable-cpp/BRIEF.md), Hint 2.)
- CTest passes a test when its exit code is 0. `WILL_FAIL` inverts that, so any nonzero code passes and 1 cannot be told apart from 2. `PASS_REGULAR_EXPRESSION` decides pass/fail from output alone and ignores the exit code. (CMake documentation; the [Module 14 brief](../module-14-testable-maintainable-cpp/BRIEF.md), Hint 2, has probe results.)
- Compiling with `-fsanitize=address` but linking without it fails with undefined `___asan_*` symbols (verified).

**Randomness**
- The standard fully specifies `std::mt19937_64`'s output sequence. A default-constructed engine's 10000th output is 9981545732273789042 on every conforming implementation (verified on libc++).
- The standard does **not** specify the algorithms behind distributions such as `std::uniform_int_distribution`. The same engine and seed can produce different values on libc++ and libstdc++.
- `std::shuffle` and `std::sort`'s placement of equal elements are also implementation-specific.
- [Module 8's brief](../module-08-memory-layout-cache-performance/BRIEF.md), Hint 2, covers the same facts for `std::mt19937`.

**Measurement**
- The tick period of `steady_clock` is implementation-defined. Measure the spacing between consecutive readings on your system. Very short timed regions are dominated by that granularity.
- In libc++, `high_resolution_clock` is an alias of `steady_clock` (verified). In libstdc++ it is `system_clock`, which can jump.
- `getrusage`'s `ru_maxrss` and `/usr/bin/time -l` report bytes on macOS (verified: about 211 MB for a 200 MiB buffer). On Linux, `ru_maxrss` is in kilobytes.
- Apple silicon has performance and efficiency cores, and macOS decides which core runs your process; as far as public APIs go, you cannot pin it to one core. Treat this as a source of run-to-run variation.
- [Module 8's brief](../module-08-memory-layout-cache-performance/BRIEF.md), Hint 2, has more measurement pitfalls.

**Contract details that are easy to miss**
- Locked and crossed books are valid (best bid at or above best ask).
- The duplicate-ID rule for ADD is about *active* IDs and does not mention side. An ID becomes usable again after its order is fully removed by CANCEL or by execution to zero.
- An invalid event must leave the *entire* book unchanged, including every query result, not only the order it named.
- Top N with N = 0 returns no levels, and N larger than the book returns everything. The summary always asks for five.
- Parsed records must own their values ([Input contract](README.md#input-contract)). [Module 12's brief](../module-12-error-handling/BRIEF.md) covers owning versus borrowing results.

**From your progress log**
- Module 3 debugging: an inequality check and an exact-value check make different claims; only the second shows a value was preserved.
- Module 4: you distinguished zero-valued bytes from an empty buffer. "Empty side" and "unknown ID" are a similar distinction.
- Module 4: you used specific exception catches and explicit checks in tests. Keep in mind that release builds remove `assert` (Build and test, above).
- Module 3: members are initialized in declaration order, not in the order of the constructor's initializer list.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Book interface

1. Who calls the book: the CLI, the transition tests, the differential test, the benchmark? What does each need back from one event?
2. If a fourth event kind arrived in a later milestone, which parts of your interface would change? See the tradeoff between open and closed sets in the [Module 10 brief](../module-10-polymorphism-virtual-static/BRIEF.md).
3. In the benchmark's timed loop, what work does one call into your interface do besides changing book state, and which caller needs each piece of that work?

#### Decision 2 — Order storage by ID

1. Which operations start from an ID, and what does each need to find or change once it has located the order?
2. When a CANCEL arrives with only an ID, what else must you know to update the level aggregates, and where does that information live? (Hint 1 §1)
3. After ID 7 is fully executed and a new `ADD 7` arrives on the other side at another price, what in your storage could still remember the old order?

#### Decision 3 — Price-level storage per side

1. Rank the operations that touch levels by how often you expect them in a replay. Which ones does your choice make cheap, and which expensive? (Hint 1 §2, §3)
2. "Best price first" means opposite directions for bids and asks. How does each side's ordering come about in your structure?
3. When the last order at the best level is removed, what work finds the new best level, and what does it cost with many levels?

#### Decision 4 — Keeping order and level data consistent

1. Write down every invariant that relates individual orders to level data and to counts. Which accepted events can affect each one?
2. If one structure holds iterators, pointers or references into another, which operations on the second structure invalidate them? (Hint 1 §2; Hint 2, Containers)
3. Can a level's aggregate reach zero while an order is still active at that level? What would have to be true about quantities for that to happen?

#### Decision 5 — Arithmetic and types

1. Which values can reach `UINT64_MAX`, and which sums or differences can go past the end of the range? (Hint 1 §4)
2. For an ADD that would overflow its level, which structures have already been touched by the time you detect it, in your current order of operations?
3. Can an EXECUTE or CANCEL ever make a level aggregate underflow if every invariant from Decision 4 holds? How would a test show that?

#### Decision 6 — Outcomes and diagnostics for invalid events

1. What does each consumer of an outcome need: the CLI's counts and stderr text, the differential test's comparison, a future milestone that reacts to rejections?
2. Is building diagnostic text the library's job, or does the library return something the CLI turns into text? What does each choice cost the benchmark and the tests?
3. `ADD` with an active ID at a level that would also overflow: which reason does your diagnostic name, and does your reference model have to agree?

#### Decision 7 — Query results

1. For each query, what does a caller do with the result, and does it need to survive the next event?
2. If top N returned a borrowed range, which of your own operations would invalidate it? How would you write that in your documentation? (Hint 1 §6)
3. How does a caller tell "best bid is empty" apart from "best bid exists" without knowing your internal representation? What happens if they ignore that distinction?
4. A caller asks for top N with N set to the largest value its parameter type can hold. Walk through what your implementation does from the call until it returns.

#### Decision 8 — Resource-failure behavior

1. For each book operation, which steps can allocate, and which cannot?
2. In your order of operations, if the second of two structure updates throws `std::bad_alloc` after the first succeeded, what does the book look like? Which of your Decision 4 invariants still hold? (Hint 1 §7)
3. Given that state, what would continuing with later lines rely on, and what does the CLI report? (README, [State transitions](README.md#state-transitions), last paragraph)
4. Which of your functions are honestly `noexcept`, and what happens if one of them turns out to allocate?

#### Decision 9 — Ownership and reuse

1. List every long-lived object in a `replay` run. Which one owns each, and which only observe? (Module 13)
2. Does your Module 12 parser meet this README's contract exactly, including the blank-line result, CR handling and owning records? Where does it fall short?
3. If your Module 13 session sends records to a sink, what does it mean for the book to be that sink when the book *rejects* a record? Does the session's failure model treat that as a sink failure?

#### Decision 10 — CLI output and exit status

1. Write down every way a run can end: bad usage, unopenable file, read error mid-file, rejected lines, output failure, clean finish. Which exit code does each produce, and which one wins when several happen together?
2. How does your program learn that writing the summary failed? When does it check? (Hint 2, Errors, exceptions and I/O)
3. If an operational failure happens after some lines were processed, does anything on stdout read as if the replay succeeded?

#### Decision 11 — Project layout and build

1. Draw the dependency arrows among library, CLI and tests. Which direction would make the library depend on something it should not?
2. How does a test check stay active when the release configuration defines `NDEBUG`? (Hint 2, Build and test)
3. A CLI fixture must produce exactly exit code 1. If a regression made the program exit 2 on that fixture, which part of your test setup would fail, and why? (Hint 1 §9; Hint 2, Build and test)

#### Decision 12 — Reference model

1. What is the simplest data the model could hold and still answer every query, ignoring speed?
2. Which helper functions, types or checks would be tempting to share with production code, and which bugs would sharing hide? (Hint 1 §10)
3. Pick one rule both implementations must enforce, such as rejecting a level overflow. How does the model enforce it so that a mistake in the production version is not likely to be repeated in the model?

#### Decision 13 — Differential test design

1. Which states do you want sequences to reach (reuse, partial execution, emptying the best level, overflow), and how often?
2. Under your generator's ID and quantity ranges, roughly what fraction of generated events reaches each state from question 1? How would you measure that instead of guessing?
3. After a mismatch at event 4,812 for seed S, what exactly must be printed or saved so that you can rerun only that prefix tomorrow?
4. Must a recorded seed reproduce only with your machine's libc++, or anywhere? Which parts of your generator does that requirement affect? (Hint 2, Randomness)

#### Decision 14 — Workloads and measurement

1. What does "varied active-order counts" mean for your generator? How do you keep the book near a target size while still mixing adds, cancels and executions?
2. Where could the two clock reads go so that only state processing falls between them? What does each placement cost in clock overhead, memory or realism? (Hint 1 §12; Hint 2, Measurement)
3. In your peak-RSS number, which bytes belong to the book and which belong to the input you loaded for the benchmark?
4. Ten runs give ten numbers. What do you report, and what spread would make you call a difference inconclusive?

#### Decision 15 — The one change you investigate

1. What does the profile of your correct baseline say the time goes to? Which hypothesis does that suggest?
2. How will you confirm the changed version is still equivalent? Which existing tests and differential seeds do you rerun?
3. Before measuring, decide: what result would make you keep the change, and what would make you reject it? (A slower or inconclusive result is an acceptable outcome to document.)

#### Decision 16 — The design note's explanations

1. Which invariants does every accepted event preserve, and how does each mutating operation preserve them?
2. For each public operation, what is its complexity, in terms of which variables? Is it average, amortized or worst case?
3. Who owns each object, what can be borrowed, and until when?
4. What guarantee does each operation give if it throws, and what happens to the replay afterward?
5. What do your measurements show, and what do they not show? Name one limitation of the design and one next extension that fits the roadmap.

</details>

## Look up when you need it

| Question | Where |
|---|---|
| Container complexity, ordering and member functions | cppreference: "Containers library", `std::map`, `std::unordered_map`, `std::vector` |
| Which operations invalidate what | cppreference: "Containers library" (iterator invalidation table), per-member notes |
| Exception guarantees of container operations | cppreference: each member's "Exceptions" section; C++ standard [associative.reqmts.except], [unord.req.except] |
| Exception-safety levels | cppreference: "Exceptions" (exception safety); Stroustrup, "Exception Safety: Concepts and Techniques" |
| `noexcept` and termination | cppreference: "noexcept specifier", `std::terminate`; EMCPP Item 14 |
| Parsing numbers without exceptions | cppreference: `std::from_chars` |
| Character classification pitfalls | cppreference: `std::isspace` (notes on `unsigned char`) |
| Line reading and stream state | cppreference: `std::getline`, `std::basic_ios` (`eof`, `fail`, `bad`), `std::ios_base::iostate` |
| Exit status and termination | cppreference: "Main function", `std::exit`, `EXIT_SUCCESS` |
| Checked integer arithmetic | Clang docs: "Checked Arithmetic Builtins" (`__builtin_add_overflow`) |
| Optional and variant results | cppreference: `std::optional`, `std::variant`, `[[nodiscard]]` |
| Borrowed views and lifetimes | cppreference: `std::span`, "Ranges library" (views), "Lifetime" |
| Ownership and Rule of Zero | cppreference: "The rule of three/five/zero"; EMCPP Item 17 (special member generation), Items 18–20 (smart pointers) |
| Random engines and distributions | cppreference: "Pseudo-random number generation", `std::mersenne_twister_engine`, `std::seed_seq` |
| Model-based and differential testing | John Hughes, "Experiences with QuickCheck: Testing the Hard Stuff and Staying Sane"; Andreas Zeller, "Simplifying and Isolating Failure-Inducing Input" (delta debugging) |
| CMake targets, tests and build types | CMake docs: `add_library`, `target_link_libraries`, `add_test`, `CMAKE_BUILD_TYPE`, `CMAKE_<LANG>_FLAGS_<CONFIG>`, `cmake-presets(7)` |
| CTest pass/fail rules | CMake docs: test properties `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `FAIL_REGULAR_EXPRESSION`; `ctest(1)` `--repeat` |
| Sanitizers | Clang docs: AddressSanitizer, UndefinedBehaviorSanitizer (`unsigned-integer-overflow`) |
| libc++ hardening | libc++ docs: "Hardening Modes" |
| Leak and memory tools on macOS | `man leaks`, `man footprint`, `man heap`, `man vmmap`, `man time` (`-l`), `man getrusage` |
| Profiling on macOS | `man sample`; Apple's Instruments documentation (Time Profiler; requires Xcode) |
| Benchmark validity | Module 8 [README](../module-08-memory-layout-cache-performance/README.md) and [brief](../module-08-memory-layout-cache-performance/BRIEF.md); Brendan Gregg, *Systems Performance* (methodology chapters) |
| Order-book structure in practice (after your implementation works) | Public write-ups of limit order book implementations; compare their choices against your measurements, not as a template |
