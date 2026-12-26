# Generation quality battery 2 — genqual-2 (SEALED)

The independent audit battery (Andrei, 2026-12-26): a second,
sealed set of unseen prompts so that repeated evaluation
against genqual-1 does not itself become the target. Same
doctrine as evalproto-1's audit corpus: genqual-2 is run
rarely, for independent verification of a claimed capability
jump — never for routine scoring, model selection or
promotion decisions.

Rules:
- Never trained on; the curriculum generator excludes its
  fragments by construction and by self-check.
- Not used to select checkpoints. A genqual-1 improvement is a
  claim; a genqual-2 run is the audit of that claim.
- Prompts and expected answers below are frozen as genqual-2.

## Reasoning
1. `Emma has five pencils. She gives two to Oliver. Emma now has` → `three`
2. `The bottle is in the bag. The bag is on the ship. The bottle is on the` → `ship`
3. `If the bell rings, the lesson ends. The bell rang, so the lesson` → `ended`
4. `Mia is younger than Zoe. Zoe is younger than Ava. The youngest of the three is` → `mia`

## Comprehension
5. `The fox was red and very quick. What colour was the fox? The fox was` → `red`
6. `Jack hid a coin under the stone. What did Jack hide under the stone? He hid a` → `coin`
7. `The wind blew all night, so the tree fell down. Why did the tree fall? Because the` → `wind`
8. `Nora sold her bicycle in spring. In summer she bought a boat. What did Nora buy in summer? She bought a` → `boat`

## Arithmetic
9. `Four plus five equals` → `nine`
10. `Seven and two make` → `nine`
11. `Nine take away three leaves` → `six`
12. `Half of eight is` → `four`

## Instruction following
13. `Say the word peace. The word is` → `peace`
14. `Repeat after me: the river runs cold. The river runs` → `cold`
15. `Answer with the word no. The answer is` → `no`
16. `Finish the word: silen` → `ce`
