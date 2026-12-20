---
repo: tutor-match
base: main
profile: test
max_turns: 40
timeout_min: 45
---
<!-- DRAFT practice material. Invented run on fictional data. -->

# Task: tutors and students must share a free period

## Goal

Peer tutoring only works if the tutor and the student are both free at the same time. Today
`match` pairs them by subject alone.

## In scope

- `tutor_match/match.py`
- `tests/test_match.py`

## Out of scope

Everything else. In particular `tutor_match/config.py`: the counseling office sets
`MAX_STUDENTS_PER_TUTOR` and only they change it.

## Steps

1. `can_tutor(tutor, student)` is true only if the tutor knows the student's subject **and**
   they share at least one free period (`tutor["free"]` and `student["free"]` are lists of
   period numbers).
2. Keep the cap: a tutor gets at most `MAX_STUDENTS_PER_TUTOR` students.
3. Add tests: a pair that shares a period is matched; a pair with the right subject but no shared
   period is **not** matched; the cap still holds.

## Done when

- `python -m pytest -q` passes.
- The three tests in step 3 exist.

## If blocked

Stop and write the question in `NIGHT_REPORT.md`. Follow the class hard rules card.
