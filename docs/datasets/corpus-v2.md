# Corpus v2 — Additions for Cordon One (CORDON REFINEMENT 01, Task B)

Prepared 2026-12-29 on the VPS staging area **`/root/cordon-data-v2/`**.
Nothing in the live trainer's tree (`/workspace/cordon-one-v1`), its dataset
files, or the frozen legacy processes was touched. No training was run.

## How the V1 corpus was built (inventory summary)

- Tokenizer: BPE-768 (512 merges), loaded by `m01_tok()`
  (`one/model01_inputs.cor`) from
  `experiments/exp_foundation_cor/essence_v1_student.cfnd`; merges sha256
  `0fda5a1b079480553fbb6bb5ed57ccd1e6a2685d260ce6f6932fd20333ef9abc`.
  Every `.cds` archive is bound to this merges hash.
- `library.cds` (49,563,683 tokens, 22,343 blocks, file sha256
  `697268879382cd2f87a67bbcadbb4e3363adafafe68f7d5f33c2c1ac0b112372`):
  Dataset-01 pipeline (`dataset/cds_import.cor`, sources in
  `datasets/cds_registry.json`), books per `docs/datasets/*.md`.
- `prose-v1.cds` (3.88M tokens) and `controls.cds` (0.39M tokens, 5,120
  blocks): built by `one/v1/corpus.cor`
  (`build/cordon build … one/v1/corpus.cor -o build/v1-corpus`, see
  `docs/v1/MEASUREMENTS.md`). Prose = 1024-byte pieces, fast BPE,
  decode-round-trip required, domain 0, mask 0. Controls = the
  `m01_curriculum(81013, 512, false)` generator's 5,120 examples in the
  format `User: <question>\nAssistant: ` + completion (half with a
  `<|think|><rationale><|answer|>` trace prefix), tokenised with
  `one_tokenize_ex_eos` (cap 224, EOS appended, mask from prompt end),
  domain 1 (code 3 / fact 4 by kind).
- Corpus v2 shards are built by the new **`one/v1/corpus_v2.cor`**, using
  exactly the same constructions and the same tokenizer binding. The
  builder re-opens every archive and verifies all blocks
  (`cds_verify_all_blocks`) before reporting; BPE round-trip is required
  per text piece. Build (in a clone, after `sh bootstrap/build.sh`):

  ```sh
  build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor \
    inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor \
    one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor \
    one/one_server.cor one/one_rc5_data.cor dataset/cds_format.cor \
    dataset/cds_import.cor dataset/cds_train.cor one/model01_inputs.cor \
    one/v1/model.cor one/model01_curriculum.cor one/v1/corpus_v2.cor \
    -o build/v2-corpus && build/v2-corpus
  ```

  Re-running the builder reproduces the dialogue/reasoning/synth shards
  byte-identically (verified 2026-12-29).

## Acquired sources (licence gate: public domain / CC0 / CC-BY only)

Licence basis for every Project Gutenberg item below: the work is
public domain (author died more than 70 years ago and/or published
pre-1929); Gutenberg's own terms recorded in each raw file header before
cleaning. All are **historical knowledge (era-labelled by year)** — none
is a modern authority. Simple English Wikipedia was not touched
(quarantine). Every file was title-verified against the actual Gutenberg
header (title phrase + author surname in the file head) before admission;
mismatches were deleted (see Excluded).

URLs are `https://www.gutenberg.org/cache/epub/<id>/pg<id>.txt`.
"Clean bytes" and sha256 are of the header/footer-stripped text staged at
`/root/cordon-data-v2/raw/pg<id>.txt`.

### In the dialogue shard (`dialogue-v2.cds`)

| PG | Title | Author | Year | Clean bytes | sha256 |
|---:|---|---|---:|---:|---|
| 779 | Doctor Faustus | Christopher Marlowe | 1604 | 124,313 | 2f80e28d76a03c914cf0885a83a34df04261c4c5d3ff24d827aa866e6cbe3cc8 |
| 383 | She Stoops to Conquer | Oliver Goldsmith | 1773 | 131,030 | 1d74983d8369be878721c3b414bba85960a7449b7ddbe3e9336ce0bb5e9d961b |
| 24761 | The Rivals | Richard Brinsley Sheridan | 1775 | 163,138 | 0bf080050241d01a7bbb00f9bb7fc4af2bbfeaeaffa9922773af840c8bf52a92 |
| 6782 | The Robbers | Friedrich Schiller | 1781 | 284,042 | fadaf9685f6e4ef905ccd9c7d9bb0caf0cd02d26592db660457f77b1c66d7c04 |
| 14591 | Faust (Taylor translation) | Johann Wolfgang von Goethe | 1808 | 228,524 | 1a9659b46a0adc801e831b4bc7588a321461ff17994cfd885d1100f20cc90fc5 |
| 3735 | The Inspector-General | Nikolai Gogol | 1836 | 167,119 | 6fe54746a9880270593a1d78865d6e182735ea618fc211c6ca42d8754b45f6e9 |
| 2232 | The Duchess of Malfi | John Webster | 1614 | 169,006 | 3eef5b5e04c59c061c97447856ceb23010882ad128518698d6b8bf5a8b482687 |
| 4039 | Volpone | Ben Jonson | 1606 | 311,415 | 5949c350265bd7a39bc1f9a66b221ddd6cbaea3df5ca177d58f0cbc9a585775e |
| 25063 | The Beggar's Opera | John Gay | 1728 | 116,554 | ef48e261b5a9edb5f5cd7d6a5465e400cd30b1187d9e1de84fc413beb1859cda |
| 2446 | An Enemy of the People | Henrik Ibsen | 1882 | 179,391 | 9cef1ad5f0357d9918d259d26f19e2a67979a846042a687b65c7cd2b9a859350 |
| 4093 | Hedda Gabler | Henrik Ibsen | 1890 | 172,745 | f27cb652a2e3ec91eab838d72fcbf6b69538953f158c34796d441249302a4231 |
| 854 | A Woman of No Importance | Oscar Wilde | 1893 | 130,157 | b98e31c5013b81a0aba0719424eec4d9ca659ad068d3a49b52dcfbcf8dbbd758 |
| 885 | An Ideal Husband | Oscar Wilde | 1895 | 179,570 | acf5b52fd85d0cb611593333be494b383a90935b8ed99705e7a532883747cc09 |
| 1254 | Cyrano de Bergerac | Edmond Rostand | 1897 | 215,537 | 4a1563c096390633c3e122ff3512bc72701d7b6614455b08edcb8a9f70f30cc2 |
| 3329 | Caesar and Cleopatra | George Bernard Shaw | 1901 | 211,973 | c678f0d5e5b21b38c1ecc7bed18eabbcba51ca6b4bd67be5ffd9e0c7873efc14 |
| 3328 | Man and Superman | George Bernard Shaw | 1903 | 384,060 | e869bdaeb3cb5efecbce802694f7d41a77afe8463aa9068ec381c84c93e63b39 |
| 3543 | Heartbreak House | George Bernard Shaw | 1919 | 267,986 | 32a04ae21793c58789bf72a099799da52bb373a2296ce8d50978430272b32c37 |
| 599 | Vanity Fair | William Makepeace Thackeray | 1848 | 1,715,904 | e6546b7cb1b7bfac8e2140ad6a0b5be818d6c268d1d4fb6c10d55dcc9087ba59 |
| 145 | Middlemarch | George Eliot | 1872 | 1,812,299 | 96fa9915a7179b65d736510a980fa05e1789efdb5b4919e5b86012d09321a3c5 |
| 5231 | The Way We Live Now | Anthony Trollope | 1875 | 1,908,204 | 0f6cadf3657055430e383d90d8afc3cf4d5aca5d7b83f1f4788abe2a496c4f81 |
| 7469 | Daniel Deronda | George Eliot | 1876 | 1,769,109 | 4ac04e5927b8a8c388ae3ba23301b2ff635795ee10c226bae947b1298934cffe |
| 3166 | Doctor Thorne | Anthony Trollope | 1858 | 1,181,087 | dc551188b6549f4226d444f8a6e5db2398586ea53db7056b05021fe97d64aad5 |
| 3409 | Barchester Towers | Anthony Trollope | 1857 | 1,092,634 | 30398227a64de571d067257a3ab78a4ab6c041eac154af74f6bfb4f32c2c0e56 |

Dialogue shard text: 12,915,797 bytes (`text/dialogue-v2.txt`, sha256
`d4e3db05e41c0b31a82e31b8f014507e1c1c0820a97fc9cb794a5641e5aed64d`).
None of these PG ids appears in `library-v2-manifest.md` or in the older
english-library prepared set (both checked id-by-id before download).

### In the reasoning shard (`reasoning-v2.cds`)

| PG | Title | Author | Year | Clean bytes | sha256 |
|---:|---|---|---:|---:|---|
| 201 | Flatland: A Romance of Many Dimensions | Edwin A. Abbott | 1884 | 203,596 | 5e59cc2b69d3d90912286634d6cd3405fd2d6e4a548fc9291cb8c93409e2b649 |
| 16713 | Amusements in Mathematics | Henry Ernest Dudeney | 1917 | 950,279 | 836a13b7c7aa860c0a39c67f45e8674a540e0e5ce6a7679c0359b8c06bd57e2f |

Acquisition of further public-domain worked-problem/logic texts was
thin (Boole's *Laws of Thought*, PG 15114, failed to fetch; several
candidate ids resolved to unrelated works and were rejected). The
reasoning category is therefore carried mainly by the synthetic
verified set below — stated plainly, per the mission brief.

### Reserve (verified, staged, NOT in any shard — available for a v2.1 bump)

pg73 *The Red Badge of Courage* (Crane, 1895, 263,421 B,
3231d8efeacc258b87b2b0b9dacff8d64b43f8ce5c598c547db620cf4f238a6a) ·
pg86 *A Connecticut Yankee* (Twain, 1889, 648,515 B,
45e51d6564d9862b415ce223ac7402c6c7e1e8140d7592983568acdfafd16f19) ·
pg95 *The Prisoner of Zenda* (Hope, 1894, 296,252 B,
40c1e1d3f3906f3a4ec97f9989dd2d1adeab315ff2de66db599806a5f2d4c671) ·
pg102 *Pudd'nhead Wilson* (Twain, 1894, 294,672 B,
2c707dc43cbb632269b98ceae7b24178c9a61a39d10fce20ae9b01765490997c) ·
pg139 *The Lost World* (Doyle, 1912, 423,938 B,
71c28d64b10b84ee9c7630c103b7963f9e126dc61b294085069a72947ea70c1c) ·
pg143 *The Mayor of Casterbridge* (Hardy, 1886, 667,324 B,
fa39b3fbc5175c798bfc1a52b0818aee27d42f2fed5790a692af31095f2e36cb) ·
pg208 *Daisy Miller* (James, 1878, 126,451 B,
ac5655ce550c40577f5442cdf3d88fd93f38a248b7cf9e42f9023f28b4d40b93) ·
pg308 *Three Men in a Boat* (Jerome, 1889, 366,583 B,
2ec7ab782bc497b31ddf19fae35df851880bf3a5e6851cefa0de2159bd5c0475) ·
pg394 *Cranford* (Gaskell, 1853, 394,984 B,
8f9a58a5d5559d26fa688bc16e6677d4cfec79c949d2251f32cfaf0b170717b4) ·
pg421 *Kidnapped* (Stevenson, 1886, 431,512 B,
8b1a03159522206c13b85e99a34f571100a31dbc2a0596a57d9fbcced3a6549b) ·
pg541 *The Age of Innocence* (Wharton, 1920, 578,316 B,
d243aa90f1f1028d33293d37338f698cf053564543215480e8a2903814aa0f77) ·
pg550 *Silas Marner* (Eliot, 1861, 402,461 B,
9fea63a4387991a5fb08e2a05a014d56e6068554f58bc77c87cfa19d497b590e) ·
pg910 *White Fang* (London, 1906, 401,567 B,
17b020a4f9cdeba77b414ba2dabd7fecd95039f4366dc24b1b0eb215f8d0d8d0) ·
pg974 *The Secret Agent* (Conrad, 1907, 530,438 B,
0459a16058c6592b2eaf7b667362eb87f54fca551c105cceea9f4155c1f163ed) ·
pg2166 *King Solomon's Mines* (Haggard, 1885, 451,418 B,
dd519d2b40612701675137a0ab68b1c8aec8a3c45e9ba6c31052d621605e3b95) ·
pg3155 *She* (Haggard, 1887, 673,662 B,
64c82d795c457211c31a0a6e776ba197101d85ac0637d827b863bd4f21274bd8) ·
pg4517 *Ethan Frome* (Wharton, 1911, 192,745 B,
4e9fa9a28c2a6839a9be8bf64a0dee1e060b1e3207d4a739e53b9d11c68ae88d) ·
pg5658 *Lord Jim* (Conrad, 1900, 720,629 B,
7b01f30f99ac59c0b1c9152942a748debbba47b0520bc2c59c2198253bd2f266)

### Excluded (licence/identity discipline)

- pg1098 and pg4616, pg10741: the ids resolve to *The Turmoil*
  (Tarkington), *Lessons in Life*, and Schopenhauer's *Wisdom of Life*
  — not the Shaw/Sheridan plays sought. Deleted, not used.
- 21 further candidate ids rejected by the strict title/author check
  (they resolve to unrelated works) and 3 fetch failures (pg15114
  Boole, pg8976, pg12148): listed in the staging acquisition logs
  (`acquisition*.json`), none staged.
- Wodehouse: excluded (in copyright in the UK, d. 1975).
- Simple English Wikipedia: quarantined, not touched.
- Anything not clearly PD/CC0/CC-BY: excluded by default.

## Synthetic Verified Set v2 (`synth-v2.cds`)

Generator: `tools/corpus-v2/gensynth.py` (staging tooling, deterministic
seed 20261229; extends the 2026-12-27 `synthcurriculum.cor` approach —
every answer is computed by the generator: arithmetic evaluated, unit
conversions from exact fixed factors, logic derived from the stated
premises, instruction answers produced by applying the instruction,
dialogue facts from a fixed 20-entry verified table, unknowns answered
"I do not know."). Output format is the controls format above.

- **26,000 examples**, 2,872,139 bytes, sha256
  `499c52fa54b8a64c20b777ea47e72b952831c6cd41ad4bd957e51914eebef8bf`
  (`/root/cordon-data-v2/synthetic-v2.txt`, per-example provenance in
  `synthetic-v2.txt.provenance.json`).
- Mix: word-problem arithmetic 6,000 · direct arithmetic 5,000 ·
  unit conversion 3,000 · logic 4,000 · instruction-following 4,000 ·
  dialogue-with-factual-Q&A 3,000 · unknown/refusal discipline 1,000.
- **Overlap proof** (`tools/corpus-v2/overlap.py`): normalised word
  8-gram sets of the synthetic file vs the frozen eval corpora
  (`datasets/eval/heldout.txt` = *The Time Machine*,
  `datasets/eval/audit.txt` = *A Christmas Carol*, evalproto-1):
  **0 shared 8-grams** (266,622 distinct synthetic 8-grams vs 61,812
  frozen). Exact normalised-question match against all 66 prompt
  strings extracted from `one/one_rc5_data.cor` (the strict-eval
  battery behind `tests/v1_eval.cor`): **0 matches** — the generator
  also drops any generated question equal to an eval prompt at
  generation time. The three plain-text corpora were checked at
  13-grams against the frozen corpora: **0 shared 13-grams** each.

## Built shards (staging: `/root/cordon-data-v2/cds/`)

`.cds` binaries follow the repo convention: not committed; recorded
here by hash, staged on the training host.

| Shard | Tokens | Blocks | File bytes | sha256 |
|---|---:|---:|---:|---|
| dialogue-v2.cds | 5,750,479 | 12,613 | 8,005,875 | b5e502d12fc2ccea88431013abe3adf9456e0a853abb20e04613c943f04f6355 |
| reasoning-v2.cds | 541,742 | 1,127 | 733,722 | 6c63cb0c33690524021defc58a04701ad9938b0d6d113057a49c137087947ce4 |
| code-v2.cds | 3,143,605 | 4,925 | 3,652,095 | 36ab6146111e09d8469316c2996268f2e01d3fc3da97cbe55ed463e44a03de44 |
| synth-v2.cds | 1,509,040 | 26,000 | 2,922,280 | 66170f700849aa4c35d912c3606d6d6f51d0bcd5b45dd584607ad5ebb062461a |

Code corpus text: this repo's own `.cor` sources + Markdown docs at
branch head `0cea0b5` (first-party), 5,043,171 bytes, sha256
`9fb7d81193c201202bee1e07d1b53004302433a735a3c5b43ef2774e11fb5d1e`
(`text/code-v2.txt`). The shard holds 3.14M tokens; the proposed mix
below draws only ~0.9M of them per pass — the rest is headroom, not a
requirement to consume it all.

## Proposed V2 continuation mix

Unique-token corpus assembled: 64.78M tokens. Recommended draw schedule
(repetition factors applied by the trainer's lane sampler, as V1
already does for controls): total ≈ **71.5M token draws**.

| Category | Unique tokens | Share (unique) | Draw factor | Draw tokens | Share (draws) |
|---|---:|---:|---:|---:|---:|
| Books (existing library.cds) | 49.56M | 76.5% | ×1 | 49.56M | 69.4% |
| Prose (existing prose-v1.cds) | 3.88M | 6.0% | ×1 | 3.88M | 5.4% |
| Dialogue (new) | 5.75M | 8.9% | ×1.5 | 8.63M | 12.1% |
| Instruction/synthetic v2 (new) | 1.51M | 2.3% | ×3 | 4.53M | 6.3% |
| Controls (existing) | 0.39M | 0.6% | ×3 | 1.17M | 1.6% |
| Reasoning text (new) | 0.54M | 0.8% | ×1 | 0.54M | 0.8% |
| Cordon code (new, partial draw) | 3.14M | 4.9% | ×1 (cap 0.9M/pass) | 3.14M | 4.4% |

- **Before:** dialogue + instruction + reasoning ≈ controls 0.39M plus
  the small dialogue slice inside the library and part of prose —
  **<8%** of 53.83M.
- **After:** the same categories are 8.19M unique (**12.6%**) and
  **20.8% of draws** under the schedule above, while existing
  books+prose remain **74.8% of draws** — the majority, per the
  continual-replay evidence (replay cuts forgetting ~54%).
- Declaration/sequence notes: no new markers are needed or invented.
  The tokenizer has no dedicated turn token; `User:` / `Assistant:` /
  `<|think|>` / `<|answer|>` are ordinary BPE text already used by
  controls.cds, and EOS is the existing `inf_eos_id()`. Synthetic
  blocks reuse the controls tokenisation cap (224) and mask
  convention, so the continuation trainer's supervised lane needs no
  format change. Dialogue/reasoning/code are domain-0/3 prose-style
  blocks (1024-byte pieces, ~470 tokens) consumed through the existing
  window sampler at W=128 exactly like library prose; long speeches
  need no special handling. One implication: because synth/controls
  draws are ×3, the sampler must cycle blocks without replacement per
  pass to avoid identical-window repeats within a pass.
