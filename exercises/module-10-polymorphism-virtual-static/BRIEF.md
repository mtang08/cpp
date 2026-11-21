# Module 10 brief — Polymorphism and Dispatch Choices

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

C++ gives you several ways to make one call site do different things for different types: virtual functions resolved at run time, `std::variant` plus `std::visit` over a fixed list of types, and templates resolved at compile time. Each choice fixes who owns the objects, what a new type costs, what the compiler can check for you, and what the optimizer can see. This module makes you build two of them over the same workload so you can compare them from evidence rather than folklore. The same choice returns in Module 13 (injected source and sink dependencies) and in the capstone, where the event stream and the handlers that consume it need a boundary you can defend.

### The task in brief

From the README's [Build](README.md#build) and [Check](README.md#check) sections:
- Handle already typed ADD, CANCEL and EXECUTE records twice: once behind an interface with virtual dispatch, once as a variant with visitation.
- Each form produces counts and total quantities per event kind, with the same overflow/error behavior. No order book.
- You choose ownership and APIs, and run equivalent inputs through both forms.
- Tests: equivalent behavior across forms, empty input, destruction/lifetime checks.
- Explain what a fourth event kind would change in each form, and justify a preferred boundary for this workload.
- Read or inspect a short static-dispatch/CRTP example and compare its constraints. You do not build a third form.
- Speed claims are optional; if you make any, they need Module 8 measurement discipline.

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Where the virtual boundary sits.** Events as polymorphic objects, a handler interface with one entry point per kind, or both. Dimensions: what changes for a new kind versus a new operation, where the counting state lives, how many dynamic calls each event costs.
2. **Ownership and storage in each form.** Who owns event objects and handler objects, and how they are held (owning pointers, borrowed references or spans, values in a container). Dimensions: allocations, lifetime clarity, copyability, what your destruction checks can observe.
3. **Public API.** One event per call or a batch, the result type, shared or separate types between forms, const-correctness. Dimensions: ease of equivalence testing, coupling between the two forms.
4. **Overflow and error behavior.** What counts as an error, how it is reported, and what state the handler is in afterward. Dimensions: identical behavior in both forms, testability.
5. **Equivalence and lifetime testing.** How to produce equivalent inputs for both forms and compare their results, and what your destruction/lifetime checks count. Dimensions: one source of truth versus two hand-written inputs, what a failure message tells you.
6. **A fourth event kind** (README explain item). Which code each form must change, and when you find out you missed a place (compile time, test time, never).
7. **The static-dispatch/CRTP example** (README compare item). The README asks you to read or inspect one to compare constraints, not to build it. What that style requires of callers and types that the other two do not.
8. **The preferred boundary for this workload** (README explain item). Which dimensions you weigh, and what evidence supports each claim.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- Which fields do the typed records carry? Should they mirror the [capstone input contract](../module-15-order-book-replay/README.md#input-contract) (ID, side, price, quantity), or only what counting needs?
- CANCEL has no quantity in the capstone format. What is CANCEL's "total quantity" here: absent, zero, or a field Module 10 adds?
- Which errors exist besides overflow? For example, is a zero quantity an error in this module (the capstone requires values in `[1, UINT64_MAX]`)?
- After an error, does processing skip the event and continue, or stop? Is the specific behavior yours to choose and document, as long as both forms match?
- Which static-dispatch/CRTP example: one the teacher supplies, or one you find or write? Does inspecting it need any written artifact beyond the brief comparison?

### Suggested first step

Before writing either form, settle the contract questions above and write down a few small inputs, including empty input, with the results you expect. Then pick the form to build first.

### Tools for this module

- **Warnings and sanitizers:** the [shared build rules](../../curriculum.md#build-rules) (`-Wall -Wextra -Wpedantic -Wconversion -Wshadow`, normal plus ASan/UBSan). Module 11 ([brief](../module-11-undefined-behavior-debugging/BRIEF.md)) covers sanitizer coverage and limits.
- **Layout inspection:** `clang++ -std=c++20 -c -Xclang -fdump-record-layouts file.cpp -o /dev/null` prints each class's layout, including the vtable pointer. `-Xclang -fdump-vtable-layouts` prints vtable slots. `static_assert(sizeof(T) == N)` pins a size you rely on.
- **Reading compiler output:** `clang++ -std=c++20 -O2 -S -o - file.cpp | c++filt`, or Compiler Explorer. On arm64, an indirect call or jump goes through a register (`blr x8`, `br x1`); a direct one names a symbol (`bl _foo`, `b _foo`).
- **Debugger:** lldb's `frame variable` and `p` show an object's dynamic type by default (`target.prefer-dynamic-value` is `no-run-target`). `frame variable -d no-dynamic-values` shows the static view for comparison.
- **Lifetime counters:** a test type that counts its constructions and destructions in static members ([Module 6 brief](../module-06-stl-containers-iterators/BRIEF.md)).
- **Measurement (only if you claim speed):** Module 8's discipline: optimized unsanitized build, defined workload, repeated runs, observable results, reported variability.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. Virtual interfaces

- A virtual member function is resolved by the *dynamic* type of the object when called through a pointer or reference to a base class.
- A pure virtual function (`virtual R f() = 0;`) makes the class abstract: you cannot create objects of it, only of derived classes that override every pure virtual function.
- `override` asks the compiler to confirm that a function overrides a base virtual function. `final` on a function forbids further overriding; on a class it forbids deriving from it.
- The destructor is a member like any other here: it can be declared virtual, and `std::has_virtual_destructor_v<T>` reports whether it is.
- `virtual` cannot be applied to a member function template, so a virtual interface names its parameter types concretely.

#### 2. How virtual dispatch is usually implemented

Not specified by the standard, but universal in practice (Itanium C++ ABI, which Apple platforms follow with arm64 variations):
- Each polymorphic object holds a hidden pointer (vptr) to a per-class table (vtable) of function pointers.
- A virtual call loads the vptr, loads a slot, and calls indirectly.
- The vptr adds pointer-sized storage to each object.
- One related rule *is* standard: a class with a virtual function is never trivially copyable (Hint 2).

#### 3. `std::variant` and `std::visit`

- `std::variant<A, B, C>` stores exactly one of its alternatives inline, plus an index saying which. No heap allocation for the alternatives themselves.
- Access: `std::get<T>` / `std::get<I>` (throws `std::bad_variant_access` on the wrong alternative), `std::get_if` (returns a pointer or `nullptr`), `std::holds_alternative<T>`, `.index()`.
- `std::visit(visitor, v)` calls the visitor with the active alternative. The visitor must be callable with every alternative.
- The overload-set idiom builds one visitor from several lambdas:

  ```cpp
  template <class... Ts> struct overloaded : Ts... { using Ts::operator()...; };
  std::visit(overloaded{[](int) {/*...*/}, [](double) {/*...*/}}, v);
  ```

  Overload resolution then picks the best-matching lambda for each alternative. In C++20, class template argument deduction for aggregates means no deduction guide is needed (verified with Apple Clang 17); older code adds one.

#### 4. Open versus closed type sets

- **Closed set:** the full list of types is written in one place (for example, a variant's template argument list).
- **Open set:** the full list is written nowhere; each type joins by deriving from a base or satisfying a requirement.

Ask, for each form, which code depends on that list existing. This is one half of what is often called the *expression problem* (Philip Wadler, 1998): adding types and adding operations are two axes, and a design usually makes one cheaper than the other.

#### 5. Static dispatch: templates, concepts and CRTP

- **Template dispatch:** a function template accepts any type that provides the needed operations; each call is resolved at compile time. A C++20 concept ([Module 5 brief](../module-05-templates-type-deduction/BRIEF.md)) can state the required operations: `template <Drawable T> void render(const T& x);`.
- **CRTP (Curiously Recurring Template Pattern):** a base class template takes the derived class as its parameter and calls into it with a cast, so the "override" is found at compile time: `template <class D> struct Base { void step() { static_cast<D&>(*this).do_step(); } };`.
- C++23's explicit object parameter ("deducing `this`") replaces some CRTP uses; Apple Clang 17 rejects it under `-std=c++20`.
- Each instantiation of a class template is a distinct type: `Base<X>` and `Base<Y>` are unrelated classes.

#### 6. Devirtualization

The optimizer may turn a virtual call into a direct call (and then inline it) when it can prove the dynamic type, for example:
- the static type is a `final` class, or the function is `final`;
- the object's construction and the function definitions are visible in the same optimization unit;
- whole-program information is available (Clang's `-flto -fwhole-program-vtables` with hidden visibility).

Whether it happens depends on what the optimizer can see; check the assembly rather than assuming.

#### 7. Testing two implementations against each other

- **Differential testing:** run the same logical input through two implementations and compare their outputs.
- **Lifetime counters** (Module 6): static counts of constructions and destructions on a test type.

#### 8. Overflow detection (recap from Module 7)

[Module 7's brief](../module-07-stl-algorithms-lambdas/BRIEF.md), Hint 1 §9, covers detection techniques in full.

- Unsigned arithmetic wraps modulo 2^N; signed overflow is undefined behavior.
- Check before adding (`a > max - b`) or use Clang/GCC's non-standard `__builtin_add_overflow(a, b, &out)`, which returns `true` when the exact result does not fit in `out`.

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

- `std::visit` requires every visitor call to return the same type. libc++ fails with "`std::visit` requires the visitor to have a single return type". C++20's `std::visit<R>(...)` converts each result to `R` instead.
- A default-constructed `std::variant` holds a value-initialized first alternative. If the first alternative has no default constructor, neither does the variant; `std::monostate` is the standard placeholder.
- If two alternatives have the same type, `std::get<T>` and `std::holds_alternative<T>` are ill-formed for that type (libc++: "type occurs more than once in type list"); index-based access still works.
- `std::visit` can throw `std::bad_variant_access` if the variant is valueless by exception (constructing the new alternative threw during assignment or `emplace`). If no alternative's construction can throw, this cannot arise, but the check still appears in the generated code.
- On Apple's libc++ (ABI version 1), the variant index is an `unsigned int` regardless of the number of alternatives, so `sizeof(std::variant<char>)` is 8. Other implementations and libc++ ABI version 2 use the smallest index type that fits. Measure sizes rather than assume.
- `std::visit` is not guaranteed to compile to a `switch`. Libraries implement it differently, and the generated code can change with the number of alternatives, the optimization level and what the optimizer can see at the call site.
- Virtual dispatch has no fixed cost. Modern CPUs predict indirect branch targets from history, so a call site that keeps seeing the same target is usually predicted well. Lost inlining often matters more than the call itself. Apple's cores are less publicly documented than x86 cores, so measure before claiming.
- Declaring any destructor, even `virtual ~T() = default;`, stops the implicit move constructor and move assignment from being declared. Copies are still generated, and an rvalue binds to the copy constructor's `const T&` (your Module 3 lesson), so a "move" silently copies.
- A `std::variant` of trivially copyable alternatives is itself trivially copyable; a polymorphic class never is.
- Unsigned overflow is not undefined behavior, so `-fsanitize=undefined` does not report it (verified: `UINT64_MAX + 1` printed 0 with no report, while `INT_MAX + 1` was reported).
- Storing a reference member is valid when the referred object outlives the holder, but it cannot be rebound and makes the holder non-assignable (Module 4 debugging `questions.md`, Q2). A by-value member copies the object and no longer observes the original (same file, S2).
- Agreement between two implementations is a weaker check than it looks: a bug both share passes it. Your Module 3 debugging mistake (checking an inequality instead of the exact preserved value) had the same shape.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Where the virtual boundary sits

1. What varies per event kind: the data, the operation performed on it, or both? Which of those does a virtual function abstract over? (Hint 1 §1, §4)
2. If the events are the polymorphic objects, where do the per-kind counters live, and how does an event reach them?
3. If the handler is the polymorphic object, what does the code that feeds events to it need to know about each event's kind, and how does it find out?
4. Picture a second operation (for example, a validator) added next month. With your boundary, how many classes do you edit, and how many with the other placement?

#### Decision 2 — Ownership and storage

1. Which objects must outlive which? Write the lifetimes down for events, handlers and results in each form.
2. In the virtual form, what are your options for holding a batch that mixes all three kinds (owning pointers, borrowed references, something else), and what does each cost in allocations and lifetime rules? (Hint 1 §1, §2)
3. In the variant form, what does the container hold, and what decides how much storage each element takes? (Hint 1 §3, Hint 2 index size)
4. If a handler borrows events through a reference or span, which caller mistake would leave it observing destroyed objects, and does your API make that mistake easy or awkward? (Hint 2, reference members)

#### Decision 3 — Public API

1. What does a caller of each form need to write to process a batch, and how much of that differs between the forms?
2. Should the result type be shared between forms? What does sharing buy for equivalence tests, and what does it couple?
3. Which member functions change handler state and which only read it? Does your `const` usage say so?
4. If the API takes one event per call, how does a caller know an earlier event failed? If it takes a batch, what does the result say about which event failed?

#### Decision 4 — Overflow and error behavior

1. Which quantities can overflow: per-kind counts, per-kind totals, or both? Which of those can a realistic test actually reach? (Hint 1 §8)
2. When an event would overflow a total, what state should the totals and counts be in afterward, and should the count for that event's kind change?
3. How will you make sure both forms make the same decision at the same point, rather than two implementations that happen to agree on today's tests?
4. If a batch's third event overflows, what does each form report about events four onward?

#### Decision 5 — Equivalence and lifetime testing

1. How will you make sure the virtual-form input and the variant-form input for a test case describe the same events, and what does your approach give up?
2. Which output fields does your comparison check, and which defect could slip past it? If both forms made the same mistake, which of your tests would fail? (Hint 2, last item)
3. For empty input, what exactly should each result contain, and does any code path behave differently with zero events?
4. In each form, which objects are created and destroyed during a run? Which of them can a lifetime counter observe, and what would a passing check show? (Hint 1 §7)

#### Decision 6 — A fourth event kind (explain item)

1. List every file, type and function each form touches today that names the three kinds, explicitly or implicitly. (Hint 1 §4)
2. For each item on that list, would forgetting to update it produce a compile error, a test failure, or neither?
3. Which of those places can someone outside your code add to without editing your files, and which only you can change?
4. Suppose the fourth kind carries a field none of the others has. Where does that field show up in each form's code?

#### Decision 7 — The static-dispatch/CRTP example (compare item)

1. In the example you inspect, trace one call from the base into the derived implementation. Which line fixes the target, and what would have to change for that call to reach a different implementation? (Hint 1 §5)
2. Try to put objects of two different CRTP-derived types in one container and process them in a loop. What would you have to add to make that work, and what does the addition cost you?
3. What does a caller's code look like when it accepts "any handler" in this style, and what happens to compile times and code size as the number of handler types grows?
4. Which of the README's needs (equivalent inputs, a fourth kind, ownership choices) would this style make easier, and which harder?

#### Decision 8 — The preferred boundary for this workload (explain item)

1. What are this workload's actual properties: how many kinds, who adds new ones, how often new operations appear, who owns the events?
2. Which of your claims are about design (extension, ownership, checking) and which are about speed? What evidence does each kind of claim need? (Hint 2, dispatch cost items)
3. If you make a speed claim, what did the assembly show at the call sites you care about, and what did a measured run under Module 8 rules show?
4. Pick one property from question 1 and change it. Does your preference survive the change? If not, what about the change flips it?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| How are virtual calls resolved? | cppreference: "virtual function specifier" |
| What do `override` and `final` check? | cppreference: "override specifier", "final specifier"; *Effective Modern C++* Item 12 |
| What makes a class abstract? | cppreference: "Abstract class" |
| Which special members are generated when I declare a destructor? | cppreference: "Destructors", "Move constructors" (implicit declaration rules); *Effective Modern C++* Item 17 |
| Guidelines for class hierarchies | C++ Core Guidelines, section C.hier ("Class hierarchies") |
| `std::variant` access and exceptions | cppreference: `std::variant`, `std::get`, `std::get_if`, `std::bad_variant_access`, `std::monostate` |
| `std::visit` requirements and return type | cppreference: `std::visit` (includes the overload-set example) |
| Why does `overloaded{...}` deduce without a guide? | cppreference: "Class template argument deduction" (aggregate deduction, C++20) |
| CRTP | cppreference: "Curiously Recurring Template Pattern" |
| Concepts as a static interface | cppreference: "Constraints and concepts"; [Module 5 brief](../module-05-templates-type-deduction/BRIEF.md) |
| Open versus closed sets, the two axes | Philip Wadler, "The Expression Problem" (1998 mailing-list note) |
| How vtables are laid out | Itanium C++ ABI, "Virtual Table Layout"; `-Xclang -fdump-vtable-layouts` |
| When does Clang devirtualize? | Piotr Padlewski, "Devirtualization in LLVM and Clang" (LLVM Project Blog, 2017); Clang docs for `-fwhole-program-vtables` and `-fstrict-vtable-pointers` |
| How do CPUs predict indirect branches? | Agner Fog, *The microarchitecture of Intel, AMD and VIA CPUs*, branch prediction chapter (x86; Apple cores differ) |
| Unsigned overflow and UBSan | cppreference: "Arithmetic operators" (overflows); Clang UndefinedBehaviorSanitizer docs (`-fsanitize=unsigned-integer-overflow` is not in `undefined`) |
| Overflow detection, lifetime counters, measurement | [Module 7 brief](../module-07-stl-algorithms-lambdas/BRIEF.md), [Module 6 brief](../module-06-stl-containers-iterators/BRIEF.md), [Module 8 brief](../module-08-memory-layout-cache-performance/BRIEF.md) |
| Compile-time tables of event kinds | [Module 9 brief](../module-09-compile-time-computation/BRIEF.md) |
| How libc++ implements `std::visit` (after your implementation works) | libc++ `<variant>` header, `__visitation` and `__make_fmatrix` |
