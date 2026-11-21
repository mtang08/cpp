# C++ interview question bank

These first prompts draw on the [Module 4 wrap-up](../progress.md#2026-11-21--module-4-wrap-up). They are newly phrased for future practice.

| ID | Topic | Interview prompt | What a sound answer covers |
|---|---|---|---|
| M04-Q01 | Const and move | Given a const buffer, can passing `std::move(buffer)` call a constructor taking `Buffer&&`? What if copying is deleted? | The cast preserves constness. A mutable rvalue reference cannot bind. With only the usual copy and move candidates, deleting the copy makes the call ill-formed. |
| M04-Q02 | Forwarding | In a deduced `T&&` parameter, what does `T` become for a mutable lvalue, and what does forwarding produce? | For an argument of type `U`, deduction gives `U&`. Reference collapsing and `std::forward<T>` preserve the lvalue. |
| M04-Q03 | Value categories | Inside `void consume(Buffer&& b)`, what category is the expression `b` when passed to another function? | The name is an lvalue expression. An explicit move can express that the callee may consume the buffer. |
| M04-Q04 | Return by value | In C++20, how can returning a move-only by-value parameter by name succeed? | A parameter is ineligible for NRVO. Implicit move in the return statement can select its move constructor. |
| M04-Q05 | Observer lifetime | A slot move-assigns into its existing buffer member. What can a saved const reference to that member observe? What about a saved pointer into its old allocation? | The reference still denotes the member and sees its new state. Releasing the old allocation invalidates pointers into it. |
