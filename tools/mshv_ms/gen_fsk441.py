import numpy as np,wave,sys
lut=[13,15,17,46,47,45,44,12,11,14,1,2,3,4,5,6,7,8,9,10,16,48,18,19,20,21,22,23,24,25,26,27,15,47,30,14,16,42,46,35,36,37,21,0,11,41,10,13,43,1,2,3,4,5,6,7,8,9,49,56,52,55,54,12,63,17,18,19,20,44,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,45,63]
msg=sys.argv[1]+" "; snr=float(sys.argv[2]); out=sys.argv[3]; fs=int(sys.argv[4]) if len(sys.argv)>4 else 11025
tones=[]
for ch in msg:
    j=ord(ch); j=32 if j<0 or j>91 else j; n=lut[j]
    tones+= [n//16+1,(n//4)%4+1,n%4+1]
nspd=25; df=11025/nspd; dt=1/11025
pha=0;w=[]
for rep in range(int(30*11025/(nspd*len(tones)))):
    for t in tones:
        f=(1+t)*df
        for i in range(nspd): pha+=2*np.pi*f*dt; w.append(np.sin(pha))
w=np.array(w)
n=30*11025; w=np.resize(w,n)
t=np.arange(n)/11025; rng=np.random.default_rng(1)
env=np.zeros(n)
for t0,tau in [(7.3,0.25),(16.1,0.6),(23.4,0.12)]:
    env+=np.where(t<t0,0,np.exp(-(t-t0)/tau))
x=rng.normal(0,1,n)+np.sqrt(0.42*10**(snr/10)*2)*w*env
if fs!=11025:
    from numpy import interp
    tt=np.arange(int(30*fs))/fs; x=interp(tt,t,x)
o=wave.open(out,'wb');o.setnchannels(1);o.setsampwidth(2);o.setframerate(fs);o.writeframes(np.clip(x*1000,-32767,32767).astype(np.int16).tobytes());o.close()
