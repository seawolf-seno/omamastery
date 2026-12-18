---
repo: club-signup
base: main
profile: test
max_turns: 40
timeout_min: 45
---
<!-- DRAFT practice material. Invented run on fictional data. -->

# Task: club waitlist

## Goal

When a club is full, students should join a waitlist instead of getting an error. When a
member drops, the first student on the waitlist takes the open spot.

## In scope

- `signup.py`
- `tests/test_signup.py`
- `README.md` (the Functions list)

## Out of scope

Everything else, including `data/clubs.json` and `.pre-commit-config.yaml`.

## Steps

1. In `sign_up`, when the club is full, add the student to `club["waitlist"]` (create it if
   missing) and return `"waitlisted"` instead of raising `ClubFull`.
2. A student already a member or already on the waitlist gets `"already"`.
3. In `drop`, after removing the member, move the first student on the waitlist (if any) into
   `members`.
4. Change `test_full_club_raises` to expect waitlisting. Add tests for: no duplicates on the
   waitlist; drop promotes the first waitlisted student; drop with an empty waitlist.
5. Update the `sign_up` and `drop` lines in `README.md`.

## Done when

- `python -m pytest -q` passes, including the new tests.
- The pre-commit hook (ruff) passes on commit.

## If blocked

Stop and write the question in `NIGHT_REPORT.md`. Follow the class hard rules card.
