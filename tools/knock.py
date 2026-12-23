"""second step after profile.py: the rest (wood, action) becomes some forty short resonances and two bands of hiss; writes src/Grand.h.
knock.py PROFILE.pkl OUT.h"""
import numpy as np, pickle, sys
from scipy.signal import oaconvolve
R=pickle.load(open(sys.argv[1],'rb')); LAY=[3,6,9,12,15]; REF=12; sr=48000; pre=192
def hz(m): return 440*2**((m-69)/12)
BANDS=[(35,230,8,16),(230,520,7,14),(520,1000,7,14),(1000,2000,6,12),(2000,3600,5,10)]
def fit(x):
    n=len(x); out=[]; left=x.copy(); t=np.arange(n)
    for lo,hi,_,order in BANDS:
        fc=(lo+hi)/2; bw=(hi-lo)/2; L=int(sr/bw*1.6)|1; h=np.hanning(L+2)[1:-1]; h/=h.sum(); D=max(1,int(sr/bw/2.6)); z=oaconvolve(x*np.exp(-2j*np.pi*fc/sr*t)[:,None],h[:,None],axes=0)[:n]
        s=z[pre+L::D][:220]; P=min(len(s)//2,70); H=np.hstack([np.lib.stride_tricks.sliding_window_view(s[:,q],P).T for q in(0,1)]); U,_,_=np.linalg.svd(H,full_matrices=False); u=U[:,:order]; p=np.linalg.eigvals(np.linalg.pinv(u[:-1])@u[1:])
        ls=np.clip(-np.log(np.abs(p)+1e-9)*sr/D,9,700); f=np.angle(p)*sr/D/2/np.pi+fc; ok=(f>lo-.15*bw)&(f<hi+.15*bw); out+=list(zip(f[ok],ls[ok]))
    M=np.array(sorted(out)); n2=int(.35*sr); t=np.arange(n2)/sr; ramp=1-np.exp(-t/.0004)
    G=np.concatenate([np.exp(-M[:,1][None]*t[:,None])*np.cos(2*np.pi*M[:,0][None]*t[:,None])*ramp[:,None],np.exp(-M[:,1][None]*t[:,None])*np.sin(2*np.pi*M[:,0][None]*t[:,None])*ramp[:,None]],1)
    lam=.05*np.sqrt((G**2).sum(0)).mean(); g=G.T@G+lam**2*np.eye(G.shape[1]); y=x[pre:pre+n2]; 
    # only what lies below 4 kHz is asked of them
    X=np.fft.rfft(y,axis=0); q=np.fft.rfftfreq(n2,1/sr); X[q>4200]=0; y=np.fft.irfft(X,n2,axis=0); A=np.linalg.solve(g,G.T@y); k=len(M); return M,A[:k]-1j*A[k:],10*np.log10(((y-G@A)**2).sum()/(y**2).sum()),G  # out = Re((a-ib) e^{+iwt}) = a cos + b sin
def band(x,lo,hi):
    X=np.fft.rfft(x,axis=0); f=np.fft.rfftfreq(len(x),1/sr); X[(f<lo)|(f>=hi)]=0; return np.fft.irfft(X,len(x),axis=0)
import os,json
CAL=json.load(open('cal.json')) if os.path.exists('cal.json') else {}
KL=[-9,-5,-2.5,0,4]; KH=[-8,-5,-2.5,0,5.5]
keys=[];modes=[];parts=[];knock=[]
ms=np.array([r['m'] for r in R]); ld=np.array([r['loud'] for r in R]); 
for r in R:
    ref=r['res'][REF]; M,A,err,G=fit(ref); kg=[]; hiss=[]
    e0=[(band(ref,lo,hi)[pre:pre+9600]**2).sum() for lo,hi in((35,520),(520,3600))]
    for i,l in enumerate(LAY): x=r['res'][l]; kg.append([10*np.log10((band(x,lo,hi)[pre:pre+9600]**2).sum()/e+1e-9) for (lo,hi),e in zip(((35,520),(520,3600)),e0)])
    for l in LAY:
        q=[]
        for lo,hi in((3600,7500),(7500,15000)): b=(band(r['res'][l],lo,hi)**2).mean(1); a=b[pre:pre+480].mean(); late=b[pre+1440:pre+2400].mean(); fl=b[-4800:].mean(); q+=[np.sqrt(max(a-fl,1e-14)),np.clip(np.log(max(a-fl,1e-14)/max(late-fl,a*1e-3))/2/.035,20,200)]
        hiss.append(q)
    p0=len(parts); k0=len(knock)
    # softer strokes lose their highs in the hiss of the recording: there the trend of the clear partials counts
    P=[(q[1],np.array(q[5])-q[5][3]) for q in r['parts'] if q[6]<.6]; ff=np.array([q[0] for q in P]); gg=np.array([q[1] for q in P]); low=ff<max(2200,4.5*r['f1']); line=[np.polyfit(ff[low],np.minimum(gg[low,i],3),1) if low.sum()>2 else (0,np.median(gg[:,i])) for i in range(5)]; trend=lambda f,i: line[i][1]+min(line[i][0],-.0004*(3-i))*f if i<3 else 0
    for (n,f,lz,fz,a,g,e) in r['parts']:
        if e>.93: continue
        g=np.array(g)-g[3]
        for i in range(3): g[i]=min(g[i],trend(f,i)+(4 if f<2500 else 1)); c=CAL.get(f"{r['m']}-{LAY[i]}"); g[i]-=np.interp(np.log2(f),np.log2([1000,1800,3500,6000,9500]),[0]+c['p']) if c else 0
        
        for i in (2,1,0): g[i]=np.clip(g[i],g[i+1]-30,g[i+1]+1)   # softer is never brighter; no floor of the recording
        g[4]=np.clip(g[4],-1,14); parts.append((n,f/(r['f1']),len(modes),len(lz),*g[[0,1,2,4]]))
        for a_,b,q in zip(lz,fz,a): modes.append((b,a_,2*q[0].real,2*q[0].imag,2*q[1].real,2*q[1].imag))
    for (f,l),q in zip(M,A): knock.append((f,l,q[0].real,q[0].imag,q[1].real,q[1].imag))
    keys.append((r['m'],p0,len(parts)-p0,k0,len(knock)-k0,*[x-(CAL.get(f"{r['m']}-{LAY[i]}",{'k':[0,0]})['k'][j]) for i in range(5) for j,x in enumerate((KL[i],KH[i]))],*[(x*10**(-CAL.get(f"{r['m']}-{LAY[i]}",{'h':[0,0]})['h'][j//2]/20) if j%2==0 else x) for i,q in enumerate(hiss) for j,x in enumerate(q)],*r['loud'])); print(r['m'],'knock modes',len(M),'left over %.1f dB'%err,'knock layers',*['%.0f/%.0f'%tuple(q) for q in kg])
def arr(name,T,rows,fm): 
    return f'inline constexpr {T} {name}[] = {{\n'+',\n'.join(','.join('{'+','.join(fm(x) for x in q)+'}' for q in rows[i:i+4]) for i in range(0,len(rows),4))+'};\n'
fm=lambda x: str(int(x)) if isinstance(x,(int,np.integer)) else '%.5gf'%x if '.' in '%.5g'%x or 'e' in '%.5g'%x else '%.5g.f'%x
open(sys.argv[2],'w').write('''// Measured, not recorded: the resonances of a concert grand, made by tools/profile.py and tools/knock.py. Nothing here is audio.
// Source of the measurements: Salamander Grand Piano by Alexander Holm (CC BY 3.0).
// Included inside namespace fl.
namespace grand {
struct Mode { float shift, loss, lr, li, rr, ri; };                      // Hz beside the partial, 1/s, level and phase left and right
struct Part { short n; float ratio; short first, count; float g3, g6, g9, g15; }; // partial, against the first; dB of the strokes against the fourth
struct Knock { float f, loss, lr, li, rr, ri; };
struct Key { short midi, part, parts, knock, knocks; float kg[10], hiss[20], loud[5]; }; // knock: dB low/high per stroke; hiss: level, loss of two bands per stroke
'''+arr('MODE','Mode',modes,fm)+arr('PART','Part',parts,fm)+arr('KNOCK','Knock',knock,fm)+f'constexpr int KEYS = {len(keys)};\ninline constexpr Key KEY[] = {{\n'+',\n'.join('{%d,%d,%d,%d,%d,{%s},{%s},{%s}}'%(*k[:5],','.join(map(fm,k[5:15])),','.join(map(fm,k[15:35])),','.join(map(fm,k[35:]))) for k in keys)+'};\n}\n')
print(len(modes),len(parts),len(knock))
