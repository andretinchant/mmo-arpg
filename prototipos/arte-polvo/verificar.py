# SPDX-License-Identifier: GPL-3.0-or-later
"""Independent technical inspection, not UE or artistic acceptance."""
import bpy, bmesh, math, os, sys
from mathutils import Vector
p=os.path.abspath(sys.argv[sys.argv.index("--")+1])
bpy.ops.wm.open_mainfile(filepath=os.path.join(p,"polvo_estudo.blend"))
A=bpy.data.collections["POLVO - estudo 01"]
root=bpy.data.objects["POLVO_COMUM_ESTUDO"]
meshes=[x for x in A.objects if x.type=="MESH"]
assert len(meshes)==20 and root["ventosas"]==192
for o in meshes:
    assert o.parent == root and len(o.data.uv_layers)>0
    assert all(math.isfinite(q) for v in o.data.vertices for q in v.co)
    assert not o.data.copy().validate(verbose=False)
skin=bpy.data.objects["01 Manto e oito tentáculos - união contínua"]
bm=bmesh.new(); bm.from_mesh(skin.data)
assert all(e.is_manifold for e in bm.edges)
unvisited=set(bm.verts); components=0
while unvisited:
    components+=1; stack=[unvisited.pop()]
    while stack:
        for e in stack.pop().link_edges:
            for v in e.verts:
                if v in unvisited:unvisited.remove(v);stack.append(v)
assert components==1, f"manto com {components} componentes"
bm.free()
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
bpy.ops.import_scene.gltf(filepath=os.path.join(p,"polvo_estudo.glb"))
imported=[o for o in bpy.context.scene.objects if o.type=="MESH"]
assert len(imported)==20
assert all(len(o.data.uv_layers)>0 and len(o.data.materials)>0 for o in imported)
assert sum(bool(o.data.color_attributes) for o in imported)>=16
bounds=[(min((o.matrix_world @ v.co)[axis] for o in imported for v in o.data.vertices),max((o.matrix_world @ v.co)[axis] for o in imported for v in o.data.vertices)) for axis in range(3)]
assert bounds[2][0]>-.1 and bounds[2][1]>1.3
assert 2.8<bounds[0][1]-bounds[0][0]<3.3
assert 2.8<bounds[1][1]-bounds[1][0]<3.3
print("OK: blend mesh 20; corpo manifold, componente único; UV/material/cores; reimport GLB 20 meshes; bounds:",bounds)
