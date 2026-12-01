# Code review checkpoints

Review the requested implementation against its current problem contract and the evidence recorded in progress.md. For an explicitly resumed module, consult the current and adjacent module specs. A checkpoint can review incomplete work without declaring the module complete. Identify the violated guarantee and observable consequence. Leave project fixes to the learner.

At requested review, also read `questions.md` beside the challenge README if present. After reporting findings, address unresolved questions one at a time using the [question workflow](context/teaching-workflow.md#question-scratchpad). Honor code-only review requests; keep learning questions separate from the finding ledger.

## Inline finding format

Place each finding immediately above the relevant code, using one comment line:

```cpp
// YYYY-MM-DD codex: [M04-001] [open] [bug] Trigger, violated requirement or invariant, and consequence.
```

- Date: date first identified, retained through later reviews.
- ID: use `REPLAY-001`, `REPLAY-002`, etc. across the replay project. Numbered modules retain `MNN-NNN`, unique across their exercise and debugging files. Preserve IDs through moves and re-reviews.
- Status: `open`, `resolved`, or `dismissed`.
- Kind: `bug` for incorrect behavior or compilation; `test-gap` for missing verification; `design` for an actionable API/maintainability concern. Do not label unfinished acceptance evidence as a proven runtime bug.
- Description: state the concrete problem and impact, without solution code. Keep distinct causes in separate findings; reference an existing ID rather than duplicating it at each affected call site.

Comments are the canonical finding records. A report can scan source files for this prefix and extract date, ID, status, kind, description, file, and current line number. IDs remain stable when code moves. Do not generate a linter or additional tooling unless requested.

## Review and resolution

Run checks appropriate to the implemented portion. Report what they actually exercise: an empty harness passing sanitizers is not evidence of ownership correctness. Independent temporary probes may substantiate a finding without changing learner code. Keep findings within the active contract.

The learner fixes code and adds meaningful regression checks. On requested re-review, confirm the relevant behavior before changing a finding to `resolved`. Retain its original date and ID; append `Verified YYYY-MM-DD: <evidence>.` to the comment. Move the comment to the corrected code if necessary. Use `dismissed` with a dated reason when a finding is shown to be invalid. Keep retained records factual so future spaced review can distinguish historical issues from active ones.

Log checkpoint state and notable verification concisely in `progress.md`. Record mistakes separately from conventions actually demonstrated or learned. Stop at a requested partial checkpoint. A full review follows [the teacher workflow](context/teaching-workflow.md): run the idioms pass once correctness and acceptance evidence are verified, without requiring another skill invocation. Preserve explicit deferrals and avoid repetitive testing. Quizzes follow the scheduled workflow only for numbered modules.
