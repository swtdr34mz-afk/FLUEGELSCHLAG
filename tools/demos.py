"""plays the listening examples with ./render (needs ffmpeg): python3 tools/demos.py OUTDIR"""
import random, subprocess, sys, os
N={'C':0,'D':2,'E':4,'F':5,'G':7,'A':9,'B':11}
def k(s):
    m=N[s[0]]; r=s[1:]
    while r[0] in '#b': m+=1 if r[0]=='#' else -1; r=r[1:]
    return m+12*(int(r)+1)
class Song:
    def __init__(s,seed=1): s.e=[]; s.r=random.Random(seed); s.end=0
    def n(s,t,d,key,v,loose=.008): # a hand: a little early or late, never twice the same strength
        key=k(key) if isinstance(key,str) else key; t=max(0,t+s.r.gauss(0,loose)); v=min(1,max(.03,v*(1+s.r.gauss(0,.05)))); s.e+=[(t,1,key,v),(t+d,0,key,0)]; s.end=max(s.end,t+d)
    def chord(s,t,d,keys,v,roll=.012,top=1.12): # rolled a touch, the top note sings
        for i,q in enumerate(keys): s.n(t+i*roll*s.r.uniform(.5,1.3),d,q,v*(top if i==len(keys)-1 else 1),.004)
    def ped(s,t,x=1): s.e.append((max(0,t),2,0,x))
    def change(s,t): s.ped(t-.02,0); s.ped(t+.11,1)
def satie():
    s=Song(3); b=.86; t=.3; mel={4:[None,'F#5','A5'],5:['G5','F#5','C#5'],6:['B4','C#5','D5'],7:['A4',None,None],8:['F#4'],12:[None,'F#5','A5'],13:['G5','F#5','C#5'],14:['B4','C#5','D5'],15:['A4']}
    for bar in range(17):
        q=b*(1+(.10 if bar in(7,15) else 0)+(.25 if bar==16 else 0)); s.change(t)
        if bar==16: s.chord(t,6,['D2','A2','F#3','D4','A4','D5'],.24,.05); s.ped(t+6.5,0); break
        s.n(t,q*2.9,'G2' if bar%2==0 else 'D2',.36); s.chord(t+q,q*1.95,['B3','D4','F#4'] if bar%2==0 else ['A3','C#4','F#4'],.25)
        m=mel.get(bar,[])
        for i,x in enumerate(m):
            if x: s.n(t+i*q,(q*1.05 if len(m)==3 and m[1] else q*2.9 if bar!=8 else q*11),x,[.47,.52,.50,.45,.42][min(4,abs(bar%8-5)+ (i==2))])
        t+=3*q
    return s
def bach():
    s=Song(5); q=.205; t=.3; H='C4 E4 G4 C5 E5|C4 D4 A4 D5 F5|B3 D4 G4 D5 F5|C4 E4 G4 C5 E5|C4 E4 A4 E5 A5|C4 D4 F#4 A4 D5|B3 D4 G4 D5 G5|B3 C4 E4 G4 C5|A3 C4 E4 G4 C5|D3 A3 D4 F#4 C5|G3 B3 D4 G4 B4'.split('|'); D=[.42,.45,.48,.44,.55,.5,.54,.45,.42,.47,.42]
    for bar,h in enumerate(H):
        a=h.split(); w=q*(1+.05*(bar==10)); s.change(t)
        for r in range(2):
            u=t+r*8*w; v=D[bar]*(.93 if r else 1); s.n(u,w*7.8,a[0],v*1.02); s.n(u+w,w*6.8,a[1],v*.86)
            for i in range(6): s.n(u+(2+i)*w,w*1.1,a[2+i%3],v*(.84+.1*(i%3==2)+.04*(i<3)),.006)
        t+=16*w
    s.change(t); s.chord(t,5,['C3','G3','E4','G4','C5'],.4,.045); s.ped(t+5.5,0); return s
def night(): # an own piece: quiet, then the whole keyboard, then one note
    s=Song(8); b=.62; t=.3
    C=[('C2',['G3','Bb3','D4','Eb4'],['G4',None,'Eb5','D5']),('Ab1',['Eb3','G3','C4','Eb4'],['C5',None,'G4',None]),('Eb2',['Bb3','D4','F4','G4'],['Bb4',None,'G5','F5']),('Bb1',['F3','Ab3','D4','F4'],['D5',None,None,'Bb4'])]
    L=[.28,.30,.34,.36,.46,.52,.60,.68,.86,.90,.94,.98]
    for i,v in enumerate(L):
        bass,ch,me=C[i%4]; root=k(bass); s.change(t); loud=v>.8; s.n(t,b*3.9,root,v*1.02); 
        if v>.4: s.n(t,b*3.9,root-12 if root-12>=21 else root+12,v)
        arp=[k(x) for x in ch]; steps=8 if v<.8 else 16
        for j in range(steps): x=(arp+[a+12 for a in arp[1:]])[[0,1,2,3,4,3,2,1][j%8]]; s.n(t+j*4*b/steps,b*.7,x,v*(.72 if j%4 else .82),.007)
        if loud: s.chord(t+2*b,b*1.8,[root+12,root+24]+arp[1:3],v*.85,.004)
        for j,x in enumerate(me):
            if x: x=k(x)+(12 if loud else 0); s.n(t+j*b,b*(1.9 if me[(j+1)%4] is None else 1),x,min(1,v*1.18+.06)); loud and s.n(t+j*b,b*.95,x-12,v*.95)
        t+=4*b*(1+.04*(i in(3,7)))
    s.change(t+.05); s.chord(t+.05,7,['C1','C2','G2','Eb3','C4','G4','D5'],1,.010); s.n(t+3.6,5,'G5',.36); s.n(t+4.5,5,'Eb6',.27); s.n(t+5.6,6,'D6',.22); s.ped(t+11,0); return s
def touch(): # the same notes from a breath to full weight, then the registers
    s=Song(2); t=.3
    for key in ('C2','C4','C6'):
        for v in (.08,.28,.5,.75,1): s.n(t,1.25,key,v,0); t+=1.4
        t+=.3
    for v in (.15,.45,.95): s.chord(t,2.4,['F2','C3','A3','E4','G4','C5'],v,.006); t+=3
    s.ped(t); 
    for i,x in enumerate(range(21,109,3)): s.n(t+i*.13,.2,x,.5+.1*(i%4==0),.003)
    s.ped(t+7.5,0); s.end=t+7.5; return s
GRAND=dict(room=.17,time=1.7,air=.35); FELT=dict(soft=1,strip=1,knock=2.8,room=.13,time=1.3,air=.25,tone=-2,unison=1.4)
LIST=[('1 Satie',satie,{**GRAND,'room':.2,'gain':1.5}),('2 Bach',bach,{**GRAND,'gain':1.15}),('3 leise bis volle Wucht',night,{**GRAND,'gain':.36}),('4 Anschlag und Lagen',touch,{**GRAND,'gain':.5}),('5 Filz-Klavier',satie,{**FELT,'gain':1.1})]
if __name__=='__main__':
    here=os.path.dirname(os.path.abspath(__file__)); o=sys.argv[1]; os.makedirs(o,exist_ok=True)
    for name,f,p in LIST:
        s=f(); ev=os.path.join(o,'ev.txt'); raw=os.path.join(o,'raw.f32'); open(ev,'w').write(''.join('%.4f %d %d %.3f\n'%e for e in s.e))
        r=subprocess.run([here+'/../render','%.1f'%(s.end+2.5),ev,raw]+[f'{a}={b}' for a,b in p.items()],capture_output=True,text=True); print(name,r.stderr.strip())
        g=subprocess.run(['ffmpeg','-f','f32le','-ar','48000','-ac','2','-i',raw,'-af','loudnorm=print_format=summary','-f','null','-'],capture_output=True,text=True).stderr; I=[l for l in g.split('\n') if 'Input' in l]; print('   ',' '.join(' '.join(l.split()) for l in I))
        subprocess.run(['ffmpeg','-y','-loglevel','error','-f','f32le','-ar','48000','-ac','2','-i',raw,'-b:a','320k',f'{o}/FLUEGELSCHLAG {name}.mp3'],check=True)
    os.remove(ev); os.remove(raw)
