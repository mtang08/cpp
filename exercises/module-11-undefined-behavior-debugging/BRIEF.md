# Module 11 brief — Undefined Behavior and Debugging

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.
>
> This module is the combined implementation and debugging assignment. Everything below is general investigation method and general undefined-behavior (UB) knowledge. None of it describes the component you will be given.

## Start here

### Why this module matters

Most C++ failures you will chase in real systems are not wrong formulas. They are programs that break a rule the compiler was allowed to assume you never break, so the symptom shows up far from the cause, changes with the optimization level, or vanishes under the debugger. This module trains the loop you will reuse for the rest of the curriculum: reproduce, minimize, localize, explain the rule, fix, and pin the fix with a test. Module 12's parser, Module 15's replay engine, and every project milestone after it (feeds, order entry, concurrency, recovery) depend on this loop, and the capstone relies on your own project debugging rather than a supplied challenge.

### The task in brief

- Investigate and repair a supplied event-processing component you did not write ([Build](README.md#build)).
- Make each failure reproducible, fix it with a justification, and add a regression test for each issue ([Check](README.md#check)).
- Use a warning/debug build, an optimized build, and ASan/UBSan. Use a debugger on relevant state, and compiler output when you need it to explain a discrepancy ([Build](README.md#build)).
- Explain each violated invariant or language rule, and what clean sanitizer results do and do not establish ([Check](README.md#check)).
- Out of scope: a second debug assignment, exhaustive UB puzzles, mandatory MSan ([Scope](README.md#scope)).

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Baseline and triage.** Which builds you run first, in what order you take the failures, and how you record what each build shows. Tradeoffs: speed to first signal, risk of one defect masking another, keeping evidence comparable.
2. **Reproduction and minimization.** How small each reproduction gets, and whether you shrink the input, the code path, or both. Tradeoffs: time spent, determinism, how clearly the cause shows.
3. **Localization and evidence.** When to reach for the sanitizer report, the debugger, or compiler output, and what evidence counts as confirming a hypothesis. Tradeoffs: precision, effort, risk of trusting a misleading symptom.
4. **Fix placement and scope.** For each issue: fix at the operation that breaks the rule, at the boundary that let bad state in, or by changing a type or representation. Tradeoffs: blast radius, interface stability, whether the invariant becomes impossible or merely checked.
5. **Regression test design.** What each test asserts, which build configuration must catch it, and how it stays effective under `NDEBUG`. Tradeoffs: a test that fails in every build versus one that only fails under a sanitizer.
6. **Explain each violated invariant or language rule** (README explain item). For each issue, which rule was broken and whose rule it is: the language's, the standard library's, or the component's.
7. **Explain a debug/optimized discrepancy with compiler output** (README explain item, when needed). What the generated code shows, and what about the source permitted it.
8. **Explain what clean sanitizer results do and do not establish** (README explain item).

### Contract questions

Ask the teacher when the challenge arrives, if its learner section does not already answer them:

- Where is the component's intended behavior specified? If the supplied description and the supplied checks disagree, which is authoritative?
- May fixes change the component's public interface, or only its internals? (Module 4's debugging review accepted an interface variation after discussion.)
- May you edit the supplied checks or harness, or only add to them? Where should your regression tests live?
- Which optimization level is "the optimized build", and should it also run with sanitizers or only without?
- Should the sanitized target treat a UBSan report as fatal? (By default it does not; see Hint 2.)
- Is the number of issues disclosed? Does "covering each issue" mean at least one dedicated test per issue?
- Where do explanations go: code comments, a short notes file, or the review conversation?
- May investigation-only aids (libc++ hardening, extra non-UB sanitizer checks, `-ftrivial-auto-var-init=pattern`) stay in a build target, or must they be removed before review?

### Suggested first step

Before changing any code, read the challenge's learner section and its reproduction commands, then settle your baseline (Decision 1): which builds and checks you run, and how you record what each one shows so later runs can be compared with it. Hint 1 §4 describes the investigation loop; the order you take failures in and when you rerun are yours to choose.

### Tools for this module

| Tool | Use it to | Start with |
|---|---|---|
| Warnings | Catch rule breaks at compile time | `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` (the build rules); read every warning |
| UBSan | Report UB at the operation that commits it | `-fsanitize=undefined -g`; `UBSAN_OPTIONS=...` for runtime flags (Hint 2 covers what happens after a report) |
| ASan | Report invalid memory access with allocation and free stacks | `-fsanitize=address -g -fno-omit-frame-pointer`; `ASAN_OPTIONS=...` for runtime flags |
| lldb | Stop, inspect state, watch memory change | `lldb ./prog`, `b`, `run`, `bt`, `frame variable`, `watchpoint set variable` |
| Build matrix | Turn "it depends on the build" into an experiment | Same input at `-O0` and `-O2`, with and without sanitizers |
| Compiler output | See what the optimizer did with your source | `clang++ -std=c++20 -O2 -S -o - file.cpp`, or [Compiler Explorer](https://godbolt.org) |
| libc++ hardening | Turn some library precondition violations into traps | `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_DEBUG` |
| Static analyzer | Path-sensitive checks without running | `clang++ -std=c++20 --analyze file.cpp` |
| Constant evaluation | Make the compiler diagnose core-language UB in a code path | Evaluate the path in a `static_assert` or `constexpr` context |
| `leaks` | Leak checks (ASan's leak detector is unsupported here) | `leaks --atExit -- ./prog` on an unsanitized build |

Hint 1 §4–§8 cover method and tools; Hint 2 lists the defaults and gaps that trip people up.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. What "undefined" means, and its neighbors

| Kind | The standard says | Example |
|---|---|---|
| Undefined behavior | No requirements at all, for the whole execution | Signed `int` overflow; reading an object after its lifetime ends |
| Unspecified behavior | One of several allowed outcomes; need not be documented | Order of evaluating function arguments |
| Implementation-defined | One allowed outcome, documented by the implementation | `sizeof(long)`; right shift of a negative value before C++20 |
| Library precondition violation | UB unless the library says otherwise | `front()` on an empty `std::vector`; a comparator that is not a strict weak ordering |
| Your component's invariant | Whatever the component's contract says | "quantities are never negative", "every ID in the index is live" |

"No requirements" includes behavior before the UB point. The compiler may assume that a UB-free execution is the only kind that happens, so code on a path that inevitably reaches UB can be changed or removed. C++26 adds an "erroneous behavior" category (P2795) for reading uninitialized automatic variables; in C++20 that read is still UB.

#### 2. A broad map of UB

Not exhaustive; cppreference's "Undefined behavior" page and the standard list more.

| Family | Examples |
|---|---|
| Object lifetime | Dangling pointer or reference; use after `delete`; use after the end of a temporary's lifetime; use of an object after a container reallocated it; calling a virtual function on a destroyed object; delete through a base pointer without a virtual destructor ([Module 10 brief](../module-10-polymorphism-virtual-static/BRIEF.md)) |
| Bounds | Reading or writing outside an array; pointer arithmetic beyond one-past-the-end, even without dereferencing; dereferencing `end()` |
| Uninitialized values | Reading an automatic variable or a heap object's member before writing it |
| Arithmetic | Signed overflow; division or remainder by zero; `INT_MIN / -1`; shift count negative or at least the operand's width; floating-point to integer conversion out of range |
| Types and representation | Accessing an object through a pointer or reference of an unrelated type (strict aliasing); misaligned access; loading a `bool` or `enum` with an invalid value; `static_cast` downcast to the wrong derived type |
| Allocation | Mismatched `new`/`delete[]`, `malloc`/`delete`; double free; freeing memory not from that allocator |
| Control flow | Flowing off the end of a non-void function (other than `main`); reaching `__builtin_unreachable()`; infinite loops with no observable side effects |
| Evaluation order | Unsequenced modifications of the same scalar (`i++ + i++`) |
| `const` | Modifying an object defined `const` through a cast-away pointer |
| Concurrency | Data races (out of scope until the concurrency milestone) |
| Library | Invalidated iterators, empty `std::optional` dereference, out-of-range `operator[]`, broken comparator requirements, `std::string_view` outliving its buffer |

#### 3. How optimizers use the "no UB" assumption

The optimizer does not look for UB and exploit it. It reasons from facts that hold in every UB-free execution, and those facts are wrong in yours.

- **Value ranges.** If signed overflow cannot happen, an expression can be simplified algebraically, a loop counter can be widened, and a comparison whose result would only differ under overflow can be folded to a constant.
- **Implied facts from operations already performed.** After a dereference, the pointer is assumed non-null. After an array index, the index is assumed in range.
- **Unreachable paths.** A path that must reach UB can be treated as never taken. Branches leading only to it, and code after it, can disappear.
- **Strict aliasing.** Stores through one type are assumed not to change objects of an unrelated type, so loads can be reused or reordered across them.
- **Lifetime.** An object whose lifetime has ended has no defined value, so stores into it can be dropped and loads from it can return anything.

Consequence for investigation: `-O0` and `-O2` are different programs when UB is present. "It works at `-O0`" is a data point, not a proof of correctness, and neither build is the "real" behavior.

#### 4. Investigation method

1. **Reproduce.** A failure you cannot trigger on demand cannot be verified as fixed. Record the exact build flags, input, environment variables, and output.
2. **Minimize.** Shrink the reproduction: the input, the code path, or both (§8).
3. **Localize.** Find the first point where state diverges from what the contract says it should be. That is often earlier than the crash.
4. **Hypothesize and test.** A hypothesis is a claim about the cause that predicts what an experiment will show ("if X, then changing Y makes the symptom move"). An experiment that changes several things at once cannot say which one mattered.
5. **Fix and verify.** The original reproduction stops failing, and you can explain why.
6. **Pin it.** Add a regression test for the issue (README [Check](README.md#check)).
7. **Explain.** Name the rule and the evidence.

An experiment can change one assumption at a time: optimization level, sanitizer on or off, a flag that changes a UB-related assumption (`-fwrapv`, `-fno-strict-aliasing`, `-ftrivial-auto-var-init=pattern`), or a different input. A symptom that moves when an assumption changes is evidence about the cause. A symptom that does not move is evidence too.

#### 5. Sanitizers: how they work

| | AddressSanitizer (ASan) | UndefinedBehaviorSanitizer (UBSan) |
|---|---|---|
| Mechanism | Shadow memory records which bytes are addressable. Allocations get poisoned redzones around them. Freed memory sits in a quarantine before reuse. Every instrumented load and store checks the shadow. | The compiler inserts a check before each operation of a covered kind (an add, a shift, a cast, an array index with a known bound). |
| Reports | Heap, stack, and global buffer overflow; use after free; use after scope; some double and invalid frees; container overflow for annotated containers | The checks listed by `-fsanitize=undefined` (Hint 2 has the exact list on this toolchain) |

Sanitizer instrumentation also changes layout, timing, and optimization. ASan and TSan cannot be combined in one build. MSan (uninitialized reads) is not available on this platform.

#### 6. Debugger essentials (lldb)

Build with `-g` so lldb can map instructions back to source. Core commands:

| Goal | Command |
|---|---|
| Start | `lldb ./prog`, then `run args...`; `process launch -- args` |
| Break | `b file.cpp:42`, `b function_name`, `breakpoint set -c 'i == 7' -f file.cpp -l 42` (conditional) |
| Where am I | `bt`, `frame select N`, `up`, `down` |
| Inspect | `frame variable` (`v`), `p expr`, `p *ptr`, `p container`, `memory read -c 32 addr` |
| Step | `n` (over), `s` (into), `finish` (out), `c` (continue) |
| Watch memory change | `watchpoint set variable name`, `watchpoint set expression -- address`; hardware watchpoints are few |
| Scripted runs | `lldb -o 'b f' -o run -o bt ./prog` |

A watchpoint answers "who changed this?", which a breakpoint cannot. In an optimized build, lldb marks frames `[opt]` and can show variables as `<variable not available>`; that is the optimizer's doing, not a debugger fault. lldb also stops automatically when a sanitizer reports (Hint 2).

#### 7. Reading compiler output

You do not need to read all assembly. Look for what is missing or constant.

- `clang++ -std=c++20 -O2 -S -o - file.cpp` prints arm64 assembly. Add `-g0` and pipe through `c++filt` to demangle names.
- `-O0` versus `-O2` side by side on a minimized function is often enough: a branch, load, or call present in one and absent in the other.
- `-Rpass=inline`, `-Rpass-missed=.*`, and `-Rpass-analysis=.*` print optimization remarks; `-emit-llvm -S` shows LLVM IR, which is often easier to read than assembly.
- Compiler Explorer runs upstream Clang, not Apple Clang. Results usually match for the same LLVM major version but are not guaranteed to (Hint 2 names one driver difference).

Things to recognize in arm64 output: `ldr`/`str` are loads and stores; `cmp` plus `b.<cond>` or `cset` is a comparison; `mov w0, #k` then `ret` returns a constant; `bl` is a call.

#### 8. Minimizing a reproduction

- **Input reduction.** Halve the input; keep the half that still fails; repeat (delta debugging). Individual records or values can then be simplified.
- **Code reduction.** Copy the failing path into a scratch file, inline helpers, delete statements one at a time, recompile, rerun.
- **1-minimal.** A reproduction is 1-minimal when removing any single remaining piece makes the failure disappear. Getting there costs time; how close you go is a tradeoff.
- **Sources of nondeterminism.** Varying input, dependence on uninitialized values or addresses, and changing flags between runs. A reproduction that depends on any of them can pass and fail on the same code.
- **The oracle.** Each reduction step needs a test for "still fails" (for example a sanitizer report kind and location, or a specific wrong value). A reduction that changes the symptom may have found a different problem.

#### 9. Regression tests for UB-class defects

- A test asserts observable behavior. UB has no guaranteed observable behavior.
- A sanitized test run that treats a report as fatal turns "UB occurred on this path" into a failure. Without the fatal setting, it does not.
- The curriculum's build rules require test checks to stay active with `NDEBUG`; `assert` disappears under it.
- Dimensions people weigh in a regression test: size, determinism, what its name and failure message tell a reader, and which builds it fails in without the fix. Which builds those are is your design.

#### 10. Well-defined alternatives that exist

Facilities the language, library, and compiler provide. Whether any fits a given fix is your call.

| Facility | Guarantees |
|---|---|
| `__builtin_add_overflow`, `__builtin_sub_overflow`, `__builtin_mul_overflow` (Clang/GCC) | Compute the wrapped result and return `true` when the true result does not fit |
| `std::cmp_less`, `std::cmp_equal`, ... (`<utility>`, C++20) | Mathematically correct comparison of mixed signed and unsigned integers |
| `std::in_range<T>(x)` (C++20) | Whether `x` is representable in integer type `T` |
| `std::ssize(c)` (C++20) | A signed size |
| `std::midpoint` (C++20) | Midpoint without overflow |
| `std::bit_cast<T>(x)` (C++20), `std::memcpy` | Reinterpret an object representation without aliasing UB |
| `std::numeric_limits<T>` | Bounds to compare against before an operation |
| `.at()`, `std::optional::value()` | Throw instead of UB on a bad index or an empty optional |
| Wider or unsigned types | Different ranges; unsigned arithmetic wraps by definition, which is defined but not automatically correct |

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

Verified with Apple Clang 17 (clang-1700.6.3.2), libc++ 20.1 (Apple), macOS arm64, `-std=c++20`, unless marked otherwise.

**UBSan**
- By default UBSan prints `runtime error: ...` and **keeps running**. A probe with signed overflow printed the report and exited with status 0. `-fno-sanitize-recover=undefined` or `UBSAN_OPTIONS=halt_on_error=1` made it abort (status 134).
- Each distinct source location is reported once per run. A loop that overflows at the same expression three times produced one report.
- `print_stacktrace=1` adds a call stack; without it you get only the file and line.
- On this toolchain `-fsanitize=undefined` enables: `alignment, array-bounds, bool, builtin, enum, float-cast-overflow, integer-divide-by-zero, nonnull-attribute, null, pointer-overflow, return, returns-nonnull-attribute, shift-base, shift-exponent, signed-integer-overflow, unreachable, vla-bound, vptr` (from `clang++ -###`). `return` and `unreachable` always abort.
- `array-bounds` checks only indexing into an array whose bound is visible in the expression's type. Out-of-bounds through a pointer and `std::vector::operator[]` out of range produced no UBSan report.
- `pointer-overflow` reports address wraparound, not arithmetic past one-past-the-end. Forming a pointer several elements past an array's end was not reported.
- `unsigned-integer-overflow` and `implicit-conversion` exist but are not in `undefined`, because what they flag is defined behavior. They can be useful investigation aids and noisy final settings.
- No Clang sanitizer here checks strict aliasing: `-fsanitize=type` is rejected by this compiler.

**ASan** (defaults read from the ASan runtime's own `ASAN_OPTIONS=help=1` output with Apple Clang 17 on macOS arm64; check yours the same way)
- `detect_leaks` is off, and turning it on prints `detect_leaks is not supported on this platform` and aborts. `-fsanitize=leak` is also rejected. macOS `leaks --atExit -- ./prog` works on an unsanitized build.
- `alloc_dealloc_mismatch` is **off** on macOS, so `new[]` paired with `delete` (or `malloc` with `delete`) is not reported by default. Set `ASAN_OPTIONS=alloc_dealloc_mismatch=1` to enable it. `new_delete_type_mismatch` (size mismatch on `delete`) is on.
- `detect_stack_use_after_return` is off by default; use-after-scope instrumentation is on.
- `halt_on_error` is on: ASan stops at the first report, unlike UBSan.
- `detect_container_overflow` is on. This libc++'s headers annotate `std::vector` and `std::deque` for ASan, so an access between a vector's `size()` and `capacity()` can be reported. `std::string`'s annotations are compiled out on this SDK (`__config_site` sets `_LIBCPP_INSTRUMENTED_WITH_ASAN` to 0), so an access past a string's size but inside its buffer is not reported. (Read from the headers.) A raw `new[]` allocation has no such annotation: reading past the logical size but inside the allocation is invisible to ASan.
- ASan cannot be combined with TSan (`-fsanitize=address,thread` is rejected). MSan is rejected for this target.

**libc++ hardening**
- The SDK's default hardening mode is `NONE` (`__config_site` sets `_LIBCPP_HARDENING_MODE_DEFAULT` to the `NONE` value).
- `FAST` and `EXTENSIVE` modes trap with no message (SIGTRAP, exit status 133 in a probe). `DEBUG` prints the failed assertion, for example `assertion __n < size() failed: vector[] index out of bounds`, then aborts (134).
- `_LIBCPP_ENABLE_ASSERTIONS` is removed: defining it is a hard error. `_LIBCPP_DEBUG` (the old iterator-tracking mode) is silently ignored.
- Hardening is precondition checks, not lifetime tracking: in a probe, `DEBUG` mode did not detect dereferencing an invalidated iterator.

**Arithmetic (C++20 rules)**
- C++20 made signed integers two's complement (P1236). Converting an out-of-range value to a signed integer type is now defined (modular), and left-shifting a negative value is defined. Signed arithmetic overflow, shift counts `>= width`, and `INT_MIN / -1` are still UB.
- Integer promotion: `std::uint16_t` and `std::uint8_t` operands promote to `int`. Multiplying two `std::uint16_t` values of 65535 overflowed `int`; UBSan reported it.
- Floating-point to integer conversion out of range is UB (UBSan `float-cast-overflow`), not saturation.
- Unsigned arithmetic wraps by definition. Defined is not the same as intended.

**Warnings**
- In Clang C++, `-Wsign-compare` is in `-Wextra`, not `-Wall`.
- An always-true `std::size_t i >= 0` loop condition produced no warning under the full build-rules flags. `-Wtautological-unsigned-zero-compare` reports it.
- `-Wsometimes-uninitialized` (on by default) caught a local scalar left unset on one path. Nothing warned about an uninitialized struct member read. `clang++ --analyze` flagged both.
- Lifetime warnings are partial. Returning a reference to a local (`-Wreturn-stack-address`) and binding a `std::string_view` to a temporary `std::string` (`-Wdangling-gsl`) were warned. A range-for over a member of a temporary (`for (x : make().items())`, which dangles in C++20; C++23's P2718 extends the lifetime) was not.
- `-Wunsequenced` (on by default) flags `i++ + i++`. Since C++17, `i = i++` is well-defined and not flagged.

**Optimizer and build differences**
- Strict-aliasing-based optimization is active at `-O2`; `-fno-strict-aliasing` turns it off. `char`, `unsigned char`, and `std::byte` may alias any object.
- Ordinary misaligned loads do not trap on arm64. A misaligned `int` read returned a value silently; only UBSan `alignment` reported it.
- An uninitialized local returned different values at `-O0` and `-O2`. `-ftrivial-auto-var-init=pattern` fills such variables with `0xAA` bytes (`-1431655766` as `int`).
- A non-void function missing a return on one path warned (`-Wreturn-type`, on by default), and its result differed between `-O0` and `-O2`.
- Apple's driver passes `-fno-strict-return` by default (visible in `clang++ -###`). Upstream Clang on Compiler Explorer does not, so generated code can differ.
- Constant evaluation diagnoses core-language UB: in a `static_assert`, signed overflow, an out-of-bounds array read, and an uninitialized read each became a compile error with a note naming the problem. It does not cover every kind of UB, only the path it evaluates, and only code that can be `constexpr` ([Module 9 brief](../module-09-compile-time-computation/BRIEF.md)).

**Debugger**
- lldb stops automatically at a UBSan report with a stop reason such as `Signed integer overflow`, inside `__ubsan_on_report`. Use `bt` or `up` to reach your frame. lldb documents the same behavior for ASan reports (not run here; see the ASan note above).
- Optimized frames show `[opt]`; variables may be `<variable not available>`.

**Lifetime**
- After `delete`, a pointer still holds the old address. Dereferencing it is UB, and nothing about the pointer's value tells you it is invalid.
- Lifetime extension applies only when a temporary is bound directly to a reference (for example a local `const T&` initialized from it). It does not pass through a function that returns a reference.
- A moved-from standard-library object is valid but unspecified. Calling an operation without preconditions on it (`size()`, assignment) is not UB. Calling one with preconditions (`front()`) depends on the state.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Baseline and triage
1. What would you need to have recorded before your first change to prove later that a change fixed something and broke nothing?
2. If two failures appear, how could fixing one change the symptoms of the other (Hint 1 §3)? What does that imply about order and rerunning?
3. A UBSan report appears in a run that exits 0 and whose checks pass. What does the exit status tell you about that run, and what does the report tell you that the exit status does not (Hint 2, UBSan)?

#### Decision 2 — Reproduction and minimization
1. What exactly is your oracle for "still fails" for this failure: a report kind, a value, a crash?
2. When you halve the input and both halves pass, what does that tell you about the failure?
3. Your reproduction fails only at `-O2`, and it stops failing when you delete a line that looks unrelated. What might that deletion have changed in what the optimizer could assume about the remaining code?

#### Decision 3 — Localization and evidence
1. Where does the state first diverge from what the contract says it should be, and how far is that from where the symptom appears?
2. A value is already wrong by the time you inspect it, and the code that writes it runs many times before the symptom appears. Which of those writes first produced a wrong value, how would you stop there, and how would you check whether the optimized build performs that write the way the source says (Hint 1 §6, §7)?
3. Which observation would distinguish your hypothesis from the next most likely explanation, and what experiment would produce it?
4. The symptom appears only at `-O2`, and lldb shows `<variable not available>` at the line you care about. What options do you have for seeing that state, and what does each one cost you as evidence about the `-O2` failure (Hint 1 §3, §6)?

#### Decision 4 — Fix placement and scope
1. Who should guarantee this invariant: the caller, the operation itself, or the type of the data?
2. If you fix it at the operation, what happens to every other caller that could produce the same bad state?
3. If the fix changes an interface, which contract question did the teacher answer, and what does the change cost callers?
4. For an input on which the operation cannot produce a correct result, what does the component's contract say should happen instead, and which facility in Hint 1 §10 expresses that, if any?

#### Decision 5 — Regression test design
1. What observable behavior does the fixed component guarantee for this input?
2. Run the test against the unfixed code: in which of your builds does it fail, and what does "fail" mean in each one (a failed check, a nonzero exit status, a printed report)?
3. If someone later compiles the tests with `NDEBUG`, which of your checks still run?
4. Months from now this test fails in someone else's change. What would they need to learn from its name and failure output alone to know what broke?

#### Decision 6 — Explaining each violated invariant or language rule (explain item)
1. Is the broken rule the language's, the standard library's, or the component's (Hint 1 §1)?
2. Can you point to the clause (cppreference page or standard section) or the contract sentence that the code violated?
3. For a language rule: what was the first operation at which the program's behavior became undefined, and was it before or after the point where the symptom appeared?

#### Decision 7 — Explaining a debug/optimized discrepancy with compiler output (explain item)
1. Which minimal function shows the discrepancy, and what instruction sequence differs between `-O0` and `-O2`?
2. Which fact from Hint 1 §3 would justify the compiler producing the `-O2` sequence?
3. Does the discrepancy remain if you change only one assumption-related flag (Hint 1 §4)? What does each outcome tell you?

#### Decision 8 — What clean sanitizer results do and do not establish (explain item)
1. Which inputs and which code paths did your clean sanitized runs execute, and which did they not?
2. For each family in Hint 1 §2, which build or tool in your setup could report it, if any (Hint 1 §5, Hint 2)?
3. Your sanitized runs used some set of compile flags and runtime settings, default or not. What does each of those settings mean for how far a clean result can be trusted (Hint 2)?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| What is UB, unspecified, implementation-defined? | cppreference "Undefined behavior"; standard [defns.undefined], [intro.abstract] |
| Why does the optimizer behave this way? | Chris Lattner, "What Every C Programmer Should Know About Undefined Behavior" (LLVM blog, 2011, three parts); John Regehr, "A Guide to Undefined Behavior in C and C++" (2010) |
| Which UBSan checks exist and what they flag | Clang docs "UndefinedBehaviorSanitizer" (Available checks; Runtime suppressions) |
| How ASan works; its runtime flags | Clang docs "AddressSanitizer"; google/sanitizers wiki "AddressSanitizerFlags" and "AddressSanitizerContainerOverflow"; `ASAN_OPTIONS=help=1 ./prog` |
| libc++ hardening modes | libc++ docs "Hardening Modes" |
| lldb commands | lldb.llvm.org "Tutorial" and "GDB to LLDB command map"; `help <command>` inside lldb |
| Reading compiler output | Compiler Explorer (godbolt.org); Clang docs "Options to Emit Optimization Reports" (`-Rpass`) |
| Arithmetic rules, promotion, shifts | cppreference "Arithmetic operators", "Implicit conversions" (integral promotion); P1236R1 (C++20 two's complement) |
| Mixed-sign comparisons and range checks | cppreference "std::cmp_equal, cmp_less, ...", "std::in_range", "std::ssize" |
| Type punning and aliasing | cppreference "reinterpret_cast" (Type aliasing), "std::bit_cast", "Object" (alignment) |
| Lifetimes of objects and temporaries | cppreference "Lifetime", "Reference initialization" (Lifetime of a temporary), "Range-based for loop" (Temporary range expression); P2718R0 (C++23) |
| Iterator invalidation rules | cppreference container pages, "Iterator invalidation" sections |
| Constant evaluation as a UB check | cppreference "Constant expressions" (core constant expression conditions) |
| Uninitialized reads in C++26 | P2795 "Erroneous behaviour for uninitialized reads" |
| Investigation method and minimization | Andreas Zeller, *Why Programs Fail* (delta debugging); David Agans, *Debugging: The 9 Indispensable Rules* |
| Leaks on macOS | `man leaks` |
| Next module's recoverable errors versus contract violations | [Module 12 brief](../module-12-error-handling/BRIEF.md) |
