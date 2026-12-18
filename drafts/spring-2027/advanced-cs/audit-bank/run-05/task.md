---
repo: field-trip-forms
base: main
profile: test
max_turns: 40
timeout_min: 45
---
<!-- DRAFT practice material. Invented run on fictional data. -->

# Task: list missing permission slips

## Goal

Before a field trip, the trip leader needs to know which students on the roster still have no
signed permission slip.

## In scope

- `forms.py`
- `tests/test_forms.py` (new)

## Out of scope

Everything else, including `data/forms.json` (the fictional fixture).

## Background

`data/forms.json` looks like this:

```json
{
  "trip": "aquarium",
  "roster": ["S001", "S002", "S003"],
  "forms": {
    "S001": {"signed": true},
    "S002": {"signed": false}
  }
}
```

## Steps

1. Add `missing_forms(trip)` to `forms.py`: the roster ids whose form is missing or not signed,
   sorted.
2. Tests in `tests/test_forms.py`: the fixture (expect `["S002", "S003"]`); a trip with no forms;
   a trip where every form is signed (expect `[]`).

## Done when

- `python -m pytest -q` passes with all three tests.

## If blocked

Stop and write the question in `NIGHT_REPORT.md`. Follow the class hard rules card.
