import random, subprocess, os, sys, struct, numpy as np, wave, json
random.seed(int(sys.argv[2]) if len(sys.argv)>2 else 7)
SIM='/home/claude/nbm-base/build/ft8sim'
calls=[]
for l in open('/home/claude/nbm-base/CALL3.TXT',errors='ignore'):
    if l.startswith('//'): continue
    p=l.strip().split(',')
    if len(p)>1 and '/' not in p[0] and 3<=len(p[0])<=6 and len(p[1])>=4: calls.append((p[0],p[1][:4]))
def msg():
    a,ga=random.choice(calls); b,gb=random.choice(calls)
    r=random.random()
    if r<0.3: return f"CQ {a} {ga}"
    if r<0.5: return f"{a} {b} {gb}"
    if r<0.7: return f"{a} {b} {random.choice(['-','+'])}{random.randint(1,24):02d}".replace('+','+')
    if r<0.8: return f"{a} {b} R-{random.randint(1,24):02d}"
    if r<0.9: return f"{a} {b} RR73"
    return f"{a} {b} 73"
def clean(m,f0,dt,d):
    subprocess.run([SIM,m,str(f0),str(dt),'0','0','1','99'],cwd=d,capture_output=True)
    w=wave.open(os.path.join(d,'000000_000001.wav')); x=np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16).astype(float)
    return x/np.max(np.abs(x))
nfiles=int(sys.argv[1]); out='/tmp/n2/gen'; tmp=f'/tmp/n2/tmp{sys.argv[2]}'; os.makedirs(tmp,exist_ok=True)
truth={}
for k in range(nfiles):
    n=random.randint(8,35); tot=np.zeros(180000); sent=[]
    used=[]
    for i in range(n):
        f0=random.uniform(200,2900)
        if any(abs(f0-u)<60 for u in used): continue
        used.append(f0)
        m=msg(); dt=random.uniform(-0.5,1.5); snr=random.uniform(-25,-3)
        s=clean(m,f0,dt,tmp); sig=np.sqrt(2*2500/6000)*10**(snr/20)
        tot[:len(s)]+=sig*s; sent.append(m)
    tot+=np.random.normal(0,1,len(tot))
    y=np.clip(100*tot,-32767,32767).astype(np.int16)
    name=f'{out}/s{sys.argv[2]}_{k:04d}.wav'
    w=wave.open(name,'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(12000); w.writeframes(y.tobytes()); w.close()
    truth[os.path.basename(name)]=sent
json.dump(truth,open(f'/tmp/n2/truth{sys.argv[2]}.json','w'))
