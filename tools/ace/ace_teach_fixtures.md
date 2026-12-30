# ace_teach port — differential fixtures (Language Programme Phase B)

Port: `tools/ace/ace_teach.cor`, from `tools/ace/ace_teach.py`.
Candidates are JSONL; verification mirrors the Python
`verify_candidate` (closed form, equation audit, derivation
presence, no-leak, conclusion checks) with its exact reason
strings.

Method: the Python original and the port ran on the in-tree
recorded candidate files into twin directories; admitted TSV,
report, stdout, stderr and exit code compared byte-for-byte.

| Case | Result |
| --- | --- |
| `tools/ace/teacher_candidates.jsonl` | identical; the admitted TSV and report are also byte-identical to the committed `teacher_admitted.tsv` / `teacher_report.txt` |
| `tools/ace/teacher_negative.jsonl` | identical; the report is also byte-identical to the committed `teacher_negative_report.txt` |

Divergence class (Phase A pattern, bounded and stated):
argparse usage text is the port's own (exit code 2 preserved);
a candidate line missing a required key, or a malformed JSON
line, aborts with the port's message and exit 1 where Python
raises (traceback, exit 1). The report's question truncation is
100 bytes (Python: 100 code points — identical on the ASCII
domain of the recorded candidates).
