# burst fixtures — differential evidence (Language Programme Phase D)

Port: tools/pandora_compress/burst.py to
tools/pandora_compress/burst.cor
(built on runtime/json.cor, tools/pyfmt.cor and
tools/pyjson.cor). Build:

    ./build/cordon build runtime/json.cor tools/pyfmt.cor       tools/pyjson.cor tools/pandora_compress/burst.cor       -o build/burst

Differential (harness /tmp/run_burst_fx.sh, run 2026-12-30
on the VPS). Both implementations replayed the same query
logs against a scripted stub server on loopback port 19873
(raw-socket Python stub, /tmp/stub_server.py) that recorded
the exact request bytes of every request and answered from
a per-case script of [status, body] replies. Compared:
the recorded request bytes (byte-for-byte with cmp), the
latency output files with the ms values normalised (they
are run-dependent in both implementations), and stdout with
wall_s normalised. Five cases:

- mixed log, all 200 — a log with atom and search rows
  interleaved with rows the replayer must skip (an ep of
  fetch, a non-JSON line, an empty q, a row with no q, a
  blank line), plus a non-ASCII q (café) and a q containing
  a quote and a backslash: 4 requests, n=4, errors=0.
- mixed log, limit 2 — the argv limit truncates to the
  first 2 replayable rows.
- 500 on second request — stub script 200/500/200 over 3
  rows: n=3, unavailable_errors=1.
- server down — no stub listening: n=3,
  unavailable_errors=3, latency lines still written.
- no replayable rows — n=0, empty latency file.

Every case matched on request bytes, latency line shapes
and counts, summary line shape and exit code:
BURST FIXTURES: ALL IDENTICAL (modulo the run-dependent
latency values stated below).

Bounded substitutions (also recorded in the port header):
latency VALUES are inherently run-dependent — the port
measures with the runtime now_ms() millisecond clock where
the original uses time.perf_counter(), so the ms numbers
and wall_s differ between runs of either implementation
and the differential compares structure, request bytes,
line shapes and counts, not the ms numbers. The
User-Agent request header is the literal
Python-urllib/3.12, the default of the CPython 3.12 urllib
that produced these fixtures (the original sends its own
CPython version there). Redirects are not followed by the
port (urllib follows 3xx with a Location); error statuses,
refusals and 200s behave identically. The 30-second
urlopen timeout has no equivalent in the runtime net_*
builtins.
