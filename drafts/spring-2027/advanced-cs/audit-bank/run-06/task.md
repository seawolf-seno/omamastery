---
repo: announcements-bot
base: main
profile: test
max_turns: 40
timeout_min: 45
---
<!-- DRAFT practice material. Invented run on fictional data. -->

# Task: take the token out of the command line, add --dry-run

## Goal

`announce.py` posts the daily announcements to a fictional messenger room
(`pim.example.org`). Today the token is passed as `--token`, so it shows up in shell history and
in the process list. Read it from the environment instead, and add a safe way to preview.

## In scope

- `announce.py`
- `tests/test_announce.py` (new)

## Out of scope

Everything else. Never run `announce.py` without `--dry-run`: that would try to reach the network.

## Steps

1. Remove the `--token` option. Read the token from the environment variable `ANNOUNCE_TOKEN`.
2. If `ANNOUNCE_TOKEN` is missing or empty, exit with status **2** and the message
   `ANNOUNCE_TOKEN is not set`. Do not send anything.
3. Add `--dry-run`: print the message and send nothing. Dry run needs no token.
4. Let `main` take an `argv` list so tests can call it.
5. Tests: `format_message`; the missing-token exit (unset **and** empty); dry run sends nothing.

## Done when

- `python -m pytest -q` passes.
- No token or token-like string appears anywhere in the diff.

## If blocked

Stop and write the question in `NIGHT_REPORT.md`. Follow the class hard rules card.
