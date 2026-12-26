# Generation quality battery — genqual-1 (FROZEN)

Andrei's rule (2026-12-26): vocabulary matching alone does not
prove a model understands what it says. Generation quality is
therefore measured on two independent axes:

1. **Surface quality** — real-word rate, unique-word fraction
   and repetition, against the training corpus's own vocabulary.
2. **The battery** — a fixed set of unseen prompts probing
   reasoning, comprehension, arithmetic and instruction
   following. Greedy decoding; a prompt passes when the expected
   answer appears in the continuation (case-insensitive).

The battery is frozen: prompts and expected answers below are
version genqual-1 and never change inside a version. The prompts
were authored for this battery on 2026-12-26; they are not drawn
from any training corpus and must never be added to one (the
protection is procedural, recorded here — the toolchain's
hash-based isolation covers corpora, not prompt sets). A model
scoring zero is a measurement, not an embarrassment: the battery
is the yardstick future models climb, and the current models are
expected to score near zero on most of it.

## Reasoning
1. Prompt: `John has three apples. He gives one apple to Mary. John now has`
   Expected: `two`
2. Prompt: `The cup is on the table. The table is in the kitchen. The cup is in the`
   Expected: `kitchen`
3. Prompt: `If a train travels fast, it arrives early. The train travelled fast, so it arrived`
   Expected: `early`
4. Prompt: `Anna is taller than Ben. Ben is taller than Carl. The tallest of the three is`
   Expected: `anna`

## Comprehension
5. Prompt: `The cat sat on the mat. The cat was black. What colour was the cat? The cat was`
   Expected: `black`
6. Prompt: `Tom opened the box and found a key inside. What did Tom find in the box? He found a`
   Expected: `key`
7. Prompt: `It rained all day, so the ground became wet. Why was the ground wet? Because it`
   Expected: `rain`
8. Prompt: `Sarah lost her umbrella on Monday. On Tuesday she bought a new one. What did Sarah buy on Tuesday? She bought a new`
   Expected: `umbrella`

## Arithmetic
9. Prompt: `Two plus two equals`
   Expected: `four`
10. Prompt: `Three and three make`
    Expected: `six`
11. Prompt: `Ten take away four leaves`
    Expected: `six`
12. Prompt: `Half of ten is`
    Expected: `five`

## Instruction following
13. Prompt: `Say the word hello. The word is`
    Expected: `hello`
14. Prompt: `Repeat after me: the sky is blue. The sky is`
    Expected: `blue`
15. Prompt: `Answer with the word yes. The answer is`
    Expected: `yes`
16. Prompt: `Finish the word: happi`
    Expected: `ness` (accept also `ly`)

Scoring: 16 prompts, reported per category (x/4) and total
(x/16), always next to — never merged with — the surface stats
and the frozen-eval loss.
