import bpy,math
from pathlib import Path
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
vs=[];ns=[];ms=[]
for ln in open('build/car.txt'):
    vals=list(map(float,ln.split()))
    vs.append(vals[:3]);ns.append(vals[3:6]);ms.append(int(vals[6]))
mesh=bpy.data.meshes.new('Fleet')
mesh.from_pydata(vs,[],[(i,i+1,i+2) for i in range(0,len(vs),3)])
mesh.update()
def make(col,metal,rough):
    mat=bpy.data.materials.new('finish')
    mat.use_nodes=True
    p=mat.node_tree.nodes.get('Principled BSDF').inputs
    p['Base Color'].default_value=(*( (k/255)**2.2 for k in bytes.fromhex(col) ),1)
    p['Metallic'].default_value=metal
    p['Roughness'].default_value=rough
    return mat
for i,c in enumerate('e7edf7 172334 194ca8 121722 d5deef 222630 9ea5b2 691820 a91722 f74947 eff7ff df9316 df9316 cd0e18 164bfe ffffff 161722 ffd484'.split()):
    mesh.materials.append(make(c,.83 if i in (4,6) else .26 if i not in (1,5) else 0,.64 if i==5 else .35 if i==1 else .27))
mesh.materials[1].node_tree.nodes.get('Principled BSDF').inputs['Specular IOR Level'].default_value=.06
for f in mesh.polygons:
    f.material_index=ms[3*f.index]
    f.use_smooth=True
    if f.normal.dot(Vector(ns[f.index*3]))<0:f.flip()
mesh.update()
mesh.normals_split_custom_set_from_vertices(ns)
obj=bpy.data.objects.new('Fleet',mesh)
sc.collection.objects.link(obj)
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.004))
bpy.context.object.data.materials.append(make('3c4656',.1,.58))
sc.world=bpy.data.worlds.new('Studio');sc.world.use_nodes=True
t=sc.world.node_tree
env=t.nodes.new('ShaderNodeTexEnvironment')
env.image=bpy.data.images.load(bpy.utils.system_resource('DATAFILES',path='studiolights/world/studio.exr') or '/usr/share/blender/datafiles/studiolights/world/studio.exr')
t.links.new(env.outputs[0],t.nodes['Background'].inputs[0])
t.nodes['Background'].inputs[1].default_value=.56
for xyz,power in [((-3,-4,6),620),((2,6,6),670),((6,0,9),540)]:
    bpy.ops.object.light_add(type='AREA',location=xyz)
    ob=bpy.context.object;ob.data.energy=power;ob.data.size=5;ob.rotation_euler=(Vector((0,1,0))-ob.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(-8,-8,5.15))
cam=sc.camera=bpy.context.object
cam.rotation_euler=(Vector((0,1.58,.78))-cam.location).to_track_quat('-Z','Y').to_euler()
cam.data.type='ORTHO';cam.data.ortho_scale=8.65
sc.render.engine='CYCLES';sc.cycles.samples=20;sc.cycles.use_denoising=False;sc.cycles.max_bounces=3
sc.render.resolution_x=1440;sc.render.resolution_y=904;sc.render.resolution_percentage=100
sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast'
sc.render.filepath=str(Path('build/fleet.png').resolve())
bpy.ops.render.render(write_still=True)
