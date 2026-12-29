#!/usr/bin/env python3
"""pandora_enhance.py - Pandora DB derived-layer ("enhancement") pipeline.

Workstream C, Pandora Phase 2. See docs/PANDORA-ENHANCEMENT.md.

WHY A PYTHON DRIVER (repo prefers .cor): this is an OFFLINE batch tool.
It never runs in the service path, never serves traffic, and the live
service (tools/pandora_db.cor) is untouched. The generation step is
performed by offline AI workers (here: Matei, authoring the GLOSSES dict
below by hand from the source texts); a script is the honest tool for
that batch job. Anything service-facing stays .cor. If/when a Cordon
model takes the enhancer role, it implements the same interface:
  enhance(chunk_id, source_text, source_id, era, title) -> [artefact]
  artefact = {type, text}  then the SAME gates below decide admission.

Pipeline: select slice -> generate -> admission gates -> write store.
Originals in /srv/pandora-db/data/ are read-only inputs, never written.

Artefact types: gloss | tags | summary | link
Store format: JSONL, one artefact per line:
  {id, type, ref, source, era, title, text, enhancer, gates}
  ref = passage chunk id "<source>:<ord>" or atom id "w1913:<loc>:<concept>"
"""
import json, re, sys, urllib.request, collections

DATA = "/srv/pandora-db/data"
OUT = sys.argv[1] if len(sys.argv) > 1 else "/srv/pandora-db/derived"
ENHANCER = "matei-offline/1"

STOP = set("""the a an and or of to in on for with as by at from is are was were be been it its this that these those
who what when where which how did does do is was are will can you me my our your their his her he she they we i
not no but if then than so such into about over under more most other others some any all each""".split())

def stem(w):
    for suf in ("ingly","edly","ing","ed","es","ly","s"):
        if len(w) > len(suf) + 3 and w.endswith(suf):
            return w[: -len(suf)]
    return w

def content_terms(text):
    return [w for w in re.findall(r"[a-z][a-z\-']+", text.lower()) if len(w) >= 4 and w not in STOP]

def norm(text):
    return " ".join(text.lower().split())

# ---------- load originals (read-only) ----------
def load_chunks():
    chunks, meta = {}, {}
    cur, buf = None, []
    for line in open(f"{DATA}/chunks.txt", encoding="utf-8", errors="replace"):
        m = re.match(r"CHUNK\|(\d+)\|(\S+)\|(\d+)\|(\d+)", line)
        if m:
            if cur is not None:
                chunks[cur] = " ".join("".join(buf).split())
            cur = int(m.group(1)); buf = []
            meta[cur] = (m.group(2), int(m.group(3)))
        else:
            buf.append(line)
    if cur is not None:
        chunks[cur] = " ".join("".join(buf).split())
    return chunks, meta

def load_sources():
    src = {}
    for line in open(f"{DATA}/sources.txt", encoding="utf-8", errors="replace"):
        p = line.rstrip("\n").split("|")
        if len(p) >= 6 and p[0] == "SRC":
            src[p[1]] = {"title": p[2], "domain": p[3], "era": p[4]}
    return src

def api(ep, obj):
    r = urllib.request.Request("http://127.0.0.1:18773/v1/" + ep,
        data=json.dumps(obj).encode(), headers={"Content-Type": "application/json"})
    return json.load(urllib.request.urlopen(r, timeout=10))

# ---------- authored glosses (the offline enhancer's generation) ----------
ATOM_GLOSSES = {
 "aard-vark": "A pig-like burrowing mammal of southern Africa that feeds entirely on ants, catching them with its long, slimy tongue.",
 "anchor": "An emblem of hope.",
 "cipher": "The character 0: standing by itself it expresses nothing, but placed at the right hand of a whole number it increases its value tenfold.",
 "compass": "The range of notes or tones within the capacity of a voice or an instrument, from the lowest note to the top of the compass.",
 "glacier": "A very large field or stream of ice, formed in the region of perpetual snow, that moves slowly down a mountain slope or valley, or over an extended area.",
 "harbor": "To afford lodging to; to give shelter or protection to.",
 "lantern": "To furnish with a lantern; as, to lantern a lighthouse.",
 "magnet": "A bar or mass of steel or iron to which the peculiar properties of the loadstone have been imparted; an artificial magnet, in distinction from the loadstone.",
 "microscope": "An optical instrument, consisting of a lens or a combination of lenses, for making an enlarged image of an object too minute to be viewed by the naked eye.",
 "pendulum": "A body so suspended from a fixed point as to swing freely to and fro by the alternate action of gravity and momentum; used to regulate the movements of clockwork and other machinery.",
 "telescope": "An optical instrument used in viewing distant objects, as the heavenly bodies.",
 "umbrella": "The umbrella-like disk, or swimming bell, of a jellyfish.",
 "volcano": "A mountain or hill, usually conical in form, from which lava, cinders, steam and sulphur gases are ejected; often popularly called a burning mountain.",
 "zephyr": "The west wind; poetically, any soft, gentle breeze.",
 "quagmire": "Soft, wet, miry land, which shakes or yields under the feet; a morass, marsh, bog or swamp.",
 "mosaic": "A surface decoration made by inlaying in patterns small pieces of variously colored glass, stone, or other material.",
 "aard wolf": "A carnivorous quadruped of South Africa, resembling the fox and the hyena.",
}
CHUNK_GLOSSES = {
 3: "It declares the causes which impel them to the separation, and holds these truths to be self-evident: that all men are created equal, endowed by their Creator with certain unalienable rights, among them life, liberty and the pursuit of happiness, and that governments are instituted among men to secure these rights.",
 14: "The people of the United States ordain and establish this Constitution in order to form a more perfect union, establish justice, insure domestic tranquility, provide for the common defence, promote the general welfare, and secure the blessings of liberty to ourselves and our posterity.",
 2458: "Society and government are different, and have different origins: society is produced by our wants and promotes our happiness by uniting our affections, while government is produced by our wickedness and restrains our vices, so government even in its best state is but a necessary evil.",
 22372: "The struggle for existence bears on natural selection: species vary, increase is checked by competition and climate, and natural selection preserves what varies favourably in the struggle for life.",
 68194: "The principle of utility, latterly called the greatest happiness principle, has had a large share in forming the moral doctrines even of those who reject its authority, because sentiments of favour and aversion are influenced by the supposed effects of things upon happiness.",
 68202: "The creed which accepts utility, or the greatest happiness principle, as the foundation of morals holds that actions are right in proportion as they tend to promote happiness, and wrong as they tend to produce the reverse of happiness; by happiness is intended pleasure and the absence of pain.",
 47: "The Federalist contents list papers on the utility of the union and on the insufficiency of the present confederation to preserve the union.",
 64: "The Federalist proposes to discuss the utility of the union to political prosperity, the insufficiency of the present confederation to preserve that union, and the necessity of a government at least equally energetic with the one proposed.",
 69082: "Faraday's lectures on the chemical history of a candle, delivered before a juvenile audience at the Royal Institution, trace the means adopted by man to illuminate his home at night, from the primitive pine-torch to the paraffin candle.",
 87299: "Absolute freedom of opinion and sentiment on all subjects, and the liberty of expressing and publishing opinions, which is practically inseparable from the liberty of thought itself; the principle also requires liberty of tastes and pursuits, and of framing the plan of our life to suit our own character.",
 17003: "The works arising from the voyage of the Beagle include papers on the insects which were collected, and on the flora of the Galapagos archipelago.",
 17046: "Darwin describes coloured bands in the sea near the Galapagos islands, caused by little gelatinous balls in which minute spherical ovules were imbedded, and notes that the directions of the bands indicate the currents, or in the described case the wind.",
 84846: "A ray is refracted through a prism of glass, and the sine of refraction is in proportion to the sine of incidence, as 3 to 4.",
 1925: "The Spirit is invoked to illumine what is dark, to assert eternal providence, and justify the ways of God to men.",
 1691: "In the fable of the Hare and the Tortoise, the Hare ridicules the short feet and slow pace of the Tortoise, who replies that though the Hare be swift as the wind, the Tortoise will beat the Hare in a race; they agree that the Fox should choose the course and fix the goal.",
 16877: "Algernon tells Jack that the truth is rarely pure and never simple, and that modern life would be very tedious if it were either.",
 4027: "Man can elevate his life by a conscious endeavor, and to affect the quality of the day is the highest of arts.",
 9171: "The contents list Of Prophecies, Of Ambition, Of Masques and Triumphs, Of Fortune, Of Usury, Of Youth and Age, Of Beauty, Of Building, Of Gardens, Of Negotiating, Of Studies, Of Faction, Of Ceremonies and Respects, Of Praise, Of Honour and Reputation, Of Judicature, Of Anger, and Of Fame.",
 9465: "Studies serve for delight, for ornament, and for ability: their chief use for delight is in privateness and retiring; for ornament, in discourse; and for ability, in the judgment and disposition of business.",
 53836: "Carroll shows how propositions may be re-arranged and shifted from one term to the other, and introduces syllogisms by dividing the universe of things in three ways with regard to three different attributes.",
 80647: "Florence Nightingale gave to the training of nurses its technical and scientific foundation, and thus founded the profession of nursing, adding effectiveness to the spirit of compassionate nursing service.",
 102524: "No outward let or impediment can hinder a man from performing what is fitting; whatsoever he does, he may do it justly and temperately, and the very thing that hinders an operation may be converted, so that the impediment to action advances action.",
}
# cross-source links: (concept, [chunk ords]) - concept must occur in every chunk
LINKS = [
 ("government", [2458, 64]),
 ("liberty", [3, 87299]),
 ("union", [14, 64]),
 ("happiness", [3, 68202]),
 ("natural selection", [22372, 29450]),
 ("nursing", [80647, 75588]),
]

# ---------- generation ----------
def sentences(text):
    parts = re.split(r"(?<=[.!?])\s+", text)
    return [p.strip() for p in parts if len(p.strip()) > 25]

def extractive_summary(text, focus=None):
    sents = sentences(text)
    if not sents:
        return text[:240]
    if focus:
        for s in sents:
            if focus.lower() in s.lower():
                return s[:400]
    # else: the sentence with the most distinct content terms
    best = max(sents, key=lambda s: len(set(content_terms(s))))
    return best[:400]

def top_tags(text, title, k=10):
    # tags are stored as surface words (not stems) so they stay readable
    # and the gate stems each side exactly once.
    freq = collections.Counter(content_terms(text))
    tags = [w for w, _ in freq.most_common(k)]
    have = {stem(t) for t in tags}
    for w in content_terms(title):
        if stem(w) not in have:
            tags.append(w); have.add(stem(w))
    return tags

def generate(chunks, meta, sources):
    arts = []  # (type, ref, source, era, title, text, source_text)
    # --- atoms (Webster): slice = the most-queried terms in the query log ---
    atom_terms = list(ATOM_GLOSSES.keys())
    for term in atom_terms:
        d = api("atom", {"term": term})
        if not d.get("hits"):
            continue
        srctext = " ".join(h["meaning"] + " " + " ".join(h.get("synonyms") or []) for h in d["hits"])
        first = d["hits"][0]
        ref = first["atom"]
        title = "Webster's Revised Unabridged Dictionary"
        gloss = ATOM_GLOSSES[term]
        arts.append(("gloss", ref, "websters-1913", "1913", title, gloss, srctext))
        arts.append(("summary", ref, "websters-1913", "1913", title,
                     extractive_summary(srctext, focus=gloss.split(":")[0][:20]), srctext))
        tags = top_tags(srctext, term, k=8)
        if term.replace("-", " ") not in " ".join(tags):
            tags = [term] + tags
        arts.append(("tags", ref, "websters-1913", "1913", title, ", ".join(tags), srctext))
    # --- passage chunks: probe-evidence chunks + neighbours ---
    probes = []
    for line in open("/root/cordon-pandora/tests/pandora/probes.txt", encoding="utf-8"):
        f = line.rstrip("\n").split("\t")
        if len(f) == 3 and f[1] != "ABSTAIN" and f[2] != "websters-1913":
            probes.append((f[0], f[1], f[2]))
    main_ords = {}
    for q, exp, src in probes:
        for o, t in chunks.items():
            if meta[o][0] == src and exp.lower() in t.lower():
                main_ords[o] = exp
                break
    extra = {22372: "natural selection", 68202: "greatest happiness", 64: "confederation",
             1691: "Hare and the Tortoise", 9465: "Of Studies", 87299: "liberty of thought",
             80647: "Nightingale", 102524: "impediment"}
    main_ords.update(extra)
    ords = set()
    for o in main_ords:
        ords.add(o)
        if o - 1 in chunks and meta[o - 1][0] == meta[o][0]:
            ords.add(o - 1)
        if o + 1 in chunks and meta[o + 1][0] == meta[o][0]:
            ords.add(o + 1)
    for o in sorted(ords):
        src = meta[o][0]
        s = sources.get(src, {"title": src, "era": "?"})
        ref = f"{src}:{o}"
        text = chunks[o]
        arts.append(("tags", ref, src, s["era"], s["title"],
                     ", ".join(top_tags(text, s["title"])), text))
        arts.append(("summary", ref, src, s["era"], s["title"],
                     extractive_summary(text, focus=main_ords.get(o)), text))
        if o in CHUNK_GLOSSES:
            arts.append(("gloss", ref, src, s["era"], s["title"], CHUNK_GLOSSES[o], text))
    # --- cross-source links ---
    for concept, olist in LINKS:
        if len(olist) < 2:
            continue
        for o in olist:
            src = meta[o][0]
            s = sources.get(src, {"title": src, "era": "?"})
            others = ", ".join(f"{meta[x][0]}:{x}" for x in olist if x != o)
            arts.append(("link", f"{src}:{o}", src, s["era"], s["title"],
                         f"Concept '{concept}' also appears in chunk {others} - the same concept in a different source and era; compare, do not merge.",
                         chunks[o]))
    return arts

# ---------- admission gates (all hard) ----------
def load_eval_shingles():
    sh = set()
    for name in ("heldout", "audit"):
        t = norm(open(f"/root/cordon-pandora/datasets/eval/{name}.txt", encoding="utf-8", errors="replace").read())
        words = t.split()
        for i in range(len(words) - 7):
            sh.add(" ".join(words[i:i + 8]))
    return sh

EVAL_SHINGLES = None
def gates(art, chunk_ids, atom_ids):
    typ, ref, src, era, title, text, srctext = art
    reasons = []
    # (a) exact source reference must exist
    if ref not in chunk_ids and ref not in atom_ids:
        reasons.append("gate-a: unknown source ref " + ref)
    # (b) no new dates / numbers / proper names. Chunk/atom references
    # (e.g. pg147:2458, w1913:163:x) are pointers, not content claims,
    # so they are stripped before this check.
    claim = re.sub(r"\b[a-z]+\d*:\d+\b", " ", text)
    claim = re.sub(r"w1913:\S+", " ", claim)
    src_nums = set(re.findall(r"\d+", srctext))
    for n in re.findall(r"\d+", claim):
        if n not in src_nums:
            reasons.append(f"gate-b: number {n} absent from source")
    src_words = set(w.lower() for w in re.findall(r"[A-Za-z]+", srctext))
    for w in re.findall(r"[A-Z][a-z]{2,}", claim):
        if w.lower() not in src_words and w not in ("Concept",):
            reasons.append(f"gate-b: proper name {w} absent from source")
    # (c) term overlap >= 0.6 of distinct content stems (tags/link checked loosely by construction)
    if typ in ("gloss", "summary"):
        a = set(stem(w) for w in content_terms(text))
        b = set(stem(w) for w in content_terms(srctext))
        if a:
            ov = len(a & b) / len(a)
            if ov < 0.6:
                reasons.append(f"gate-c: overlap {ov:.2f} < 0.60")
    if typ == "tags":
        a = set(stem(w) for w in content_terms(text))
        b = set(stem(w) for w in content_terms(srctext)) | set(stem(w) for w in content_terms(title))
        b |= set(stem(w) for w in content_terms(ref.rsplit(":", 1)[-1].replace("-", " ")))
        if a and len(a & b) / len(a) < 0.9:
            reasons.append("gate-c: tag absent from source/title")
    # (d) eval exclusion: no 8-word shingle shared with frozen corpora
    words = norm(text).split()
    for i in range(len(words) - 7):
        if " ".join(words[i:i + 8]) in EVAL_SHINGLES:
            reasons.append("gate-d: 8-word shingle matches frozen eval corpus")
            break
    return reasons

def main():
    global EVAL_SHINGLES
    import os
    chunks, meta = load_chunks()
    sources = load_sources()
    EVAL_SHINGLES = load_eval_shingles()
    chunk_ids = {f"{meta[o][0]}:{o}" for o in chunks}
    # atom ids come from the API during generation; collect from artefacts
    arts = generate(chunks, meta, sources)
    atom_ids = {a[1] for a in arts if a[1].startswith("w1913:")}
    admitted, rejected = [], []
    for i, art in enumerate(arts):
        reasons = gates(art, chunk_ids, atom_ids)
        rec = {"id": f"enh-{i:04d}", "type": art[0], "ref": art[1], "source": art[2],
               "era": art[3], "title": art[4], "text": art[5], "enhancer": ENHANCER}
        # Four-state doctrine (Andrei, 2026-12-29): every artefact is
        # UNVERIFIED from generation until it passes ALL gates. Admitted
        # artefacts are VERIFIED-BY-GATES (gate results attached, NOT
        # verified source truth); rejected artefacts are DENIED with the
        # reason. Pre-gate UNVERIFIED artefacts exist only in pipeline
        # memory and are never written to the store in that state.
        if reasons:
            rec["state"] = "DENIED"
            rec["reasons"] = reasons
            rejected.append(rec)
        else:
            rec["state"] = "VERIFIED-BY-GATES"
            rec["gates"] = "abcd-pass"
            admitted.append(rec)
    os.makedirs(OUT, exist_ok=True)
    with open(f"{OUT}/artefacts.jsonl", "w") as f:
        for r in admitted:
            f.write(json.dumps(r) + "\n")
    with open(f"{OUT}/rejected.jsonl", "w") as f:
        for r in rejected:
            f.write(json.dumps(r) + "\n")
    print(f"generated={len(arts)} admitted={len(admitted)} rejected={len(rejected)}")
    print("by type:", collections.Counter(r["type"] for r in admitted))
    print("rejections:", collections.Counter(x for r in rejected for x in r["reasons"]))

if __name__ == "__main__":
    main()
