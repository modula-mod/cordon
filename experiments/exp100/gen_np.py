import numpy as np, sys
sys.argv=[sys.argv[0]]+sys.argv[1:]
from eval_np import load, encode, fwd, S
merges,W=load(sys.argv[1])
prompt=sys.argv[2]
def expand(t):
    if t<256: return bytes([t])
    a,b=merges[t-256]
    return expand(a)+expand(b)
ids=encode(prompt,merges)
out=[]
for _ in range(48):
    win=[0]*S
    for t in ids:
        win=win[1:]+[t]
    _,lg=fwd(W,win+[0])
    nxt=int(np.argmax(lg[S-1]))
    ids.append(nxt); out.append(nxt)
print(repr((prompt.encode()+b''.join(expand(t) for t in out)).decode('utf-8','replace')))
