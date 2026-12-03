# Learning playbook

The aim is to become a systems engineer who can independently choose an architecture, defend its guarantees, and revise it when evidence changes. Data-intensive systems put that judgment to work under demanding correctness, performance and reliability constraints. C++20 is the language for practicing it. Reconstructing a market-data feed is one concrete problem with lessons that transfer to Bloomberg, trading infrastructure and startup engineering.

The old modules made each assignment clear. Their fixed sequence also made progress feel slow, contributed to burnout, and left real engineering feeling like something to prepare for. This curriculum keeps the clear assignments and brings the engineering forward. Projects develop judgment, foundational reading broadens it, spaced review preserves it, and NeetCode topic blocks and contests develop interview skills. Tooling earns its place by making those activities easier to start or resume.

## Start studying

On the Mac, double-click [study.command](../../systems-practice/scripts/study.command). The daily agenda lists the activity, time budget and finish line. On an engineering day, the [current checkpoint](../progress.md#current-problem) and linked project contract supply the objective and acceptance criteria. For setup or a macOS Shortcut, see the [dashboard guide](../../systems-practice/README.md).

## How much to plan

| Horizon | What you can rely on |
|---|---|
| Long-term capabilities | A direction for growth, such as explaining a system’s behavior under load and choosing a defensible change. |
| Medium-term candidates | Engineering problems worth pursuing if a workload, observed limitation, or realistic failure makes them relevant. |
| Next two or three problems | Short candidate briefs with a motivation and observable result. The mentor can split, replace, or reorder them as evidence arrives. |
| Active challenge | A contract with requirements, manageable milestones and acceptance criteria. You own the technical decisions. |
| Next session | One observable objective in the checkpoint, small enough to start without a planning session. |

The mentor maintains these horizons at handoff. Future ideas stay provisional. A discovery can change the next problem, and unfinished work can be parked when its learning value falls. [Engineering roadmap](../curriculum.md#engineering-progression)

## How to work a problem

```mermaid
flowchart TD
    A[Read the contract and form your own hypothesis] --> B[Implement and test or measure]
    B --> C{Can you explain the result?}
    C -->|Still a gap| D[Study the mechanism or run a focused experiment]
    D --> E[Revise the explanation or implementation]
    E --> B
    C -->|Evidence supports it| F[Validate the guarantee and its limits]
    F --> G[Consider where the lesson transfers]
    G --> H[Select durable lessons for spaced review]
```

Judge progress by what you can now do independently. A small trace can settle a correctness question. A performance claim needs a workload and measurement. Use as much of the loop as the problem warrants. Reading also runs in parallel, introducing ideas you might never think to look up during implementation. [Foundational reading](../curriculum.md#foundational-reading)

## Weekly rhythm

| Day | Default study blocks in order |
|---|---|
| Monday | Algorithms · NeetCode 30 min, Foundations · due review 15 min |
| Tuesday | Engineering · project 90 min |
| Wednesday | Engineering · project 90 min |
| Thursday | Optional Foundations · 5–15 min of due review at lunch or another convenient daytime break. Evening free. |
| Friday | Algorithms · NeetCode 30 min, Foundations · due review 15 min |
| Saturday | Engineering · project 120 min in the morning, Algorithms · LeetCode contest 90 min at its published time |
| Sunday | Foundations · reading 120 min, Algorithms · mixed practice 30 min, both in the morning |

The recurring week gives **5 hours to Engineering, 2½ to Foundations and 3 to Algorithms**. The 10½ hours exclude Thursday. Engineering gets the longest uninterrupted blocks because independent design and investigation are the primary aim. Sunday reading builds systems breadth. Algorithms provides regular practice for an experienced problem solver. Short Monday and Friday sessions leave room for strength training. Keep discretionary weekend afternoons free.

The weekly template reserves time. The checkpoint supplies the next engineering and reading objectives. A test that narrows a failure is a productive engineering session. Save where to resume. Reading can span Sundays. Technical reading prompted by an engineering problem counts toward that engineering block. Use the conceptual review blocks for questions already due.

During NeetCode blocks, continue the first unfinished problem in the active roadmap topic. For Sunday mixed practice, revisit a contest problem you nearly solved, then one that exposed an important gap. Otherwise draw a LeetCode problem in a Zerotrac rating range you choose. You can switch between these activities or draw again. Spending the block investigating is sufficient.

On travel days or busy weeks, change, move or skip a single occurrence in the dashboard. Leave the next regular week intact. A promising session can run longer by choice. Missed time creates no makeup work.

## Where the work lives

| Workspace | Role |
|---|---|
| C++ repository and editor | Authoritative home for the problem contract, learner-owned design and code, review evidence and next objective. |
| Local terminal | Build, test, debug, profile, or repeat an experiment. |
| ChatGPT Instant | Talk through a mental model or get past a syntax snag. Paste the relevant snippet or error. |
| Codex in the C++ repo | Ask a senior engineering mentor for a question, a review against the contract, or a saved checkpoint. |
| Study dashboard | Choose a study rhythm, view today’s objective, and record practice or contest outcomes. Conceptual review uses the existing question bank. Solve assigned algorithms on LeetCode and participate on the official contest site. |
| Books and documentation | Follow one reading objective for breadth or investigate the mechanism behind a specific result. |

Going Bananas could eventually coordinate study time with other commitments. The learning workflow operates independently today.

## Ask for the help you need

When choosing a representation, reasoning about concurrency, or investigating a failure, try your prediction first. Ask for one question or hint when it would help. Ask directly for incidental details such as compiler flags, shell commands, or where to find a reference. Codex can supply routine build support and harnesses. You write the engineering solution unless you explicitly suspend that rule for a specific task.

| When | Something you can say to Codex |
|---|---|
| Session orientation | “I have 40 minutes. What’s my next objective, and what would count as done?” |
| Mentorship | “Here’s my prediction and the output I got. Ask me one question to help me investigate.” |
| Review | “Review this milestone against its acceptance criteria.” |
| Session closeout | “Wrap up. The first check passed, the second is still failing, and this is the command I ran.” |

At closeout, Codex saves meaningful evidence and one next action in [progress.md](../progress.md). Bring over any takeaway from Instant that matters. Park an open question with `/qa` or the challenge’s optional `questions.md`. A verified lesson can become a [retention question in a new scenario](../../systems-practice/AUTHORING.md#practice-from-engineering-work). A fresh conversation can resume from the same checkpoint, and the dashboard picks it up on sync.
