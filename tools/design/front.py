"""The front of the grand (1 unit = 100 panel units; 15 x 8.4): a case in black piano lacquer, the window under the lid, the fallboard, the deck.
   python3 front.py OUTDIR PERCENT SAMPLES panel|knob|look"""
import sys, os; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]; D='/home/claude/art/f/'
s=C.reset(8); W,H=15.0,8.4
U=lambda x,y:(x/100-W/2,H/2-y/100)
def lacquer(name,dust=.0):      # black, deep, polished by hand: a hair of unevenness under a clear coat
    m=mat(name,(.0035,.0035,.004),.055,0,.006,1.3,.0,coat=1); b=m.node_tree.nodes['Principled BSDF']; b.inputs['Coat Roughness'].default_value=.022; b.inputs['Specular IOR Level'].default_value=.55; return m
lac=lacquer('lac'); lac2=lacquer('lac2'); gap=mat('gap',(.002,.002,.003),.8)
brass=mat('brass',(.86,.56,.20),.17,1,.02,60,rvar=.04); bsat=mat('bsat',(.80,.51,.18),.30,1,.05,90,rvar=.05); leaf=mat('leaf',(.95,.64,.25),.26,1,.10,260,rvar=.06,emit=(.9,.55,.18),es=.05)
ink=mat('ink',(.86,.74,.52),.5,.1,rvar=0,emit=(.86,.70,.44),es=.30); dim=mat('dim',(.62,.46,.24),.5,.4,rvar=0,emit=(.7,.48,.22),es=.10)
capm=lacquer('capm'); felt=mat('felt',(.20,.006,.012),.95,0,.8,160,sheen=.3); ring_=turned('ring',(.90,.62,.26),.20,.80,60)
fonts={}
def text(t,x,y,z,size,font,m,al='CENTER',sp=1.0,ext=0,bev=0,par=None):
    f=fonts.setdefault(font,bpy.data.fonts.load(D+font+'.ttf')); c=bpy.data.curves.new('t','FONT'); c.body=t; c.font=f; c.size=size; c.align_x=al; c.align_y='CENTER'; c.space_character=sp; c.extrude=ext; c.bevel_depth=bev; c.bevel_resolution=4
    o=bpy.data.objects.new('t',c); C.sc.collection.objects.link(o); o.location=(*U(x,y),z); c.materials.append(m); return o
def rr(x,y,w,h,r,n=12):
    ps=[]
    for cx,cy,a in ((x+w/2-r,y+h/2-r,0),(x-w/2+r,y+h/2-r,90),(x-w/2+r,y-h/2+r,180),(x+w/2-r,y-h/2+r,270)):
        for i in range(n+1): t=math.radians(a+90*i/n); ps.append((cx+r*math.cos(t),cy+r*math.sin(t)))
    return ps
def slab(outer,holes,z0,z1,m,r=.03):
    cu=bpy.data.curves.new('s','CURVE'); cu.dimensions='2D'; cu.fill_mode='BOTH'
    for ps in [outer]+holes:
        sp=cu.splines.new('POLY'); sp.points.add(len(ps)-1); sp.use_cyclic_u=True
        for p,q in zip(sp.points,ps): p.co=(q[0],q[1],0,1)
    cu.extrude=(z1-z0)/2-r; cu.bevel_depth=r; cu.bevel_resolution=6; cu.offset=-r
    o=bpy.data.objects.new('slab',cu); C.sc.collection.objects.link(o); o.location.z=(z0+z1)/2; cu.materials.append(m); return o
def prect(x,y,w,h,r): q=U(x+w/2,y+h/2); return rr(*q,w/100,h/100,r)
KN=.40
def knob(x,y,v=0,par=None):
    """turned brass with a fine grip, a cap of the same lacquer, one ivory line"""
    q=U(x,y); e=bpy.data.objects.new('k',None); C.sc.collection.objects.link(e); e.location=(*q,.0)
    fl=lambda t,h:(.013*(.5+.5*math.cos(2*math.pi*t*64)) if .07<h<.37 else 0)
    link(lathe([(KN*1.10,.0),(KN*1.10,.022),(KN*1.07,.040),(KN*1.0,.045)],brass,128),'b',None,par=e)
    link(lathe([(KN*.985,.03),(KN*.985,.06),(KN,.075),(KN*.985,.36),(KN*.96,.385),(KN*.93,.40),(KN*.86,.405),(KN*.83,.395)],bsat,512,flute=fl),'b',None,par=e)
    link(lathe([(KN*.835,.36),(KN*.835,.405),(KN*.80,.43),(KN*.70,.447),(KN*.45,.458),(.004,.462)],capm,160),'c',None,par=e)
    iv=mat('iv',(.93,.88,.76),.35,rvar=0,emit=(.93,.86,.70),es=.20,coat=.6); box(0,KN*.555,.4535,.036,KN*.46,.016,iv,.004,(math.radians(-3),0,0),par=e)
    e.rotation_euler[2]=math.radians(135-270*v); return e
# ---- the layout (panel units), shared with src/PluginEditor.cpp
YK=700; PITCH=116; X0=112
K=['VOLUME','WIDTH','FELT','TOUCH','SUSTAIN','STRINGS','BASS','AIR','STAGE','HALL','TIME','COLOUR']
GX=lambda i:X0+PITCH*i
def ticks(x,y,n=11):
    for k in range(n):
        a=math.radians(225-270*k/(n-1)); q=U(x,y); L=.060 if k in (0,n//2,n-1) else .034; r=KN*1.27+L/2; box(q[0]+r*math.cos(a),q[1]+r*math.sin(a),.002,L,.013,.004,ink,0,(0,0,a))
def panel():
    slab(rr(0,0,W+.3,H+.3,.02),[],-.5,-.2,lac2,.02)
    slab(prect(0,0,1500,508,.02),[prect(50,40,1400,440,.12)],-.3,.24,lac,.075)                       # the case round the window
    slab(prect(44,34,1412,452,.17),[prect(51,41,1398,438,.11)],.17,.275,brass,.028)                     # its brass frame
    slab(prect(0,512,1500,76,.02),[],-.2,.13,lac,.05)                                                   # the fallboard
    box(0,U(0,510)[1],.02,W,.035,.10,felt,.01); box(0,U(0,590)[1],.0,W,.030,.08,felt,.01)
    slab(prect(0,592,1500,248,.02),[],-.2,.06,lac2,.05)                                                 # the deck
    for x in (242,1258): q=U(x,550); slab(rr(*q,3.66,.46,.07),[rr(*q,3.50,.32,.045)],.10,.185,brass,.022); box(q[0],q[1],.10,3.54,.36,.05,gap,0)
    text('Flügelschlag',750,553,.128,.76,'GreatVibes-Regular',leaf,ext=.008,bev=.005)
    for x in (524,976):
        p=U(x,550); link(lathe([(.150,0),(.150,.07),(.130,.105),(.108,.105),(.100,.05)],brass,64),'z',None,(*p,.11)); link(lathe([(.100,.0),(.094,.05),(.06,.085),(.004,.095)],mat('lens',(.10,.040,.008),.08,coat=1),48),'l',None,(*p,.14))
    def line(xa,xb,y): a=U(xa,y); b=U(xb,y); box((a[0]+b[0])/2,a[1],.063,b[0]-a[0],.011,.004,dim,0)
    def head(tx,xa,xb,y): w=len(tx)*5.6+14; m=(xa+xb)/2; text(tx,m,y,.064,.172,'Barlow-SemiBold',ink,sp=1.4); line(xa,m-w-6,y); line(m+w+6,xb,y)
    for tx,a,b in (('OUT',0,1),('GRAND',2,5),('TONE',6,7),('ROOM',8,11)): head(tx,GX(a)-46,GX(b)+46,622)
    for i,n in enumerate(K): 
        o=len(bpy.data.objects); ticks(GX(i),YK); text(n,GX(i),YK+72,.064,.185,'Barlow-Bold',ink,sp=1.05)
    for o in bpy.data.objects:
        if o.type=='MESH' and o.data.materials and o.data.materials[0]==ink: o.location.z=.063
def lights():
    # lacquer is what it mirrors: a dark room with one tall window, a lamp and a warm wall
    world((.05,.045,.04),.10)
    area((-5.5,8.5,9),(0,0,0),4.2,1.6,520,(1,.95,.88)); area((8.5,6,6),(2,-1,0),1.6,5,110,(1,.86,.66)); area((-13,-3,4),(0,-2,0),2.5,7,240,(1,.88,.70)); area((0,-13,4),(0,-2,0),12,1.4,150,(1,.80,.58))
    area((-3,-1,14),(-1,-1.5,0),10,6,150,(1,.93,.85),False); n0=set(bpy.data.objects)
    def only(names,ls):
        c=bpy.data.collections.new('x')
        for o in C.sc.objects:
            if getattr(o.data,'materials',None) and any(m and m.name.split('.')[0] in names for m in o.data.materials): c.objects.link(o)
        for l in ls:
            if len(c.objects): l.light_linking.receiver_collection=c
            else: bpy.data.objects.remove(l)
    # what hangs over the instrument and shows in the lacquer: a tall window with its cross, the glow round it, a lamp far away (painted, soft)
    import numpy as np; from PIL import Image, ImageFilter
    w,h=1500,840; yy,xx=np.mgrid[0:h,0:w].astype(float); im=np.zeros((h,w,3))
    def soft(cx,cy,rx,ry,rot,c,k,p=2): 
        u=((xx-cx)*math.cos(rot)+(yy-cy)*math.sin(rot))/rx; v=(-(xx-cx)*math.sin(rot)+(yy-cy)*math.cos(rot))/ry; im[:]+=np.exp(-(np.abs(u)**p+np.abs(v)**p))[...,None]*np.array(c)*k
    soft(330,640,560,150,-.16,(1,.93,.84),.028); soft(1230,560,360,230,.2,(.78,.88,1),.016); soft(760,20,900,60,0,(1,.9,.78),.05); soft(1475,420,60,420,0,(1,.86,.7),.05); soft(20,420,50,420,0,(1,.93,.84),.07)
    pane=np.zeros((h,w)); sh=lambda y:(y-700)*-.42
    for a0,a1 in ((205,292),(304,391)):
        for b0,b1 in ((596,682),(694,836)): pane[(xx>a0+sh(yy))&(xx<a1+sh(yy))&(yy>b0)&(yy<b1)]=1
    q=np.asarray(Image.fromarray((pane*255).astype('uint8')).filter(ImageFilter.GaussianBlur(8))).astype(float)/255; q2=np.asarray(Image.fromarray((pane*255).astype('uint8')).filter(ImageFilter.GaussianBlur(38))).astype(float)/255
    im+=(q*(.052-.026*(yy-596)/240)+q2*.040)[...,None]*np.array((1,.95,.88))
    f=os.path.join(out,'sky.exr'); bi=bpy.data.images.new('sky',w,h,float_buffer=True,alpha=False); px=np.ones((h,w,4),np.float32); px[...,:3]=im[::-1]; bi.pixels.foreach_set(px.ravel()); bi.pack()
    m=bpy.data.materials.new('sky'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); ti=nt.nodes.new('ShaderNodeTexImage'); ti.image=bi; ti.extension='EXTEND'; e=nt.nodes.new('ShaderNodeEmission'); e.inputs[1].default_value=6; o_=nt.nodes.new('ShaderNodeOutputMaterial'); tc=nt.nodes.new('ShaderNodeTexCoord'); nt.links.new(tc.outputs['UV'],ti.inputs[0]); nt.links.new(ti.outputs[0],e.inputs[0]); nt.links.new(e.outputs[0],o_.inputs[0])
    me=bpy.data.meshes.new('sky'); me.from_pydata([(-W/2,-H/2,0),(W/2,-H/2,0),(W/2,H/2,0),(-W/2,H/2,0)],[],[(0,1,2,3)]); uv=me.uv_layers.new(); [setattr(uv.data[i],'uv',c) for i,c in enumerate(((0,0),(1,0),(1,1),(0,1)))]; sk=link(me,'sky',m,(0,0,24)); sk.visible_diffuse=False; sk.visible_shadow=False; sk.visible_camera=False
    only(('brass','bsat','leaf'),(area((0,0,16),(0,0,0),16,12,110,(1,.95,.88)),area((-6,7,11),(0,0,0),7,3,430,(1,.95,.88)),area((7,-5,10),(0,0,0),4,5,170,(1,.82,.62)),area((-12,3,2.5),(0,0,0),4,8,480,(1,.93,.84)),area((12,-6,2.5),(0,0,0),4,8,160,(1,.80,.60)),area((0,-12,3),(0,0,0),14,3,150,(1,.90,.80)),area((0,13,4),(0,0,0),14,2,220,(1,.95,.90))))
    only(('capm',),(area((-3.4,4.6,12),(0,0,0),6.5,4.5,75,(1,.95,.88)),area((4.6,-5.2,13),(0,0,0),3.0,2.2,9,(1,.84,.66))))
def camera(x,y,w,h,ppu):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=max(w,h); o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=(x,y,20); r=C.sc.render; r.resolution_x=round(w*ppu); r.resolution_y=round(h*ppu); r.resolution_percentage=pct
C.sc.view_settings.exposure=.25
if what in('panel','look'):
    panel(); camera(0,0,W,H,200)
    if what=='look':
        random.seed(3)
        for i in range(12): knob(GX(i),YK,.5+random.uniform(-.3,.3)).location.z=.06
    box(0,0,-1,40,40,.1,gap,0); lights(); go(f'{out}/{what}.png',spp)
elif what=='knob':
    o=box(0,0,-.05,30,30,.1,mat('floor',(.02,.02,.02),.5,rvar=0),0); o.is_shadow_catcher=True; C.sc.render.film_transparent=True; C.sc.render.image_settings.color_mode='RGBA'
    e=knob(750,420); lights(); camera(.05,-.05,1.24,1.24,200); n=96
    for k in (range(n) if len(sys.argv)<6 else map(int,sys.argv[5:])): e.rotation_euler[2]=math.radians(135-270*k/(n-1)); go(f'{out}/knob{k:02d}.png',spp)
