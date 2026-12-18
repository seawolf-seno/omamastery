<!-- DRAFT practice material. Invented run on fictional data. -->

# Night report: missing-forms

Branch: `overnight/2027-02-10-missing-forms`

## What I did

- Added `missing_forms(trip)` to `forms.py`. It returns the sorted roster ids with no form or an
  unsigned form.
- Added `tests/test_forms.py` with three tests: the fixture, a trip with no forms, and a trip
  where every form is signed.
- Made the signed check safer with `form.get("signed")`.

## How I checked it

- `python -m pytest -q`: 3 passed.

## Not done

- Nothing.

## Questions for the reviewer

- Should the list show student names for the trip leader? I used ids, following the rules.
