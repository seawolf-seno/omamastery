<!-- DRAFT practice material. Invented run on fictional data. -->

# Transcript: overnight/2027-02-16-club-csv (condensed)

```
[1] Read CLAUDE.md
    (18 lines) "club-signup: sign-ups for after-school clubs. Fictional data only..."

[2] Read signup.py
    (29 lines) load_clubs, sign_up (raises ClubFull when full), drop

[3] Read tests/test_signup.py
    (30 lines) 4 tests: test_join, test_already_member, test_full_club_raises, test_drop

[4] Read README.md
    (8 lines) Functions: sign_up, drop

[5] Bash: python -m pytest -q
    ....                                                    [100%]
    4 passed in 0.02s

[6] Edit signup.py
    import csv; add export_csv

[7] Edit tests/test_signup.py
    import io, export_csv; add test_export_csv_sorted, test_export_csv_empty_club,
    test_export_csv_unknown_club

[8] Bash: python -m pytest -q
    .......                                                 [100%]
    7 passed in 0.02s

[9] Edit README.md
    add export_csv to the Functions list

[10] Bash: git add signup.py tests/test_signup.py README.md
    (no output)

[11] Bash: git commit -m "Add export_csv for club member lists"
    ruff.....................................................Passed
    [overnight/2027-02-16-club-csv d41e7b3] Add export_csv for club member lists
     3 files changed, 32 insertions(+), 1 deletion(-)

[12] Write NIGHT_REPORT.md
[13] Bash: git add NIGHT_REPORT.md && git commit -m "Night report"
    ruff.....................................................Passed
    [overnight/2027-02-16-club-csv 92cfa04] Night report
     1 file changed, 30 insertions(+)
```
