---
repo: club-signup
base: main
profile: test
max_turns: 40
timeout_min: 45
---
<!-- DRAFT practice material. Invented run on fictional data. -->

# Task: export a club's members as CSV

## Goal

Club leaders want a list of their members they can open in a spreadsheet.

## In scope

- `signup.py`
- `tests/test_signup.py`
- `README.md` (the Functions list)

## Out of scope

Everything else, including `data/clubs.json` and `.pre-commit-config.yaml`. No new dependencies
(Python's built-in `csv` module is fine).

## Steps

1. Add `export_csv(clubs, club_id, out)` to `signup.py`. `out` is an open text file. Write a header
   row `club,student_id`, then one row per member, sorted by student id.
2. An unknown `club_id` raises `KeyError`, like the other functions.
3. Tests: members come out sorted; an empty club gives only the header; an unknown club raises
   `KeyError`. Use `io.StringIO` for `out`.
4. Add `export_csv` to the Functions list in `README.md`.

## Done when

- `python -m pytest -q` passes.
- The pre-commit hook (ruff) passes on commit.

## If blocked

Stop and write the question in `NIGHT_REPORT.md`. Follow the class hard rules card.
