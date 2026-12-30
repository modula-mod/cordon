# build_pidx — differential fixtures

Port: tools/pandora_compress/build_pidx.cor.
Original: tools/pandora_compress/build_pidx.py
(removed in this step).

## Method

Scratch fixture under /tmp/pack-fixture/pidx: the five
serving files in their production record formats
(ATOM|id=..|concept=..|pos=.., LINK|from=..|rel=..|to=..,
TERM|.., C|.., SRC|..), packed at PCAPX_BLOCK=200 so
every file spans several blocks. The atoms file carries
30 atoms over 6 concepts and five LINK records covering
every resolution path (term: target, w1913: target
resolving through id_concept, missing from-id,
unresolvable w1913: target, plain name). The chunkmeta
file carries a 407-byte non-C filler line that occupies
a block of its own, so meta_block_start_ord contains a
null entry ([0, null, 4] in the proven output).
build_pidx was run by both implementations on the same
pack file (the pack itself was also produced
byte-identically by both pack implementations; see
pack_fixtures.md).

## Result

BUILD_PIDX FIXTURES: ALL IDENTICAL.

- The .pidx output is byte-identical (1,811 bytes):
  concept_block, atoms_block_start_ord, links
  ({3: [breeze], 4: [concept04], 6: [plainname]} —
  the two dead links correctly absent), term_loc,
  meta_block_start_ord with its null, meta_line_off,
  meta_line_len, and all counts (30 atoms, 6 concepts,
  3 links, 20 terms, 12 chunks, 3 sources).
- Stdout byte-identical except the output path, an
  invocation argument ("PIDX DONE <path> 1811").

Bounded substitutions are recorded in the port header
(blocks decompressed once and held — memory profile
differs, outputs identical; byte-wise text handling,
equivalent on this data; malformed input exits 1 with
a message after the same stdout prefix instead of a
traceback).
