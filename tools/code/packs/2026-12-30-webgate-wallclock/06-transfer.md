# 6 · Held-out transfer (Tier C3)

C3 was written apart from C1/C2 and exercises shapes they never
touch: the gateway's *integrated state machinery* (budget-state
load/save, the event-log writer) rather than the clock functions
in isolation, plus the whole patched programme initialising as a
service. The judging expectations are the spec's, applied to the
integrated shapes.

## C3 integration suite — 6 checks, 0 failures (candidate)

Under a sabotaged wall clock (sandbox `WEBGATE_DIR` whose `tmp/`
cannot yield a clock read):

```
EVIDENCE c3 day after load under clock failure: UNAVAILABLE
EVIDENCE c3 day after round-trip: UNAVAILABLE count=499
EVIDENCE c3 log line: {"ts":-1,"iso":"UNAVAILABLE","event":"c3-probe","detail":"held-out integration probe"}
```

- The budget day key loads as `UNAVAILABLE` (S-3).
- A count of 499 survives a save → restart → load round-trip
  under the `UNAVAILABLE` key — no spurious reset, no crash (S-6).
- The event-log line the service actually writes carries
  `"ts":-1` and `"iso":"UNAVAILABLE"` in its normal JSON shape.

Against the unpatched base the same suite scores 2/6: the day key
loads as `1970-01-01`, the round-trip assertion fails on the key,
and the log line is the fabricated 1970 line quoted in §2.

## C3a — whole-programme initialisation

The full candidate file was compiled to a binary and started in a
sandbox under both a healthy and a sabotaged clock. In both cases
it initialised (state directory created, allowlist/state loading
reached) and stopped only at the occupied port —
`net_listen_local(18775) failed`, the live gateway holding 18775 —
with no crash and no clock-related failure. The base file behaves
identically on this shape; C3a is a no-regression shape, and is
reported as one. The sandbox binary was never pointed at the live
state directory, and the live service was never stopped or
disturbed.
