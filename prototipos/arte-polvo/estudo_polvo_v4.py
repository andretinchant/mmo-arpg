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
skin=mat("01 Pele coral - pigmento de vértice",(.09,.025,.014),.62,vertex=True,coat=.035)
shell=mat("02 Calcita - marfim nacarado",(.30,.23,.17),.40,.20,True,.13)
cup=mat("03 Ventosas - lábio pálido",(.27,.10,.055),.60,vertex=True,coat=.03)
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
    # Two scales of mottling, mineral-stained dark creases and warmer ridges.
    broad=.5+.62*nr(v,5.1)
    grain=.5+.60*nr(v,29.0)+.23*nr(v,73.0)
    riv=abs(sin(7.0*math.atan2(v.y,v.x)+10*v.z+2*nr(v,8)))
    base=mix((.019,.0045,.003),(.13,.028,.013),broad)
    base=mix(base,(.22,.062,.028),.43*clamp(grain)*riv)
    if grain<.27:base=mix(base,(.010,.003,.002),.40)
    return base
# Profile tapers upward and leans rearward: no spherical mantle.
def mantle_point(t,a):
    ph=pi*t;z=.20+1.60*t
    rad=max(.009,sin(ph)**.68)*(1.25-.56*t)
    rx=.48*rad;ry=.52*rad
    center=Vector((-.035+.145*t*t,.02+.35*t*t,z))
    da=lambda q: math.atan2(sin(a-q),cos(a-q))
    socket=0;brow=0
    for q in [-1.06,-2.08]:
        socket += math.exp(-((da(q)/.23)**2+((t-.43)/.072)**2))
        brow += math.exp(-((da(q)/.28)**2+((t-(.51+.035*sin(da(q)*5)))/.043)**2))
    groove=.021*sin(8*a+2.6*t)*(sin(pi*t)**2) + .012*sin(17*a-6*t)*rad
    sculpt=groove-.107*socket+.062*brow
    v=center+Vector((rx*cos(a),ry*sin(a),0))
    v+=Vector((cos(a),sin(a),.12))*sculpt
    v+=Vector((cos(a),sin(a),.12))*nr(v,20)*.013*rad
    return v
rings=[[mantle_point(i/60,2*pi*j/96) for j in range(96)] for i in range(61)]
vs,fs=ringmesh(rings)
body=mesh("Manto orgânico",vs,fs,skin)
# Eight asymmetric tentacle paths; triple curved centers and taper, each starts inside mantle.
# coordinate convention front=-Y; Y/Z for upright shell/eyes.
paths=[
 [(.17,-.15,.43),(.42,-.40,.36),(.72,-.73,.22),(.90,-1.04,.14),(1.15,-1.20,.13),(1.18,-1.04,.35)],
 [(-.14,-.12,.45),(-.37,-.48,.38),(-.56,-.87,.21),(-.70,-1.20,.16),(-.49,-1.45,.12),(-.28,-1.32,.31)],
 [(.20,.01,.43),(.64,-.08,.35),(1.02,-.06,.23),(1.31,.15,.14),(1.52,.29,.30),(1.46,.15,.72)],
 [(-.20,.02,.43),(-.62,-.14,.35),(-1.0,-.25,.22),(-1.25,-.13,.14),(-1.48,.07,.31),(-1.43,.19,.68)],
 [(.17,.20,.43),(.48,.65,.35),(.87,.90,.20),(1.12,.99,.13),(1.28,.84,.13),(1.11,.74,.29)],
 [(-.15,.19,.42),(-.49,.58,.33),(-.66,.96,.22),(-.66,1.26,.14),(-.84,1.42,.14),(-1.01,1.33,.31)],
 [(.02,.24,.43),(.17,.56,.32),(.20,.95,.20),(.12,1.30,.12),(.30,1.51,.14),(.49,1.51,.30)],
 [(-.02,-.18,.44),(.02,-.50,.46),(.07,-.82,.28),(.03,-1.12,.17),(.09,-1.27,.24),(.30,-1.14,.40)]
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
    radius=(.245*(1-t)**.79+.007)*(1+.045*sin(5*pi*t))
    return center,tang,side,top,radius
parts=[body]
for idx,path in enumerate(paths):
    rr=[]
    for i in range(67):
        t=i/66; pos,axis,side,top,r=frame(path,t); ring=[]
        for j in range(32):
            a=2*pi*j/32
            v=pos+r*(cos(a)*side+sin(a)*top*.96)*(1+.065*sin(6*a+idx*.7+6*t)*(.7+.3*sin(pi*t)))
            v+=.009*nr(v,23)*side*(1-t)
            ring.append(v)
        rr.append(ring)
    vs,fs=ringmesh(rr);o=mesh("Tentáculo %02d"%(idx+1),vs,fs,skin);parts.append(o)
# Voxel union is a continuous editable skin mesh, not separate displayed primitives.
bpy.ops.object.select_all(action="DESELECT")
for p in parts:p.select_set(True)
bpy.context.view_layer.objects.active=body;bpy.ops.object.join()
body.data.remesh_voxel_size=.016
bpy.ops.object.voxel_remesh()
smooth=body.modifiers.new("Suavização de união","SMOOTH");smooth.factor=.32;smooth.iterations=3
bpy.ops.object.modifier_apply(modifier=smooth.name)
# Slightly varied organic surface via position; vertex pigment for GLB export.
ca=body.data.color_attributes.new(name="Pigmento",type="FLOAT_COLOR",domain="POINT")
original_normals=[v.normal.copy() for v in body.data.vertices]
for i,v in enumerate(body.data.vertices):
    v.co += original_normals[i]*(.0045*nr(v.co,35)+.003*nr(v.co,83))
    ca.data[i].color=(*pigment(i,v.co),1)
for p in body.data.polygons:p.use_smooth=True
print("CORPO",len(body.data.vertices),flush=True)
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
            vs.append(tuple(p)); colors.append(mix((.037,.006,.003),(.29,.106,.051),rr**.95))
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
            t=.18+i*.061 + (.015 if row==1 else 0)
            c,axis,side,top,r=frame(path,t)
            # Ventral -top at root; arms twist their ventral surface outward as they curl.
            # Only the raised two tips rotate beyond 90 degrees; no flat dorsal rows.
            direction = -1 if k in (0,2,4,6) else 1
            twist = direction*(.15 + (1.90 if k in (2,3) else .87)*t**1.7)
            a=pi+row*.47+twist
            n=(side*sin(a)+top*cos(a)).normalized()
            c += r*(side*sin(a)+top*.96*cos(a))*.91
            # avoid piercing ground; reduce cup size on very low ventral segments.
            appendcup(c,n,axis,r*(.40-.027*(i%3)),k+i*.17)
            count+=1
cups=mesh("02 Ventosas em duas fileiras",vs,fs,cup,lambda i,v:colors[i]);normals(cups)
# Calcified growth generated on the actual curved mantle surface.
# Fan profiles cling to ellipsoidal anatomy, varied accretion and radial growth ridges.
def plate(name,a0,t0,wa,ht,phase):
    rows,cols=31,43;points=[];colors=[];faces=[]
    for layer in [0,1]:
        for i in range(rows):
            q=i/(rows-1)
            for j in range(cols):
                u=j/(cols-1)*2-1
                fan=(.18+.82*sin(q*pi*.62))*(1+.07*sin(phase+5*u+4*q))
                a=a0+wa*u*fan
                t=t0+ht*(q-.43)+.017*sin(5*u+phase)*q**4
                v=mantle_point(clamp(t),a)
                n=Vector((cos(a),sin(a),.25+(.5 if t>.7 else 0))).normalized()
                ridge=(.005+.007*q)*sin(10*pi*u+3*q+phase*.3)+.004*sin(14*pi*q+2*u)
                relief=.012+.055*sin(pi*q)*(.8-.3*u*u)+.035*q**7
                v+=n*(relief+ridge-(.025 if layer else 0))
                points.append(tuple(v))
                band=.45+.16*sin(13*pi*q+1.8*u)+.18*cos(16*u)+.28*nr(v,22)
                c=mix((.065,.048,.044),(.43,.33,.22),band)
                c=mix(c,(.18,.25,.29),.43*clamp(.5+.5*cos(8*u+6*q+phase)))
                if q>.91: c=mix(c,(.54,.39,.21),clamp((q-.91)*12)*.73)
                if layer:c=mix(c,(.083,.048,.029),.75)
                colors.append(c)
    N=rows*cols
    for layer in [0,1]:
        for i in range(rows-1):
            for j in range(cols-1):
                q=layer*N+i*cols+j;f=(q,q+1,q+1+cols,q+cols)
                faces.append(f if not layer else f[::-1])
    boundary=list(range(cols))+[i*cols+cols-1 for i in range(1,rows)]+[(rows-1)*cols+j for j in range(cols-2,-1,-1)]+[i*cols for i in range(rows-2,0,-1)]
    for a,b in zip(boundary,boundary[1:]+boundary[:1]):faces.append((a,b,b+N,a+N))
    o=mesh(name,points,faces,shell,lambda i,v:colors[i]);normals(o);return o
# Asymmetric distribution concentrated to right/back, no complete artificial collar.
for i,(a,t,wa,ht) in enumerate([
 (.10,.44,.39,.28),(.25,.62,.45,.28),(.53,.76,.36,.25),
 (1.05,.49,.54,.27),(1.15,.68,.48,.25),(1.54,.82,.37,.18),
 (2.08,.48,.43,.27),(2.36,.63,.34,.24),(2.77,.72,.34,.20),
 (.67,.90,.24,.12)
]):plate("03 Placa calcificada %02d"%(i+1),a,t,wa,ht,i*.83)
# Slanted amber eyes inset in soft raised lids. Custom lens mesh and dark perimeter.
def eye_shape(name,c,n,rx,ry,depth,m,mottle=None):
    c=Vector(c);n=Vector(n).normalized()
    u=n.cross(Vector((0,0,1))).normalized();v=n.cross(u).normalized()
    rr=[]
    for i in range(17):
        a=pi*i/16;r=max(.001,sin(a))
        rr.append([c+u*(rx*cos(j*2*pi/48)*r)+v*(ry*sin(j*2*pi/48)*r)+n*(depth*cos(a)) for j in range(48)])
    vs,fs=ringmesh(rr);o=mesh(name,vs,fs,m,mottle);normals(o);return o
for i,a in enumerate([-2.08,-1.06]):
    n=Vector((cos(a),sin(a),-.04)).normalized()
    c=mantle_point(.43,a)
    # Lens fits actual sculpted socket, soft lid remains part of mantle via recessed geometry.
    eye_shape("04 Pálpebra %d"%i,c+n*.004,n,.115,.063,.036,skin,pigment)
    eye_shape("05 Fenda %d"%i,c+n*.028,n,.104,.048,.014,dark)
    eye_shape("06 Íris %d"%i,c+n*.037,n,.083,.028,.012,eye,lambda j,v:mix((.29,.046,.002),(.87,.43,.016),.48+.43*sin(j*.21)))
    eye_shape("07 Pupila %d"%i,c+n*.047,n,.018,.026,.006,pupil)
# Smart unwrap all real mesh parts.
print("UV START",flush=True) # Procedural vertex pigment is exportable, UV for later painting.
for o in list(A.objects):
    select(o)
    bpy.ops.object.mode_set(mode="EDIT");bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=math.radians(70),island_margin=.008)
    bpy.ops.object.mode_set(mode="OBJECT")
print("UV OK",flush=True)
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
sc.unit_settings.system='METRIC';sc.render.engine='CYCLES';sc.cycles.device='CPU';sc.cycles.samples=48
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
# Actual runtime camera still unknown: small-screen approximation labeled separately.
game=camera("Escala de jogo - aproximação",(-8,-12,14),(0,0,.1),15.5)
for cam,name in [(high,"elevada"),(close,"proxima"),(game,"jogo")]:
    sc.camera=cam;sc.render.filepath=os.path.join(out,name+".png");bpy.ops.render.render(write_still=True)
# Clay neutral, no colour/material camouflage. Studio still shares camera and light.
clay=mat("Clay neutro",(.24,.24,.24),.73,0)
for o in A.objects:
    if o.type=="MESH":
        for k in range(len(o.data.materials)):o.data.materials[k]=clay
sc.camera=close;sc.render.filepath=os.path.join(out,"clay.png");bpy.ops.render.render(write_still=True)
with open(os.path.join(out,"stats.json"),"w") as f:json.dump(stats,f,indent=2)
print("ESTUDO_VALIDACAO",stats)
