import numpy as np,csv,collections,subprocess,os,time
def feats(r):
    f=[float(v) for v in r[6:18]]; cls=int(r[18]); pr=float(r[19])
    oh=[0]*5; oh[cls]=1
    return f+[float(r[4])/20,(float(r[2])-float(r[1])),pr]+oh
X=[];Y=[]
for fn in ['tr_lab0.csv','tr_lab1.csv','tr_lab2.csv','tr_lab3.csv']:
    for r in csv.reader(open(fn)): X.append(feats(r)); Y.append(int(r[-1]))
X=np.array(X);Y=np.array(Y,float); mu=X.mean(0); sd=X.std(0)+1e-6; A=(X-mu)/sd
rng=np.random.default_rng(1); H=16
W1=rng.normal(0,0.3,(A.shape[1],H)); b1=np.zeros(H); W2=rng.normal(0,0.3,H); b2=0.
P=[W1,b1,W2,b2]; m=[np.zeros_like(p) for p in P]; v=[np.zeros_like(p) for p in P]
for ep in range(1,3001):
    h=np.tanh(A@W1+b1); p=1/(1+np.exp(-(h@W2+b2))); g=(p-Y)/len(Y)
    gW2=h.T@g+1e-4*W2; gb2=g.sum(); gh=np.outer(g,W2)*(1-h*h); gW1=A.T@gh+1e-4*W1; gb1=gh.sum(0)
    for i,gr in enumerate([gW1,gb1,gW2,gb2]):
        m[i]=0.9*m[i]+0.1*gr; v[i]=0.999*v[i]+0.001*gr*gr; P[i]-=0.01*(m[i]/(1-0.9**ep))/(np.sqrt(v[i]/(1-0.999**ep))+1e-8)
    W1,b1,W2,b2=P
pr=1/(1+np.exp(-(np.tanh(A@W1+b1)@W2+b2)))
print('train acc',((pr>0.5)==Y).mean(), 'positivi',Y.mean())
np.savez('dmodel.npz',W1=W1,b1=b1,W2=W2,b2=b2,mu=mu,sd=sd)
# test: per periodo, zone in ordine di probabilita', si prova fino al primo successo o a K tentativi
B='/home/claude/nbm-base/build/nbm_msk144_bench'
seg=collections.defaultdict(list)
for r in csv.reader(open('te_seg.csv')):
    x=(np.array(feats(r))-mu)/sd; q=1/(1+np.exp(-(np.tanh(x@W1+b1)@W2+b2)))
    seg[os.path.basename(r[0])].append((q,float(r[1]),float(r[2])))
for K in (4,8,12):
  ok=0; tries=0; t=time.time()
  for f in sorted(seg):
    for q,t0,t1 in sorted(seg[f],reverse=True)[:K]:
        if q<0.05: break
        tries+=1
        if 'W9XYZ' in subprocess.run([B,'test/'+f,'1','1',f'{max(0,t0-0.1):.3f}',f'{min(30,t1+0.1):.3f}'],capture_output=True,text=True).stdout: ok+=1; break
  print(f'K={K}: periodi decodificati {ok}/60 (su {len(seg)} con zone), tentativi {tries}, {time.time()-t:.0f} s')
