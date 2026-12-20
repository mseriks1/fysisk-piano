import numpy as np, wave, sys
def aw(f):
    f2=f*f; ra=(12194**2*f2*f2)/((f2+20.6**2)*np.sqrt((f2+107.7**2)*(f2+737.9**2))*(f2+12194**2)); return ra/0.794
out={}
for start,fn in [(21,'/tmp/lv_21.wav'),(65,'/tmp/lv_65.wav')]:
    w=wave.open(fn); sr=w.getframerate(); x=np.frombuffer(w.readframes(w.getnframes()),dtype=np.int16).reshape(-1,2).astype(float)/32768
    for i in range(44):
        s=x[int((i*2+0.03)*sr):int((i*2+0.8)*sr)]
        F=(np.abs(np.fft.rfft(s,axis=0))**2).sum(1); f=np.fft.rfftfreq(len(s),1/sr)
        out[start+i]=10*np.log10((F*aw(f+1e-9)**2).sum()+1e-20)
m=np.array(sorted(out)); L=np.array([out[k] for k in m])
# smooth trend: quadratic fit
p=np.polyfit(m,L,3); tr=np.polyval(p,m); dev=L-tr
for k,l,d in zip(m,L,dev): pass
print('std dev',dev.std().round(2),'max',dev.max().round(1),'min',dev.min().round(1))
order=np.argsort(-np.abs(dev))[:12]
names=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
print(' '.join(f"{names[m[i]%12]}{m[i]//12-1}:{dev[i]:+.1f}" for i in order))
print('trend (dB) every octave:', ' '.join(f"{int(k)}:{np.polyval(p,k):.1f}" for k in [21,33,45,57,69,81,93,105]))
if len(sys.argv)>1: np.save(sys.argv[1], np.stack([m,dev]))
