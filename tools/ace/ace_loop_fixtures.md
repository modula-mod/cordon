# ace_loop port — differential fixtures (Language Programme Phase B)

Port: `tools/ace/ace_loop.cor`, from `tools/ace/ace_loop.py`.
The loop is an orchestrator: the differential therefore runs
the full loop against a deterministic stub `ace-model` (probe
emits score rows at fixed ok-rates; burst freezes a stub
checkpoint), the REAL built ace_gen / ace_profile / ace_diff
binaries, minimal gate fixtures (three small house-TSV files)
and the in-tree certification forms. Both implementations ran
with identical environments into the same workdir path in turn;
stdout, stderr, exit codes and the ENTIRE workdir tree —
including `ace_state.json` — were compared byte-for-byte.

| Case | Result |
| --- | --- |
| `init` + `iterate` with the stub improving (STUB_MODE=up) | identical; verdict ADVANCED, lineage and state byte-identical |
| `init` + `iterate --teacher <file>` with the stub regressing (STUB_MODE=down) | identical; verdict QUARANTINED with the full regression list, burst moved to quarantine/, state byte-identical |

Divergence class (Phase A pattern, bounded and stated):
subprocesses run through the shell with single-quoted
arguments (Python used exec argv; identical on this tool's
argument domain); the OMP thread defaults use shell `:-`
(unset-or-empty) where Python's setdefault is unset-only;
argparse text is the port's own (exit 2 preserved); `lr` stays
a string end-to-end exactly as in the Python (argparse default
`"0.0001"` is a string, and the state JSON stores it as one).
