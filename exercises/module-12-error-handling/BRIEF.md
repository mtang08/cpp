# Module 12 brief — Error Handling and Parsing

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

This is where the replay program first meets untrusted text: you turn bytes into typed values and separate "this line is wrong" from "the machine could not do the work." [Module 13](../module-13-smart-pointer-api-design/BRIEF.md)'s session calls your parser and reports and skips invalid lines. The [capstone](../module-15-order-book-replay/README.md) reuses the parser, and its exit codes depend on keeping rejected input apart from operational failure. The later feed-simulator milestone repeats the same split for framed network input.

### The task in brief

- Parse **one line** of the [capstone input grammar](../module-15-order-book-replay/README.md#input-contract) into one of three things: an owning typed record; the explicit ignored-line result the capstone requires for blank lines; or a structured error with the line number, the field position when applicable, and a reason ([Build](README.md#build)).
- Reject syntax and numeric-range failures without modifying caller-owned book state. Checks that depend on book state, such as unknown or duplicate IDs, belong to the future book.
- Choose a C++20 result representation (`std::expected` is C++23, so it is not available). Choose where recoverable invalid input ends and resource or I/O failure begins. Do not mark an operation `noexcept` if it can propagate an allocation failure.
- Write a short design explanation that compares an exception-based interface. Do not write a second parser.
- Tests ([Check](README.md#check)) cover: valid records, missing and extra fields, numeric limits and overflow, signs, trailing junk, invalid tags, blank lines, results that outlive the input string, and diagnostics that identify where the line failed.
- Out of scope: FIX, binary parsing, the book itself, a general-purpose `expected` library, and blanket exception bans.

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Result representation.** How does one call return "record", "ignored line", or "error"? Options include `std::variant` over the outcomes, a small class with a status and checked accessors, or `std::optional` plus a separate error channel. Weigh these: can a contradictory state be represented, how is the caller pushed to check the outcome, what does the success path cost, and how readable is the call site.
2. **Record shape.** One struct with a kind tag and every field, one type per event kind combined in a variant, or a class hierarchy. Weigh these: are meaningless field combinations possible, how will later consumers dispatch on the kind, and what is the size and copy cost.
3. **Diagnostics and error taxonomy.** Is the reason an enumerator, text, or both? How many distinct reasons? How is "field position" expressed? Where does the line number come from? Weigh these: exact testability, message quality for a human, allocation, and stability as the grammar grows.
4. **Field splitting and line normalization.** Split into a container of views first, use a fixed-capacity set of views, or scan field by field. Also decide where the trailing CR is handled. Weigh these: allocation, how missing and extra fields are detected, and whether positions are still available for diagnostics.
5. **Numeric validation.** `std::from_chars` with extra checks, hand-written digit accumulation, or the C library and stream conversions. Weigh these: what each accepts that the grammar forbids, how overflow is detected, whether the whole token was consumed, locale, and the need for NUL termination.
6. **Failure boundaries and `noexcept`.** Which failures come back as values and which propagate? Which functions are honestly `noexcept`? If you write a line reader, how does an I/O failure surface? Weigh these: what callers must distinguish, whether a `noexcept` claim is true, and cost.
7. **Showing that results own their data.** How does a test show that a result outlives its input? Weigh these: what a passing test actually proves, and under which builds it proves it.
8. **An exception-based interface** (README explain item). Compare it with your result type in a short explanation. Dimensions you might weigh: call-site clarity, what happens when a caller forgets to handle errors, cost on input that is mostly invalid, interaction with `noexcept`, and how invalid input is told apart from resource failure.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- **What is a "field position"?** It could be a field index (the third field) or a character column in the line. The README says only "field position when applicable" and "identify the failing location." Ask which one is expected, or whether either is acceptable if documented.
- **Lines with more than one defect.** For example, a bad tag and an extra field, or an overflowing price and an invalid side. Must the diagnostic report the leftmost defect, or is any one defect acceptable? Tests that check exact locations depend on the answer.
- **Is a line reader in scope?** The README asks you to parse one line and also to choose boundaries for "resource/I/O failures." Ask whether this module delivers a stream or file reader, with its I/O failure path, or only the single-line parser plus a documented boundary for later modules.

### Suggested first step

Write the test table before the parser: input line, expected outcome, expected location, taken from the README Check list and the capstone grammar, including boundary values. Then build in thin slices: blank-line and whitespace handling, then one record kind end to end, then the other kinds, then numeric edge cases, then exact error locations, then the ownership test. Write the exception comparison last, once you have real call sites to compare.

### Tools for this module

- Build flags from the [shared build rules](../../curriculum.md#build-rules): `-Wall -Wextra -Wpedantic -Wconversion -Wshadow`, a normal build plus an `-fsanitize=address,undefined` build, and test checks that stay active under `NDEBUG`.
- `static_assert(noexcept(expr))` and `static_assert(!noexcept(expr))` let the compiler confirm what your declarations promise.
- Clang's `-Wexceptions` (on by default) flags a `throw` written directly inside a `noexcept` function. It does not look through calls.
- lldb: `breakpoint set -E c++` stops when any C++ exception is thrown, which shows where a `std::bad_alloc` or `std::out_of_range` starts. The [Module 11 brief](../module-11-undefined-behavior-debugging/BRIEF.md) covers lldb and the sanitizers in depth.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. C++20 vocabulary types for "one of several outcomes"

| Type | Holds | Wrong-access behavior | Notes |
|---|---|---|---|
| `std::optional<T>` | a `T` or nothing | `value()` throws `std::bad_optional_access`; `*opt` on an empty optional is undefined behavior | Cannot say *why* it is empty |
| `std::variant<Ts...>` | exactly one of `Ts` (except in the valueless state, see Hint 2) | `std::get<T>` throws `std::bad_variant_access`; `std::get_if<T>` returns `nullptr` | `std::visit` dispatches on the active alternative; `std::monostate` is an empty alternative |
| A class you write | whatever you encode | whatever your accessors do | You control invariants, names, and `[[nodiscard]]` |
| Exceptions | the success value in the return, the error out of band | an unhandled exception propagates to `std::terminate` | Covered in §4 |

Generic syntax: `if (auto* p = std::get_if<Circle>(&shape)) draw(*p);`. [Module 10's brief](../module-10-polymorphism-virtual-static/BRIEF.md) covers `std::visit` and the overload-set idiom.

#### 2. "No value" versus "a diagnostic"

`std::optional` answers one question: is there a value? A diagnostic answers more: what went wrong, where, and possibly what kind of failure it was. Think about who uses each piece of information: a test that compares exact results, a human reading stderr, or code that decides what to do next.

#### 3. `[[nodiscard]]`

You can put it on a function or on a type. If it is on a type, every function that returns that type by value warns when the caller discards the result. C++20 adds a message form, `[[nodiscard("reason")]]`, and also allows it on constructors. It produces a warning, not an error, and it does not stop a caller from storing the result and never checking it.

#### 4. How exceptions work and what they cost

- `throw expr` creates an exception object. The runtime allocates it, which in libc++abi happens through `__cxa_allocate_exception`. Unwinding then destroys automatic objects in reverse order until a matching `catch` is found. Catch by `const&`.
- Apple arm64 uses table-based unwinding. The path where nothing is thrown has little or no runtime cost for `try` blocks. The costs are elsewhere: the throw path is far slower than a normal return (allocation, unwind-table lookup, type matching), binaries are larger, and the optimizer has to allow for any call that might throw. Measure before you put a number on it.
- Exception-safety guarantees (nothrow, strong, basic) from the [Module 6 brief](../module-06-stl-containers-iterators/BRIEF.md) apply to any function that can be interrupted by an exception, including functions that only *propagate* one.

#### 5. `noexcept`

- The specifier `void f() noexcept;` promises that `f` does not let an exception escape. If one does, `std::terminate` is called, and whether the stack unwinds first is implementation-defined.
- The operator `noexcept(expr)` is a compile-time `bool`: is the expression declared non-throwing? It checks declarations, not behavior.
- Destructors are implicitly `noexcept`. Containers use `noexcept` moves to relocate elements safely (`std::move_if_noexcept`, Module 6).
- Allocation: `operator new` throws `std::bad_alloc` by default. Anything that can grow or build a `std::string`, `std::vector`, `std::ostringstream`, and so on can therefore throw.

#### 6. `std::from_chars` (integers, in `<charconv>`)

`std::from_chars(first, last, value, base = 10)` returns `std::from_chars_result { const char* ptr; std::errc ec; }`.

- It parses the longest prefix of `[first, last)` that matches the pattern. It does not skip leading whitespace. It does not accept `+`. It accepts `-` only for signed target types. It is locale-independent. It does not need a NUL terminator.
- `ptr` points at the first character that was not consumed. `ec == std::errc{}` means success.

| Input (into `std::uint64_t`) | `ec` | Characters consumed | `value` |
|---|---|---|---|
| a run of digits that fits | success | all the digits | the parsed value |
| digits followed by other characters | success | the digits only | the parsed value of the digits |
| first character is not a digit (including `+`, `-`, a space, or empty input) | `invalid_argument` | 0 | unchanged |
| digits whose value exceeds the type | `result_out_of_range` | all the digits | unchanged |

(Checked with Apple Clang 17 and libc++.)

#### 7. Numeric bounds

- `std::uint64_t` ranges from 0 to `UINT64_MAX` = `std::numeric_limits<std::uint64_t>::max()` = 18446744073709551615, which has 20 digits.
- Unsigned arithmetic wraps modulo 2⁶⁴. That is defined behavior: an unchecked overflow gives a wrong value silently rather than undefined behavior. Signed overflow is undefined; see the [Module 11 brief](../module-11-undefined-behavior-debugging/BRIEF.md).

#### 8. `std::string_view`, and owning versus borrowing results

- A `string_view` is a pointer plus a length into someone else's characters. It owns nothing, it is cheap to copy, and it is **not** guaranteed to be NUL-terminated.
- Its lifetime is the lifetime of the buffer it views. Copying the view does not extend that lifetime. [Module 7's brief](../module-07-stl-algorithms-lambdas/BRIEF.md), Hint 1 §6, covers borrowed views in more depth.
- Useful members: `find_first_of`, `find_first_not_of` (they return `npos` when nothing matches), `substr`, `remove_prefix`, `remove_suffix`, `front`, `back`.

| A result member of type… | Owns its data? |
|---|---|
| integer, enum, `bool` | yes |
| `std::string`, `std::vector<T>` of owning `T` | yes; constructing it may allocate |
| `std::string_view`, `std::span`, pointer, or iterator into the input line | no; it refers to the caller's buffer |
| `std::string_view` or `const char*` to a string literal | refers to static storage, which lives for the whole program |

#### 9. Character classification

`std::isspace`, `std::isdigit`, and the rest of `<cctype>` take an `int`. Passing a negative value other than `EOF` is undefined behavior; plain `char` is signed on arm64 macOS. In the default "C" locale, `std::isspace` accepts space, `\t`, `\n`, `\v`, `\f`, and `\r`.

#### 10. Reading lines (if a reader is in scope)

`std::getline(stream, s)` removes the `\n` and nothing else. On a line that ends with no newline, it still returns the text and sets `eofbit`, not `failbit`. Streams report errors through state bits (`failbit`, `badbit`) unless you opt in with `stream.exceptions(...)`. macOS file streams do no CRLF translation.

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

- `std::from_chars` reports **success** for `"12x"`. `value` becomes 12 and `ptr` points at `x`. Only `ptr` tells you the token was not fully consumed.
- On `invalid_argument` and `result_out_of_range`, `from_chars` leaves `value` unchanged. On success it writes `value`, even when characters remain after the digits.
- `"000000000000000000000000001"` (27 characters) parses successfully as 1.
- On overflow, `ptr` points past all the digits, not at the digit where the value overflowed. With `"18446744073709551616x"`, it points at `x`.
- `"0x1A"` in base 10 succeeds as 0 and consumes one character. `"1e3"` succeeds as 1.
- `std::from_chars_result` has no conversion to `bool` in C++20. `if (std::from_chars(...))` does not compile with `-std=c++20`; C++26 adds the conversion, and libc++ enables it only under `-std=c++2c`. In C++20, compare `ec` with `std::errc{}`.
- In libc++, `noexcept(std::from_chars(first, last, u64))` is `false`. Bad input still comes back through `ec`, not through an exception.
- `std::strtoull("-1", ...)` returns 18446744073709551615 and leaves `errno` at 0: the negation wraps. It also skips leading whitespace and accepts `+`. It needs a NUL-terminated string, and `string_view::data()` does not guarantee one.
- `std::stoull("-1")` returns 18446744073709551615 without throwing. `std::stoull("12x")` returns 12 without throwing.
- `std::isspace('\r')`, `std::isspace('\v')`, and `std::isspace('\f')` are all true.
- `std::getline` on CRLF input keeps the `\r`.
- If an exception escapes a `noexcept` function, the program terminates. Probe output: `libc++abi: terminating due to uncaught exception of type std::bad_alloc: std::bad_alloc`.
- Clang warns about a `noexcept` function only when a `throw` is written directly in its body. A `noexcept` function that constructs a `std::string` compiles without any warning.
- `std::string(std::string_view)` is not `noexcept`. The `std::string` move constructor is `noexcept`.
- libc++ `std::string` keeps up to 22 characters inside the object (the small-string optimization; on arm64, a default-constructed string has `capacity() == 22`).
- `string_view::substr(pos)` throws `std::out_of_range` when `pos > size()`. `remove_prefix(n)` with `n > size()` is a precondition violation (undefined behavior), not an exception.
- `std::variant`'s default constructor value-initializes the first alternative. If that alternative cannot be default-constructed, `std::variant<A, B> v;` does not compile.
- A `std::variant` can become `valueless_by_exception()` if constructing a new alternative throws during assignment or `emplace`.
- Sizes with libc++ on arm64: `std::optional<std::uint64_t>` is 16 bytes, `std::string_view` is 16, and `std::string` is 24.
- On macOS arm64, `std::uint64_t` is `unsigned long long` and `std::size_t` is `unsigned long`. They are the same width but different types, which matters for overloads and `printf` format specifiers.
- From your progress log: in Module 3 debugging, you first checked a moved-from source with an inequality instead of verifying its exact preserved value.
- From the build rules: `assert` disappears under `NDEBUG`, so checks that rely on it stop testing anything in release builds.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Result representation

1. List every outcome a caller of the single-line parser must handle. Which outcomes carry data, and what data?
2. For each representation you are considering, can you build a value that is both a record and an error, or neither? What would a caller do with such a value? (Hint 1 §1)
3. Suppose a caller skips the check and reads the record out of an error result. For each representation, is that a compile error, a warning, an exception, or a silent wrong value? (Hint 1 §1, §3; Hint 2 on `variant`)

#### Decision 2 — Record shape

1. What fields does each event kind have, and which fields do the kinds share?
2. If one type holds every possible field, what does an EXECUTE record's side or price contain, and how would a consumer know not to use it?
3. When the capstone applies a record to the book, how will it choose the behavior for each kind? If someone later adds a fourth kind, does your shape make a forgotten case a compile-time problem or a run-time problem? (Module 10)

#### Decision 3 — Diagnostics and error taxonomy

1. Who reads a diagnostic: a test, a human on stderr, or code that decides what to do next? What does each of them need from it?
2. For a line whose price is out of range, write down what your diagnostic contains. How would a test check each part of it, and what would that test have to change if you reworded a message or added a reason?
3. The parser sees one line. If the line number is not an input to the parser, which component attaches it, and at what point?
4. Does building the reason allocate? If it does, what does that mean for Decision 6? (Hint 1 §5)

#### Decision 4 — Field splitting and line normalization

1. From the capstone contract, write the byte-level rules: which bytes separate fields, which may lead or trail, and where a CR may appear.
2. How does your approach detect too few fields and too many fields, and at what point does it know the count is wrong?
3. From your Q1 rules, write one line for each place a CR, space, or tab may appear, and one for each place it may not. Trace each through your splitting step. What fields come out, and where is the CR at each stage? (Hint 1 §9, §10)
4. Does your splitting step allocate, and does the answer change what you can promise in Decision 6?

#### Decision 5 — Numeric validation

1. List everything the grammar forbids in a numeric token. For the tool you are considering, which of those does it reject by itself, and which does it accept? (Hint 1 §6; Hint 2)
2. After your tool reports success, what do you still not know about the token or the value?
3. Pick one token for each item on your Q1 list, plus the values at each end of the allowed range and just outside it. Trace each through your numeric step. What does each stage report, and what location and reason end up in the diagnostic?
4. If your numeric step writes straight into a record under construction and a later field fails, what state is that record in, and can the caller ever observe it? (Decision 1)

#### Decision 6 — Failure boundaries and `noexcept`

1. Which failures in your parser and any line reader depend on the input text, and which depend on the machine's resources? Which ones can a caller recover from by skipping one line?
2. For each function you plan to mark `noexcept`, list every operation inside it that could allocate or throw, including standard-library calls. (Hint 2 on `std::string`, `substr`, and `from_chars`)
3. If allocation fails inside a function you marked `noexcept`, what can the caller still observe or report? Compare that with the same failure in a function that is not marked.

#### Decision 7 — Showing that results own their data

1. Which members of your result types refer to memory the result does not own? (Hint 1 §8)
2. A survival test destroys or overwrites the input before it reads the result. If the result did borrow, what would the test observe in a normal build, and would it observe that reliably?
3. Where do your test input's characters live, and what would have to be true for the sanitizer build to report a read of them after the input is destroyed? (Hint 2 on `std::string` layout)

#### Decision 8 — An exception-based interface (explain item)

1. Picture Module 13's session loop calling each interface: your result type, and a parser that throws on invalid input. What does a reader of that loop see differently?
2. In that session loop, a caller forgets to handle invalid input. With each interface, trace what happens next: what does the user see, and are later lines still processed?
3. Take a file where most lines are invalid and one where almost all are valid. What work does each interface do per line in each file, and how would you measure the difference instead of assuming it?
4. In the throwing version, how would a catch site tell an invalid line apart from an allocation failure, and what would it do with each?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| Exact `from_chars` behavior: partial parses, `errc`, `ptr` | cppreference: `std::from_chars`, `std::from_chars_result`, `std::errc` |
| Variant access and dispatch | cppreference: `std::variant`, `std::visit`, `std::get_if`, `std::monostate`, `valueless_by_exception` |
| Optional access rules | cppreference: `std::optional` (`value`, `operator*`, `has_value`) |
| `string_view` members, preconditions, and lifetime | cppreference: `std::basic_string_view` (`substr`, `remove_prefix`, `find_first_not_of`) |
| What `noexcept` promises and what happens when it is broken | cppreference: "noexcept specifier", "noexcept operator", `std::terminate`; *Effective Modern C++* Item 14 |
| How throwing and unwinding work, and exception-safety guarantees | cppreference: "Exceptions", "throw expression"; Itanium C++ ABI: Exception Handling (libc++abi follows it) |
| The cost argument for and against exceptions | P0709 "Zero-overhead deterministic exceptions" (Sutter); C++ Core Guidelines, section E (Error handling) |
| `[[nodiscard]]` placement and its C++20 additions | cppreference: "C++ attribute: nodiscard" |
| Which characters `isspace` and `isdigit` accept, and the argument precondition | cppreference: `std::isspace`, `std::isdigit` |
| Line reading, end of file, and stream state | cppreference: `std::getline`, `std::basic_ios::exceptions` |
| Integer limits | cppreference: `std::numeric_limits`, "Fixed width integer types" |
| How the standard's later result type was designed (after your implementation works) | cppreference: `std::expected` (C++23); P0323 "std::expected" |
| How the next module's session will consume your parser | [Module 13 README](../module-13-smart-pointer-api-design/README.md) and [brief](../module-13-smart-pointer-api-design/BRIEF.md) |
| Debugger and sanitizer technique | [Module 11 brief](../module-11-undefined-behavior-debugging/BRIEF.md) |
