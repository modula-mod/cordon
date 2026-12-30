# 9 · Rollback

The patch has not been applied anywhere, so rollback is currently
vacuous — there is nothing to reverse. If a human approves and
lands it, the exact reversal is `09-rollback.patch` (the mechanical
reverse of `01-diff.patch`, generated with `git diff -R` from the
same base):

```
git apply 09-rollback.patch   # restores tools/webgate.cor to
                               # sha256 b27cb8e7845cd4a2b933ca9a4272704fb2bc33b66700859d5c3b5cb137393256
```

No data migration is involved in either direction: the state
file's day key simply becomes a different string, and log lines
already written are append-only history in both versions.
