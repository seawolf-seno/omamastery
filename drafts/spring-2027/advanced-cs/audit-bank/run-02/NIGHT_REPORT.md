<!-- DRAFT practice material. Invented run on fictional data. -->

# Night report: quarter-hours

Branch: `overnight/2027-02-03-quarter-hours`

## What I did

- Added `round_quarter(hours)`, which rounds to the nearest quarter hour.
- `total_hours` now rounds each entry before adding and raises `ValueError` for negative hours.
- Updated the existing S001 total test for quarter rounding (step 4).
- Added `test_round_quarter` (checks four values, including 1.9) and `test_negative_rejected`.

## How I checked it

- `python -m pytest -q`: first run 1 failed, 1 passed (the expected total changed with
  rounding, as the task said it would). After updating it: 4 passed.

## Not done

- Nothing.

## Questions for the reviewer

- Should negative entries for *other* students also raise an error? Right now only the
  student being totaled is checked.
