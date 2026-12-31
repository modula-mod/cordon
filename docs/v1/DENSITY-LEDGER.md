# Cordon Density Ledger — density vs capability, append-only

The Ratchet Guardian's public record for the Density Engines Programme.
One line per registration/submission. A number not in this ledger does
not exist for showcase purposes (programme gate G-D7). Densities are
stored density (unique learned params / true stored bytes, all
metadata counted) unless a line names a resident or generated figure,
which is then reported as a second labelled number, never merged
(Mission-03 counting: unique learned / stored / resident / generated
are independent counts).

## Programme target (registered 2026-12-31, by Andrei's order 01:10 GMT)

```
TARGET | first CAPABILITY-PRESERVING accepted artefact in the 20-50 params/byte band (the Pandora ladder's first rung) | counting: Mission-03 (unique learned / stored / resident / generated, independent) | tolerances: as registered in docs/v1/RATCHET-GUARDIAN.md, unchanged | INT4-class results (~2 params/byte) are waypoints in this ledger, not the destination | if candidates stall below the band, this ledger records the stall as a curve (the boundary map), not a verdict
```


Programme note on entry s90163-int4clip-g64 (registered 2026-12-31): the
quantisation programme also reports an ENT1 entropy form of this same
candidate at 2.0020 params/byte. That figure appears in this ledger ONLY
as part of this REJECTED candidate, with its capability failure beside it
(battery 0/50, held-out NLL delta +3.12): it is not an accepted density,
not a waypoint, and must never be quoted without the rejection.

## Entries

```
date | id | engine | claim | stored_bytes | params_per_byte | battery_neural | heldout_nll | loss_delta_vs_accepted | verdict | parent_id
```
2026-12-31T01:40:16Z | s90163-fp32-genesis | guardian-selftest | b | 78772468 | 0.2499868355019675 | 1 | 3.3222787414670156 | - | GENESIS-ACCEPTED | -
2026-12-31T01:42:58Z | s90163-int8-bcq | quantisation-curve | b | 20616001 | 0.9551842765238515 | 1 | 3.3219109375989224 | -0.0003678038680932083 | ACCEPTED | s90163-fp32-genesis
2026-12-31T01:45:58Z | s90163-int8g512 | quantisation-curve | b | 18293655 | 1.0764431711432187 | 2 | 3.323224462799961 | 0.0013135252010387788 | ACCEPTED | s90163-int8-bcq
2026-12-31T02:04:42Z | s90163-int2maxabs-bad | guardian-selftest | b | 2793533 | 7.049166771969402 | 0 | 128.89391766884026 | 125.5706932060403 | REJECTED | s90163-int8g512
2026-12-31T02:24:28Z | s90163-int4clip-g64 | quantisation-curve | b | 9919882 | 1.9851123229086798 | 0 | 6.442954102817581 | 3.11972964001762 | REJECTED | s90163-int8g512
2026-12-31T02:24:58Z | s90163-int4clip-g32 | quantisation-curve | b | 11441007 | 1.7212 | 0 | 6.460371304642403 | 3.137146841842442 | REJECTED | s90163-int8g512
2026-12-31T02:24:58Z | s90163-int4clip-g128 | quantisation-curve | b | 9039564 | 2.1784 | 0 | 6.4450355878693575 | 3.1218111250693965 | REJECTED | s90163-int8g512
2026-12-31T04:13:52Z | s90163-comp-head2-int4maxabs-g16f16-ent1 | composition | b | 11870358 | 1.658928905092837 | 0 | 3.386327718492333 | 0.06310325569237163 | REJECTED | s90163-int8g512
2026-12-31T07:15:16Z | s90163-vp-store | virtual-parameters | a | 20629033 | 0.9545808569892733 | 1 | 3.3219109375989224 | -0.0013135252010387788 | REJECTED | s90163-int8g512
2026-12-31T10:04:33Z | s90163-int4maxabs-g16-f16scales | pandora-adaptive | b | 11524886 | 1.708657248323324 | 0 | 3.3718900709921003 | 0.048665608192139054 | REJECTED | s90163-int8g512
2026-12-31T10:05:23Z | s90163-mixg-f50 | pandora-adaptive | b | 13006381 | 1.5140322277196092 | 0 | 3.3854873129535994 | 0.062262850153638194 | REJECTED | s90163-int8g512
2026-12-31T10:06:29Z | s90163-int4lloyd-g32 | pandora-adaptive | b | 12193866 | 1.6149168770593345 | 0 | 3.4126691438753936 | 0.08944468107543235 | REJECTED | s90163-int8g512
2026-12-31T10:07:26Z | s90163-mix-a54 | pandora-adaptive | b | 13721763 | 1.4350983907825838 | 1 | 3.4569619491162196 | 0.13373748631625837 | REJECTED | s90163-int8g512
