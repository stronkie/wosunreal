#!/usr/bin/env python3
"""Mark (Stronkie Soft) as a low-poly player made of basic shapes - same style as the village.

One list of parts -> (1) Plugins/StronkieKit/.../Private/Player/StronkieMarkBody.inl (C++ the
character uses) and (2) a preview picture Docs/player_preview.png (front + back), rendered here.
Units: cm, feet at z = 0, facing +X (front), +Y = his left side as seen from behind... (UE axes).
Shapes: box, cyl (axis Z), sph, cone (tip +Z). Rotation: (pitch, yaw, roll) like Unreal FRotator.
Created By Mark Stronks, Stronkie Soft (c) 2026
"""
import math, os, random
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

C = {   # colours (linear-ish, like the village)
    'skin': (0.95, 0.72, 0.58), 'skin2': (0.88, 0.62, 0.48), 'stubble': (0.6, 0.45, 0.36),
    'hair': (0.33, 0.18, 0.08), 'hair2': (0.4, 0.23, 0.1), 'hair3': (0.27, 0.14, 0.06),
    'jacket': (0.47, 0.24, 0.11), 'jacket2': (0.36, 0.17, 0.07), 'shirt': (0.56, 0.56, 0.58),
    'jeans': (0.1, 0.15, 0.32), 'jeans2': (0.14, 0.2, 0.4), 'belt': (0.04, 0.04, 0.05),
    'buckle': (0.75, 0.75, 0.78), 'shoe': (0.03, 0.03, 0.035), 'frame': (0.42, 0.43, 0.47),
    'white': (0.97, 0.97, 0.97), 'iris': (0.22, 0.12, 0.05), 'brow': (0.3, 0.16, 0.07), 'mouth': (0.55, 0.2, 0.18),
}
P = []   # (name, shape, center, size, rot, colour)


def part(name, shape, c, s, col, rot=(0, 0, 0)):
    P.append((name, shape, tuple(float(v) for v in c), tuple(float(v) for v in s), tuple(float(v) for v in rot), col))


for side, n in ((-1, 'L'), (1, 'R')):
    y = 11 * side
    # shoes, jeans legs with turned-up cuffs
    part('Shoe' + n, 'box', (5, y, 5), (28, 15, 10), 'shoe')
    part('Toe' + n, 'sph', (17, y, 6), (16, 15, 11), 'shoe')
    part('Leg' + n, 'cyl', (0, y, 52), (17, 17, 80), 'jeans')
    part('Cuff' + n, 'cyl', (0, y, 14), (19, 19, 6), 'jeans2')
    # arms: shoulder, sleeves, cuff, hand
    part('Shoulder' + n, 'sph', (0, 24 * side, 151), (22, 22, 18), 'jacket')
    part('UpperArm' + n, 'cyl', (0, 28 * side, 136), (16, 16, 32), 'jacket', (0, 0, -8 * side))
    part('LowerArm' + n, 'cyl', (2, 31 * side, 110), (15, 15, 28), 'jacket', (0, 0, -4 * side))
    part('ArmCuff' + n, 'cyl', (2, 32 * side, 96), (16, 16, 5), 'jacket2')
    part('Hand' + n, 'sph', (3, 33 * side, 88), (11, 9, 14), 'skin')

# hips, belt (buckle shows between the open jacket), t-shirt, open quilted jacket
part('Hips', 'cyl', (0, 0, 96), (34, 42, 18), 'jeans')
part('Belt', 'cyl', (0, 0, 104), (36, 44, 5), 'belt')
part('Buckle', 'box', (18.5, 0, 104), (2, 8, 5), 'buckle')
part('Shirt', 'cyl', (0, 0, 131), (32, 40, 52), 'shirt')
part('JacketBody', 'cyl', (-2, 0, 131), (34, 48, 56), 'jacket')
part('ShirtFront', 'box', (15.5, 0, 133), (4, 13, 50), 'shirt')
for side, n in ((-1, 'L'), (1, 'R')):
    part('JacketFront' + n, 'box', (15, 11 * side, 131), (6, 9, 56), 'jacket', (0, 8 * side, 0))
    part('Zip' + n, 'box', (18, 6.6 * side, 131), (1, 1.2, 54), 'jacket2', (0, 8 * side, 0))
    part('Collar' + n, 'box', (2, 15 * side, 164), (18, 5, 14), 'jacket', (0, -14 * side, 4 * side))
    part('Pocket' + n, 'box', (13.5, 16 * side, 113), (1.5, 10, 1.2), 'jacket2', (0, 30 * side, 0))
part('CollarBack', 'box', (-12, 0, 164), (6, 30, 15), 'jacket')
part('Hem', 'cyl', (-2, 0, 104.5), (35, 49, 4), 'jacket2')
# quilted diamond pattern on the back and sides (seen in 3rd person)
k = 0
for row in range(4):
    z = 113 + row * 12
    for i in range(-3, 4):
        a = math.radians(180 + i * 22 + (11 if row % 2 else 0))
        if abs(math.degrees(a) - 180) > 75: continue
        x, y = -2 + 17.6 * math.cos(a), 24.5 * math.sin(a)
        part('Quilt%d' % k, 'box', (x, y, z), (1.2, 7.5, 7.5), 'jacket2', (0, math.degrees(a), 45)); k += 1

# quilting on the front panels and sleeves too
for side in (-1, 1):
    for row in range(4):
        z = 113 + row * 12 + (6 if side > 0 else 0) * 0
        part('QuiltF%d' % k, 'box', (18.3, 12.5 * side, z), (1.2, 6.5, 6.5), 'jacket2', (0, 8 * side, 45)); k += 1
    for zz in (130, 140, 108, 116):
        yy = (28 if zz > 120 else 31) * side
        part('QuiltS%d' % k, 'box', (0, yy + 7.6 * side, zz), (6, 1.2, 6), 'jacket2', (0, 0, 0) if False else (45, 0, 0)); k += 1

# head: neck, head, ears, stubble, mouth, nose, eyes, brows, glasses
part('Neck', 'cyl', (1, 0, 166), (13, 13, 10), 'skin2')
part('Head', 'sph', (1, 0, 187), (36, 34, 40), 'skin')
part('EarL', 'sph', (0, -17.5, 187), (6, 4, 9), 'skin2')
part('EarR', 'sph', (0, 17.5, 187), (6, 4, 9), 'skin2')
part('Stubble', 'sph', (4, 0, 177), (31, 32, 22), 'stubble')
part('Chin', 'sph', (14.5, 0, 172), (8, 12, 7), 'stubble')
part('Mouth', 'box', (18.6, 0, 178.5), (1.2, 8, 1.6), 'mouth')
part('SmileL', 'box', (18.2, -4.6, 179.4), (1.2, 2.6, 1.4), 'mouth', (0, 0, -30))
part('SmileR', 'box', (18.2, 4.6, 179.4), (1.2, 2.6, 1.4), 'mouth', (0, 0, 30))
part('Nose', 'sph', (19.2, 0, 185), (7, 6, 8), 'skin2')
for side, n in ((-1, 'L'), (1, 'R')):
    y = 7 * side
    part('Eye' + n, 'sph', (16.6, y, 191), (3, 6, 6), 'white')
    part('Iris' + n, 'sph', (17.9, y, 191), (2, 3.4, 3.6), 'iris')
    part('Brow' + n, 'box', (17.6, y, 197.5), (2, 8, 1.8), 'brow', (0, 0, -6 * side))
    # glasses: thin grey frame around each eye, arm to the ear
    gx = 19.6
    part('GlassTop' + n, 'box', (gx, y, 195), (1, 10, 1), 'frame')
    part('GlassBot' + n, 'box', (gx, y, 187.4), (1, 10, 1), 'frame')
    part('GlassOut' + n, 'box', (gx, y + 5 * side, 191.2), (1, 1, 8.6), 'frame')
    part('GlassIn' + n, 'box', (gx, y - 5 * side, 191.2), (1, 1, 8.6), 'frame')
    part('GlassArm' + n, 'box', (10.5, 16.6 * side, 193), (18, 0.9, 0.9), 'frame', (0, -4 * side, 0))
part('GlassBridge', 'box', (19.8, 0, 192.5), (1, 4, 1), 'frame')
# curly hair: a cap + many curls on top, sides and back (not on the forehead)
part('HairCap', 'sph', (-2, 0, 198), (37, 35, 22), 'hair')
part('HairBack', 'sph', (-6, 0, 189), (30, 34, 30), 'hair')
rng = random.Random(7)
k = 0
for _ in range(400):
    if k >= 60: break
    th = rng.uniform(0, 2 * math.pi)            # around the head
    ph = rng.uniform(0, math.radians(112))     # 0 = top
    front = math.cos(th) > 0.55
    if front and ph > math.radians(42): continue
    if math.cos(th) > -0.2 and ph > math.radians(95): continue   # low curls only at the back   # keep the forehead and face free
    r = 18.5
    x = 0 + r * math.sin(ph) * math.cos(th) * 1.0
    y = r * math.sin(ph) * math.sin(th) * 0.95
    z = 192 + r * math.cos(ph) * 1.05
    if z < 182 and abs(y) < 14 and x > -6: continue
    s = rng.uniform(8, 12.5)
    col = rng.choice(['hair', 'hair', 'hair2', 'hair3'])
    part('Curl%d' % k, 'sph', (x, y, z), (s, s, s * 0.9), col, (rng.uniform(-30, 30), rng.uniform(0, 360), rng.uniform(-30, 30)))
    k += 1


# ------------------------------------------------------------------ C++
def cpp():
    out = ['// GENERATED by Tools/player/mark_body.py - do not edit by hand, change the script.',
           '// Mark from Stronkie Soft: low-poly player made of basic shapes. Used by AStronkieCharacter.',
           '// MARK_PART(Name, Shape, X, Y, Z, SizeX, SizeY, SizeZ, Pitch, Yaw, Roll, R, G, B)']
    for name, shape, c, s, rot, col in P:
        r, g, b = C[col]
        out.append('MARK_PART(TEXT("%s"), %s, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.1ff, %.1ff, %.1ff, %.3ff, %.3ff, %.3ff)' % (
            name, {'box': 0, 'cyl': 1, 'sph': 2, 'cone': 3}[shape], *c, *s, *rot, r, g, b))
    p = os.path.join(ROOT, 'Plugins/StronkieKit/Source/StronkieKit/Private/Player/StronkieMarkBody.inl')
    open(p, 'w').write('\n'.join(out) + '\n')
    print(len(P), 'parts ->', p)


# ------------------------------------------------------------------ preview (simple ray marcher)
def preview():
    import numpy as np
    from PIL import Image

    def rotm(p, y, r):
        p, y, r = map(math.radians, (p, y, r))
        SP, CP, SY, CY, SR, CR = math.sin(p), math.cos(p), math.sin(y), math.cos(y), math.sin(r), math.cos(r)
        X = (CP * CY, CP * SY, SP)
        Y = (SR * SP * CY - CR * SY, SR * SP * SY + CR * CY, -SR * CP)
        Z = (-(CR * SP * CY + SR * SY), CY * SR - CR * SP * SY, CR * CP)
        return np.array([X, Y, Z])  # rows = local axes in world

    shapes = []
    for name, shape, c, s, rot, col in P:
        shapes.append((shape, np.array(c), np.array(s) / 2, rotm(*rot), np.array(C[col])))

    def render(cam_yaw, W=260, H=420):
        # orthographic camera looking at the body, from direction cam_yaw (0 = from the front)
        a = math.radians(cam_yaw)
        fwd = np.array([-math.cos(a), -math.sin(a), 0.0])
        right = np.array([-math.sin(a), math.cos(a), 0.0]) * -1
        up = np.array([0, 0, 1.0])
        scale = 220 / H
        xs = (np.arange(W) - W / 2) * scale
        zs = (H - np.arange(H)) * scale + 0
        gx, gz = np.meshgrid(xs, zs)
        origin = (-fwd * 200)[None, None, :] + gx[..., None] * right + gz[..., None] * up
        best = np.full((H, W), np.inf); colr = np.ones((H, W, 3)) * np.array([0.93, 0.92, 0.9])
        for shape, c, h, R, col in shapes:
            o = (origin - c) @ R.T / h; d = (fwd @ R.T) / h
            if shape == 'sph':
                A = d @ d; B = 2 * (o @ d); Cc = (o * o).sum(-1) - 1
                disc = B * B - 4 * A * Cc
                ok = disc > 0
                t = np.where(ok, (-B - np.sqrt(np.maximum(disc, 0))) / (2 * A), np.inf)
                nl = o + t[..., None] * d
            elif shape == 'cyl':
                A = d[0] ** 2 + d[1] ** 2; B = 2 * (o[..., 0] * d[0] + o[..., 1] * d[1]); Cc = o[..., 0] ** 2 + o[..., 1] ** 2 - 1
                disc = B * B - 4 * A * Cc
                t1 = np.where(disc > 0, (-B - np.sqrt(np.maximum(disc, 0))) / (2 * A + 1e-9), np.inf)
                z1 = o[..., 2] + t1 * d[2]
                t1 = np.where(np.abs(z1) <= 1, t1, np.inf)
                tc = np.inf
                if abs(d[2]) > 1e-6:
                    for sgn in (1, -1):
                        tt = (sgn - o[..., 2]) / d[2]; pp = o + tt[..., None] * d
                        tt = np.where((pp[..., 0] ** 2 + pp[..., 1] ** 2) <= 1, tt, np.inf)
                        tc = np.minimum(tc, tt)
                t = np.minimum(t1, tc)
                nl = o + t[..., None] * d; nl = np.where((t == t1)[..., None], nl * np.array([1, 1, 0]), nl * np.array([0, 0, 1]))
            else:  # box (cone drawn as box - not used)
                inv = 1 / np.where(np.abs(d) < 1e-9, 1e-9, d)
                t0 = (-1 - o) * inv; t1 = (1 - o) * inv
                tmin = np.minimum(t0, t1).max(-1); tmax = np.maximum(t0, t1).min(-1)
                t = np.where((tmax >= tmin) & (tmax > 0), tmin, np.inf)
                pp = o + t[..., None] * d
                ax = np.abs(pp).argmax(-1)
                nl = np.zeros_like(pp); np.put_along_axis(nl, ax[..., None], np.take_along_axis(np.sign(pp), ax[..., None], -1), -1)
            hit = (t < best) & (t > 0)
            n = (nl / h) @ R; n /= np.linalg.norm(n, axis=-1, keepdims=True) + 1e-9
            light = np.clip(n @ np.array([0.5, -0.4, 0.75]) / 1.0, 0, 1) * 0.6 + 0.45
            light = np.clip(light + 0.0, 0, 1.2)
            best = np.where(hit, t, best)
            colr = np.where(hit[..., None], np.clip(col * light[..., None], 0, 1), colr)
        return (colr ** (1 / 2.2) * 255).astype(np.uint8)

    imgs = [render(0), render(35), render(180)]
    out = np.concatenate(imgs, axis=1)
    os.makedirs(os.path.join(ROOT, 'Docs'), exist_ok=True)
    Image.fromarray(out).save(os.path.join(ROOT, 'Docs', 'player_preview.png'))
    print('preview -> Docs/player_preview.png')


cpp()
if '--nopreview' not in os.sys.argv:
    preview()
