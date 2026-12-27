# "Show me a model that writes correctly" — verbatim samples, two parts

Andrei's ask (2026-12-27 01:09): *"I want to actually see an model that
writes correctly and not gibberish."*

Everything below is model output copied **exactly** as produced — no
cleanup, no cherry-picking. Part 1 is the honest present: the current
medium model, all four prompts, both sampling modes. Part 2 is the
fluency run: a fresh ~1M-parameter model trained for many epochs on a
narrow, clean corpus of simple English, then sampled the same way.

---

## Part 1 — the current medium model, as it is

Model: `m3000.cmodel` — the medium model (996,864 params: vocab 768,
4 layers, width 128, heads 4, seq 64), step 3000, trained on the
general English books corpus. Tool: `cordon infer` (kv-cache path),
60 generated tokens per prompt.

### Greedy (temperature 0)

**Prompt: "The time machine"**
```
very much to his ctions and the ction, she had been ter of her fatherevery must the ction

sed the ction, she had been into the ctions and the ctions and the ction, she had been into the c
```

**Prompt: "It is a truth"**
```
at

some to do not be to do not be to his replice to his father, she was a ction, she was a ction, she was a ctions and the ction. He and the sed the ction, she had been ter 
```

**Prompt: "The meaning of"**
```
fer, the can inter, said the can ince was a can intermat

     to his can inter, said the can to his can intermattermake the can to his can to his is not be 
```

**Prompt: "Once upon a time"**
```
an action, she was ation, she had been tters and the ction

some to his ction, she had been into the ction, she had been ttered the ctions and the ctions and the ctions and the can 
```

### Top-k (k=40, temperature 0.8)

**Prompt: "The time machine"**
```
mptim

his wice was at herself, I shall have mes in the before he relustopin the

dde that he shange betiness of her re, by atherine fathertrevincourse of can 
```

**Prompt: "It is a truth"**
```
.

This lt that I repeal.

SHow you know turned up MIIOUCES:
HA h, I shall not not shat, you heard and you bread it is to th we
ONo dst 
```

**Prompt: "The meaning of"**
```
 such ps, and see a turn ffeelings as well atting

tyet her of meancuriput out the ty than and a piting bough it of it, in eation: I can 
```

**Prompt: "Once upon a time"**
```
mbers in a ty of his headight, and whoseement agen

ws as must exccring saying, the wourepectably rece-sure that he ined her

ced, and he ling 
```

### Reading of Part 1

This is the baseline truth, and it is gibberish with English-shaped
fragments in it. Greedy decoding collapses into loops around a few
over-weighted token fragments ("ction", "she had been into the") —
the signature of a model that is undertrained for its corpus: 3,000
steps over a 59 MB library means most windows were seen a handful of
times. Top-k sampling breaks the loops but not the word salad:
sub-word fragments ("mptim", "relustopin", "meancuriput") show the
BPE vocabulary itself never consolidated into words. The model has
learned that English has spaces, punctuation and common function
words; it has not learned to write.

---

## Part 2 — the fluency run

### Recipe

A narrow, clean corpus with many epochs — the regime where small
models actually become fluent:

- **Corpus**: 2,969,646 bytes of simple, correct English — Aesop's
  Fables, Andersen's Fairy Tales, Jacobs' English Fairy Tales (both
  collections), Lang's Blue and Red Fairy Books, plus the Cordon
  curriculum. Full manifest with per-file hashes:
  [corpus/MANIFEST.md](corpus/MANIFEST.md). Corpus sha256
  `ba1c6f1ab34d8e74f98b3110e1da69d08da4a5309ddc87c3a2df7a4e47e99459`.
- **Held out**: Andersen's "The Ugly Duckling", complete (35,411
  bytes) — removed from the training text (body and contents entry;
  verified 0 occurrences in the corpus). Never trained on; loss on it
  is the epoch metric. sha256
  `fd2346169d2d82235f3e5e5601dc36c48c3960f623a5536b174b3c5fb45ebbfa`.
- **Model**: FluentLM — vocab 1024 (768 BPE merges learned on this
  corpus), 4 layers, width 128, heads 4, seq 64, batch 16, f32.
  1,041,890 corpus tokens; ~1.06M parameters.
- **Tokenizer durability** (Andrei's rule): the merges live inside
  every epoch checkpoint (the checkpoint format carries them), the
  epoch-1 checkpoint is the durable merges artifact, and every
  checkpoint's `.prov` records the corpus sha256 above.
- **Epochs**: 1 epoch = 1,017 steps (batch 16 × seq 64 ≈ 1.02M token
  positions ≈ one pass over the corpus). 12 epochs, checkpointed
  every epoch, learning-rate staircase 0.003 (ep 1–6) → 0.0015
  (ep 7–9) → 0.0007 (ep 10–12). Ran on the VPS in
  `/root/cordon-fluent/` under `modula-agent-run`.
- **Held-out measurement**: `evalheld` — mean loss over the whole
  held-out story, non-overlapping 65-token windows (202 windows,
  13,185 tokens), f32 runtime, same checkpoint each epoch.

### Toolchain finding (worth knowing)

A checkpoint saved with `--steps 0` is **unloadable**: every loader
we pointed at it (the trainer's resume, a standalone evaluator, in
two different binaries) spins at full CPU indefinitely instead of
loading or erroring. Checkpoints saved after ≥1 step load in ~2 s.
The run's baseline therefore uses the 1-step checkpoint, and the
0-step file is preserved on the VPS as `ckpt/ep0-poison.cmodel`.
Zero-step saves should either be refused by the trainer or fixed in
the loader; today they are a hang, not an error.

### Held-out loss per epoch ("The Ugly Duckling", never trained on)

| Epoch | lr | Held-out loss |
|---:|---:|---:|
| 0 (1 step) | — | 7.163180828094482 |
| 1 | 0.003 | 4.306203842163086 |
| 2 | 0.003 | 3.8495383262634277 |
| 3 | 0.003 | 3.668222665786743 |
| 4 | 0.003 | 3.5700533390045166 |
| 5 | 0.003 | 3.531421422958374 |
| 6 | 0.003 | 3.482656955718994 |
| 7 | 0.0015 | 3.393491744995117 |
| 8 | 0.0015 | 3.3930933475494385 |
| 9 | 0.0015 | 3.3669307231903076 |
| **10** | **0.0007** | **3.343000650405884** |
| 11 | 0.0007 | 3.3468940258026123 |
| 12 | 0.0007 | 3.351386070251465 |

The curve falls steeply for seven epochs, then flattens: epochs
8–12 all sit within 0.05 of each other, and epochs 11–12 tick
slightly *up* — the model has started to memorise the training
corpus faster than it generalises to the unseen story (its
training-window loss kept falling, to ~2.2, while the held-out
loss stalled at ~3.34). **Epoch 10 is the best checkpoint** and is
the one sampled below. A planned extension to 20 epochs was stood
down at this point: two consecutive non-improving epochs are the
evidence that more of the same training would not buy fluency.
Training can be resumed from `ckpt/ep12.cmodel` on the VPS at any
time; all twelve epoch checkpoints and their `.prov` files are in
`/root/cordon-fluent/ckpt/`.

### Samples from the best checkpoint

Checkpoint: **epoch 10** (`ep10.cmodel`, sha256
`d2ac81c9998b487fedf862d9420f7e89d8a0dfd8053053e3e9822dd171dc653d`,
held-out loss 3.343000650405884 — the best of the twelve).
Sampling: local `cordon infer` (v1.8.4 tree, kv-cache path),
top-k 40, 80 generated tokens per prompt, two temperatures.
Prompts 1–3 are exact lines from the held-out story (never
trained on); prompts 4–6 are generic story openings. All twelve
outputs are reproduced exactly as generated.

### Temperature 0.7

**Prompt 1: "IT was so beautiful in the country."** (held-out)
```
'

"But one day the lad o' clay side of these very impatient, with

a fool,' she thought all her name corners, and drive full

country her took her the pitcher, and laid her cook her wand. So she step
```

**Prompt 2: "The stork paraded about among them on his"** (held-out)
```
,

and to see himself with his mind the princess, said: If that this is done

of my left of my ports of my steed sadness, but a good clever of

path or consent to sport, where they were far refreshed. The

sp
```

**Prompt 3: "the mother duck took her whole family"** (held-out)
```
, and she was very unhappy

wonderfully that she would not bear the sweetley for his legs. At

lucky she was far out of her bones to piece and her face. She

swam approached up the door in which she had been the deep 
```

**Prompt 4: "Once upon a time there was a"**
```
fraid to me.

Yes, said she, answered the King; I have done you will find all the

sun of the sun, I shall be burnt to do myself.

You have a hundred men on the further, I believing that this wearan

them not in the tre
```

**Prompt 5: "There was once a little"**
```

pot of it. So he took fast a man with her little finger, and

she found that she was quite dressed her finger, and she said she could see she

would have been able to give it to me?

Indeed, answered the Fairy, said Dapplegrim.

The Prince was so 
```

**Prompt 6: "One day the fox"**
```
 along the earth, and with it

was touch overjoy and bade them.

Now it happened that, in vain, whole voice was so brightly that the corner was in

about, crying, greatly climbed upon the rest, and pulled it up
```

### Temperature 1.0

**Prompt 1: "IT was so beautiful in the country."** (held-out)
```
'

"But you know and look coolish you for it?"

But the break the window; let me he'll over, they

were all breaking, trip to tirefully fludder. "No, I'm see

a sewhelm," said she; "
```

**Prompt 2: "The stork paraded about among them on his"** (held-out)
```
 as large a pretty of

thides analologions. A surpanish he was time to it.

Dray I have found rich to-morrow. You have you been fallen a

wild current of singular dress, replied the milk of it. 
```

**Prompt 3: "the mother duck took her whole family"** (held-out)
```
. The youth

said a great name thy of his shoulders-drink, and too, and

the twoo heavier far was the relation, for he had boraken alone in his

own the pond with the Goods' Strate, the man gave him a fine story
```

**Prompt 4: "Once upon a time there was a"**
```
fraid to make people

for breakfast.

Then Mrs. Vinegar fell deceiving of such reasonce in itself, a little

screamed it and turned to hip. They a falcon bone by mind

and hide her need of
```

**Prompt 5: "There was once a little"**
```

little mice; but that stood observed him in evil.

The two people had gone out of it, laughing thing, the second bannocent face

for her spread. But took it the wedding, and drove out the lad stretched for

```

**Prompt 6: "One day the fox"**
```
 and was in their lives at

last; and they came from their poverty ate lately to be

earned up the crow. Of there was no sooner thing so cleverly

rescured myself, Whitte Cogia Haston said the top of M
```

### Verdict

**The honest answer to "show me a model that writes correctly":
not yet — but the distance closed is large, and it is visible in
the samples above, not just in the loss.**

What Part 2 gets right, that Part 1 does not:

- **Words are words.** At temperature 0.7 the overwhelming
  majority of tokens are real English words, correctly spelled —
  the BPE vocabulary consolidated, where Part 1 emitted fragments
  ("mptim", "meancuriput", "ction" loops). Non-words still occur
  at 0.7 ("sweetley", "wearan", "overjoy" as a noun) but they are
  the exception, roughly one to three per 80-token sample.
- **Sentence skeletons hold.** Fairy-tale grammar, dialogue and
  punctuation work for stretches of 10–25 tokens: *"she said she
  could see she would have been able to give it to me?"*,
  *"Indeed, answered the Fairy, said Dapplegrim."* (Dapplegrim is
  a genuine character from the training tales — the model is
  recombining its corpus, not reciting it: none of these passages
  appears in the training text.)
- **Register is right.** Kings, fairies, pitchers, ponds, storks —
  the model writes in the world it was trained on, including on
  prompts from a story it never saw.

Where it still breaks — every sample, without exception:

- **No sample survives 80 tokens.** Each one derails somewhere:
  grammar first (*"drive full country her took her the
  pitcher"*), then meaning (*"of my left of my ports of my steed
  sadness"*). Correct stretches are real but local; nothing holds
  a coherent thread across a whole passage.
- **Temperature 1.0 is markedly worse** — invented words return
  in force ("coolish", "tirefully", "fludder", "analologions",
  "boraken", "bannocent"). At this model's size, sampling noise
  is paid for in vocabulary.
- **The loss plateau and the samples agree.** Held-out 3.34 with
  a widening train/held-out gap says the same thing the text
  does: this capacity, on this corpus, has been squeezed. More
  epochs of the same run would not fix it — epochs 11–12 already
  proved that by going backwards.

So the recipe is validated as a *direction* — narrow clean
corpus, many epochs: gibberish → story-shaped, mostly-real-word
English with genuinely correct runs — and the remaining gap is
the honest one: capacity and training scale, not decoding
tricks. That is precisely the bet of the ~4M-parameter run now
training on the VPS on the full library: same recipe family,
four times the parameters. Its samples, when it has trained,
are the next verdict to read.

**Bottom line for Andrei:** today's medium model writes
gibberish (Part 1, verbatim). The fluency run writes English
you can read, with correct sentences inside it — but it does
not yet write *correctly* end-to-end, and this report does not
claim otherwise. The samples above are the whole evidence;
judge from them.
