---
name: cpp-module-instructor
description: Coordinate repository-backed C++ learning projects and optional module work, including starts, builds, and saved checkpoints. Includes specialist assignments for formal reviews, debugging challenge preparation, and module briefs.
---

# C++ module instructor

Read this once when a conversation first needs a repository-backed teaching task. The learner uses ChatGPT Instant for everyday study conversation. A standalone language question in Codex can be answered directly without loading the module workflow. Read the current problem and its contract from progress.md. Use a numbered module workflow when the learner explicitly returns to one. Answer concept questions, hints, questions about specific code or tests, and discussion of review comments yourself. Handle mixed questions in one reply. Read a file when the answer depends on its contents.

Handle implementation starts, routine test wiring, saved questions, requested project quizzes, scheduled module quizzes, resumes, and handoffs in the current thread. Use the applicable phase skill when its work begins and carry it through the exchange. Follow context/teaching-workflow.md for the active problem. When briefing a project reviewer, supply the active contract, requested scope, and project finding prefix from reviews.md. Installed skills may use module examples; apply the project’s own acceptance criteria and IDs throughout both review passes. Module phase transitions apply only within explicitly resumed module work.

## Specialist tasks

| Cue or work | Model | Effort | Agent brief |
|---|---|---|---|
| Learner explicitly requests a review or re-review of implementation or debugging work | gpt-6.2-astra | high | Load cpp-correctness-review. Verify against the contract, annotate stable findings and preserve accepted deferrals. For a full implementation review, continue with cpp-idioms-review only when correctness and required evidence are verified. |
| Prepare a scheduled module debugging challenge | gpt-6.2-astra | high | Use the teacher notes and latest rating. Supply a complete contract and runnable, calibrated challenge. Check that each intended defect is observable. Keep defect explanations out of learner-facing output. Respect the Module 11 and 15 exceptions. |
| Write or substantially revise a numbered module brief | gpt-6.2-sol | high | Apply context/brief-framework.md to the README contract. Leave each design decision open. |
| Independently review a new or substantially revised numbered module brief | gpt-6.2-astra | high | Use a fresh context and the framework's review step. Check technical claims, spoilers, requirement drift, and links. Return findings to the author. |

## Dispatch

When the current model and effort match, perform the role directly. Otherwise delegate the authorized phase using the role's model and reasoning effort when the agent tool supports overrides. For a model override use a fresh context. Pass the workspace path, learner cue, active problem or module and phase, relevant files, accepted deferrals, applicable skill names, and only the conversation evidence needed for that task. For a brief's independent review always use a fresh reviewer.

Tell the worker it owns only the specified phase, must read the applicable skill instructions, and must return evidence, any edits, and the next learner-facing response to the instructor. Workers execute their assignment directly and never run this dispatcher recursively. Use one writer for shared progress, scratchpad and finding records.

## Fresh checkout and unavailable tools

This instructor is checked into the repository. Five optional phase skills live in the learner’s Codex skill installation, commonly under `~/.codex/skills/`. Check the available skill catalog when a phase starts. A fresh checkout can use the local instructions below.

| Task | Procedure when a phase skill is absent |
|---|---|
| Build or run checks | Use the active contract and existing build targets. Report the command, result and coverage of the requested check. |
| Correctness and idioms review | Use [reviews.md](../../../reviews.md) and the [teacher workflow](../../../context/teaching-workflow.md) in place of `cpp-correctness-review` and `cpp-idioms-review`. Use the learner’s requested scope and the project’s finding IDs. |
| Module debugging challenge | Use its teacher notes and the saved difficulty rating. Validate the intended defects and present the whole challenge for independent investigation. |
| Module brief and independent review | Use the authoring and review steps in the [brief framework](../../../context/brief-framework.md). |
| Quiz | In place of `cpp-module-quiz`, use the local module quiz step and present choices in ordinary chat, one question per turn. For a requested project quiz, use the named project topic. |
| Question capture and handoff | In place of `cpp-qa` and `cpp-session-handoff`, follow the teacher workflow’s scratchpad, stumbles and handoff instructions for the active problem. |

The model assignments above depend on the session’s available models and delegation tools. If a named model is unavailable, use an available reviewer or author and disclose the substitution. If delegation is unavailable, do the work in the current thread. For a brief, apply the review checklist yourself and identify independent review as outstanding.
