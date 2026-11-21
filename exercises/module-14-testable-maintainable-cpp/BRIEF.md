# Module 14 brief — Testable and Maintainable C++

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters

Until now, build support could be handed to you. From this module on, you own the build: the assistant may help with setup, but you must understand the targets yourself. You turn the Module 12 parser and the Module 13 session into a library, a command-line program, and tests, built by CMake and run by CTest. The skill is *physical design*: which files and targets know about which, what a library consumer can see, and how a failure becomes an exit status and a message a script can rely on. The capstone ([Module 15](../module-15-order-book-replay/README.md#cli-and-packaging)) asks for the same split and builds plus a stricter exit-code contract, and the project keeps growing after it.

### The task in brief

From the README's [Build](README.md#build) and [Check](README.md#check) sections:
- Put the parser and session into a **library**. Add a **CLI executable** that reads one input file and reports accepted/rejected counts through a simple sink, and a **test target**.
- Test parsing and processing **without starting a process**; add a small **CLI integration test**. Refactor boundaries when testing reveals coupling.
- Write CMake instructions for **debug, sanitizer, and release** builds: out-of-tree, with CTest. They must work from clean.
- Exit **zero** after successful processing of valid input, **nonzero** for rejected input or operational failure. Diagnostics go to **stderr**. **Document** the exit codes.
- Test checks stay **active in release builds**. Tests cover valid and invalid input, unavailable files, and an injected sink failure.
- Explain public headers, dependency direction, linking, and test isolation.
- Out of scope ([Scope](README.md#scope)): a framework, a build-system survey, mandatory external test packages, implementing the book early.

### Decisions you own

No recommendation here; the review will ask you to justify your choices.

1. **Target boundaries.** What goes in the library, the CLI, and the test target; one library or several. Tradeoffs: what tests reach without a process, what rebuilds after a change, how much logic lives in `main`.
2. **Public headers** (README explain item). Which headers consumers include, where they live, what they expose. Tradeoffs: coupling, recompilation when internals change, what tests need to see.
3. **Dependency direction** (README explain item). Which targets and files know about which. Tradeoffs: reuse in the capstone, testability, cycles.
4. **Linking** (README explain item). Library kind (static, shared, object) and link scope (`PUBLIC`, `PRIVATE`, `INTERFACE`). Tradeoffs: what reaches consumers transitively, how a call finds its definition.
5. **The CLI's test seam.** How much CLI behavior (arguments, opening the file, mapping outcomes to exit codes, diagnostics) a test can call without a subprocess. Tradeoffs: speed and precision versus fidelity to a real process.
6. **Exit-code and diagnostic contract.** How many codes, which outcome maps to which, precedence when several happen in one run, where the summary goes, what a diagnostic contains. Tradeoffs: what scripts can tell apart, simplicity, the capstone's later contract.
7. **Test checks and isolation** (README explain item). How a failed check reaches CTest and stays active under `NDEBUG`; one test executable or many CTest entries; where fixture files come from; how the sink failure is injected. Tradeoffs: failure location, independence from run order, running one test alone.
8. **Build configurations.** How debug, sanitizer, and release are expressed (build types, cache variables, presets, a documented command list), where warning flags are set, one build directory per configuration or not. Tradeoffs: reproducibility, typing burden, which targets each flag reaches.
9. **CLI integration test mechanism.** How a test checks exit status and stderr. Tradeoffs: exact code versus zero/nonzero, reliance on a shell, portability.

### Contract questions

If one of these affects your implementation or tests, raise it when you reach it.
- **Layout:** copy the Module 12 and 13 sources into this module's folder, or build them in place?
- **Empty input:** is an empty or blank-only file "valid input" that exits zero? (The capstone settles this for itself; this README does not.)
- **Usage errors:** is a missing or extra argument an operational failure under this README?
- **Summary output:** where do the counts go (stdout?), and must their format be fixed now or only documented?
- **Sink failure:** is a library-level test of the injected failure enough, or must it also be observable through the CLI (which would need a way to inject it into the shipped binary)?
- **Test libraries:** with a framework and mandatory external packages out of scope, is an optional header-only test library acceptable, or should checks be hand-written?

### Suggested first step

Run `cmake --version` and install CMake if missing (for example with Homebrew). Get a skeleton working before moving real code: an out-of-tree configure, a library target, an empty CLI, and one test that CTest runs and that **fails when a check fails in a Release build**. Then move in the parser and its tests, then the session and its tests, and the CLI and its integration tests last. Write the build instructions as you go; re-run them after deleting the build directory.

### Tools for this module

- `cmake --build <dir> -v` prints the exact compile and link commands: which flags and defines reach each target.
- `ctest --test-dir <dir> --output-on-failure`; `-N` lists tests, `-R <regex>` runs a subset, `-V` is verbose, plus `--rerun-failed` and `-j <n>`. `--schedule-random` and `--repeat until-fail:<n>` show whether results depend on run order or vary between runs.
- `echo $?` immediately after a command shows its exit status.
- `nm -C` lists the symbols an object or library defines and needs; `ar -t <lib>.a` lists an archive's objects; `otool -L <binary>` lists the shared libraries it loads.
- `clang++ -H …` prints every header a translation unit includes, indented by depth.
- `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` writes `compile_commands.json` for clangd (Makefile and Ninja generators).
- ASan/UBSan: what each reports, and whether a report changes the process's exit status (Hint 2). `lldb -- <test-binary> <args>` steps through a failing test.

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. From source files to an executable

- A **translation unit** (TU) is one `.cpp` file after the preprocessor has pasted in its `#include`s. The compiler sees one TU at a time and turns it into an **object file**.
- A **declaration** introduces a name and its type, for example `int parse_count(std::string_view);`. A **definition** also provides the body or storage. A TU can call a function it has only a declaration for; the compiler leaves an *undefined reference* in the object file.
- The **linker** combines object files and libraries into an executable. It matches each undefined reference with a definition from another object file or library.
- **Linkage** decides whether a name can be seen from other TUs. External linkage (the default for non-member functions and most namespace-scope names) makes a name visible to the linker. Internal linkage (an unnamed `namespace { }` or `static` at namespace scope) makes it local to its TU.
- Templates and `inline` functions are different: their definitions must be visible in every TU that uses them, so they normally live in headers (Module 5).

| Stage | Input | Output | Knows about other files? |
|---|---|---|---|
| Preprocess | `.cpp` plus included headers | One TU | Only the headers it includes |
| Compile | One TU | One object file | No |
| Archive (static library) | Object files | `lib<name>.a` | No; it bundles objects |
| Link | Object files plus libraries | Executable or shared library | Yes; it resolves names across all inputs |

#### 2. Headers as interfaces

- A header exists to share declarations between TUs. Every `#include` of a header makes the including TU depend on everything in it, and on everything that header includes.
- **Include guards** (`#ifndef X / #define X / … / #endif`) or `#pragma once` stop a header's contents from appearing twice in one TU. `#pragma once` is not in the standard, but Clang, GCC, and MSVC all support it.
- A **self-contained** header compiles on its own: it includes what it uses. One way to check is to make a header the first `#include` in its own `.cpp`.
- A **forward declaration** (`class Session;`) lets a header name a type without including its definition. You can use pointers and references to the type. Anything that needs its size or members (a by-value member, a call, `sizeof`) needs the full definition.
- A `using namespace` directive in a header applies to every file that includes it.
- **Public versus private headers** is a project convention, not a language feature. "Public" means a consumer outside the library is expected to include it. CMake can enforce part of the boundary through which include directories it exports (§4).

#### 3. Kinds of library

| CMake kind | What is produced | When names are resolved | Notes |
|---|---|---|---|
| `STATIC` | An archive `lib<name>.a` of object files | When each executable links | The linker copies in the code it needs |
| `SHARED` | A dynamic library `lib<name>.dylib` on macOS | Partly when linking, the rest when the program loads | The binary needs the library at run time |
| `OBJECT` | Object files only, no archive | When a consuming target links | Useful for sharing compiled sources between targets |
| `INTERFACE` | Nothing compiled | Not applicable | Carries only usage requirements (§4); used for header-only code |

`add_library(<name> <sources>…)` without a kind produces `STATIC` unless the `BUILD_SHARED_LIBS` variable is on.

#### 4. CMake targets and usage requirements

Modern CMake is organized around **targets**: `add_library` and `add_executable` create them, and `target_*` commands attach properties to them. A property can apply to the target itself, to whatever links it, or to both:

| Keyword | Applies when building this target | Propagates to targets that link this one |
|---|---|---|
| `PRIVATE` | Yes | No |
| `INTERFACE` | No | Yes |
| `PUBLIC` | Yes | Yes |

The same keywords work in `target_include_directories`, `target_compile_definitions`, `target_compile_options`, `target_compile_features`, and `target_link_libraries`. Linking `<consumer>` to `<dependency>` brings in the dependency's `PUBLIC` and `INTERFACE` properties, and those propagate further if the link itself is `PUBLIC`. The general form is:

```cmake
target_link_libraries(<consumer> <PRIVATE|PUBLIC|INTERFACE> <dependency>…)
```

Directory-wide commands (`include_directories`, `add_compile_options`, `link_libraries`) apply to every target in a directory. Many older tutorials use them; the target commands keep each effect scoped.

**Dependency direction** means which way these arrows point: if A includes B's headers or links B, A depends on B. CMake accepts cycles between static libraries.

#### 5. Configure, build, test, out of tree

```sh
cmake -S <source-dir> -B <build-dir> [-D<VAR>=<value>…]   # configure: generate build files
cmake --build <build-dir>                                  # build
ctest --test-dir <build-dir>                               # test (CMake 3.20+)
```

- **Out-of-tree** means every generated file goes under `<build-dir>`, and the source tree contains only what you wrote. Several build directories can share one source tree.
- `-D<VAR>=<value>` stores a **cache variable** in `<build-dir>/CMakeCache.txt`. It persists across later configures of that directory until you change it or reconfigure with `--fresh`.
- **Single-config generators** (Unix Makefiles, Ninja) fix one configuration per build directory with `CMAKE_BUILD_TYPE`. **Multi-config generators** (Xcode) hold all configurations in one directory; you pick one with `cmake --build <dir> --config <Config>` and `ctest -C <Config>`.
- **Presets** (`CMakePresets.json`) give each named configuration a set of cache variables and a build directory, so `cmake --preset <name>` replaces a long command line. Using presets is optional.

#### 6. Build configurations and flags

- The standard build types are `Debug`, `Release`, `RelWithDebInfo`, and `MinSizeRel`. Each adds its own `CMAKE_CXX_FLAGS_<CONFIG>` to every target in that build directory. Hint 2 gives the exact values.
- No build type is called "sanitizer". Sanitizers are ordinary compiler flags, and you choose how to supply them: a cache variable such as `CMAKE_CXX_FLAGS`, a project `option()` that adds them to targets, a preset, or a custom build type.
- `-fsanitize=…` must be present when compiling **and** when linking, because linking pulls in the sanitizer runtime.
- The language standard can be set per target (`target_compile_features(<t> PUBLIC cxx_std_20)`) or globally (`CMAKE_CXX_STANDARD`). See Hint 2 for the extensions default.
- Warning flags (the [build rules](../../curriculum.md#build-rules) list them) are compile options. Their keyword decides whether they reach targets that link yours.

#### 7. CTest

- `enable_testing()` turns on test support for the directory it is called in and the directories below it. `include(CTest)` defines a `BUILD_TESTING` option (on by default) and calls `enable_testing()` when it is on.
- `add_test(NAME <name> COMMAND <program> <args>…)` registers one test. If `<program>` names an executable target, CMake substitutes the built file's path. `$<TARGET_FILE:<target>>` gives the same path explicitly, for use inside argument lists.
- By default a test **passes when its process exits with status 0**. Test properties change that:

| Property | Effect |
|---|---|
| `WILL_FAIL` | Inverts pass/fail |
| `PASS_REGULAR_EXPRESSION` | Passes if the output matches (see Hint 2 for the exit-status catch) |
| `FAIL_REGULAR_EXPRESSION` | Fails if the output matches |
| `SKIP_RETURN_CODE` | A given exit status means "skipped" |
| `WORKING_DIRECTORY` | Directory the test runs in |
| `TIMEOUT` | Fails the test after this many seconds |
| `LABELS` | Tags for selecting with `ctest -L` |
| `FIXTURES_SETUP` / `FIXTURES_REQUIRED` / `FIXTURES_CLEANUP` | Ordering between tests that set up and tear down shared resources |
| `ENVIRONMENT` | Environment variables for the test process |

- The test command does not have to be the program under test. It can be any driver: a test program of yours, a shell script, or `cmake -P <script>.cmake` (a CMake script can run a process with `execute_process` and inspect its result).

#### 8. The process contract: exit status and streams

- `main`'s return value becomes the process exit status. `EXIT_SUCCESS` and `EXIT_FAILURE` from `<cstdlib>` are the portable names. Through the usual POSIX wait interface (and so in the shell's `$?`), the parent sees only the low 8 bits.
- `std::exit(n)` ends the process from anywhere. It destroys static-storage objects, but not the automatic (local) objects on the stack. Returning from `main` destroys both.
- An exception that escapes `main` calls `std::terminate`, which by default calls `std::abort`.
- Three standard streams: **stdin**, **stdout** (`std::cout`), **stderr** (`std::cerr`, `std::clog`). Callers redirect them separately (`2>err.txt`), which is why a diagnostic channel separate from normal output matters to scripts.
- `std::cerr` is unit-buffered (`unitbuf`: flushed after each output operation). `std::cout` is buffered, and `std::clog` is buffered too.

#### 9. Test seams and test doubles

A **seam** is a place where a test can substitute behavior without editing the code under test. Module 13's injected source and sink is one ([Module 13 brief](../module-13-smart-pointer-api-design/BRIEF.md), Hint 1 §7 and §12). The kinds, as neutral options:

| Seam | How the substitute gets in | Cost |
|---|---|---|
| Parameter | The caller passes the thing used: an object, a callable, or a stream reference (`std::istream&`, `std::ostream&`) | The signature grows |
| Interface | A virtual base class; tests pass a derived double (Module 10) | Virtual dispatch; a hierarchy to maintain |
| Template parameter | The type is a template argument (Module 5) | Code moves into headers; errors surface at instantiation |
| Link | The test target links a different `.cpp` that defines the same functions | Invisible at the call site; one substitute per test executable |

Kinds of test double: a **fake** has working simplified behavior (an in-memory source), a **stub** returns canned answers, a **spy** records what happened, and a **failing double** fails on a chosen call (for example the Nth record). `std::istringstream` and `std::ostringstream` turn strings into streams and capture stream output:

```cpp
std::ostringstream captured; captured << "x=" << 3;   // captured.str() == "x=3"
```

#### 10. Deterministic and isolated tests

- A **deterministic** test gives the same result on every run. Things that commonly break that: wall-clock time, randomness without a fixed seed, environment variables, the current working directory, files outside the test's control, and the order tests run in.
- An **isolated** test does not depend on, or affect, any other test's result. Isolation has levels. Cases in one executable share a process. Separate CTest entries are separate processes, can run in parallel with `-j`, and can run one at a time with `-R`.
- **Fixture files** can live in the source tree (and be referenced by absolute path) or be generated during the build or the test. Each choice decides who owns them and when they change.

#### 11. Checks that survive `NDEBUG`

- `assert(expr)` from `<cassert>` is a macro. If `NDEBUG` is defined at the point where `<cassert>` is included, it expands to nothing.
- A test check needs two properties: it runs in every build, and a failure eventually makes the test process exit nonzero (or match a fail pattern) so that CTest sees it.
- Options include a small check function or macro of your own that records failures, an exception that escapes to a reporting `main`, or keeping `NDEBUG` out of the test target's flags. Each has different effects on what is reported and what keeps running after a failure.

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

Checked with CMake 4.4 and Apple Clang 17 (libc++) on macOS arm64 unless marked otherwise.

**CMake**
- Apple's Command Line Tools do not include CMake.
- CMake 4 removed compatibility with versions older than 3.5: `cmake_minimum_required(VERSION 3.0)`, common in older tutorials, is now a configure error.
- CMake allows in-source builds by default. `cmake .` in the source folder scatters `CMakeCache.txt`, `CMakeFiles/`, and Makefiles among your sources.
- With a single-config generator, `CMAKE_BUILD_TYPE` is **empty by default**. An empty build type adds no `-O`, no `-g`, and no `-DNDEBUG`.
- The default per-configuration flags for Clang are:

| Build type | Flags added |
|---|---|
| `Debug` | `-g` |
| `Release` | `-O3 -DNDEBUG` |
| `RelWithDebInfo` | `-O2 -g -DNDEBUG` |
| `MinSizeRel` | `-Os -DNDEBUG` |

- These flags apply to **every target** in the build directory, test targets included.
- `set(CMAKE_CXX_STANDARD 20)` alone, or `target_compile_features(<t> PUBLIC cxx_std_20)` alone, produces `-std=gnu++20`, because `CMAKE_CXX_EXTENSIONS` defaults to on. `-std=c++20` requires turning extensions off.
- Compile options and definitions with the `PUBLIC` or `INTERFACE` keyword reach every target that links the library. In a probe, a `PUBLIC` compile option on a library appeared on the executable's compile line, and a `PRIVATE` one did not.
- The keyword on `target_include_directories` decides whether a linking target can find the headers at all. A `PRIVATE` include directory is invisible to consumers.
- Calling `enable_testing()` only in a subdirectory leaves the build root with no test file. In a probe, `ctest --test-dir <build>` then printed `No tests were found!!!` and exited 0; plain `ctest` run inside `<build>` printed `No test configuration file found!` and exited 1. Without `enable_testing()` anywhere, `add_test` calls are ignored with the same results.
- Values passed with `-D` stay in the cache. Leaving a flag off a later `cmake -S … -B …` command does not remove it.

**CTest**
- By default CTest checks only zero versus nonzero. No property says "expect exit status N".
- With `PASS_REGULAR_EXPRESSION` set, **the exit status is ignored**. In a probe, a program that returned 3 passed because its output matched.
- CTest matches regular-expression properties against stdout and stderr together. In a probe, a pattern that appeared only on stderr matched.
- `WILL_FAIL` inverts only exit-status pass/fail. A process killed by a signal (for example `abort()`) is reported as `Subprocess aborted` and still **fails**, even with `WILL_FAIL`.
- A test's default working directory is the **build** directory that corresponds to the `CMakeLists.txt` that called `add_test`, for example `<build>/tests`, not the source directory. Relative fixture paths resolve against it.
- Target names are global, so a test declared in `tests/CMakeLists.txt` can run an executable target defined in the top-level file.

**Assertions and `NDEBUG`**
- Under `NDEBUG`, `assert(expr)` does not evaluate `expr`. A side effect inside the assertion silently disappears in Release; a probe's counter stayed at 0.
- `<cassert>` is special: each inclusion redefines `assert` according to whether `NDEBUG` is defined *at that point*. `-DNDEBUG` on the command line is defined before the first line of every TU.

**Sanitizers**
- Compiling with `-fsanitize=address` but linking without it fails with `Undefined symbols … ___asan_init`. For executables, CMake also puts `CMAKE_CXX_FLAGS` on the link line.
- By default **UBSan prints a report and keeps going**. In a probe, a signed-overflow report was printed and the process exited with status 0. With `-fno-sanitize-recover=undefined`, the same program aborted (status 134).
- ASan's leak detection is not supported on macOS with Apple Clang: `ASAN_OPTIONS=detect_leaks=1` aborts with `detect_leaks is not supported on this platform`.

**Exit status and streams**
- The parent sees only the low 8 bits of the exit status. In a probe, `return 256;` showed `$?` as `0`, and `return -1;` showed `255`.
- An exception that escaped `main` printed `libc++abi: terminating due to uncaught exception …`, and the shell saw status 134 (128 + `SIGABRT`). No destructors ran in that probe. Whether the stack unwinds before `std::terminate` is implementation-defined.
- Writing to `std::cerr` flushes `std::cout` first, because `cerr` is tied to `cout`. With iostreams alone, a merged capture (`> out.txt 2>&1`) kept program order in a probe. Captured separately, the two streams have no relative order.

**Opening files**
- By default a failed `std::ifstream` open throws nothing: `is_open()` is false and `failbit` is set. The stream's `exceptions()` mask is empty until you change it.
- In probes, `errno` after a failed open was `ENOENT` (2) for a missing path and `EACCES` (13) for a file with mode `000`. The standard does not promise `errno` is set by stream operations; this is libc++/macOS behavior. A process running as root ignores permission bits.
- Opening a **directory** with `std::ifstream` on libc++/macOS **succeeded** (`is_open()` true). The first `std::getline` then failed with `eofbit` set and `badbit` clear, the same states an empty file produced.

**Headers**
- A `std::unique_ptr<T>` member whose `T` is only forward-declared compiles in the header, but every TU that *defines* the owner's destructor, a constructor, or a move operation must see `T`'s full definition (a constructor counts because it may have to destroy already-built members). An implicit special member, or one defaulted inside the class, is defined in every TU that uses it. In probes, libc++ reported `invalid application of 'sizeof' to an incomplete type` both for an implicit destructor and for an in-class `Owner() = default;` with the destructor defined out of line (EMCPP Item 22).

**From earlier modules** (`progress.md`)
- Module 4's checkpoint stayed open because passing builds did not cover every specified check. A green `ctest` proves only the tests that exist.
- An inequality check once stood in for verifying an exact value. Specific expected values make diagnostics actionable.
- Specific exception catches and explicit checks in tests were conventions you adopted in Module 4.

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — Target boundaries
1. List what the CLI and the tests both need. Where must that code live for both to use it without duplication? (Hint 1 §3–§4)
2. If the parser and session were separate library targets, what would that let you build or test on its own, and what would it cost in CMake and in headers?
3. While writing a test, you find the behavior you want to check exists only inside `main.cpp`. What would you have to move, and what would the moved code then depend on that it currently gets from the process?

#### Decision 2 — Public headers (explain item)
1. For each header you have, who includes it today: the CLI, the tests, or only the library's own `.cpp` files?
2. If you changed a private member or helper of the session, which TUs would recompile, and which of them actually needed to? (Hint 1 §2)
3. A test builds a session from in-memory substitutes. Which declarations must the test target be able to include for that, and which of those would a CLI author also need?

#### Decision 3 — Dependency direction (explain item)
1. Draw an arrow for every `#include` that crosses a target boundary and every `target_link_libraries` call. Which way does each arrow point? (Hint 1 §4)
2. If the capstone added a second front end next to this CLI, which code would you want to reuse unchanged, and what does that code currently know about?
3. Pick one library function the CLI calls. List everything it needs from outside its own arguments to run. What would a test have to arrange for each?

#### Decision 4 — Linking (explain item)
1. Your test executable calls a parser function whose `.cpp` file it never compiled. Trace which tool finds that function's definition, and at what step. (Hint 1 §1, §3)
2. After a build, what does your library's output contain? Inspect it with the tool that fits its kind (Tools), then say what the linker, or the loader, takes from it.
3. For a third target that links A, what changes between `target_link_libraries(A PUBLIC B)` and `target_link_libraries(A PRIVATE B)`, at compile time and at link time?

#### Decision 5 — The CLI's test seam
1. List each step `main` performs. Which steps contain logic that could be wrong, and which are only plumbing?
2. Which of those steps can a test reach today without starting a process? (Hint 1 §9)
3. To check "unavailable file → nonzero status and a diagnostic on stderr" without a subprocess, what would a test have to supply, and what would it have to observe?

#### Decision 6 — Exit-code and diagnostic contract
1. Who consumes your exit status (a shell script, CTest, the capstone's tests), and what does each need to tell apart?
2. A run rejects three lines, and then the source reports a failure on the fourth. Which status does your contract give, and could a reader of your documentation predict it without reading code?
3. List the ways your program can end other than by returning from `main` normally. For each, what status does the shell see (Hint 1 §8; Hint 2, Exit status), and where does it fall in your documented contract?

#### Decision 7 — Test checks and isolation (explain item)
1. In a Release build, trace each test check from the CMake flags through the preprocessor. Does it still run? (Hint 1 §11; Hint 2, CMake and Assertions)
2. Trace one failing check from the moment it fails to the result CTest prints. At each step, what carries the failure forward?
3. What could one test leave behind for another: files, working directory, environment? How would you demonstrate that a given test's result does not depend on which tests ran before it, or whether any ran at all?
4. If one case inside a single test executable crashes, what happens to the cases after it, and how does CTest report it? Compare this with registering each case as its own CTest entry.

#### Decision 8 — Build configurations
1. Which settings must differ between your debug, sanitizer, and release builds, and which must stay the same? (Hint 1 §6)
2. For each flag you add, which targets does it reach? Confirm with `cmake --build <dir> -v`.
3. You reconfigure an existing build directory and leave off a `-D` flag you used before. What does the build use, and how would someone following your instructions from a clean checkout get the same result? (Hint 2, CMake)

#### Decision 9 — CLI integration test mechanism
1. Which CLI behaviors can only a real process show: argument handling, file opening, the actual exit status, separation of the streams?
2. What does CTest check by default, and what can its properties not express alone? (Hint 1 §7; Hint 2, CTest)
3. You want a test that passes only when the process exits with one specific status from your contract *and* writes your expected diagnostic to stderr. For each property you might set, what would CTest check and what would it leave unchecked?

</details>

## Look up when you need it

| Question | Where |
|---|---|
| What does each target command and keyword do? | CMake docs: `cmake-buildsystem(7)`, "Transitive Usage Requirements"; `add_library`, `target_link_libraries`, `target_include_directories` |
| How do configure, build, and cache work? | CMake docs: `cmake(1)` (`-S`, `-B`, `-D`, `--fresh`); `CMAKE_BUILD_TYPE`; `CMAKE_<LANG>_FLAGS_<CONFIG>` |
| How do I set the standard without extensions? | CMake docs: `CMAKE_CXX_STANDARD`, `CMAKE_CXX_EXTENSIONS`, `target_compile_features` |
| How do presets work? | CMake docs: `cmake-presets(7)` |
| How do tests register and pass or fail? | CMake docs: `enable_testing`, `add_test`, `ctest(1)`; properties `WILL_FAIL`, `PASS_REGULAR_EXPRESSION`, `WORKING_DIRECTORY`, `FIXTURES_REQUIRED` |
| How do I get a target's file path in a test command? | CMake docs: `cmake-generator-expressions(7)`, `TARGET_FILE` |
| How do I run a process from a CMake script? | CMake docs: `execute_process`; `cmake(1)` "Run a Script" (`-P`) |
| A practical guide to modern CMake | Craig Scott, *Professional CMake: A Practical Guide*; "An Introduction to Modern CMake" (cliutils.gitlab.io/modern-cmake) |
| What are TUs, declarations, and linkage? | cppreference: "Translation phases", "Declarations", "Storage class specifiers" (linkage section) |
| How does `assert` interact with `NDEBUG`? | cppreference: `assert` |
| What do `std::exit`, `EXIT_SUCCESS`, and `std::terminate` do? | cppreference: `std::exit`, `EXIT_SUCCESS`, `std::terminate` |
| How do standard streams buffer and tie? | cppreference: `std::cerr`, `std::basic_ios::tie`, `std::ios_base::sync_with_stdio` |
| How does file opening report failure? | cppreference: `std::basic_ifstream` (`open`, `is_open`), `std::basic_ios::exceptions` |
| Why does `unique_ptr` to an incomplete type need care? | *Effective Modern C++* Item 22 |
| What are seams and how do I break dependencies for tests? | Michael Feathers, *Working Effectively with Legacy Code* (seams chapter) |
| How do I think about physical design and dependency layering? | John Lakos, *Large-Scale C++ Volume I: Process and Architecture* |
| What do the sanitizers catch, and how do their reports affect the exit status? | Clang docs: "AddressSanitizer", "UndefinedBehaviorSanitizer" (`-fno-sanitize-recover`) |
| How did earlier modules shape the parts you are packaging? | [Module 13 brief](../module-13-smart-pointer-api-design/BRIEF.md) (injection, ownership); [Module 12 brief](../module-12-error-handling/BRIEF.md) (result and error boundaries) |
| Where does this go next? | [Module 15 brief](../module-15-order-book-replay/BRIEF.md) and its [CLI and packaging](../module-15-order-book-replay/README.md#cli-and-packaging) contract (after this module) |
