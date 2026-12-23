"""Takes a recorded note apart into the resonances it consists of: per partial up to three modes (pitch, loss, level and phase left/right),
the level of every partial per stroke strength, and the knock of the wood. Only these numbers go on; no recording does.
profile.py RECORDINGS_DIR OUT.pkl   (files <Note><Octave>v<layer>.flac, 48 kHz stereo)"""
import numpy as np, soundfile as sf, sys, re, glob, pickle, os
from multiprocessing import Pool
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}; LAY=[1,4,8,12,16]; REF=12; D=480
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
def fit(y,o,f,bw,T,m,span,orders): # one narrow band: up to three modes, left and right
    sr=48000; L=int(sr/bw*1.9)|1; h=np.hanning(L+2)[1:-1]; h/=h.sum(); c=demod(y,o,f,h,T); K=len(c); k0=int(np.ceil(L/D)); s=c[k0:]; use=min(len(s),int(sr*span/D)); P=max(8,use//3); s=s[:use]
    if use<20: return None
    H=np.hstack([np.lib.stride_tricks.sliding_window_view(s[:,q],P).T for q in (0,1)]); U,sv,_=np.linalg.svd(H,full_matrices=False); best=None
    for r in orders:
        u=U[:,:r]; z=np.linalg.eigvals(np.linalg.pinv(u[:-1])@u[1:]); lz=np.log(np.abs(z)+1e-9)*sr/D; fz=np.angle(z)*sr/D/2/np.pi; ok=(np.abs(fz)<bw*.7)
        lz=np.clip(-lz,.15,40 if m<72 else 110 if m<92 else 260)[ok]; fz=fz[ok]
        if not len(fz): continue
        G=np.array([basis(np.exp((-a_+2j*np.pi*b)/sr),h,K) for a_,b in zip(lz,fz)]).T
        lam=.02*np.linalg.norm(G,axis=0).mean(); A=np.linalg.lstsq(np.vstack([G,lam*np.eye(len(fz))]),np.vstack([c,np.zeros((len(fz),2))]),rcond=None)[0]; e=np.linalg.norm(c-G@A)/np.linalg.norm(c); e2=e*(1+.12*(r-1))
        if best is None or e2<best[0]: best=(e2,lz,fz,A,e,np.abs(c).max())
    return best
def one(a):
    d,name,m=a; ys={}
    for l in LAY: ys[l],sr=sf.read(f'{d}/{name}v{l}.flac',always_2d=True); ys[l]=np.pad(ys[l],((600,0),(0,0)))
    y=ys[REF]; f1,B=comb(y.mean(1),sr,m); o=onset(y.mean(1),sr); T=int(sr*min(9 if m<60 else 6 if m<80 else 3.5,(len(y)-o)/sr-.05)); parts=[]; tone=np.zeros((T,2)); t=np.arange(T)/sr; span=6 if m<60 else 4 if m<80 else 2
    noise=np.abs(np.fft.rfft(y[-sr:].T*np.hanning(sr))).mean(0)/sr*4
    def take(n,f,r):
        nonlocal tone
        _,lz,fz,A,e,_=r
        for a_,b,q in zip(lz,fz,A): tone+=2*np.real(np.exp((-a_+2j*np.pi*(f+b))*t)[:,None]*q)
        parts.append((n,f,lz,fz,A,None,e))
    for n in range(1,240):
        f=f1*n*np.sqrt(1+B*n*n)
        if f>13500: break
        r=fit(y,o,f,min(26. if m<80 else 60.,.42*f1),T,m,span,(1,2,3))
        if r is None or r[5]<5*noise[int(f)] or r[4]>.93: continue
        take(n,f,r)
    main=len(parts)
    # what rings between the partials: the strings' stretching, the wood, other strings. Three rounds, the loudest first
    for rnd,(p,q) in enumerate(((.03,.95),(.02,.42),(.012,.16))):
        left=y[o:o+T]-tone; w=left[int(p*sr):int(q*sr)]; k=1<<17; S=np.abs(np.fft.rfft(w*np.hanning(len(w))[:,None],k,axis=0)).sum(1); fr=np.fft.rfftfreq(k,1/sr); S[(fr<70)|(fr>14500)]=0; res=sr/len(w)*2
        from scipy.ndimage import median_filter
        st=max(1,int(8/(fr[1]))); fl=np.interp(fr,fr[::st],median_filter(S[::st],41)); from scipy.signal import find_peaks
        pk,_=find_peaks(S,height=fl*(3.2 if rnd<2 else 2.6)+1e-9,distance=int(res*1.3/fr[1])); pk=pk[np.argsort(-S[pk]*np.sqrt(fr[pk]))][:(45,45,40)[rnd]]
        for j in pk:
            f=fr[j]; bw=(9.,20.,60.)[rnd]
            r=fit(left,0,f,bw,min(T,int(sr*(4,1.5,.6)[rnd])),max(m,(0,73,93)[rnd]),(3,1,.45)[rnd],(1,2))
            if r is None or r[4]>.8 or r[5]<4*noise[int(f)]: continue
            take(1000+len(parts),f,r)
    # all of them together once more: neighbours must not count the same sound twice
    F=np.concatenate([p_[1]+p_[3] for p_ in parts]); Lo=np.concatenate([p_[2] for p_ in parts]); A0=np.vstack([p_[4] for p_ in parts]); n0,n1=int(.02*sr),int(min(1.6 if m<80 else .8,T/sr-.01)*sr); K=len(F); H=np.zeros((2*K,2*K)); g=np.zeros((2*K,2)); left=y[o:o+T]-tone
    for i in range(n0,n1,6000):
        u=np.arange(i,min(n1,i+6000))/sr; ph=2*np.pi*F*u[:,None]; ex=2*np.exp(-Lo*u[:,None]); X=np.concatenate([ex*np.cos(ph),-ex*np.sin(ph)],1); H+=X.T@X; g+=X.T@left[i:i+len(u)]
    sc=np.sqrt(np.diag(H))+1e-9; dx=np.linalg.solve(H/sc/sc[:,None]+3e-3*np.eye(2*K),g/sc[:,None])/sc[:,None]; A1=A0+dx[:K]+1j*dx[K:]; i=0; new=[]; tone=np.zeros((T,2))
    for p_ in parts:
        q=A1[i:i+len(p_[2])]; i+=len(p_[2]); new.append(p_[:4]+(q,)+p_[5:])
        for a_,b,z in zip(p_[2],p_[3],q): tone+=2*np.real(np.exp((-a_+2j*np.pi*(p_[1]+b))*t)[:,None]*z)
    parts=new
    ls=[20*np.log10(np.sqrt((ys[l][onset(ys[l].mean(1),sr):][:sr//2]**2).mean())) for l in LAY]
    x=y[o:o+sr]-tone[:sr]
    return dict(m=m,f1=f1,B=B,parts=parts,loud=ls,main=main,snr=20*np.log10(np.linalg.norm(x)/np.linalg.norm(y[o:o+sr])))
if __name__=='__main__':
    J=[]
    for p in sorted(glob.glob(sys.argv[1]+f'/*v{REF}.flac')):
        nm=os.path.basename(p)[:-5].split('v')[0]; g=re.match(r'^([A-G])(#?)(\d)$',nm)
        if g: J.append((sys.argv[1],nm,N[g[1]]+(g[2]=='#')+12*(int(g[3])+1)))
    J.sort(key=lambda q:q[2])
    with Pool(2) as p: R=p.map(one,J,1)
    pickle.dump(R,open(sys.argv[2],'wb'))
    for r in R: print(r['m'],'cent %.0f'%(1200*np.log2(r['f1']/hz(r['m']))),'B %.1e'%r['B'],'partials',r['main'],'between',len(r['parts'])-r['main'],'modes',sum(len(q[2]) for q in r['parts']),'rest %.1f dB'%r['snr'],'| loud',*['%.0f'%q for q in r['loud']])
