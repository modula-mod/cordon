# probe_eval fixtures — differential evidence (Language Programme Phase D)

Port: tools/pandora_compress/probe_eval.py to
tools/pandora_compress/probe_eval.cor
(built on runtime/json.cor, tools/pyfmt.cor and
tools/pyjson.cor; the tokeniser, IGNORE set, def_target
logic and ask() fallback chain mirror the Python original
directly — pandora_client.cor implements the same query
understanding, but pandora_ask differs from this evaluator
in two load-bearing ways: it has an era gate the evaluator
does not, and it folds UNAVAILABLE into the chain where the
evaluator aborts the probe at once. The port therefore
carries its own copy of the chain, proven equivalent
below). Build:

    ./build/cordon build runtime/json.cor tools/pyfmt.cor       tools/pyjson.cor tools/pandora_compress/probe_eval.cor       -o build/probe_eval

Differential (harness /tmp/run_probe_fx.sh, run 2026-12-30
on the VPS). Both implementations ran the same 15-probe
file against a scripted stub server on loopback port 19874
(raw-socket Python stub, /tmp/stub_server.py) that recorded
the exact request bytes of every request and answered from
a 19-entry script of [status, body] replies. Compared:
stdout byte-for-byte (it carries no timings), the latency
files with the ms values normalised (run-dependent in both
implementations), and the recorded request bytes
byte-for-byte. The 15 probes exercise:

- all four definition shapes (define X, meaning of X,
  what is X, what does X mean) with atom hits, an
  atom-empty to search fallback, and a source-mismatch
  FAIL;
- the general chain: first-pass hit, first-two-terms
  retry hit, longest-term retry hit, and the
  first-longest tie rule (aa bbbb cccc resolves to bbbb —
  proven by the recorded request bytes, not just the
  verdict);
- dedup of repeated terms and the reduced == q1 skip
  (zymotic zymotic disease makes exactly one request);
- a hyphenated token (well-known sayings);
- an all-stopword question (what is the) that makes no
  request and abstains;
- ABSTAIN probes that pass on kind none and fail on a hit;
- malformed probe lines (2 and 4 tab-separated fields);
- UNAVAILABLE by HTTP 500 mid-chain (aborts the probe, no
  fallback) and by a 200 response whose body is not JSON.

Scripted-run verdicts, identical on both sides:
ANSWERABLE 6/8, ABSTAIN 3/5, UNAVAILABLE 2, with all 19
recorded requests byte-identical. A second run with no
server listening also matched byte-for-byte (12 probes
UNAVAILABLE, the no-request probe still abstains):
PROBE_EVAL FIXTURES: ALL IDENTICAL (modulo the
run-dependent latency values stated below).

Bounded substitutions (also recorded in the port header):
latency VALUES are inherently run-dependent — the port
measures with the runtime now_ms() millisecond clock
where the original uses time.perf_counter(), so the
differential compares request bytes, latency line shapes
and counts, verdict lines and summaries, not the ms
numbers. The User-Agent request header is the literal
Python-urllib/3.12, the default of the CPython 3.12 urllib
that produced these fixtures. Redirects are not followed
(urllib follows 3xx with a Location); chunked responses
are not decoded (the stub and the real service answer
with a Content-Length); the 30-second urlopen timeout has
no net_* equivalent. Tokenisation is byte-oriented:
non-ASCII letters are not case-folded (the fixture probes
use lower-case non-ASCII only). A response body that is
valid JSON but not an object, or whose hits field is not
a list, crashes the original; the port treats it as
UNAVAILABLE or as an empty result respectively. The
latency file is written at the end of the run where the
original writes and flushes per request; the final bytes
of a completed run are identical.
