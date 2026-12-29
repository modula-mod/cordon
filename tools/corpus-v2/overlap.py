#!/usr/bin/env python3
"""Overlap check: synthetic v2 vs (a) strict-eval prompts, (b) frozen eval
corpora (heldout = The Time Machine, audit = A Christmas Carol).
Method: normalised word 8-gram sets; report any shared 8-gram. Also exact
normalised-question match against eval prompts, and 13-gram check for the
dialogue/code plain-text corpora against the frozen corpora."""
import hashlib, re, sys

def norm_words(t):
    return re.sub(r"[^a-z0-9 ]", " ", t.lower()).split()

def ngrams(words, n):
    return set(tuple(words[i:i+n]) for i in range(len(words)-n+1))

def load(p):
    return open(p, errors="replace").read()

synth_path, eval_src, heldout_path, audit_path = sys.argv[1:5]
synth = load(synth_path)
heldout = load(heldout_path); audit = load(audit_path)
frozen = ngrams(norm_words(heldout), 8) | ngrams(norm_words(audit), 8)
sw = norm_words(synth)
s8 = ngrams(sw, 8)
hits = s8 & frozen
print(f"synthetic words={len(sw)} distinct-8grams={len(s8)} frozen-8grams={len(frozen)} shared-8grams={len(hits)}")
for h in list(hits)[:10]: print("HIT:", " ".join(h))

prompts = set()
for m in re.finditer(r'prompt: "((?:[^"\\]|\\.)*)"', load(eval_src)):
    prompts.add(" ".join(norm_words(m.group(1))))
qs = re.findall(r"User: (.*?)\nAssistant:", synth, re.S)
exact = [q for q in qs if " ".join(norm_words(q)) in prompts]
print(f"eval prompts={len(prompts)} synthetic questions={len(qs)} exact-question-matches={len(exact)}")

for extra in sys.argv[5:]:
    t = load(extra); w = norm_words(t); g = ngrams(w, 13)
    fh = ngrams(norm_words(heldout), 13) | ngrams(norm_words(audit), 13)
    print(f"{extra}: words={len(w)} shared-13grams-vs-frozen={len(g & fh)}")
print("OVERLAP CHECK DONE")
