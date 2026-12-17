import numpy as np, struct, wave, sys
def read_aiff(p):
    d=open(p,'rb').read(); i=12; ch=sr=bits=None; data=None
    while i<len(d):
        cid=d[i:i+4]; sz=struct.unpack('>I',d[i+4:i+8])[0]; body=d[i+8:i+8+sz]
        if cid==b'COMM':
            ch,nf,bits=struct.unpack('>hIh',body[:8])
            e=struct.unpack('>H',body[8:10])[0]; m=struct.unpack('>Q',body[10:18])[0]
            sr=m*2.0**(e-16383-63)
        if cid==b'SSND':
            off=struct.unpack('>I',body[:4])[0]; data=body[8+off:]
        i+=8+sz+(sz&1)
    x=np.frombuffer(data,dtype='>i2').astype(np.float64).reshape(-1,ch)/32768
    return int(sr),x.mean(axis=1)
def read_wav(p):
    w=wave.open(p); sr=w.getframerate(); x=np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16).reshape(-1,w.getnchannels()).mean(axis=1)/32768
    return sr,x
def onset(x):
    a=np.abs(x); th=a.max()*0.05; return max(0,np.argmax(a>th)-64)
def partials(sr,x,f1,K=24):
    # find actual partial peaks with B unknown: search near k*f1 progressively
    N=int(0.4*sr); seg=x[int(0.03*sr):int(0.03*sr)+N]*np.hanning(N)
    F=np.abs(np.fft.rfft(seg,1<<18)); fr=np.fft.rfftfreq(1<<18,1/sr)
    out=[]; prev=0
    for k in range(1,K+1):
        guess=(out[-1][0]/ (k-1)*k*1.002) if out else f1
        m=(fr>guess*0.985)&(fr<guess*1.02)
        if not m.any(): break
        j=np.argmax(np.where(m,F,0)); out.append((fr[j],20*np.log10(F[j]+1e-12)))
    return out
def track(sr,x,freqs,ts):
    N=int(0.08*sr); res=[]
    for f in freqs:
        row=[]
        for t in ts:
            s0=int(t*sr); seg=x[s0:s0+N]
            if len(seg)<N: row.append(np.nan); continue
            seg=seg*np.hanning(N); row.append(20*np.log10(abs((seg*np.exp(-2j*np.pi*f*np.arange(N)/sr)).sum())+1e-12))
        res.append(row)
    return np.array(res)
def analyze(name,sr,x,f1):
    x=x[onset(x):]
    p=partials(sr,x,f1)
    ref=p[0][1]
    lv=" ".join(f"{l-ref:4.0f}" for f,l in p[:20])
    fr=[f for f,l in p[:12]]
    ts=[0.05,0.5,1,2,4,7]
    tr=track(sr,x,fr,ts)
    seg=x[:int(0.15*sr)]; F=np.abs(np.fft.rfft(seg*np.hanning(len(seg))))**2; ff=np.fft.rfftfreq(len(seg),1/sr)
    cen=(F*ff).sum()/F.sum()
    print(f"== {name}  centroid(0-150ms) {cen:5.0f} Hz")
    print("  partials re k1 (30-430ms):",lv)
    print("  inharm: f2/2f1 %.4f f8/8f1 %.4f f12/12f1 %.4f"%(p[1][0]/2/p[0][0], p[7][0]/8/p[0][0] if len(p)>7 else 0, p[11][0]/12/p[0][0] if len(p)>11 else 0))
    for k in [0,1,2,3,5,7,11]:
        if k<len(tr): print(f"  k{k+1:2d} level vs t{ts}: "+" ".join(f"{v-tr[k][0]:6.1f}" for v in tr[k]))
    # broadband energy decay
    env=[20*np.log10(np.sqrt((x[int(t*sr):int((t+0.1)*sr)]**2).mean())+1e-12) for t in ts]
    print("  rms vs t:", " ".join(f"{e-env[0]:6.1f}" for e in env))
if __name__=='__main__':
    kind,path,f1,name=sys.argv[1],sys.argv[2],float(sys.argv[3]),sys.argv[4]
    sr,x=(read_aiff if kind=='aiff' else read_wav)(path)
    if len(sys.argv)>5: x=x[int(float(sys.argv[5])*sr):int(float(sys.argv[6])*sr)]
    analyze(name,sr,x,f1)
