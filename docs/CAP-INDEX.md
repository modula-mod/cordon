# CAP Index (.cidx) — a persistent companion index for CAP v2 packs

Status: built and measured 2026-12-27 (scratch tree `cap-index`;
tool `tools/capidx.cor`). The frozen CAP v2 pack and its reader
(`tools/cap2.cor`) are untouched — the index is a separate file
that sits beside a `.cap2` pack and is bound to it by hash.

## Why

`cap2 get --concept <term>` answers a lookup by scanning the
pack's entire sense section — 82,651 concept entries, each name
decoded and every ordinal list walked — and the process loads the
whole 9,480,573-byte pack per invocation. Acceptance measured
p50 4 ms / p95 5 ms for the block decode inside a warm process,
but the sense scan is O(concepts) per lookup and grows linearly
with the store. Library v2 grows the store ~10×; the scan would
grow with it.

## What the index holds

A `.cidx` file has four sections after its header:

- **Header** — magic `CIDX`, the pack's SHA-256 (over the whole
  `.cap2` file), the pack's byte length, the pack's internal
  source SHA-256, and atom/concept/link counts.
- **Anchors + names** — concepts sorted bytewise, front-coded in
  blocks of 128 (each name stored as a shared-prefix length plus
  a suffix). An anchor table holds each block's first name, its
  offset in the names section, and the pack offset of its first
  sense entry. Each entry also stores the delta to its sense
  entry's pack offset — zigzag-coded, because sense offsets are
  not monotonic in name order, so the delta is signed — and its
  ordinal count. A headword lookup
  binary-searches the anchors (647 blocks), decodes at most 128
  front-coded entries, then reads exactly one sense entry from
  the pack — no scan.
- **Edges by source (EF)** — the pack's LINK records (synonym
  edges) in source-atom order, anchor-resynced every 256 edges
  (an anchor chunk stores its first key absolutely). Payloads:
  a target atom ordinal, or a `term:` string.
- **Edges by target (ER)** — the atom-to-atom edges re-sorted by
  target atom, same framing, for the reverse direction of the
  one-hop synonym expansion.

Atom-id lookup (`w1913:<loc>:<term>`) needs no index section: it
binary-searches the pack's own block directory on `first_loc`,
decodes only the candidate block's meta stream to confirm
(loc, term), then decodes that one block.

## Integrity

Every lookup first verifies: file length equals the recorded
pack length, SHA-256 of the pack bytes equals the recorded hash,
and the pack's internal source hash equals the recorded one. Any
mismatch is a refusal (`CAPIDX REFUSED`), never a best-effort
answer. The index itself is structurally checked before any
field is trusted: a file shorter than the 177-byte minimum
header, a wrong magic, non-monotonic section offsets, offsets
beyond the file length, or non-positive counts are all refused
up front, so a truncated or garbled index is rejected cleanly
rather than misread. A sense entry whose name or ordinal count disagrees with
the index entry is likewise treated as divergence and reported
as a miss-with-cause in check mode (the correctness gate would
fail loudly).

## Semantics preserved

- Concept lookup returns exactly the atoms `cap2 get` returns,
  as reconstructed `ATOM|...` lines, in ordinal order.
- Synonym lookup is the one-hop expansion over LINK edges, both
  directions: the concept's atoms, plus atoms linked to or from
  them, plus all atoms of any concept named by a `term:` edge
  target. Emitted in ordinal order.
- The correctness gate (`capidx check`) compares the indexed
  paths against brute-force linear scans over the text store on
  1,000 randomised lookups (concept hits and misses, atom-id
  hits and misses, synonym expansions) and demands byte-identical
  output on every one.

## Limits, honestly

- The Cordon runtime reads whole files only (`read_file`), so a
  lookup process still loads the pack bytes; the index removes
  the O(N) *scan and parse*, not the file read. Block-level
  decode was already bounded in v2 and stays bounded.
- The index duplicates no payload data — only names, offsets,
  counts and edges — but it is not free; its size is measured
  and reported next to the store's, per CBC accounting rules.
