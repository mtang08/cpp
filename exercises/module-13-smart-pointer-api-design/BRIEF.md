# Module 13 brief — Ownership and API Design

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

Module 4 handed one buffer between objects. Here ownership becomes part of a component's public contract: a session connects a line source, your Module 12 parser and a record sink, and its signature must say who keeps each one alive, who may observe it, and for how long. The same questions come back in [Module 14](../module-14-testable-maintainable-cpp/BRIEF.md), which packages this session behind a CLI and tests it with an injected sink failure, in the capstone (which may reuse this session code), and in the later connectivity milestones, where connections and sessions hold dependencies with different lifetimes.

### The task in brief

From the README's [Build](README.md#build) and [Check](README.md#check) sections:
- A session pulls text lines from a source, parses each with your [Module 12](../module-12-error-handling/BRIEF.md) parser, and hands accepted typed records to a sink.
- Source and sink are injected, so tests can supply in-memory substitutes. The sink is trivial (collecting or counting), not a book.
- You document which objects the session owns and which it borrows.
- It runs to the end of the source, and supports explicit reset or replacement between runs.
- Invalid lines are reported and skipped. A source or sink failure stops the run with a failure result. Records already delivered stay delivered, and no record is silently delivered twice.
- Destroying the session releases what it owns. You define whether retrying needs a new source.
- Tests cover empty sources, invalid lines, source and sink failures, replacement, teardown and observer lifetimes.
- You explain construction and destruction order, any copy or move restrictions, and when shared ownership would be justified (without using it here).

Custom smart pointers, manufactured cycles, required pimpl, concurrency and a book are [out of scope](README.md#scope).

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Owned or borrowed, per dependency.** For the source, the sink and anything else the session holds: own it (by value, `std::unique_ptr`) or borrow it (reference, raw pointer). Tradeoffs: who must outlive whom, what a test can inspect after the run, how replacement works, what the session's type allows.
2. **How a dependency is abstracted.** A virtual interface, a template parameter (optionally constrained by a concept), or a callable. Tradeoffs: when the concrete type is fixed, what a test substitute needs, whether ownership can be expressed, compile-time versus runtime cost.
3. **Construction and replacement API.** Constructor or factory, parameter types for handing in dependencies, what "reset" clears, what happens to a replaced dependency. Tradeoffs: what the caller gives up at the call site, whether an invalid session (for example, a missing dependency) can exist.
4. **Source and sink interface shapes.** How the source signals a line, end of input, and failure; whether a line is owned or borrowed, and for how long. How the sink signals failure. Tradeoffs: allocation per line, lifetime of borrowed text, how much each failure tells the caller.
5. **Run result and invalid-line reporting.** What a run returns on success and on failure, and where invalid-line diagnostics go. Tradeoffs: what tests can assert, reuse of your Module 12 result conventions.
6. **Failure, retry and duplicate delivery.** Whether retry requires a new source, what a failed sink call means for that record, and what state a failed session is left in. Tradeoffs: caller burden, the README's no-silent-duplicate rule, simplicity.
7. **Copy and move restrictions** (README explain item). Whether the session can be copied, moved, or neither, and what a moved-from session can still do.
8. **Construction and destruction order** (README explain item). The order your members and dependencies come to life and die, and why that order is safe.
9. **When shared ownership would be justified** (README explain item), without forcing it into this design.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- Does "reset/replacement" cover the sink as well as the source? Must a reset that keeps the same source be supported, or only replacement?
- After a replacement, do diagnostic line numbers restart at 1 or continue?
- Must invalid-line reports reach the caller as full Module 12 diagnostics, or is a count enough? The capstone excludes blank lines (Module 12's ignored-line result) from accepted and rejected counts; does the session follow the same rule?
- Should a resource failure inside the session (for example, allocation failure while parsing) also become a failure result, or propagate under your Module 12 boundary?

### Suggested first step

Write the test substitutes first, before any session code: whatever each README check needs in order to force its condition and observe the result (Hint 1 §12). Then write the session's declaration only (members, constructor, comments stating owned or borrowed). Then add behavior one README check at a time: empty source, valid lines, invalid lines, source failure, sink failure, replacement, teardown.

### Tools for this module

- **Normal and ASan/UBSan builds** per the [build rules](../../curriculum.md#build-rules).
- **Leak checks:** macOS ships `leaks`. Run `leaks --atExit -- ./your_tests` on a non-sanitized build; it prints the number of leaked blocks at exit.
- **Lifetime-tracking test type:** a static live-instance count, or a log that destructors append their names to. Assert on the count or the log order after a scope ends.
- **lldb on destructors:** `breakpoint set --name Type::~Type`, then `run` and `bt` show who destroyed what, and in what order.
- **Compile-time API checks:** `static_assert` with `std::is_copy_constructible_v`, `std::is_move_constructible_v`, `std::is_nothrow_move_constructible_v` and the assignment traits, as in Module 4.
- **Warnings:** keep `-Wall -Wextra -Wpedantic -Wconversion -Wshadow` and read every one.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. Two meanings of "sink"

The README's **sink** is the dependency that receives records. A **sink parameter** (Herb Sutter's term) is any function parameter that takes ownership of its argument. A sink constructor parameter might receive a source, a sink, or neither. Keep the two apart when you read guidance.

#### 2. Owner, borrower, observer

An **owner** decides when an object is destroyed. A **borrower** or **observer** uses an object someone else keeps alive; its correctness depends on the owner outliving every use. What each form usually says in an interface (C++ Core Guidelines conventions, not language rules):

| Form | Usually says |
|---|---|
| `T` (member or parameter by value) | I have my own object |
| `std::unique_ptr<T>` | I am the only owner; the object lives on the heap and its address does not change when I move |
| `std::shared_ptr<T>` | I am one of possibly several owners |
| `T&` / `const T&` | I use an object someone else owns; it is never null |
| `T*` | I use an object someone else owns; it may be null |
| `std::weak_ptr<T>` | I observe a shared-owned object and can check whether it still exists |
| `std::string_view`, `std::span<T>` | I borrow a range of someone else's elements |

C++20 has no standard "observer pointer" type. `std::experimental::observer_ptr` is from a Technical Specification, and `gsl::not_null` is from the Guidelines Support Library, not the standard.

#### 3. The Rule of Zero

A class whose members all manage themselves declares none of the five special members, and the compiler derives them from the members. Module 3 wrote all five by hand; here the members decide:

| Member | Implicit copy | Implicit move | Assignment |
|---|---|---|---|
| `std::unique_ptr<T>` | Deleted | Available, `noexcept` | Move-assign only |
| `T&` | Copies the reference (both observe one object) | Same as copy | Deleted (copy and move) |
| `T*` | Copies the address | Same as copy | Available |
| `std::shared_ptr<T>` | Copies share the object; count increments | Available, `noexcept` | Available |
| Any `const` member | Depends on its type | Copies that member instead (so a `const std::unique_ptr<T>` makes the move deleted) | Deleted |

A user-declared destructor (even `= default`) stops the compiler from declaring the move operations. See Hint 2.

#### 4. `std::unique_ptr`

- Move-only. Moving transfers the pointer and leaves the source null (guaranteed by the standard).
- `std::make_unique<T>(args...)` creates and owns in one step.
- `reset(p)` replaces the owned object; `release()` gives up ownership without destroying it and returns the raw pointer.
- `get()` returns a raw observer without changing ownership.
- The deleter is part of the type (`std::unique_ptr<T, D>`). With the default deleter, libc++ makes it the size of a raw pointer (8 bytes on arm64).
- Destroying a derived object through `std::unique_ptr<Base>` requires `Base` to have a virtual destructor ([Module 10 brief](../module-10-polymorphism-virtual-static/BRIEF.md)).
- It converts to `std::shared_ptr` by move; the reverse conversion does not exist.

#### 5. Observers: references and raw pointers

- A reference member must be initialized in the constructor and cannot be reseated afterwards. A pointer member can be null and can be reseated.
- Neither extends the lifetime of what it refers to. Lifetime extension applies only when a temporary binds directly to a reference: a reference variable (`const T&` or `T&&`), or a reference member in brace aggregate initialization (`Agg a{T{}};`, but not C++20's `Agg a(T{});`). It never reaches through a function or constructor parameter; a temporary passed to a parameter dies at the end of the full expression containing the call.
- Module 4 drew a related line: an observer of the owning object is different from an observer of what that object currently owns ([progress, 2026-10-10](../../progress.md)).

#### 6. Sink parameters and factories

How a function can take a `std::unique_ptr<T>` (Herb Sutter, GotW #91; C++ Core Guidelines R.32–R.33):

| Parameter | What the call site promises |
|---|---|
| `std::unique_ptr<T>` by value | Ownership moves into the parameter at the call |
| `std::unique_ptr<T>&&` | Ownership moves only if the callee moves from it |
| `std::unique_ptr<T>&` | The callee may reseat or reset the caller's pointer |
| `const std::unique_ptr<T>&` | Rarely useful; usually `T&` or `T*` says the same thing more simply |
| `T&` / `T*` | No ownership involved |

A **factory** is a function that constructs and returns an object. It can return by value (C++17 guarantees elision for a returned prvalue), return a `std::unique_ptr` when the dynamic type varies, or return a result type when construction can fail. A constructor cannot return an error value; it can only throw or produce an object in some state.

#### 7. Ways to inject a dependency

| Mechanism | When the concrete type is fixed | What a test substitute needs | Where the session code lives |
|---|---|---|---|
| Abstract base class with virtual functions | At run time | A class deriving from the interface | Source files |
| Template parameter, optionally constrained by a concept | At compile time, part of the session's type | Any type with the required operations | Headers (usually) |
| `std::function` or another callable | At run time | A lambda or function object | Source files |

`std::function` type-erases the callable and requires it to be copyable (Hint 2). [Module 10's brief](../module-10-polymorphism-virtual-static/BRIEF.md) compares virtual, variant, and template dispatch; [Module 7's brief](../module-07-stl-algorithms-lambdas/BRIEF.md), Hint 1 §5, compares ways to accept a callable.

#### 8. `std::shared_ptr` and its costs

- Owners share a **control block** holding a strong count, a weak count, the deleter, and the allocator.
- `std::make_shared<T>` usually puts the object and the control block in one allocation. `std::shared_ptr<T>(new T)` makes two.
- Copying or destroying a `shared_ptr` updates the strong count. The standard requires these updates to be safe across threads, so implementations use atomic operations.
- The object is destroyed when the strong count reaches zero. The control block lives until the weak count also reaches zero.
- The **aliasing constructor** shares one control block while pointing at a subobject. Useful to know exists; look it up when you meet it.

#### 9. `std::weak_ptr`

A non-owning handle to a shared-owned object. `lock()` returns a `shared_ptr` that is empty if the object is gone; `expired()` reports the same. A `weak_ptr` keeps the control block alive, not the object. It can only observe something owned by `shared_ptr`.

#### 10. Construction and destruction order

| Phase | Order |
|---|---|
| Construction | Base classes, then members in **declaration order** (not initializer-list order), then the constructor body |
| Destruction | Destructor body, then members in **reverse declaration order**, then base classes |
| Locals in a scope | Destroyed in reverse order of construction |
| Temporaries | Destroyed at the end of the full expression that created them, unless lifetime extension applies (§5) |
| Constructor throws | The object's own destructor does not run; already-constructed members and bases are destroyed in reverse order |

#### 11. Delivery vocabulary

- **At most once:** a record is never delivered twice, but some may never be delivered.
- **At least once:** every record is eventually delivered, possibly more than once.
- **Exactly once:** both.
- A **cursor** or **position** records how far a consumer has read.

#### 12. Test substitutes

- **Fake:** a working in-memory implementation (for example, a source backed by a vector of strings).
- **Stub:** returns scripted answers (for example, fail on the third pull).
- **Spy:** records how it was called, for later assertions (for example, every record received, in order).

One class can play several roles. What matters is that each test can force the condition it names and observe the result.

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

Each fact below was checked with Apple Clang 17 and libc++ at `-std=c++20` unless marked otherwise.

**Special members**
- A class with a reference member is still copy constructible and move constructible, but its copy assignment and move assignment are implicitly deleted. This is the cost of the reference member you used in Module 4's debugging inspector ([Q2](../../debugging/module-04-move-semantics/questions.md)).
- Declaring a destructor in any class, even `~X() = default;`, suppresses the implicit move constructor and move assignment. With a `std::unique_ptr` member, the class then becomes neither copyable nor movable. Without one, "moves" silently become copies, and a member like `std::string` makes that copy potentially throwing.
- Defaulted move operations are `noexcept` exactly when every member's move is. `std::unique_ptr`, `std::shared_ptr`, `std::string`, raw pointers and references all qualify (for a reference, only move construction exists; see the first bullet).
- A `const std::unique_ptr<T>` member makes the class unmovable.

**Lifetimes of observers**
- A temporary bound to a function or constructor parameter is not extended past the full expression containing the call, whatever the callee does with the reference (Hint 1 §5). Progress for 2026-07-04 records a misconception about when a reference extends a lifetime.
- Clang gives no warning by default when a temporary binds to a `const T&` constructor parameter. The `[[clang::lifetimebound]]` attribute changes what `-Wdangling` can see; look it up before relying on it.

**Ownership transfer**
- A function taking `std::unique_ptr<T>&&` that never moves from it leaves the caller still owning, even though the caller wrote `std::move(p)`. A by-value parameter empties the caller's pointer at the call.
- `p.reset(q)` and `p = std::move(other)` store the new pointer first, then destroy the old object. While the old object's destructor runs, `p` already holds the new one.
- Destructors are implicitly `noexcept`. An exception escaping one calls `std::terminate`, so a destructor cannot report a failure by throwing.

**Callables**
- `std::function` requires a copyable callable. A lambda that captures a `std::unique_ptr` will not compile into one. `std::move_only_function` is C++23. Apple Clang 17's libc++ lacks it even under `-std=c++23`.

**`shared_ptr` costs**
- Allocation counting with libc++: `std::shared_ptr<T>(new T)` performed 2 allocations; `std::make_shared<T>()` performed 1. With `make_shared`, a surviving `weak_ptr` delayed the release of that single block after the object's destructor had already run. With the two-allocation form, the object's memory was released when the strong count hit zero. This is implementation behavior; the standard only encourages the single allocation.
- libc++ updates reference counts with atomic read-modify-write instructions whenever thread support is compiled in (the default), even in a single-threaded program (`__memory/shared_count.h`). Copying a `shared_ptr` into a by-value parameter costs an increment at the call and a decrement when the parameter is destroyed.
- On arm64 with libc++, `sizeof(std::shared_ptr<T>)` and `sizeof(std::weak_ptr<T>)` are 16 bytes; `sizeof(std::unique_ptr<T>)` with the default deleter is 8.

**Order**
- Members initialize in declaration order regardless of the initializer list. Clang's `-Wreorder-ctor` (in `-Wall`) flags a mismatch (progress, 2026-07-09).
- If a constructor throws after some members are built, those members are destroyed and the fully built base class's destructor runs. The throwing class's own destructor body does not run.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Owned or borrowed, per dependency

1. For each dependency, who creates it in your tests, and who needs to look at it after the session is done with it? (Hint 1 §2)
2. In production (the Module 14 CLI), which object naturally exists before the session and after it?
3. Take the collecting sink both ways. If the session owns it, how does a test read what it collected, and until when is that read valid? If the session borrows it, what must every caller guarantee, and what happens when one does not?

#### Decision 2 — How a dependency is abstracted

1. Must a single session type work with both a test substitute and a production source chosen at run time, or is choosing at compile time enough? (Hint 1 §7)
2. Which of your options let the session's signature say "owned" versus "borrowed", and which hide that?
3. If the sink were a `std::function`, where would the collected records live, and who owns them?

#### Decision 3 — Construction and replacement API

1. What can a caller get wrong at the call site with each parameter type you are considering? (Hint 1 §6)
2. Can your session exist without a source or sink? If so, what does running it do; if not, which part of your API prevents it?
3. When a dependency is replaced, at what moment is the old one destroyed or handed back, and could anything still be observing it at that moment? (Hint 2, ownership transfer)

#### Decision 4 — Source and sink interface shapes

1. How does a caller of your source tell "no more lines" apart from "could not read"?
2. If the source returns a borrowed line, until which call is that text guaranteed to exist, and does your Module 12 parser's result still need it afterwards?
3. When the sink fails on a record, what does the session learn, and is it enough to fill in your failure result?

#### Decision 5 — Run result and invalid-line reporting

1. What must a test be able to assert after a run that hit two invalid lines and then a sink failure?
2. Which parts of your Module 12 result conventions carry over unchanged, and which need a session-level layer?
3. If diagnostics are collected for the caller, who owns that collection, and what happens to it on the next run?

#### Decision 6 — Failure, retry and duplicate delivery

1. After a failed run, what state is each object in: the source, the session, the sink, and the record that was being delivered? (Hint 1 §11)
2. Suppose the sink fails on the third accepted record. Which records has the sink already received, and is the third one among them?
3. After that failure, the caller runs again with the same source object. Which line does the source yield first, and what does the sink receive?

#### Decision 7 — Copy and move restrictions (explain item)

1. What would a copied session mean for an owned source: two readers of one stream, or two streams? (Hint 1 §3)
2. Which of your members, by its type alone, already decides whether copy and move are available? (Hint 2, special members)
3. After a move, what does the moved-from session's dependency member hold, and what does your API do if someone calls run on it?

#### Decision 8 — Construction and destruction order (explain item)

1. Write your members in declaration order. Which members' constructors or destructors use another member? (Hint 1 §10)
2. When the session is destroyed, which owned dependency is destroyed first, and does anything in its destructor reach a member that is already gone?
3. For each dependency your session borrows, where does its owner live in a test and in the Module 14 CLI, and what in that code guarantees the owner outlives every use?

#### Decision 9 — When shared ownership would be justified (explain item)

1. What can `std::shared_ptr` express that `std::unique_ptr` plus borrowed references cannot? (Hint 1 §8–9)
2. What would each `shared_ptr` copy cost here, and what would it cost a reader to find out when an object dies? (Hint 2, `shared_ptr` costs)
3. Describe a variation of this program (different components, or a different way they are created and torn down) in which your current ownership scheme stops working. What exactly breaks, and why would `std::shared_ptr` fix it rather than a different single owner?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| What does `unique_ptr` guarantee on move, `reset`, `release`? | cppreference: `std::unique_ptr` (and its `reset`, `operator=`) |
| What does the control block hold; one allocation or two? | cppreference: `std::shared_ptr`, `std::make_shared` |
| How do `lock` and `expired` behave? | cppreference: `std::weak_ptr` |
| Which special members does the compiler generate, and when? | cppreference: "The rule of three/five/zero"; EMCPP Item 17 |
| In what order are members built and destroyed? | cppreference: "Constructors and member initializer lists" (initialization order); "Destructors" (destruction sequence) |
| When does a temporary's lifetime get extended? | cppreference: "Reference initialization" (lifetime of a temporary) |
| How should smart pointers appear in parameters? | C++ Core Guidelines R.30–R.37 and F.7; Herb Sutter, GotW #91 "Smart Pointer Parameters" |
| Smart pointer usage in depth | EMCPP Items 18–22 |
| Why does `std::function` require copyable callables? | cppreference: `std::function`, `std::move_only_function` (C++23) |
| What does `lifetimebound` do? | Clang documentation: "Attributes in Clang", `lifetimebound` |
| What does ASan detect, and how? | Clang documentation: "AddressSanitizer" |
| How do I check for leaks on macOS? | `man leaks` |
| Designing for testability with injected dependencies | Michael Feathers, *Working Effectively with Legacy Code* (seams) |
| How libc++ counts references (after your implementation works) | libc++ source: `__memory/shared_count.h`, `__memory/shared_ptr.h` |
