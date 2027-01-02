# SPDX-License-Identifier: GPL-3.0-or-later
# Original authored geometry study of the common octopus, Cais de Âmbar.
# Blender 4.3; run: blender -b -t 6 -P estudo_polvo.py -- /absolute/output
# No dependencies, network, external models or images.
import bpy, math, random, sys, os, json
from mathutils import Vector
from mathutils.noise import noise_vector
from math import sin, cos, pi, sqrt
out = os.path.abspath(sys.argv[sys.argv.index("--")+1] if "--" in sys.argv else "./saida")
os.makedirs(out, exist_ok=True)
random.seed(48)
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
A = bpy.data.collections.new("POLVO - estudo 01"); bpy.context.scene.collection.children.link(A)
S = bpy.data.collections.new("ESTUDIO - iluminação e câmeras"); bpy.context.scene.collection.children.link(S)
def move(o,c):
    for x in list(o.users_collection): x.objects.unlink(o)
    c.objects.link(o)
def mat(name,c,rough=.46,metal=0,vertex=False,coat=0):
    m=bpy.data.materials.new(name); m.use_nodes=True; m.diffuse_color=(*c,1)
    p=m.node_tree.nodes.get("Principled BSDF")
    p.inputs["Base Color"].default_value=(*c,1); p.inputs["Roughness"].default_value=rough
    p.inputs["Metallic"].default_value=metal; p.inputs["Coat Weight"].default_value=coat
    if vertex:
        v=m.node_tree.nodes.new("ShaderNodeVertexColor"); v.layer_name="Pigmento"
        m.node_tree.links.new(v.outputs["Color"],p.inputs["Base Color"])
    return m
skin=mat("01 Pele coral - pigmento de vértice",(.16,.045,.028),.50,vertex=True,coat=.12)
shell=mat("02 Calcita - marfim nacarado",(.42,.34,.22),.32,.25,True,.20)
cup=mat("03 Ventosas - lábio pálido",(.37,.17,.10),.5,vertex=True,coat=.09)
dark=mat("04 Cavidade / fenda",(.055,.012,.009),.5)
eye=mat("05 Íris âmbar",(.94,.43,.025),.22,.1,True,.4)
pupil=mat("06 Pupila oval",(.006,.003,.002),.18,0)
rust=mat("07 Sulcos cinza-corais",(.11,.029,.018),.53)
def mesh(name,vs,fs,m,col=None):
    d=bpy.data.meshes.new(name); d.from_pydata(vs,[],fs); d.update()
    o=bpy.data.objects.new(name,d); A.objects.link(o)
    if m: d.materials.append(m)
    if col:
        ca=d.color_attributes.new(name="Pigmento",type="FLOAT_COLOR",domain="POINT")
        for i,v in enumerate(vs): ca.data[i].color=(*col(i,Vector(v)),1)
    for p in d.polygons:p.use_smooth=True
    return o
def nr(v,s): return noise_vector(Vector(v)*s)[0]
def clamp(x):return max(0,min(1,x))
def mix(a,b,t):return tuple(x+(y-x)*clamp(t) for x,y in zip(a,b))
def ringmesh(rings):
    vs=[tuple(v) for r in rings for v in r]; n=len(rings[0]); f=[]
    for j in range(len(rings)-1):
        for k in range(n):
            a=j*n+k;b=j*n+(k+1)%n;f.append((a,b,b+n,a+n))
    f.append(tuple(reversed(range(n))));f.append(tuple((len(rings)-1)*n+k for k in range(n)))
    return vs,f
def select(o):
    bpy.ops.object.select_all(action="DESELECT");o.select_set(True);bpy.context.view_layer.objects.active=o
def normals(o):
    select(o); bpy.ops.object.mode_set(mode="EDIT");bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False);bpy.ops.object.mode_set(mode="OBJECT")
def pigment(_,v):
    # Spatial mottling, chromatophore-like colour breakup; all deterministic.
    m=.48 + .53*nr(v,8.1)+.27*nr(v,24.0)
    h=clamp((v.z-.02)*.55)
    base=mix((.039,.007,.005),(.30,.062,.029),m)
    return mix(base,(.19,.040,.024),.13*h)
# Mantle: authored non-spherical, uneven successive sections, an anterior head lobe.
rings=[]
for i in range(41):
    t=i/40; ph=pi*t
    z=.29+1.17*t
    rad=max(.012,sin(ph)**.65)
    ry=.46*rad*(.84+.25*t); rx=.43*rad*(1.08-.17*t)
    r=[]
    for j in range(72):
        a=2*pi*j/72; wob=1+.045*sin(a*3+2*t)+.022*sin(7*a-5*t)
        v=Vector((rx*cos(a)*wob,ry*sin(a)*wob+.13*t,z))
        v+=Vector((cos(a),sin(a),.12))*nr(v,13)*.012*rad
        r.append(v)
    rings.append(r)
vs,fs=ringmesh(rings)
body=mesh("Manto orgânico",vs,fs,skin)
# Eight asymmetric tentacle paths; triple curved centers and taper, each starts inside mantle.
# coordinate convention front=-Y; Y/Z for upright shell/eyes.
paths=[
 [(.13,-.13,.52),(.45,-.30,.46),(.82,-.58,.20),(1.08,-.82,.105),(1.00,-1.14,.125),(.83,-1.29,.20)],
 [(-.12,-.16,.51),(-.39,-.51,.43),(-.52,-.92,.16),(-.59,-1.18,.08),(-.32,-1.40,.08),(-.24,-1.29,.25)],
 [(.22,-.02,.51),(.60,-.10,.47),(1.01,-.06,.31),(1.24,.14,.105),(1.44,.30,.13),(1.58,.23,.30)],
 [(-.20,-.02,.49),(-.60,-.17,.44),(-.95,-.28,.16),(-1.24,-.07,.08),(-1.40,.04,.14),(-1.33,.20,.24)],
 [(.18,.14,.49),(.47,.63,.40),(.84,.90,.18),(1.10,1.02,.07),(1.20,.82,.12),(1.12,.73,.24)],
 [(-.14,.14,.50),(-.48,.57,.42),(-.65,.96,.14),(-.60,1.26,.075),(-.85,1.38,.15),(-1.02,1.29,.28)],
 [(.02,.21,.49),(.16,.58,.36),(.20,1.02,.14),(.12,1.28,.08),(.32,1.53,.09),(.48,1.52,.20)],
 [(-.03,-.08,.56),(.04,-.43,.60),(.26,-.72,.69),(.36,-.95,.58),(.21,-1.05,.39),(.09,-.91,.33)]
]
def sample(path,t):
    p=[Vector(q) for q in path];f=min((len(p)-1)*t,len(p)-1-1e-7);i=int(f);u=f-i
    p0,p1,p2,p3=p[max(0,i-1)],p[i],p[i+1],p[min(len(p)-1,i+2)]
    return .5*((2*p1)+(-p0+p2)*u+(2*p0-5*p1+4*p2-p3)*u*u+(-p0+3*p1-3*p2+p3)*u*u*u)
def frame(path,t):
    center=sample(path,t)
    tang=(sample(path,min(1,t+.005))-sample(path,max(0,t-.005))).normalized()
    side=tang.cross(Vector((0,0,1))).normalized()
    top=side.cross(tang).normalized()
    radius=(.205*(1-t)**.82+.007)*(1+.07*sin(5*pi*t))
    return center,tang,side,top,radius
parts=[body]
for idx,path in enumerate(paths):
    rr=[]
    for i in range(67):
        t=i/66; pos,axis,side,top,r=frame(path,t); ring=[]
        for j in range(32):
            a=2*pi*j/32
            v=pos+r*(cos(a)*side+sin(a)*top*.83)*(1+.06*sin(4*a+idx+8*t))
            v+=.004*nr(v,21)*side*(1-t)
            ring.append(v)
        rr.append(ring)
    vs,fs=ringmesh(rr);o=mesh("Tentáculo %02d"%(idx+1),vs,fs,skin);parts.append(o)
# Voxel union is a continuous editable skin mesh, not separate displayed primitives.
bpy.ops.object.select_all(action="DESELECT")
for p in parts:p.select_set(True)
bpy.context.view_layer.objects.active=body;bpy.ops.object.join()
body.data.remesh_voxel_size=.018
bpy.ops.object.voxel_remesh()
smooth=body.modifiers.new("Suavização de união","SMOOTH");smooth.factor=.32;smooth.iterations=3
bpy.ops.object.modifier_apply(modifier=smooth.name)
# Slightly varied organic surface via position; vertex pigment for GLB export.
ca=body.data.color_attributes.new(name="Pigmento",type="FLOAT_COLOR",domain="POINT")
for i,v in enumerate(body.data.vertices):
    v.co += v.normal*(.003*nr(v.co,35)+.002*nr(v.co,83))
    ca.data[i].color=(*pigment(i,v.co),1)
for p in body.data.polygons:p.use_smooth=True
normals(body);body.name="01 Manto e oito tentáculos - união contínua"
# Ventosas: hollow organic lipped cup surfaces, double rows, variable twist. All original profile mesh, one combined.
vs=[];fs=[];colors=[]
def appendcup(center,axis,tang,r,phase):
    axis=axis.normalized()
    u=(tang-axis*tang.dot(axis)).normalized();v=axis.cross(u).normalized()
    # radial/height profile; interior concavity, wide pale lip, outward attachment
    profile=[(.40,-.20),(.78,-.12),(1.02,.18),(1.03,.37),(.80,.51),(.56,.34),(.32,.16),(.09,.08)]
    offset=len(vs);N=18
    for rr,hh in profile:
        for j in range(N):
            a=j*2*pi/N
            p=center+r*(rr*(cos(a)*u+sin(a)*v)*(1+.06*sin(3*a+phase))+hh*axis)
            vs.append(tuple(p)); colors.append(mix((.08,.012,.009),(.42,.19,.105),rr**.95))
    for k in range(len(profile)-1):
        for j in range(N):
            a=offset+k*N+j;b=offset+k*N+(j+1)%N
            fs.append((a,b,b+N,a+N))
    fs.append(tuple(offset+j for j in reversed(range(N))))
    fs.append(tuple(offset+(len(profile)-1)*N+j for j in range(N)))
count=0
for k,path in enumerate(paths):
    for row in [-1,1]:
        for i in range(12):
            t=.17+i*.063 + (.017 if row==1 else 0)
            c,axis,side,top,r=frame(path,t)
            # outward/upper-facing along curling arms make anatomy legible in game.
            a=row*.57 + (k%3-1)*.20 + .38*sin(pi*t*1.15)
            n=(side*sin(a)+top*cos(a)).normalized()
            c += r*(side*sin(a)+top*.83*cos(a))*.98
            appendcup(c,n,axis,r*(.46-.035*(i%3)),k+i*.17)
            count+=1
cups=mesh("02 Ventosas em duas fileiras",vs,fs,cup,lambda i,v:colors[i]);normals(cups)
# Calcified plates: actual double-surface shell geometry with curling margins and layered growth lines.
# Each patch placed as fan whose base hugs back mantle/shoulders. No ambient shell prop.
def plate(name,center,axis,span,depth,phase):
    C=Vector(center);n=Vector(axis).normalized()
    u=n.cross(Vector((0,0,1))).normalized()
    if u.length<.1:u=Vector((1,0,0))
    v=n.cross(u).normalized()
    rows,cols=31,43
    points=[];colors=[];faces=[]
    for layer in [0,1]:
        for i in range(rows):
            t=i/(rows-1)
            for j in range(cols):
                a=(j/(cols-1)*2-1)
                fan=(.20+.80*sin(t*pi*.66))*(1+.12*sin(phase+5*a+4*t))
                ridge=.008*sin(9*pi*t+1.5*a)+.004*cos(8*a+3*t)
                thick=.032+.014*sin(pi*t)
                # asymmetric waviness, fan crown + edge roll
                p=C + u*(a*span*fan*.6) + v*((t-.45)*span*(1+.08*sin(4*a+phase))) + n*(depth*(sin(pi*t)*(.95-.35*a*a)+.19*t)+ridge*(.3+.7*t) + .034*sin(6*a+phase)*t**5-thick*layer)
                points.append(tuple(p))
                band=.49+.25*sin(8*pi*t+1.8*a)+.31*nr(p,15)
                c=mix((.15,.09,.065),(.57,.42,.26),band)
                c=mix(c,(.25,.32,.36),.40*clamp(.5+.5*cos(8*a+6*t+phase)))
                edge=clamp((t-.88)*9)
                c=mix(c,(.75,.52,.28),edge*.50)
                if layer:c=mix(c,(.19,.16,.12),.57)
                colors.append(c)
    N=rows*cols
    for layer in [0,1]:
        for i in range(rows-1):
            for j in range(cols-1):
                q=layer*N+i*cols+j
                f=(q,q+1,q+1+cols,q+cols)
                faces.append(f if not layer else f[::-1])
    boundary=list(range(cols))+[i*cols+cols-1 for i in range(1,rows)]+[(rows-1)*cols+j for j in range(cols-2,-1,-1)]+[i*cols for i in range(rows-2,0,-1)]
    for a,b in zip(boundary,boundary[1:]+boundary[:1]):faces.append((a,b,b+N,a+N))
    o=mesh(name,points,faces,shell,lambda i,v:colors[i]);normals(o);return o
for i,(c,n,s,d) in enumerate([
  ((-.32,.03,.81),(-1,-.22,.62),.64,.13),
  ((-.34,.13,.96),(-1,.12,.62),.59,.12),
  ((-.28,.25,1.10),(-.8,.45,.75),.53,.11),
  ((.34,.03,.81),(1,-.22,.62),.70,.14),
  ((.36,.15,.96),(1,.12,.58),.61,.13),
  ((.29,.26,1.10),(.8,.40,.70),.51,.11),
  ((0,.40,.87),(0,1,.55),.73,.16),
  ((0,.43,1.02),(0,1,.63),.63,.13),
  ((0,.39,1.17),(0,.72,1),.60,.12),
  ((.04,.21,1.34),(.2,.50,1),.40,.07),
]):plate("03 Placa calcificada %02d"%(i+1),c,n,s,d,i*.83)
# Slanted amber eyes inset in soft raised lids. Custom lens mesh and dark perimeter.
def eye_shape(name,c,n,rx,ry,depth,m,mottle=None):
    c=Vector(c);n=Vector(n).normalized()
    u=n.cross(Vector((0,0,1))).normalized();v=n.cross(u).normalized()
    rr=[]
    for i in range(17):
        a=pi*i/16;r=max(.001,sin(a))
        rr.append([c+u*(rx*cos(j*2*pi/48)*r)+v*(ry*sin(j*2*pi/48)*r)+n*(depth*cos(a)) for j in range(48)])
    vs,fs=ringmesh(rr);o=mesh(name,vs,fs,m,mottle);normals(o);return o
for i,sign in enumerate([-1,1]):
    n=Vector((sign*.46,-.89,.13)).normalized()
    c=Vector((sign*.238,-.255,1.033))
    eye_shape("04 Pálpebra %d"%i,c,n,.151,.080,.050,skin,pigment)
    eye_shape("05 Fenda %d"%i,c+n*.038,n,.140,.052,.017,dark)
    eye_shape("06 Íris %d"%i,c+n*.047,n,.130,.039,.013,eye,lambda j,v:mix((.38,.09,.005),(.95,.54,.045),.55+.45*sin(j*.21)))
    eye_shape("07 Pupila %d"%i,c+n*.061,n,.022,.037,.007,pupil)
# Smart unwrap all real mesh parts. Procedural vertex pigment is exportable, UV for later painting.
for o in list(A.objects):
    select(o)
    bpy.ops.object.mode_set(mode="EDIT");bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(70),island_margin=.008)
    bpy.ops.object.mode_set(mode="OBJECT")
# Coordinate origin stays at ground/center; vertices in meters, no applied arbitrary scale.
root=bpy.data.objects.new("POLVO_COMUM_ESTUDO",None);A.objects.link(root)
for o in list(A.objects):
    if o != root:o.parent=root
root["escopo"]="Estudo autoral; aparência/rig/produção não aprovados"
root["eixos"]="Z cima, -Y frente, origem no chão, metros"
root["ventosas"]=count
# export asset excluding floor, lights, cameras; keep editability in .blend
bpy.ops.object.select_all(action="DESELECT")
for o in A.objects:o.select_set(True)
bpy.ops.export_scene.gltf(filepath=os.path.join(out,"polvo_estudo.glb"),export_format="GLB",use_selection=True,export_yup=True,export_animations=False,export_materials='EXPORT')
stats={"objects":sum(o.type=="MESH" for o in A.objects),"vertices":sum(len(o.data.vertices) for o in A.objects if o.type=="MESH"),"triangles":sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in A.objects if o.type=="MESH"),"ventosas":count,"meters_bbox": [round(max((o.matrix_world@v.co)[ax] for o in A.objects if o.type=="MESH" for v in o.data.vertices)-min((o.matrix_world@v.co)[ax] for o in A.objects if o.type=="MESH" for v in o.data.vertices),3) for ax in range(3)]}
# Asset presentation. Stage floor only; no dependencies or assets from other tasks.
floor=mat("Estúdio - pedra petróleo",(.012,.024,.031),.77,.07)
bpy.ops.mesh.primitive_plane_add(size=200, location=(0,0,-.025))
o=bpy.context.object;o.name="Estúdio - piso";move(o,S);o.data.materials.append(floor)
def point(o,p):o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
def light(name,pos,power,color,size,target=(0,0,.5)):
    d=bpy.data.lights.new(name,'AREA');d.energy=power;d.color=color;d.shape='DISK';d.size=size
    o=bpy.data.objects.new(name,d);S.objects.link(o);o.location=pos;point(o,target)
light("Key quente",(-3,-4,5),490,(1,.80,.62),3.4)
light("Fill ciano",(4,-1,3.5),280,(.35,.76,1),3.3)
light("Rim âmbar",(0,3,4),620,(1,.54,.21),2.8)
sc=bpy.context.scene
sc.unit_settings.system='METRIC';sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=96
sc.cycles.use_denoising=False  # build cloud 4.3.2 sem OpenImageDenoise
sc.world.color=(.065,.065,.065)
sc.render.resolution_x=800;sc.render.resolution_y=690;sc.render.resolution_percentage=100
sc.view_settings.view_transform='AgX'
def camera(name,pos,target,ortho):
    d=bpy.data.cameras.new(name);d.type='ORTHO';d.ortho_scale=ortho
    o=bpy.data.objects.new(name,d);S.objects.link(o);o.location=pos;point(o,target);return o
high=camera("Vista elevada",(-4,-6,7),(0,0,.23),4.5)
close=camera("Vista próxima",(-3.6,-5,2.6),(0,0,.65),4.05)
sc.camera=high
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(out,"polvo_estudo.blend"))
for cam,name in [(high,"elevada"),(close,"proxima")]:
    sc.camera=cam;sc.render.filepath=os.path.join(out,name+".png");bpy.ops.render.render(write_still=True)
with open(os.path.join(out,"stats.json"),"w") as f:json.dump(stats,f,indent=2)
print("ESTUDO_VALIDACAO",stats)
