"""Run blender -b -t 6 -P tools/tower_asset.py after export_tower."""
import bpy, math, sys
from pathlib import Path
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
materials=[]
for name,color,metal,rough,light in [
    ('Solar glass',(.055,.15,.235),.78,.125,0),
    ('Satin aluminium',(.76,.80,.85),.32,.23,0),
    ('Opaque backpan',(.047,.105,.15),.62,.21,0),
    ('Mullion',(.036,.054,.072),.58,.26,0),
    ('Office',(.36,.34,.25),.56,.19,.48),
    ('Roof',(.12,.16,.19),.1,.65,0)]:
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    p=mat.node_tree.nodes.get('Principled BSDF').inputs
    p['Base Color'].default_value=(*color,1)
    p['Metallic'].default_value=metal
    p['Roughness'].default_value=rough
    p['Emission Color'].default_value=(1,.76,.5,1)
    p['Emission Strength'].default_value=light
    materials.append(mat)
def create(source, label):
    vs=[]; faces=[]; ids=[]
    for ln in (root/'build'/source).read_text().splitlines():
        if ln.startswith('v '): vs.append(tuple(map(float,ln.split()[1:])))
        elif ln.startswith('usemtl '): ids.append(int(ln.split(' m')[1]))
        elif ln.startswith('f '): faces.append(tuple(int(v)-1 for v in ln.split()[1:]))
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(vs,[],faces)
    mesh.update()
    assert not mesh.validate() and len(faces)==len(ids)
    for m in materials: mesh.materials.append(m)
    uv=mesh.uv_layers.new()
    for poly,ix in zip(mesh.polygons,ids):
        poly.material_index=ix
        for li,coord in zip(poly.loop_indices,((0,0),(1,0),(1,1),(0,1))):
            uv.data[li].uv=coord
    # Smooth the warped glazing within a wall, but keep the four corners sharp.
    normals=[]
    import math
    for polygon in mesh.polygons:
        polygon.use_smooth=True
        for vi in polygon.vertices:
            x,y,z=vs[vi]
            normal=polygon.normal.copy()
            if 10<=z<=226 and polygon.center.z>10 and polygon.center.z<226:
                k=math.radians(-156)/216
                a=k*(z-10)
                cs=math.cos(a); sn=math.sin(a)
                local=Vector((polygon.center.x,polygon.center.y))
                mid=k*(polygon.center.z-10)
                side=round((math.atan2(local.y,local.x)-mid)/(math.pi/2))*(math.pi/2)
                nx,ny=math.cos(a+side),math.sin(a+side)
                normal=Vector((nx,ny,k*(nx*y-ny*x))).normalized()
            normals.append(normal)
    mesh.normals_split_custom_set_from_vertices(normals)
    obj=bpy.data.objects.new(label,mesh)
    scene.collection.objects.link(obj)
    bpy.context.view_layer.update()
    assert abs(obj.dimensions.z-246)<.001
    bpy.ops.export_scene.gltf(filepath=str(root/'build'/(label+'.glb')),export_format='GLB')
    return obj
low=create('low.obj','Evolution_LOD1')
bpy.data.objects.remove(low,do_unlink=True)
tower=create('tower.obj','Evolution_LOD0')
world=scene.world=bpy.data.worlds.new('Lighting')
world.use_nodes=True
tree=world.node_tree
env=tree.nodes.new('ShaderNodeTexEnvironment')
env.image=bpy.data.images.load(bpy.utils.system_resource('DATAFILES',path='studiolights/world/city.exr') or '/usr/share/blender/datafiles/studiolights/world/city.exr')
tree.links.new(env.outputs[0],tree.nodes['Background'].inputs[0])
tree.nodes['Background'].inputs[1].default_value=1.3
scene.render.engine='CYCLES'
scene.cycles.samples=10
scene.cycles.use_denoising=False
scene.render.film_transparent=True
scene.use_nodes=True
nodes=scene.node_tree.nodes
nodes.clear()
over=nodes.new('CompositorNodeAlphaOver')
over.inputs[1].default_value=(.067,.105,.155,1)
scene.node_tree.links.new(nodes.new('CompositorNodeRLayers').outputs[0],over.inputs[2])
scene.node_tree.links.new(over.outputs[0],nodes.new('CompositorNodeComposite').inputs[0])
scene.view_settings.view_transform='AgX'
scene.view_settings.look='AgX - Medium High Contrast'
scene.view_settings.exposure=.42
bpy.ops.object.camera_add()
cam=scene.camera=bpy.context.object
cam.data.type='ORTHO'
cam.data.clip_end=1600
def render(xyz,target,scale,w,h,file):
    cam.location=xyz
    cam.rotation_euler=(Vector(target)-cam.location).to_track_quat('-Z','Y').to_euler()
    cam.data.ortho_scale=scale
    scene.render.resolution_x=w
    scene.render.resolution_y=h
    scene.render.resolution_percentage=100
    scene.render.filepath=str(root/'build'/(file+'.png'))
    bpy.ops.render.render(write_still=True)
render((108,-350,180),(0,0,122),265,610,1400,'tower')
render((-110,-160,366),(0,0,214),104,900,700,'crown')
render((-110,-160,114),(0,0,103),58,900,700,'glass')
