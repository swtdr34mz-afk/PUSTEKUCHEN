"""The open case: eight woodwinds on velvet and a dandelion clock (1 unit = 100 panel units; the window is 14 x 5.76).
   python3 winds.py OUTDIR PERCENT SAMPLES open|half|closed|ids|seeds|map|hero [x y w h of a part, in panel units]"""
import sys, os, json; sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import common as C; from common import *
out=sys.argv[1]; pct=int(sys.argv[2]); spp=int(sys.argv[3]); what=sys.argv[4]
s=C.reset(4); W,H=14.0,5.76; EL=math.radians(64); SE,CE=math.sin(EL),math.cos(EL)
silver=mat('silver',(.90,.90,.89),.09,1,.012,10,rvar=.02); satin=mat('satin',(.80,.80,.80),.22,1,.012,12,rvar=.04); gold=mat('gold',(.93,.66,.30),.10,1,.012,12,rvar=.02); rose=mat('rose',(.90,.55,.38),.10,1,.012,12,rvar=.02)
keyS=mat('keyS',(.93,.93,.93),.10,1,rvar=.03,cvar=.03); keyG=mat('keyG',(.95,.70,.34),.11,1,rvar=.03,cvar=.03); steel=mat('steel',(.55,.56,.58),.18,1,rvar=.04)
pad=mat('pad',(.62,.50,.33),.6,0,.1,90,sheen=.2); hole=mat('hole',(.004,.004,.004),.7); cork=mat('cork',(.36,.19,.08),.85,0,.7,70); pearl=mat('pearl',(.86,.85,.82),.18,0,rvar=.05,coat=.8); ivory=mat('ivory',(.80,.72,.56),.25,0,.03,30,coat=.5)
gren=wood('gren',(.0055,.0042,.004),(.021,.013,.010),.24,.55,0,2.2); maple=wood('maple',(.105,.013,.004),(.26,.046,.011),.16,1,0,1.1); cane=wood('cane',(.42,.25,.085),(.68,.46,.19),.45,.1,0,3); thread=mat('thread',(.33,.012,.02),.7,0,.8,130)
sg=lambda v,e:math.copysign(abs(v)**e,v)
KEYS={}      # instrument -> [(x on the screen, x from, x to)] of what moves
rods=[]
def v2y(v,z): return (v-z*CE)/SE
def rod(x0,x1,y,z,r,m,n=20,par=None): return link(lathe([(r,0),(r,abs(x1-x0))],m,n),'rod',None,(min(x0,x1),y,z),(0,math.radians(90),0),par=par)
def tube(prof,y,z,m,n=96,ms=None): return link(lathe([(p[1],p[0])+tuple(p[2:]) for p in prof],m,n,ms),'tube',None,(0,y,z),(0,math.radians(90),0))
def ring(x,y,z,r,w,m,k=.018):      # a turned ring round a tube
    return tube([(x-w/2,r),(x-w/2,r+k*.6),(x-w/2+k*.5,r+k),(x-w*.12,r+k*1.05),(x,r+k*1.5),(x+w*.12,r+k*1.05),(x+w/2-k*.5,r+k),(x+w/2,r+k*.6),(x+w/2,r)],y,z,m,80)
def post(x,y,z,h,r,m):
    link(lathe([(r*1.5,0),(r*1.4,r*.4),(r*.65,r*.9),(r*.55,h-r*1.1),(r*.8,h-r*.95),(r*1.05,h-r*.5),(r*1.12,h),(r*1.0,h+r*.5),(r*.6,h+r*.95),(.001,h+r*1.08)],m,24),'post',None,(x,y,z))
def bar(p,q,w0,w1,h,m,par=None,arch=0):      # an arm: tapered, rounded, a little arched
    p,q=Vector(p),Vector(q); d=q-p; L=d.length; bm=bmesh.new(); R=[]; n=12; ex=d.normalized(); ey=Vector((-ex.y,ex.x,0)).normalized(); ez=ex.cross(ey)
    for k in range(n+1):
        t=k/n; c=p+d*t+ez*arch*math.sin(math.pi*t); w=(w0+(w1-w0)*t)/2; hh=h*(1-.35*t); R.append([bm.verts.new(c+ey*w*a+ez*hh*b) for a,b in ((-1,-.5),(-1,.12),(-.72,.40),(-.3,.52),(.3,.52),(.72,.40),(1,.12),(1,-.5))])
    for a,b in zip(R,R[1:]):
        for i in range(8): bm.faces.new((a[i],a[(i+1)%8],b[(i+1)%8],b[i]))
    bm.faces.new(R[0]); bm.faces.new(R[-1][::-1]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('arm'); bm.to_mesh(me); bm.free()
    for f in me.polygons: f.use_smooth=True
    try: me.set_sharp_from_angle(angle=math.radians(50))
    except Exception: pass
    return link(me,'arm',m,par=par)
def cupmesh(r,m,kind):
    h=r*.30
    if kind=='open': pr=[(r*.94,-h,1),(r*.99,-h*.9,0),(r,-h*.2),(r*.97,h*.12),(r*.90,h*.22),(r*.80,h*.14),(r*.66,h*.02),(r*.46,-h*.04),(r*.44,h*.06),(r*.38,h*.06),(r*.36,-h*.3,2),(.001,-h*.4,2)]
    elif kind=='flat': pr=[(r*.94,-h,1),(r*.99,-h*.9,0),(r,-h*.2),(r*.97,h*.12),(r*.90,h*.22),(r*.80,h*.13),(r*.5,-h*.02),(.001,-h*.08)]
    else: pr=[(r*.94,-h,1),(r*.99,-h*.9,0),(r,-h*.3),(r*.96,h*.05),(r*.84,h*.38),(r*.62,h*.62),(r*.34,h*.76),(.001,h*.82)]
    return lathe(pr,m,72,[m,pad,hole],30)
moving=[]
def tag(i):      # whose part an object is (for the light in the plugin)
    for o in C.sc.objects:
        if 'who' not in o: o['who']=i; o.pass_index=i
def pivot(x,ry,rz,lift,dist):
    e=bpy.data.objects.new('p',None); C.sc.collection.objects.link(e); e.location=(x,ry,rz); moving.append((e,math.atan2(lift,abs(dist))*(1 if dist<0 else -1))); return e
def key(x,r,y,top,ry,rz,m,kind='flat',arm='french',lift=None,rr=.03,tilt=0,ax=None,tone=True,body=silver):
    """one key: cup over its tone hole, an arm to the hinge at (ry,rz); lift = how far it stands open"""
    lift=r*.44 if lift is None else lift; ax=x if ax is None else ax; e=pivot(x,ry,rz,lift,y-ry); h=r*.30; dy,dz=y-ry,top-rz
    if tone: link(lathe([(r*.90,-r*.9),(r*.90,-h*.2),(r*.93,0),(r*.88,h*.05),(r*.80,-h*.05),(.001,-r*.5)],body,64,[body]),'tone',None,(x,y,top-h*.9))
    link(cupmesh(r,m,kind),'cup',None,(0,dy,dz),par=e)
    w=max(.05,r*.42); link(lathe([(rr*1.02,0),(rr*1.5,.004),(rr*1.5,w-.004),(rr*1.02,w)],m,28),'hub',None,(ax-x-w/2,0,0),(0,math.radians(90),0),par=e)
    if arm=='french': bar((ax-x,0,rr*.5),(0,dy-math.copysign(r*.12,dy)*-1,dz+h*.62),r*.42,r*.10,r*.22,m,e,.02)
    elif arm=='y':
        for k in (-1,1): bar((ax-x+k*w*.3,0,rr*.4),(k*r*.45,dy+math.copysign(r*.62,-dy),dz+h*.25),r*.22,r*.14,r*.18,m,e,.015)
    else: bar((ax-x,0,rr*.4),(0,dy+math.copysign(r*.8,-dy),dz+h*.1),r*.40,r*.30,r*.18,m,e,.01)
    return e
def hinge(xs,y,z,r,m,foot,floor=0):
    """the axle in its hinge tubes, posts between"""
    for a,b in zip(xs,xs[1:]):
        rod(a+.02,b-.02,y,z,r*.8,steel); q=a+.05; e=b-.05
        while q<e:
            w=min(e-q,random.uniform(.25,.7)); 
            if e-q-w<.12: w=e-q
            link(lathe([(r*.7,0),(r,.006),(r,w-.012),(r*.7,w-.006)],m,24),'ht',None,(q,y,z),(0,math.radians(90),0)); q+=w
    for x in xs: post(x,y,floor,z-floor,r*1.15,m); 
def note(n,x,a,b): KEYS.setdefault(n,[]).append((x,a,b))
# ---------------------------------------------------------------- the flutes
FL=[('s',-2.05,.60),('t',-1.70,.5),('t',-1.44,.5),('c',-1.10,1),('c',-.68,1),('o',-.24,1.02),('o',.20,1.02),('c',.60,.96),('o',1.02,1.04),('o',1.44,1.04),('o',1.86,1.04),('c',2.94,1.06),('c',3.40,1.06),('c',3.86,1.06)]
def flute(name,v,R,kx,x0,m,mk,lipm=None,head=True,cr=.80,keys=FL,rings=(-3.05,2.42),end=4.55,bend=False):
    z=R+.02; y=v2y(v,z); X=lambda u:x0+u*kx
    a=X(-6.72) if head and not bend else -8.6; b=X(end)
    tube([(a,R*.98),(b-.02,R*.98),(b-.02,R*1.08),(b,R*1.10),(b+.03,R*1.08),(b+.03,R*.9),(b-.3,R*.86,1)],y,z,m,128,[m,hole])
    if head and not bend:
        tube([(a-.10,.001),(a-.10,R*.55),(a-.085,R*.75),(a-.05,R*.9),(a,R*1.02),(a+.06,R*1.06),(a+.10,R*1.02),(a+.11,R*.96)],y,z,mk,96)
    if head:
        if bend:      # the head joint comes back over the tube, as on every bass flute
            hz=z+R*2.9; hy=y+R*.55; bx=-6.05; e0=-2.9
            cu=bpy.data.curves.new('U','CURVE'); cu.dimensions='3D'; cu.bevel_depth=R*.96; cu.bevel_resolution=16; sp=cu.splines.new('POLY'); pts=[(bx-.0,y,z)]+[(bx-math.sin(t/24*math.pi)*R*1.55,y+(hy-y)*(1-math.cos(t/24*math.pi))/2,z+(hz-z)*(1-math.cos(t/24*math.pi))/2) for t in range(25)]+[(bx+.01,hy,hz)]; sp.points.add(len(pts)-1)
            for p,q in zip(sp.points,pts): p.co=(*q,1)
            sp.use_smooth=True; cu.materials.append(m); o=bpy.data.objects.new('U',cu); C.sc.collection.objects.link(o)
            tube([(bx,R*.96),(e0,R*.96),(e0,R*1.05),(e0+.04,R*1.07),(e0+.08,R*.95),(e0+.12,R*.5),(e0+.125,.001)],hy,hz,m,128); ring(bx,y,z,R*.97,.16,mk,R*.09); ring(bx,hy,hz,R*.97,.16,mk,R*.09); ex=-4.35; ey,ez=hy,hz
        else: ex=X(-5.72); ey,ez=y,z
        lp=lathe([(.001,.0)]+[(math.sin(t/14*math.pi/2),1-math.cos(t/14*math.pi/2)) for t in range(1,15)],lipm or mk,96)      # the lip plate, a shield bent round the tube
        bm=bmesh.new(); N=48; M=20; G=[]; L=R*2.0; wy=1.12
        for i in range(M+1):
            r=i/M; G.append([bm.verts.new((ex+L*r*sg(math.cos(t*2*math.pi/N),.72),*(lambda th:(ey+math.sin(th)*rad*-1,ez+math.cos(th)*rad))(r*sg(math.sin(t*2*math.pi/N),.80)*wy) ) if (rad:=R*(1.24-.20*r*r)) else None) for t in range(N)])
        for p,q in zip(G,G[1:]):
            for t in range(N):
                try: bm.faces.new((p[t],p[(t+1)%N],q[(t+1)%N],q[t]))
                except ValueError: pass
        bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-5); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('lip'); bm.to_mesh(me); bm.free(); o=link(me,'lip',lipm or mk,smooth=True); so=o.modifiers.new('s','SOLIDIFY'); so.thickness=R*.10; so.offset=1
        hm=lathe([(R*.46,-.02),(R*.47,.012),(R*.42,.020),(R*.36,.006),(R*.33,-.05),(.001,-.055)],None,64,[lipm or mk]*1+[hole]); 
        for p in hm.polygons:
            if p.center.xy.length<R*.35: p.material_index=1
        o=link(hm,'emb',None,(ex,ey-.02*R,ez+R*1.335)); o.scale=(1.30,1,1)
    for u in rings:
        xx=X(u)
        if -7.4<xx<7.4: ring(xx,y,z,R*1.0,R*1.5 if u==rings[0] else R*.95,mk,R*.12); ring(xx+R*.9,y,z,R,.05,mk,R*.09)
    top=z+R*1.13; ry=y+R*1.02; rz=z+R*1.02; hr=max(.022,R*.125); cup=R*cr
    ks=[(k,X(u),q) for k,u,q in keys if -7.6<X(u)<7.6]; xs=[ks[0][1]-cup*1.35]; last=xs[0]
    for (k,x,q),(k2,x2,q2) in zip(ks,ks[1:]):
        if x2-x>cup*2.7 or (k=='c' and k2=='o') or (k=='o' and k2=='c'): xs.append((x+x2)/2)
    xs.append(min(ks[-1][1]+cup*1.35,X(end)-.12))
    xs=[x for i,x in enumerate(xs) if i==0 or x-xs[i-1]>.2]
    box((xs[0]+xs[-1])/2,ry-R*.10,z+R*.56,xs[-1]-xs[0]+.2,R*.34,R*.10,mk,R*.04,(math.radians(-48),0,0)); hinge(xs,ry,rz,hr,mk,0,z+R*.5)
    for i,(k,x,q) in enumerate(ks):
        if k=='t':      # the trill keys: small cups, long levers to the right
            yy=y+R*.34; e=key(x,cup*.50,yy,top-R*.02,ry,rz,mk,'dome','plain',lift=cup*.20,rr=hr,body=m)
        elif k=='s': key(x,cup*.62,y,top,ry,rz,mk,'dome','french',rr=hr,body=m)
        else:
            e=key(x,cup*q,y,top,ry,rz,mk,'open' if k=='o' and R<.24 else 'flat','french' if k=='o' else 'y' if R>.24 else 'french',rr=hr,body=m)
            if R>.24 and k=='o': link(lathe([(cup*.24,0),(cup*.26,cup*.05),(cup*.22,cup*.08),(.001,cup*.05)],pearl,40),'pe',None,(0,y-ry,top-rz+cup*.10),par=e)
        prev=ks[i-1][1] if i else x-1; nxt=ks[i+1][1] if i+1<len(ks) else x+1; note(name,x,(prev+x)/2 if i else x-.5,(x+nxt)/2 if i+1<len(ks) else x+.6)
    # the little levers in front: G sharp, and the foot's touches with their rollers
    fy=y-R*1.0; fz=z+R*.82
    for u,l in ((.62,.52),(2.98,.46)):
        x=X(u)
        if not -7<x<6.6 or R>.40: continue
        e=pivot(x,fy,fz,.03,.3); q=Vector((l*kx*.75,-R*.24,R*.04)); bar((0,.0,0),q,R*.22,R*.30,R*.16,mk,e,.012); post(x,fy,z+R*.3,fz-z-R*.3,hr,mk)
        o=link(lathe([(.001,-R*.10),(R*.26,-R*.09),(R*.31,-R*.02),(R*.29,R*.07),(R*.20,R*.11),(.001,R*.12)],mk,48),'sp',None,q,(0,0,-.15),par=e); o.scale=(2.1,1,1)
    if R<.40:
        x=X(3.45)
        for k in (0,1): q=R*.13; l=.36*kx+.1; link(lathe([(.001,0),(q*.6,.004),(q,q*.5),(q,l-q*.5),(q*.6,l-.004),(.001,l)],mk,32),'ro',None,(x-.02,y-R*(1.16+.30*k),z+R*(.60-.12*k)),(0,math.radians(90),0))
flute('FLUTE',2.44,.150,1.0,.0,silver,keyS,lipm=gold); tag(1)
flute('ALTO',1.92,.192,1.035,.17,rose,keyG); tag(2)
flute('BASS',1.25,.232,1.18,.20,silver,keyS,lipm=gold,bend=True,rings=(-9,2.42),end=4.85); tag(3)
flute('CALTO',.55,.268,1.78,-1.45,satin,keyG,head=False,rings=(-3.05,2.42),end=9); tag(4)
flute('CONTRA',-.26,.335,2.18,-2.60,silver,keyS,head=False,rings=(-9,3.3),end=9,cr=.84); tag(5)
# ---------------------------------------------------------------- the reeds
def reed(x,y,z,L,k=1.0,up=0):
    """a double reed: scraped cane, thread, cork"""
    bm=bmesh.new(); R=[]; n=28
    for i in range(17):
        t=i/16; w=(.060-.028*t**.8)*k*(1 if t>.02 else .98); h=(.006+.026*t**1.1)*k; R.append([bm.verts.new((x+L*.42*t,y+w*math.cos(a/n*2*math.pi),z+h*math.sin(a/n*2*math.pi))) for a in range(n)])
    for a,b in zip(R,R[1:]):
        for i in range(n): bm.faces.new((a[i],a[(i+1)%n],b[(i+1)%n],b[i]))
    bm.faces.new(R[0]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); me=bpy.data.meshes.new('reed'); bm.to_mesh(me); bm.free(); link(me,'reed',cane,smooth=True)
    tube([(x+L*.42+i*.0085*k,.034*k+(.004 if i%2 else 0)*k) for i in range(int(L*.24/(.0085*k)))],y,z,thread,32)
    tube([(x+L*.64,.030*k),(x+L*.70,.034*k),(x+L*.70,.050*k),(x+L*.72,.056*k),(x+L*1.0,.062*k),(x+L*1.0,.02)],y,z,cork,40)
def small(name,x,r,y,top,ry,rz,mk,kind='flat',lift=None,hr=.022,arm='french',ax=None,body=gren): key(x,r,y,top,ry,rz,mk,kind,arm,r*.42 if lift is None else lift,hr,ax=ax,body=body)
def lever(x0,y0,z0,x1,y1,z1,w,mk,axis,lift=.03):      # a long lever that ends in a spatula
    e=pivot((x0+x1)/2,axis[0],axis[1],lift,-.25); q=Vector(((x0+x1)/2,axis[0],axis[1])); a=Vector((x0,y0,z0))-q; b=Vector((x1,y1,z1))-q; bar(a,b,w*.6,w*.75,.034,mk,e,.012); m2=lathe([(.001,-.018),(w*.85,-.014),(w*.95,.004),(w*.85,.018),(.001,.024)],mk,32); o=link(m2,'sp',None,b,par=e); o.scale=(1.7,1,1); return e
def oboe(name,v,k,x0,x1,mk,cor=False):
    Rm=.158*k; z=.24*k+.02; y=v2y(v,z); L=x1-x0; X=lambda t:x0+L*t; r0,r1=.105*k,.175*k; rad=lambda t:r0+(r1-r0)*t
    if cor: bell=[(X(.86),rad(.86)),(X(.875),r1*1.02),(X(.90),r1*1.35),(X(.925),r1*1.62),(X(.95),r1*1.66),(X(.975),r1*1.42),(X(.99),r1*1.12),(X(1.0),r1*1.06),(X(1.0),r1*.80),(X(.985),r1*.6)]
    else: bell=[(X(.86),rad(.86)),(X(.87),r1*1.06),(X(.90),r1*1.12),(X(.94),r1*1.28),(X(.97),r1*1.52),(X(.99),r1*1.80),(X(1.0),r1*1.90),(X(1.003),r1*1.84),(X(.995),r1*1.5),(X(.95),r1*1.0)]
    top=[(X(0),.05*k),(X(0),r0*1.25),(X(.004),r0*1.38),(X(.03),r0*1.42),(X(.045),r0*1.25),(X(.06),r0*1.02)]
    tube(top+[(X(t),rad(t)) for t in (.10,.2,.3,.42)]+[(X(.43),rad(.43)*1.12),(X(.455),rad(.45)*1.14),(X(.465),rad(.46)*1.02)]+[(X(t),rad(t)) for t in (.55,.65,.75,.82)]+bell,y,z,gren,128)
    for t,q in ((.003,1.36*r0/rad(0)),(.0425,1.27*r0/rad(.04)),(.43,1.10),(.458,1.10),(.845,1.02),(.868,1.10)): ring(X(t),y,z,rad(t)*q,.045*k,mk,.014*k)
    if cor: ring(X(.995),y,z,r1*1.07,.05,mk,.02)
    else: ring(X(.995),y,z,r1*1.82,.05,mk,.02)
    if cor:      # the bocal: a bent silver tube
        cu=bpy.data.curves.new('B','CURVE'); cu.dimensions='3D'; cu.bevel_depth=.046; cu.bevel_resolution=10; sp=cu.splines.new('BEZIER'); P=[(X(0)-.02,y,z),(X(0)-.42,y+.02,z+.02),(X(0)-.85,y+.16,z+.04)]; sp.bezier_points.add(2)
        for bp,q in zip(sp.bezier_points,P): bp.co=q; bp.handle_left_type=bp.handle_right_type='AUTO'
        cu.materials.append(mk); C.sc.collection.objects.link(bpy.data.objects.new('B',cu)); tube([(X(0)-.05,.03),(X(0)-.05,.075),(X(0)+.02,.08),(X(0)+.02,.03)],y,z,cork,40)
        reed(X(0)-1.52,y+.175,z+.05,.72,1.15)
    else: reed(X(0)-.86,y,z,.90,1.1)
    # keywork: a row over the middle, one behind, one in front, two axles
    tp=lambda t:z+rad(t)*1.18; by=y+Rm*1.30; bz=z+Rm*.95; fy=y-Rm*1.35; fz=z+Rm*.75; hr=.019*k
    hinge([X(t) for t in (.085,.17,.27,.415)],by,bz,hr,mk,0,z+.02); hinge([X(t) for t in (.475,.60,.72,.835)],by,bz,hr,mk,0,z+.02); hinge([X(t) for t in (.11,.24,.40)],fy,fz,hr,mk,0,z-.02); hinge([X(t) for t in (.48,.63,.80)],fy,fz,hr,mk,0,z-.02)
    rod(X(.10),X(.40),by+.055*k,bz-.05*k,hr*.7,mk); rod(X(.48),X(.83),by+.055*k,bz-.05*k,hr*.7,mk)
    M=[(.115,.055,'dome'),(.155,.05,'dome'),(.20,.085,'open'),(.245,.07,'flat'),(.285,.092,'open'),(.33,.07,'flat'),(.375,.092,'open'),(.50,.095,'open'),(.545,.072,'flat'),(.585,.098,'open'),(.635,.078,'flat'),(.675,.10,'open'),(.735,.108,'flat'),(.79,.112,'flat')]
    for i,(t,r,kd) in enumerate(M):
        small(name,X(t),r*k,y,tp(t),by,bz,mk,kd,hr=hr); a=(M[i-1][0]+t)/2 if i else t-.05; b=(M[i+1][0]+t)/2 if i+1<len(M) else t+.07; note(name,X(t),X(a),X(b))
    for t,r in ((.135,.045),(.225,.05),(.31,.05),(.35,.05),(.525,.055),(.61,.055),(.70,.062),(.765,.07)): small(name,X(t),r*k,y-rad(t)*.72,z+rad(t)*.98,fy,fz,mk,'dome',arm='plain',hr=hr)
    for a,b,q in ((.16,.255,0),(.27,.345,.03),(.49,.575,0),(.645,.72,.02),(.66,.75,.06)): lever(X(a),fy,fz+.02,X(b),fy-(.075+q)*k,fz+.01,.036*k,mk,(fy,fz))
    for a,b in ((.36,.41),(.06,.115)): lever(X(b),by,bz+.02,X(a),by+.08*k,bz+.03,.034*k,mk,(by,bz))
oboe('OBOE',-.98,1.0,-5.75,4.35,keyS); tag(6)
oboe('COR',-1.56,1.10,-5.15,6.55,keyS,True); tag(7)
def bassoon(v,mk):
    n='BASSOON'; R=.235; z=R+.03; y=v2y(v,z); y2=y+.47; z2=z+.03; R2=.175      # long joint and bell in front, wing joint behind
    tube([(-8,R*1.05),(-5.30,R*1.05),(-5.28,R*1.0),(-5.2,R*.93),(2.0,R*.96),(2.9,R*1.0),(2.92,R*1.16),(3.0,R*1.2),(3.3,R*1.2),(3.4,R*1.08),(4.4,R*1.0),(5.2,R*1.12),(5.65,R*1.28)],y,z,maple,128)
    tube([(5.62,R*1.24),(5.64,R*1.40),(5.70,R*1.46),(5.92,R*1.46),(5.98,R*1.38),(5.98,R*1.05),(5.7,R*.9)],y,z,ivory,128); tube([(5.979,R*1.02),(5.99,.001)],y,z,hole,64)
    for x,q in ((-5.30,1.06),(2.94,1.17),(3.36,1.13)): ring(x,y,z,R*q,.09,mk,.03)
    tube([(-8,R2*1.35),(-5.32,R2*1.35),(-5.28,R2*1.1),(-4.9,R2*1.05),(-3.2,R2*1.25),(-1.8,R2*1.30),(.2,R2*1.12),(1.55,R2*1.0),(1.60,R2*1.18),(1.85,R2*1.2),(1.87,R2*.7),(1.88,.001)],y2,z2,maple,112); ring(-5.30,y2,z2,R2*1.36,.09,mk,.03); ring(1.84,y2,z2,R2*1.17,.07,mk,.025)
    # the bocal swings out of the wing joint towards the bell
    cu=bpy.data.curves.new('B','CURVE'); cu.dimensions='3D'; cu.bevel_depth=.040; cu.bevel_resolution=10; sp=cu.splines.new('BEZIER'); P=[(1.85,y2,z2+.02),(2.7,y2+.02,z2+.14),(3.9,y2+.02,z2+.20),(4.9,y2-.02,z2+.18)]; sp.bezier_points.add(3)
    for i,(bp,q) in enumerate(zip(sp.bezier_points,P)): bp.co=q; bp.handle_left_type=bp.handle_right_type='AUTO'; bp.radius=1.25-.2*i
    cu.materials.append(mk); C.sc.collection.objects.link(bpy.data.objects.new('B',cu)); tube([(1.80,.05),(1.80,.085),(2.0,.082),(2.0,.04)],y2,z2+.02,cork,40)
    o=len(C.sc.objects); reed(0,0,0,.95,1.5)
    for ob in list(C.sc.objects)[o:]: ob.rotation_euler=((0,0,math.pi) if ob.name.startswith('reed') else (0,math.radians(90),math.pi)); ob.location=(5.80,y2-.025,z2+.18)
    top=z+R*1.10; by=y-R*1.12; bz=z+R*.72; hr=.026
    hinge([-7.4,-6.1,-4.6,-3.1,-1.6,-.1,1.4,2.7],by,bz,hr,mk,0,z+.02); hinge([-7.3,-5.6,-4.4,-3.0,-1.5,.2,1.4],y2+R2*1.45,z2+R2*.9,hr*.85,mk,0,z2+.02)
    M=[(-6.55,.20,'flat',0),(-5.72,.17,'flat',0),(-4.72,.165,'dome',0),(-3.95,.215,'flat',0),(-2.92,.15,'dome',0),(-2.15,.215,'flat',0),(-1.15,.16,'dome',0),(-.35,.205,'flat',0),(.72,.21,'flat',0),(1.72,.20,'dome',0),(4.35,.0,'',0)]; M=M[:-1]
    for i,(x,r,kd,_) in enumerate(M): key(x,r,y,top,by,bz,mk,kd,'y' if r>.19 else 'french',r*.36,hr,body=maple,ax=x+(.10 if i%2 else -.08)); a=(M[i-1][0]+x)/2 if i else x-.7; b=(M[i+1][0]+x)/2 if i+1<len(M) else x+.7; note(n,x,a,b)
    t2=z2+R2*1.36
    for x,r,kd in ((-6.7,.12,'flat'),(-6.15,.09,'dome'),(-4.15,.10,'open'),(-3.55,.105,'open'),(-2.6,.095,'dome'),(-1.9,.105,'open'),(-.8,.085,'dome'),(-.2,.075,'dome'),(.55,.08,'dome'),(1.05,.07,'dome')): key(x,r,y2,t2 if x>-4.5 else t2+.03,y2+R2*1.45,z2+R2*.9,mk,kd,'french',r*.36,hr*.85,body=maple)
    for a,b,q in ((-5.0,-4.1,.0),(-4.4,-3.45,.05),(-3.3,-2.45,0),(-1.7,-.8,.03),(0,.9,0)): lever(a,by,bz+.02,b,by-.09-q,bz,.052,mk,(by,bz))
bassoon(-2.45,keyS); tag(8)
# ---------------------------------------------------------------- the case
velvet=mat('velvet',(.006,.040,.038),.95,0,.35,260,sheen=.5,rvar=.03); velvet.node_tree.nodes['Principled BSDF'].inputs['Sheen Tint'].default_value=(.05,.42,.40,1); velvet.node_tree.nodes['Principled BSDF'].inputs['Specular IOR Level'].default_value=.1
me=bpy.data.meshes.new('v'); bm=bmesh.new(); bmesh.ops.create_grid(bm,x_segments=220,y_segments=110,size=1)
for v in bm.verts:
    x,y=v.co.x*9,v.co.y*5; v.co=Vector((x,y,-.02+.030*math.sin(x*1.3+y*.7)*math.sin(y*1.9-x*.4)+.012*math.sin(x*4.1)*math.sin(y*3.7+x)))
bm.to_mesh(me); bm.free(); link(me,'velvet',velvet,smooth=True)
tag(0)
# ---------------------------------------------------------------- the dandelion clock
fluff=mat('fluff',(.88,.85,.78),.6,0,rvar=0,emit=(1,.90,.72),es=.05); seedm=mat('seedm',(.23,.12,.045),.7,0,.3,60); stalk=mat('stalk',(.20,.20,.06),.5,0,.1,30,rvar=.1)
def seedmesh(seed,k=1.0,hairs=34):
    """a seed with its stem and parachute, pointing along +z from the seed's lower end"""
    rn=random.Random(seed); cu=bpy.data.curves.new('sd','CURVE'); cu.dimensions='3D'; cu.bevel_depth=1; cu.bevel_resolution=1; cu.use_fill_caps=True
    def st(p,r):
        sp=cu.splines.new('POLY'); sp.points.add(len(p)-1)
        for a,q,w in zip(sp.points,p,r): a.co=(q[0]*k,q[1]*k,q[2]*k,1); a.radius=w*k
    st([(0,0,0),(0,0,.02),(0,0,.06),(0,0,.09),(0,0,.105)],[.002,.0085,.011,.007,.003]); st([(0,0,.10),(.004,0,.22),(0,0,.34)],[.0024,.0018,.0022])
    for h in range(hairs):
        a=(h+rn.uniform(-.3,.3))/hairs*2*math.pi; el=rn.uniform(.12,.62); L=rn.uniform(.150,.185); p=[(L*t*math.cos(a)*math.cos(el*(.6+.4*t)),L*t*math.sin(a)*math.cos(el*(.6+.4*t)),.34+L*t*math.sin(el*(.6+.4*t))) for t in (0,.35,.7,1)]; st(p,[.0014,.0012,.0010,.0006])
    cu.materials.append(fluff); return cu
def dandelion(c,k):
    c=Vector(c); link(lathe([(.001,-.07*k)]+[(.085*k*math.sin(t/12*math.pi),-.075*k*math.cos(t/12*math.pi)) for t in range(1,12)]+[(.001,.075*k)],seedm,32),'core',None,c,smooth=True)
    S=[seedmesh(i,k) for i in range(5)]; n=150; g=math.pi*(3-math.sqrt(5)); rn=random.Random(9)
    for i in range(n):
        z=1-2*(i+.5)/n; r=math.sqrt(1-z*z); d=Vector((r*math.cos(g*i),r*math.sin(g*i),z))
        if d.dot(Vector((.75,.35,.1)).normalized())>.80 and rn.random()<.75: continue      # some have already flown
        d=(d+Vector([rn.uniform(-.05,.05) for _ in range(3)])).normalized(); o=link(S[i%5],'seed',None,c+d*.075*k); o.rotation_euler=d.to_track_quat('Z','Y').to_euler()
    cu=bpy.data.curves.new('st','CURVE'); cu.dimensions='3D'; cu.bevel_depth=.034*k; cu.bevel_resolution=8; sp=cu.splines.new('BEZIER'); P=[c+Vector((0,-.05,-.03)),c+Vector((.18,-.75,-.45)),c+Vector((.62,-1.55,-.72)),c+Vector((1.8,-2.3,-.70))]; sp.bezier_points.add(3)
    for bp,q in zip(sp.bezier_points,P): bp.co=q; bp.handle_left_type=bp.handle_right_type='AUTO'
    cu.materials.append(stalk); C.sc.collection.objects.link(bpy.data.objects.new('st',cu))
if what!='seeds':
    zz=.98; dandelion((5.92,v2y(1.93,zz),zz),1.55)
    for i,(x,v,a) in enumerate(((4.98,2.62,.7),(6.55,.98,2.2))): o=link(seedmesh(20+i,1.25),'loose',None,(x,v2y(v,.05),.06)); o.rotation_euler=(math.radians(82),0,a)
tag(9)
# ---------------------------------------------------------------- light and camera
def scene():
    world((.30,.38,.42),.11); L=[]
    # what the cups and the tubes' crests mirror: one big window, brighter on its left, fading out
    g=area((-3.2,6.6,13.2),(0,0,0),7.5,3.4,330,(1,.95,.88)); area((5.0,5.2,13.6),(0,0,0),6.5,1.5,95,(.86,.94,1)); area((-6.5,5,7),(-2,.5,0),6,1.1,560,(1,.93,.84)); area((-1.5,11.5,8.2),(-.5,0,0),11,3.6,560,(1,.94,.86)); area((0,9.5,4.2),(0,0,0),15,.8,260,(1,.86,.68)); area((0,-8,6),(0,0,0),15,1.0,130,(.62,.86,1)); area((8.5,2.5,5),(3,0,0),1.2,5,200,(.80,.93,1)); area((-9,-2,3),(-3,-1,0),1,5,190,(1,.82,.60)); area((0,0,11),(0,0,0),13,.45,70,(1,.97,.92)); area((-1.5,-2.6,12.5),(-1,-2.3,0),6.5,1.5,85,(1,.95,.88)); area((6.8,6.2,3.0),(5.9,1.6,.9),2.0,.8,90,(1,.92,.78))
def cam(w,h):
    c=bpy.data.cameras.new('c'); c.type='ORTHO'; c.ortho_scale=w; o=bpy.data.objects.new('c',c); C.sc.collection.objects.link(o); C.sc.camera=o; return o
C.sc.view_settings.exposure=.25; r=C.sc.render
if what=='map':
    json.dump({'keys':KEYS},open(f'{out}/keys.json','w')); print({k:len(v) for k,v in KEYS.items()}); sys.exit()
if what=='seeds':      # the flying ones: 12 attitudes, on nothing
    for o in list(C.sc.objects): bpy.data.objects.remove(o)
    scene(); c=cam(.80,.80); c.location=(0,0,20); r.film_transparent=True; r.image_settings.color_mode='RGBA'; r.resolution_x=r.resolution_y=160; r.resolution_percentage=100
    for i in range(12):
        o=link(seedmesh(i,1.35,38),'f',None); a=i/12*2*math.pi; q=(math.radians(25+110*((i*5)%12)/12),math.radians(18*math.sin(a*2)),a); o.rotation_euler=q; from mathutils import Euler; o.location=Euler(q).to_matrix()@Vector((0,0,-.32)); go(f'{out}/seed{i:02d}.png',spp); bpy.data.objects.remove(o)
    sys.exit()
if what=='hero':      # the mixer's portraits (380 x 140 units): each instrument alone on the velvet, a real lens, soft behind
    SHOT={'deep':(5,(.55,v2y(-.06,.72),.66),(-3.4,-6.6,5.8),60,.45,(0,0)),'alto':(2,(1.05,v2y(2.0,.2),.24),(2.0,-3.7,3.2),62,.22,(0,0)),'solo':(1,(-5.55,v2y(2.53,.2),.24),(-1.4,-2.7,2.3),58,.18,(0,0)),
        'bass':(3,(-5.0,v2y(1.78,.3),.34),(-1.9,-4.2,3.6),58,.26,(0,0)),'calto':(4,(-.9,v2y(.75,.4),.44),(2.4,-5.0,4.4),60,.32,(0,0)),
        'oboe':(6,(-3.0,v2y(-.62,.24),.24),(-1.7,-3.0,2.6),66,.22,(0,0)),'cor':(7,(4.75,v2y(-1.03,.28),.30),(1.9,-3.7,3.1),58,.24,(0,0)),'bassoon':(8,(-2.6,v2y(-1.6,.3),.38),(-2.2,-4.9,4.2),58,.32,(0,0))}
    for e,a in moving: e.rotation_euler.x=-a*(.5+.5*math.sin(e.location.x*7.3))
    scene(); area((0,6,3.2),(0,0,.3),16,2.2,300,(1,.93,.82)); area((0,-7,3.5),(0,0,.3),16,1.4,150,(.80,.92,1)); base=[(o,o.pass_index) for o in C.sc.objects]
    for n in (sys.argv[5:] or SHOT):
        t,q,d,f,ap,sh=SHOT[n]
        for o,i in base: o.hide_render=o.type!='LIGHT' and i not in(0,t)
        c=bpy.data.cameras.new('h'); c.lens=f; c.dof.use_dof=True; c.dof.focus_distance=Vector(d).length; c.dof.aperture_fstop=.28/ap; c.shift_x,c.shift_y=sh; o=bpy.data.objects.new('h',c); C.sc.collection.objects.link(o); C.sc.camera=o; o.location=Vector(q)+Vector(d); o.rotation_euler=(-Vector(d)).to_track_quat('-Z','Y').to_euler()
        r.resolution_x=1140; r.resolution_y=420; r.resolution_percentage=pct; go(f'{out}/hero_{n}.png',spp)
    sys.exit()
part={'open':1,'half':.5,'closed':0,'ids':1}[what]
for e,a in moving: e.rotation_euler.x=-a*part
scene(); c=cam(W,H); c.location=Vector((0,-CE,SE))*20; c.rotation_euler=(math.radians(90)-EL,0,0); r.resolution_x=2800; r.resolution_y=1152; r.resolution_percentage=pct
if what=='ids':
    m=bpy.data.materials.new('ids'); m.use_nodes=True; nt=m.node_tree; nt.nodes.clear(); q=nt.nodes.new('ShaderNodeOutputMaterial'); e=nt.nodes.new('ShaderNodeEmission'); o=nt.nodes.new('ShaderNodeObjectInfo'); k=nt.nodes.new('ShaderNodeMath'); k.operation='MULTIPLY'; k.inputs[1].default_value=.1
    nt.links.new(o.outputs['Object Index'],k.inputs[0]); nt.links.new(k.outputs[0],e.inputs['Color']); nt.links.new(e.outputs[0],q.inputs[0]); C.sc.view_layers[0].material_override=m; C.sc.view_settings.view_transform='Raw'; C.sc.view_settings.look='None'; C.sc.view_settings.exposure=0; C.sc.cycles.use_denoising=False; C.sc.render.filter_size=.01; C.sc.cycles.max_bounces=0; spp=1; r.resolution_percentage=50
if len(sys.argv)>5: x,y,w,h=map(float,sys.argv[5:9]); r.use_border=True; r.use_crop_to_border=True; r.border_min_x=x/1400; r.border_max_x=(x+w)/1400; r.border_min_y=1-(y+h)/576; r.border_max_y=1-y/576
go(f'{out}/{sys.argv[9] if len(sys.argv)>9 else "winds_"+what}.png',spp)
