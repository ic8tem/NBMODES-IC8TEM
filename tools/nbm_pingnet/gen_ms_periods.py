import numpy as np,wave,sys,json
rng=np.random.default_rng(int(sys.argv[1])); N=int(sys.argv[2]); out=sys.argv[3]
w=wave.open('base/000000_000001.wav');msk=np.frombuffer(w.readframes(w.getnframes()),np.int16).astype(float);w.close()
msk/=msk.std()                      # potenza 1
Fs=12000;n=30*Fs;t=np.arange(n)/Fs
def analytic(x):
    X=np.fft.fft(x);H=np.zeros(len(x));H[0]=1;H[1:len(x)//2]=2;H[len(x)//2]=1
    return np.fft.ifft(X*H)
labels=[]
for k in range(N):
    noise=rng.normal(0,1,n)            # rumore su 6 kHz: in 2,5 kHz potenza ~0.42
    sig=np.zeros(n); ev=[]
    # meteore
    for _ in range(rng.integers(0,6)):
        t0=rng.uniform(0.5,28); snr=rng.uniform(-2,18); rise=rng.uniform(0.002,0.012); tau=10**rng.uniform(np.log10(0.02),np.log10(0.6))
        env=np.where(t<t0,0,np.where(t<t0+rise,(t-t0)/rise,np.exp(-(t-t0-rise)/tau)))
        a=np.sqrt(0.42*10**(snr/10)); off=rng.integers(0,n-1); sig+=a*np.roll(msk,off)*env
        ev.append(("meteor",t0,t0+rise+1.5*tau))
    # aereo: inviluppo lento e Doppler lineare
    if rng.random()<0.45:
        tc=rng.uniform(3,27); sd=rng.uniform(1.5,6); snr=rng.uniform(-3,12); slope=rng.uniform(5,40)*rng.choice([-1,1])
        env=np.exp(-0.5*((t-tc)/sd)**2)*(1+0.3*np.sin(2*np.pi*rng.uniform(0.3,2)*t))
        z=analytic(np.roll(msk,rng.integers(0,n)))
        ph=2*np.pi*0.5*slope*(t-tc)**2
        a=np.sqrt(0.42*10**(snr/10)); sig+=a*np.real(z*np.exp(1j*ph))*env
        ev.append(("aircraft",tc-2*sd,tc+2*sd))
    # scintille
    for _ in range(rng.integers(0,4)):
        tb=rng.uniform(0.2,29.5); nimp=rng.integers(1,15)
        for i in range(nimp):
            ti=tb+i*rng.uniform(0.005,0.05); j=int(ti*Fs); L=rng.integers(12,48)
            if j+L<n: sig[j:j+L]+=rng.uniform(10,60)*rng.choice([-1,1])*np.exp(-np.arange(L)/8)*np.cos(np.arange(L)*rng.uniform(.5,2.5))
        ev.append(("spark",tb,tb+nimp*0.05+0.01))
    # portanti
    if rng.random()<0.35:
        a0=rng.uniform(0,25); a1=min(30,a0+rng.uniform(3,25)); f=rng.uniform(300,2700); amp=np.sqrt(2*0.42*10**(rng.uniform(3,20)/10))
        m=(t>=a0)&(t<a1); sig[m]+=amp*np.sin(2*np.pi*f*t[m])
        ev.append(("carrier",a0,a1))
    x=(noise+sig)*300
    fn=f"{out}/p{sys.argv[1]}_{k:04d}.wav"
    o=wave.open(fn,'wb');o.setnchannels(1);o.setsampwidth(2);o.setframerate(Fs);o.writeframes(np.clip(x,-32767,32767).astype(np.int16).tobytes());o.close()
    labels.append({"file":fn,"events":ev})
json.dump(labels,open(f"{out}/labels_{sys.argv[1]}.json","w"))
