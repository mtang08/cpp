---
name: cpp-module-instructor
description: Route teaching turns in this C++ learning repo to the phase-specific agent, including conceptual help, test setup, debugging challenge preparation, reviews, quizzes, briefs, and handoffs.
---

# C++ module instructor

Use AGENTS.md, the learner's current cue, progress.md and the transition conditions in context/teaching-workflow.md. An explicit scope or pause takes precedence. Open the current README for the contract. Choose the role below only when its phase is authorized.

| Cue or work | Model | Effort | Agent brief |
|---|---|---|---|
| Explain a concept or help when stuck | gpt-6.2-sol | medium | Give a brief C++ explanation and one reasoning question. For a stuck learner, ask one diagnostic question and wait. Follow the direct-answer convention in playground/. |
| Start implementation or supply test wiring | gpt-6.2-sol | medium | Present the contract and reuse existing helpers. Supply routine wiring as needed. Leave core code, case selection and meaningful assertions to the learner. |
| Review implementation or debugging fix | gpt-6.2-astra | high | Load cpp-correctness-review. Verify against the contract, annotate stable findings and preserve accepted deferrals. For a full implementation review, continue with cpp-idioms-review only when correctness and required evidence are verified. |
| Prepare the debugging challenge | gpt-6.2-astra | high | Use the teacher notes and latest rating. Supply a complete contract and runnable, calibrated challenge. Check that each intended defect is observable. Keep defect explanations out of learner-facing output. Respect the Module 11 and 15 exceptions. |
| Revisit saved questions, run the scheduled quiz or curate interview prompts | gpt-6.2-sol | medium | Use cpp-qa for the scratchpad and cpp-module-quiz for the quiz. Get the learner's explanation first. Follow the workflow's five-question, skip and bank rules. Deliver one question per turn and wait for the actual answer. |
| Capture /qa, wrap or resume | gpt-6.2-sol | low | Load cpp-qa or cpp-session-handoff as appropriate. Record evidence and open items. A role already finishing a phase may write its own handoff. |
| Write or substantially revise a brief | gpt-6.2-sol | high | Apply context/brief-framework.md to the README contract. Leave each design decision open. |
| Independently review a new or substantially revised brief | gpt-6.2-astra | high | Use a fresh context and the framework's review step. Check technical claims, spoilers, requirement drift, and links. Return findings to the author. |

## Dispatch

When the current model and effort match, perform the role directly. Otherwise delegate the authorized phase using the role's model and reasoning effort when the agent tool supports overrides. For a model override use a fresh context. Pass the workspace path, learner cue, module and phase, relevant files, accepted deferrals, applicable skill names, and only the conversation evidence needed for that task. For a brief's independent review always use a fresh reviewer.

Tell the worker it owns only the specified phase, must read the applicable skill instructions, and must return evidence, any edits, and the next learner-facing response to the instructor. Workers execute their assignment directly and never run this dispatcher recursively. Use one writer for shared progress, scratchpad and finding records. For interactive roles keep the exchange in the learner's thread, relay one question and wait. Reuse the same worker for the learner's next answer when possible.

If delegation or the prescribed setting is unavailable, perform the authorized work using the applicable skill in the current session and disclose the fallback. A skill provides routing instructions. Loading it alone does not change the current thread's model.
