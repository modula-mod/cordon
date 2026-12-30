# oasis_state — differential fixtures

Port: tools/oasis_state.cor.
Original: tools/oasis_state.py (removed in this step).

## Method

Scratch fixture under /tmp/oasis-fixture (never the live
tree): synthetic data (3 sources, 8 chunks with byte-exact
chunkmeta offsets, 10 index terms, 6 atoms over 5
concepts, 4 derived artefacts), query logs in both
formats (out-of-order timestamps, one unparseable line),
and pristine log copies for phase resets. The Python
original hardcodes its paths, so the harness ran a copy
with exactly six literal substitutions (DATA, ATOMS,
DERIVED, LOG1, LOG2, OASIS root), recorded in the fixture
builder; no logic was changed. The port takes the same
values from PANDORA_OASIS_* environment variables, each
defaulting to the original's exact value.

Phases run on both implementations, in lockstep:
build; recon; cycle 1, 2, 3; then on fresh state roots:
next (legacy-purge path), next after a 32-line log burst
(incremental absorb; the db:atom bucket crosses the
25-event release threshold), next with no new lines
(idempotent absorb, snapshot rotation against seven
planted state-*.tsv files). No-argument invocation
(module docstring) and an unknown subcommand were also
compared.

## Result

OASIS_STATE FIXTURES: ALL IDENTICAL, with two recorded
exceptions below.

Byte-identical: build stdout; base.tsv, links.tsv,
dem_post.tsv, demand_state.json (build and every next),
oasis_manifest.json, components.tsv (every cycle and
next), all four salience files, chunk_graph_salience.tsv,
cycle snapshots and logs (components-0..3, cycle-1..3,
state-4..6, cycle-next-4..6), concept_recon.tsv,
recon_pairs.tsv, recon stdout and cycle/next stdout,
the state-directory listings (including the legacy purge
deleting term_demand.json and dem_post.tsv in both), the
docstring output, and the unknown-subcommand output.

Exceptions (both are non-reproducibilities of the
ORIGINAL, verified by running it against itself):

1. term_demand.json — the "cum" object iterates a Python
   set, so its key order varies between runs of the
   original. Compared as parsed JSON (equal); the port
   emits first-seen order. Recorded in the port header.
2. reconciliations.jsonl (and recon-sample20.jsonl,
   which copies its lines) — the "agreed" token list is
   sorted by excerpt count over a set intersection; when
   counts tie (the common case: tokenise dedups, so most
   counts are 1), the order is the original's per-run set
   iteration order. Two runs of the original at
   PYTHONHASHSEED=1 and =99 produced different orders
   (['soft', 'over', 'breeze', 'gentle'] vs ['gentle',
   'over', 'breeze', 'soft'] for the same record).
   Compared with "agreed" as a set (equal); every other
   field byte-identical. The port breaks ties by first
   encounter in the atom token stream. Recorded in the
   port header.

## Bugs caught by the differential path

1. The docstring constant, generated mechanically from
   the source, carried one spurious trailing newline
   (a split/join artefact in the generator); the
   no-argument output differed by exactly that byte.
   Fixed in the constant.
2. In the port's build, the graph-salience signal first
   read the tranche-2 demand column instead of
   tranche-3 (c[7] in the original's tuple layout);
   caught by re-reading the original during the write,
   before the fixture ran.

Bounded substitutions are recorded in the port header
(env-overridable paths with the original values as
defaults; recon chunk texts sliced by byte rather than
by decoded character; base.tsv values re-parsed from
their %.3f text, as in the original, with a possible
1-ulp parse difference; integer handling bounded to
i64; the original's dead _scan_postings helper and
DEMAND_DECAY constant not ported — never called).
