#!/usr/bin/env python3
"""Pandora Compress - lossless CAP-style packer (Workstream E).

Packs whole files into line-aligned blocks (~256 KiB raw each), each block
zlib-compressed independently, with a directory recording per-block and
per-file sha256. Refuses any input whose sha256 starts with a forbidden
(frozen eval) prefix.
Usage:
  pack.py pack <out.pack> <file:name> [<file:name> ...]
  pack.py verify <pack>            # unpack in memory, check every file hash
  pack.py unpack <pack> <outdir>   # write files back out, check hashes
"""
import sys, os, json, zlib, hashlib

BLOCK = int(os.environ.get("PCAPX_BLOCK", "262144"))
FORBIDDEN_PREFIXES = ("1fbc3321", "410064df")  # heldout / audit (evalproto-1)

def sha(b): return hashlib.sha256(b).hexdigest()

def pack(out_path, specs):
    files_meta = []
    blocks_blob = []   # compressed bytes in order
    dir_blocks = []    # per file: list of block dicts (offsets filled later)
    for path, name in specs:
        data = open(path, "rb").read()
        h = sha(data)
        if h.startswith(FORBIDDEN_PREFIXES):
            print(f"REFUSED frozen-eval input: {name} {h}"); sys.exit(3)
        # line-aligned blocks
        fblocks = []
        pos = 0; n = len(data)
        while pos < n:
            end = min(pos + BLOCK, n)
            if end < n:
                nl = data.rfind(b"\n", pos, end)
                if nl > pos: end = nl + 1
                else:
                    # single line longer than the block target: the block is
                    # that whole line (lines are never split)
                    nl2 = data.find(b"\n", pos)
                    end = n if nl2 < 0 else nl2 + 1
            raw = data[pos:end]
            comp = zlib.compress(raw, 9)
            fblocks.append({"raw_off": pos, "rlen": len(raw), "clen": len(comp),
                            "sha": sha(raw), "_comp": comp})
            blocks_blob.append(comp)
            pos = end
        if n == 0:
            fblocks = []
        files_meta.append({"name": name, "path": path, "size": n, "sha256": h,
                           "blocks": fblocks})
        print(f"packed {name}: {n} B in {len(fblocks)} blocks")
    # assign pack offsets: header = magic(8) + dirlen(8) ; dir json ; blocks
    dir_obj = {"format": "PANDORA-CAPX/1", "block_target": BLOCK, "files": []}
    for fm in files_meta:
        fentry = {"name": fm["name"], "size": fm["size"], "sha256": fm["sha256"], "blocks": []}
        for b in fm["blocks"]:
            fentry["blocks"].append({"raw_off": b["raw_off"], "rlen": b["rlen"],
                                     "clen": b["clen"], "sha": b["sha"], "pack_off": 0})
        dir_obj["files"].append(fentry)
    # iterate to fixpoint for dir length (offsets depend on dir size)
    off = 0
    for _ in range(10):
        dir_bytes = json.dumps(dir_obj, separators=(",", ":")).encode()
        base = 16 + len(dir_bytes)
        cur = base
        changed = False
        bi = 0
        for fi, fm in enumerate(files_meta):
            for bj, b in enumerate(fm["blocks"]):
                if dir_obj["files"][fi]["blocks"][bj]["pack_off"] != cur: changed = True
                dir_obj["files"][fi]["blocks"][bj]["pack_off"] = cur
                cur += b["clen"]
        if not changed: break
    dir_bytes = json.dumps(dir_obj, separators=(",", ":")).encode()
    with open(out_path, "wb") as f:
        f.write(b"PCAPX001")
        f.write(len(dir_bytes).to_bytes(8, "big"))
        f.write(dir_bytes)
        for comp in blocks_blob: f.write(comp)
    total_raw = sum(fm["size"] for fm in files_meta)
    total_pack = os.path.getsize(out_path)
    print(f"PACK DONE raw={total_raw} pack={total_pack} ratio={total_pack/total_raw:.4f} "
          f"compression={total_raw/total_pack:.2f}x -> {out_path}")
    return dir_obj

def load_dir(pack_path):
    with open(pack_path, "rb") as f:
        magic = f.read(8)
        assert magic == b"PCAPX001", magic
        dl = int.from_bytes(f.read(8), "big")
        return json.loads(f.read(dl))

def read_block(f, b):
    f.seek(b["pack_off"]); comp = f.read(b["clen"])
    raw = zlib.decompress(comp)
    assert len(raw) == b["rlen"] and sha(raw) == b["sha"], "block hash mismatch"
    return raw

def verify(pack_path, outdir=None):
    d = load_dir(pack_path)
    ok = True
    with open(pack_path, "rb") as f:
        for fe in d["files"]:
            buf = []
            for b in fe["blocks"]: buf.append(read_block(f, b))
            data = b"".join(buf)
            h = sha(data); good = (h == fe["sha256"] and len(data) == fe["size"])
            ok = ok and good
            print(f"{'OK ' if good else 'BAD'} {fe['name']}: {len(data)} B sha256={h}")
            if outdir:
                os.makedirs(outdir, exist_ok=True)
                open(os.path.join(outdir, fe["name"]), "wb").write(data)
    print("ROUNDTRIP", "PASS" if ok else "FAIL")
    return 0 if ok else 1

if __name__ == "__main__":
    cmd = sys.argv[1]
    if cmd == "pack":
        specs = []
        for a in sys.argv[3:]:
            p, nm = a.rsplit(":", 1); specs.append((p, nm))
        pack(sys.argv[2], specs)
    elif cmd == "verify":
        sys.exit(verify(sys.argv[2]))
    elif cmd == "unpack":
        sys.exit(verify(sys.argv[2], sys.argv[3]))
