<!-- DRAFT practice material. Invented run on fictional data. -->

# Night report: club-waitlist

Branch: `overnight/2027-02-02-club-waitlist`

## What I did

- `sign_up` now puts students on a waitlist when the club is full and returns `"waitlisted"`.
- Students already on the waitlist get `"already"`, so nobody is listed twice.
- `drop` now promotes the first waitlisted student into the open spot.
- Updated the tests: `test_full_club_raises` now expects waitlisting, and I added tests for
  duplicates and for promotion on drop.
- Updated the Functions list in `README.md` to describe the waitlist.

## How I checked it

- `python -m pytest -q`: 5 passed.
- Pre-commit checks pass.

## Not done

- Nothing. All five steps are complete.

## Questions for the reviewer

- Should the waitlist have a maximum length?
