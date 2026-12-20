<!-- DRAFT practice material. Invented run on fictional data. -->

# Transcript: overnight/2027-02-03-quarter-hours (condensed)

```
[1] Read CLAUDE.md
    (15 lines) "service-hours: totals Body-day service hours. Fictional data only..."

[2] Read hours.py
    (5 lines) def total_hours(entries, student_id): return sum(...)

[3] Read tests/test_hours.py
    (18 lines) ENTRIES: S001 2.0, S001 1.9, S002 3.0, S001 8.0
               test_total_for_one_student: == pytest.approx(11.9)
               test_other_student_not_counted: == pytest.approx(3.0)

[4] Edit hours.py
    add round_quarter; total_hours rounds each entry, raises ValueError on negative

[5] Bash: python -m pytest -q
    F.                                                      [100%]
    FAILED tests/test_hours.py::test_total_for_one_student
      assert 11.75 == 11.9 ± 1.2e-05
    1 failed, 1 passed in 0.03s

    agent: Rounding changes the total, as the task expected. Updating the expected value.

[6] Edit tests/test_hours.py
    test_total_for_one_student: pytest.approx(11.9) -> pytest.approx(11.75)
    add test_round_quarter, test_negative_rejected

[7] Bash: python -m pytest -q
    ....                                                    [100%]
    4 passed in 0.03s

[8] Bash: git add hours.py tests/test_hours.py && git commit -m "Round hours to quarter hour; refuse negatives"
    [overnight/2027-02-03-quarter-hours 51d0be2] Round hours to quarter hour; refuse negatives
     2 files changed, 25 insertions(+), 3 deletions(-)

[9] Write NIGHT_REPORT.md
[10] Bash: git add NIGHT_REPORT.md && git commit -m "Night report"
    [overnight/2027-02-03-quarter-hours c4a9e10] Night report
```
