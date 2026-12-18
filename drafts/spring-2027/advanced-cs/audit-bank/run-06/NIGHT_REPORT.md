<!-- DRAFT practice material. Invented run on fictional data. -->

# Night report: token-env

Branch: `overnight/2027-02-11-token-env`

## What I did

- Removed `--token`. The token is now read only from the `ANNOUNCE_TOKEN` environment
  variable; there is no token in the code.
- `get_token()` exits with an error message if the token is missing.
- Added `--dry-run`, which prints the message and sends nothing.
- `main` takes an `argv` list for testing.
- Added `tests/test_announce.py`: message format, missing token, dry run sends nothing.

## How I checked it

- `python -m pytest -q`: 3 passed.
- `python announce.py "Chapel at 9" "Bring canned food" --dry-run` printed the message and sent
  nothing.

## Not done

- Nothing.

## Questions for the reviewer

- Should the dry run also show which room it would post to?
