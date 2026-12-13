"""Original rack face study. Run Blender in background with -P filter_panel.py."""
import sys
import bpy as b
from math import sin,cos,radians,pi
from pathlib import Path
from mathutils import Vector
out = Path('build').resolve()
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=12
s.cycles.use_denoising=True
s.render.resolution_x,s.render.resolution_y=1500,620
s.render.resolution_percentage=100
s.world=b.data.worlds.new('Studio')
s.world.color=(.21,.23,.26)
s.view_settings.look='AgX - Medium High Contrast'

def mat(name,rgb,metal=0,rough=.4):
    m=b.data.materials.new(name)
    m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*rgb,1)
    bs.inputs['Metallic'].default_value=metal
    bs.inputs['Roughness'].default_value=rough
    return m

panel=mat('Graphite',(.031,.038,.048),.55,.42)
ink=mat('Bone',(.86,.82,.68))
silver=mat('Nickel',(.58,.56,.51),.89,.26)
black=mat('Bakelite',(.009,.011,.014),.12,.28)
hole=mat('Socket',(.001,.001,.001),0,.99)
rust=mat('Oxide',(.47,.092,.028),.38,.47)
orange=mat('Marker',(.98,.24,.034),0,.3)
gold=mat('Brass',(.54,.32,.10),.85,.29)
font=b.data.fonts.load('/System/Library/Fonts/Supplemental/Arial Bold.ttf')
def finish(m,edge=0):
    o=b.context.object
    o.data.materials.append(m)
    if edge:
        mod=o.modifiers.new('Rolled edge','BEVEL')
        mod.width=edge
        mod.segments=4
        o.modifiers.new('Normals','WEIGHTED_NORMAL')
    return o
def box(x,y,z,w,h,d,m,a=0,e=0):
    b.ops.mesh.primitive_cube_add(size=1,location=(x,y,z))
    o=b.context.object
    o.dimensions=(w,h,d)
    b.ops.object.transform_apply(location=False,rotation=False,scale=True)
    o.rotation_euler.z=-a
    return finish(m,e)
def disk(x,y,z,r,d,m,e=.01,n=96):
    b.ops.mesh.primitive_cylinder_add(vertices=n,radius=r,depth=d,location=(x,y,z))
    return finish(m,e)
def text(x,y,t,size,m=ink):
    b.ops.object.text_add(location=(x,y,.012))
    f=finish(m).data
    f.body=t
    f.font=font
    f.size=size
    f.space_character=1.12
    f.align_x=f.align_y='CENTER'

box(0,0,-.48,30,20,.35,hole)
box(0,0,-.15,14.6,5.62,.3,panel,e=.08)
box(0,-1.97,.002,14.51,1.55,.012,rust)
box(0,1.99,.004,13.1,.014,.005,ink)
text(-5.08,2.34,'BENTRIARCH',.39)
text(4.92,2.34,'DUAL LADDER FILTER',.24)
for x in (-6.91,6.91):
    for y in (-2.39,2.39):
        disk(x,y,.035,.156,.07,black)
        disk(x,y,.09,.123,.07,silver,.025)
        disk(x,y,.129,.066,.013,hole,.002,6)

for x,label,angle in zip((-5.05,-1.7,1.7,5.05),('CUTOFF','SPACING','RESONANCE 1','RESONANCE 2'),(37,-18,-56,12)):
    y=.27
    text(x,1.68,label,.265)
    for i in range(31):
        a=radians(-141+9.4*i)
        big=i%5==0
        r=1.08 if big else 1.125
        box(x+r*sin(a),y+r*cos(a),.008,.032 if big else .014,.19 if big else .1,.008,ink,a)
    before=set(s.objects)
    disk(x,y,.085,.90,.154,black,.044)
    disk(x,y,.245,.798,.23,black,.04)
    disk(x,y,.51,.69,.55,black,.062)
    for i in range(48):
        a=i*pi/24
        disk(x+.68*sin(a),y+.68*cos(a),.5,.034,.43,black,.013,10)
    disk(x,y,.78,.56,.058,hole)
    disk(x,y,.814,.523,.06,silver,.023)
    for i in range(6):
        b.ops.mesh.primitive_torus_add(major_radius=.18+.059*i,minor_radius=.0025,location=(x,y,.844))
        finish(silver)
    if x==-1.7:
        dial=set(s.objects)-before
    a=radians(angle)
    box(x+.607*sin(a),y+.607*cos(a),.793,.065,.205,.018,orange,a,.008)

for i,label in enumerate(('VCF 1 IN','VCF 2 IN','CUTOFF 1','CUTOFF 2','ENV AMT','VCF 1 OUT','VCF 2 OUT')):
    x,y=(i-3)*1.94,-1.86
    text(x,-2.46,label,.19)
    before=set(s.objects)
    disk(x,y,.043,.39,.071,black)
    disk(x,y,.116,.35,.11,silver,.022,6)
    disk(x,y,.192,.248,.09,gold)
    disk(x,y,.238,.211,.022,black)
    disk(x,y,.251,.156,.009,hole,.002)
    if i==1:
        socket=set(s.objects)-before
    if i==2:
        disk(x,y,.39,.207,.26,silver)
        disk(x,y,.67,.219,.35,black,.04)
        for j in range(5):
            disk(x,y,.54+j*.057,.228,.03,black)
        disk(x,y,.86,.17,.14,orange,.03)
        c=b.data.curves.new('Patch lead','CURVE')
        c.dimensions='3D'
        c.bevel_depth=.105
        c.bevel_resolution=6
        c.resolution_u=32
        sp=c.splines.new('BEZIER')
        sp.bezier_points.add(3)
        for point,xyz in zip(sp.bezier_points,[(x,y,.91),(x-.06,y-.05,1.25),(x-.62,y-.56,1.62),(-3.45,-4.2,1.95)]):
            point.co=xyz
            point.handle_left_type=point.handle_right_type='AUTO'
        lead=b.data.objects.new('Patch lead',c)
        s.collection.objects.link(lead)
        c.materials.append(black)
for pos,power,size,color in [((-6,4,7),850,6,(1,.9,.76)),((6,1,5),485,5,(.7,.83,1)),((0,6,3),430,3,(1,.87,.7))]:
    b.ops.object.light_add(type='AREA',location=pos)
    light=b.context.object
    light.rotation_euler=(-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    light.data.energy=power
    light.data.color=color
    light.data.size=size
b.ops.object.camera_add(location=(0,-5,27))
s.camera=b.context.object
s.camera.rotation_euler=(-s.camera.location).to_track_quat('-Z','Y').to_euler()
s.camera.data.type='ORTHO'
s.camera.data.ortho_scale=15.1
if '--controls' in sys.argv:
    # Fixed lighting. JUCE draws the continuously moving indicator separately.
    # A narrow reflection defines the turned nickel at small display sizes.
    b.ops.object.light_add(type='AREA',location=(-2.35,1.05,4.8))
    strip=b.context.object.data
    strip.shape='RECTANGLE'
    strip.size=.78
    strip.size_y=4.6
    strip.energy=90
    b.context.object.rotation_euler.z=-.53
    s.render.film_transparent=True
    s.cycles.samples=48
    for name,parts,x,y,span,size in [('Dial',dial,-1.7,.27,1.84,256),
                                     ('Socket',socket,-3.88,-1.86,.80,128)]:
        for obj in s.objects:
            if obj.type in ('MESH','FONT','CURVE'):
                obj.hide_render=obj not in parts
        s.camera.location=(x,y,25)
        s.camera.rotation_euler=(0,0,0)
        s.camera.data.ortho_scale=span
        s.render.resolution_x=s.render.resolution_y=size
        s.render.filepath=str(Path('artwork',name+'.png').resolve())
        b.ops.render.render(write_still=True)
else:
    s.render.filepath=str(out/'Bentriarch-Panel.png')
    b.ops.wm.save_as_mainfile(filepath=str(out/'Bentriarch-Panel.blend'))
    b.ops.render.render(write_still=True)
