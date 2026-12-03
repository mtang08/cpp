## Initial questions
- How do I support primitives but also containers (strings, vectors)?
- How can I design it so that adding a supported type doesn't duplicate the whole formatter? Is there a way to check type of arg and use strategy pattern?
- How do I define the concept to constrain template param to be integral, non-char?


## Feedback
- Probably more useful/faster learning if the tests are written for me unless the module is specifically on testing in C++

## Stumbles

- S1 — 2026-11-23: The learner reported that `int` did not satisfy `CanFormat`. Asked which compiler note identified the rejected expression. The learner independently found that `format` was declared after `CanFormat` and reordered them. The snapshot places `format` first and includes `static_assert(CanFormat<int>)`.
