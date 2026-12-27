"""Render the panel parts straight down, one part per run.

  Blender -b --factory-startup -P parts.py -- <part> <output folder>

Lengths are panel units: the 3708-unit wide drawing the panel is laid out on.
The key light sits up and to the right, so shadows fall down and to the left.
"""
import bpy, math, os, sys
from mathutils import Vector

part, out = sys.argv[sys.argv.index("--") + 1:][:2]
os.makedirs(out, exist_ok=True)
K = .02
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.render.engine = "CYCLES"
prefs = bpy.context.preferences.addons["cycles"].preferences
try:
    prefs.compute_device_type = "METAL"
    prefs.get_devices()
    for d in prefs.devices: d.use = True
    scene.cycles.device = "GPU"
except Exception:
    pass
scene.cycles.samples = 48
scene.cycles.use_denoising = True
scene.render.film_transparent = True
scene.view_settings.view_transform = "Standard"
scene.render.image_settings.file_format = "PNG"
scene.render.image_settings.color_mode = "RGBA"

world = bpy.data.worlds.new("w"); scene.world = world
world.use_nodes = True
sky = world.node_tree
sky.nodes["Background"].inputs[0].default_value = (.62, .68, .75, 1)
# Gloss black must stay black, so mirrored rays see a much darker room.
path, dim = sky.nodes.new("ShaderNodeLightPath"), sky.nodes.new("ShaderNodeMapRange")
dim.inputs[3].default_value, dim.inputs[4].default_value = .34, .30 if part in ("jack", "toggle") else .05
sky.links.new(path.outputs["Is Glossy Ray"], dim.inputs[0])
sky.links.new(dim.outputs[0], sky.nodes["Background"].inputs[1])


def light(at, size, power, colour=(1, 1, 1), stretch=None):
    d = bpy.data.lights.new("l", "AREA")
    d.energy, d.size, d.color = power, size, colour
    if stretch: d.shape, d.size_y = "RECTANGLE", stretch
    o = bpy.data.objects.new("l", d)
    o.location = at
    o.rotation_euler = (Vector((0, 0, .4)) - Vector(at)).to_track_quat("-Z", "Y").to_euler()
    scene.collection.objects.link(o)


light((4.2, 5.2, 8), 1.7, 720, (1, .97, .92))
light((-7, 5, 5.5), 1.1, 210, (.86, .93, 1))
light((0, -9, 5), 4, 90)

cam = bpy.data.objects.new("c", bpy.data.cameras.new("c"))
cam.data.type = "ORTHO"
cam.location = (0, 0, 20)
scene.collection.objects.link(cam)
scene.camera = cam


def frame(w, h, px):
    """Cover w x h units, px pixels wide."""
    cam.data.ortho_scale = max(w, h) * K
    scene.render.resolution_x, scene.render.resolution_y = px, round(px * h / w)
    scene.render.resolution_percentage = 100


def mat(name, colour, rough=.35, metal=0., aniso=0., emit=0., trans=0., coat=0., bump=0.):
    m = bpy.data.materials.new(name); m.use_nodes = True
    t = m.node_tree; b = t.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*colour, 1)
    b.inputs["Roughness"].default_value = rough
    b.inputs["Metallic"].default_value = metal
    b.inputs["Coat Weight"].default_value = coat
    b.inputs["Coat Roughness"].default_value = .08
    if aniso:
        b.inputs["Anisotropic"].default_value = aniso
        g = t.nodes.new("ShaderNodeTangent"); g.direction_type = "RADIAL"; g.axis = "Z"
        t.links.new(g.outputs[0], b.inputs["Tangent"])
    if emit:
        b.inputs["Emission Color"].default_value = (*colour, 1)
        b.inputs["Emission Strength"].default_value = emit
    if trans:
        b.inputs["Subsurface Weight"].default_value = trans
        b.inputs["Subsurface Radius"].default_value = (.2, .2, .2)
    if bump:
        n = t.nodes.new("ShaderNodeTexNoise"); n.inputs["Scale"].default_value = 60
        p = t.nodes.new("ShaderNodeBump"); p.inputs["Strength"].default_value = bump
        t.links.new(n.outputs[0], p.inputs["Height"]); t.links.new(p.outputs[0], b.inputs["Normal"])
    return m


def loft(rings, material, smooth=True, closed=True):
    """Skin a stack of outlines, each a list of (x, y, z) in panel units."""
    verts, faces, n = [], [], len(rings[0])
    for r in rings: verts += [(x * K, y * K, z * K) for x, y, z in r]
    for i in range(len(rings) - 1):
        for j in range(n):
            a, b = i * n + j, i * n + (j + 1) % n
            faces.append((a, b, b + n, a + n))
    if closed: faces.append(tuple((len(rings) - 1) * n + j for j in range(n)))
    me = bpy.data.meshes.new("m"); me.from_pydata(verts, [], faces); me.update()
    for f in me.polygons: f.use_smooth = smooth and len(f.vertices) == 4
    o = bpy.data.objects.new("m", me); o.data.materials.append(material)
    scene.collection.objects.link(o)
    return o


def ring(r, z, n=180): return [(r * math.cos(2*math.pi*i/n), r * math.sin(2*math.pi*i/n), z) for i in range(n)]


def box(cx, cy, w, h, r, z, n=10):
    p = []
    for k, (sx, sy) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
        for i in range(n + 1):
            a = math.pi / 2 * (k + i / n)
            p.append((cx + sx * (w/2 - r) + r * math.cos(a), cy + sy * (h/2 - r) + r * math.sin(a), z))
    return p


def ground():
    bpy.ops.mesh.primitive_plane_add(size=40, location=(0, 0, 0))
    g = bpy.context.object; g.is_shadow_catcher = True
    return g


def shoot(name):
    scene.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)


black = lambda: mat("black", (.011, .011, .012), .17, coat=.6)


def silver():
    """Lathe-turned aluminium: four fixed streaks crossing at the centre."""
    m = bpy.data.materials.new("silver"); m.use_nodes = True
    t = m.node_tree; t.nodes.clear()
    new = t.nodes.new
    geo, sep = new("ShaderNodeNewGeometry"), new("ShaderNodeSeparateXYZ")
    t.links.new(geo.outputs["Position"], sep.inputs[0])
    at = new("ShaderNodeMath"); at.operation = "ARCTAN2"
    t.links.new(sep.outputs[1], at.inputs[0]); t.links.new(sep.outputs[0], at.inputs[1])
    ramp = new("ShaderNodeValToRGB"); turn = new("ShaderNodeMapRange")
    turn.inputs[1].default_value, turn.inputs[2].default_value = -math.pi, math.pi
    t.links.new(at.outputs[0], turn.inputs[0]); t.links.new(turn.outputs[0], ramp.inputs[0])
    e = ramp.color_ramp.elements
    stops = [(0, .16)]
    for angle, peak, width in ((-132, .62, 15), (-48, .55, 14), (44, .98, 17), (136, .80, 15)):
        c = (angle + 180) / 360; w = width / 360
        stops += [(c - 2*w, .17), (c - .7*w, .30), (c, peak), (c + .7*w, .30), (c + 2*w, .17)]
    stops += [(1, .16)]
    for i, (pos, v) in enumerate(stops):
        q = e[i] if i < 2 else e.new(pos)
        q.position, q.color = pos, (v, v, v * 1.02, 1)
    ln = new("ShaderNodeVectorMath"); ln.operation = "LENGTH"
    flat = new("ShaderNodeCombineXYZ")
    t.links.new(sep.outputs[0], flat.inputs[0]); t.links.new(sep.outputs[1], flat.inputs[1])
    t.links.new(flat.outputs[0], ln.inputs[0])
    wave = new("ShaderNodeMath"); wave.operation = "SINE"
    k = new("ShaderNodeMath"); k.operation = "MULTIPLY"; k.inputs[1].default_value = 150
    t.links.new(ln.outputs["Value"], k.inputs[0]); t.links.new(k.outputs[0], wave.inputs[0])
    lift = new("ShaderNodeMapRange")
    lift.inputs[1].default_value, lift.inputs[3].default_value, lift.inputs[4].default_value = -1, .9, 1.06
    t.links.new(wave.outputs[0], lift.inputs[0])
    em, o = new("ShaderNodeEmission"), new("ShaderNodeOutputMaterial")
    t.links.new(ramp.outputs[0], em.inputs[0]); t.links.new(lift.outputs[0], em.inputs[1])
    t.links.new(em.outputs[0], o.inputs[0])
    return m


nickel = lambda: mat("nickel", (.66, .63, .57), .2, 1)
white = lambda: mat("white", (.86, .86, .84), .32, trans=.15)


def turn(objs):
    pivot = bpy.data.objects.new("p", None); scene.collection.objects.link(pivot)
    for o in objs: o.parent = pivot
    return pivot


def flute(peak, dip, z, n=364):
    """Seven scallops with a flat land between each; land centred on the index."""
    p, seg = [], 2 * math.pi / 7
    for i in range(n):
        a = 2 * math.pi * i / n
        t = (a / seg + .5) % 1 - .5
        u = max(0, (abs(t) - .115) / .385)
        r = peak - (peak - dip) * math.sin(u * math.pi / 2) ** 1.25
        b = a + math.pi / 2
        p.append((r * math.cos(b), r * math.sin(b), z))
    return p


if part == "knob":
    b = black()
    body = [loft([ring(42.6, 0), ring(43, 2), ring(42.6, 5), ring(40.6, 7.6), ring(39, 8.6)], b),
            loft([flute(38, 35.4, 7), flute(37.4, 33.4, 14), flute(35, 31.2, 50), flute(34.2, 30.6, 53),
                  flute(32.6, 29.4, 54.6), flute(29, 28.2, 55)], b)]
    cap = loft([ring(26.6, 54), ring(26.6, 56.2), ring(25.8, 56.8), ring(1, 56.8)], silver())
    dot = loft([ring(2.1, 54.4, 24), ring(2.1, 56, 24), ring(1.4, 56.5, 24)], mat("dot", (.95, .95, .93), .5, emit=.35))
    for v in dot.data.vertices: v.co.y += 31.4 * K
    p = turn(body + [dot])
    frame(96, 96, 168)
    for i in (50,) if os.environ.get("KNOB_TEST") else range(100):
        p.rotation_euler.z = -math.radians(-150 + 300 * i / 99)
        shoot(f"knob_{i:03d}")
    g = ground()
    for o in body + [cap, dot]: o.visible_camera = False
    p.rotation_euler.z = 0
    frame(200, 200, 256); shoot("knob_shadow")

if part == "selector":
    b = black()
    n = 240
    def outline(z, r, tip, half):
        """A round body with a straight-sided nose, wrapped tight."""
        d = math.hypot(half, tip)
        reach = math.atan2(half, tip) + math.acos(min(1, r / d))
        q = []
        for i in range(n):
            a = 2 * math.pi * i / n
            off = abs((a + math.pi) % (2 * math.pi) - math.pi)
            if off >= reach: x, y = r * math.cos(a), r * math.sin(a)
            else:
                # Tangent from the round to the corner, then across the flat end.
                tx, ty = r * math.cos(reach), r * math.sin(reach)
                f = off / reach
                x, y = (tip, half * f / .12) if f < .12 else (
                    tip + (tx - tip) * (f - .12) / .88, half + (ty - half) * (f - .12) / .88)
                if a > math.pi: y = -y
            q.append((-y, x, z))
        return q
    body = [loft([ring(40.4, 0), ring(40.6, 2), ring(40.2, 5), ring(38.6, 7), ring(37, 7.6)], b),
            loft([outline(7, 32, 39, 6), outline(12, 30, 38.6, 5.4), outline(42, 25.4, 37, 4.4),
                  outline(44.4, 24, 36.4, 3.8), outline(45, 22.4, 35.4, 3.2)], b)]
    line = loft([box(0, 27.5, 2.5, 17, 1, 45), box(0, 27.5, 2.5, 17, 1, 46), box(0, 27.5, 1.8, 16, .8, 46.4)],
                mat("line", (.95, .95, .93), .5, emit=.35))
    cap = loft([ring(17.4, 44), ring(17.4, 46.6), ring(16.8, 47.2), ring(1, 47.2)], silver())
    p = turn(body + [line])
    ground()
    frame(200, 200, 320)
    for i in range(7):
        p.rotation_euler.z = -math.radians(-75 + 30 * i)
        shoot(f"selector_{i}")

def hexagon(r, z, flat=True):
    q = []
    for i in range(6):
        a, b = math.pi/3 * i, math.pi/3 * (i + 1)
        for j in range(20):
            t = j / 20
            q.append((r * (math.cos(a)*(1-t) + math.cos(b)*t), r * (math.sin(a)*(1-t) + math.sin(b)*t), z))
    return q

if part == "jack":
    m = nickel()
    loft([hexagon(21.6, 0), hexagon(21.8, 5), hexagon(20.6, 6.6), ring(16.6, 7, 120), ring(15.4, 7, 120)], m, False, False)
    loft([ring(14.4, 6), ring(14.4, 9), ring(13.4, 10.2), ring(10.4, 10.2), ring(9.4, 9.2), ring(9.2, 2), ring(9.2, -14)], m, True, False)
    hole = mat("hole", (.004, .004, .004), .6)
    loft([ring(11, .3), ring(11, .4)], hole)
    ground()
    frame(70, 70, 168); shoot("jack")

if part == "toggle":
    m = nickel()
    for i, lean in enumerate((-1, 0, 1)):
        made = [loft([hexagon(19.6, 0), hexagon(19.8, 5), hexagon(18.6, 6.4), ring(14.6, 6.8, 120)], m, False, False),
                loft([ring(12.6, 6), ring(12.6, 12), ring(11.4, 13.4), ring(8.6, 13.4), ring(8, 10)], m)]
        t = math.radians(27 * lean)
        def stick(prof, material):
            rings = []
            for r, h in prof:
                rings.append([(x * math.cos(t) + h * math.sin(t), y, 9 - x * math.sin(t) + h * math.cos(t)) for x, y, _ in ring(r, 0, 60)])
            made.append(loft(rings, material))
        stick([(4.4, 0), (4.8, 16)], m)
        stick([(6, 14), (6.7, 16), (7.6, 42), (7.3, 47), (5.8, 50.4), (3.4, 52), (.6, 52.5)], white())
        g = ground()
        frame(110, 110, 224); shoot(f"toggle_{i}")
        for o in made + [g]: bpy.data.objects.remove(o)

if part == "button":
    tints = dict(red=(.80, .035, .02), yellow=(.86, .60, .02), green=(.16, .50, .05), blue=(.13, .46, .66))
    glow = dict(red=(1, .13, .04), yellow=(1, .86, .16), green=(.34, .95, .12), blue=(.46, .84, 1))
    frame(80, 80, 200)
    for name, c in tints.items():
        for lit in (0, 1):
            m = mat(name + str(lit), glow[name] if lit else c, .28, coat=.5, trans=.25)
            if lit:
                # The lamp sits behind the middle of the cap.
                t = m.node_tree; b = t.nodes["Principled BSDF"]
                geo = t.nodes.new("ShaderNodeNewGeometry")
                ln = t.nodes.new("ShaderNodeVectorMath"); ln.operation = "LENGTH"
                r = t.nodes.new("ShaderNodeMapRange")
                r.inputs[1].default_value, r.inputs[2].default_value = 0, 44 * K
                r.inputs[3].default_value, r.inputs[4].default_value = 1.7, .42
                t.links.new(geo.outputs["Position"], ln.inputs[0])
                t.links.new(ln.outputs["Value"], r.inputs[0])
                t.links.new(r.outputs[0], b.inputs["Emission Strength"])
                mix = t.nodes.new("ShaderNodeMix"); mix.data_type = "RGBA"
                mix.inputs[6].default_value = (1, .97, .9, 1) if name != "red" else (1, .42, .22, 1)
                mix.inputs[7].default_value = (*glow[name], 1)
                r2 = t.nodes.new("ShaderNodeMapRange")
                r2.inputs[1].default_value, r2.inputs[2].default_value = 8 * K, 40 * K
                t.links.new(ln.outputs["Value"], r2.inputs[0]); t.links.new(r2.outputs[0], mix.inputs[0])
                t.links.new(mix.outputs[2], b.inputs["Emission Color"])
            o = loft([box(0, 0, 73, 73, 9, 0), box(0, 0, 73, 73, 9, 12), box(0, 0, 72, 72, 9, 15), box(0, 0, 69, 69, 8, 17.4),
                      box(0, 0, 64, 64, 7, 18.4), box(0, 0, 50, 50, 14, 17.6), box(0, 0, 26, 26, 12.5, 17)], m)
            shoot(f"button_{name}_{lit}")
            bpy.data.objects.remove(o)

if part == "slider":
    b = mat("black", (.006, .006, .0065), .42)
    loft([box(0, 0, 30, 24, 3, 4), box(0, 0, 30, 24, 3, 14)], b)
    # A tall blade: broad foot, sloped faces, white line along the ridge.
    loft([box(0, 0, 118, 40, 4, 14), box(0, 0, 118, 40, 4, 20), box(0, 0, 116, 13, 3, 46), box(0, 0, 115, 10, 3, 48)], b, False)
    loft([box(0, 0, 113, 4, 1, 48), box(0, 0, 113, 4, 1, 48.6)], mat("line", (.92, .92, .9), .5, emit=.35))
    ground()
    frame(170, 100, 408); shoot("slider")

if part == "wheel":
    m = white()
    well = mat("well", (.006, .006, .007), .5)
    # Seen from above, the rim of a ribbed disc standing on edge.
    R, W, teeth = 150, 44, 52
    n = teeth * 12
    def rim(x, inset=0):
        q = []
        for i in range(n):
            a = 2 * math.pi * i / n
            t = (i % 12) / 12
            r = R - inset - (3.6 if .56 < t < .94 else 0)
            # The finger dip is part of the disc, so it travels with it.
            d = (a - math.pi/2 + math.pi) % (2*math.pi) - math.pi
            r -= 15 * math.exp(-(d / .17) ** 2)
            q.append((x, r * math.cos(a), r * math.sin(a)))
        return q
    wheel = loft([[(x, y * .9, z * .9) for x, y, z in rim(-W/2)], rim(-W/2 + 1.5, 2), rim(-W/2 + 5), rim(W/2 - 5), rim(W/2 - 1.5, 2),
                  [(x, y * .9, z * .9) for x, y, z in rim(W/2)]], m, False, False)
    wheel.location.z = -98 * K
    bpy.ops.mesh.primitive_plane_add(size=40, location=(0, 0, -30 * K))
    bpy.context.object.data.materials.append(well)
    lid = loft([box(0, 0, 900, 900, 5, 0), box(0, 0, 56, 262, 4, 0), box(0, 0, 56, 262, 4, -28)], well, False, False)
    frame(56, 262, 136)
    # ortho_scale follows the longer side.
    for i in range(41):
        wheel.rotation_euler.x = math.radians(24 - 48 * i / 40)
        shoot(f"wheel_{i:02d}")

if part == "plug":
    for name, c in (("white", (.80, .80, .78)), ("black", (.018, .018, .02)), ("red", (.68, .035, .025)),
                    ("yellow", (.80, .50, .02)), ("blue", (.03, .20, .56)), ("green", (.04, .36, .07))):
        m = mat(name, c, .38, trans=.1 if name == "white" else 0, coat=.2)
        # Leans away from its socket, cable end towards +y.
        lean = math.radians(52)
        def body(prof, material):
            rs = []
            for r, h in prof:
                rs.append([(x, y * math.cos(lean) + h * math.sin(lean), 13 - y * math.sin(lean) + h * math.cos(lean))
                           for x, y, _ in ring(r, 0, 64)])
            return loft(rs, material)
        made = [body([(8.6, -4), (8.6, 3)], nickel()),
                body([(11, 1), (13.4, 3), (13.6, 32), (13, 35), (13, 37), (13.6, 39), (13.4, 47), (11.6, 51), (9.6, 53),
                      (9.4, 57), (8, 57.6), (8, 60), (9.2, 60.6), (9, 64.6), (7.6, 65.2), (7.6, 67.6), (8.8, 68.2), (8.4, 72),
                      (7, 72.6), (7, 75), (6.4, 77), (6.2, 84)], m)]
        g = ground()
        frame(150, 150, 288); shoot("plug_" + name)
        for o in made + [g]: bpy.data.objects.remove(o)

if part == "key":
    b = mat("ebony", (.010, .010, .011), .13, coat=.7)
    # One black key: long raised blade with a sloped front.
    loft([box(0, 0, 60, 384, 4, 0), box(0, 0, 60, 384, 4, 6)], b, False)
    top = lambda w, y0, y1, z, r=4: [(x, y + (y0 + y1)/2, z) for x, y, _ in box(0, 0, w, y1 - y0, r, 0)]
    loft([top(58, -190, 190, 6), top(50, -178, 190, 40), top(44, -152, 190, 54), top(38, -146, 190, 57)], b, False)
    ground()
    frame(110, 440, 200); shoot("ebony")
