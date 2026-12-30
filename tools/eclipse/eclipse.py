#!/usr/bin/env python3
# PANDORA ECLIPSE -- RESEARCH. Not a serving component. Wired into nothing.
#
# Eclipse asks the extreme question of compression: what is the smallest
# thing a file can be reduced to, from which the original can be brought
# back to life -- and what, measurably, survives the revival?
#
# Two revivals live here, and they are NEVER conflated:
#   LOSSLESS   -- the revived bytes are byte-identical to the original,
#                 proven by sha256. Compression in the strict sense.
#   GENERATIVE -- the stored form is a seed: a generator plus the smallest
#                 residue that cannot be regenerated. What returns may be
#                 equivalent without being identical. Fidelity is SCORED
#                 (content survival, wording drift) and the scores travel
#                 with the artefact. A generative revival is UNVERIFIED
#                 until those scores exist, and is never the original.
#
# Doctrine (Pandora family): compress redundancy, not intelligence.
# Lossless != generative. Every number this tool prints is measured.
#
# Founding experiment protocol (PANDORA-ECLIPSE-CONCEPT.md):
#   scale 1: ONE paragraph -> eclipsed size, fidelity, revival cost.
#   scale 2: a corpus of paragraphs, same three numbers, aggregated.
#   scale 3: the library (lossless path only in v1; generative at library
#            scale is a later, gated stage and is NOT claimed here).
# Each scale is gated on the previous scale's proof.

import hashlib
import json
import lzma
import re
import sys
import time
import zlib
from collections import Counter, defaultdict

RESEARCH_LABEL = "PANDORA ECLIPSE -- RESEARCH artefact. Not serving. Lossless != generative."

TOKEN_RE = re.compile(r"[A-Za-z]+(?:'[A-Za-z]+)?|\d+(?:[.,]\d+)*|[^\sA-Za-z0-9]")
SENT_END = {".", "!", "?"}
NO_SPACE_BEFORE = set(".,!?;:%')]\"")
NO_SPACE_AFTER = set("([\"'")

FUNCTION_WORDS = set("""
a about above after again against all am an and any are as at be because been
before being below between both but by could did do does doing down during
each few for from further had has have having he her here hers herself him
himself his how i if in into is it its itself just like me more most my of
off on once only or other our ours ourselves out over own s same she should
so some such t than that the their theirs them themselves then there these
they this those through to too under until up very was we were what when
where which while who whom why will with would you your yours yourself
yourselves also one two first upon among within without toward towards
through across behind beyond plus except but per via
""".split())

NEGATIONS = {"not", "no", "never", "nor", "none", "nothing", "neither",
             "cannot", "cant", "can't", "wont", "won't"}


def sha256(b: bytes) -> str:
    return hashlib.sha256(b).hexdigest()


def tokenize(text: str):
    return TOKEN_RE.findall(text)


def detokenize(tokens) -> str:
    parts = []
    prev = None
    for tok in tokens:
        if prev is None:
            parts.append(tok)
        elif tok in NO_SPACE_BEFORE:
            parts[-1] += tok
        elif prev in NO_SPACE_AFTER:
            parts[-1] += tok
        else:
            parts.append(tok)
        prev = tok
    return " ".join(parts)


# ---------------------------------------------------------------- paragraphs

def parse_chunks(path):
    """Yield (chunk_index, pg_id, text) from a Pandora chunks.txt file."""
    chunks = []
    cur_head, cur_lines = None, []
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            if line.startswith("CHUNK|"):
                if cur_head is not None:
                    chunks.append((cur_head, cur_lines))
                parts = line.rstrip("\n").split("|")
                cur_head = (len(chunks), parts[2] if len(parts) > 2 else "?")
                cur_lines = []
            else:
                cur_lines.append(line.rstrip("\n"))
    if cur_head is not None:
        chunks.append((cur_head, cur_lines))
    out = []
    for (idx, pg), lines in chunks:
        out.append((idx, pg, "\n".join(lines)))
    return out


def paragraphs_of(text):
    """Reconstruct paragraphs from the serving chunk format. chunks.txt
    stores hard-wrapped lines separated by blank lines, so paragraph
    boundaries are rebuilt at sentence boundaries: join the chunk's
    lines into flowing text, split into sentences, group consecutive
    sentences into 40-200 word paragraphs. Deterministic."""
    flowing = " ".join(l.strip() for l in text.split("\n") if l.strip())
    if not flowing:
        return []
    sentences = re.split(r"(?<=[.!?])\s+(?=[A-Z0-9\"'])", flowing)
    paras, cur = [], []
    for s in sentences:
        cur.append(s)
        n = sum(len(x.split()) for x in cur)
        if n >= 40:
            paras.append(" ".join(cur))
            cur = []
    if cur and sum(len(x.split()) for x in cur) >= 40:
        paras.append(" ".join(cur))
    return paras


def qualifies(p):
    words = p.split()
    if not (40 <= len(words) <= 200):
        return False
    if sum(p.count(e) for e in ".!?") < 2:
        return False
    letters = sum(c.isalpha() for c in p)
    return letters >= 0.6 * max(1, len(p))


# ---------------------------------------------------------------- lossless

def lossless_eclipse(data: bytes, zdict: bytes):
    co = zlib.compressobj(9, zlib.DEFLATED, zlib.MAX_WBITS, 9, 0, zdict)
    payload = co.compress(data) + co.flush()
    return payload


def lossless_revive(payload: bytes, zdict: bytes) -> bytes:
    do = zlib.decompressobj(zlib.MAX_WBITS, zdict)
    return do.decompress(payload) + do.flush()


def lossless_measure(data: bytes, zdict: bytes):
    t0 = time.perf_counter()
    payload = lossless_eclipse(data, zdict)
    t1 = time.perf_counter()
    revived = lossless_revive(payload, zdict)
    t2 = time.perf_counter()
    return {
        "orig_bytes": len(data),
        "eclipsed_bytes": len(payload),
        "ratio": round(len(payload) / len(data), 4),
        "byte_exact": revived == data,
        "sha256_orig": sha256(data),
        "sha256_revived": sha256(revived),
        "eclipse_ms": round((t1 - t0) * 1000, 3),
        "revive_ms": round((t2 - t1) * 1000, 3),
    }


# ---------------------------------------------------------------- generative

class GreedyMarkov:
    """Order-2 word-level Markov generator, greedy (argmax) form.

    The generator is stored reduced to exactly what revival consults:
    for each (prev2, prev1) context, the argmax next token, its count,
    and the context total (so drop-rules can consult probability).
    Deterministic: ties break to the lexicographically smallest token.
    """

    BOS = "\x00BOS"

    def __init__(self):
        self.table = {}   # (a, b) -> (argmax_tok, argmax_count, total)
        self.vocab = set()

    def train(self, tokens, min_vocab_count=3):
        counts = defaultdict(Counter)
        vocab_counts = Counter(tokens)
        self.vocab = {t for t, c in vocab_counts.items() if c >= min_vocab_count}
        seq = [self.BOS, self.BOS] + tokens
        for i in range(2, len(seq)):
            counts[(seq[i - 2], seq[i - 1])][seq[i]] += 1
        for ctx, counter in counts.items():
            total = sum(counter.values())
            best = min(counter.items(), key=lambda kv: (-kv[1], kv[0]))
            self.table[ctx] = (best[0], best[1], total)
        return self

    def argmax(self, a, b):
        row = self.table.get((a, b))
        return row[0] if row else None

    def prob(self, a, b, tok):
        row = self.table.get((a, b))
        if not row:
            return 0.0
        return row[1] / row[2] if row[0] == tok else 0.0

    def serialised_size(self):
        import pickle
        return len(pickle.dumps(self.table, protocol=4))


def is_protected(tokens, i, gen: GreedyMarkov):
    tok = tokens[i]
    low = tok.lower()
    if any(c.isdigit() for c in tok):
        return True                      # numbers: facts, never regenerated
    if low in NEGATIONS or low.endswith("n't"):
        return True                      # negations flip meaning
    if tok[0].isupper():
        prev = tokens[i - 1] if i > 0 else "."
        if prev not in SENT_END:
            return True                  # mid-sentence capital: a name
    if tok.isalpha() and low not in gen.vocab and low not in FUNCTION_WORDS:
        return True                      # word the generator does not know
    return False


def build_seed(tokens, gen: GreedyMarkov, tier):
    """Residue = what cannot be regenerated. Tier G1: all content +
    protected tokens, in order. Tier G2: G1 minus tokens the generator
    predicts exactly, in original context, with probability >= 0.5
    (and which are not protected)."""
    residue_idx = []
    for i, tok in enumerate(tokens):
        low = tok.lower()
        if is_protected(tokens, i, gen):
            residue_idx.append(i)
        elif low in FUNCTION_WORDS and tok.isalpha():
            continue                     # function word: generator's job
        else:
            residue_idx.append(i)        # content word
    dropped = []
    if tier == "G2":
        keep = []
        for i in residue_idx:
            if is_protected(tokens, i, gen):
                keep.append(i)
                continue
            a = tokens[i - 2] if i >= 2 else GreedyMarkov.BOS
            b = tokens[i - 1] if i >= 1 else GreedyMarkov.BOS
            if gen.argmax(a, b) == tokens[i] and gen.prob(a, b, tokens[i]) >= 0.5:
                dropped.append(i)
            else:
                keep.append(i)
        residue_idx = keep
    residue = [tokens[i] for i in residue_idx]
    return residue, [tokens[i] for i in dropped]


def revive_generative(residue, gen: GreedyMarkov, max_fill=6):
    """Bridge generation: walk the residue in order; between residue
    tokens, let the generator emit its argmax until the next residue
    token is what it wants to say, or the fill budget runs out."""
    out = []
    ctx = [GreedyMarkov.BOS, GreedyMarkov.BOS]
    for r in residue:
        fills = 0
        while fills < max_fill:
            nxt = gen.argmax(ctx[-2], ctx[-1])
            if nxt is None or nxt == r:
                break
            out.append(nxt)
            ctx.append(nxt)
            fills += 1
        out.append(r)
        ctx.append(r)
    return out


def multiset_recall(needles, haystack):
    if not needles:
        return 1.0
    h = Counter(haystack)
    hit = 0
    for t in needles:
        if h[t] > 0:
            hit += 1
            h[t] -= 1
    return hit / len(needles)


def score_generative(orig_text, orig_tokens, revived_tokens, dropped_tokens):
    import difflib
    revived_text = detokenize(revived_tokens)
    content_orig = [t for t in orig_tokens
                    if t.isalpha() and t.lower() not in FUNCTION_WORDS]
    func_orig = [t for t in orig_tokens
                 if t.isalpha() and t.lower() in FUNCTION_WORDS]
    co = Counter(orig_tokens)
    cr = Counter(revived_tokens)
    inter = sum((co & cr).values())
    prec = inter / max(1, sum(cr.values()))
    rec = inter / max(1, sum(co.values()))
    f1 = 2 * prec * rec / max(1e-9, prec + rec)
    return {
        "byte_exact": revived_text.encode() == orig_text.encode(),
        "content_recall": round(multiset_recall(content_orig, revived_tokens), 4),
        "function_recovery": round(multiset_recall(func_orig, revived_tokens), 4),
        "dropped_recall": (round(multiset_recall(dropped_tokens, revived_tokens), 4)
                           if dropped_tokens else None),
        "token_f1": round(f1, 4),
        "token_seq_ratio": round(
            difflib.SequenceMatcher(None, orig_tokens, revived_tokens).ratio(), 4),
        "length_ratio": round(len(revived_tokens) / max(1, len(orig_tokens)), 4),
        "revived_text": revived_text,
    }


def generative_measure(text, gen: GreedyMarkov, tier, gen_amortised_share, zdict):
    tokens = tokenize(text)
    t0 = time.perf_counter()
    residue, dropped = build_seed(tokens, gen, tier)
    seed_bytes = " ".join(residue).encode()
    seed_packed = lossless_eclipse(seed_bytes, zdict)
    t1 = time.perf_counter()
    revived = revive_generative(residue, gen)
    t2 = time.perf_counter()
    scores = score_generative(text, tokens, revived, dropped)
    return {
        "tier": tier,
        "orig_bytes": len(text.encode()),
        "seed_bytes": len(seed_bytes),
        "seed_ratio_vs_orig": round(len(seed_bytes) / len(text.encode()), 4),
        "seed_packed_bytes": len(seed_packed),
        "seed_packed_ratio_vs_orig": round(len(seed_packed) / len(text.encode()), 4),
        "seed_plus_amortised_generator_ratio": round(
            (len(seed_bytes) + gen_amortised_share) / len(text.encode()), 4),
        "residue_tokens": len(residue),
        "orig_tokens": len(tokens),
        "dropped_tokens": len(dropped),
        "eclipse_ms": round((t1 - t0) * 1000, 3),
        "revive_ms": round((t2 - t1) * 1000, 3),
        "fidelity": scores,
    }


# ---------------------------------------------------------------- experiment

def agg(rows, key):
    vals = sorted(r[key] for r in rows)
    n = len(vals)
    return {"mean": round(sum(vals) / n, 4), "median": vals[n // 2],
            "min": vals[0], "max": vals[-1]}


def main():
    chunks_path = sys.argv[sys.argv.index("--chunks") + 1]
    out_dir = sys.argv[sys.argv.index("--out") + 1]
    results = {"label": RESEARCH_LABEL, "chunks_path": chunks_path}

    chunks = parse_chunks(chunks_path)
    sample_chunks = [c for c in chunks if c[0] < 5000]
    train_chunks = [c for c in chunks if c[0] >= 5000]

    # --- shared dictionary + generator, both from the TRAINING region only
    train_raw = "\n".join(t for _, _, t in train_chunks[:400]).encode()
    zdict = train_raw[:32768]
    results["shared_dictionary_bytes"] = len(zdict)
    results["shared_dictionary_sha256"] = sha256(zdict)

    train_tokens = []
    for _, _, t in train_chunks:
        train_tokens.extend(tokenize(t))
        if len(train_tokens) >= 2_000_000:
            break
    train_tokens = train_tokens[:2_000_000]
    gen = GreedyMarkov().train(train_tokens)
    gen_size = gen.serialised_size()
    results["generator"] = {
        "kind": "order-2 word Markov, greedy argmax form (deterministic)",
        "training_tokens": len(train_tokens),
        "contexts": len(gen.table),
        "vocab_size": len(gen.vocab),
        "serialised_bytes": gen_size,
        "training_region": "chunks with index >= 5000 (disjoint from all samples)",
    }

    # --- paragraph pools (sample region only)
    pool = []
    for idx, pg, text in sample_chunks:
        for p in paragraphs_of(text):
            if qualifies(p):
                pool.append({"chunk": idx, "pg": pg, "text": p})
    founding = pool[0]
    corpus = pool[::37][:100]
    results["pool"] = {"qualifying_paragraphs": len(pool),
                       "corpus_paragraphs": len(corpus),
                       "corpus_pg_ids": sorted({c["pg"] for c in corpus}),
                       "sample_region": "chunks with index < 5000",
                       "paragraph_reconstruction": "chunks.txt stores hard-wrapped "
                       "lines separated by blank lines; paragraphs rebuilt at "
                       "sentence boundaries, 40-200 words (see paragraphs_of)"}

    def run_scales(paras, gen_share):
        lossless_rows, g1_rows, g2_rows = [], [], []
        for item in paras:
            data = item["text"].encode()
            lm = lossless_measure(data, zdict)
            lm["ref_zlib_nodict_ratio"] = round(
                len(zlib.compress(data, 9)) / len(data), 4)
            lm["ref_lzma_ratio"] = round(
                len(lzma.compress(data, preset=9)) / len(data), 4)
            lossless_rows.append(lm)
            g1_rows.append(generative_measure(item["text"], gen, "G1", gen_share, zdict))
            g2_rows.append(generative_measure(item["text"], gen, "G2", gen_share, zdict))
        return lossless_rows, g1_rows, g2_rows

    # --- scale 1: the founding experiment, ONE paragraph
    share1 = gen_size  # unamortised for a single paragraph: honest worst case
    l1, g1, g2 = run_scales([founding], share1)
    results["scale1_founding"] = {
        "paragraph": {"chunk": founding["chunk"], "pg": founding["pg"],
                      "sha256": sha256(founding["text"].encode()),
                      "bytes": len(founding["text"].encode()),
                      "text": founding["text"]},
        "lossless": l1[0],
        "generative_G1": g1[0],
        "generative_G2": g2[0],
    }

    # --- scale 2: corpus of paragraphs
    share2 = gen_size / len(corpus)  # amortised over the corpus run
    l2, g12, g22 = run_scales(corpus, share2)
    def summarise(rows, kind):
        s = {"n": len(rows),
             "ratio_mean": agg(rows, "ratio" if kind == "lossless" else "seed_ratio_vs_orig")}
        if kind == "lossless":
            s["byte_exact_all"] = all(r["byte_exact"] for r in rows)
            s["revive_ms"] = agg(rows, "revive_ms")
            s["ref_zlib_nodict_ratio_mean"] = agg(rows, "ref_zlib_nodict_ratio")
            s["ref_lzma_ratio_mean"] = agg(rows, "ref_lzma_ratio")
        else:
            s["seed_plus_amortised_generator_ratio_mean"] = agg(
                rows, "seed_plus_amortised_generator_ratio")
            s["seed_packed_ratio"] = agg(rows, "seed_packed_ratio_vs_orig")
            s["revive_ms"] = agg(rows, "revive_ms")
            for k in ("content_recall", "function_recovery", "token_f1",
                      "token_seq_ratio", "length_ratio"):
                s[k] = agg([r["fidelity"] for r in rows], k)
            dr = [r["fidelity"]["dropped_recall"] for r in rows
                  if r["fidelity"]["dropped_recall"] is not None]
            s["dropped_recall"] = ({"mean": round(sum(dr) / len(dr), 4),
                                    "n_with_drops": len(dr)} if dr else None)
            s["byte_exact_any"] = any(r["fidelity"]["byte_exact"] for r in rows)
        return s
    results["scale2_corpus"] = {
        "lossless": summarise(l2, "lossless"),
        "generative_G1": summarise(g12, "gen"),
        "generative_G2": summarise(g22, "gen"),
        "rows_lossless": l2,
    }

    # --- scale 3: the library, LOSSLESS path only (generative gated)
    raw = open(chunks_path, "rb").read()
    block = 256 * 1024
    t0 = time.perf_counter()
    packed = bytearray()
    manifest = []
    for off in range(0, len(raw), block):
        piece = raw[off:off + block]
        payload = lossless_eclipse(piece, zdict)
        manifest.append({"off": off, "orig_sha256": sha256(piece),
                         "packed_bytes": len(payload)})
        packed.extend(payload)
    t1 = time.perf_counter()
    revived = bytearray()
    pos = 0
    ok = True
    for entry in manifest:
        piece = bytes(packed[pos:pos + entry["packed_bytes"]])
        pos += entry["packed_bytes"]
        back = lossless_revive(piece, zdict)
        if sha256(back) != entry["orig_sha256"]:
            ok = False
        revived.extend(back)
    t2 = time.perf_counter()
    results["scale3_library_lossless"] = {
        "file": "chunks.txt (the full serving chunk corpus)",
        "orig_bytes": len(raw),
        "eclipsed_bytes": len(packed),
        "ratio": round(len(packed) / len(raw), 4),
        "blocks": len(manifest),
        "all_block_hashes_match": ok,
        "whole_file_byte_exact": bytes(revived) == raw,
        "sha256_orig": sha256(raw),
        "sha256_revived": sha256(bytes(revived)),
        "eclipse_s": round(t1 - t0, 2),
        "revive_s": round(t2 - t1, 2),
        "pcapx_reference": "PCAPX measured chunks.txt at 0.3773 (docs/PANDORA-COMPRESS.md)",
        "generative_at_this_scale": "NOT RUN -- gated next stage, not claimed",
    }

    with open(out_dir + "/results.json", "w") as f:
        json.dump(results, f, indent=1)
    print(json.dumps({k: results[k] for k in
                      ("pool", "generator", "scale3_library_lossless")}, indent=1))
    print("scale1 lossless:", json.dumps(l1[0]))
    print("scale1 G1 fidelity:", json.dumps(g1[0]["fidelity"]))
    print("scale1 G2 fidelity:", json.dumps(g2[0]["fidelity"]))
    print("scale2 lossless:", json.dumps(results["scale2_corpus"]["lossless"]))
    print("scale2 G1:", json.dumps(results["scale2_corpus"]["generative_G1"]))
    print("scale2 G2:", json.dumps(results["scale2_corpus"]["generative_G2"]))


if __name__ == "__main__":
    main()
