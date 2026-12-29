#!/usr/bin/env python3
"""Build the paged-serving sidecar index (.pidx) for a PCAPX pack of the
Pandora serving files (atoms.txt, chunks.txt, chunkmeta.txt, index.txt,
sources.txt). Records, per file, the raw start offset of each block, plus:
  term_block:   index term -> block idx in index.txt
  concept_block: atom concept -> sorted block idxs in atoms.txt
  links:        atom ordinal -> [synonym names] (server resolution rules)
  meta_block_start_ord: first chunk ordinal of each chunkmeta block
  chunk_block_starts: raw start offsets of chunks.txt blocks (bisect by blob off)
  stats: counts
"""
import sys, os, json, zlib, hashlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pack import load_dir, read_block

def main(pack_path, out_path):
    d = load_dir(pack_path)
    files = {fe["name"]: fe for fe in d["files"]}
    out = {"format": "PANDORA-PIDX/1", "pack_sha256": hashlib.sha256(open(pack_path,'rb').read()).hexdigest(),
           "files": {}}
    for name, fe in files.items():
        out["files"][name] = {"size": fe["size"], "sha256": fe["sha256"],
                              "block_starts": [b["raw_off"] for b in fe["blocks"]],
                              "n_blocks": len(fe["blocks"])}
    with open(pack_path, "rb") as f:
        def blocks(name):
            for i, b in enumerate(files[name]["blocks"]):
                yield i, read_block(f, b)
        # --- atoms: concept -> blocks, id -> concept, links ---
        concept_block = {}
        id_concept = {}
        atom_lines = []  # (ord, block_idx, from_id, to_raw)
        links_raw = []
        n_atoms = 0
        for bi, raw in blocks("atoms.txt"):
            for line in raw.decode("utf-8", "surrogateescape").split("\n"):
                if line.startswith("ATOM|"):
                    pc = line.find("|concept=", 5); pp = line.find("|pos=", pc)
                    concept = line[pc+9:pp]
                    aid = line[8:pc]
                    id_concept[aid] = concept
                    concept_block.setdefault(concept, set()).add(bi)
                    n_atoms += 1
                elif line.startswith("LINK|"):
                    pr = line.find("|rel=", 5); pt = line.find("|to=", pr)
                    links_raw.append((line[10:pr], line[pt+4:]))
                    atom_lines.append(None)
            # ordinals: ATOM lines in file order; track count before links
        # second pass for link from-ordinals: rebuild id->ord
        id_ord = {}
        ordc = 0
        for bi, raw in blocks("atoms.txt"):
            for line in raw.decode("utf-8", "surrogateescape").split("\n"):
                if line.startswith("ATOM|"):
                    pc = line.find("|concept=", 5)
                    id_ord[line[8:pc]] = ordc; ordc += 1
        links = {}
        for frm, to in links_raw:
            if frm not in id_ord: continue
            if to.startswith("term:"): name = to[5:]
            elif to.startswith("w1913:"): name = id_concept.get(to, "")
            else: name = to
            if name: links.setdefault(str(id_ord[frm]), []).append(name)
        out["concept_block"] = {k: sorted(v) for k, v in concept_block.items()}
        # atom ordinal at start of each atoms block
        abso = []; cnt = 0
        for bi, raw in blocks("atoms.txt"):
            abso.append(cnt)
            cnt += sum(1 for ln in raw.decode("utf-8", "surrogateescape").split("\n") if ln.startswith("ATOM|"))
        out["atoms_block_start_ord"] = abso
        out["links"] = links
        out["n_atoms"] = n_atoms
        out["n_concepts"] = len(concept_block)
        out["n_links"] = sum(len(v) for v in links.values())
        print("atoms done", n_atoms, len(concept_block), out["n_links"])
        # --- index: term -> (block, offset-in-block, line length) ---
        term_loc = {}
        for bi, raw in blocks("index.txt"):
            pos = 0
            for line in raw.split(b"\n"):
                if line.startswith(b"TERM|"):
                    bar = line.find(b"|", 5)
                    term_loc[line[5:bar].decode("utf-8", "surrogateescape")] = [bi, pos, len(line)]
                pos += len(line) + 1
        out["term_loc"] = term_loc
        out["n_terms"] = len(term_loc)
        print("terms done", len(term_loc))
        # --- chunkmeta: first ord per block ---
        starts = []
        n_chunks = 0
        for bi, raw in blocks("chunkmeta.txt"):
            first = None
            for line in raw.decode("utf-8", "surrogateescape").split("\n"):
                if line.startswith("C|"):
                    o = int(line.split("|", 3)[1])
                    if first is None: first = o
                    n_chunks = o + 1
            starts.append(first)
        out["meta_block_start_ord"] = starts
        out["n_chunks"] = n_chunks
        # per-ord line offset/length inside its chunkmeta block
        moff = [0] * n_chunks; mlen = [0] * n_chunks
        for bi, raw in blocks("chunkmeta.txt"):
            pos = 0
            for line in raw.split(b"\n"):
                if line.startswith(b"C|"):
                    o = int(line.split(b"|", 3)[1])
                    moff[o] = pos; mlen[o] = len(line)
                pos += len(line) + 1
        out["meta_line_off"] = moff; out["meta_line_len"] = mlen
        print("chunks done", n_chunks)
        # --- sources count ---
        ns = 0
        for bi, raw in blocks("sources.txt"):
            for line in raw.decode("utf-8", "surrogateescape").split("\n"):
                if line.startswith("SRC|"): ns += 1
        out["n_sources"] = ns
    with open(out_path, "w") as f: json.dump(out, f, separators=(",", ":"))
    print("PIDX DONE", out_path, os.path.getsize(out_path))

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
