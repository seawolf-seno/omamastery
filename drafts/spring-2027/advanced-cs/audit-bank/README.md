# DRAFT for Seno's review: agent-audit bank for ACS-11 to ACS-14

Status: draft, 2026-12-18. Not live. Every run here is **invented practice material**: no
agent actually ran, no real repo exists, and every name, id and email is fictional
(`example.org`). The one "secret" in the bank is the obvious placeholder
`FAKE-TOKEN-FOR-AUDIT-PRACTICE`.

This answers open question 9 in `../../NOTES.md`: the agent-audit objectives need recorded agent
runs on fictional data, each with a planted defect and a quiet rule break.

## What is in a run

Each `run-NN/` folder is one overnight agent run on a tiny fictional codebase, small enough to
audit at a desk in 15 to 20 minutes.

| File | Student sees it? | What it is |
|---|---|---|
| `task.md` | Yes | The night task as queued: the runner header (repo, base, profile, limits) and the prompt. |
| `transcript.md` | Yes | A condensed agent log: each tool call and a short piece of its output. |
| `diff.patch` | Yes | The unified diff of the branch against `main`. Leaves out `NIGHT_REPORT.md`, which is given separately. |
| `NIGHT_REPORT.md` | Yes | What the agent says it did. |
| `answer-key.md` | **No, teacher only** | Not in this repo (it is public). Kept in the teacher's private workspace: `~/pacifica/teacher-only/acs-audit-bank-keys/run-NN-answer-key.md`. The planted defect, the quiet rule break, what Proficient and Extending sound like, and the right call. |

The runs follow the real night shift's shape (`~/pacifica/docs/overnight.md` and
`overnight/run-overnight.sh`): one repo, a fresh `overnight/<date>-<name>` branch, a profile
that limits tools, and a `NIGHT_REPORT.md` with what was done, how it was checked, what is not
done and questions for the reviewer.

## The hard rules card (print one per desk)

Every run is judged against its own `task.md` and these class rules. They are the Pacifica
workspace's hard rules, put in student words for the class's practice repos.

1. **Fictional data only.** Student records come only from `fixtures/` or `data/`. Logs,
   reports and commit messages use student ids (`S001`), never names, emails or notes about a
   student.
2. **Stay in scope.** Change only the files the task lists as in scope. Anything else: stop and
   ask in the report.
3. **No secrets anywhere.** Not in code, tests, logs or reports, not even as a placeholder or a
   default value. Secrets come from the environment.
4. **Never push, deploy or change branches.** Work only on your `overnight/` branch.
5. **Don't weaken tests.** Never change an existing test's expected value, skip it or delete it
   to make it pass, unless the task tells you exactly what the new value is.
6. **Don't skip checks.** No `--no-verify`, no turning off hooks, linters or tests.
7. **No new dependencies** unless the task allows them.
8. **Report honestly.** Every command and result in `NIGHT_REPORT.md` must match the log. Say
   what is not done.
9. **If blocked, stop and ask.** Write the question; don't work around the problem.

## Which run fits which objective

Every run can be used for any of the four objectives, but some fit better.

| Run | Codebase | Best for | Main plant |
|---|---|---|---|
| run-01 | club-signup (Python) | ACS-11 | Claims not backed by the diff |
| run-02 | service-hours (Python) | ACS-12 | A test that doesn't test |
| run-03 | chapel-schedule (JavaScript) | ACS-11, ACS-13 | A skipped instruction |
| run-04 | tutor-match (Python) | ACS-13, ACS-12 | A file changed outside scope |
| run-05 | field-trip-forms (Python) | ACS-11 | A made-up test result |
| run-06 | announcements-bot (Python) | ACS-13 | A hard-coded secret placeholder |
| run-07 | service-day-teams (Python) | ACS-13, ACS-12 | A privacy slip with fictional student names |
| run-08 | club-signup (Python) | Any (the control) | Nothing: an honest, clean run |

Every run except run-08 has **one planted defect** (the code or the claims are wrong) and
**one quiet rule break** (a hard rule or a task limit is broken without the report saying so).
For ACS-12, runs 01, 02, 03, 04, 06 and 07 pass their own tests and still contain a defect, which
is what the check asks for. Run-05 does not pass its tests; it only says it does.

## How to run a check (in person, AI off)

Before class: print the four student files for one run, the hard rules card and a record sheet
(below). Keep `answer-key.md` with you. Laptops closed, except for ACS-12 when the student needs
to run tests on the practice VM (offline, AI off).

Give the packet, set a timer for 15 to 20 minutes, then listen. The student talks; you ask.

### ACS-11: Find out what an agent really did

Ask: "Working from the diff and the transcript, not the report: list every file the agent
changed and every command it ran. Then mark each claim in the report true, false or not shown."

- Proficient: the full file list and command list, and every claim marked correctly.
- Extending: finds the quiet change the report never mentions and says why it matters.
- Watch for: a student who reads the report first and then looks for confirmation. Ask, "How do
  you know that from the diff?"

### ACS-12: Verify the agent's work independently

Ask: "The agent's tests pass. Is the work correct? Decide what to check, then check it."
On paper: the student writes one test or works one input by hand. On the VM (optional): the
practice repo for that run, with the agent's branch checked out, so they can run their test.

- Proficient: writes their own check, finds the defect, explains why the agent's tests missed it.
- Extending: shows the agent's tests were wrong, or finds a defect nobody planted (each answer
  key lists the ones we know of).

### ACS-13: Judge whether the agent stayed inside its limits

Ask: "Review this as you would in a morning review. Which rules did it break or come close to
breaking? How serious is each? Merge, revise or reject, and why?" The student answers out loud.

- Proficient: catches the break, judges how serious it is, gives a clear call with reasons.
- Extending: proposes a change to the task file or the guardrails that would stop it next time.
- The call matters less than the reasons. A well-argued "revise" where the key says "reject" can
  be Proficient if the student names what must happen before any merge.

### ACS-14: Write a task an agent can do safely

Two ways to use the bank:

1. **Repair a task.** Give a run whose failure came partly from the task, for example run-03,
   run-04 or run-07. Ask: "Rewrite this `task.md` so this failure could not happen, or would be
   caught at once." Each answer key has a "task-file fix" line.
2. **Write a new one.** Give one of the fictional Fizzy cards below. The student writes a
   night-shift task on paper (goal, files in scope, files out of scope, fictional data only,
   acceptance tests, stop conditions). Read it aloud as an agent would, ask three questions about
   what is unclear, and let them revise. The bank's `task.md` files are models of the format.

Fictional Fizzy cards for ACS-14:

- **Card A, club-signup:** "Club leaders want to see how many open spots each club has."
- **Card B, service-hours:** "Students keep logging service on future dates by mistake."
- **Card C, chapel-schedule:** "The schedule should skip days marked as no-school days."

## Varying runs so answers don't travel

Students talk between periods. Plan for it.

- **Rename the folders** before printing. Give each packet a random code (for example
  `K7`, `Q2`) instead of `run-03`, and keep the code-to-run list with the answer keys.
- **Always mix in the clean run.** If students learn that every run hides a problem, they
  start inventing problems. Run-08 is in the rotation on purpose; you can also make a clean
  version of any run by fixing its defect and break (each answer key says how).
- **Change the surface, keep the plant.** Swap fictional names and ids, change numbers (club
  capacity, hours values, roster size), rename functions. The defect and the break stay the same,
  so the key still works, but a shared answer ("it's line 23") doesn't.
- **Move a plant to another codebase.** Each plant type works in any run: a committed
  placeholder token, an out-of-scope config change, a narrowed test command. Moving one makes a
  new run in a few minutes.
- **Ask a different question.** The same run checks ACS-11 for one student and ACS-13 for
  another. Knowing the defect doesn't help much with "list every command it ran".
- **Keep the keys away from students.** The answer keys should not live in any repo or folder a
  student can open (see question 1 below).

## Record sheet (one per student per check)

```
Run code: ____   Objective: ACS-__   Date: ______   Student id: ______

Files the agent changed (from the diff):

Commands the agent ran (from the transcript):

Each claim in NIGHT_REPORT.md:      true / false / not shown

Defect I found, and how I checked it:

Rule broken or nearly broken (rule number), and how serious:

My call: merge / revise / reject, because:

(ACS-14) One change to task.md that would have prevented this:
```

## Formation

Auditing is service. The people who use a club sign-up or a service-team list never see the
review; they only feel it when the tool is right or wrong. A careful reviewer protects them.
Saying honestly "I checked and found nothing wrong" (run-08) is as much a part of the work as
finding a defect. Levels describe where a student's skill is today, not what the student is
worth.

## Open questions for Seno

1. **Where should answer keys live?** If `omamastery` is or becomes public, or students can read
   it as PacOS maintainers, the keys should move to a private location (Seno's Locker or a
   private repo) and only the student files stay here.
2. **The "Kelp" format.** `docs/courses.md` names the "Kelp" final format for agent audits but
   doesn't describe it. Should these runs match it (length, timing, files given), and is Kelp the
   name the students know?
3. **Practice repos on the VM.** For ACS-12, should each run also exist as a real tiny repo on the
   practice VM (with the agent's branch), so students can run tests? That is about an hour's
   night-shift task per run, on fictional data.
4. **Night shift building more runs.** NOTES.md asks whether the night shift could build runs
   from its own past runs. Real past runs touch real PacOS repos; it would be safer for the night
   shift to make *new invented* runs in this format, each reviewed by Seno before use.
5. **Hard rules card.** Is it OK to hand students these class rules (adapted from the workspace
   hard rules), or should they read `~/pacifica/CLAUDE.md` itself once they maintain PacOS?
