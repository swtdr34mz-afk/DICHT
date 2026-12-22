import re,numpy as np
import fm_prototype as F
from scipy import signal as S
sr=48000
hp=S.butter(4,5000,'high',fs=sr,output='sos')
def atk(y,pre=480):
    """Knacken am Anfang: Hochton-Spitze (>5k) der ersten 4 ms gegen die lauteste Stelle des Klangs, in dB"""
    z=np.r_[np.zeros(pre),y]; h=np.abs(S.sosfilt(hp,z)); return 20*np.log10(h[pre:pre+192].max()/np.abs(y).max()+1e-9)
if __name__=='__main__':
    for i,s in enumerate(F.SP):
        y=F.fm(i/11,.4,.5,.42,.5,.3); print('%-7s Anfang %.1f dB  erster Wert (vor Blende) '%(s[0],atk(y)),end=''); print('Ende %.4f'%np.abs(y[-1600:-1500]).max())
    # Ducking-Sprung
    t=np.arange(sr)/sr; y=np.sin(2*np.pi*65*t+1); g=np.ones(sr); g[sr//2:]=.35; h=np.abs(S.sosfilt(hp,y*g))[1000:]; print('Pumpen springt sofort: %.1f dB'%(20*np.log10(h.max())))
