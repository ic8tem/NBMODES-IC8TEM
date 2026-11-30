import subprocess,csv,collections,glob,time,os
B='/home/claude/nbm-base/build/nbm_msk144_bench'
seg=collections.defaultdict(list)
for r in csv.reader(open('/tmp/n1/test_cls.csv')):
    if '/p99_' in r[0]: seg[os.path.basename(r[0])].append((float(r[1]),float(r[2]),int(r[-2])))
def dec(f,z,nb,t0,t1):
    return 'W9XYZ' in subprocess.run([B,f,str(z),str(nb),f'{t0:.3f}',f'{t1:.3f}'],capture_output=True,text=True).stdout
import sys
CLS=tuple(int(c) for c in sys.argv[1].split(","))
files=sorted(glob.glob('/tmp/n1/test/p99_*.wav'))[:60]
res=collections.Counter(); tt=collections.Counter(); nz=collections.Counter()
for f in files:
    for z,nb in ((0,0),(1,1)):
        t=time.time(); ok=False
        for t0,t1,c in seg[os.path.basename(f)]:
            if c in CLS:
                nz[f'{z}{nb}']+=1
                if dec(f,z,nb,max(0,t0-0.1),min(30,t1+0.1)): ok=True; break
        tt[f'{z}{nb}']+=time.time()-t; res[f'{z}{nb}']+=ok
        if ok: res[f'ok_{z}{nb}_'+os.path.basename(f)]=1
print({k:v for k,v in res.items() if not k.startswith('ok_')}, dict(tt), dict(nz))
open('/tmp/n1/n1ok.txt','w').write('\n'.join(k for k in res if k.startswith('ok_')))
