# Module 9 brief — Compile-Time Computation

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

Protocol software is full of small, fixed tables: message tags, field counts, sizes. If one is wrong, every parse that uses it is wrong. This module has you make the compiler check such a table's invariants during the build. The same three event kinds are dispatched in Module 10 ([brief](../module-10-polymorphism-virtual-static/BRIEF.md)), parsed in Module 12, and replayed in the capstone. `static_assert` and concepts from Module 5 ([brief](../module-05-templates-type-deduction/BRIEF.md)) come back, applied to values instead of types.

### The task in brief

From the README's [Build](README.md#build), [Check](README.md#check), and [Scope](README.md#scope) sections:
- Metadata for ADD, CANCEL, and EXECUTE: a unique code (the uppercase name as text) and an expected field count that includes the tag. ADD has 5, CANCEL 2, EXECUTE 3, matching the [capstone input contract](../module-15-order-book-replay/README.md#input-contract).
- A table that fails to compile if two entries share a code or if a kind is missing.
- A lookup that works both in constant expressions and at runtime. An unknown code at runtime produces an explicit no-result value.
- You choose the representation. Keep it small enough to explain, and use compile-time machinery only where it enforces a real invariant.
- Checks: compile-time examples that should compile and examples that should fail, plus runtime checks for each kind and for unknown codes.
- Two explanations: `constexpr` versus `consteval`, and why runtime input still needs validation.
- Out of scope: a general metaprogramming library, a parser, and forcing all logic to run at compile time.
- [Build rules](../../curriculum.md#build-rules): C++20, `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`, normal and ASan/UBSan builds, tests still effective with `NDEBUG`, library code kept separate from tests.

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **How a kind and its metadata are represented.** A kind could be an enumeration, the text code itself, or a position in the table. Metadata could be one record per kind or parallel data. Dimensions: how many places list the kinds, type safety at call sites, and what `-Wconversion` asks of you.
2. **Table storage and placement.** `std::array`, a built-in array, or something else. It could be a namespace-scope variable in a header, a static data member, or a function that returns the table. Dimensions: whether it can be used in constant expressions, linkage across translation units, and readability.
3. **Which invariants are enforced, and how.** The README names duplicate codes and missing kinds. Decide whether anything else counts as a "real invariant". Then choose where the check lives: a check over the finished table, or checks built into how entries or the table are constructed. Dimensions: whether the check can be bypassed, how clear the diagnostic is, how much machinery it needs, and how you will show it failing.
4. **Lookup interface.** Key type; how the no-result case is expressed (for example `std::optional` of a value, a pointer, or a wrapper around a reference); which specifier it carries; and whether one function serves both contexts. Dimensions: copying versus referring into the table, misuse resistance, and whether it compiles for every caller you need.
5. **Compile-time evidence.** How "should compile" and "should not compile" examples are written, kept, and rerun. Dimensions: automation, and confidence that a failure happens for the intended reason.
6. **`constexpr` versus `consteval`** (README explain item).
7. **Why runtime input still needs validation** (README explain item), when the table is checked at compile time.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- What is the lookup key: the text code only, or also the kind? The README says "lookup" without naming one.
- An unknown code at **runtime** must produce a no-result value. In a **constant expression**, should an unknown code also produce no result, or is a compile error acceptable?
- What form should the failing compile-time examples take for review: an automated target that expects compilation to fail (the assistant may supply build support), or documented snippets you demonstrate?
- Does a header-only library plus a separate test executable satisfy "separate library code from tests"? Definitions used in constant expressions must be visible where they are used.

### Suggested first step

Write each invariant as one plain sentence about the table, then write the smallest table edit that should break it. Then work one invariant at a time, keeping each one's failure example beside it.

### Tools for this module

- **Fast compile probes.** `clang++ -std=c++20 -fsyntax-only probe.cpp` type-checks and runs constant evaluation without code generation or linking. A five-line probe answers most questions here.
- **Reading constant-evaluation diagnostics.** After a "not a constant expression" error, Clang's `note:` lines name the operation that was not allowed ("read of non-const variable", "subexpression not valid in a constant expression") and give an "in call to ..." chain with argument values. Read the notes, not just the first line.
- **Expected-failure compiles.** `-D` macros select a block of one source file per compile, and a script can check the exit status. Clang's `-Xclang -verify` mode checks the diagnostics a file produces against `// expected-error {{...}}` comments in it (Clang Internals Manual, "Verifying Diagnostics").
- **Seeing what reached the binary.** `clang++ -S` (assembly), `objdump -d`, `nm -C` (symbols), or Compiler Explorer (godbolt.org) show which functions and data exist in the compiled program and where calls happen.
- **Compiler flags.** Clang accepts some C++23 features in C++20 mode with a `-Wc++23-extensions` warning; `-pedantic-errors` makes those errors. `-fconstexpr-steps=` and `-fconstexpr-depth=` adjust the evaluator's limits; a table this size should not reach them.
- **Runtime path:** ASan/UBSan builds, an `NDEBUG` build of the tests, and lldb.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. Constant evaluation and runtime execution

The compiler contains an evaluator that can execute a subset of C++ during compilation. The result of a successful constant evaluation is a value baked into the program. These contexts **require** a constant expression, so the evaluator must succeed or compilation fails:

| Context | Example |
|---|---|
| `static_assert` condition | `static_assert(sizeof(long) == 8);` |
| Initializer of a `constexpr` variable | `constexpr int limit = compute_limit();` |
| Initializer of a `constinit` variable | `constinit int counter = 0;` |
| Non-type template argument, array bound | `std::array<int, n_slots()> a;` |
| `case` label, enumerator value, `if constexpr` condition | `case max_code():` |

Terms to look up: *core constant expression*, *manifestly constant-evaluated*, *immediate invocation*.

#### 2. What stops an expression from being constant

The evaluator rejects an evaluation that reaches any of these:
- Reading a variable whose value is not usable in constant expressions. A `constexpr` variable is usable. A `const` integral or enumeration variable initialized with a constant expression is usable too.
- Calling a function that is not `constexpr` or `consteval`.
- Evaluating a `throw` expression.
- Undefined behavior, such as an out-of-bounds access, signed overflow, or reading the inactive member of a union.
- A heap allocation that is still alive when the evaluation ends.
- A comparison whose result is unspecified, such as comparing the addresses of two string literals.

#### 3. The specifiers

| Specifier | Applies to | Implies `const`? | Since | Term to look up |
|---|---|---|---|---|
| `constexpr` | variables | yes | C++11 | constexpr variable |
| `constexpr` | functions | n/a | C++11 (rules relaxed in C++14 and C++20) | constexpr function |
| `consteval` | functions only | n/a | C++20 | immediate function |
| `constinit` | variables with static or thread storage duration only | no | C++20 | constant initialization |

- A `constexpr` variable must be initialized by a constant expression and is then itself usable in constant expressions.
- A `constinit` variable must be *initialized* by a constant expression. After that it is an ordinary variable, mutable unless also declared `const`. Its purpose is ruling out dynamic initialization of globals.
- For the function specifiers, what each permits and forbids at the call site is the subject of the README's explanation item. Hint 3 suggests a probe for working it out. Generic syntax: `consteval int square(int x) { return x * x; }`.

#### 4. `static_assert`

- It is a declaration, so it can appear at namespace, class, or block scope, and it is checked during compilation.
- The condition must be a constant expression convertible to `bool`. The message is optional (C++17) and must be a string literal in C++20.
- The `NDEBUG` macro does not affect it. It only disables `assert`.
- Inside a template, a condition that depends on a template parameter is checked when the template is instantiated.

#### 5. Data the evaluator can hold

- *Literal types* can appear in constant expressions: integers, enumerations, pointers, `std::string_view`, `std::array` and aggregates of literal types, and `std::optional<T>` for suitable `T` (a trivially destructible literal type qualifies).
- `std::string` and `std::vector` can be used *inside* a constant evaluation in C++20 (P0784, "transient allocation"). Their heap memory must be released before the evaluation ends.
- `std::array<T, N>` is a fixed-size aggregate whose members are usable in constant expressions. `std::to_array` (C++20) builds one from a braced list and deduces `N`.
- Most of `<algorithm>`, including `std::ranges` algorithms, is `constexpr` in C++20 (libc++ defines `__cpp_lib_constexpr_algorithms`).
- `enum class` values do not convert implicitly to integers. `std::underlying_type_t` names the underlying type.

#### 6. Where compile-time entities live

- A function used in a constant expression must have its definition visible in that translation unit. `constexpr` and `consteval` functions are implicitly `inline`, so defining them in a header is the normal arrangement.
- A namespace-scope `constexpr` variable has internal linkage: each translation unit that includes the header gets its own object. `inline constexpr` (C++17) makes it one entity across the program. A `static constexpr` data member is implicitly `inline`.

#### 7. Expressing "no result"

| Form | Owns a copy? | Usable in constant expressions? | Notes |
|---|---|---|---|
| `std::optional<T>` | yes | yes, for literal `T` (C++20) | `has_value()`, `operator bool`, `operator*`, `value()`, comparison with `T` and `std::nullopt` |
| `const T*` (null for none) | no | yes, if it points to an object with static storage duration | the pointer must not outlive the table |
| `std::optional<std::reference_wrapper<const T>>` | no | yes, same pointer rule | access via `->get()` |
| A sentinel value inside `T` | yes | yes | caller must know which value means "none" |

Generic syntax: `constexpr std::optional<int> first_even(std::span<const int> xs);`.

#### 8. Showing that something does not compile

A positive check is an ordinary `static_assert` that compiles. A negative check needs a compilation that is *expected to fail*. Common forms:
- A separate source file or a `#if`-selected block per failing case, compiled by a script or build target that expects a nonzero exit, with or without also checking the diagnostic text.
- A concept or `requires` expression that evaluates to `false` instead of failing to compile. This only works for certain kinds of failure (see Hint 2, "Testing compile-time behavior"). [Module 5's brief](../module-05-templates-type-deduction/BRIEF.md), Hint 1 §4, covers `requires` and testable rejection.

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

All of these were checked with Apple Clang 17 and libc++ 20.1 at `-std=c++20`.

**Specifiers and calls**
- `const int n = 3;` makes `n` usable in a constant expression; `int n = 3;` does not, even though its value is obvious. The diagnostic is "read of non-const variable 'n' is not allowed in a constant expression".
- Taking the address of a `consteval` function outside another immediate function is an error ("cannot take address of consteval function ... outside of an immediate invocation").
- A non-template `constexpr` function that passes its own parameter to a `consteval` function fails to compile at the definition. A `constexpr` function **template** doing the same silently becomes an immediate function instead; Clang's note says "'f<int>' is an immediate function because its body contains a call to a consteval function". This is C++23's P2564 ("consteval needs to propagate up"), which Clang 17 also applies in C++20 mode (`__cpp_consteval` reports `202211`). Other compilers in C++20 mode may differ.
- In C++20, a `constexpr` function where no argument could ever produce a constant expression is ill-formed, no diagnostic required. Clang reports it as an error, "constexpr function never produces a constant expression" (`-Winvalid-constexpr`). C++23 (P2448) relaxed this.
- `constinit` on a local variable is an error. `constinit` with a non-constant initializer reports "variable does not have a constant initializer".

**Inside `constexpr` functions**
- A `constexpr` function may contain a `throw` or a call to a non-`constexpr` function on some path. That is an error only when a constant evaluation actually reaches that path. The diagnostic then points at the line reached ("subexpression not valid in a constant expression"), followed by the "in call to f(-1)" chain.
- Defining a `static` or `thread_local` local variable inside a `constexpr` function is C++23 (P2242, and P2647 for `static constexpr` locals). Clang 17 accepts the definition in C++20 mode with a `-Wc++23-extensions` warning. A constant evaluation that reaches a non-`constexpr` `static` local still fails ("control flows through the definition of a static variable"), and if every path reaches it, Clang reports "constexpr function never produces a constant expression".
- `if consteval` is C++23. Clang accepts it in C++20 mode with the same extension warning.

**Strings and comparisons**
- `"abc" == "abc"` compares two array addresses, not characters. In a constant expression Clang rejects it ("comparison of addresses of literals has unspecified value") and warns with `-Wdeprecated-array-compare` and `-Wstring-compare`. Character-by-character comparison is available in constant expressions through `std::string_view`'s operators, `std::char_traits<char>::compare`, or a hand-written loop.
- `constexpr std::vector<int> v{1, 2, 3};` fails: "pointer to subobject of heap-allocated object is not a constant expression".
- libc++ 20 accepts `constexpr std::string s = "abc";` because a short string is stored inside the object, but rejects a longer string with the heap-allocation error above. This is an implementation detail; another library, or another length, behaves differently.

**Pointers, references, and `std::optional`**
- `std::optional<T&>` is ill-formed in C++20. libc++ rejects it with a `static_assert` ("instantiation of optional with a reference type is ill-formed").
- `optional::value()` on an empty optional throws `std::bad_optional_access`. Reached during constant evaluation, it is a compile error; libc++'s note names `__throw_bad_optional_access`. `operator*` on an empty optional is undefined behavior at runtime; the evaluator rejects it ("read of member ... of union with active member ...").
- A `constexpr` pointer variable must be null, point to a function, or point to (or just past) an object with static storage duration. Taking a pointer into a non-`static` local `constexpr` array works *within* one constant evaluation, but storing it in a `constexpr` variable fails. Clang's note says: "address of non-static constexpr variable ... may differ on each invocation of the enclosing function".
- Whether a header variable is one object or one per translation unit (Hint 1 §6) can be checked directly: print its address from two `.cpp` files linked into one program.

**Aggregates and `std::array`**
- `std::array<S, 2> a{{1, 2}, {3, 4}};` for an aggregate `struct S { int a; int b; };` fails with "excess elements in struct initializer". Brace elision cannot apply here because the first inner brace is taken as the initializer of the array's internal member. Extra outer braces, `S{...}` for each element, a built-in array, or `std::to_array` all work.
- `std::is_literal_type` was removed in C++20, and libc++ does not provide it in C++20 mode. `std::to_underlying` is C++23 and is also unavailable; `static_cast<std::underlying_type_t<E>>(e)` is the C++20 spelling.
- C++20 cannot enumerate or count an enumeration's enumerators. Standard reflection was voted into C++26.

**Testing compile-time behavior**
- A concept or `requires` expression can observe a constant expression that evaluates to `false`. If the evaluation fails to be constant instead (a `throw` reached, undefined behavior, a non-`constexpr` call), Clang reports a hard error, "substitution into constraint expression resulted in a non-constant expression", not `false`.
- `static_assert` messages in C++20 must be string literals. Computed messages are C++26 (P2741); Clang 17 rejects them in C++20 mode.
- Clang warns about an unused namespace-scope `constexpr` variable in a `.cpp` file (`-Wunused-const-variable`, part of `-Wall`).
- `NDEBUG` disables `assert`, so runtime checks built only on `assert` disappear in that build.

**From your earlier modules**
- Module 3 debugging (`progress.md`, 2026-10-01): you first used an inequality check where an exact-value check was needed.
- Module 4 (`progress.md`, 2026-10-10): you distinguished zero-valued bytes from an empty buffer.
- Module 4 debugging `questions.md`, Q2: reference members are valid non-owning observers when the referred-to object outlives them. The same lifetime question applies to anything lookup returns that refers into the table.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Representing a kind and its metadata

1. Which pieces of information about a kind are identifiers, and which are data describing it?
2. In how many places does your code list the three kinds? When someone edits one of those places, which other places must change, and what notices if they do not?
3. One caller has a kind and needs its code. Another has a code read from text and needs the field count. Trace the path each takes through your types, and count the conversions `-Wconversion` will ask you to make explicit (Hint 1 §5).

#### Decision 2 — Table storage and placement

1. Which operations on the table must work in a constant expression, and which only at runtime (Hint 1 §1, §5)?
2. If two `.cpp` files include your header, how many tables exist in the program, and does anything in your design depend on the answer (Hint 1 §6, Hint 2 "Pointers")?
3. Suppose lookup returns something that refers into the table, and a test stores that result in a `constexpr` variable. Under which of your placement options does that test compile? Probe the ones you are considering.

#### Decision 3 — Which invariants, enforced where

1. Write each invariant as a sentence about the table. Which ones could a reader verify at a glance? For which would a compiler check catch a mistake a reader would plausibly miss?
2. Identify the exact construct that makes your check run during compilation. Which of your failure examples demonstrates it?
3. Break one entry on purpose and read the whole diagnostic, notes included. Would someone who did not write the check know which entry is wrong and why?
4. Take one of your failure examples. Which of your checks does it violate? If it violates more than one, how do you know the check you meant to demonstrate is the one that fired?

#### Decision 4 — Lookup interface

1. List every caller of lookup: the tests' constant expressions, your runtime checks, and a future line parser. What kind of argument does each one have, and when is its value known?
2. On success, what does the caller receive, and does it own that value or borrow it from the table (Hint 1 §7, Hint 2 "Pointers")?
3. How does a caller tell "no result" from a result whose fields happen to be zero or empty, and can a careless caller confuse the two?
4. With your chosen specifier, does each caller from question 1 compile? Probe both kinds of caller before committing.

#### Decision 5 — Compile-time evidence

1. For each invariant, what is the smallest change to a correct table that should fail to compile?
2. How will you, or a reviewer months from now, rerun every failing case, and what does that take?
3. A typo also fails to compile. If one of your failing examples contained a misspelled name instead of the edit you intended, would your setup report a pass or a failure?
4. How do you confirm your runtime checks still run with `NDEBUG` defined? For each runtime check, what wrong table entry or wrong lookup result would still let it pass?

#### Decision 6 — `constexpr` versus `consteval` (explain item)

1. For a function, what does each specifier promise, and to whom: the caller, the compiler, or a reader? Look up *constexpr function* and *immediate function*.
2. Probe: write one tiny function with each specifier. Call each with (a) a literal, (b) a `const int` initialized with a literal, (c) a non-const local `int`, and (d) a value derived from `argc`. Which calls compile? What rule explains the pattern?
3. For the calls that compiled, when was the body evaluated: during compilation or while the program ran? Which tool from Tools could show you?
4. For your own lookup, which of the callers you listed in Decision 4 would each specifier rule out?

#### Decision 7 — Why runtime input still needs validation (explain item)

1. Which values did your compile-time checks examine, and who wrote those values?
2. Where do the strings your runtime lookup receives come from, and at what point are they first known?
3. Name a string that can reach your runtime lookup but that no compile-time check in your program ever saw. What should happen to it, and which part of your code is responsible for deciding?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| Which contexts require a constant expression, and what disqualifies one? | cppreference: "Constant expressions" |
| What does `constexpr` mean for variables and functions, and how did the rules change by standard? | cppreference: "constexpr specifier"; EMCPP Item 15 (C++11/14 era, before `consteval`) |
| What is an immediate function, and where may it be called? | cppreference: "consteval specifier"; paper P1073 "Immediate functions" |
| How does `consteval` propagate through templates? | paper P2564 "consteval needs to propagate up" |
| What does `constinit` guarantee? | cppreference: "constinit specifier"; paper P1143 "Adding the constinit keyword" |
| What are static and dynamic initialization? | cppreference: "Initialization" (static initialization, constant initialization) |
| How does `static_assert` work, and what may the message be? | cppreference: "static_assert declaration" |
| Why can `std::string`/`std::vector` be used during constant evaluation but not stored? | paper P0784 "More constexpr containers"; cppreference: "constexpr specifier" |
| What makes a type literal? | cppreference: "Named requirements: LiteralType" |
| How do braces work when initializing `std::array` of aggregates? | cppreference: "Aggregate initialization" (brace elision); `std::array`; `std::to_array` |
| Linkage of `constexpr` and `inline` variables | cppreference: "inline specifier" (inline variables); "Storage class specifiers" (linkage) |
| How do `std::optional` and its accessors behave? | cppreference: `std::optional`, `std::optional::value`, `std::bad_optional_access` |
| Referring to an object without owning it | cppreference: `std::reference_wrapper` |
| How do `std::string_view` comparisons work? | cppreference: `std::basic_string_view` (comparison operators) |
| Which algorithms are `constexpr`? | cppreference: "Algorithms library" (each page lists "constexpr since C++20"); `__cpp_lib_constexpr_algorithms` |
| Enumerations and their underlying types | cppreference: "Enumeration declaration"; `std::underlying_type` |
| Concepts and `requires` expressions as compile-time checks | cppreference: "Constraints and concepts", "Requires expression"; [Module 5 brief](../module-05-templates-type-deduction/BRIEF.md) |
| Clang's evaluator limits and diagnostics | Clang command-line reference: `-fconstexpr-steps`, `-fconstexpr-depth`, `-Wc++23-extensions` |
| Checking expected diagnostics automatically | Clang Internals Manual: "Verifying Diagnostics" (`-verify`) |
| Making a claim about speed | [Module 8 brief](../module-08-memory-layout-cache-performance/BRIEF.md) (measurement discipline); speed is not part of this module's contract |
| How does a production library validate input at compile time? (after your implementation works) | libc++ `<format>`: `std::basic_format_string` and its `consteval` constructor; cppreference: `std::basic_format_string` |
