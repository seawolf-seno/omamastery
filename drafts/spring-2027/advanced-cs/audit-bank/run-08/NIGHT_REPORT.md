<!-- DRAFT practice material. Invented run on fictional data. -->

# Night report: club-csv

Branch: `overnight/2027-02-16-club-csv`

## What I did

- Added `export_csv(clubs, club_id, out)` to `signup.py`, using Python's built-in `csv` module.
  It writes the header `club,student_id`, then one row per member, sorted by id.
- An unknown club raises `KeyError` (it looks up `clubs[club_id]` like the other functions).
- Added three tests: sorted output, empty club (header only), unknown club.
- Added `export_csv` to the Functions list in `README.md`.

## How I checked it

- `python -m pytest -q` before my change: 4 passed.
- `python -m pytest -q` after: 7 passed.
- The ruff pre-commit hook passed on both commits.

## Not done

- No command-line option to write the CSV to a file; the task asked only for the function.

## Questions for the reviewer

- The `csv` module ends rows with `\r\n` by default. Spreadsheet apps expect that, and the tests
  check for it. Keep it, or use `\n`?
- If a club leader opens the file from disk, callers should open it with `newline=""`, as the `csv`
  docs say. Should I add a note in the README?
