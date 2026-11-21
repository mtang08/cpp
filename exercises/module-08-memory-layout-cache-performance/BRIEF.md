# Module 8 brief — Memory Layout and Performance Measurement

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

Up to now "correct" meant the right output. This module adds a second question: what does producing that output cost, and can you show the number is real? You will see how an object's bytes are arranged, why the hardware moves memory in fixed-size lines, and how to build a measurement someone else could repeat. Module 10 asks for "Module 8 measurement discipline" behind any runtime speed claim. The capstone (Module 15) applies the same method to replay: a correct baseline, reproducible workloads, state processing timed apart from parsing, one change backed by evidence, and a recheck that outputs match.

### The task in brief

From the README's [Build](README.md#build) and [Check](README.md#check):
- Define events that have some frequently used fields and some rarely used ones, plus an aggregation over them.
- Write a simple, correct **baseline** and **one alternative data layout**. Both must give identical results for identical input.
- Generate reproducible input at **several working-set sizes** and **at least two distributions**, and describe the workload.
- Time the **processing kernel** apart from input generation and layout conversion. Also report **total cost including conversion**. Use an optimized build, results that are observable, and repeated runs.
- **Profile the baseline** with a tool available on macOS **before** you choose the change.
- Report compiler and options, machine, sizes and seeds, repetitions, variability, memory cost and output equivalence. Then explain the result, whether it is a speedup, a slowdown, or inconclusive.

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Event and workload.** Which fields an event has, which are hot (read by the kernel) and which are cold, and what the aggregation computes. Tradeoffs: realism, how clearly hot and cold separate, whether results are easy to check, overflow range.
2. **The alternative layout.** For example: reorder or narrow fields, split hot fields from cold, use a structure of arrays, or something else your profile suggests. Tradeoffs: bytes each pass touches, cost to convert, code complexity, cost to reach one whole event.
3. **Working-set sizes and distributions.** How many sizes, where they sit relative to your machine's caches, and what the two distributions vary. Tradeoffs: what each isolates, run time, reproducibility.
4. **Measurement harness.** Where each timer starts and stops, how many repetitions, how to handle warm-up, which statistics to report, how results stay observable, and whether to repeat inside one process or across processes.
5. **Equivalence checking.** What "identical" means for your result type, how you compare outputs, and whether the check also runs in the timed build.
6. **Profiling evidence.** Which tool, what question you want it to answer, and how its output connects to the change you pick.
7. **Memory and storage accounting.** What you count (element bytes, padding, unused capacity, heap-owned data, peak usage during conversion) and how you measure it.
8. **Explaining the result** (README explain item). What size of difference counts as real given your variability, and which mechanism explains what you saw at each size.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- If any result is floating-point, does "identical results" mean bit-for-bit equality, or equality within a stated tolerance?
- Does "total cost including conversion" include input generation, or only conversion plus kernel? If the generator writes the baseline layout directly, is the baseline's conversion cost zero?
- Does a flag such as `-mcpu=native` count as "hardware tuning", which is out of scope?
- Does "SIMD is out of scope" mean only hand-written vector code, or should you also turn off or report the vectorization clang does on its own at `-O2`?
- May you use a benchmark library (for example Google Benchmark), or should you write the harness yourself?
- Where should the report live: a file in the exercise folder, or in chat at review? Does "memory/storage cost" mean bytes you compute, process memory you measure, or both?

### Suggested first step

Start with what makes the baseline trustworthy: reproducible input and a correct baseline kernel, with checks in the sanitized build the build rules require. The README requires profiling the baseline before you choose the change, so get the baseline running and profiled in an optimized build before you write the alternative.

### Tools for this module

- **Layout inspection:** print `sizeof`, `alignof`, and `offsetof`. Clang's `-Wpadded` warns wherever it inserts padding. `clang++ -Xclang -fdump-record-layouts -fsyntax-only file.cpp` prints every member's offset. `static_assert(sizeof(T) == N)` records a layout assumption at compile time; [Module 9](../module-09-compile-time-computation/BRIEF.md) covers `static_assert` in depth.
- **Machine facts:** `sysctl hw.cachelinesize hw.pagesize`, and `sysctl -a | grep perflevel` for cache sizes per core type.
- **Sampling profiler:** `sample <pid-or-name> <seconds> -file out.txt` works with only the Command Line Tools installed. Build with `-O2 -g` so the call tree shows file and line.
- **Whole-process counters:** `/usr/bin/time -l ./prog` reports maximum resident set size, peak memory footprint, page reclaims and page faults, instructions retired, and cycles elapsed.
- **Memory tools:** `footprint`, `vmmap`, and `heap`, each pointed at a running process.
- **Compiler output:** `-S`, or Compiler Explorer, to read the code generated for your kernel. `-Rpass=loop-vectorize` reports which loops clang vectorized.
- **Correctness builds:** ASan/UBSan. The build rules require sanitized checks, and optimized, unsanitized builds for benchmarks.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. Size, alignment, and padding

- Every type has a size (`sizeof`) and an alignment (`alignof`). An object's address must be a multiple of its alignment.
- In a class, members are placed in declaration order, each at the next offset that meets its alignment. The gaps are padding. The class's size is rounded up to a multiple of its own alignment (its largest member alignment), so there can be **tail padding** after the last member as well.
- In an array, element `i` starts at `i * sizeof(T)`. The stride is the full size, tail padding included.
- `alignas(N)` raises a type's alignment. Packing pragmas and attributes remove padding but create misaligned members. Both exist; whether either fits your design is your call.

Typical sizes in this toolchain (Apple Clang 17, arm64 macOS, libc++), checked with a probe:

| Type | `sizeof` |
|---|---|
| `char`, `bool`, `std::int8_t` | 1 |
| `std::int16_t` | 2 |
| `std::int32_t`, `float`, `enum class E` (default underlying type `int`) | 4 |
| `std::int64_t`, `double`, pointers | 8 |
| `std::optional<double>` | 16 |
| `std::string`, `std::vector<T>` (libc++) | 24 |

#### 2. The memory hierarchy and cache lines

- The CPU reads and writes memory one **cache line** at a time, not one field at a time. Even a 1-byte load brings in the whole line that holds it.
- Each step away from the core is bigger and slower: registers, L1 data cache, L2, a shared system-level cache, then DRAM. Exact sizes depend on the chip and core type. Read them with `sysctl` instead of looking them up.
- **Spatial locality** means using the neighbors of data you just touched. **Temporal locality** means reusing the same data soon. Hardware prefetchers detect sequential and constant-stride access and fetch lines before they are needed.
- Virtual memory is managed in **pages**: 16 KiB on Apple silicon macOS. Address translation is cached in a TLB, and a page's first touch can cost a page fault.

#### 3. Working set

- The working set of a pass is the set of distinct bytes it touches, counted in whole cache lines.
- Two quantities are worth separating: the bytes a pass **uses** and the bytes it **brings in**. Data that shares a line with used data comes along whether you read it or not.
- As the working set grows past each cache level, the data comes from a slower level. A sweep over sizes shows these transitions. Where they appear depends on the bytes brought in, not on the event count alone.

#### 4. Layout families

| Family | Arrangement |
|---|---|
| Array of structures (AoS) | One contiguous array of whole records |
| Structure of arrays (SoA) | One contiguous array per field, all indexed by the same position |
| Hot/cold split | Fields used often sit in one array; fields used rarely sit in another, linked by index or position |
| Field reordering or narrowing | Same AoS shape; members reordered or given smaller types to change padding and size |

Hybrids exist, such as arrays of small fixed-size SoA blocks. Each family changes several things at once: bytes per pass, how many separate memory streams a loop reads, the cost of reaching one whole record, the cost of adding a field, and the cost of building it from row-shaped input.

#### 5. Optimized builds and the as-if rule

- At `-O2` and `-O3`, clang inlines functions, keeps values in registers, moves loop-invariant work out of loops, vectorizes loops, and removes computation it can prove has no effect.
- The **as-if rule** lets the compiler make any change that does not alter the program's *observable behavior*: accesses through `volatile`, data written to files, and input/output. Computation whose result never reaches observable behavior need not happen at all.
- `-g` adds debug information so profilers can map samples to source lines. On arm64 macOS, clang keeps frame pointers by default in non-leaf functions (`-mframe-pointer=non-leaf`), so call stacks unwind at `-O2`.
- Inlining can merge a small kernel into its caller. The profiler then attributes the samples to the caller. `[[gnu::noinline]]` keeps a function separate.

#### 6. Timing and variability

- `std::chrono::steady_clock` is monotonic: it never jumps backward. `system_clock` follows wall time and can be adjusted. Take a `duration` between two `now()` calls and convert it with `duration_cast` (or keep a floating-point duration).
- The clock's `period` is its unit, not its precision. Measure the smallest step it actually reports.
- Repeated runs are not interchangeable. The first can pay for page faults, cold caches, cold branch predictors, and the CPU raising its clock speed. Later runs in the same process find data already cached.
- Summary statistics each answer a different question. The **minimum** is the least disturbed run. The **median** is the typical run and resists outliers. The **mean** is pulled by outliers. **Standard deviation**, the **coefficient of variation** (stddev divided by mean), or the **interquartile range** describe spread.
- A result is **inconclusive** when the difference between versions is not clearly larger than the variation within each version.
- **Throughput** is work per unit time, such as events per second. **Latency** is the time for a single operation, a distribution measured per operation. Total batch time divided by event count is an average cost per event, not a latency measurement.

#### 7. Reproducible workloads

- A seeded engine gives the same sequence every run. Record the seed, the engine, the distribution parameters, and the sizes.
- A "distribution" in the README's sense is any property of the input you vary on purpose. Examples: how values or keys are spread (uniform or skewed), how many distinct groups exist, the order events arrive in, or how often a condition holds.
- Keep generation apart from the code you time. The README asks for the two to be measured separately.

#### 8. Profiling on macOS

- A **sampling profiler** interrupts the process at intervals and records call stacks. Its output shows *where* time goes, not *why*. A function with many samples could be computing, waiting on memory, or mispredicting branches.
- `sample` (built in) attaches to a running process and samples it every 1 ms by default. Use `-wait` to start sampling as soon as the named process launches.
- **Instruments** (Time Profiler, plus a hardware counter template that can count events such as cache misses) and its command-line form `xctrace` need a full Xcode install. With only the Command Line Tools, `xctrace` exits with an error.
- `/usr/bin/time -l` reports instructions retired and cycles elapsed. Their ratio is instructions per cycle (IPC), a rough whole-process signal. The counts cover the whole process, generation included.
- Linux `perf` and `valgrind`/`cachegrind` are not available here, and the README does not require them.

#### 9. Accounting for memory

| Quantity | What it covers |
|---|---|
| Logical bytes | `size() * sizeof(T)`, padding included |
| Allocated bytes | `capacity() * sizeof(T)`; capacity can exceed size |
| Heap-owned bytes | Memory that members own, such as long `std::string` contents; `sizeof` does not include it |
| Peak during conversion | Every representation that is alive at the same moment |
| Process level | Maximum resident set size or peak footprint: everything the process touched, including the generator and the runtime |

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

- **C++ compilers do not reorder data members.** C++20 requires later members with the same access control to sit at higher addresses, and clang keeps declaration order in every case. `struct { char c; double d; char e; }` is 24 bytes in this toolchain. `struct { double d; char c; char e; }` is 16. Both have alignment 8.
- **An `enum class` without a stated underlying type is an `int`, 4 bytes.** `enum class K : std::uint8_t` is 1 byte.
- **`std::vector<bool>` is a packed specialization.** It has no `data()` member (a probe fails to compile), and `operator[]` returns a proxy object, not a `bool&`.
- **`std::string` is 24 bytes in libc++ on 64-bit, and an empty one has capacity 22.** Strings up to 22 characters fit inside the object (the small-string optimization). Longer contents live on the heap and are not counted by `sizeof`. Other standard libraries use different sizes.
- **`std::optional<double>` is 16 bytes**: the value, an engaged flag, and padding.
- **On Apple silicon (observed on an M4 Pro), the top-level `sysctl hw.l1dcachesize` and `hw.l2cachesize` reported the efficiency-core values (64 KiB, 4 MiB).** The performance-core values were under `hw.perflevel0.*` (128 KiB L1D, 16 MiB L2 shared per 5-core cluster). No `sysctl` key reported the system-level cache. Check your own machine.
- **`sysctl hw.cachelinesize` reports 128 on Apple silicon, while libc++'s `std::hardware_destructive_interference_size` is 64** in this toolchain. One is a runtime report and the other a compile-time constant, and they disagree.
- **The first write to fresh memory costs a page fault per page.** In a probe (observed on an M4 Pro; measure your own), the first write pass over a newly allocated 256 MiB array took 16,384 page faults (256 MiB / 16 KiB), and the second took none. The first pass took 68 ms; the second took 27 ms. These first-touch faults are minor faults: `getrusage` counts them in `ru_minflt`, and `/usr/bin/time -l` lists them as **page reclaims**. Its "page faults" line counts major faults (`ru_majflt`) and stayed at 1 in the same probe.
- **In libc++, `std::chrono::high_resolution_clock` is an alias for `steady_clock`.** The period is 1 ns, but the smallest nonzero step observed on an M4 Pro was about 41 ns; measure your own.
- **`std::mt19937` output is fully specified by the standard.** Default-seeded, its 10,000th value is 4123659995 on every conforming implementation. The *distributions* (`std::uniform_int_distribution`, `std::normal_distribution`, ...) and `std::shuffle` are not: the same seed can produce different values under libc++ and libstdc++.
- **Floating-point addition is not associative.** `(1e16 + -1e16) + 1.0` is `1`, but `1e16 + (-1e16 + 1.0)` is `0`. Flags such as `-ffast-math` let the compiler reorder floating-point operations, which can change a result.
- **Clang runs its loop vectorizer at `-O2` and `-O3`, not at `-O1`.** You can get vector instructions without writing any SIMD code.
- **Sanitizer and `-O0` timings say little about optimized code.** The build rules require optimized, unsanitized builds for benchmarks.
- **`assert` disappears when `NDEBUG` is defined,** and `NDEBUG` is common in optimized builds. The build rules require test checks that stay active with `NDEBUG`.
- **Large sums can overflow.** Signed integer overflow is undefined behavior, and the event counts here are far larger than in your unit tests. Module 7's overflow concerns apply again; see the [Module 7 brief](../module-07-stl-algorithms-lambdas/BRIEF.md).
- **`/usr/bin/time -l` measures the whole process.** Its memory and counter figures include generation, conversion, and every repetition.
- **macOS has no Linux-style CPU pinning such as `taskset`.** The scheduler places threads on performance or efficiency cores, and the two core types have different cache sizes. Power source, thermal state, and background work such as Spotlight indexing can also shift timings. Hedge: how much each matters depends on the machine and the load.
- **An earlier mistake worth remembering.** In Module 3 you confused size with capacity.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Event and workload

1. Which fields does your aggregation read for every event, and which ride along without being read? (Hint 1 §3)
2. How will you make "frequently used" and "rarely used" concrete: every event, a fixed fraction, or only when a condition holds?
3. If a result is a sum over the largest working set, what range must its type hold, and what happens when it is exceeded? (Hint 2, overflow)

#### Decision 2 — The alternative layout

1. Per event, how many bytes does one baseline pass bring in, and how many does it actually use? (Hint 1 §1–§3)
2. Which layout options change that ratio, and what does each one cost in conversion time, code complexity, and access to a whole event? (Hint 1 §4)
3. What did the baseline profile show, and which option does that evidence bear on?
4. When a rarely taken path needs every field of one event, how many separate memory locations does each option touch?

#### Decision 3 — Working-set sizes and distributions

1. What property of your machine should decide where your sizes fall, and how will you read it? (Hint 2, `sysctl`)
2. For each size, which cache level do you expect each layout's working set to fit in, and why?
3. What does your second distribution change that the kernel actually responds to: the memory access pattern, branch outcomes, or the number of groups?
4. Someone reruns your workload from your stated seed on a libstdc++ build and gets different input. Which step of your generator would you suspect, and what would you change or record so that this cannot happen? (Hint 2, `std::mt19937`)

#### Decision 4 — Measurement harness

1. List every operation that runs between your two clock reads, for the kernel measurement and for the total measurement. Compare each list with what the README asks you to report.
2. Record each repetition's time in one run, in order. If the first ones differ from the rest, which causes from Hint 1 §6 could explain it on your machine, how would you tell them apart, and what does your chosen statistic do with those runs?
3. If the compiler removed part of the kernel's work, what would your timings look like, and what in the generated code or the output would show you that it did not? (Hint 1 §5)
4. If the minimum and the median of the same configuration differ by 20%, what does that tell you about the runs, and which number belongs in your table?

#### Decision 5 — Equivalence checking

1. What exactly does each version output, and which kinds of difference would your comparison miss?
2. If a result is floating-point, write down the order in which each version combines values into it. Under which conditions could the two give different bits, and how does that bear on the tolerance contract question? (Hint 2, floating-point addition)
3. The sanitized build and the timed build are compiled differently. What could go wrong in one that the other would not show, and where does that leave your equivalence check?

#### Decision 6 — Profiling evidence

1. What question should the baseline profile answer before you choose a change?
2. If the baseline kernel spends most of its time waiting on memory, what would you expect instructions per cycle to do as the working set grows, and how would you separate the kernel's share from generation's? (Hint 1 §8)
3. If the kernel has been inlined into `main`, how will you find it in the call tree, and how would keeping it separate change what you measure? (Hint 1 §5)

#### Decision 7 — Memory and storage accounting

1. For each representation, which bytes belong to it: elements, padding, unused capacity, heap-owned data? (Hint 1 §9)
2. During conversion, how many representations are alive at once, and for how long?
3. Your computed byte counts for the largest size and the maximum resident set size that `/usr/bin/time -l` reports will not match. What do you expect the gap to contain, and how would you check each part instead of assuming it?

#### Decision 8 — Explaining the result (explain item)

1. Given the spread you measured, how large must a difference be before you call it a speedup or a slowdown, not noise? (Hint 1 §6)
2. For each working-set size, which mechanism from Hint 1 §2–§3 would explain the ratio you measured? What measurement would tell two candidate mechanisms apart?
3. Pick two adjacent sizes where the ratio between the versions changed. Using your own numbers, compute each layout's bytes brought in at both sizes and compare them with your machine's cache sizes. Does that account for the change, and if not, what else differs between those runs?
4. When the kernel-only comparison and the total-cost comparison disagree, what property of a real workload decides which one matters?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| How do size, alignment, and padding work? | cppreference: "Object" (Alignment section); `alignof`; `alignas`; `offsetof` |
| Why does memory layout affect speed? | Ulrich Drepper, "What Every Programmer Should Know About Memory" (2007), sections 3 and 6; Scott Meyers, "CPU Caches and Why You Care" (code::dive 2014) |
| How do AoS, SoA, and hot/cold splitting compare in practice? | Mike Acton, "Data-Oriented Design and C++" (CppCon 2014) |
| What may the optimizer remove? | cppreference: "The as-if rule" |
| Which clock should I use, and what is its unit? | cppreference: `std::chrono::steady_clock`, `std::chrono::duration`, `std::chrono::duration_cast` |
| What do seeded engines and distributions guarantee? | cppreference: "Pseudo-random number generation", `std::mersenne_twister_engine` (the 10,000th-value requirement), `std::uniform_int_distribution` |
| Why do floating-point sums depend on order? | David Goldberg, "What Every Computer Scientist Should Know About Floating-Point Arithmetic" |
| Which loops does clang vectorize, and how do I see it? | LLVM docs: "Auto-Vectorization in LLVM"; Clang docs: optimization remarks (`-Rpass`) |
| What did the compiler generate for my kernel? | Compiler Explorer (godbolt.org); `clang++ -S` |
| How do I profile on macOS? | `man sample`, `man time` (`-l`), `man footprint`, `man vmmap`; Apple's Instruments documentation (needs Xcode) |
| How do measurement noise and layout effects mislead benchmarks? | Emery Berger, "Performance Matters" (Strange Loop 2019); Chandler Carruth, "Tuning C++: Benchmarks, and CPUs, and Compilers! Oh My!" (CppCon 2015; its tools are Linux, its reasoning carries over) |
| How does a benchmark library structure repetitions and keep results observable? | Google Benchmark user guide |
| Overflow in large aggregates | [Module 7 brief](../module-07-stl-algorithms-lambdas/BRIEF.md) |
| Compile-time checks of layout assumptions | [Module 9 brief](../module-09-compile-time-computation/BRIEF.md); cppreference: `static_assert` |
