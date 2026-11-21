# Module 5 brief — Templates and Type Deduction

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

The formatter is a small, closed set of supported types with compile-time rejection of everything else. The skill is making the compiler pick the right code path for each type, and refuse the wrong ones, without duplicating logic. Constrained members come back in Module 6's container ([brief](../module-06-stl-containers-iterators/BRIEF.md)), and the same closed-set pattern returns in event metadata (Module 9), event-handler dispatch (Module 10), and type-safe utilities in the capstone.

### The task in brief

From the README's [Build](README.md#build) and [Check](README.md#check) sections:
- One formatting utility that returns `std::string` for: integral types except character types and `bool`; `bool`; `std::string`; `std::string_view`; and `std::vector<T>` / `std::array<T, N>` whose elements are supported scalars, one level deep.
- Every other type fails to compile. Strings are formatted as scalar values, never as ranges.
- Output: decimal integers, `true`/`false`, double-quoted strings with five escaped characters, `[a, b, c]` and `[]` for containers.
- Adding a supported type must not require duplicating the whole formatter.
- Exact-output tests per category, plus compile-time checks that separate supported from unsupported types, plus a brief explanation of why your selection handles strings correctly.

Forwarding is Module 4's topic ([README](../module-04-move-semantics/README.md)); use it here only if your design calls for it.

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Dispatch structure.** Constrained overloads; one entry point with `if constexpr` branches; or a trait or class template specialized per type. Dimensions: how many places change when you add a type, how readable the error is for an unsupported type, how easy rejection is to test.
2. **Parameter form.** `T`, `const T&`, or `T&&`. Each deduces differently for string literals, `const` values, and temporaries.
3. **Where "supported scalar" is defined.** The container case needs the same notion for its elements. Options: a named predicate (concept or trait) that both cases use; an element check that asks whether the scalar formatter accepts the element; or each overload or branch spelling its own rule. Dimensions: how many places change when a type is added, whether scalars and container elements can disagree, how readable the rejection is.
4. **Recognizing containers.** Overloads on `std::vector<T>` and `std::array<T, N>`, or a trait that detects them. Dimensions: interaction with "strings are not ranges" and with the one-level limit.
5. **Integer to text.** `std::to_string`, `std::to_chars`, or `std::format`. Dimensions: correctness at the limits, allocation, which types each accepts, how much of the exercise it hides.
6. **What the compile-time checks observe.** A check can test your type predicate, or test whether a call to the formatter compiles. Dimensions: what each would miss if the other drifted, and where the check can live.
7. **Why selection treats strings correctly** (README explain item). Why does your overload or constraint selection treat strings correctly?

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- "Escape" names the characters but not their spelling. What exact character sequence should the output contain for each of the five?

### Suggested first step

Use the supplied exact-output helper for a first test and write a compile-time support check before any formatting code. Then add categories one at a time (integers, `bool`, strings with escapes, then containers), each with its exact-output tests and its supported/unsupported checks. The [shared build rules](../../curriculum.md#build-rules) require checks to stay effective with `NDEBUG` defined.

### Tools for this module

- **Clang constraint diagnostics.** "candidate template ignored: constraints not satisfied" is followed by "because ..." notes. The last note names the atomic constraint that evaluated to false.
- **Show a deduced type.** Declare `template <class> struct Show;` and write `Show<decltype(x)>{};`. The error message prints the type.
- **Fast compile checks.** `clang++ -std=c++20 -fsyntax-only file.cpp` type-checks without linking. `-ftemplate-backtrace-limit=0` shows the full instantiation chain when Clang truncates it.
- **One compile-failure experiment at a time**, as in Module 4: write the call that must not compile, read the error, then remove it.
- **C++ Insights** (cppinsights.io) shows which template specializations a snippet instantiates and what `auto` deduced. **Compiler Explorer** (godbolt.org) compares compilers and flags.
- **UBSan** (`-fsanitize=undefined`) reports signed integer overflow at run time.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. Template argument deduction depends on the parameter form

| Parameter | Call with `const int x` | Call with `"hi"` (type `const char[3]`) | Call with an rvalue `std::string{}` |
|---|---|---|---|
| `T` (by value) | `T = int` (top-level const dropped) | `T = const char*` (array decays) | `T = std::string` |
| `const T&` | `T = int` | `T = char[3]` (no decay) | `T = std::string` |
| `T&&` (forwarding) | `T = const int&` | `T = const char(&)[3]` | `T = std::string` |

With a forwarding reference, `T` can carry `const` and `&`.

#### 2. Deduction does not consider implicit conversions

A non-template `void f(long)` accepts an `int` argument through conversion. A template `f(const T&)` deduces `T = int` instead; deduction does not try conversions. Mixing templates and non-templates changes which candidates are viable and which wins.

#### 3. How overload resolution picks a winner

In order:
1. Better implicit conversion sequence wins (exact match beats promotion beats conversion).
2. If tied, a non-template beats a template specialization.
3. If tied between templates, the more specialized template wins (partial ordering).
4. Constraints break a remaining tie only between two templates whose template parameter lists and function parameter types are equivalent, or between two non-template functions with the same parameter types (for example, members of a class template with trailing `requires` clauses). Then the more constrained one wins, if one constraint set subsumes the other.

Two consequences:
- `template <std::integral T> void m(T)` versus `template <class T> void m(const T&)` is ambiguous for `m(1)`: the parameter forms differ, so the constraint is never compared.
- Subsumption compares normalized atomic constraints, and two atomic constraints are identical only if they come from the same expression in the source, typically the same concept definition. Named concepts are expanded to their definitions, so `C<T> && D<T>` subsumes `C<T>` alone. A non-concept expression, such as a `std::is_integral_v<T>` test, repeated in two `requires` clauses counts as two different atomic constraints, so neither subsumes the other and an otherwise tied call is ambiguous.

#### 4. Concepts, `requires`, and testable rejection

- Standard concepts live in `<concepts>`: `std::integral`, `std::same_as`, `std::convertible_to`, and others.
- You can name your own: `template <class T> concept Small = sizeof(T) <= 4;`
- A `requires` expression asks whether code would compile: `requires (T t) { t.size(); }`.
- Abbreviated templates: `void f(std::integral auto x)` is a constrained function template.
- A constrained template that does not match is removed from overload resolution. If no candidate remains, the call is a compile error. That is the rejection mechanism.
- A concept or `requires` expression can be tested in a `static_assert`, so "unsupported types are rejected" becomes a compile-time check you can write.
- Hard errors versus removal: an unconstrained template that rejects `T` with a `static_assert` inside its body still looks callable from outside. A `requires` check then gives the wrong answer, or triggers a hard error if the body must be instantiated (for example to deduce an `auto` return type).

#### 5. `if constexpr`

Inside a template, the branch not taken is discarded and not instantiated for that `T`. It lets one function body handle several categories. The discarded branch must still parse. A bare `static_assert(false)` in a discarded branch is allowed from C++23 (P2593); Apple Clang 17 also accepts it with `-std=c++20`, but other compilers in C++20 mode may reject it. A condition that depends on `T` is portable.

#### 6. Type traits you will likely touch

- `<type_traits>`: `std::remove_cvref_t`, `std::is_same_v`, `std::is_integral_v`.
- Your own trait: a class template whose primary template gives one answer, plus partial specializations that give another for the types they match. A partial specialization matches a pattern, such as `U*` or `const U`, not only one exact type.
- A concept can wrap a trait, so the same rule is usable in a constraint and in a `static_assert`.

#### 7. `auto` and `decltype`

- `auto` deduction follows template deduction for a by-value `T` (except for braced initializers): it drops top-level `const` and references.
- `decltype(x)` for an unparenthesized name or member access gives its declared type. For any other expression it gives `T`, `T&`, or `T&&` by value category, so `decltype((x))` for a variable `x` is a reference.
- `decltype(auto)` keeps references when deducing a return type.

#### 8. Recognize SFINAE

You will see older code like `template <class T, std::enable_if_t<std::is_integral_v<T>, int> = 0>`. It removes the template from overload resolution when the condition fails. Read it; prefer concepts in new code. Clang reports it as "requirement ... was not satisfied".

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

**Which types are which**
- `std::integral<T>` is true for `bool` and for `char`, `signed char`, `unsigned char`, `wchar_t`, `char8_t`, `char16_t`, and `char32_t`, as well as the usual integer types.
- `char`, `signed char`, and `unsigned char` are three distinct types.
- `std::int8_t` and `std::uint8_t` are usually aliases of `signed char` and `unsigned char` (implementation-defined; true on Apple platforms).
- The standard trait `std::is_scalar_v` means arithmetic, enumeration, pointer, member-pointer, and `std::nullptr_t` types. It is false for `std::string` and true for `double` and `char`. The README uses "scalar" in its own sense.
- A string literal has type `const char[N]`. It is not a `std::string`; it converts implicitly to both `std::string` and `std::string_view`. `std::string` converts implicitly to `std::string_view`, not the reverse.
- `std::ranges::range<T>` asks only whether `std::ranges::begin` and `std::ranges::end` accept a `T`. It says nothing about whether `T` is meant to be treated as a container.

**Containers**
- `std::vector<bool>` is a specialization. Element access can produce a proxy object instead of `bool&`.

**Binding and lookup**
- A `const T&` parameter binds lvalues, `const` lvalues, and temporaries alike (Module 4's Q1: a `const` lvalue reference can bind to an rvalue).
- Two-phase lookup: in a template, an unqualified call whose argument has a dependent type, such as `f(x)`, finds functions declared before the template definition, plus functions found by argument-dependent lookup at instantiation. Argument-dependent lookup searches the namespaces associated with the argument's type; fundamental types such as `int` and `bool` have no associated namespace. When such a call finds no candidate, Clang reports that the function is "neither visible in the template definition nor found by argument-dependent lookup".
- Diagnostic noise: when an argument has a `std` type, an unqualified call named `format` also finds `std::format` by argument-dependent lookup. In libc++, other standard headers (`<iostream>` in a local probe) can make `std::format` visible without `<format>`, so failed calls may list its candidates too.
- A `requires` expression that is not inside a template, and whose requirement is invalid, does not evaluate to `false`: the program is ill-formed and fails to compile.

**Integers to text**
- `std::to_string`, `std::to_chars`, and `std::format` each have their own overload set. `bool` and the character types are integral, but the three do not all treat them the same way; read each overload list rather than assuming they match.
- `std::format` compiles and links with Apple Clang 17 and libc++ in C++20 mode (checked when this brief was written; confirm on your setup).

**Tests**
- `assert` expands to nothing when `NDEBUG` is defined. The shared build rules require tests to stay effective with `NDEBUG`.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Dispatch structure
1. Imagine adding one more supported type next month. List every place in your code that would change under each option.
2. For an unsupported argument such as `double`, where does each option stop the compiler: during overload resolution, or inside a function body? (Hint 1 §4)
3. Under each option, what does the declaration alone, not the body, say about which types it accepts? What would a compile-time support check see for `double`?

#### Decision 2 — Parameter form
1. Which kinds of arguments will your tests pass: named variables, `const` variables, temporaries, string literals?
2. For each parameter form, what does `T` deduce to for each of those arguments? (Hint 1 §1)
3. With a forwarding reference and a `const int` lvalue argument, what exact type does your constraint receive (Hint 1 §1)? Predict what `std::integral` reports for that exact type, then check the prediction with a `static_assert`.

#### Decision 3 — Where "supported scalar" is defined
1. Which parts of your code need to answer "is this a supported scalar?"
2. Suppose a new scalar type is added to the scalar path only. Under each option, does a `std::vector` of that type become supported, stay rejected, or fail somewhere unexpected?
3. Which types does `std::integral` accept that the README excludes (Hint 2), and in how many places would your code have to exclude them?

#### Decision 4 — Recognizing containers
1. What property distinguishes a `std::vector<T>` or `std::array<T, N>` argument from every other type you support?
2. Which of your supported scalar types also have that property? Check each one with a `static_assert` before relying on your answer.
3. Trace `std::vector<std::vector<int>>`, `std::vector<char>`, and `std::array<int, 0>` through your design: which candidate is selected, or which constraint fails first?

#### Decision 5 — Integer to text
1. What must the output be for the minimum and maximum of each signed and unsigned type you support, and how will a test produce those values?
2. For each of the three options, what does a call with `true` produce, and what does a call with a `char` produce? Find out from the overload lists or a probe, not from memory.
3. If you convert digits by hand, what happens at the first step for `std::numeric_limits<long long>::min()`?

#### Decision 6 — What the compile-time checks observe
1. Should a check prove that your predicate classifies a type, or that a call to the formatter with that type compiles? What does each one leave unproven?
2. Suppose the formatter's accepted types change next month. Under each option, which of your checks fail, and which keep passing?
3. Pick an unsupported type that converts implicitly to a supported one, such as `char`. Does your check see that conversion the same way a real call does? Then compare places a check could be written (namespace scope, inside a concept, inside a function template): in each, what happens when the call it tests is invalid? Try at least one with a probe.

#### Decision 7 — Why selection treats strings correctly (explain item)
1. For a `std::string` argument, list every overload, specialization, or branch in your design that could accept it.
2. For each pair of viable candidates, which step of overload resolution or constraint ordering (Hint 1 §3) separates them, or would the call be ambiguous?
3. Repeat for `std::string_view`, and for a `std::string` element inside a `std::vector`. At the element call site, which declarations can lookup see (Hint 2, two-phase lookup), and does your reasoning from step 2 still hold there?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| What does `T` deduce to for my parameter form? | cppreference: "Template argument deduction"; EMCPP Item 1 |
| What does `auto` / `decltype` deduce? | EMCPP Items 2, 3, 4; cppreference: "decltype specifier", "Placeholder type specifiers" |
| Which overload wins? | cppreference: "Overload resolution"; "Function template" (partial ordering) |
| How do constraints break ties? | cppreference: "Constraints and concepts" (partial ordering of constraints) |
| How do `requires` expressions work, and when is an invalid one an error? | cppreference: "Requires expression" |
| Exactly which types satisfy `std::integral`? | cppreference: `std::integral`; "Fundamental types" (character types) |
| What does the standard mean by "scalar"? | cppreference: `std::is_scalar` |
| Which types model a range? | cppreference: `std::ranges::range` |
| What happens in the discarded `if constexpr` branch? | cppreference: "if statement" (constexpr if) |
| How do I write a trait with partial specialization? | cppreference: "Partial template specialization"; *C++ Templates: The Complete Guide* (traits chapters) |
| What does an unqualified call inside a template find? | cppreference: "Dependent names" (two-phase lookup); "Argument-dependent lookup" |
| What are the template parameters of `std::vector` and `std::array`? | cppreference: `std::vector`; `std::array` |
| Why is `std::vector<bool>` different? | cppreference: `std::vector<bool>` |
| What does each integer-to-text option accept, allocate, and produce? | cppreference: `std::to_string`; `std::to_chars`; `std::format` |
| How do I read `enable_if` code? | cppreference: "SFINAE", `std::enable_if`; EMCPP Item 27 |
| How does a production formatter handle ranges and escaped strings? (after your implementation works) | C++23 range formatting and the `{:?}` escaped-string specifier, paper P2286 "Formatting Ranges"; the {fmt} library's `fmt/ranges.h` |
| Deeper reference | Vandevoorde, Josuttis, Gregor, *C++ Templates: The Complete Guide*, 2nd edition |
