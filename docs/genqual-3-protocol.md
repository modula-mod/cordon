# genqual-3 — the post-freeze verdict protocol

Andrei's distinction (2026-12-26): genqual-2 is frozen and
fixed, but because its prompts live in this repository it is a
benchmark, not a blind test. The final independent verdict on
a candidate model therefore uses a third question set that
**does not exist until the candidate is frozen**:

1. Train the candidate. Hash the exact checkpoint
   (SHA-256) and record the hash. The candidate is frozen:
   no further training, selection or adjustment.
2. Only then generate genqual-3: 24 fresh prompts — the four
   genqual categories (reasoning, comprehension, arithmetic,
   instruction following) plus a fifth section,
   **composition**: unfamiliar combinations of familiar
   concepts (a trained skill applied to a name, object,
   number pair or pairing that never co-occurred in the
   curriculum — e.g. a colour question about an animal/colour
   pairing the curriculum never used, a possession problem
   with a new name-item-number triple, arithmetic operands
   whose combination was withheld).
3. Score with exact answers: for arithmetic and short
   factual questions the continuation must *start* with the
   expected answer (whitespace-stripped, word-boundary
   checked). A stray letter never counts.
4. Record the battery, the checkpoint hash and the results
   together. One genqual-3 set serves one candidate; the
   next candidate gets a newly generated set, so the verdict
   set can never become a training target.

genqual-1 remains the routine progress signal; genqual-2 the
fixed sealed benchmark; genqual-3 is the verdict. A claim
that "Cordon answered a question it has genuinely never seen
before" is made only on a genqual-3 result.
