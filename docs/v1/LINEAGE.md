# Cordon One V1, local branch

Base main a60607bf5f66b2ccc30cb6df3f1324452c60ca66. The local Model-01 foundation is 47ddb6c26145935567e0a720fc9bb826a12649dd. No release, service change or remote update is implied.

## ADR-004

The unchanged Check 70 failed on 39 legacy files. This branch retires their implementations from the active tree. Every original remains at the base commit and in the Model-01 checkout. A separate verified archive is in /workspace/cordon-one-v1-evidence/legacy.tar.gz. The path and digest list is retired.sha256. Frozen research artifacts, benchmarks and existing production services remain untouched.

Use a separate historical checkout for old experimental builds, RC2 gateway builds and legacy VPS scripts. Those scripts require the retired gateway and redirect C sources and cannot install V1. Do not deploy from this branch. The historical research source can be checked in the original checkout with the following command.

    sha256sum --strict -c ../cordon-one-v1/docs/v1/retired.sha256

Check 70 now passes. Full Cordon-only bootstrap remains blocked by bootstrap/seed.cpp, the C++ intermediate and C++20 compiler dependency in compiler/cordon.cor, and 15 shell orchestration files. The unchanged gate lists the seed and 15 shell files in its count and emits a separate backend warning. The migration path is direct native emission, a Cordon bootstrap chain and a Cordon-authored conformance runner. The historical Python demo mentioned in ADR-004 is external to this worktree. No external frontend has been changed. Subprocess boundaries still include compiler invocation, local filesystem operations, local isolation and integrity checks.
