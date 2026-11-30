import json,glob,re,numpy as np,feat,random
truth={}
for t in glob.glob('/tmp/n2/truth*.json'): truth.update(json.load(open(t)))
def norm(m): return ' '.join(m.split()).replace('+0','+0')
X=[];Y=[];M=[]
for fn in glob.glob('/tmp/n2/out_*.txt'):
    cur=None
    for l in open(fn):
        if l.startswith('#FILE'): cur=l.split()[1]; continue
        d=feat.parse(l)
        if not d: continue
        sent=truth.get(cur,[])
        y=1 if d['msg'] in sent else 0
        X.append(feat.features(d)); Y.append(y); M.append((cur,d['msg'],d['snr']))
X=np.array(X);Y=np.array(Y)
print('decodifiche',len(Y),'vere',Y.sum(),'false',(1-Y).sum())
for (c,m,s),y in zip(M,Y):
    if not y: print('  FALSA',c,s,m)
np.save('/tmp/n2/X.npy',X); np.save('/tmp/n2/Y.npy',Y)
