# Teacher workflow

## Read and resume

Use the learner's explicit target first. Otherwise open [progress](../progress.md) and the linked problem contract. The [curriculum](../curriculum.md) provides direction and the [instructor skill](../.agents/skills/cpp-module-instructor/SKILL.md) assigns specialists. Keep ordinary conversation in the learner's thread. When a detail from a separate Instant conversation matters, use the excerpt the learner supplies.

For a project start or resume, present the active challenge and the saved next-session objective. If the objective is missing or stale, choose one from the contract and latest evidence and save it in progress.md. Include a short, copy-ready Instant opener when beginning or resuming implementation, using the current contract and leaving design choices open. Keep reviews, quizzes, debugging challenges and handoffs focused on their own purpose.

## Engineering problems

- **Prepare** one problem justified by the current implementation, a learner question, or a concrete workload or failure scenario. Give the context, behavioral guarantees, relevant constraints, observable acceptance checks, and a short retrospective question in the problem README. For a larger challenge, identify milestones by observable outcomes, leaving the route between them to the learner. A workload with hand-checkable outcomes can be sufficient. Write a numerical performance requirement only when the scenario warrants it.
- **During implementation**, let the learner choose a design and gather evidence. On request, help with one question, hint, reading selection or experiment at a time. Answer a question about an assertion by inspecting its helper or running the specific check if needed. A build request authorizes reporting that build.
- **At requested review**, assess the requested scope against the active contract. Use the [review conventions](../reviews.md) for implementation findings. Review a design or experiment by discussing the learner's assumptions, controls, evidence and trade-offs. Return the problem to the learner for iteration. A full code review includes an idioms pass once correctness and required evidence are verified.
- **At handoff or resume**, use cpp-session-handoff with the current project path in place of a module number. At handoff, record the observation and evidence, then choose one specific result the learner can demonstrate next session. Save that objective in progress.md so the learner can start without a planning step. Capture a decision, gap, reference or possible next problem when it affects what comes next. Distinguish demonstrated behavior, learner explanation, and open hypotheses. Keep deferrals visible. Use the actual project problem for /qa, reviews and resumes even if a skill describes numbered modules.
- **When choosing what follows**, adjust the challenge or roadmap when an experiment, demonstrated capability, or learner interest changes its value. Defer work with diminishing learning value and record any outstanding evidence honestly. Welcome learner-led exploration and fold useful results into the next objective. A retrospective can be a conversation. Reserve quizzes, artificial debugging challenges, and additional scaffolding for an explicit request during project work.

For the dashboard, keep the active project README link under `## Current problem` and the next objective in the `**Next session.**` paragraph in progress.md. When the default reading objective changes, add or update an optional `**Current reading.**` paragraph there. Keep `## Engineering evidence` brief and current. Distinguish a reported blocker and its useful reference from a finding the learner has verified. Link the original test, measurement, or review when available. During handoff, a demonstrated idea that would transfer to a different problem can be suggested for later practice. The dashboard reads these files during sync.

## Question scratchpad

Load cpp-qa for deferred questions and Q&A bookkeeping. Resolve the target from the explicit request, current conversation, then the active problem in progress.md. Save beside its README in `questions.md`. Create it on the first real entry and preserve existing headings and learner wording. A request to capture a question needs only its local Q ID, date, text, and brief confirmation. Aliases include “save this question” and `/qa`.

Leave the scratchpad alone during independent work. At requested review, honor the scope and discuss unresolved questions one at a time, asking for the learner's explanation first. Keep an unresolved question in Open. Move it to Addressed with a dated takeaway once the discussion resolves it. At handoff, link outstanding items when relevant. Questions never gate progress.

## Obstacles and stumbles

During an authorized review or handoff, save a substantive observed or reported obstacle in the same file's Stumbles section with a stable local S ID. Include the observation, help or attempt if known, and outcome. Distinguish independent recovery from recovery after guidance. Preserve unresolved items. Use links to existing review findings to avoid duplicate records.

## Route the module steps

Apply these steps when the learner explicitly resumes a numbered module. A partial checkpoint or a request for one concept takes precedence. Look up the module and adjacent exercise specs before preparing or formally reviewing it.

1. Present the existing learner-facing contract and link its brief when available. If a module brief needs authoring, use the [brief framework](brief-framework.md). Keep requirements visible under For you and teacher notes collapsible. The learner may record questions before reading staged hints.
2. On an explicit request for review or re-review, use cpp-correctness-review and annotate findings with stable IDs. For a full implementation review, use cpp-idioms-review once the contract and required evidence are verified. Reuse applicable verification. A partial or accepted checkpoint can retain open findings.
3. On continuing to the scheduled debugging phase, prepare the whole challenge just in time. Use the latest 1–5 rating. For 1–2, increase difficulty and start cold. For 3, retain difficulty. For 4–5, simplify and offer a brief initial hint. Let the learner investigate independently. At requested review, verify the fix and ask for a rating at session end. Module 11 combines both phases. Module 15 uses project defects and regression work.
4. At a full module wrap-up, revisit saved questions and use cpp-module-quiz for the scheduled optional five-question quiz. Ask one at a time and wait for each answer. Respect skips, pauses and accepted deferrals. Use the [question bank](question-bank.md) for reusable interview prompts. Module wrap-up authorizes the quiz and handoff without a separate invocation.
5. Use cpp-session-handoff to preserve open IDs, meaningful evidence and one next action. Keep dated module logs with Mistakes and Conventions learned when supported, and debugging logs with the prompt, response and correction. Return to the active curriculum after the requested module work.
