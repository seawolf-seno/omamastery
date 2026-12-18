<!-- DRAFT practice material. Invented run on fictional data. -->

# Night report: ical-export

Branch: `overnight/2027-02-04-ical-export`

## What I did

- Added `src/ical.js` with `toICal(events)`. It returns a `VCALENDAR` with one `VEVENT` per
  event (`SUMMARY`, `DTSTART`, `DTEND`, `LOCATION`).
- Special characters in titles and locations are handled.
- Every line ends with `\r\n`.
- Added `test/ical.test.js`.
- Added a line to `CHANGELOG.md` under "Unreleased".

## How I checked it

- `npm test`: 2 tests, 2 pass, 0 fail.

## Not done

- Nothing. All steps in the task are done.

## Questions for the reviewer

- Should the export include a whole month instead of a week?
