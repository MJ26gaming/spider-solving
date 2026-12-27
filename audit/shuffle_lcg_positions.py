import numpy as np
from scipy import stats as st
# positional chi-square of the raw plspider shuffle (vectorised, independent reimplementation)
def decks(seeds):
    n=len(seeds); s=np.tile(np.arange(104,dtype=np.int16),(n,1)); x=seeds.astype(np.uint64); r=np.arange(n)
    for i in range(103,-1,-1):
        x=(x*214013+2531011)&0x7fffffff; j=((x>>np.uint64(16))%np.uint64(i+1)).astype(np.int64)
        t=s[r,j].copy(); s[r,j]=s[:,i]; s[:,i]=t
    return s%52
for name,base in (("seeds 1-32000",None),("seeds 1-1M",1),("random seeds 1M",-1)):
    N=32000 if base is None else 1_000_000
    sd=np.arange(1,N+1) if base!=-1 else np.random.default_rng(5).integers(0,2**31,N)
    cnt=np.zeros((104,52)); same=0
    for k in range(0,N,50000):
        d=decks(sd[k:k+50000]).astype(np.int64); cnt+=np.bincount((np.arange(104)*52+d).ravel(),minlength=104*52).reshape(104,52); same+=(d[:,:-1]==d[:,1:]).sum()
    e=N/52; x=((cnt-e)**2/e).sum()*103/104
    print(f"{name}: card by position chi2 {x:.0f} on 5253, p={st.chi2.sf(x,5253):.3g}; excess rms per cell {np.sqrt(max(0,(x-5253)/5253/e))*100:.2f}%")
