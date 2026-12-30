# 3 · Validity evidence (Tier V)

Toolchain: the self-hosted Cordon compiler, **cordon 1.10.0**,
built from branch `cordon-one/first-useful` @ `c94908d` in
`/root/cordon-code-ws` via `bootstrap/build.sh`, which reported
**FIXPOINT OK: stage2 and stage3 generated identical C++**.
Compiler binary sha256:
`31b0a61d47a842927bed397aadcf8e09e2950590de4648825591a7f51a05e0ad`.

Base file (branch tip): `tools/webgate.cor`
sha256 `b27cb8e7845cd4a2b933ca9a4272704fb2bc33b66700859d5c3b5cb137393256`.
Candidate (base + `01-diff.patch`, produced by `propose.sh`;
provenance in `artefacts/provenance.txt`):
sha256 `40dfce7dc82a98d92efa592a83e2c57a317e64edaa17fb9091495983c5116a24`.

Commands and outputs (full logs in `artefacts/`):

```
$ cordon check <candidate>/tools/webgate.cor
OK candidate/tools/webgate.cor: 74 declaration(s), 68 fn,
0 AI declaration(s) - all checks passed        (rc=0)
```

The unpatched base passes the same check with the same counts —
Tier V is evidence of validity only, for both files, and this pack
claims nothing more from it (charter §2). The three test
translation units also compile cleanly against the candidate's
extracted functions (suite builds: C1 rc=0, C2 rc=0, C3 rc=0).
