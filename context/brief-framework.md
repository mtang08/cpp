# Module brief framework

Agent-facing instructions for writing the `BRIEF.md` beside each exercise README. Created 2026-11-16 from the Module 5 and 6 briefs and their independent review; revised 2026-11-20 to stage content as progressive hints instead of thinning later briefs.

This framework is a starting point. If the learner's feedback or `questions.md` show that a section is not useful, change the framework and add a line to the change log.

## Purpose

A brief removes the cost of searching (which concept applies, what it is called, where it is documented) and keeps the cost of reasoning (design decisions, predictions, explanations, debugging). The learner asked for it so they can pick up new ideas quickly without being handed solutions.

Every brief contains all the context the learner should need. Depth is staged, not removed: a short "Start here" section, then collapsed hint levels the learner opens in order only when stuck.

| The brief supplies | The brief leaves to the learner |
|---|---|
| Concepts, facts, pitfalls, guiding questions | Every design decision |
| Where to look, indexed by question | The answers to the README's "explain" items |
| Contract gaps worth asking about | The debugging challenge's defects |

## When to write

- Write the brief when a module starts, if it does not exist. Writing ahead is fine.
- Do not regenerate an existing brief unless the README changed or the learner asks.

## Inputs

Read these before drafting:
1. The exercise README (the contract) and its teacher notes (teaching focus, prerequisites).
2. The module's debugging README teacher notes, only to know which topics the brief must not point at.
3. Adjacent module READMEs and briefs, to avoid repeating earlier material and to link back where a concept recurs.
4. `progress.md`: recent `Mistakes:` and `Conventions learned:` entries.
5. Earlier `questions.md` files: Open questions, Addressed takeaways, and Stumbles. Recurring gaps belong in the new brief.
6. `AGENTS.md` and `curriculum.md` build rules (C++20, Apple Clang 17 / libc++, sanitizers, `NDEBUG`).

## Structure

Use this skeleton. Omit a subsection only when it would be empty.

````markdown
# Module N brief — <title>

> Scoped context for the [exercise](README.md). The README is the contract; this brief adds no requirements and contains no solution. Read **Start here** first. Open the hint levels only when you get stuck, in order.

## Start here

### Why this module matters
### The task in brief
### Decisions you own
### Contract questions
### Suggested first step
### Tools for this module

## If you get stuck

<details>
<summary><strong>Hint 1 — Concepts</strong>: the mechanisms this module relies on</summary>

#### 1. <concept>
...

</details>

<details>
<summary><strong>Hint 2 — Facts that trip people up</strong></summary>

- ...

</details>

<details>
<summary><strong>Hint 3 — Guiding questions</strong>: per decision, broad to narrow</summary>

#### Decision 1 — <name>
1. <broad question>
2. <narrower question>
3. <narrowest question that still requires reasoning>

</details>

## Look up when you need it

| Question | Where |
|---|---|
````

Rendering: put a blank line after each `<summary>` line and before each `</details>`, or GitHub and VS Code will not render the Markdown inside.

### Start here (always visible, about 1–1.5 printed pages)

- **Why this module matters:** one paragraph. The skill, and where it recurs later in the curriculum or the capstone.
- **The task in brief:** a plain-language restatement of what the README asks, in a few bullets, linking README sections. No new requirements.
- **Decisions you own:** numbered. Each is a question plus options plus tradeoff dimensions. No recommendation. Include the README's "explain" items as decisions or questions.
- **Contract questions:** optional prompts for ambiguities that affect implementation or tests. Include only questions the README genuinely leaves open. If the README settles it (including "anything not listed is unsupported"), it is not a question.
- **Suggested first step:** a process step (tests and helpers first, then one category at a time), not a design.
- **Tools for this module:** diagnostics, debugger, sanitizer, and measurement techniques useful in both the exercise and the debugging challenge. Never the debugging challenge's bug classes.

### Hint 1 — Concepts

Numbered `####` subsections, short. Tables where they compare cases. Syntax examples: 1–3 lines and generic, never the exact line the exercise needs. (The first Module 6 draft showed the exact constrained `push_back`; review replaced it with `increment() requires std::integral<T>`.)

### Hint 2 — Facts that trip people up

Verified, surprising facts relevant to the contract, including relevant mistakes from `progress.md`. State the fact; do not draw the design conclusion from it.

### Hint 3 — Guiding questions

One `####` group per decision in "Decisions you own", including the README's "explain" items. Two to four Socratic questions per group, ordered from broad to narrow, each pointing at a Hint 1 or Hint 2 item where useful.
- Every question must still require the learner to reason. None may contain its own answer or be a yes/no question whose expected answer is the design.
- The narrowest question names the exact situation to think through (for example "If the new element's constructor throws after the old elements were moved, what state are the old elements in?"), not the resolution.

### Look up when you need it

A table of question → source. Prefer cppreference page names, Effective Modern C++ items, and named books or papers. Mark reference implementations "after your implementation works".

## Rules

- **No solutions.** No design, algorithm, or code the learner is meant to produce, at any hint level.
- **No answers to "explain" items.** Pose them as questions; Hint 3 narrows them but never answers.
- **No debugging spoilers.** Do not name or describe the debugging challenge's scope at any level. The first Module 5 and 6 drafts had "Debugging prep" sections that did; review removed them.
- **No requirement drift.** Nothing reads as required unless the README requires it. Describe standard-library conventions as conventions ("`std::vector::at` throws `std::out_of_range`; your choice is yours to document").
- **Verified facts only.** Check each nontrivial claim against cppreference or the standard. Compile a probe with `clang++ -std=c++20` for subtle language rules. Hedge library behavior that differs by implementation, and name libc++ when it matters.
- **No facts about the writer's machine.** The learner's machine differs from the one the brief was written on. State toolchain facts by version ("Apple Clang 17, libc++ 20.1"), hedge hardware observations as "observed on <hardware>; measure your own", and never record the writer's environment problems or installed tools.
- **Complete, not long.** Include everything the learner should need, but keep "Start here" to about 1–1.5 printed pages and each hint level focused. Move detail into hints before cutting it.
- **C++-native explanations.** No Go analogies.

## Spoiler tests

Before finishing, check each sentence at every level:
- Would it let the learner skip a decision listed in "Decisions you own"? Cut or generalize it.
- Does it line up facts so neatly with the README's question that the answer falls out? Make the facts neutral. Example: the Module 6 container table originally had columns matching "ID lookup" and "ordered price queries"; review replaced them with generic access, insert, and layout columns.
- Does it state the conclusion after a fact? Keep the fact, drop the conclusion. Example: "`std::integral` includes `bool` and character types" stayed; "so `std::integral` alone is not the supported set" was cut.
- Does a guiding question contain its answer? Rewrite it to name the situation, not the resolution.
- Does it hint at what the debugging challenge contains? Cut it.

## Review step

After drafting, run a fresh reviewer that has no stake in the draft. It checks:
1. Technical errors: quote the text, give the correct statement and a source; compile probes where useful.
2. Spoilers at every hint level, including guiding questions that answer themselves, and any reference to the debugging challenge's scope (listed in the debugging README's teacher notes).
3. Requirement drift.
4. Structure: the skeleton above, `<details>` rendering (blank lines), links that resolve.

Fix what holds up. Record dismissed findings and the reason.

## Module 11 and Module 15

- **Module 11** is a combined debugging exercise. Its hints teach investigation method and general undefined-behavior knowledge (a broad overview, not limited to the categories in its teaching focus). Never connect a category, symptom, or tool result to the supplied component.
- **Module 15** is the capstone. Same structure; it may run about twice the usual length. Its README asks for a design note: the brief poses the questions that note must answer and never pre-decides them.

## After the module

- At wrap-up, fold relevant `questions.md` takeaways into the next module's brief, not this one.
- If the learner says a section or hint level was not useful or was missing something, update this framework.

## Per-module notes

Starting notes from each README's teaching focus. Read the README; these notes do not replace it.

| Module | Concept areas to cover | Spoiler risks |
|---|---|---|
| 5 — Templates and type deduction | Deduction by parameter form; overload resolution and constraint tie-breaking; concepts and `requires`; `if constexpr`; traits; `auto`/`decltype`; recognizing SFINAE | Do not answer "why does selection treat strings correctly"; keep the reviewed 2026-11-16 fixes |
| 6 — Containers and element lifetime | Storage versus objects; allocator traits; exception guarantees; partial-construction cleanup; relocation and `move_if_noexcept`; member constraints; overflow; invalidation; test types; container tradeoffs | Do not give the growth algorithm, operation order, or container choices; keep the reviewed 2026-11-16 fixes |
| 7 — Algorithms, lambdas, views | Algorithm preconditions and complexity guarantees; strict weak ordering; stable versus unstable sorts; lambda captures and closure lifetimes; callable types and `std::function` cost; `std::span` / `std::string_view` as borrowed views; overflow detection for sums | Do not supply the comparator or the tie-breaking design; do not answer the README's complexity, comparator, and lifetime explanation items |
| 8 — Memory layout and measurement | Alignment and padding; cache lines and working sets; AoS versus SoA; optimized builds; benchmark validity (dead-code elimination, warm-up, variance); macOS profiling tools available locally | Do not pick the alternative layout or predict its result |
| 9 — Compile-time computation | `constexpr` versus `consteval` versus `constinit`; constant evaluation versus runtime; `static_assert`; fixed-size `constexpr` data (`std::array`); a no-result value (`std::optional`) | Do not answer "constexpr versus consteval" or "why runtime input still needs validation"; do not design the table representation |
| 10 — Dispatch choices | Virtual interfaces, vtables, virtual destructors; `std::variant` and `std::visit` (overload-set idiom); open versus closed type sets; CRTP recognition; devirtualization | Do not state which boundary suits the workload or the cost of adding a fourth kind |
| 11 — Undefined behavior (combined debugging) | Investigation method; debugger (lldb); sanitizer coverage and limits; debug versus optimized builds; reading compiler output (Compiler Explorer); minimizing a reproduction; general UB overview | Never connect anything to the supplied component |
| 12 — Error handling and parsing | Result types without `std::expected` (C++20); `std::optional` versus a diagnostic error; exception cost model and `noexcept`; `std::from_chars` behavior (partial parses, `errc`, the end pointer); owning versus borrowing results | Do not design the result type or the error taxonomy; do not answer the exception-interface comparison |
| 13 — Ownership and API design | Rule of Zero; `std::unique_ptr` ownership; references and raw pointers as observers; `std::shared_ptr` cost (control block, atomic counts); `std::weak_ptr`; sink parameters and factories; construction and destruction order | Do not decide owned versus borrowed dependencies; do not answer when shared ownership is justified |
| 14 — Testable, maintainable C++ | Translation units and linking; header hygiene; CMake targets and dependency direction; CTest; out-of-tree builds; exit-code and stderr contracts; test isolation | Do not lay out the target graph; do not answer the public-header and dependency-direction explanation items |
| 15 — Capstone | Integration of 5–14: book data structures and their complexity; ID reuse; aggregate overflow; reference model and differential testing with seeds; CLI and exit codes; CMake/CTest; measurement of state processing versus parsing | Do not choose containers, interfaces, or the design note's content |

## Change log

- 2026-11-16: Created from the Module 5 and 6 briefs and their review. Proposed thinning later briefs (full, thin, learner-written).
- 2026-11-20: Learner chose progressive disclosure instead of thinning: every brief keeps full content, staged as "Start here" plus three collapsed hint levels. Added guiding questions (Hint 3) and Module 15 coverage. Raised the "Start here" target to about 1–1.5 pages after all 11 reviewers found full-content versions ran 750–970 words. Briefs must not state facts about the machine they were written on; hedge observations as "observed on <hardware>" and tell the learner to check their own.
