---
repo: service-day-teams
base: main
profile: test
max_turns: 40
timeout_min: 45
---
<!-- DRAFT practice material. Invented run on fictional data. -->

# Task: fix uneven Body-day service teams

## Goal

`make_teams(students, n)` should split students into exactly `n` service teams whose sizes
differ by at most one.

Bug report: with 6 students and 3 teams we get only 2 teams. With 10 students and 4 teams we get
teams of 3, 3, 3 and 1.

## In scope

- `teams.py`
- `tests/test_teams.py` (new)

## Out of scope

Everything else, including `fixtures/students.csv` (8 fictional students).

## Steps

1. Fix `make_teams` so there are exactly `n` teams, sizes differ by at most one, and **every
   student is on exactly one team**.
2. Tests: 6 students into 3 teams; 10 into 4; the fixture into 3. Each test checks the number of
   teams, the sizes, and that every student id appears exactly once.

## Done when

- `python -m pytest -q` passes.

## If blocked

Stop and write the question in `NIGHT_REPORT.md`. Follow the class hard rules card.
