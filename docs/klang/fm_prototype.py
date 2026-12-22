import sys, numpy as np
sys.argv=['x','B']; src=open('prototype.py').read(); exec(src[:src.index('# DRONE')].replace('bars=20','bars=24').replace('# RUMBLE:','w6=np.hanning(int(.008*sr)); duck=np.convolve(duck,w6/w6.sum(),"same")\n# RUMBLE:'))
# 12 Sweetspots: Verhaeltnisse ra/rb, Index, Mod-Abfall, Rueckkopplung, Tonfall(Halbtoene), Koerper
SP=[('VOID',.5,1,1.0,.9,.0,0,.9),('DEEP',1,.5,1.4,.7,.05,3,.8),('WOOD',1.5,3,1.5,.16,.0,5,.4),('PIPE',2,1,1.7,.45,.05,0,.5),
    ('TANK',1.414,.5,1.6,.55,.1,2,.6),('KNOCK',3,1.5,2.2,.12,.0,9,.5),('TUNNEL',1.005,2,1.8,.8,.15,0,.6),('BELL',3.5,1,1.1,.6,.0,0,.35),
    ('RUST',2.76,.5,1.7,.3,.3,2,.5),('CHAIN',4,1.414,1.5,.2,.15,0,.4),('GROWL',.5,2,2.6,.6,.35,0,.6),('ABYSS',.25,1.5,2.2,1.,.1,4,.9)]
SC=[0,3,5,7,10]
def fm(spot=.3,tune=.4,depth=.5,decay=.4,body=.5,dirt=.3,vel=1.,seed=0,L=.7):
    t=T(L); n=len(t); x=np.clip(spot,0,1)*(len(SP)-1); i=min(int(x),len(SP)-2); u=x-i; u=u*u*(3-2*u); a,b=SP[i],SP[i+1]
    st=int(round(tune*14)); f0=65.406*2**((12*(st//5)+SC[st%5])/12)            # C-Moll-Pentatonik, zur Kick gestimmt
    mix=lambda k:(1-u)*a[k]+u*b[k]
    d=.05*(16**decay); md=d*mix(4)*1.0
    drop=mix(6)*np.exp(-t/.018); fi=f0*2**(drop/12)*(1+.0008*np.sin(seed)); ph=2*np.pi*(np.cumsum(fi)-fi[0])/sr
    ra=lambda s:.5-.5*np.cos(np.pi*np.clip(t/s,0,1)); at=np.clip(.5/f0,.0025,.006); env=np.exp(-t/d)*ra(at); me=np.exp(-t/md)*ra(at*1.6); y=0
    for s,g in ((a,1-u),(b,u)):
        if g<1e-3: continue
        I=mix(3)*(.35+1.5*depth)*(.7+.3*vel)
        hi=max(s[1],s[2]*.6); I=min(I,max(.4,(3600/f0-1)/hi-1))                 # hoechstes Seitenband bleibt unter ca. 3.6 kHz
        fb=mix(5); m1=np.sin(ph*s[1]+fb*np.sin(ph*s[1])); m2=np.sin(ph*s[2])
        y=y+np.sqrt(g)*np.sin(ph+I*me*(m1+.45*m2))
    sub=np.sin(ph*(.5 if f0>120 else 1))*np.exp(-t/(d*.8))*ra(at)*mix(7)*body
    y=(y*env+sub)*(.6+.4*vel); y=sat(y,1+3.*dirt)/np.tanh(1+3.*dirt)
    y=f(f(y,'low',3000-900*dirt,4),'high',52,2); y[-4800:]*=.5+.5*np.cos(np.linspace(0,np.pi,4800))
    e=np.sqrt(np.mean(y[:int(.12*sr)]**2)); return y/(e+1e-6)*.22
def old(mod,amt,dec,car,L=.7):                                                 # Prinzip DRUMFRUIT: frei laufende Tonhoehen
    t=T(L); fc=35*(1500/35)**car; fmm=25*200**mod; d=.02*65**dec; e=np.exp(-t/d)
    y=np.sin(2*np.pi*fc*t+9*amt*amt*e*np.sin(2*np.pi*fmm*t))*e; return y/(np.sqrt(np.mean(y[:int(.12*sr)]**2))+1e-6)*.22
if __name__=='__main__':
    w=np.random.default_rng(1); R=[]
    def m(y):
        S2=np.abs(np.fft.rfft(y*np.hanning(2*len(y))[len(y):],131072))**2; q=np.fft.rfftfreq(131072,1/sr); hi=S2[q>4000].sum()/S2.sum()
        z=np.where((q>45)&(q<2500),S2,0); p=q[np.argmax(z)]; c=(1200*np.log2(p/65.406))%1200; off=min(abs((c-s*100+600)%1200-600) for s in SC); return off<30, 10*np.log10(hi+1e-9), abs(y).max()
    for nm,fn in (('neu',lambda:fm(*w.uniform(0,1,6))),('alt',lambda:old(*w.uniform(0,1,4)))):
        q=[m(fn()) for _ in range(1000)]; hi=np.array([a[1] for a in q]); k=np.array([a[0] for a in q])
        print(nm,'staerkster Ton in Tonart %.0f %%'%(100*k.mean()),'Hoehen>4k: median %.0f dB, 95%% %.0f dB'%(np.median(hi),np.percentile(hi,95)),'beides gut (in Tonart, Hoehen<-25dB) %.0f %%'%(100*(k&(hi<-25)).mean()),'peak max %.2f'%max(a[2] for a in q))
    # 1) alle 12 Stellen: je 1 Takt Muster auf der Kick
    st16=st; B=int(16*st*sr); pat=[(3,.33,1),(6,.47,.7),(10,.33,.9),(11,.6,.5),(14,.4,.8)]
    hall=f(np.random.default_rng(9).standard_normal((int(1.6*sr),2))*np.exp(-np.arange(int(1.6*sr))/sr/.38)[:,None],'low',1700); hall=f(hall,'high',180); hall/=np.sqrt((hall**2).sum(0))
    def render(nb,spotf,full):
        n=int(nb*B+sr); dry=np.zeros(n); k=np.zeros(n); h=np.zeros(n)
        for b in range(nb):
            for q in range(4): put(k,(b*16+q*4)*st,K,1)
            for j,(s,tu,v) in enumerate(pat):
                if full and b%4==3 and s==14: tu=.53
                put(dry,(b*16+s)*st,fm(spotf(b,s),tu,(.45+.25*np.sin(b*.5)) if full else .5,.42 if s!=11 else .25,.5,.3,v,seed=j))
            if full and b>=4:
                for s in range(2,16,4): 
                    t=T(.09); put(h,(b*16+s)*st,f(f(np.random.default_rng(s).standard_normal(len(t))*np.exp(-t/.03),'high',4500),'low',8500),.035)
        d=int(3*st*sr); wet=np.zeros((n,2)); s0=dry.copy()
        for e in range(1,6):
            s0=f(s0,'low',1600)*.5; wet[d*e:,e%2]+=s0[:n-d*e]
        r=np.stack([S.fftconvolve(dry,hall[:,c])[:n] for c in (0,1)],1)
        du=np.ones(n)
        for b in range(nb*4):
            i=int(b*4*st*sr); du[i:i+len(dc)]=dc[:max(0,min(len(dc),n-i))]
        w6=np.hanning(int(.008*sr)); du=np.convolve(du,w6/w6.sum(),'same'); du=(.35+.65*du)[:,None]
        x=k[:,None]*.62+(dry[:,None]*.85+wet*.55+r*.42)*du
        if full: x=x+rb[:n,None]/np.std(rb)*.055*(np.arange(n)>=2*B)[:,None]+h[:,None]
        x=sat(x,.45); x=x/abs(x).max()*10**(-3/20); x[-sr:]*=np.linspace(1,0,sr)[:,None]; return x
    import subprocess
    for nm,x in (('DICHT_FM_12_Sweetspots',render(12,lambda b,s:b/11,False)),('DICHT_FM_im_Track',render(20,lambda b,s:.5-.5*np.cos(2*np.pi*(b+s/16)/20),True))):
        wavfile.write('t.wav',sr,(x*2147483000).astype(np.int32)); subprocess.run(['ffmpeg','-v','error','-y','-i','t.wav','-c:a','pcm_s24le',nm+'.wav'])
        mm=x.mean(1); tot=rms(mm); print(nm,'%.1f s'%(len(x)/sr),'peak %.1f crest %.1f'%(20*np.log10(abs(x).max()),20*np.log10(abs(mm).max())-tot),{k:round(float(rms(S.sosfiltfilt(S.butter(4,v,'band',fs=sr,output='sos'),mm))-tot),1) for k,v in {'20-60':(20,60),'60-120':(60,120),'120-300':(120,300),'300-1k':(300,1000),'1-4k':(1000,4000),'4-8k':(4000,8000)}.items()})
