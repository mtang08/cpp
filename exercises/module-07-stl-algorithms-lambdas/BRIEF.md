# Module 7 brief — STL Algorithms, Lambdas, and Views

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

Most batch processing in C++ is a pipeline of standard algorithms: select, order, group, reduce. Each algorithm has a written contract (what it requires of its iterators and callables, what it promises, how many operations it may perform), and code can compile cleanly while breaking one. Lambdas and views (`std::span`, `std::string_view`, ranges views) make pipelines short, and both can refer to storage they do not own. The capstone's deterministic queries over replayed events reuse all of this. [Module 8](../module-08-memory-layout-cache-performance/BRIEF.md) measures layouts of similar event data, and Modules 12 and 13 come back to borrowed and owned results.

### The task in brief

From the README's [Build](README.md#build), [Check](README.md#check), and [Scope](README.md#scope) sections:
- Input: already-validated in-memory records (instrument name, timestamp, unique sequence number, event kind, quantity) in arbitrary order. The input stays unchanged.
- Filter by instrument and a half-open timestamp interval.
- Order chronologically, breaking ties by sequence number.
- Summarize per instrument (event count, quantity sum), ordered lexicographically by instrument. An empty selection produces empty output. Detect aggregate overflow.
- You choose the API and the standard containers, using standard algorithms where they fit. Returned results stay valid after the input is destroyed; borrowed views only within lifetimes you document.
- Public declarations, implementation, and a separate test executable are split. Build support may be supplied.
- Hand-computed tests: empty input, boundaries, ties, mixed instruments, overflow, input preservation. Explain complexity, comparator correctness, and capture/view lifetimes.
- Out of scope: parsing, order-book state, custom sorting algorithms, a mandatory ranges framework.

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Record and result types.** Field types (instrument as `std::string`, a fixed-size array, or a view; timestamp as an integer or a `std::chrono` type; kind as `enum class`; quantity width and signedness) and what the results contain (copied records, indices, summary structs). Dimensions: validity after input destruction, copy cost, value range, `-Wconversion` friction.
2. **API shape.** Free functions or a class. Input taken as `const std::vector<T>&`, `std::span<const T>`, or a template range. One combined query or separate steps. How filter criteria are passed. Whether callers can supply callables, and if so as template parameters, `std::function`, or function pointers. Dimensions: header/source split, flexibility, call overhead, number of things to test.
3. **Selection and ordering pipeline.** Which algorithms select (`copy_if`, a copy then `remove_if` or `partition`, a ranges view, a loop). Whether you filter or sort first. What gets sorted (records, indices, pointers) and with which sort. Dimensions: complexity, element copies and moves, extra memory, input preservation.
4. **The ordering comparator** (README explain item: comparator correctness). How you express it (lambda, named function object, free function, projection, tuple comparison, defaulted `<=>`), where it lives, and how you argue it is correct.
5. **Summary construction.** Ordered map, unordered map then sort, or sort then group adjacent runs. Which step produces the lexicographic order. Dimensions: complexity with K instruments, allocations, determinism.
6. **Overflow detection and reporting.** Accumulator type, detection technique (pre-check, compiler builtin, wider type), and how the caller learns about it (exception, error value, `std::optional`). Dimensions: portability, cost, testability, what partial output means.
7. **Views and captures** (README explain item: capture/view lifetimes). Where, if anywhere, you hold non-owning things (span or `string_view` parameters, view members or keys, ranges views, by-reference captures), and what lifetime you document for each.
8. **Test strategy.** How you hand-compute expectations and show input preservation. Whether you also test the Build requirement that results stay valid after input destruction, and if so how.
9. **Complexity** (README explain item). The cost of each step and of the whole pipeline, in terms you define.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- Is filtering one query that applies instrument and interval together, or two separate operations? Can a caller ask for every instrument?
- Do summaries cover the filtered selection or the whole input? Does the chronological ordering apply to the filtered selection?
- Does event kind affect the count or the quantity sum, or are all kinds treated the same?
- What does "already validated" let you assume beyond unique sequence numbers (quantity sign and range, nonempty instrument names, timestamp range)?
- If the interval's start is after its end, is that an empty selection or a precondition violation?
- When overflow is detected, must the caller still get any results, such as the summaries for instruments that did not overflow? (How it is reported is Decision 6.)
- Does "lexicographically" mean byte-wise `std::string` order (case-sensitive, so `"Z"` sorts before `"a"`), or something else?

### Suggested first step

Write down your answers to the contract questions. Then set up the test executable with a check helper that survives `NDEBUG` (a build rule) and an empty-input case. Add one capability at a time, each with its hand-computed cases, and run the normal and sanitizer builds as you go.

### Tools for this module

- **Warnings.** From this module the [build rules](../../curriculum.md#build-rules) add `-Wconversion -Wshadow` to `-Wall -Wextra -Wpedantic`. What each covers in Clang is in Hint 2, Diagnostics.
- **Sanitizers.** `-fsanitize=address,undefined` with `-g`. UBSan reports and keeps running by default, so a test can exit 0 with a report in stderr; `-fno-sanitize-recover=undefined` makes reports fatal.
- **libc++ hardening.** `-D_LIBCPP_HARDENING_MODE=_LIBCPP_HARDENING_MODE_FAST` (or `_EXTENSIVE`) bounds-checks `operator[]` on `std::vector`, `std::span`, and `std::string_view`.
- **Test helpers.** `std::ranges::is_sorted` (with a comparator or projection), `std::ranges::equal`, and C++20 defaulted `operator==` keep expectations short.
- **lldb.** `b file.cpp:line`, `frame variable`, `p expr`, `bt`. A lambda body appears in backtraces as `operator()` of a compiler-named closure type.
- **Compiler Explorer** (godbolt.org) at `-O2`: compare a call through a template callable parameter with one through `std::function`.
- **`NDEBUG`** removes `assert`; the build rules require test checks that survive it.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. Algorithm contracts

Every standard algorithm on cppreference lists the same parts:
- **Requirements:** the iterator category (`std::sort` needs random-access iterators, so it cannot sort a `std::list` or a `std::map`), and what the callable must satisfy.
- **Preconditions:** for example, `lower_bound` and `equal_range` need a range partitioned with respect to the value you search for, and a sorted range satisfies that.
- **Effects and return value:** `copy_if` returns the end of what it wrote. `remove_if` returns the new logical end and does not erase anything.
- **Complexity:** a bound on comparisons, predicate calls, or swaps, not on wall time.

Output goes either through an inserter (`std::back_inserter`) or into a range you have already sized. Mutating algorithms (`sort`, `remove_if`, `partition`, `unique`) need a non-const range.

Standard complexity guarantees (N = number of elements in the range):

| Algorithm | Guarantee |
|---|---|
| `copy_if`, `remove_if`, `count_if` | exactly N predicate calls |
| `partition` | N predicate calls; at most N/2 swaps with bidirectional iterators |
| `stable_partition` | N predicate calls; O(N log N) swaps, O(N) with enough extra memory |
| `sort` | O(N log N) comparisons |
| `stable_sort` | O(N log² N) comparisons; O(N log N) with enough extra memory |
| `lower_bound` / `upper_bound` | about log₂ N + 1 comparisons |
| `equal_range` | about 2 log₂ N + 1 comparisons |
| `accumulate`, `transform`, `for_each` | exactly N operations |
| `std::map` insert or find | O(log size) comparisons |
| `std::unordered_map` insert or find | O(1) on average, O(size) in the worst case |

These bounds count operations, not their cost. Comparing two `std::string`s costs up to the length of the shorter string, and moving a record with a `std::string` member costs more than moving an integer.

#### 2. Strict weak ordering and equivalence

Sorting algorithms, ordered containers, and binary searches need a comparator `comp` that is a strict weak ordering:

| Property | Meaning |
|---|---|
| Irreflexive | `comp(a, a)` is false |
| Asymmetric | if `comp(a, b)` then not `comp(b, a)` |
| Transitive | `comp(a, b)` and `comp(b, c)` imply `comp(a, c)` |
| Transitive equivalence | if `a` is equivalent to `b`, and `b` to `c`, then `a` is equivalent to `c` |

Here "equivalent" means `!comp(a, b) && !comp(b, a)`. These algorithms and containers use equivalence, not `operator==`. Two records can be equivalent under a comparator while differing in other fields.

Ways to compare on more than one key:
- **Tuples.** The relational operators on `std::tuple` compare lexicographically, element by element. `std::tie(x, y)` builds a tuple of references without copying.
- **Defaulted `operator<=>`.** Compares all members in declaration order.
- **Projections.** Ranges algorithms take one, such as `std::ranges::sort(r, {}, &T::member)`. The comparator then sees the projected values.

#### 3. Stable and unstable sorting

A stable sort keeps equivalent elements in their original relative order. `std::sort` makes no such promise. `std::stable_sort` does, at the cost of extra memory or more comparisons. Stability only affects elements that the comparator calls equivalent.

#### 4. Lambdas and closures

A lambda expression creates a closure object of a unique, unnamed class type. Its captures become data members.

| Capture | What the closure holds |
|---|---|
| `[x]` | a copy of `x`, made when the closure is created |
| `[&x]` | a reference to `x`; no lifetime extension |
| `[=]`, `[&]` | defaults: capture whatever the body uses, by copy or by reference |
| `[y = expr]` | init-capture: a new member initialized from `expr` (can move in) |
| `[this]` / `[*this]` | the `this` pointer, or a copy of the whole object (C++17) |

By-copy members are const inside `operator()` unless the lambda is `mutable`. A generic lambda (`[](const auto& e) { ... }`) has a templated `operator()`. A lambda with no captures converts to a plain function pointer.

#### 5. Callable types and how to accept them

| Parameter form | Call | Notes |
|---|---|---|
| Template parameter (`F f`, optionally constrained with `std::predicate<F, const T&>`) | can be inlined | one instantiation per callable type; must be visible in the header |
| `std::function<R(Args...)>` | indirect call through type erasure | one non-template signature; may allocate; target must be copy-constructible |
| Function pointer | indirect call | only captureless lambdas and plain functions convert |

`std::invoke` calls any of these, as well as member pointers. `std::move_only_function` (C++23) and `std::function_ref` (C++26) are not available in C++20.

#### 6. Borrowed views

`std::string_view` and `std::span<T>` are a pointer plus a size. They own nothing, so copying one copies the borrow, not the data. A view is valid only while the storage it points to is alive and has not moved. A `std::vector` reallocation, assigning to a `std::string` (the standard allows that to invalidate pointers into it), and destroying the owner all end that validity. A view member in a struct borrows the same way, and so do all copies of the struct.

Ranges views (`std::views::filter`, `std::views::transform`) are lazy: they hold the underlying range (by reference, for an lvalue) plus the callable, and run the callable during iteration. `std::ranges::borrowed_range` marks ranges whose iterators may outlive the range object (`span`, `string_view`, and lvalue references). If you call a ranges algorithm that returns an iterator on a temporary that is not a borrowed range, it returns `std::ranges::dangling` instead.

Documenting a borrow means stating which object must stay alive, and unmodified in what ways, for how long.

#### 7. Owned results

A value that copies everything it needs is independent of the input. Anything that refers into the input (pointers, iterators, views, references) depends on the input's lifetime. An index is a plain number whose meaning is relative to one particular input.

#### 8. Grouping and reducing

- **Ordered associative containers** (`std::map`) keep keys sorted by their comparator. **Unordered** ones hash, and their iteration order is unspecified.
- **Sort then group:** after sorting by a key, equal keys are adjacent. `std::equal_range`, `std::adjacent_find`, or a loop can find the runs.
- **Heterogeneous lookup.** A transparent comparator (`std::less<>`) lets `std::map<std::string, V, std::less<>>::find` accept a `std::string_view`. Unordered containers need both a transparent hash and a transparent equality (C++20).
- **Reductions.** `std::accumulate` folds left to right. Its accumulator has the type of the initial value. `std::reduce` and `std::transform_reduce` may regroup and reorder operations, so they assume an associative and commutative operation.

#### 9. Integer overflow

Signed overflow is undefined behavior. Unsigned arithmetic wraps modulo 2ⁿ, which is defined but usually still wrong for a sum. Detection techniques fall into three families:
- **Range pre-check:** compare against `std::numeric_limits<T>::max()` / `min()` before adding.
- **Compiler builtins:** Clang's `__builtin_add_overflow(a, b, &out)` returns `true` when the mathematically exact result does not fit in `out`.
- **Wider accumulator:** add in a wider type, then check the range.

Standard C++20 has no checked-add function. C23's `ckd_add` in `<stdckdint.h>` is C, not C++20. Clang provides that header, and a probe using it compiled in C++20 mode, but that is a Clang extension.

#### 10. Half-open intervals

`[begin, end)` contains `begin` and excludes `end`. Its length is `end - begin`, it is empty when `begin == end`, and adjacent intervals `[a, b)` and `[b, c)` do not overlap. Iterator ranges use the same convention.

#### 11. Value comparison for tests

In C++20, `bool operator==(const T&) const = default;` compares members in declaration order. `std::vector<T>`'s `operator==` compares sizes, then elements in order using the element type's `operator==`.

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

**Sorting and comparators**
- Meeting the comparator requirements is the caller's job. The standard says nothing about what `std::sort` does when they are violated. `std::ranges::sort` constrains its comparator with `std::strict_weak_order`, but concepts check only syntax (callable, returns something boolean-testable). They cannot check the semantic properties.
- `std::sort` is not stable, but small inputs can look stable. With this toolchain's libc++ (`_LIBCPP_VERSION` 200100), a probe sorted random keys 200 times at each size, both with plain `int` records and with records holding a `std::string`. Equivalent elements kept their input order every time up to 23 elements. From 24 up they often did not: how often depended on how many keys tied (nearly every run with keys drawn from 3 values, a minority of runs with keys drawn from 1000). This is an implementation detail that can change.
- `std::stable_sort` may allocate a temporary buffer. Its comparison bound depends on whether that memory is available.
- `std::string` comparison goes character by character through `char_traits<char>::lt`, which compares as `unsigned char`. Uppercase ASCII sorts before lowercase (`"Z" < "a"`), and a prefix sorts first (`"AB" < "ABC"`).
- Calling a mutating algorithm on a const range fails to compile, but the error appears deep inside libc++ headers. A probe of `std::sort` on a `const std::vector&` reported it in `sift_down.h`. Read the "in instantiation of" notes back to your own line.

**Numbers and overflow**
- `std::accumulate(first, last, 0)` adds in `int` because the literal `0` is an `int`, even when the elements are `std::int64_t`. A probe with `-Wconversion` gave no warning: the narrowing happens inside a system header, where warnings are suppressed.
- Once a signed addition overflows, the behavior of the whole program is undefined, not only the value of the sum. The optimizer may assume signed overflow never happens and simplify comparisons on that assumption.
- UBSan reports signed overflow only when it happens at runtime. If the addition is inside a standard algorithm, the report points into libc++. A probe's report pointed to `__numeric/accumulate.h`. Unsigned wraparound is not undefined, so `-fsanitize=undefined` does not report it. Clang's separate `-fsanitize=unsigned-integer-overflow` does.
- On macOS arm64, `std::int64_t` is `long long`, and `long` is also 64 bits. UBSan messages and overload sets show `long long`.
- `std::reduce` may regroup additions. Mathematically the result is the same, but whether an intermediate sum overflows can depend on the grouping.

**Lambdas and callables**
- Every lambda expression has its own type, even when two are textually identical.
- A by-copy capture copies when the closure is created. Later changes to the original are not seen.
- In a member function, `[=]` captures the `this` pointer, not a copy of the object, and members are read through that pointer. C++20 deprecates the implicit `this` capture, and Clang warns (`-Wdeprecated-this-capture`).
- Algorithms may copy function objects freely unless they say otherwise. State inside a predicate or comparator is not reliably shared across calls. `std::for_each` is an exception: it returns its function object, so state collected in it can be read afterward.
- `std::function` needs a copy-constructible target. A lambda that captures a `std::unique_ptr` does not compile into one (probed). In this libc++, `sizeof(std::function<bool(int)>)` is 32. A probe stored a closure with 16 bytes of captures inline but heap-allocated one with 24 bytes. That is an implementation detail.

**Views and lifetimes**
- A `const T&` parameter binds to temporaries. A temporary created in a call expression lives until the end of that full-expression.
- Lifetime extension applies only when a temporary binds directly to a reference, such as a local `const T&` variable. It does not apply to `std::string_view` or `std::span` objects, or to references returned from a function (a Module 1–2 mistake: a reference does not extend a local's lifetime).
- Reference and view members are valid non-owning observers as long as the referent outlives the observer (Module 4, Q2). Keeping a value member where you meant to observe gives a stale copy instead (Module 4, S2).
- Anything that makes a `std::vector` reallocate invalidates every pointer, reference, iterator, and span into it (see the [Module 6 brief](../module-06-stl-containers-iterators/BRIEF.md)).
- `std::string_view::data()` need not point to a null-terminated string.
- `std::views::filter` cannot be iterated through a `const&`, because its `begin()` caches its result and is non-const (probed). It is not a borrowed range.
- C++20 has no `std::ranges::to` and no `std::views::chunk_by` (both C++23). libc++ rejects them under `-std=c++20` (probed). A filtered view over a vector is a common range, so `std::vector<T>(view.begin(), view.end())` works.

**Containers**
- `std::map<std::string, V, std::less<>>::find` accepts a `std::string_view`, but in C++20 `operator[]` and `try_emplace` still need a `std::string` key (probed). `std::unordered_map<std::string, V>::find(std::string_view)` does not compile without a transparent hash and equality. libc++ supports both once they are supplied (probed).
- The iteration order of an unordered container is unspecified. It can differ between implementations and change after a rehash.
- `std::map::operator[]` inserts a value-initialized element when the key is missing.

**Diagnostics**
- In Clang, `-Wconversion` includes `-Wsign-conversion` and `-Wshorten-64-to-32`, so `int n = v.size();` warns (probed).
- UBSan's default is to report and continue. A probe that overflowed a signed sum exited 0 with the report in stderr, and 134 (abort) when built with `-fno-sanitize-recover=undefined`.
- An out-of-range `std::span` index trapped (SIGTRAP) under both the `_FAST` and `_EXTENSIVE` libc++ hardening modes (probed); the same index with no hardening mode set is not checked.
- Clang's `-Wshadow` does not warn when a lambda parameter, or a local inside a lambda, shadows an enclosing local that the lambda does not capture. `-Wshadow-uncaptured-local` (in `-Wshadow-all`) does. A member function parameter that shadows a field warns under `-Wshadow`. A constructor parameter that shadows a field warns only under `-Wshadow-field-in-constructor` (also in `-Wshadow-all`). All probed.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Record and result types
1. Which fields does each capability (filter, order, summarize) read, and which fields must each output contain?
2. For each field, what range of values must its type hold, and what will you do with it: compare it, subtract it, or sum it? (Hint 1 §9; Hint 2, Numbers.)
3. If a caller destroys the input vector right after your function returns, which members of your result types still point at memory the input owned? (Hint 1 §7.)

#### Decision 2 — API shape
1. For each input form in Decision 2, what can a caller pass without first copying into a new container, and what does that form require of your header and of your tests? Which callers does this exercise actually have? (Hint 1 §5–6.)
2. Which combinations of filter, order, and summarize should a caller be able to request? How does your answer change the number of functions you must test?
3. If any function accepts a caller-supplied callable, can it stay a non-template function declared in your header and defined in the source file? What does each callable form in Hint 1 §5 require for that?

#### Decision 3 — Selection and ordering pipeline
1. Which standard algorithms keep the elements that match a predicate without modifying the source, and what does each require of its output? (Hint 1 §1.)
2. Write the total work of sorting before selecting and of selecting before sorting in terms of N and the selection size S. How do the two compare as S ranges from zero to N?
3. With your record type, what does one swap during a sort copy or move? What would change if you sorted something smaller than the records, and what would you pay to get back to the records afterward? What would `stable_sort` give you over `sort` here, and at what cost? (Hint 1 §3.)

#### Decision 4 — The ordering comparator (explain item)
1. State "chronological with sequence-number tie breaking" in words as a comparison of two records. Which fields does it read, and in what priority?
2. Check your comparator against each row of the table in Hint 1 §2. Is there any pair of records for which `comp(a, b)` and `comp(b, a)` are both true, or `comp(a, a)` is true?
3. Under your comparator, which pairs of distinct records, if any, are equivalent? (Hint 1 §2.)
4. If you reuse the comparator somewhere else (a binary search, a test's `is_sorted` check, an ordered container), what does that use require of it, and does your argument still hold?

#### Decision 5 — Summary construction
1. Which step in your pipeline produces the lexicographic order: a container's invariant, a sort, or something earlier?
2. With N selected events and K distinct instruments, how many key comparisons or hash computations does each approach in Hint 1 §8 perform? What does one comparison cost when the keys are strings?
3. Does an empty selection pass through your aggregation with no special case, or does it need its own path? What does the test for it check?

#### Decision 6 — Overflow detection and reporting
1. Which values in a summary grow with the input, and what limits how large or small each one can get?
2. With the detection technique you chose, in which type is an out-of-range result computed, if it is computed at all, and when does your code first look at it? What do Hint 1 §9 and Hint 2, Numbers, say about that computation?
3. If quantities can be negative under your contract answer, which directions of overflow can occur? Could a running sum overflow partway through and still have an in-range final total? Does your contract count that as overflow, and does your answer depend on the order in which you add?
4. When one instrument's sum overflows and the others do not, what exactly does the caller receive, and what does your overflow test assert about it?

#### Decision 7 — Views and captures (explain item)
1. List every non-owning thing your code creates: reference parameters, spans and string views, iterators, pointers, by-reference captures, ranges views. What object does each one refer to?
2. For each one, which event ends its validity: the referent's destruction, a reallocation, a modification, or the end of a full-expression? (Hint 1 §6; Hint 2, Views and lifetimes.)
3. Which of them can outlive the call that created them? For each one that can, what exactly does your documentation tell the caller to keep alive, and for how long?
4. For each lambda: is it called only during the call that created it, or is it stored or returned? How does that change what a by-reference capture in it refers to by the time it runs?

#### Decision 8 — Test strategy
1. For each README check (empty, boundaries, ties, mixed instruments, overflow, input preservation), what is the smallest input that fails if the matching piece of code is wrong?
2. For the interval boundaries, which timestamps relative to each endpoint must appear in the input? (Hint 1 §10.)
3. Suppose your comparator ignored the sequence number. Which tie input would make your test fail, and would it fail on every run? (Hint 2, Sorting.)
4. For input preservation, what do you compare against? If you test validity after destruction, how does the test end the input's lifetime before reading the results, and what would a normal build and a sanitizer build each show if a result still referred to the input?

#### Decision 9 — Complexity (explain item)
1. For each step of your pipeline, which guarantee in the Hint 1 §1 table applies, and to which N: the input size, the selection size, or the number of instruments?
2. Which costs do those guarantees leave out for your types, such as string comparisons, element moves, and allocations?
3. Which term dominates when the selection is nearly empty, and which when it is the whole input?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| What does a given algorithm require, return, and guarantee? | cppreference: the algorithm's page, "Complexity" and "Notes" sections; "Algorithms library" overview |
| What must a comparator satisfy? | cppreference: "Named requirements: Compare"; `std::strict_weak_order` |
| Stable versus unstable sorting | cppreference: `std::sort`, `std::stable_sort` |
| Ranges algorithms and projections | cppreference: "Constrained algorithms", `std::ranges::sort` |
| Lambda syntax, captures, `this` capture | cppreference: "Lambda expressions"; *Effective Modern C++* Items 31–34 |
| `std::function` versus `auto` and templates | cppreference: `std::function`; *Effective Modern C++* Item 5 |
| What `std::span` / `std::string_view` hold | cppreference: `std::span`, `std::basic_string_view` |
| When a temporary's lifetime is extended | cppreference: "Reference initialization", section "Lifetime of a temporary" |
| Borrowed ranges and `std::ranges::dangling` | cppreference: `std::ranges::borrowed_range`, `std::ranges::dangling` |
| Ranges views available in C++20 | cppreference: "Ranges library" (check each view's version tag) |
| Heterogeneous lookup in maps | cppreference: `std::map::find` (overloads with `K`), `std::unordered_map::find` |
| `accumulate` versus `reduce` | cppreference: `std::accumulate`, `std::reduce` |
| Signed overflow and checked arithmetic | cppreference: "Arithmetic operators" (overflows); Clang docs: "Checked Arithmetic Builtins" |
| UBSan checks and flags | Clang docs: "UndefinedBehaviorSanitizer" |
| libc++ hardening modes | libc++ docs: "Hardening Modes" |
| Clang warning groups (`-Wshadow-all`, `-Wconversion`) | Clang docs: "Diagnostic flags in Clang" |
| Iterator and reference invalidation | cppreference: "Containers library", iterator invalidation table; [Module 6 brief](../module-06-stl-containers-iterators/BRIEF.md) |
| How libc++ implements `std::sort` (after your implementation works) | libc++ source: `<__algorithm/sort.h>` in the SDK's `c++/v1` directory |
