"""The inside of the grand under its open lid, seen from the player's side: pins, strings, 88 hammers and dampers, the gold plate, the soundboard.
   python3 action.py OUTDIR PERCENT SAMPLES [frame ...]      10 frames: rest, the hammer's way up, the swinging strings, the damper's return"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); which=[int(a) for a in sys.argv[4:]] or list(range(10))
s=C.reset(); N=88; W,H=14.0,4.5; P=13.72/N; LASTD=68          # the last key with a damper
def X(i): return -13.72/2+P*(i+.5)
steel=mat('steel',(.90,.91,.94),.24,1,rvar=.04); copper=mat('copper',(.86,.36,.15),.32,1,.10,220,rvar=.05,cvar=.08); pin=mat('pin',(.36,.37,.42),.22,1,rvar=.05,cvar=.15)
plate=mat('plate',(.44,.225,.055),.40,1,.22,150,rvar=.035); plate2=mat('plate2',(.56,.31,.085),.29,1,.10,120,rvar=.03); brass=mat('brass',(.90,.62,.24),.18,1,rvar=.04)
spruce=wood('spruce',(.36,.185,.070),(.52,.300,.125),.30,.8,1,1.6); maple=wood('maple',(.34,.19,.085),(.50,.31,.155),.40,.3,0,1.2); mould=wood('mould',(.26,.13,.055),(.40,.22,.10),.42,.25,2,1.4,cvar=1)
felt=mat('felt',(.80,.77,.70),.95,0,.55,170,sheen=.3,cvar=.05); under=mat('under',(.33,.012,.020),.95,0,.6,170,sheen=.2); lac=mat('lac',(.008,.008,.009),.09,0,.01,3,.03,coat=1); dfelt=mat('dfelt',(.62,.60,.55),.95,0,.7,190,sheen=.4,cvar=.06); red=mat('red',(.30,.010,.018),.95,0,.8,160,sheen=.25)
dark=mat('dark',(.012,.010,.009),.7); ghost=mat('ghost',(1,.95,.86),.28,1,rvar=0,alpha=.34); ghost2=mat('ghost2',(1,.96,.88),.28,1,rvar=0,alpha=.8); ghostc=mat('ghostc',(1,.52,.26),.30,1,rvar=0,alpha=.42)
nstr=lambda i:1 if i<12 else 2 if i<23 else 3
wound=lambda i:i<26
AGR=-1.66; HIT=-1.00; DMP=-.36
def bridge(i): t=i/(N-1); return -.46+2.72*(1-t)**1.55
def strings(i):
    n=nstr(i); g=.040 if n==3 else .052; return [X(i)+(k-(n-1)/2)*g for k in range(n)]
rad=lambda i:max(.0062,.0215-.0006*i) if wound(i) else .0066-.000012*i
def wire(x,y0,z0,y1,z1,r,m,ns=8):
    v=Vector((0,y1-y0,z1-z0)); return link(lathe([(r,0),(r,v.length)],m,ns),'w',None,(x,y0,z0),(math.atan2(-v.y,v.z),0,0))
pinm=lathe([(.026,0),(.026,.20),(.022,.215),(.004,.217)],pin,14); coil=lathe([(.0,.0)]+[(.026+.010*(k%2),.004+.0085*k) for k in range(9)]+[(.0,.080)],steel,14); agm=lathe([(.030,0),(.030,.05),(.020,.06),(.020,.10),(.008,.115)],brass,14); hitch=lathe([(.016,0),(.016,.09),(.012,.10),(.003,.102)],steel,10)
S=[];hammers=[];dampers=[]
# hammer heads: felt round a wooden core, wide in the bass, narrow in the treble
def head(i):
    t=i/(N-1); r=.150-.052*t; h=.36-.12*t; bm=bmesh.new(); pts=[]
    for k in range(25):
        a=math.pi*(k/24); e=1.0; pts.append((r*math.cos(a)*(1-.10*math.sin(a)**6),-r*1.12*(1-math.sin(a)**.80)-0.0))
    prof=pts+[(-r*.62,-h),(r*.62,-h)]; w=.104/2
    L=[bm.verts.new((-w,y,z)) for y,z in prof]; R=[bm.verts.new((w,y,z)) for y,z in prof]; n=len(prof)
    bm.faces.new(L); bm.faces.new(R[::-1])
    for k in range(n): bm.faces.new((L[k],R[k],R[(k+1)%n],L[(k+1)%n]))
    me=bpy.data.meshes.new('h'); bm.to_mesh(me); bm.free(); me.materials.append(felt)
    for p in me.polygons: p.use_smooth=True
    try: me.set_sharp_from_angle(angle=math.radians(35))
    except Exception: pass
    return me,r,h
for i in range(N):
    x=X(i); br=bridge(i); j=lambda k:random.uniform(-k,k); xs=strings(i); m=copper if wound(i) else steel; r=rad(i)
    for k,sx in enumerate(xs):
        py=-1.98-.27*k-(.13 if i%2 else 0); link(pinm,'pin',None,(sx+j(.004),py,.04),(j(.03),j(.03),j(3))); link(coil,'coil',None,(sx,py,.085),(0,0,j(3)))
        wire(sx,py,.13,AGR,.0,.0065,steel,6); S.append((i,wire(sx,AGR,0,br,0,r,m))); wire(sx,br,0,br+.42,-.10,.0065 if not wound(i) else r*.8,m,6); link(hitch,'hp',None,(sx,br+.43,-.17),(-.25,0,0))
    link(agm,'ag',None,(x,AGR,-.075))
    me,hr,hh=head(i); e=bpy.data.objects.new('h',None); C.sc.collection.objects.link(e); e.location=(x,HIT,0); hammers.append(e)
    link(me,'felt',None,(0,0,0),(j(.02),0,j(.02)),par=e); box(0,0,-hh*.62,.108,hr*1.25,hh*.55,under,.01,par=e); box(0,0,-hh*.98,.100,hr*.86,hh*.80,mould,.012,par=e); box(0,-.7,-hh*1.16,.040,1.5,.040,mould,.01,par=e)
    d=bpy.data.objects.new('d',None); C.sc.collection.objects.link(d); d.location=(x,DMP,0); dampers.append(d)
    if i<=LASTD: dl=.62-.26*i/LASTD; box(j(.002),dl/2-.10,.155,.112,dl,.150,lac,.020,(0,0,j(.008)),par=d); box(0,dl/2-.10,.045,.100,dl*.94,.075,dfelt,.012,par=d); box(0,dl/2-.10,.082,.106,dl*.96,.018,red,.004,par=d); link(lathe([(.011,0),(.011,.30),(.004,.305)],steel,8),'wire',None,(0,dl-.115,-.14),par=d)
# the plate: pin field, the bar before the strings, struts, the field behind the bridge
def curve_rail(fn,z,w,h,m,bev=.02,ov=2):
    bm=bmesh.new(); R=[]
    for k in range(-ov,N+ov):
        y=fn(min(max(k,0),N-1)); x=X(k); R.append([bm.verts.new((x,y+q[0]*w/2,z+q[1]*h/2)) for q in ((-1,-1),(-1,1),(1,1),(1,-1))])
    for p,q in zip(R,R[1:]):
        for c in range(4): bm.faces.new((p[c],p[(c+1)%4],q[(c+1)%4],q[c]))
    me=bpy.data.meshes.new('r'); bm.to_mesh(me); bm.free(); o=link(me,'rail',m,smooth=False); b=o.modifiers.new('b','BEVEL'); b.width=bev; b.segments=4; return o
box(0,-2.62,-.02,14.6,1.70,.12,plate,.02); box(0,AGR-.02,-.115,14.6,.17,.10,plate2,.03); box(0,-1.79,.012,14.6,.055,.055,red,.012)
curve_rail(bridge,-.055,.17,.10,maple,.02); curve_rail(lambda i:bridge(i)+.03,-.15,.26,.12,maple,.03)
HP=lambda i:bridge(i)+.32
END=lambda i:min(3.4,1.10+2.6*(1-i/(N-1))**1.15)
def field(f0,f1,z,m,n=6):       # the cast field behind the bridge
    bm=bmesh.new(); R=[]
    for k in range(-2,N+2):
        i=min(max(k,0),N-1); R.append([bm.verts.new((X(k),f0(i)+(f1(i)-f0(i))*q/n,z)) for q in range(n+1)])
    for p,q in zip(R,R[1:]):
        for c in range(n): bm.faces.new((p[c],q[c],q[c+1],p[c+1]))
    me=bpy.data.meshes.new('f'); bm.to_mesh(me); bm.free(); return link(me,'field',m)
fd=field(HP,END,-.13,plate); so=fd.modifiers.new('s','SOLIDIFY'); so.thickness=.10
def ring(x,y,r):      # round openings with a raised rim, the wood shows through
    h=bpy.data.objects.new('cut',lathe([(r,-.5),(r,.5)],plate2,64)); C.sc.collection.objects.link(h); h.location=(x,y,-.15); h.hide_render=True; h.display_type='WIRE'
    bo=fd.modifiers.new('b','BOOLEAN'); bo.operation='DIFFERENCE'; bo.object=h; bo.solver='EXACT'
    link(lathe([(r-.015,-.10),(r-.015,.02),(r+.01,.045),(r+.045,.045),(r+.075,.0),(r+.08,-.05)],plate2,64),'ring',None,(x,y,-.11))
at=lambda i,f:(X(i),HP(i)+(END(i)-HP(i))*f)
for i,f,r in ((29,.56,.27),(36.5,.52,.25),(49,.50,.25),(56.5,.50,.225),(71,.52,.215),(78.5,.52,.195),(84.6,.52,.165)): ring(*at(int(i),f),r)
curve_rail(lambda i:HP(i)+.16,-.075,.085,.10,plate2,.03); curve_rail(lambda i:END(i)-.07,-.06,.15,.14,plate2,.04)
for i in (22.5,42.5,64.5):
    x=-13.72/2+P*(i+.5); y1=END(int(i)); box(x,(AGR+y1)/2-.05,.225,.066,y1-AGR+.1,.120,plate2,.028); box(x,AGR-.10,.10,.095,.26,.30,plate2,.03); box(x,y1-.12,.05,.12,.30,.30,plate2,.04)
    for y in (AGR-.10,y1-.14): link(lathe([(.045,0),(.045,.03),(.036,.045),(.02,.045)],steel,6),'bolt',None,(x,y,.25 if y<0 else .20),(0,0,.3))
# cast letters
fo=bpy.data.fonts.load('/home/claude/art/f/Barlow-Bold.ttf')
def cast(t,i,f,size,rot=0,sp=1.25):
    c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=fo; c.size=size; c.align_x='CENTER'; c.align_y='CENTER'; c.space_character=sp; c.extrude=.020; c.bevel_depth=.007; o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); x,y=at(int(i),f); o.location=(x,y,-.112); o.rotation_euler=(0,0,rot); o.scale=(1,1.30,1); c.materials.append(plate2)
cast('SWTDR34MZ',43,.50,.0001) if 0 else cast('SWTDR34MZ',14,.42,.135,-.125)
# the case: black lacquer, bent round the plate
curve_rail(lambda i:END(i)+.20,.12,.34,.80,lac,.06)
box(0,1.45,-.42,14.6,3.6,.05,spruce,0); field(lambda i:END(i)+.30,lambda i:END(i)+4.5,.30,dark); box(0,-1.1,-1.75,14.6,1.4,.05,dark,0); box(0,-.50,-1.05,14.6,.05,1.3,dark,0); box(0,-.44,-.30,14.6,.10,.16,lac,.02); box(0,5,-.9,20,8,.05,dark,0)
EL=math.radians(47); cam=bpy.data.cameras.new('c'); cam.type='ORTHO'; cam.ortho_scale=W; co=bpy.data.objects.new('c',cam); C.sc.collection.objects.link(co); C.sc.camera=co
mid=Vector((0,-.02,0)); co.location=mid+Vector((0,-math.cos(EL),math.sin(EL)))*20; co.rotation_euler=(math.radians(90)-EL,0,0)
world((.20,.22,.28),.05)
area((-6,-4,7),(-1,0,0),4,2,430,(1,.86,.66)); area((6,-5,5),(2,0,0),6,1.2,200,(.80,.88,1)); area((-3.5,6,4.5),(-1,.4,0),7,.8,170,(1,.76,.46)); area((0,-7,4),(0,-.8,0),15,1.0,120,(1,.90,.78)); area((-10,0,3),(0,0,0),3,2,190,(1,.86,.66)); area((10,1,3),(0,0,0),3,2,200,(.78,.88,1)); area((0,-1.7,1.6),(0,-1.1,-.6),14,.25,95,(1,.92,.80),False)
r=C.sc.render; r.resolution_x=2800; r.resolution_y=900; r.resolution_percentage=pct; C.sc.view_settings.exposure=float(os.environ.get('EXP','.05'))
#        hammer, damper, swing
F=[(0,0,0),(.30,.5,0),(.60,1,0),(.86,1,0),(1,1,0),(.52,1,1),(.50,1,.55),(.50,1,.25),(.50,1,0),(.22,.45,0)]
REST=.30; gs=[]
for n in which:
    h,d,a=F[n]
    for i in range(N): hammers[i].location.z=-REST*(1-h)-.004; dampers[i].location.z=.15*d if i<=LASTD else 0
    for g in gs: bpy.data.objects.remove(g)
    gs.clear()
    for i,o in S: o.hide_render=a>0
    if a>0:
        for i in range(N):
            t=i/(N-1); am=a*(.030-.017*t); br=bridge(i); xs=strings(i)
            for sx in xs:
                for k in (-2,-1,0,1,2):
                    u=math.sin(k/2*math.pi/2)*am*(1 if len(xs)<3 else .62); cu=bpy.data.curves.new('g','CURVE'); cu.dimensions='3D'; cu.bevel_depth=rad(i); cu.bevel_resolution=1; sp=cu.splines.new('POLY'); sp.points.add(14)
                    for c,pt in enumerate(sp.points): q=c/14; pt.co=(sx+u*math.sin(math.pi*q),AGR+(br-AGR)*q,.8*u*math.sin(math.pi*q),1)
                    cu.materials.append(ghostc if wound(i) else ghost2 if abs(k)==2 else ghost); o=bpy.data.objects.new('g',cu); C.sc.collection.objects.link(o); gs.append(o)
    if n: r.use_border=True; r.border_min_x=0; r.border_max_x=1; r.border_min_y=1-730/900; r.border_max_y=1-30/900      # only what moves; the rest comes from picture 0 (assets.py)
    go(f'{out}/mech{n}.png',spp)
