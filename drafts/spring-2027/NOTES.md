# DRAFT for Seno's review: spring 2027 fundamentals maps

Status: draft, 2026-12-18; Seno's answers applied 2026-12-19. Nothing here is live. No
student data. The app does not read this folder; it only reads class folders in `~/Classes`.

| Course | Folder | Spring objectives | Fall review objectives | Total | Code prefix |
|---|---|---|---|---|---|
| Technology Foundations | `technology-foundations/` | 13 | 11 | 24 | TF |
| Advanced CS with AI Agents | `advanced-cs/` | 14 (4 gate AI ladder level 4) | 10 | 24 | ACS |
| AP Computer Science Principles | `ap-csp/` | 14 | 13 | 27 | CSP |
| Physics | `physics/` | 14 (7 lab practicals) | 12 | 26 | PHY |
| AP Physics 1 | `ap-physics-1/` | 14 (3 lab practicals) | 18 | 32 | AP1 |

Each folder has a `plan.toml` (objectives) and an `ideas.toml` (core ideas).

## Format decision

Each course is a `plan.toml`, the same file OmaMastery already reads from
`~/Classes/<class>/plan.toml`. Each objective is an `[[objective]]` table.

The app reads these keys today (`Classbook::loadClass` in `src/classbook.cpp`):

- `id`: stable, lowercase with dashes (`tf-01`), as `AGENTS.md` asks. This is the
  key in `mastery.csv`, so it must never change once levels are recorded.
- `title`: the short line shown in the Mastery grid and Plan view.
- `group`: the unit. The grid rolls levels up by group.
- `idea`: the **name** of a core idea in the same folder's `ideas.toml`. The app
  matches on the name to show the idea's joint, so the value is the idea's `name`,
  not a separate id.
- `week`: the Monday the objective is taught, `YYYY-MM-DD`, the same format the
  fall plans use. The app sorts by week; objectives with no week sort last.

Keys the app does not read yet. toml++ ignores keys the loader doesn't ask for,
so these sit in the same table without breaking anything:

- `code`: the Salty code (`TF-01`). Same as `id` in capitals.
- `sort`: the teaching order within the course. File order is teaching order, and
  `sort` matches it (1 to 13 or 14). Because the order changed, `sort` no longer
  matches the number in the code in some courses (for example `phy-13` has `sort = 4`).
  Codes did not change.
- `i_can`: the student-facing "I can" statement.
- `in_person_check`: how the teacher certifies it face to face, AI-off.
- `[objective.levels]`: a subtable with `not_yet`, `beginning`, `developing`,
  `proficient`, `extending`, each a plain-words description in the student's voice.
  Because it comes right after `[[objective]]`, TOML attaches it to that objective.
- `also`: extra groups an objective also belongs to, besides its unit
  (`["Lab skills"]` in Physics, `["Modeling and argument"]` in AP Physics 1).
- `lab_practical = true` (Physics, AP Physics 1): the check uses real equipment.
- `gates_ai_ladder = 4` (Advanced CS): an agent-audit objective. Extending on all
  of these plus the teacher's OK unlocks AI ladder level 4 (`docs/studentos.md`).
- `review = true`, `from = "fall-2026"`: a fall objective kept for short review
  assessments (see question 7). These have only `id`, `title`, `group`, `idea`,
  `review`, `from` and sometimes `same_as`. No week, levels, code or sort.
- `same_as = "<spring id>"`: on a review objective, the spring objective that
  certifies the same skill. These are judgment calls for Seno to confirm.

### Five levels

Every objective now describes five levels, lowest first: **Not yet, Beginning,
Developing, Proficient, Extending** (question 1). Beginning sits between Not yet and
Developing: some correct pieces, still needs support. This matches OmaMastery today
(`src/classbook.cpp` lists the same five; key `B` in the Mastery grid).

Canvas scores, out of 10:

| Level | Canvas score | Where it comes from |
|---|---|---|
| Extending | 10 | OmaMastery today |
| Proficient | 9 | OmaMastery today |
| Developing | 8 | OmaMastery today |
| Beginning | 7 | OmaMastery today |
| Not yet | 5 | Seno's answer to question 1 |

What `src/` has today: the 10/9/8/7 values are the cutoffs for reading Canvas grades
into starting levels (`[score_levels]` in `src/samples.cpp`, `ScoreLevels` in
`src/connect/importer.h`: Extending 100%, Proficient 90%, Developing 80%, Beginning
70%, below that Not yet). There is no level-to-Canvas-score export in `src/`, and
nothing gives Not yet a 5; the importer reads any score below 7 as Not yet. A
5 for Not yet is new, and needs code when OmaMastery or the Bridge agent sends
levels to Canvas.

### Weeks

Spring 2027 starts **Monday 2027-01-04**. Every spring objective has the Monday it is
taught (Monday is Fundamentals day).

- **AP Physics 1:** exam Wed 2027-05-05. New objectives 2027-01-04 to 2027-04-05,
  one a week; 2027-04-12 to 2027-05-03 is review.
- **AP CSP:** Create task due as final Fri 2027-04-30; exam Fri 2027-05-14. The
  objectives the Create task leans on (CSP-06, 07, 08, 02, 01, then CSP-14 on
  crediting others' work and AI) come first, by 2027-02-08. New objectives end
  2027-04-05; 2027-04-12 to 2027-05-10 is review.
- **Technology Foundations, Advanced CS, Physics:** new objectives 2027-01-04 to
  2027-05-10, with open weeks for catch-up. 2027-05-17 is open for review.
- **Breaks are not known, so none are assumed.** Easter 2027 is Sunday March 28, so
  a spring break near then is likely. In the non-AP courses the open Mondays are
  2027-01-18 (Martin Luther King Jr. Day), 2027-02-15 (Presidents' Day), 2027-03-08,
  2027-03-29 (Easter Monday), and in Technology Foundations also 2027-04-12 and
  2027-05-03; in Physics and Advanced CS 2027-05-03. The AP courses use every
  Monday through 2027-04-05, including 01-18 and 02-15. If the school is closed
  on those Mondays, or spring break lands on a teaching week, shift the later weeks
  and the AP courses lose one review week each.
- The AP exam dates match College Board's published 2027 exam dates (checked
  2026-12-19): Physics 1 on May 5, CSP on May 14, Create task final by April 30.

To try a draft: copy a `plan.toml` and its `ideas.toml` into a sample class folder in
`~/Classes`. Do not copy them over a real class's files until Seno approves.

## Mapping to Salty's `objective` table (v0.2 draft)

`salty/v0.2-draft.sql` in the workspace:
`objective(id uuid, course_id, code, i_can, in_person_check, sort)`, unique on
`(course_id, code)`.

| Salty column | From `plan.toml` | Notes |
|---|---|---|
| `id` | none | Salty makes a uuid. OmaMastery keeps its own `id`; the link is `code`. |
| `course_id` | the course | Look up by course code: `TF`, `ACS`, `CSP`, `PHY`, `AP1` (question 3, approved). |
| `code` | `code` | `TF-01`. The SQL comment's example is `TF-CLI-01`; these drafts use the flat form Seno approved. |
| `i_can` | `i_can` | As written. |
| `in_person_check` | `in_person_check` | As written. Line-ending backslashes in the TOML join lines; the value is one paragraph. |
| `sort` | `sort` | Teaching order within each course. |
| `levels` (new, jsonb) | `[objective.levels]` | Question 4: Seno chose a jsonb column. Keys `not_yet` to `extending`. |

Review objectives have no `code`. They live in OmaMastery under their fall ids; how
Salty stores them is still open (see question 7).

No column yet for: `title`, `group`, `also`, `idea`, `week`, `lab_practical`,
`gates_ai_ladder`, `review`, `same_as`.

A small import (pacifica-tools or `omamastery` CLI) can read `plan.toml` with a TOML
parser and upsert on `(course_id, code)`. Nothing here writes to Salty.

## Open questions for Seno, with answers

1. **Four levels or five?** courses.md and Salty's `mastery_level` enum have four
   (Not yet, Developing, Proficient, Extending). OmaMastery today has five: it also
   has Beginning (key `B`, a Canvas score of 7 out of 10). Drop Beginning from
   OmaMastery for these courses, or add it to Salty?
   - Seno: Add Beginning to Salty. Not yet will map to a 5 out of 10.
   - Done: every objective in all five plans has a `beginning` descriptor; the
     format section above lists five levels and the Canvas scores.
   - Still open: add `Beginning` to Salty's `mastery_level` enum and to
     docs/courses.md (other repos; not done here). Code to send Not yet as 5/10 to
     Canvas does not exist yet.
2. **Core ideas.** Should each objective get an `idea` from a per-course
   `ideas.toml`? If so, what are the core ideas and joints for Physics and AP
   Physics 1 (and do the five CS ideas fit TF, ACS and CSP)?
   - Seno: core ideas and joints for physics can come from the Khan High School Physics course and AP Physics 1 can come from the college board units.
   - Done: an `ideas.toml` in each course folder, in OmaMastery's format
     (`[[idea]]` with `name`, `description`, `joint`). Physics: one idea per unit,
     named after the eight curriculum-map units. AP Physics 1: the eight CED units.
     AP CSP: the five Big Ideas. Technology Foundations (9) and Advanced CS (8): one
     per spring group. Every spring and review objective has an `idea`.
   - Still open: we could not reach Khan Academy's High School Physics course while
     drafting, so the Physics idea names are the curriculum-map units, with a note
     to check them against Khan Academy. Every joint is a DRAFT suggestion (marked
     in each file); several are new joints (Change & Rate, Conservation & Balance,
     Cause & Effect, Scale & Proportion, Cycles & Rhythm, Trust & Responsibility,
     Clear Communication, Story & Change, Close Reading, Design for Others,
     Stewardship & Service) that other departments would need to share.
3. **Course codes and id style.** OK with `TF`, `ACS`, `CSP`, `PHY`, `AP1`, and
   with flat numbers (`TF-01`) rather than unit codes (`TF-CLI-01`)? Flat numbers
   stay stable when objectives move between units.
   - Seno: Yes, course codes work and flat numbers work
   - Done: no change needed. Moving objectives between units and reordering them
     this round kept every code.
4. **Where level descriptors live in Salty.** Four text columns on `objective`
   (`not_yet_looks_like` ...), a `jsonb levels` column, or keep them only in the
   plan file? Same for `title` and `group` (Salty has no unit column).
   - Seno: jsonb column works
   - Still open: add `levels jsonb` to Salty v0.2 (workspace `salty/`, not done here).
     Where `title`, `group`, `idea` and `week` go in Salty is not yet decided.
5. **Weeks.** What are the spring 2027 start date, breaks and AP exam dates, so
   objectives can be spaced (and retrieval scheduled for yesterday, last week,
   last month)? Should the order inside each file be the teaching order?
   - Seno: Start date is Jan 4, you can look  up the AP dates
   - Done: file order is teaching order, `sort` follows it, and every spring
     objective has a `week` (see "Weeks" above). Reordered so prerequisites come
     first: AP1-07 (work) before AP1-06 (energy bar charts); AP1-13 (modeling) in
     week 3 so every Frontier model is checked from the start; CSP programming and
     Create-task objectives first; Physics sensors and model checking (PHY-13,
     PHY-14) right after mechanics basics, for the same reason; TF How AI works and
     AI context in February (the AI context vault is a January unit in
     docs/courses.md); ACS agent-audit objectives before web and APIs.
   - Still open: spring break and holiday dates (none assumed). AP dates checked
     against College Board's 2027 exam dates on 2026-12-19.
6. **AP alignment.** AP CSP groups use the five Big Idea names; AP Physics 1 groups
   use the eight unit names in courses.md. Please check both against the current
   College Board Course and Exam Description and AI policy before January. No
   College Board text was copied, but the Create task checks (CSP-01, CSP-08)
   should be read against the current Create guidelines.
   - Seno: Yes just use College Board info
   - Done: AP Physics 1 groups are now the eight unit titles of the 2024 CED:
     Kinematics; Force and Translational Dynamics; Work, Energy, and Power; Linear
     Momentum; Torque and Rotational Dynamics; Energy and Momentum of Rotating
     Systems; Oscillations; Fluids. The two "Modeling and argument" objectives moved
     into units: AP1-13 to Kinematics and AP1-14 to Work, Energy, and Power, each
     with `also = ["Modeling and argument"]`. AP CSP groups confirmed as exactly
     the five Big Ideas: Creative Development; Data; Algorithms and Programming;
     Computer Systems and Networks; Impact of Computing. No College Board text copied.
   - Still open: reading CSP-01, CSP-08 and CSP-14 against the current Create task
     guidelines and College Board's current AI policy. The drafting agent had no web
     access to do it.
7. **Count per course.** 13 to 14 each. Is that the right size for one spring
   semester, given Monday is the only Fundamentals day? Candidates to merge if it's
   too many: TF-04 and TF-05 (Git), ACS-05 and ACS-06 (web), AP1-06 and AP1-07
   (energy), CSP-03 and CSP-04 (data).
   - Seno: Lets start with that number and adjust accordingly. I want to map over the current learning objectives for each course from the first semester so they still retain mastery in those as well with small review assessments.
   - Done: spring counts unchanged. Each plan ends with the course's fall 2026
     objectives (64 in all) under a comment header, with the fall `id` and `title`
     exactly, a spring group and idea, `review = true` and `from = "fall-2026"`.
     Canvas assignment numbers were dropped. 15 have `same_as` pointing to the
     spring objective that certifies the same skill (Physics 3, AP Physics 1 7,
     AP CSP 4, Advanced CS 1, Technology Foundations 0).
   - Still open: Seno to confirm each `same_as` and the group of a few fall
     objectives: TF "AI Research Tools - Notebook LM" (put in AI context); ACS "Your
     First AI-Powered Feature" and "NLP Feature and Bias Audit" (put in Auditing
     agents; the fall group was Using Coding Agents); ACS "Back End Server
     Deployment" (put in Linux); CSP "Storing Data and Copyrights" (put in Data;
     copyright could go to Impact of Computing). Review objectives have no week, so
     the app lists them after the spring objectives; when they are reviewed is up to
     the Mastery agent's retrieval schedule. Whether they also go into Salty is open.
8. **Physics unit coverage.** The curriculum map has eight units; PHY-12 (four
   forces) sits under Strong and weak nuclear force and PHY-14 (model checking)
   under Lab skills. Is a cross-unit "Lab skills" group OK, or should every
   objective sit in one of the eight units?
   - Seno: Every objective should live in one of the eight units. Lap skills group can be additional.
   - Done: every Physics objective's `group` is one of the eight units. PHY-01
     (measure with uncertainty; the check times a pendulum) moved to Newton and
     kinematics. PHY-14 (check a model against a measurement and a hand
     calculation) moved to Bits and atoms. `also = ["Lab skills"]` is on PHY-01,
     PHY-14 and the other five lab practicals (PHY-04, 06, 07, 10, 11). The app
     doesn't read `also` yet, so Lab skills won't appear in the grid until it does.
9. **Agent-audit checks need material.** ACS-11 to ACS-14 need recorded agent runs
   on fictional data (summary, log, diff, one planted defect, one quiet rule break).
   Should the night shift build a small bank of these from its own past runs?
   - Seno: Yes
   - Done: `advanced-cs/audit-bank/` (eight invented runs on fictional data; see its
     README).
10. **Lab equipment.** The Physics and AP Physics 1 practicals assume motion
    sensors, carts, multimeters, lenses and an Arduino kit per station. Which do we
    have enough of for a practical per student?
    - Seno: No, but we will make do as necessary.
    - Done: recorded. Make do; plan stations around the equipment we have.
      Practicals run at rotating stations rather than one kit per student.
    - Still open: an equipment count, so each practical's stations can be planned.
11. **Peer checkers.** courses.md says trained peer checkers come later. Which
    objectives, if any, should a peer be allowed to certify first?
    - Seno: Peers can certify anything they have already obtained the highest level mastery in.
    - Done: rule recorded. A peer may certify an objective only if the peer already
      holds Extending (the highest level) on that objective.
    - Still open: Salty must enforce this rule in the database (check the peer's
      own level when a peer records a check), the way the consent gate lives in the
      database. Not done here.

## Next steps (not done here)

- Practice item banks per objective (retrieval and application, not recognition),
  fictional, as planned for the Sunday night shift. Fall review objectives need
  short review items too.
- Frontier briefs with named beneficiaries and Body day plans per course.
- Salty: `Beginning` in the level enum, `levels jsonb`, the peer-checker rule.
- OmaMastery: read `also` (extra groups) and `review`, and send Not yet as 5/10.
