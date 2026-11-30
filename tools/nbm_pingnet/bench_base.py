import subprocess,csv,collections,glob,time,sys
B='/home/claude/nbm-base/build/nbm_msk144_bench'
seg=collections.defaultdict(list)
for r in csv.reader(open('/tmp/n1/test_cls.csv')):
    if '/p99_' in r[0]: seg[r[0]].append((float(r[1]),float(r[2]),int(r[-2])))
def dec(f,z,nb,t0=None,t1=None):
    a=[B,f,str(z),str(nb)]+([f'{t0:.3f}',f'{t1:.3f}'] if t0 is not None else [])
    o=subprocess.run(a,capture_output=True,text=True).stdout
    return 'W9XYZ' in o
files=sorted(glob.glob("/tmp/n1/test/p99_*.wav"))[:int(sys.argv[1])]
res=collections.Counter(); tt=collections.Counter()
for f in files:
    for z,nb in ((0,0),(1,1)):
        t=time.time(); base=dec(f,z,nb); tt[f'base{z}{nb}']+=time.time()-t
        t=time.time(); zones=False; nz=0
        for t0,t1,c in seg[f]:
            if c in (0,1):
                nz+=1
                if dec(f,z,nb,max(0,t0-0.1),t1+0.1): zones=True; break
        tt[f'n1{z}{nb}']+=time.time()-t
        res[f'base{z}{nb}']+=base; res[f'n1only{z}{nb}']+=zones; res[f'base+n1{z}{nb}']+=(base or zones)
print(len(files),'periodi'); 
for k in sorted(res): print(k,res[k])
for k in sorted(tt): print('tempo',k,round(tt[k],1),'s')
