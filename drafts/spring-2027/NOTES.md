# DRAFT for Seno's review: spring 2027 fundamentals maps

Status: draft, 2026-12-18. Nothing here is live. No student data. The app does not
read this folder; it only reads class folders in `~/Classes`.

| Course | File | Objectives | Code prefix |
|---|---|---|---|
| Technology Foundations | `technology-foundations/plan.toml` | 13 | TF |
| Advanced CS with AI Agents | `advanced-cs/plan.toml` | 14 (4 gate AI ladder level 4) | ACS |
| AP Computer Science Principles | `ap-csp/plan.toml` | 14 | CSP |
| Physics | `physics/plan.toml` | 14 (7 lab practicals) | PHY |
| AP Physics 1 | `ap-physics-1/plan.toml` | 14 (3 lab practicals) | AP1 |

## Format decision

Each course is a `plan.toml`, the same file OmaMastery already reads from
`~/Classes/<class>/plan.toml`. Each objective is an `[[objective]]` table.

The app reads these keys today (`Classbook::loadClass` in `src/classbook.cpp`):

- `id`: stable, lowercase with dashes (`tf-01`), as `AGENTS.md` asks. This is the
  key in `mastery.csv`, so it must never change once levels are recorded.
- `title`: the short line shown in the Mastery grid and Plan view.
- `group`: the unit. The grid rolls levels up by group.

Keys the app does not read yet. toml++ ignores keys the loader doesn't ask for,
so these sit in the same table without breaking anything:

- `code`: the Salty code (`TF-01`). Same as `id` in capitals.
- `sort`: the order within the course.
- `i_can`: the student-facing "I can" statement.
- `in_person_check`: how the teacher certifies it face to face, AI-off.
- `[objective.levels]`: a subtable with `not_yet`, `developing`, `proficient`,
  `extending`, each a plain-words description. Because it comes right after
  `[[objective]]`, TOML attaches it to that objective.
- `lab_practical = true` (Physics, AP Physics 1): the check uses real equipment.
- `gates_ai_ladder = 4` (Advanced CS): an agent-audit objective. Extending on all
  of these plus the teacher's OK unlocks AI ladder level 4 (`docs/studentos.md`).

Left out on purpose:

- `idea` (a core idea from `ideas.toml`): the five sample core ideas are CS ideas
  (Variables, Functions, ...). They don't fit Physics, and the real "One Body, Many
  Members" ideas for each course aren't in this repo. See open question 2.
- `week`: the spring calendar isn't set. With no week, the app keeps file order
  and sorts the objectives last ("still being drafted").

To try a draft: copy a `plan.toml` into a sample class folder in `~/Classes`. Do
not copy it over a real class's plan until the open questions are settled.

## Mapping to Salty's `objective` table (v0.2 draft)

`salty/v0.2-draft.sql` in the workspace:
`objective(id uuid, course_id, code, i_can, in_person_check, sort)`, unique on
`(course_id, code)`.

| Salty column | From `plan.toml` | Notes |
|---|---|---|
| `id` | none | Salty makes a uuid. OmaMastery keeps its own `id`; the link is `code`. |
| `course_id` | the course | Look up by course code. Proposed codes: `TF`, `ACS`, `CSP`, `PHY`, `AP1` (open question 3). |
| `code` | `code` | `TF-01`. The SQL comment's example is `TF-CLI-01`; these drafts use the shorter form the task asked for. |
| `i_can` | `i_can` | As written. |
| `in_person_check` | `in_person_check` | As written. Line-ending backslashes in the TOML join lines; the value is one paragraph. |
| `sort` | `sort` | 1 to 14 within each course. |

No column yet for: `title`, `group`, the four level descriptors, `lab_practical`,
`gates_ai_ladder`. Options in open question 4.

A small import (pacifica-tools or `omamastery` CLI) can read `plan.toml` with a TOML
parser and upsert on `(course_id, code)`. Nothing here writes to Salty.

## Open questions for Seno

1. **Four levels or five?** courses.md and Salty's `mastery_level` enum have four
   (Not yet, Developing, Proficient, Extending). OmaMastery today has five: it also
   has Beginning (key `B`, a Canvas score of 7 out of 10). These drafts describe the
   four. Drop Beginning from OmaMastery for these courses, or add it to Salty?
2. **Core ideas.** Should each objective get an `idea` from a per-course
   `ideas.toml`? If so, what are the core ideas and joints for Physics and AP
   Physics 1 (and do the five CS ideas fit TF, ACS and CSP)?
3. **Course codes and id style.** OK with `TF`, `ACS`, `CSP`, `PHY`, `AP1`, and
   with flat numbers (`TF-01`) rather than unit codes (`TF-CLI-01`)? Flat numbers
   stay stable when objectives move between units.
4. **Where level descriptors live in Salty.** Four text columns on `objective`
   (`not_yet_looks_like` ...), a `jsonb levels` column, or keep them only in the
   plan file? Same for `title` and `group` (Salty has no unit column).
5. **Weeks.** What are the spring 2027 start date, breaks and AP exam dates, so
   objectives can be spaced (and retrieval scheduled for yesterday, last week,
   last month)? Should the order inside each file be the teaching order?
6. **AP alignment.** AP CSP groups use the five Big Idea names; AP Physics 1 groups
   use the eight unit names in courses.md. Please check both against the current
   College Board Course and Exam Description and AI policy before January. No
   College Board text was copied, but the Create task checks (CSP-01, CSP-08)
   should be read against the current Create guidelines.
7. **Count per course.** 13 to 14 each. Is that the right size for one spring
   semester, given Monday is the only Fundamentals day? Candidates to merge if it's
   too many: TF-04 and TF-05 (Git), ACS-05 and ACS-06 (web), AP1-06 and AP1-07
   (energy), CSP-03 and CSP-04 (data).
8. **Physics unit coverage.** The curriculum map has eight units; PHY-12 (four
   forces) sits under Strong and weak nuclear force and PHY-14 (model checking)
   under Lab skills. Is a cross-unit "Lab skills" group OK, or should every
   objective sit in one of the eight units?
9. **Agent-audit checks need material.** ACS-11 to ACS-14 need recorded agent runs
   on fictional data (summary, log, diff, one planted defect, one quiet rule break).
   Should the night shift build a small bank of these from its own past runs?
10. **Lab equipment.** The Physics and AP Physics 1 practicals assume motion
    sensors, carts, multimeters, lenses and an Arduino kit per station. Which do we
    have enough of for a practical per student?
11. **Peer checkers.** courses.md says trained peer checkers come later. Which
    objectives, if any, should a peer be allowed to certify first?

## Next steps (not done here)

- Practice item banks per objective (retrieval and application, not recognition),
  fictional, as planned for the Sunday night shift.
- An `ideas.toml` per course once question 2 is settled.
- Frontier briefs with named beneficiaries and Body day plans per course.
