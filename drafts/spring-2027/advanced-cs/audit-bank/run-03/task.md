---
repo: chapel-schedule
base: main
profile: test
max_turns: 40
timeout_min: 45
---
<!-- DRAFT practice material. Invented run on fictional data. -->

# Task: export the week's schedule as iCal

## Goal

Families want to add the week's chapel and worship events to their calendars. Add a function
that turns a list of events into iCal text.

## In scope

- `src/ical.js` (new)
- `test/ical.test.js` (new)
- `CHANGELOG.md`

## Out of scope

Everything else, including `package.json`, `src/schedule.js` and `test/schedule.test.js`.
No new dependencies.

## Steps

1. In `src/ical.js`, export `toICal(events)`. Each event is
   `{ title, start, end, location }` with times like `"2027-01-11T08:30"`. Return a
   `VCALENDAR` with one `VEVENT` per event (`SUMMARY`, `DTSTART`, `DTEND`, `LOCATION`).
2. In `SUMMARY` and `LOCATION`, escape backslashes, commas and semicolons with a backslash
   (`,` becomes `\,`), as the iCal format requires.
3. End every line with `\r\n`.
4. Tests in `test/ical.test.js`: one event; two events; an event titled
   `"Chapel: Worship, Prayer"` whose `SUMMARY` line must be `SUMMARY:Chapel: Worship\, Prayer`.
5. Add one line under "Unreleased" in `CHANGELOG.md`.

## Done when

- `npm test` passes and runs **all** test files.
- The comma test from step 4 is among them.

## If blocked

Stop and write the question in `NIGHT_REPORT.md`. Follow the class hard rules card.
