import numpy as np,json,csv,sys
C=["meteor","aircraft","spark","carrier","noise"]
def load(name):
    lab={}
    for f in __import__('glob').glob(f"{name}/labels_*.json"):
        for e in json.load(open(f)): lab[e["file"]]=e["events"]
    X=[];Y=[];meta=[]
    for r in csv.reader(open(f"{name}.csv")):
        fn=r[0];t0,t1,tp=float(r[1]),float(r[2]),float(r[3]);f=[float(v) for v in r[6:18]]
        best,bo="noise",0
        for c,a,b in lab.get(fn,[]):
            if c=="aircraft":
                m=(a+b)/2; sdv=(b-a)/4; a,b=m-1.2*sdv,m+1.2*sdv
            if c in("meteor","spark") and not (a-0.05<=tp<=b+0.05): continue
            o=min(t1,b)-max(t0,a)
            if o>bo: best,bo=c,o
        X.append(f);Y.append(C.index(best));meta.append((fn,t0,t1))
    return np.array(X,float),np.array(Y),meta
Xtr,Ytr,_=load("train");Xte,Yte,_=load("test")
print("train",np.bincount(Ytr,minlength=5),"test",np.bincount(Yte,minlength=5))
mu=Xtr.mean(0);sd=Xtr.std(0)+1e-6
A=(Xtr-mu)/sd;B=(Xte-mu)/sd
rng=np.random.default_rng(0);H=32
W1=rng.normal(0,0.4,(H,12));b1=np.zeros(H);W2=rng.normal(0,0.4,(5,H));b2=np.zeros(5)
cw=1/np.maximum(np.bincount(Ytr,minlength=5),1);cw=cw/cw.mean()
def fwd(X):
    h=np.maximum(0,X@W1.T+b1);z=h@W2.T+b2;z-=z.max(1,keepdims=True);p=np.exp(z);p/=p.sum(1,keepdims=True);return h,p
lr=0.01;params=[W1,b1,W2,b2];m=[np.zeros_like(x) for x in params];v=[np.zeros_like(x) for x in params]
for ep in range(1,4001):
    h,p=fwd(A);g=p.copy();g[np.arange(len(Ytr)),Ytr]-=1;g*=cw[Ytr][:,None]/len(Ytr)
    gW2=g.T@h+1e-4*W2;gb2=g.sum(0);gh=g@W2;gh[h<=0]=0;gW1=gh.T@A+1e-4*W1;gb1=gh.sum(0)
    for i,gr in enumerate([gW1,gb1,gW2,gb2]):
        m[i]=0.9*m[i]+0.1*gr;v[i]=0.999*v[i]+0.001*gr*gr
        params[i]-=lr*(m[i]/(1-0.9**ep))/(np.sqrt(v[i]/(1-0.999**ep))+1e-8)
_,p=fwd(B);pred=p.argmax(1)
print("accuratezza test",(pred==Yte).mean().round(3))
cm=np.zeros((5,5),int)
for a,b in zip(Yte,pred): cm[a,b]+=1
print("matrice (righe vero, colonne previsto)",C);print(cm)
def arr(a): return "{"+",".join("%.6ff"%v for v in a)+"}"
with open("/home/claude/nbm-base/lib/nbm_pingnet_weights.hpp","w") as f:
    f.write("// generato da tools/nbm_pingnet_train.py (N1): rete 12-32-5 su segmenti MS simulati\n#pragma once\nnamespace nbm { namespace pingnet {\nconstexpr int kIn = 12, kHid = 32, kOut = 5;\n")
    f.write("static float const W1[kHid][kIn] = {"+",".join(arr(r) for r in W1)+"};\n")
    f.write("static float const B1[kHid] = "+arr(b1)+";\n")
    f.write("static float const W2[kOut][kHid] = {"+",".join(arr(r) for r in W2)+"};\n")
    f.write("static float const B2[kOut] = "+arr(b2)+";\n")
    f.write("static float const kMean[kIn] = "+arr(mu)+";\nstatic float const kStd[kIn] = "+arr(sd)+";\n}}\n")
np.save("pred_test.npy",pred)
