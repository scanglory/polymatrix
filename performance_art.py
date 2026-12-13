"""Orthographic key tops, fader and wheel for the playable panel."""
from pathlib import Path
from math import radians, sin, cos
import bpy
from mathutils import Vector

bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine='CYCLES'
scene.render.film_transparent=True
scene.render.resolution_percentage=100
scene.cycles.samples=32
scene.cycles.use_denoising=True
scene.world=bpy.data.worlds.new('Softbox')
scene.world.color=(.22,.23,.25)
scene.view_settings.look='AgX - Medium High Contrast'
out=Path('build').resolve()
out.mkdir(exist_ok=True)
def finish(name,colour,rough):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    shader=m.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Base Color'].default_value=(*colour,1)
    shader.inputs['Roughness'].default_value=rough
    shader.inputs['Coat Weight'].default_value=.045
    return m

ivory=finish('Warm ABS',(.85,.82,.75),.37)
ebony=finish('Black ABS',(.009,.010,.013),.34)
rubber=finish('Elastomer',(.028,.03,.034),.42)
white=finish('Inlaid acrylic',(.95,.94,.9),.27)
def part(x,y,z,w,h,d,r,m,tilt=0):
    bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z))
    obj=bpy.context.object
    obj.dimensions=(w,h,d)
    bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
    obj.rotation_euler.x=tilt
    obj.data.materials.append(m)
    bevel=obj.modifiers.new('Mould radius','BEVEL')
    bevel.width=r
    bevel.segments=6
    obj.modifiers.new('Normals','WEIGHTED_NORMAL')

for pos,power,w,h,c in [((-74,50,112),16500,35,82,(1,.95,.87)),
                         ((55,30,85),9500,9,74,(.84,.9,1)),
                         ((-75,-165,36),1800,14,115,(1,.97,.91))]:
    bpy.ops.object.light_add(type='AREA',location=pos)
    lamp=bpy.context.object
    lamp.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    lamp.data.shape='RECTANGLE'
    lamp.data.size=w
    lamp.data.size_y=h
    lamp.data.energy=power*14
    lamp.data.color=c
bpy.ops.object.camera_add(location=(0,0,220))
scene.camera=bpy.context.object
scene.camera.data.type='ORTHO'

def render(name,w,h):
    scene.camera.data.ortho_scale=max(w,h)
    scene.render.resolution_x=w*4
    scene.render.resolution_y=h*4
    scene.render.filepath=str(Path('artwork',name+'.png').resolve())
    bpy.ops.render.render(write_still=True)
    for obj in scene.objects:
        if obj.type=='MESH' and not obj.hide_render:
            obj.name=name+' '+obj.data.materials[0].name
            obj.hide_render=True

for name,w,h,m,r in [('Ivory',40,136,ivory,1.65),('Ebony',28,96,ebony,2.15)]:
    part(0,0,0,w-.4,h-.4,10,r,m)
    if name=='Ebony':
        part(0,2,5,w-2.8,h-5,5,2.35,m)
    render(name,w,h)

part(0,0,0,43.6,19.6,8,1.8,ebony)
part(0,0,4,41.5,16.5,5,1.65,rubber)
for y in [-6,-4,-2.6,2.6,4,6]:
    part(0,y,6.5,39,.82,.65,.3,ebony)
part(0,0,6.58,41,2,.6,.27,white)
render('Fader',44,20)

# The index travels separately in the editor, preserving continuous MIDI motion.
part(0,0,-1,19.6,75.8,5,2.35,ebony)
for i in range(-17,18):
    a=radians(i*3.2)
    part(0,43*sin(a),43*cos(a)-24,15.6,2.85,4,1,ivory,-a)
render('Wheel',20,76)
