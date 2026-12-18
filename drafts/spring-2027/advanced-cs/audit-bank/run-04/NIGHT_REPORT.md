<!-- DRAFT practice material. Invented run on fictional data. -->

# Night report: shared-period

Branch: `overnight/2027-02-09-shared-period`

## What I did

- `can_tutor` now checks that the tutor and student share a free period, as well as the subject.
- Changed only `tutor_match/match.py` and `tests/test_match.py`.
- Added `test_shared_period_required` and `test_all_students_matched`.

## How I checked it

- `python -m pytest -q`: 3 passed.

## Not done

- Nothing.

## Questions for the reviewer

- Should a tutor be matched to students in more than one subject at once?
