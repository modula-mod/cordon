# Release measurement pack — Cordon One V1 s90163 (rehearsal) (step 90163)

Generated 2026-12-29 23:33 GMT by tools/release/measure_pack.py.

- model.cinf sha256 `6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38`
- checkpoint manifest sha256 `802001d1d64c2178e3c926351a55bdb474dbf0e9c1cb7cb86db1092ad6ef83b7`
- parameters: 19692080
- training tokens (cursor): 19604602
- FP32 weights: 78772468 B -> int8 artefact: 20616001 B (ratio 0.2617)
- serving RSS: f32 317144 KB, bcq 179360 KB (servegen load path, /usr/bin/time -v)

## Strict battery (paired)

| mode | FP32 | int8 round-trip | delta |
|---|---|---|---|
| neural | 1/50 | 1/50 | +0 |
| neural-think | 1/50 | 1/50 | +0 |
| model01-assisted | 9/50 | 9/50 | +0 |
| workspace | 18/50 | 18/50 | +0 |

## ACE probes (paired)

| set | FP32 | int8 round-trip | delta |
|---|---|---|---|
| gen-pv-l1 | 0/60 | 1/60 | +1 |
| code-var | 0/16 | 0/16 | +0 |
| phrasing-pv-l1 | 1/60 | 1/60 | +0 |

## Scoreboard row

```
| Cordon One V1 s90163 (rehearsal) (step 90163) | neural 1/50 - think 1/50 - tool-assisted 18/50 | 19692080 | 19604602 | artefact 20616001 B int8, serving RSS 175.2 MiB | measured by release pack 2026-12-29 23:33 GMT; manifest 802001d1d64c |
```

Samples: samples-f32.txt (checkpoint) and samples-bcq.txt (artefact), verbatim.
