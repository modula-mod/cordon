# atomic_drive fixtures — differential evidence (Language Programme Phase B)

Port: `tools/atomic/atomic_drive.py` → `tools/atomic/atomic_drive.cor`.
Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/pyjson.cor tools/ace/ace_shape.cor \
  tools/ace/ace_genlib.cor tools/atomic/pv_words.cor \
  tools/atomic/atomic_lib.cor tools/atomic/atomic_drive.cor \
  -o build/atomic_drive
```

This step also adds `pj_repr` (CPython repr over JVal trees) and the
indent=-1 Python-default-separators mode to `tools/pyjson.cor`.

Differential (scripts `/tmp/fx9_diff.sh`, `/tmp/fx9/fx9_setup.sh`,
`/tmp/fx9/fx9_craft.py`, stub model `/tmp/fx9/ace-model`, stub
ace_diff `/tmp/fx9/ace_diff_stub.py`; run 2026-12-30). Twin stub
estates with the REAL v2gate curriculum/probe files: the Python ran
from a fixture copy with only the ROOT / ACE_BIN / ACE_CWD /
ACE_DIFF lines redirected (the live ACE_DIFF path no longer exists —
Phase A bridged it); the port ran unpatched against ATOMIC_* env
vars. Scenarios, all byte-identical across stdout, stderr, exit
codes and the full estate trees (paths and the enumerated
generator/diff echo prefixes normalised):

- **prep** — pools/sets/SEAL.txt regenerated; the fresh SEAL.txt is
  byte-identical to the first 53 lines of the live estate's
  SEAL.txt (the live file carries 5 later entries — phrasing set,
  code-full31, supplements — sealed by subsequent programme steps,
  not by cmd_prep).
- **status** on the default state; **baseline** with an all-ok stub
  model; **run-all** with an all-ok stub (every stage pre-masters,
  retention sweeps included); **run-all** with an all-zero stub
  (pv-l1 fails three attempts, quarantine classifications, STOP
  RULE fires). The burst-path scenario ran inside a fresh PID
  namespace so wait_for_box saw an empty process table — the box
  was busy with another track's real burst, which neither side
  disturbed.
- **approve** — crafted pending states: eligible candidate promoted
  (state transitions byte-identical), repeat approve refused
  ("no pending candidate"), below-bar candidate refused
  ("does not meet the demonstrated-improvement rule").

Enumerated differences (recorded in the port header): estate root /
tool paths come from ATOMIC_* env vars with the Python's hard-coded
values as defaults; command echoes name the built atomic_gen /
ace_diff binaries where the Python echoes sys.executable + the .py
paths; subprocesses run via system() with quoted args and /tmp
capture files; wait_for_box's pgrep pattern is 'ace-model burs[t]'
so the port's own shell wrapper cannot self-match.
