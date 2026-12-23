"""Takes a recorded note apart into the resonances it consists of: per partial up to three modes (pitch, loss, level and phase left/right),
the level of every partial per stroke strength, and the knock of the wood. Only these numbers go on; no recording does.
profile.py RECORDINGS_DIR OUT.pkl   (files <Note><Octave>v<layer>.flac, 48 kHz stereo)"""
import numpy as np, soundfile as sf, sys, re, glob, pickle, os
from multiprocessing import Pool
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}; LAY=[3,6,9,12,15]; REF=12; D=480
def hz(m): return 440*2**((m-69)/12)
def onset(y,sr): e=np.convolve(np.abs(y),np.ones(48)/48,'same'); p=e[:sr].max(); return int(np.argmax(e>max(p*.04,1e-5)))
def comb(x,sr,m):
    o=onset(x,sr); n=1<<16; s=x[o+1500:o+1500+n]; s=np.pad(s,(0,n-len(s)))*np.hanning(n); S=20*np.log10(np.abs(np.fft.rfft(s,2*n))+1e-7); df=sr/2/n; K=np.arange(1,max(3,min(26,int(7000/hz(m))))+1); best=(-1e9,)
    from scipy.ndimage import maximum_filter1d
    Q=maximum_filter1d(S,3)
    for B in np.geomspace(2e-5,4e-2,170):
        for c in np.arange(-40,45,1.):
            f=hz(m)*2**(c/1200)*K*np.sqrt(1+B*K*K); f=f[f<12000]; v=Q[np.round(f/df).astype(int)].mean()
            if v>best[0]: best=(v,c,B)
    return hz(m)*2**(best[1]/1200),best[2]
def demod(y,o,f,h,T):
    t=np.arange(o,min(len(y),o+T)); L=len(h); a=y[max(0,o-L):o+T]; t=np.arange(len(a))-min(o,L); z=a*np.exp(-2j*np.pi*f/48000*t)[:,None]
    out=[]; n=1; from scipy.signal import oaconvolve
    c=oaconvolve(z,h[:,None],axes=0)[:len(a)]; return c[min(o,L)::D]        # value at onset + k*D, filter causal
def basis(z,h,K): # causal exponential z^t (t>=0) through h, at t=k*D
    L=len(h); q=np.cumsum(h*z**(-np.arange(L))); t=np.arange(K)*D; return q[np.minimum(t,L-1)]*z**t
def one(a):
    d,name,m=a; ys={}; 
    for l in LAY: ys[l],sr=sf.read(f'{d}/{name}v{l}.flac',always_2d=True); ys[l]=np.pad(ys[l],((600,0),(0,0)))
    y=ys[REF]; f1,B=comb(y.mean(1),sr,m); os_={l:onset(ys[l].mean(1),sr) for l in LAY}; T=int(sr*min(9 if m<60 else 6 if m<80 else 3.5,(len(y)-os_[REF])/sr-.05)); parts=[]; n=0; tone=np.zeros((T,2))
    noise=np.abs(np.fft.rfft(y[-sr:].T*np.hanning(sr))).mean(0)/sr*4
    while n<240:
        n+=1; f=f1*n*np.sqrt(1+B*n*n)
        if f>12500: break
        bw=min(26. if m<80 else 60.,.42*f1); L=int(sr/bw*1.9)|1; h=np.hanning(L+2)[1:-1]; h/=h.sum()
        c=demod(y,os_[REF],f,h,T); K=len(c); k0=int(np.ceil(L/D)); s=c[k0:]
        if np.abs(c).max()<5*noise[int(f)]*1.: continue
        use=min(len(s),int(sr*(6 if m<60 else 4 if m<80 else 2)/D)); P=max(8,use//3); s=s[:use]
        if use<20: continue
        H=np.hstack([np.lib.stride_tricks.sliding_window_view(s[:,q],P).T for q in (0,1)]); U,sv,_=np.linalg.svd(H,full_matrices=False); best=None
        for r in (1,2,3):
            u=U[:,:r]; z=np.linalg.eigvals(np.linalg.pinv(u[:-1])@u[1:]); lz=np.log(np.abs(z)+1e-9)*sr/D; fz=np.angle(z)*sr/D/2/np.pi; ok=(np.abs(fz)<bw*.7)
            lz=np.clip(-lz,.15,40 if m<72 else 110 if m<92 else 260)[ok]; fz=fz[ok]
            if not len(fz): continue
            G=np.array([basis(np.exp((-a_+2j*np.pi*b)/sr),h,K) for a_,b in zip(lz,fz)]).T
            lam=.02*np.linalg.norm(G,axis=0).mean(); A=np.linalg.lstsq(np.vstack([G,lam*np.eye(len(fz))]),np.vstack([c,np.zeros((len(fz),2))]),rcond=None)[0]; e=np.linalg.norm(c-G@A)/np.linalg.norm(c); e2=e*(1+.12*(r-1))
            if best is None or e2<best[0]: best=(e2,lz,fz,A,G,e)
        if best is None: continue
        _,lz,fz,A,G,e=best; base=np.linalg.norm(G@A); g=[]
        for l in LAY:
            c2=demod(ys[l],os_[l],f,h,min(T,int(1.5*sr),len(ys[l])-os_[l])); k=len(c2); r=(G@A)[:k]; g.append(20*np.log10(np.linalg.norm(c2)/np.linalg.norm(r)+1e-6))
        t=np.arange(T)/sr
        for a_,b,q in zip(lz,fz,A): tone+=2*np.real(np.exp((-a_+2j*np.pi*(f+b))*t)[:,None]*q)
        parts.append((n,f,lz,fz,A,g,e))
    o=os_[REF]; pre=int(.004*sr); x=y[o-pre:o+int(1.0*sr)].copy(); x[pre:]-=tone[:len(x)-pre]
    loud=[20*np.log10(np.sqrt((ys[l][os_[l]:os_[l]+sr//2]**2).mean())) for l in LAY]
    # the knock per layer: rest = recording - tone scaled per partial
    res={}
    for i,l in enumerate(LAY):
        tn=np.zeros((int(.6*sr),2)); t=np.arange(len(tn))/sr
        for (n_,f,lz,fz,A,g,e) in parts:
            for a_,b,q in zip(lz,fz,A): tn+=10**(g[i]/20)*2*np.real(np.exp((-a_+2j*np.pi*(f+b))*t)[:,None]*q)
        r=ys[l][os_[l]-pre:os_[l]+int(.6*sr)-pre].copy(); r[pre:]-=tn[:len(r)-pre]; res[l]=r.astype('f4')
    return dict(m=m,f1=f1,B=B,parts=parts,loud=loud,res=res,snr=20*np.log10(np.linalg.norm(x)/np.linalg.norm(y[o:o+sr])))
if __name__=='__main__':
    J=[]
    for p in sorted(glob.glob(sys.argv[1]+f'/*v{REF}.flac')):
        nm=os.path.basename(p)[:-5].split('v')[0]; g=re.match(r'^([A-G])(#?)(\d)$',nm)
        if g: J.append((sys.argv[1],nm,N[g[1]]+(g[2]=='#')+12*(int(g[3])+1)))
    J.sort(key=lambda q:q[2])
    with Pool(2) as p: R=p.map(one,J,1)
    pickle.dump(R,open(sys.argv[2],'wb'))
    for r in R: print(r['m'],'cent %.0f'%(1200*np.log2(r['f1']/hz(r['m']))),'B %.1e'%r['B'],'partials',len(r['parts']),'modes',sum(len(q[2]) for q in r['parts']),'rest %.1f dB'%r['snr'],'fit err',' '.join('%.2f'%q[6] for q in r['parts'][:8]),'| loud',*['%.0f'%q for q in r['loud']])
