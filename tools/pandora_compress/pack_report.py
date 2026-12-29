#!/usr/bin/env python3
import sys
sys.path.insert(0, "/root/pandora-compress")
from pack import load_dir
for p in sys.argv[1:]:
    d = load_dir(p)
    print("PACK", p)
    tr = tc = 0
    for fe in d["files"]:
        c = sum(b["clen"] for b in fe["blocks"])
        tr += fe["size"]; tc += c
        print(f"  {fe['name']}: raw={fe['size']} packed_blocks={c} ratio={c/fe['size']:.4f} blocks={len(fe['blocks'])}")
    import os
    print(f"  TOTAL raw={tr} blocks_sum={tc} file={os.path.getsize(p)} ratio_file={os.path.getsize(p)/tr:.4f}")
