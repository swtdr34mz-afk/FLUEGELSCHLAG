"""second step after profile.py: how every partial builds up, and the wood and action under it, for each of five strokes. Writes src/Grand.h.
attack.py RECORDINGS_DIR PROFILE.pkl OUT.h
Each partial gets three short companions on its own pitch: together they start from nothing, as the board does. Between them a grid of short board modes."""
import numpy as np, pickle, sys, soundfile as sf
from multiprocessing import Pool
sys.path.insert(0,__file__.rsplit('/',1)[0]); from profile_ import demod, onset
LAY=[1,4,8,12,16]; REF=3; sr=48000; NN=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
CL=[70.,260.,900.]; W=int(.30*sr)
def grid(f1):
    f=[38.]; 
    while f[-1]<13500: f.append(f[-1]+max(24,f[-1]*.055))
    return [(x,l) for x in f for l in ((45.,170.) +((14.,) if x<420 or (f1>900 and x<1600) else ()) if x<900 else (130.,600.)+((30.,) if f1>1000 and x<2500 else ()) if x<5000 else (300.,1500.))]
def tone(parts,g,t):
    y=np.zeros((len(t),2))
    for (n,f,lz,fz,A,_,e),q in zip(parts,g):
        for a,b,c in zip(lz,fz,A): y+=2*q*np.real(np.exp((-a+2j*np.pi*(f+b))*t)[:,None]*c)
    return y
T0=[0.]
def tone0(parts,g): # how steep the tone alone would start
    h=1e-6; return (tone(parts,g,np.array([T0[0]+h]))-tone(parts,g,np.array([T0[0]-h])))[0]/(2*h)
def one(a):
    d,r=a; m=r['m']; nm=NN[m%12]+str(m//12-1); parts=r['parts']; Y=[np.pad(sf.read(f'{d}/{nm}v{l}.flac',always_2d=True)[0],((600,0),(0,0))) for l in LAY]
    o=onset(Y[REF].mean(1),sr); x=Y[REF].mean(1); pk=np.abs(x[:sr]).max(); fl=np.abs(x[600:max(700,o-300)]).max() if o>1000 else 0; w=np.where(np.abs(x[max(0,o-400):o+1])>max(pk*.004,fl*2.5))[0]; dl=min(int(o-max(0,o-400)-w[0]) if len(w) else 60,300)+24
    T0[0]=-dl/sr; t=np.arange(W)/sr-dl/sr; base=tone(parts,[1]*len(parts),np.arange(int(.35*sr))/sr); G=[]; res=[]; at=[]
    for i,y in enumerate(Y):
        k=onset(y.mean(1),sr); s0=k; lim=int(min(150,.42*sr/r['f1'])); b=base[int(.012*sr):int(.25*sr)].mean(1); best=None
        for s in range(-lim,lim+1): 
            q=y[max(0,k+s)+int(.012*sr):max(0,k+s)+int(.25*sr)].mean(1); c=float(b[:len(q)]@q)/np.linalg.norm(q)
            if best is None or c>best[0]: best=(c,s)
        k=o if i==REF else k+best[1]; at.append(best[1]); g=[]
        for (n,f,lz,fz,A,gd,e) in parts:
            bw=min(26. if m<80 else 60.,.42*r['f1']) if n<1000 else 12. if max(lz)<8 else 40.; L=int(sr/bw*1.9)|1; h=np.hanning(L+2)[1:-1]; h/=h.sum(); T=int(1.2*sr); c=demod(y,k,f,h,min(T,len(y)-k-1)); mm=sum(np.exp((-a_+2j*np.pi*(b_))*np.arange(len(c))*480/sr)[:,None]*q for a_,b_,q in zip(lz,fz,A)); kk=np.arange(len(c))*480
            mod=np.zeros_like(c)
            for a_,b_,q in zip(lz,fz,A):
                z=np.exp((-a_+2j*np.pi*b_)/sr); Q=np.cumsum(h*z**(-np.arange(L))); mod+=(Q[np.minimum(kk,L-1)]*z**kk)[:,None]*q
            g.append(abs(np.vdot(mod,c))/np.vdot(mod,mod).real)
        G.append(g); y=y[max(0,k-dl):]; y=np.pad(y,((max(0,dl-k),0),(0,0)))[:W].copy(); y[:60]*=(.5-.5*np.cos(np.pi*np.arange(60)/60))[:,None]; res.append(y)
    G=np.array(G); ok=(G[REF]>.35)&(G[REF]<2.5); parts=[p for p,z in zip(parts,ok) if z]; G=np.minimum(G[:,ok]/G[REF][ok],30); G0=G # what the reference itself does not confirm goes; # the engine plays the fourth stroke's own levels, the others against it: here the same
    for i,g in enumerate(G): q=res[i]-tone(parts,g,t); q[0]=-tone(parts,g,t[:1])[0]; res[i]=q
    near=[p for p in parts if p[1]<9000 and p[0]<1000][:46]; B=[(p[1],l,p[0]) for p in near for l in CL]+[(f,l,0) for f,l in grid(r['f1'])]
    F=np.array([b[0] for b in B]); Lo=np.array([b[1] for b in B]); tt=np.arange(W)/sr; ex=np.exp(-Lo[None]*tt[:,None]); X=np.concatenate([ex*np.cos(2*np.pi*F*tt[:,None]),ex*np.sin(2*np.pi*F*tt[:,None])],1)
    pre=lambda v: v-.93*np.vstack([np.zeros((1,v.shape[1])),v[:-1]]); Xp=pre(X); wt=np.exp(-tt/.12)[:,None]; Xp*=wt; H=Xp.T@Xp; KK=len(B); nn=np.array([b[2] for b in B]); C=[np.concatenate([(nn==p[0])*1.,np.zeros(KK)]) for p in near]+[np.concatenate([(nn==0)*1.,np.zeros(KK)]),np.concatenate([-Lo,2*np.pi*F])/2e4]; C=np.array(C); sc=np.sqrt(np.diag(H)); H=H/sc/sc[:,None]; Ai=[]; err=[]; C=C/sc; Hi=np.linalg.inv(H+3e-3*np.eye(len(sc))); S=np.linalg.inv(C@Hi@C.T)
    for q,g_ in zip(res,G0):
        yp=pre(q)*wt; one0=np.array([tone([p_],[z_],np.array([T0[0]]))[0] for p_,z_ in zip(parts,g_)]); isn=np.array([p_[0]<1000 and p_[1]<9000 for p_ in parts]); isn[np.where(isn)[0][46:]]=False; want=np.vstack([-one0[isn],-one0[~isn].sum(0)[None],-tone0(parts,g_)[None]/2e4]); c=Hi@((Xp/sc).T@yp); c=(c+Hi@C.T@(S@(want-C@c)))/sc[:,None]; K=len(B); Ai.append(c[:K]-1j*c[K:]); full=q+0; d_=q-X@c; n=int(.05*sr); err.append(10*np.log10((d_[:n]**2).sum()/((q)[:n]**2).sum()))
    # how loud and how high the finished note really is
    tl=np.arange(int(.5*sr))/sr; Xl=np.exp(-Lo[None]*tl[:,None]); loud=[]
    loud=[20*np.log10(np.sqrt(((tone(parts,g,tl-dl/sr)+(Xl*np.cos(2*np.pi*F*tl[:,None]))@Ai[i].real-(Xl*np.sin(2*np.pi*F*tl[:,None]))@Ai[i].imag)**2).mean())) for i,g in enumerate(G)]
    tp=np.arange(int((1. if m<85 else .35)*sr))/sr; num=den=0.
    for p_,g in zip(parts,G[REF]):
        if p_[0]>(6 if m<45 else 2 if m<72 else 1): continue
        z=tone([p_],[1],tp).sum(1)*np.hanning(len(tp)); fr=p_[1]+np.arange(-6 if m<85 else -60,6 if m<85 else 60,.02 if m<85 else .4); a=np.abs(np.array([z[::8]@np.exp(-2j*np.pi*q*tp[::8]) for q in fr])); k=int(a.argmax()); n=p_[0]; w=a[k]**2/n; num+=w*fr[k]/(n*np.sqrt((1+r['B']*n*n)/(1+r['B']))); den+=w
    tune=num/den/r['f1'] if den else 1.
    y=res[REF]; print(m,'start %.1f ms before'%(dl/sr*1e3),'shift',at,'unexplained of the rest dB',*['%.0f'%e for e in err],'biggest %.3f'%np.abs(np.array(Ai)).max(),flush=True)
    return dict(m=m,f1=r['f1'],parts=parts,G=G,B=B,A=np.array(Ai),dl=dl,loud=loud,tune=tune)
if __name__=='__main__':
    R=pickle.load(open(sys.argv[2],'rb'))
    with Pool(2) as p: Q=p.map(one,[(sys.argv[1],r) for r in R],1)
    pickle.dump(Q,open('attack.pkl','wb'))
    fm=lambda x: str(int(x)) if isinstance(x,(int,np.integer)) else '%.5gf'%x if '.' in '%.5g'%x or 'e' in '%.5g'%x else '%.5g.f'%x
    modes=[];parts=[];sm=[];amp=[];keys=[]
    for r in Q:
        p0=len(parts);s0=len(sm); rot=r['dl']/sr
        for i,(n,f,lz,fz,A,_,e) in enumerate(r['parts']):
            parts.append((n,f/r['f1'],len(modes),len(lz),*[float(np.clip(r['G'][j][i],1e-5,30)) for j in (0,1,2,4)]))
            for a,b,q in zip(lz,fz,A): z=2*q*np.exp((-a+2j*np.pi*(f+b))*-rot); modes.append((b,a,z[0].real,z[0].imag,z[1].real,z[1].imag))
        scale=np.abs(np.concatenate([r['A'].real.ravel(),r['A'].imag.ravel()])).max()/32000; keep=[j for j in range(len(r['B'])) if np.abs(r['A'][:,j]).max()>scale*12]
        keep.sort(key=lambda j:r['B'][j][1])
        for j in keep: f,l,n=r['B'][j]; sm.append((f if n==0 else f/r['f1'],l,n)); amp.append([int(round(v/scale)) for i in range(5) for z in r['A'][i,j] for v in (z.real,z.imag)])
        keys.append((r['m'],p0,len(parts)-p0,s0,len(sm)-s0,scale,*r['loud'],r['tune']))
    arr=lambda name,T,rows: f'inline constexpr {T} {name}[] = {{\n'+',\n'.join(','.join('{'+','.join(fm(x) for x in q)+'}' for q in rows[i:i+6]) for i in range(0,len(rows),6))+'};\n'
    open(sys.argv[3],'w').write('''// Measured, not recorded: the resonances of a concert grand, made by tools/profile.py and tools/attack.py. Nothing here is audio.
// Source of the measurements: Salamander Grand Piano by Alexander Holm (CC BY 3.0).
// Included inside namespace fl.
namespace grand {
struct Mode { float shift, loss, lr, li, rr, ri; };                       // Hz beside the partial, 1/s, level and phase left and right
struct Part { short n; float ratio; short first, count; float g[4]; };    // partial, against the ground tone; level of strokes 1, 2, 3, 5 against the fourth
struct Short { float f, loss; short n; };                                 // build-up of partial n (f: ratio) or, with n 0, the board (f: Hz)
struct Key { short midi, part, parts, shorts, count; float scale, loud[5], tune; };
'''+arr('MODE','Mode',modes)+arr('PART','Part',parts)+arr('SHORT','Short',sm)+'// for each of them: five strokes, left re im, right re im\ninline constexpr short AMP[][20] = {\n'+',\n'.join('{'+','.join(map(str,q))+'}' for q in amp)+'};\n'+f'constexpr int KEYS = {len(keys)};\ninline constexpr Key KEY[] = {{\n'+',\n'.join('{%d,%d,%d,%d,%d,%s,{%s},%.7ff}'%(*k[:5],fm(k[5]),','.join(map(fm,k[6:11])),k[11]) for k in keys)+'};\n}\n')
    print('modes',len(modes),'short',len(sm))
