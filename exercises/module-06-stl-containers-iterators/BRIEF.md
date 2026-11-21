# Module 6 brief — Containers, Storage, and Element Lifetime

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

Module 3's `DynamicArray` held `int`s: `new int[capacity]` created an object in every slot up front, and an `int` needs no cleanup, so the difference between storage and objects never showed. A generic container must separate memory from objects. It allocates raw storage, constructs objects only where elements exist, and destroys exactly those objects. Doing this correctly when a constructor throws is what `std::vector` does. The capstone's book indexes, and every later container choice, depend on knowing what standard containers do with memory and lifetime.

### The task in brief

From the README's [Build](README.md#build), [Check](README.md#check), and [Scope](README.md#scope) sections:
- An owning, contiguous `vector<T>`-like container: size, capacity, empty, indexed access, checked `at`, `reserve`, `clear`, `push_back(const T&)`, `push_back(T&&)`, destruction, and move operations. Copying may be deleted.
- Storage and lifetime go through `std::allocator<T>` and `std::allocator_traits`. No `new T[capacity]`, no standard container as backing storage.
- Supported types: non-default-constructible and move-only types, with nonthrowing destruction and either copy construction or nonthrowing move construction. Copy append exists only for copy-constructible types.
- Only `[0, size)` holds live elements. `reserve` never shrinks; `clear` destroys live elements but keeps the storage.
- A failed `reserve` or append leaves size, capacity, and element values intact (an external rvalue argument may still be modified by its own throwing constructor). Overflow is detected before allocation. Append arguments must not refer to an element of the same container: document that precondition.
- Choose and document a growth policy and its invalidation rules. Moves leave the source empty with zero capacity; self-move leaves it valid.
- Tests use lifetime-counting, non-default-constructible, move-only, and copy-throwing types, and cover relocation failure, destruction counts, empty states, bounds, and reuse after move. Explain container choices for ID lookup and ordered price queries; implement only this container.

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Growth policy and its invalidation statement.** Factor and starting capacity, and what you document as invalidated by which operation. Dimensions: number of reallocations for n appends, wasted memory, overflow handling.
2. **Order of operations during a growing append.** Construct the new element first or relocate first. Work out what each order leaves behind when the new element's constructor throws.
3. **Cleanup mechanism.** `try`/`catch` and rethrow, or an RAII guard. Dimensions: readability, risk of missing a path, reuse between `reserve` and append.
4. **How relocation chooses move or copy.** `std::move_if_noexcept` per element, explicit trait checks with `if constexpr`, or uninitialized-memory algorithms (see contract questions). Dimensions: where the type test lives, how visible it is to a reader, whether it goes through `allocator_traits`.
5. **How you express type requirements.** Class-level constraint, `static_assert`, member constraints, or a mix. Dimensions: where the error appears, and which errors your tests can observe.
6. **Empty representation and move semantics.** `nullptr` with zero capacity, or something else; what self-move leaves behind. Dimensions: how many members special-case empty, what the destructor and `deallocate` see.
7. **Documenting the aliasing precondition.** Documentation only, or documentation plus a check (debug-only or always). Dimensions: cost per append, behavior under `NDEBUG`, what a test can observe.
8. **Container-choice explanation** (README explain item). `vector`, `map`, `unordered_map`, or `deque` for ID lookup and for ordered price queries.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- May you use `std::uninitialized_move` / `std::uninitialized_copy`? They construct with placement `new`, not `allocator_traits::construct`. For `std::allocator` the effect matches, but the README says to use `allocator_traits` for lifetime operations.
- Which exception should a size or capacity overflow throw (`std::length_error` like `std::vector`, or your choice)?
- What must the invalidation documentation cover? The README lists no `data()`, `begin()`, or `end()`, so pointers and references obtained from indexed access may be the only handles. Is exposing raw-pointer accessors in or out?
- Are copyable types with an explicitly deleted move constructor in scope? `std::is_copy_constructible_v` and the `std::copy_constructible` concept disagree about them (Hint 2).

### Suggested first step

Write the four test types and a check helper first. Then implement storage, destruction, `reserve`, `clear`, and append into already-reserved capacity, and confirm the lifetime counter returns to zero before adding growth. Add the throwing-copy tests before you consider growth done.

### Tools for this module

- **Lifetime counters.** A test type that counts its constructions and destructions in static members lets you check the live count after any operation, including one that threw. Static counts carry over from one test to the next.
- **Throw on demand.** A test type whose copy constructor can be made to throw on a chosen call lets a test fail an operation partway through, not only at its start.
- **Sanitizers.** `-fsanitize=address,undefined`. ASan reports use of deallocated memory (heap-use-after-free). It does not report use of an object that was destroyed while its memory is still allocated; counters cover that gap. Apple Clang's ASan on arm64 has no leak detection (`ASAN_OPTIONS=detect_leaks=1` aborts with "not supported on this platform"); for leaks, use counters or macOS `leaks --atExit -- ./prog` on an unsanitized build.
- **Unsigned wraparound** is well-defined, so `-fsanitize=undefined` does not report it. Clang's `-fsanitize=unsigned-integer-overflow` does, but it may also flag intentional wraparound in library code.
- **lldb.** `breakpoint set -E c++` stops where an exception is thrown, before unwinding, so you can inspect the container mid-operation.
- **Warnings.** With `-Wall`, Clang warns on `x = std::move(x)` (`-Wself-move`). An intentional self-move test triggers it (Module 4 saw this).
- **`NDEBUG`.** Test checks must stay active with `NDEBUG` ([build rules](../../curriculum.md#build-rules)), so `assert` alone does not count.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. Storage is not objects

- `std::allocator<T>::allocate(n)` returns memory for `n` objects of type `T`. For a type with a nontrivial constructor or destructor, no `T` exists there until you construct one.
- An object's lifetime begins when it is constructed in that memory and ends when it is destroyed. Reading or destroying a slot that holds no live object is undefined behavior.
- `deallocate(p, n)` must receive the same `n` that `allocate` received, and `p` must come from `allocate`.
- Destroy every live object before deallocating its storage.

Through the traits interface, which the README requires:

```cpp
using Traits = std::allocator_traits<std::allocator<T>>;
Traits::construct(alloc, ptr, args...);   // begins a lifetime at ptr
Traits::destroy(alloc, ptr);              // ends it
```

`Traits::allocate`, `Traits::deallocate`, and `Traits::max_size` also exist. In C++20, `std::allocator` has no `construct` or `destroy` members, so the traits fall back to `std::construct_at` and `std::destroy_at`.

#### 2. Exception-safety guarantees

| Guarantee | Meaning |
|---|---|
| No-throw | The operation never throws |
| Strong | If it throws, the state is as if it was never called |
| Basic | If it throws, no leaks and invariants hold, but the state may have changed |

The README requires the strong guarantee for `reserve` and append: a failure leaves size, capacity, and element values unchanged.

#### 3. Partial construction cleanup

If you construct elements 0..k-1 in new storage and element k's constructor throws, those k objects are live. Before the exception leaves, they must be destroyed and any storage you no longer need deallocated. `catch (...) { ...; throw; }` rethrows the original exception after cleanup. An RAII guard does the same work in a destructor that runs during unwinding, unless it has been told the operation succeeded.

#### 4. Relocation: move or copy?

Moving old elements into new storage is cheap. But if a move throws halfway, the old elements already moved are in moved-from states, and the strong guarantee is gone.

- `std::move_if_noexcept(x)` returns an rvalue reference when the move constructor is nonthrowing or the type is not copy-constructible; otherwise it returns a `const&`, so the copy constructor is chosen.
- Traits to inspect: `std::is_nothrow_move_constructible_v<T>`, `std::is_copy_constructible_v<T>`, `std::is_nothrow_destructible_v<T>`.
- The README's supported set requires "either copy construction or nonthrowing move construction". Throwing move-only types are out of scope.

Module 4 added `noexcept` to move operations; the traits above are where that annotation becomes visible to a container.

#### 5. Constraining a member function

A member of a class template can carry its own constraint, so it is removed from overload resolution when the constraint fails:

```cpp
void increment() requires std::integral<T>;   // removed when T is not integral
```

Class-wide type requirements can be expressed with a `requires` clause on the class template or a `static_assert` in its body. Choose based on where you want the error to appear. A constraint is testable with a `requires` expression inside a concept or `static_assert`; a failing `static_assert` stops compilation, so a test cannot observe it. [Module 5's brief](../module-05-templates-type-deduction/BRIEF.md) covers concepts and `requires` in more depth.

#### 6. Size, capacity, and overflow

- Multiplying a capacity by a growth factor can overflow `std::size_t`. So can `n * sizeof(T)`.
- `Traits::max_size(alloc)` gives the largest element count the allocator supports.
- The README requires detecting overflow before allocation. For comparison, `std::vector` throws `std::length_error` when a requested size exceeds its `max_size()`.

#### 7. Invalidation

A pointer, reference, or iterator to an element becomes invalid when that element is destroyed or moves to a different address. Which operations do either depends on how the container stores elements and when it reallocates. The README asks you to document your container's version; cppreference's `std::vector` page lists its per-member rules, useful for comparison once you have written yours.

#### 8. Preconditions

A precondition is the caller's obligation; violating it is the caller's bug, and the function may assume it holds. The README makes "append argument does not refer to an element of this container" an explicit precondition. (`std::vector` instead supports `v.push_back(v[0])`, which constrains its implementation.) Documenting a precondition and checking it are separate choices.

#### 9. Test types and what each proves

| Test type | What it proves |
|---|---|
| Lifetime counter (static counts of constructions and destructions) | Every constructed element is destroyed exactly once; live count returns to zero |
| Non-default-constructible | You never default-construct a `T` anywhere, including unused capacity |
| Move-only | Growth and moves work without copies; copy append is removed for this type |
| Copy that throws on the Nth copy | Failed growth leaves size, capacity, and values intact, and destroys what it built |

#### 10. Standard container choices

The README asks you to explain these choices for ID lookup and ordered price queries (the capstone's two access patterns). Facts to reason from:

| Container | Element access | Insert / erase | Memory layout | Invalidation notes |
|---|---|---|---|---|
| `std::vector` | O(1) by index | O(1) amortized at the end; O(n) elsewhere | Contiguous | Reallocation invalidates everything |
| `std::map` | O(log n) by key | O(log n) | One heap node per element; ordered by key | Insert/erase do not invalidate other elements |
| `std::unordered_map` | O(1) average, O(n) worst, by key | O(1) average | Buckets plus nodes in common implementations; unordered | Rehash invalidates iterators, not references |
| `std::deque` | O(1) by index | O(1) at either end; O(n) in the middle | Fixed-size blocks | Push at either end keeps references valid but invalidates iterators |

Algorithms such as `std::lower_bound` add O(log n) search over any sorted random-access sequence. [Module 7's brief](../module-07-stl-algorithms-lambdas/BRIEF.md) covers algorithm preconditions and complexity.

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

**Storage and lifetime**
- Default-constructing elements to fill capacity (for example `new T[capacity]`, which the README forbids) fails for non-default-constructible types and creates lifetimes you never wanted.
- Slots in `[size, capacity)` have storage but no objects. In Module 3, copying capacity where size was meant produced wrong values; with a generic `T`, touching a slot with no object is undefined behavior.
- `deallocate(p, n)` requires `p` to come from `allocate` and `n` to equal the count passed to that call. `deallocate(nullptr, 0)` violates that precondition, unlike Module 3's `delete[] nullptr`, which is a defined no-op.
- `std::allocator<T>::allocate(0)` is allowed; libc++ returns a non-null pointer that must still be deallocated.

**Overflow**
- `std::size_t` arithmetic wraps silently: `(SIZE_MAX / 2 + 1) * 2` is `0`.
- `std::allocator<T>::allocate(n)` throws `std::bad_array_new_length` when `n * sizeof(T)` would overflow, and `std::bad_alloc` when the allocation fails. Both happen inside the allocator, not before the call.
- With libc++ on arm64, `allocator_traits<std::allocator<T>>::max_size` is `SIZE_MAX / sizeof(T)`. `std::vector<T>::max_size()` is additionally capped by `PTRDIFF_MAX`, which is smaller for one-byte `T`.

**Move, copy, and the traits**
- An rvalue binds to a copy constructor's `const T&`. `std::move` on a `const` object, or on a type with no move constructor, produces a copy (Module 3 and Module 4 hit this).
- A user-declared copy constructor suppresses the implicit move constructor. Such a type is still "move constructible" by the trait, because construction from an rvalue uses the copy constructor; it is nothrow move constructible only if that copy constructor is `noexcept`.
- A move constructor you write yourself is not `noexcept` unless you say so, even if it cannot throw. An implicitly declared or defaulted one is `noexcept` when every member's move is.
- An explicitly deleted move constructor is still selected for rvalues, so `std::is_move_constructible_v` is false for that type.
- `std::copy_constructible<T>` (the concept) also requires move constructibility and a nonthrowing destructor. `std::is_copy_constructible_v<T>` (the trait) does not. A copyable type with a deleted move constructor satisfies the trait but not the concept.
- Destructors are implicitly `noexcept` unless declared `noexcept(false)` or a member or base has a potentially-throwing destructor, so `std::is_nothrow_destructible_v` is true for almost every type you write.

**Constraints**
- A member function of a class template is instantiated only when used. An unconstrained `push_back(const T&)` compiles for a move-only `T` as long as nothing calls it.

**Moves and bounds**
- The README specifies the source's state after a move (empty, zero capacity, still usable), so the source is observable, not only the destination. Module 3's move tests checked only the destination.
- Valid indices for `at()` are `[0, size)`, however large the capacity (Module 3's tests used capacity-valid indices). `std::vector::at` throws `std::out_of_range`; the exception type here is your choice.

**Pointer comparison**
- Comparing two pointers with `<` when they do not point into the same array is unspecified. `std::less<T*>` provides a strict total order over all pointers.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Growth policy and its invalidation statement
1. What does one reallocation cost, in element constructions and in peak memory while both buffers are live?
2. For n appends starting from empty, how many reallocations does a constant-increment policy perform, and how many does a multiplicative one?
3. When capacity is 0, what does your formula produce? When capacity is near `max_size`, what happens in the arithmetic before your check runs? (Hint 1 §6)
4. Which of your operations can change the address of an existing element, and under exactly which condition? (Hint 1 §7)

#### Decision 2 — Order of operations during a growing append
1. List every step of a growing append that can throw. Under each order, what has already happened to the old buffer's elements when that step throws?
2. If the new element's constructor throws after the old elements were moved, what state are the old elements in, and in which buffer?
3. If relocating old element k throws after the new element was already constructed in the new buffer, which live objects exist, and where?
4. Module 3's copy assignment lost its exception guarantee. At the moment its throwing step threw, which members had already changed?

#### Decision 3 — Cleanup mechanism
1. How many places in your code construct a run of elements into fresh storage? Do they share a failure path? (Hint 1 §3)
2. At the moment an exception leaves element k's constructor, which objects are live, in which buffer, and which allocation is still yours to release? Where does your cleanup code get each of those facts?
3. If a later edit adds another throwing step between construction and the point where the container commits its new state, what must change in each mechanism for cleanup to stay correct?

#### Decision 4 — How relocation chooses move or copy
1. For each supported category (copyable with a throwing move, copyable with a nonthrowing move, move-only with a nonthrowing move), which constructor keeps the strong guarantee during relocation?
2. For each category, which constructor would plain `std::move` select, and does that match your answer to question 1? (Hint 2, "Move, copy, and the traits")
3. Under each mechanism in Decision 4, where in your code is the per-category choice made, and does the construction still go through `allocator_traits::construct`?
4. A type's move constructor never throws but is not marked `noexcept`. What do the traits report, and what does your container do with that type on growth?

#### Decision 5 — How you express type requirements
1. Which requirements apply to every instantiation of the class, and which apply to one member only?
2. When someone instantiates your container with an unsupported type, where should the diagnostic appear, and what should it say?
3. For a move-only `T`, would a `requires` expression that calls copy append be true or false if copy append were unconstrained? Why? (Hint 2, "Constraints")
4. Which of the trait or concept forms of "copy-constructible" matches the README's wording, and what happens to a copy-only type with a deleted move under each?

#### Decision 6 — Empty representation and move semantics
1. What must each member do correctly on an empty container: destructor, `clear`, `reserve`, both moves, `at`?
2. After a move, the README says the source is empty with zero capacity. Which of your members must change for that to be true, and in what order relative to reading them?
3. In `a = std::move(a)`, trace your move assignment line by line: when is the destination's storage released, and when is the source's pointer read?

#### Decision 7 — Documenting the aliasing precondition
1. Who needs to know about this precondition, and where will they look for it?
2. If you check the precondition, what does the check compare, and what does the language guarantee about that comparison when the argument lives outside your buffer? (Hint 2, "Pointer comparison")
3. If the check is debug-only, what does a caller see in a build with `NDEBUG`, and how would a test observe the difference?

#### Decision 8 — Container-choice explanation (explain item)
1. For ID lookup: which operations does it perform (insert, find, erase), how often, and does it need any ordering?
2. For ordered price queries: which queries need ordered traversal, or access to the best price, and how often do prices enter and leave?
3. Beyond the complexity class, how do per-element node allocation and memory layout affect each candidate at the sizes you expect? (Hint 1 §10)
4. Does anything else hold references or iterators into the container? If so, which operations would break them for each candidate?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| What exactly do `allocate` / `deallocate` require? | cppreference: `std::allocator` (`allocate`, `deallocate`) |
| What do the traits forward to? | cppreference: `std::allocator_traits` (`construct`, `destroy`, `max_size`) |
| When does an object's lifetime begin and end? | cppreference: "Lifetime"; `std::construct_at`, `std::destroy_at` |
| Move or copy during relocation? | cppreference: `std::move_if_noexcept`; *Effective Modern C++* Item 14 |
| When are move operations generated, and are they `noexcept`? | *Effective Modern C++* Item 17; cppreference: "Move constructors" (implicitly-declared move constructor) |
| Why not to assume a move happens | *Effective Modern C++* Item 29 |
| What are the exception-safety guarantees? | cppreference: "Exceptions" (exception safety section) |
| Which operations invalidate what? | cppreference: `std::vector`, iterator invalidation section and per-member notes; "Containers library" (iterator invalidation table) |
| What complexity does each container guarantee? | cppreference: "Containers library" overview and each container's member pages |
| How do I constrain a member function? | cppreference: "Constraints and concepts" (requires clauses); [Module 5 brief](../module-05-templates-type-deduction/BRIEF.md) |
| Trait versus concept for copy and move | cppreference: `std::is_copy_constructible`, `std::copy_constructible`, `std::is_move_constructible` |
| Uninitialized-memory algorithms | cppreference: `std::uninitialized_move`, `std::uninitialized_copy` |
| Total order over pointers | cppreference: `std::less` (specialization notes for pointers) |
| Exception breakpoints in lldb | `help breakpoint set` in lldb (the `-E` option) |
| Deeper reading on exception safety | Bjarne Stroustrup, "Exception Safety: Concepts and Techniques"; Herb Sutter, *Exceptional C++* |
| How a real `vector` does it (after your implementation works) | libc++ `vector` source (`<__vector/vector.h>` and `<__split_buffer>`; `<vector>` only includes them) or libstdc++ `stl_vector.h` |
