# gen_unfamiliar fixtures — differential evidence (Language Programme Phase B)

Port: `tools/bleed/gen_unfamiliar.py` → `tools/bleed/gen_unfamiliar.cor`.
Build:

```
./build/cordon build runtime/json.cor tools/certification/pyrandom.cor \
  tools/pyfmt.cor tools/pyjson.cor tools/ace/ace_shape.cor \
  tools/ace/ace_genlib.cor tools/bleed/gen_unfamiliar.cor \
  -o build/gen_unfamiliar
```

Differential (run 2026-12-30): the Python ran in a scratch dir
(writing beside itself, as it does); the port ran with the output
path as argv[1]. The generated `eval_unfamiliar.json` and stdout
(`wrote eval_unfamiliar.json: 54 cases, 62 claims` + the Counter
repr `Counter({'PROVEN': 34, 'CONTRADICTED': 17, 'UNKNOWN': 6,
'TESTING': 5})`) are byte-identical — and the generated file is
also byte-identical to the committed `tools/bleed/eval_unfamiliar.json`,
so the sealed unfamiliar set re-derives exactly from the port.

Bounded difference: the Python derives its output path from its
own file location; the port takes the path as an argument (the
printed summary names the file literally in both).
