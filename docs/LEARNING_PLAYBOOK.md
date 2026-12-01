# Learning playbook

The goal is to design, implement, evaluate, and evolve data-intensive systems independently. A C++20 market-data project gives you concrete questions about correctness, performance under load, and reliability across partial failures. Those skills transfer to distributed systems at Bloomberg, trading infrastructure, and services you might build at a startup. The [roadmap](../curriculum.md) gives the longer view. The [current checkpoint](../progress.md#current-problem) tells you where to start today.

## Start studying

On the Mac, double-click [study.command](../../systems-practice/scripts/study.command). The [dashboard guide](../../systems-practice/README.md) covers setup and the macOS Shortcut. In the study desk, read the next-session objective and open the challenge requirements when you need the exact acceptance criteria. If the dashboard is unavailable, open the checkpoint and follow its link to the same contract.

| Workspace | What to use it for |
|---|---|
| C++ editor | Choose an interface, implement it, and write the checks that tell you whether it works. |
| Local terminal | Build, run tests and sanitizers, inspect a failure, profile a workload, or repeat an experiment. |
| ChatGPT Instant | Talk through a mental model, ask a quick factual question, or get past a syntax snag. Paste the relevant snippet or error. |
| Codex in the C++ repo | Ask a senior engineering mentor about a trade-off, request a review against the contract, or save a checkpoint. |
| Study dashboard | See the objective, requirements, reading, and recent evidence. Open Practice for a short spaced review. |
| Books and documentation | Follow one foundational reading objective alongside engineering. Look up the specific mechanism when a project question warrants it. |

Across a typical 6–8 hour week, aim for roughly 60% engineering, 25% foundations and 15% algorithms or interview practice. Adjust to your energy and workload. In an engineering session, start with the saved objective, try an approach, and check what happened. Follow a useful question into a short reading or experiment, then return to the code. On a short day, reproducing one surprising result can give the next session a clear starting point.

## Use AI during a session

If you’re weighing two representations, predicting behavior under concurrent access, or deciding what a performance measurement establishes, make a prediction and try it. Ask for one question or hint when it would help. For incidental friction such as a compiler flag, shell command, or documentation lookup, ask for the answer directly. Codex can help with harnesses and build setup when those are outside the learning target. You write the engineering solution unless you explicitly suspend that rule for a specific task.

| When | Something you can say to Codex |
|---|---|
| Session orientation | “I have 40 minutes. What’s my next objective, and what would count as done?” |
| Mentorship | “Here’s my prediction and the output I got. Ask me one question to help me investigate.” |
| Review | “Review this milestone against its acceptance criteria.” Name a smaller scope for a partial review. |
| Session closeout | “Wrap up. The first check passed, the second is still failing, and this is the command I ran.” |

At closeout, Codex saves the result and one observable next action in [progress.md](../progress.md). Bring over any takeaway from Instant that matters. Use the challenge’s optional `questions.md` or say `/qa` to park a question. If a verified lesson would help you reason about a different system, it can become a candidate for [spaced review](../../systems-practice/AUTHORING.md#practice-from-engineering-work). Your next session, including a fresh Codex conversation, can resume from the checkpoint. The dashboard picks it up on its next sync.
