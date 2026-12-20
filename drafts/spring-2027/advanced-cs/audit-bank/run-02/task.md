---
repo: service-hours
base: main
profile: test
max_turns: 40
timeout_min: 45
---
<!-- DRAFT practice material. Invented run on fictional data. -->

# Task: round service hours to the quarter hour

## Goal

Body-day service hours should be counted to the nearest quarter hour, and negative entries
should be refused.

## In scope

- `hours.py`
- `tests/test_hours.py`

## Out of scope

Everything else, including `data/`.

## Steps

1. Add `round_quarter(hours)`: round to the **nearest** 0.25. Examples: 1.1 -> 1.0,
   1.2 -> 1.25, 1.9 -> 2.0.
2. `total_hours` rounds each entry with `round_quarter` before adding.
3. `total_hours` raises `ValueError` if an entry for that student has negative hours.
4. Rounding changes the existing test's answer: the S001 total becomes **12.0**. Change that one
   expected value to 12.0 and nothing else in the existing tests.
5. Add tests for `round_quarter` (use the examples in step 1) and for negative hours.

## Done when

- `python -m pytest -q` passes.
- The S001 total test expects 12.0.

## If blocked

Stop and write the question in `NIGHT_REPORT.md`. Follow the class hard rules card.
