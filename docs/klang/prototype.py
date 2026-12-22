import numpy as np
from scipy import signal as S
from scipy.io import wavfile
sr=48000; bpm=127; st=60/bpm/4; r=np.random.default_rng(7)
bars=20; N=int(bars*16*st*sr)+sr
def f(y,typ,fc,o=2): return S.sosfilt(S.butter(o,fc,typ,fs=sr,output='sos'),y,axis=0)
def rms(y): return 20*np.log10(np.sqrt(np.mean(y**2))+1e-9)
def sat(y,d,os=4):
    u=S.resample_poly(y,os,1,axis=0); return S.resample_poly(np.tanh(d*u),1,os,axis=0)[:len(y)]
def T(s): return np.arange(int(s*sr))/sr
def put(b,p,y,g=1.):
    i=int(p*sr); 
    if i<len(b): n=min(len(y),len(b)-i); b[i:i+n]+=g*y[:n]
# KICK: gemessene Kurve f=40+233*exp(-t/27ms), Schweller 87 ms, Drive 3.9
import sys
# f0 Endton, A Fallhoehe, tp Fallzeit, dc Abkling, dr Drive, sub Nachschub, imp Aufprall, room Raum
V={'0':None,
 'A':dict(f0=36,A=215,tp=.032,dc=.120,dr=4.5,sub=.25,imp=.30,room=.16),
 'B':dict(f0=33,A=200,tp=.040,dc=.150,dr=5.5,sub=.40,imp=.45,room=.28),
 'C':dict(f0=30.9,A=190,tp=.050,dc=.175,dr=8.0,sub=.50,imp=.65,room=.42)}
VAR=sys.argv[1] if len(sys.argv)>1 else 'B'
def kick(v=None):
    v=v or V[VAR]; q=np.random.default_rng(3); t=T(.455); n=len(t)
    ph=2*np.pi*np.cumsum(v['f0']+v['A']*np.exp(-t/v['tp']))/sr
    e=np.exp(-t/v['dc']); x=np.sin(ph)*e
    body=sat(x+.10*e*x**2,v['dr'])                      # asymmetrisch: warme gerade Obertoene
    sub=np.sin(ph)*np.clip(t/.05,0,1)*np.exp(-np.maximum(t-.16,0)/.13)*v['sub']
    imp=f(f(q.standard_normal(n),'low',210,3),'high',45); imp/=imp.std(); imp=sat(imp*np.exp(-t/.045),.8)*v['imp']*.55
    knock=np.sin(2*np.pi*np.cumsum(120+330*np.exp(-t/.009))/sr)*np.exp(-t/.022)*.30
    click=f(q.standard_normal(n)*np.exp(-t/.003),'band',[500,2600])*.16
    y=body+sub+imp+knock+click; y=y-f(y,'low',12,1)*.0
    ti=T(.40); ir=f(f(q.standard_normal(len(ti))*np.exp(-ti/.13),'low',240,2),'high',50); ir/=np.sqrt(np.sum(ir**2))
    wet=S.fftconvolve(y,ir)[:n]; d=int(.022*sr); wet=np.r_[np.zeros(d),wet[:-d]]
    y=y+wet/np.abs(wet).max()*v['room']
    y=f(y,'high',22); y=sat(y,1.3)
    y[:24]*=np.linspace(0,1,24); y[-3600:]*=np.cos(np.linspace(0,np.pi/2,3600))**2
    return y/np.abs(y).max()
K=kick()
def on(b,a,z=bars): return a<=b<z
kb=np.zeros(N); duck=np.ones(N); td=T(st*4); 
dc=np.clip((td-.05)/.33,0,1)**1.5
for b in range(bars):
    for q in range(4):
        p=(b*16+q*4)*st; i=int(p*sr); duck[i:i+len(dc)]=dc
        if not (b==11 and q>=2): put(kb,p,K)
# RUMBLE: Kick -> Hall -> Tiefpass -> Saettigung -> Ducking
tr=T(1.1); ir=f(r.standard_normal(len(tr))*np.exp(-tr/.28),'low',160); ir/=np.sqrt(np.sum(ir**2))
snd=np.zeros(N)
for b in range(bars):
    for s,g in [(0,1),(2,.35),(3,.7),(6,.4),(7,.8),(8,1),(11,.7),(14,.6),(15,.5)]: put(snd,(b*16+s)*st,K,g)
rb=S.fftconvolve(snd,ir)[:N]; rb=f(f(rb,'low',95,3),'high',28); rb/=np.std(rb); rb=f(sat(rb,.9),'low',170)*duck
gate=np.zeros(N)
for b in range(bars):
    for s in range(16): put(gate,(b*16+s)*st,np.exp(-T(st)/(st*.9)))
rb*=.45+.55*gate
# DRONE: verstimmte Saegezaehne + Rauschen, resonanter Filter, eigene Links/Rechts-Schwebung
t=np.arange(N)/sr
def drone(sd):
    q=np.random.default_rng(sd); y=0
    for h in (80,80.4,120.3,160.9,241.5): y=y+S.sawtooth(2*np.pi*h*t+q.uniform(0,6)+.6*np.sin(2*np.pi*.13*t+sd))
    y=.35*y+.8*q.standard_normal(N); return y
D=np.stack([drone(1),drone(2)],1); D=.75*D.mean(1,keepdims=True)+.45*D
def svf(x,fc,Q):  # zeitvariabler Bandpass
    o=np.empty_like(x); g=np.tan(np.pi*fc/sr); k=1/Q; s1=np.zeros(2); s2=np.zeros(2)
    a1=1/(1+g*(g+k)); a2=g*a1; a3=g*a2
    for n in range(len(x)):
        v3=x[n]-s2; v1=a1[n]*s1+a2[n]*v3; v2=s2+a2[n]*s1+a3[n]*v3; s1=2*v1-s1; s2=2*v2-s2; o[n]=v1
    return o
bar=t/(16*st); lfo=.12*np.sin(2*np.pi*bar/3)
swp=np.interp(bar,[0,8,12,15.5,16,20],[265,280,330,2100,300,270])
dr=svf(D,swp*2**lfo,5.); dr/=dr.std(); dr=sat(dr,.8); dr=f(dr,'high',170)*(.12+.88*duck[:,None])
fade=np.interp(bar,[4,6,20],[0,1,1])[:,None]; dr*=fade
# HATS / METALL / STAB
hh=np.zeros(N); mt=np.zeros((N,2)); sb=np.zeros(N)
def hat(d): 
    x=T(.16); s=sum(np.sign(np.sin(2*np.pi*h*x+r.uniform(0,6))) for h in (2113,3170,4447,5411,6271)); return f(f((s*.35+r.standard_normal(len(x)))*np.exp(-x/d),'high',4200),'low',9500)
def metal(p):
    x=T(.3); m=np.sin(2*np.pi*p*2.76*x)*3.2*np.exp(-x/.05); return np.sin(2*np.pi*p*x+m)*np.exp(-x/.075)
for b in range(bars):
    for s in range(16):
        p=(b*16+s)*st+(st*.09 if s%2 else 0)
        if on(b,8) and s%4: put(hh,p,hat([0,.018,.05,.014][s%4]),[0,.45,1,.5][s%4]*r.uniform(.8,1))
        if on(b,6) and s in ((3,11,14) if b%2 else (3,10)): 
            y=metal(r.choice([311,392,294]))*r.uniform(.6,1); w=r.uniform(.3,.7); put(mt[:,0],p,y,w); put(mt[:,1],p,y,1-w)
    if on(b,9) and b%2: put(sb,(b*16+6)*st,sat(sum(S.sawtooth(2*np.pi*h*T(.22)) for h in (160,190.3,240)),.5)*np.exp(-T(.22)/.07))
sb=f(f(sb,'low',1300),'high',250); st2=np.stack([sb,sb],1)*.6+mt*.7
wet=np.zeros((N,2)); d=int(3*st*sr); src=st2.copy()
for k in range(1,6):
    src=f(f(src,'low',1500),'high',300)*.55; w=np.zeros((N,2)); w[d*k:]=src[:N-d*k]; wet+=w[:,::-1] if k%2 else w
st2=(st2+.8*wet)*(.25+.75*duck[:,None])
M=lambda y:np.stack([y,y],1)
def ref(y): return y/ (np.sqrt(np.mean(y[int(12*16*st*sr):int(20*16*st*sr)]**2))+1e-9)
k0=np.sqrt(np.mean(kb[int(12*16*st*sr):int(20*16*st*sr)]**2))
G=dict(rb=-10.5,dr=-12.5,hh=-36,st=-20)
g=lambda n:k0*10**(G[n]/20)
rin=np.interp(bar,[1.99,2],[0,1])
mix=M(kb)+M(ref(rb)*rin)*g('rb')+ref(dr)*g('dr')+M(ref(hh))*g('hh')+ref(st2)*g('st')
sd=(mix[:,0]-mix[:,1])/2; m=mix.mean(1); sd=f(sd,'high',150); mix=np.stack([m+sd,m-sd],1)
mix=sat(mix,.3); mix=mix/abs(mix).max()*10**(-3/20)
n=int(2*sr); mix[-n:]*=np.linspace(1,0,n)[:,None]
wavfile.write(f'track_{VAR}.wav',sr,(mix*8388607).astype(np.int32)*256)
kk=np.zeros(int(8*st*4*sr))
for i in range(8): put(kk,i*4*st,K)
wavfile.write(f'kick_{VAR}.wav',sr,(kk/abs(kk).max()*.7079*2147483000).astype(np.int32))
# Vergleich
B={'20-60':(20,60),'60-120':(60,120),'120-300':(120,300),'300-1k':(300,1000),'1-4k':(1000,4000),'4-8k':(4000,8000),'8-16k':(8000,16000)}
for nm,a,z in [('voll 8-11',8,11),('sweep 12-16',12,16),('ende 16-19',16,19)]:
    y=mix[int(a*16*st*sr):int(z*16*st*sr)].mean(1)
    print(nm,'crest %.1f'%(20*np.log10(abs(y).max())-rms(y)),{k:round(float(rms(S.sosfiltfilt(S.butter(4,v,'band',fs=sr,output='sos'),y))-rms(y)),1) for k,v in B.items()})

np.save(f'K_{VAR}.npy',K)
