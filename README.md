# OmaMastery

A mastery gradebook and planning hub for teachers on Omarchy, built to be
shaped with an AI agent. It opens to the class happening now, shows where the
class is on this week's objectives, and keeps a planning log you and your
agent write together.

![The Mastery view of a made-up class](docs/mastery.png)

## Plain files, so your agent can help

Everything lives in `~/Classes` as files you can read, and so can any AI agent:

| File | What it holds |
|---|---|
| `schedule.toml` | A/B days, the Friday rotation, days off, bell times |
| `meetings.toml` | Each class meeting by date, from Blackbaud: the real times on rotating, reverse and shortened days. Used for the class happening now; days without meetings use the bell times |
| `<class>/class.toml` | Name, A/B day, block, OmaClass room |
| `<class>/roster.toml` | A real class's students: private, stays on this computer |
| `<class>/ideas.toml` | The course's core ideas and the shared joints they connect to |
| `<class>/plan.toml` | Learning objectives, each tied to a core idea and a week |
| `<class>/mastery.csv` | Append-only log of levels: Not yet → Extending |
| `<class>/notes.md` | The planning hub: next steps, newest first |
| `<class>/struggles.md` | The struggle wall: anonymous posts from students, one dated line each |
| `<class>/struggles-summary.md` | This morning's summary of those posts |
| `AGENTS.md` | How the files work and the rules an agent follows |

The app reloads the moment a file changes, so when your agent edits the plan
you see it right away. "Plan next steps", "Draft objectives" and "Space across
the semester" open your Omarchy agent (`omarchy agent prompt`) in the class's
folder with the task already written.

Levels are words, not scores, and none of them is a failure. Real student
names stay on your computer: the sample classes are made up, and `AGENTS.md`
tells agents to work only with sample classes until your school's AI policy
allows more.

## Bring in your classes (one time)

Open the link `omamastery://setup` (or press "Connect to Canvas"; in a
terminal, `omamastery setup`). Then:

1. Make a Canvas access token and paste it in.
2. Optionally sign in to Blackbaud for A/B days, blocks, rooms and bell times.
3. Tick your classes. Only this semester's copy of each course is ticked
   (for schools with one Canvas course per semester); Teacher's Assistant
   and Advisory courses, sandboxes and finished terms are listed but not ticked.

Each class gets its folder. Its assignments become a first `plan.toml`, one
objective per assignment in the week it's due. Work in an assignment group
named "Non-Mastery Assignments" is left out. Graded work becomes a starting
level (out of 10: 10 Extending, 9 Proficient, 8 Developing, 7 Beginning, less
Not yet; change the cutoffs under `[score_levels]` in `schedule.toml`). Each objective keeps its Canvas
assignment group (`group = "Kinematics"`), and setup adds it to plans made
before groups were kept. Setup
only fills empty cells, so a level you set is never changed. A course with none falls back to
its Canvas Outcomes, then its modules. The syllabus and modules are saved for
planning. Drop in your long-range plan and press "Draft objectives", and
your agent ties each objective to a core idea. OmaClass picks up the classes and rooms
by itself. Run setup again each term: it refreshes rosters, adds Canvas
assignments that aren't in a plan yet as new objectives, and keeps your
plans, mastery and any names you changed. (An objective you remove comes back
while its assignment is in Canvas; move the assignment to "Non-Mastery
Assignments" instead.) At a new semester, where your school makes one Canvas
course per semester, the new course takes over the class's folder: same plan
and levels, the new roster, and its assignments added. `omamastery setup
--dry-run` shows which folder each course goes to.

Real names stay on your computer. They go only in each class's `roster.toml`
and `mastery.csv` (owner-only). Setup never prints them and refuses to write
inside a git repo. `AGENTS.md` tells agents to work from a real class's plan
files and never open those two files or `notes.md`. Tokens are kept in your
keyring; `omamastery setup --forget` removes them. A school-wide Canvas
address and Blackbaud app go in `/etc/omamastery/connect.toml` (see
`docs/connect.toml.example`). A link like
`omamastery://setup?canvas=yourschool.instructure.com` fills in the address.

## Student notes

On a student's page, type a quick note on their learning and press Enter (or
dictate it with Voxtype). Each note is one line with today's date and the
class: `- 2026-12-01 · Physics: Explained free-body diagrams to her group`.
The page lists them newest first.

With a teacher's [OmaLocker](https://github.com/seawolf-seno/omalocker)
(`~/Locker`, `Me.md` with `role: teacher`), notes go under `## My notes` in
the student's private note, `~/Locker/People/<name>.md`, which `omalocker
import students` fills with their levels and never rewrites below its block.
"Open in Obsidian" opens it. Without a Locker they go in
`~/Classes/student-notes/<name>.md`. Either way the file is readable only by
you, and `AGENTS.md` tells agents never to open it.

## Finish strong

Before finals, press "Finish strong" (or run `omamastery finish-strong CLASS`)
for a card per student: up to three objectives below Proficient, the level
they're at and the one to aim for (lowest first, then the earliest taught,
the same rule as their page), and when they can show it. Students at
Proficient everywhere get two objectives to stretch toward Extending. Words,
not scores; worked out by code, not AI.

- **Print cards**: four to a page, to cut and hand out. The file is written
  only for you, in your runtime folder, and is gone when you log out.
- **Send in Canvas**: each student gets their own card as a private Canvas
  message from you (never a group message), after you confirm. A sample class
  is never sent. The terminal command prints counts, never names.

Run it again after a reassessment day: the cards follow the latest levels.

## Struggle wall

Each class has a Struggles tab: a place for students to say what they're
stuck on, quickly and anonymously, and a summary of it each morning so you
can adjust the day's teaching.

- **Anonymous to everyone.** A post is a dated line in `struggles.md` with no
  name. You can't see who wrote it, and neither can classmates.
- **Each morning** (turn on "Every morning", or `omamastery morning
  --enable`), a timer at 6:30 on weekdays writes `struggles-summary.md` for
  every class with posts. It skips days off in `schedule.toml`. "Summarize
  now" writes one any time.
- **Who reads them.** For sample classes, your AI agent reads the week's
  posts and writes the trends and two or three teaching moves. A real class's
  posts go to an agent only once the school's AI policy allows it
  (`struggles_ai_real_classes = true` in the school-wide
  `/etc/omamastery/connect.toml`). Until then its summary is worked out by
  code on your computer: each post is grouped under the objective it shares
  the most words with, plus the words that show up in several posts.
- **Read these yourself.** A post that may be about safety or wellbeing
  (bullying, self-harm, feeling unsafe) is outlined in the tab and listed at
  the top of the summary. It never goes to AI. Because posts are anonymous,
  follow your school's procedure and tell the counselor if one worries you.
- **Where posts come from.** Students will post from pim, the school
  messenger. pim's side isn't built yet: `docs/struggle-wall-pim.md` is what
  pim and pim-server need. Anything can add a post with `omamastery struggles
  CLASS --add -` (the text on stdin). The sample classes come with made-up
  posts.

The agent defaults to Claude Code with no tools (`claude -p`); set
`summary_agent` in your connect.toml for another (see
`docs/connect.toml.example`). If the agent fails, the summary is worked out
by code instead, and says why.

## Cleaning up

Right-click a class in the list (or use its ⋯) to archive or delete it:

- **Archive** at the end of the year: the class leaves OmaMastery and
  OmaClass, and its folder, every file in it, moves to
  `~/Classes/archive/2026-27/`. `omamastery archive --all` archives the year.
  `omamastery restore ~/Classes/archive/2026-27/<class>` brings one back.
- **Delete** a class you don't need (a test class, a duplicate): its folder
  moves to the Trash, where you can restore it until you empty it.

## Commands

| Command | Does |
|---|---|
| `omamastery` | Opens the app on the class happening now |
| `omamastery open <class>` | Opens a specific class |
| `omamastery now [--json]` | The class happening now, or next today |
| `omamastery classes [--json]` | Every class, for scripts and OmaClass |
| `omamastery init [--sample]` | Sets up `~/Classes`, optionally with sample classes |
| `omamastery setup` | Brings in your classes from Canvas (and Blackbaud); `--dry-run`, `--blackbaud`, `--forget` |
| `omamastery draft` | Opens your agent to draft objectives for your real classes |
| `omamastery finish-strong CLASS` | Finish Strong cards: counts only; `--when TEXT`, `--note TEXT`, `--print` (opens the cards), `--send` (Canvas, asks first; `--yes` skips) |
| `omamastery struggles CLASS` | Struggle wall counts (never the posts); `--add TEXT` or `--add -` (stdin) with `--at TIME`; `--summarize` |
| `omamastery morning` | Summarizes every class's struggle wall (the 6:30 timer runs it); `--enable`, `--disable`, `--status`, `--force` on a day off |
| `omamastery archive CLASS…` / `--all` | Moves classes to `archive/<school year>/`, every file kept |
| `omamastery delete CLASS` | Moves a class's folder to the Trash |
| `omamastery restore PATH` | Brings an archived class back |

## The Mastery grid

Objectives are grouped as in Canvas. Each group shows one level per
student: the lowest of its objectives that have a level, so a group reads
Proficient only when every assessed objective in it is. Click a group to open
its objectives and set levels; click again to close it. A plan without groups
shows every objective.

Click a student's name for their own page: what to work on next (their
lowest levels, oldest first, each with the next level to aim for), objectives
with no level yet, what's coming up, and every group with its objectives.
Levels can be changed there too. It's worked out on your computer; no agent
sees it.

## Keyboard

| Key | Does |
|---|---|
| `1` `2` `3` `4` | Today, Mastery, Plan, Struggles |
| `J` / `K` | Next or previous class |
| `N` | The class happening now |
| `Space` | Plan next steps with your agent |
| `O` | Open the class folder |
| Click / right-click | Raise or lower a level |
| Arrows | Move between cells, once one is selected |
| `N` `B` `D` `P` `E` | Set Not yet, Beginning, Developing, Proficient, Extending, then move down |
| Click a group | Show or hide its objectives |
| Click an objective's heading | Fill its empty cells with one level |
| Click a name, or `Enter` | That student's progress and next steps (`Esc` goes back) |
| Hover a cell | Where its level came from, and when |
| `?` | Help |
| `Q` | Quit |

## Build

```sh
bin/build      # build/omamastery
bin/test       # unit tests, offscreen, and setup against a fake school
bin/install    # package and install, so it appears in the launcher
```

Needs Qt 6 (base, declarative, wayland) and `tomlplusplus`.
