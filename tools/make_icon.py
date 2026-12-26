#!/usr/bin/env python3
"""Generate the 256x256 Micro Theft icon from the game's palette and shapes."""
from pathlib import Path
from PIL import Image, ImageDraw
import math

S = 512  # draw at 2x for smooth edges, then downsample to 256
W = H = S

def rgb(hex_value):
    hex_value = hex_value.lstrip('#')
    return tuple(int(hex_value[i:i+2], 16) for i in (0, 2, 4))

img = Image.new('RGB', (S, S))
d = ImageDraw.Draw(img)

# Sunset sky gradient: deep purple -> hot pink -> orange at the horizon.
stops = [(0.0, rgb('2b0057')), (0.55, rgb('ff3ea5')), (1.0, rgb('ff9a3e'))]
horizon = int(S * 0.62)
for y in range(horizon):
    t = y / max(1, horizon - 1)
    for i in range(1, len(stops)):
        if t <= stops[i][0]:
            t0, c0 = stops[i - 1]
            t1, c1 = stops[i]
            k = (t - t0) / (t1 - t0)
            col = tuple(int(c0[j] + (c1[j] - c0[j]) * k) for j in range(3))
            break
    d.line([(0, y), (W, y)], fill=col)

# Retrowave sun with horizontal cut stripes.
sun_cx, sun_cy, sun_r = S // 2, int(S * 0.45), int(S * 0.17)
for y in range(sun_cy - sun_r, sun_cy + sun_r + 1):
    dy = y - sun_cy
    half = int(math.sqrt(max(0, sun_r * sun_r - dy * dy)))
    t = (dy + sun_r) / (2 * sun_r)
    col = tuple(int(rgb('ffe066')[j] + (rgb('ff5e9a')[j] - rgb('ffe066')[j]) * t) for j in range(3))
    if dy > sun_r * 0.30:
        stripe = int((dy - sun_r * 0.30) / (sun_r * 0.22))
        phase = (dy - sun_r * 0.30) % max(1, int(sun_r * 0.22))
        if phase < max(3, int(sun_r * 0.07 + stripe * 0.8)):
            col = rgb('ff5ea8')
    d.line([(sun_cx - half, y), (sun_cx + half, y)], fill=col)

# Ground and distant city skyline.
ground = int(S * 0.60)
d.rectangle([0, ground, W, H], fill=rgb('14002e'))
skyline = [
    (0, 70, 32), (34, 58, 26), (62, 86, 30), (94, 48, 24),
    (152, 70, 28), (182, 104, 30), (214, 62, 24), (240, 80, 32),
    (274, 54, 26), (302, 90, 30), (334, 66, 24), (360, 112, 30),
    (392, 58, 26), (420, 78, 28), (450, 64, 24), (476, 74, 36),
]
for x, h, w in skyline:
    x2 = x + w
    if x < sun_cx + sun_r and x2 > sun_cx - sun_r:
        pass
    d.rectangle([x, ground - h, x2, ground], fill=rgb('0e0428'))
    # lit windows
    for wy in range(ground - h + 12, ground - 8, 18):
        for wx in range(x + 6, x2 - 6, 12):
            if ((wx * 7 + wy * 13 + x) % 5) == 0:
                d.rectangle([wx, wy, wx + 4, wy + 6], fill=rgb('ffd84a'))
            elif ((wx * 3 + wy * 5) % 11) == 0:
                d.rectangle([wx, wy, wx + 4, wy + 6], fill=rgb('3ef0ff'))

# Ground grid outside the road.
for i in range(-5, 6):
    x_top = S // 2 + i * 18
    x_bot = S // 2 + i * 140
    d.line([(x_top, ground), (x_bot, H)], fill=rgb('3a1260'), width=2)
for y in range(ground + 18, H, 34):
    d.line([(0, y), (W, y)], fill=rgb('3a1260'), width=2)

# Perspective road: dark strip with pink edge lines and cyan lane dashes.
road_top_l, road_top_r = S // 2 - 26, S // 2 + 26
road_bot_l, road_bot_r = 42, S - 42
road = [(road_top_l, ground), (road_top_r, ground), (road_bot_r, H), (road_bot_l, H)]
d.polygon(road, fill=rgb('0a0014'))

def edge_line(top_x, bot_x, color, width):
    d.line([(top_x, ground), (bot_x, H)], fill=color, width=width)

edge_line(road_top_l, road_bot_l, rgb('ff3ea5'), 8)
edge_line(road_top_r, road_bot_r, rgb('ff3ea5'), 8)

# Two dashed lane dividers (three lanes) in perspective.
for lane_top, lane_bottom in [
        (road_top_l + (road_top_r - road_top_l) / 3, road_bot_l + (road_bot_r - road_bot_l) / 3),
        (road_top_l + (road_top_r - road_top_l) * 2 / 3, road_bot_l + (road_bot_r - road_bot_l) * 2 / 3),
]:
    for k in range(6):
        t0 = (k + 0.15) / 6
        t1 = (k + 0.65) / 6
        def lerp(a, b, t):
            return a + (b - a) * t
        y0 = lerp(ground, H, t0 * t0)
        y1 = lerp(ground, H, t1 * t1)
        x0 = lerp(lane_top, lane_bottom, t0)
        x1 = lerp(lane_top, lane_bottom, t1)
        d.line([(x0, y0), (x1, y1)], fill=rgb('3ef0ff'), width=max(2, int(9 * (0.3 + t0))))

# Player car, rear view, using the in-game hot pink body.
def rrect(xy, radius, fill):
    d.rounded_rectangle(xy, radius=radius, fill=fill)

# Soft road shadow.
rrect([72, 430, 440, 486], 22, rgb('05000a'))
# Wheels.
rrect([82, 388, 128, 448], 14, rgb('05000a'))
rrect([384, 388, 430, 448], 14, rgb('05000a'))
# Body and roof.
rrect([76, 316, 436, 438], 28, rgb('ff3ea5'))
rrect([112, 246, 400, 340], 24, rgb('e0308f'))
# Rear window.
rrect([132, 262, 380, 326], 16, rgb('2b0035'))
# Tail-light bar and brake lights.
rrect([96, 340, 188, 364], 8, rgb('ff2a2a'))
rrect([324, 340, 416, 364], 8, rgb('ff2a2a'))
rrect([206, 340, 306, 356], 8, rgb('ff5e7a'))
# Bumper and plate.
rrect([88, 398, 424, 428], 10, rgb('b02070'))
rrect([208, 372, 304, 400], 6, rgb('fff6b0'))

# A couple of game pickups for flavor: coin on the left, wanted star on the right.
coin_cx, coin_cy, coin_r = 72, 286, 20
d.ellipse([coin_cx - coin_r, coin_cy - coin_r * 1.25, coin_cx + coin_r, coin_cy + coin_r * 1.25], fill=rgb('c98a00'))
d.ellipse([coin_cx - coin_r + 5, coin_cy - coin_r * 1.25 + 5, coin_cx + coin_r - 5, coin_cy + coin_r * 1.25 - 5], fill=rgb('ffd84a'))
d.rectangle([coin_cx - 2, coin_cy - coin_r + 2, coin_cx + 2, coin_cy + coin_r - 2], fill=rgb('c98a00'))

def star(cx, cy, outer, inner, points, fill, outline=None):
    pts = []
    for i in range(points * 2):
        r = outer if i % 2 == 0 else inner
        a = -math.pi / 2 + i * math.pi / points
        pts.append((cx + math.cos(a) * r, cy + math.sin(a) * r))
    d.polygon(pts, fill=fill)
    if outline:
        d.polygon(pts, fill=outline)
    return pts

star(440, 276, 28, 13, 5, rgb('0a0014'))
star(440, 276, 22, 10, 5, rgb('ffe066'))

img = img.resize((256, 256), Image.LANCZOS)
out = Path(__file__).resolve().parent.parent / 'assets' / 'images' / 'microtheft.png'
out.parent.mkdir(parents=True, exist_ok=True)
img.save(out)
print('wrote', out)
