# ace_profile port — differential fixtures (Language Programme Phase B)

Port: `tools/ace/ace_profile.cor`, from `tools/ace/ace_profile.py`.
Float formatting is CPython's via `tools/pyfmt.cor`; the profile
and plan JSON are emitted via `tools/pyjson.cor`
(json.dumps(indent=1, sort_keys=True)).

Method: the Python original and the port ran on a recorded
synthetic probe-scores TSV (101 rows: five families covering
ability edges 0, 1, 2 and 5, unmeasured levels, a level measured
only above a gap, plus two short junk rows the parser skips)
into twin directories; stdout (the accuracy table), the
profile JSON, the plan JSON, stderr and exit code were compared
byte-for-byte.

| Case | Result |
| --- | --- |
| scores TSV → table + profile.json + plan.json | identical (whole twin dirs) |

The plan produced from this fixture was also the plan used for
the ace_gen mix fixtures (ace_gen_fixtures.md), so the
profile → mix chain is covered end to end.

Divergence class (Phase A pattern, bounded and stated):
argparse usage text is the port's own (exit 2 preserved); a
score row whose level/ok fields are not integers aborts with
exit 1 where Python raises ValueError (traceback, exit 1).

The differential caught one real bug in the port's first draft:
the edge marker in the table must use the family's FINAL edge
(the Python formats the row after its levels loop), not the
edge as it stood at each level — fixed and re-proven above.
