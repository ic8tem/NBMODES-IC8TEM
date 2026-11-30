import numpy as np
X=np.load('/tmp/n2/X.npy');Y=np.load('/tmp/n2/Y.npy').astype(float)
rng=np.random.default_rng(0)
def train(X,Y,h=8,ep=3000,lr=0.05,wpos=1.0,wneg=20.0):
    n,d=X.shape; W1=rng.normal(0,0.5,(d,h)); b1=np.zeros(h); W2=rng.normal(0,0.5,h); b2=0.0
    w=np.where(Y>0.5,wpos,wneg); w/=w.sum()
    for e in range(ep):
        H=np.tanh(X@W1+b1); z=H@W2+b2; p=1/(1+np.exp(-z))
        g=(p-Y)*w
        gW2=H.T@g; gb2=g.sum(); gH=np.outer(g,W2)*(1-H**2)
        gW1=X.T@gH; gb1=gH.sum(0)
        W1-=lr*gW1*20; b1-=lr*gb1*20; W2-=lr*gW2*20; b2-=lr*gb2*20
    return W1,b1,W2,b2
def pred(m,X):
    W1,b1,W2,b2=m; return 1/(1+np.exp(-(np.tanh(X@W1+b1)@W2+b2)))
# 5-fold CV
idx=rng.permutation(len(Y)); folds=np.array_split(idx,5); P=np.zeros(len(Y))
for k in range(5):
    te=folds[k]; tr=np.concatenate([folds[j] for j in range(5) if j!=k])
    m=train(X[tr],Y[tr]); P[te]=pred(m,X[te])
for th in [0.05,0.1,0.2,0.3,0.5]:
    fr=((P<th)&(Y==0)).sum(); tl=((P<th)&(Y==1)).sum()
    print(f'soglia {th}: false tolte {fr}/{int((Y==0).sum())}  vere perse {tl}/{int(Y.sum())}')
m=train(X,Y); np.save('/tmp/n2/model.npy',np.array(m,dtype=object),allow_pickle=True)
