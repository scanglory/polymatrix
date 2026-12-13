"""Original rack face study. Run Blender in background with -P filter_panel.py."""
import sys
import bpy as b
from math import sin,cos,radians,pi
from pathlib import Path
from mathutils import Vector
printed = '--print-study' in sys.argv and '--controls' not in sys.argv
out = Path('build').resolve()
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine='CYCLES'
s.cycles.samples=40
s.cycles.use_denoising=True
s.render.resolution_x,s.render.resolution_y=1500,620
s.render.resolution_percentage=100
s.world=b.data.worlds.new('Studio')
s.world.color=(.065,.077,.09)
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
# Local surface coordinates keep the grain stationary under studio lights.
def grain(m,scale,depth):
    tree=m.node_tree
    bs=tree.nodes.get('Principled BSDF')
    noise=tree.nodes.new('ShaderNodeTexNoise')
    noise.inputs['Scale'].default_value=scale
    noise.inputs['Detail'].default_value=2
    uv=tree.nodes.new('ShaderNodeTexCoord')
    tree.links.new(uv.outputs['Object'],noise.inputs['Vector'])
    bump=tree.nodes.new('ShaderNodeBump')
    bump.inputs['Distance'].default_value=depth
    tree.links.new(noise.outputs['Fac'],bump.inputs['Height'])
    tree.links.new(bump.outputs['Normal'],bs.inputs['Normal'])
grain(panel,68,.005)
grain(black,100,.002)
grain(rust,68,.004)
cap=mat('Spun aluminium',(.73,.69,.62),.98,.32)
tree=cap.node_tree
bs=tree.nodes.get('Principled BSDF')
bs.inputs['Anisotropic'].default_value=.9
tangent=tree.nodes.new('ShaderNodeTangent')
tangent.direction_type='RADIAL'
tangent.axis='Z'
tree.links.new(tangent.outputs[0],bs.inputs['Tangent'])
grain(cap,175,.00045)
edge=mat('Polished chamfer',(.65,.64,.63),.96,.16)
grip=mat('Fluted grip',(.016,.018,.021),.03,.38)
grain(grip,84,.003)

font=b.data.fonts.load('/System/Library/Fonts/Supplemental/DIN Alternate Bold.ttf')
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
    f.size=size*1.1
    f.space_character=1.09
    f.align_x=f.align_y='CENTER'

box(0,0,-.48,30,20,.35,hole)
plate=box(0,0,-.15,14.6,5.62,.3,panel,e=.08)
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
    y=.08 if printed else .27
    text(x,1.72,label,.26)
    if printed:
        # Use the normal range and the actual nonlinear cutoff mapping.
        if label=='CUTOFF':
            marks=[(((hz-40)/17960)**.3,legend) for hz,legend in
                   [(40,'40'),(125,'125'),(500,'500'),(2000,'2k'),(6000,'6k'),(12000,'12k'),(18000,'18k')]]
        elif label=='SPACING':
            marks=[((n+3)/6,'+'+str(n) if n>0 else str(n)) for n in range(-3,4)]
        else:
            marks=[(n/10,str(n/10) if n in (2,4,6,8) else str(n//10)) for n in range(0,11,2)]
        for t,value in marks:
            a=radians(-141+282*t)
            text(x+1.34*sin(a),y+1.34*cos(a),value,.16)
            box(x+1.12*sin(a),y+1.12*cos(a),.014,.034,.162,.008,ink,a)

    for i in range(31):
        a=radians(-141+9.4*i)
        big=i%5==0 and not printed
        r=1.08 if big else 1.125
        box(x+r*sin(a),y+r*cos(a),.008,.032 if big else .014,.19 if big else .1,.008,ink,a)
    before=set(s.objects)
    if printed:
        disk(x,y,.039,.951,.066,edge,.02)
    disk(x,y,.082,.89,.15,black,.046)
    disk(x,y,.18,.86,.065,grip,.017)
    disk(x,y,.27,.81,.14,black,.033)
    disk(x,y,.49,.717,.50,black,.045)
    for i in range(40):
        a=i*pi/20
        box(x+.712*sin(a),y+.712*cos(a),.509,.077,.088,.406,grip,a,.022)
    disk(x,y,.722,.705,.088,black,.029)
    disk(x,y,.764,.584,.034,edge,.012)
    disk(x,y,.782,.557,.024,black,.008)
    disk(x,y,.799,.538,.048,edge,.016)
    disk(x,y,.823,.513,.009,cap,.003)
    if x==-1.7:
        dial=set(s.objects)-before
    a=radians(angle)
    if printed:
        box(x+.426*sin(a),y+.426*cos(a),.833,.048,.355,.013,black,a,.005)
    box(x+.644*sin(a),y+.644*cos(a),.773,.065,.143,.024,ink,a,.008)

# Recessed lenses and separate die emission preserve highlights even when dark.
def pilot(x,y,name,rgb,on):
    parts=set(s.objects)
    disk(x,y,.025,.14,.048,black,.016)
    disk(x,y,.048,.122,.046,edge,.014)
    disk(x,y,.066,.105,.023,black,.008)
    lens=mat(name,tuple(v*(.24 if on else .038) for v in rgb),.06,.22)
    shader=lens.node_tree.nodes.get('Principled BSDF')
    shader.inputs['Coat Weight'].default_value=.64
    shader.inputs['Coat Roughness'].default_value=.105
    if on:
        shader.inputs['Emission Color'].default_value=(*rgb,1)
        shader.inputs['Emission Strength'].default_value=2.8
    b.ops.mesh.primitive_uv_sphere_add(segments=48,ring_count=24,radius=.093,location=(x,y,.067))
    obj=finish(lens)
    for face in obj.data.polygons: face.use_smooth=True
    if on:
        b.ops.object.light_add(type='POINT',location=(x,y,.197))
        lamp=b.context.object.data
        lamp.color=rgb
        lamp.shadow_soft_size=.056
        lamp.energy=1.3
    return set(s.objects)-parts

bulbs=[]
for i,(name,rgb) in enumerate([('Standby', (1,.006,.002)),('Ruby',(1,.006,.002)),
                               ('Amber',(1,.48,.008)),('Green',(.028,1,.18))]):
    x=(-5.05,-1.7,1.7,5.05)[i]-1.21
    bulbs.append((pilot(x,1.69,name,rgb,i!=0),x))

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
        for point,xyz in zip(sp.bezier_points,[(x,y,.91),(x-.06,y-.05,1.25),(x-.62,y-.56,1.62),(-3.95,-5.8,1.95)]):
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
    for light in s.objects:
        if light.type=="LIGHT" and light.data.type=="AREA":
            light.data.size*=.46
            light.data.energy*=.68
    # Fixed lighting. JUCE draws the continuously moving indicator separately.
    # A narrow reflection defines the turned nickel at small display sizes.
    b.ops.object.light_add(type='AREA',location=(-2.35,1.05,4.8))
    strip=b.context.object.data
    strip.shape='RECTANGLE'
    strip.size=.78
    strip.size_y=4.6
    strip.energy=51
    b.context.object.rotation_euler.z=-.53
    s.render.film_transparent=True
    s.cycles.samples=48
    for name,parts,x,y,span,size in [('Dial',dial,-1.7,.27,1.84,256),
                                     ('Socket',socket,-3.88,-1.86,.80,128),
                                     *[('Lens'+str(i),parts,x,1.69,.30,96) for i,(parts,x) in enumerate(bulbs)],
                                     ('Finish',{plate},0,.96,1.05,256)]:
        for obj in s.objects:
            if obj.type in ('MESH','FONT','CURVE') or (obj.type=='LIGHT' and obj.data.type=='POINT'):
                obj.hide_render=obj not in parts
        s.camera.location=(x,y,25)
        s.camera.rotation_euler=(0,0,0)
        s.camera.data.ortho_scale=span
        s.render.resolution_x=s.render.resolution_y=size
        s.render.filepath=str(Path('artwork',name+'.png').resolve())
        b.ops.render.render(write_still=True)
else:
    s.camera.location=(.15,-9.6,22)
    s.camera.rotation_euler=(-s.camera.location).to_track_quat('-Z','Y').to_euler()
    s.render.resolution_x,s.render.resolution_y=1920,780
    study='Bentriarch-Scales' if printed else 'Bentriarch-Panel'
    if printed:
        s.camera.location=(0,-6.3,26)
        s.camera.rotation_euler=(-s.camera.location).to_track_quat('-Z','Y').to_euler()
    s.render.filepath=str(out/(study+'.png'))
    b.ops.wm.save_as_mainfile(filepath=str(out/(study+'.blend')))
    b.ops.render.render(write_still=True)
