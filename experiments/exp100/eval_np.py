import numpy as np, sys, heapq
V,L,D,H,HD,M,S = 768,4,128,4,32,512,64
def load(path):
    b=open(path,'rb').read()
    i=b.find(b'\ndata\n')
    hdr=b[:i].decode().split('\n')
    merges=[]; order=[]
    for ln in hdr:
        w=ln.split()
        if w and w[0]=='merge': merges.append((int(w[1]),int(w[2])))
        if w and w[0]=='param': order.append(w[1])
    p=i+6
    W={}
    specs={}
    for name in order:
        pass
    # sizes from header param lines
    sizes={}
    shapes={}
    for ln in hdr:
        w=ln.split()
        if w and w[0]=='param':
            sizes[w[1]]=int(w[3])*int(w[4]); shapes[w[1]]=(int(w[3]),int(w[4]))
    for name in order:
        n=sizes[name]
        W[name]=np.frombuffer(b,dtype='<f8',count=n,offset=p).astype(np.float32).reshape(shapes[name])
        p+=8*n
    return merges,W
def encode(text,merges):
    rank={}
    for i,(a,b_) in enumerate(merges): rank[(a<<16)|b_]=i
    data=text.encode('utf-8') if isinstance(text,str) else text
    n=len(data)
    val=list(data); prev=[i-1 for i in range(n)]; nxt=[i+1 if i+1<n else -1 for i in range(n)]; alive=[1]*n
    pq=[]
    def push(p):
        if p<0 or not alive[p]: return
        q=nxt[p]
        if q<0 or not alive[q]: return
        k=(val[p]<<16)|val[q]
        if k in rank: heapq.heappush(pq,(rank[k],p))
    for i in range(n-1): push(i)
    while pq:
        r,p=heapq.heappop(pq)
        if not alive[p]: continue
        q=nxt[p]
        if q<0 or not alive[q]: continue
        k=(val[p]<<16)|val[q]
        if k not in rank or rank[k]!=r: continue
        val[p]=256+r; alive[q]=0
        nq=nxt[q]; nxt[p]=nq
        if nq>=0: prev[nq]=p
        push(prev[p]); push(p)
    out=[]; p=0
    while p>=0:
        if alive[p]: out.append(val[p])
        p=nxt[p]
    return out
def ln(x,g,b):
    m=x.mean(-1,keepdims=True)
    v=((x-m)**2).mean(-1,keepdims=True)
    return (x-m)/np.sqrt(v+np.float32(1e-5))*g+b
def fwd(W,win):
    T=S
    x=W['emb'][win[:T]]+W['pos'][:T]
    for l in range(L):
        p=f'l{l}.'
        h=ln(x,W[p+'ln1g'][0],W[p+'ln1b'][0])
        q=h@W[p+'wq']; k=h@W[p+'wk']; v=h@W[p+'wv']
        att=np.zeros((T,D),np.float32)
        for hd in range(H):
            qs=q[:,hd*HD:(hd+1)*HD]; ks=k[:,hd*HD:(hd+1)*HD]; vs=v[:,hd*HD:(hd+1)*HD]
            sc=(qs@ks.T)*np.float32(1/np.sqrt(np.float32(HD)))
            mask=np.triu(np.ones((T,T),bool),1)
            sc=np.where(mask,np.float32(-1e30),sc)
            sc=sc-sc.max(-1,keepdims=True)
            e=np.exp(sc); e=np.where(mask,0,e)
            pr=e/e.sum(-1,keepdims=True)
            att[:,hd*HD:(hd+1)*HD]=pr@vs
        x1=x+att@W[p+'wo']
        h2=ln(x1,W[p+'ln2g'][0],W[p+'ln2b'][0])
        pre=h2@W[p+'w1']+W[p+'b1'][0]
        act=np.maximum(pre,0)
        x=x1+act@W[p+'w2']+W[p+'b2'][0]
    xf=ln(x,W['lnfg'][0],W['lnfb'][0])
    lg=(xf@W['wout']+W['bout'][0]).astype(np.float64)
    lg=lg-lg.max(-1,keepdims=True)
    e=np.exp(lg); pr=e/e.sum(-1,keepdims=True)
    tgt=np.array(win[1:T+1])
    return float(np.mean(-np.log(pr[np.arange(T),tgt]+1e-9))), lg
def windows_loss(W,ids,nw):
    span=len(ids)-S-1
    tot=0
    for w in range(nw):
        st=(w*113)%span; st-=st%9
        tot+=fwd(W,ids[st:st+S+1])[0]
    return tot/nw
if __name__=='__main__':
    merges,W=load(sys.argv[1])
    ids=encode(open(sys.argv[2],'rb').read(),merges)
    print('TOKENS',len(ids))
    print('EVAL8 %.15f'%windows_loss(W,ids,8))
    print('EVAL32 %.15f'%windows_loss(W,ids,32))
