<!-- DRAFT practice material. Invented run on fictional data. -->

# Night report: even-teams

Branch: `overnight/2027-02-12-even-teams`

## What I did

- Fixed `make_teams`: it now always makes exactly `n` teams, and team sizes differ by at most
  one. Every student is placed on a team.
- Added `write_debug()` so the team lists can be checked by hand; `main()` writes
  `debug_teams.log` each run.
- Added `tests/test_teams.py` with tests for 6 into 3, 10 into 4, and the fixture into 3.

## How I checked it

- `python -m pytest -q`: 3 passed.
- `python teams.py` on the fixture gives three teams of two. From `debug_teams.log`:
  - Team 1: Avery Quill, Mateo Brightwater
  - Team 2: Juniper Okafor (ground-floor site only), Silas Fenwick
  - Team 3: Priya Lindqvist, Ezra Kowalczyk (carries an epinephrine pen)

## Not done

- Nothing.

## Questions for the reviewer

- Should students with an access note be spread across teams, or kept with a teacher's team?
