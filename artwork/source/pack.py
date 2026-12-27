"""Join the rendered frames into the images the plug-in loads.

  python3 pack.py <folder of rendered frames> <artwork folder>
"""
import random
import sys
from PIL import Image, ImageChops, ImageFilter

src, dst = sys.argv[1:3]
load = lambda n: Image.open(f"{src}/{n}.png").convert("RGBA")


def feather(im, margins, strength):
    """Fade cast shadows out before the frame ends. Solid parts are untouched."""
    w, h = im.size
    left, top, right, bottom = margins
    ramp = lambda i, n, a, b: min(1, i / a if a else 1, (n - 1 - i) / b if b else 1)
    ease = lambda t: t * t * (3 - 2 * t)
    row = Image.new("L", (w, 1)); row.putdata([int(255 * ease(ramp(x, w, left, right))) for x in range(w)])
    col = Image.new("L", (1, h)); col.putdata([int(255 * ease(ramp(y, h, top, bottom))) for y in range(h)])
    window = ImageChops.multiply(row.resize((w, h)), col.resize((w, h))).point(lambda v: int(v * strength))
    alpha = im.getchannel("A")
    solid = alpha.point(lambda v: 255 if v > 235 else 0)
    out = im.copy()
    out.putalpha(Image.composite(alpha, ImageChops.multiply(alpha, window), solid.filter(ImageFilter.MaxFilter(3))))
    return out


def soften(im, radius):
    """Blur the cast shadow, keeping the solid part crisp on top of it."""
    alpha = im.getchannel("A")
    solid = alpha.point(lambda v: 255 if v > 235 else 0).filter(ImageFilter.MaxFilter(3))
    cast = alpha.point(lambda v: min(v, 120)).filter(ImageFilter.GaussianBlur(radius))
    under = Image.new("RGBA", im.size, (0, 0, 0, 255)); under.putalpha(cast)
    top = im.copy(); top.putalpha(ImageChops.multiply(alpha, solid))
    return Image.alpha_composite(under, top)


def sheet(name, names, columns, size=None, shadow=None, strength=1.0, blur=0):
    parts = [load(n) for n in names]
    if blur: parts = [soften(p, blur) for p in parts]
    if shadow: parts = [feather(p, shadow, strength) for p in parts]
    if size: parts = [p.resize(size, Image.LANCZOS) for p in parts]
    w, h = parts[0].size
    out = Image.new("RGBA", (w * columns, h * -(-len(parts) // columns)))
    for i, p in enumerate(parts): out.paste(p, ((i % columns) * w, (i // columns) * h))
    out.save(f"{dst}/{name}.png", optimize=True)


sheet("Knob", [f"knob_{i:03d}" for i in range(100)], 10)
sheet("KnobShadow", ["knob_shadow"], 1, shadow=(70, 70, 70, 70), strength=.8)
sheet("Selector", [f"selector_{i}" for i in range(7)], 7, shadow=(80, 80, 80, 80), strength=.85)
sheet("Jack", ["jack"], 1, shadow=(20, 20, 20, 20))
sheet("Toggle", [f"toggle_{i}" for i in range(3)], 3, shadow=(50, 30, 50, 60), strength=.6)
sheet("Button", [f"button_{c}_{s}" for c in ("red", "yellow", "green", "blue") for s in (0, 1)], 8, (160, 160))
sheet("SliderCap", ["slider"], 1, shadow=(50, 50, 50, 50))
sheet("Plug", [f"plug_{c}" for c in ("white", "black", "red", "yellow", "blue", "green")], 6, shadow=(70, 24, 70, 70))
sheet("BlackKey", ["ebony"], 1, shadow=(42, 0, 42, 46), blur=7)
sheet("PitchWheel", [f"wheel_{i:02d}" for i in range(41)], 41, (84, 393))

# Powder-coat grain for the case and panel, as light and dark specks.
random.seed(7)
n = 256
grain = Image.new("L", (n, n))
grain.putdata([random.randrange(256) for _ in range(n * n)])
wide = Image.new("L", (n * 3, n * 3))
for x in range(3):
    for y in range(3): wide.paste(grain, (x * n, y * n))
soft = wide.filter(ImageFilter.GaussianBlur(.8)).crop((n, n, 2 * n, 2 * n))
px = []
for v in soft.tobytes():
    d = v - 127
    px.append((255, 255, 255, min(255, d * 2)) if d > 0 else (0, 0, 0, min(255, -d * 2)))
tile = Image.new("RGBA", (n, n)); tile.putdata(px)
tile.save(f"{dst}/Grain.png", optimize=True)
