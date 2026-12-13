"""Render seated and loose 3.5 mm plug sprites in one orthographic atlas.
Run Blender --background --factory-startup --python-exit-code 1 -P plug_art.py
Coordinates correspond to JUCE drawing units. Each tile is 32 by 64 at 4x, with eight poses from seated to free.
"""
from math import pi, sin, cos, atan2
from pathlib import Path
import bpy

bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
s.render.engine='CYCLES'
s.cycles.samples=36
s.cycles.use_denoising=True
s.render.film_transparent=True
s.render.resolution_x,s.render.resolution_y=768,2048
s.render.resolution_percentage=100
s.world=bpy.data.worlds.new('Soft room')
s.world.color=(.32,.34,.37)
s.view_settings.look='AgX - Medium High Contrast'

def mat(name,c,m,r):
    a=bpy.data.materials.new(name)
    a.use_nodes=True
    node=a.node_tree.nodes.get('Principled BSDF')
    for key,value in [('Base Color',(*c,1)),('Metallic',m),('Roughness',r)]:
        node.inputs[key].default_value=value
    return a

nickel=mat('Satin nickel',(.61,.60,.56),.95,.21)
alloy=mat('Chromed ring',(.83,.85,.87),1,.13)
rubber=mat('Insulator',(.008,.009,.012),0,.42)
graphite=mat('Gunmetal',(.052,.057,.063),.81,.32)
brass=mat('Gold contacts',(.9,.52,.16),.93,.21)

def lathe(x,profile,material,flutes=0):
    count=128
    vertices=[]
    for y,r in profile:
        for i in range(count):
            a=i*2*pi/count
            radius=r*(.972+.028*cos(a*flutes) if flutes else 1)
            vertices.append((x+radius*cos(a),-y,radius*sin(a)))
    faces=[]
    for i in range(len(profile)-1):
        for j in range(count):
            a=i*count+j
            b=i*count+(j+1)%count
            faces.append((a,b,b+count,a+count))
    mesh=bpy.data.meshes.new(material.name)
    mesh.from_pydata(vertices,[],faces)
    mesh.materials.append(material)
    for poly in mesh.polygons: poly.use_smooth=True
    s.collection.objects.link(bpy.data.objects.new(material.name,mesh))

def ring(x,y,width,r,m,bevel=.3,flutes=0):
    lathe(x,[(y,0),(y,r-bevel),(y+bevel,r),(y+width-bevel,r),
             (y+width,r-bevel),(y+width,0)],m,flutes)

for i,c in enumerate([(.42,.19,.68),(.16,.39,.84),(.08,.47,.34),(.93,.46,.035),(.84,.16,.067),(.83,.19,.47)]):
    x=i*32-80
    grip=mat('Moulded jacket '+str(i),c,0,.29)
    # Seated plugs project towards the viewer. The lower row exposes the pin.
    for pose in range(8):
        lift=pose/7
        start=len(s.collection.objects)
        if pose:
            pin=len(s.collection.objects)
            lathe(x,[(-26,0),(-25.9,1.2),(-24,3.3),(-23,3.3),(-21,2.6),(-20,3.1),(-20,0)],brass)
            ring(x,-20,1.4,3.1,rubber)
            ring(x,-18.6,10,3.1,brass)
            # Only the withdrawn length of the pin is visible.
            for obj in list(s.collection.objects)[pin:]:
                for v in obj.data.vertices:
                    v.co.y=9+(v.co.y-9)*lift
        ring(x,-9,2,6,graphite)
        ring(x,-8,2.5,10.8,alloy,.55)
        ring(x,-5.5,9.5,10.4,graphite,.55,32)
        ring(x,4,1.6,10.7,nickel)
        ring(x,5.6,1.2,10,rubber)
        ring(x,6.8,9.2,10.2,grip,1)
        ring(x,16,1.8,9.8,alloy,.45)
        lathe(x,[(17.8,0),(17.8,9.6),(18.3,9.6),(21,8.2),(21.5,7),(21.5,0)],graphite)
        ring(x,21,15,5.15,grip)
        for n in range(4):
            ring(x,21+n*3.5,2.45,8.2-n*.72,grip,.65)
        # Rotate about the jack, keeping the jacket exit at the cable centreline.
        for obj in list(s.collection.objects)[start:]:
            angle=.76*(1-lift)
            obj.rotation_euler.x=-angle
            obj.location=(0,-64*pose-5.72*(1-lift)**2+1.2*sin(pi*lift),5.5*(1-lift))

for x,z,width,power,colour in [(0,115,155,300000,(1,1,1)),(-55,80,43,280000,(1,.94,.83)),(85,39,13,150000,(.73,.86,1)),(-95,22,10,110000,(1,.9,.75))]:
    bpy.ops.object.light_add(type='AREA',location=(x,-229,z))
    light=bpy.context.object
    light.rotation_euler=(0,atan2(x,z),0)
    light.data.shape='RECTANGLE'
    light.data.size=width
    light.data.size_y=760
    light.data.energy=power
    light.data.color=colour
bpy.ops.object.camera_add(location=(0,-229,300))
s.camera=bpy.context.object
s.camera.data.type='ORTHO'
s.camera.data.ortho_scale=512
s.camera.data.clip_end=500
# The editable scene is a development artifact, separate from the embedded PNG.
scene_file=Path('build/Bentriarch-Plugs.blend').resolve()
scene_file.parent.mkdir(exist_ok=True)
s.render.filepath=str(Path('artwork/Plugs.png').resolve())
bpy.ops.wm.save_as_mainfile(filepath=str(scene_file),compress=True)
bpy.ops.render.render(write_still=True)
