"""Replace the Italian flag button in hudelements.png (region x 0..127, y 906..1013) by a Vietnamese flag
(red field, yellow star) keeping the game's gloss, rounded corners and black outline."""
import numpy as np, math
from PIL import Image, ImageDraw
SRC = r'E:\scratch\spelunky-wad\hudelements.png'
OUT = r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\build\hudelements.png'
im = Image.open(SRC).convert('RGBA')
a = np.array(im).astype(np.float32)
X0, X1, Y0, Y1 = 0, 128, 904, 1016
reg = a[Y0:Y1, X0:X1].copy()
rgb = reg[..., :3]; alpha = reg[..., 3]
luma = rgb @ np.array([0.299, 0.587, 0.114])
# flag interior = visible and not the black outline
inside = (alpha > 0) & (luma > 45)
cols = np.where(inside.any(axis=0))[0]; rows = np.where(inside.any(axis=1))[0]
fx0, fx1, fy0, fy1 = cols.min(), cols.max(), rows.min(), rows.max()
w = fx1 - fx0 + 1; t1 = fx0 + w // 3; t2 = fx0 + 2 * w // 3
mid_y = (fy0 + fy1) // 2
flat = {}
for nm, xs in (('g', (fx0 + 8, t1 - 4)), ('w', (t1 + 4, t2 - 4)), ('r', (t2 + 4, fx1 - 8))):
    flat[nm] = np.median(rgb[mid_y - 6:mid_y + 6, xs[0]:xs[1]].reshape(-1, 3), axis=0)
fl = {k: float(v @ np.array([0.299, 0.587, 0.114])) for k, v in flat.items()}
print('flag box', fx0, fx1, fy0, fy1, 'flat', {k: v.round() for k, v in flat.items()})
RED = np.array([222.0, 28.0, 22.0]); STAR = np.array([255.0, 230.0, 0.0])
out = reg.copy()
H, W = luma.shape
star = Image.new('L', (W * 4, H * 4), 0)
cx = (fx0 + fx1 + 1) / 2; cy = (fy0 + fy1 + 1) / 2; R = (fy1 - fy0 + 1) * 0.30; r = R * 0.382
pts = []
for k in range(10):
    ang = -math.pi / 2 + k * math.pi / 5; rad = R if k % 2 == 0 else r
    pts.append(((cx + rad * math.cos(ang)) * 4, (cy + rad * math.sin(ang)) * 4))
ImageDraw.Draw(star).polygon(pts, fill=255)
star = np.array(star.resize((W, H), Image.BOX)).astype(np.float32) / 255
RAT = np.zeros((H, W), np.float32)
for y in range(H):
    for x in range(W):
        nm = 'g' if x < t1 else ('w' if x < t2 else 'r')
        RAT[y, x] = luma[y, x] / max(fl[nm], 1.0)
for sx in (t1, t2):
    for x in range(sx - 2, sx + 2):
        RAT[:, x] = (RAT[:, sx - 3] * (sx + 1 - x) + RAT[:, sx + 2] * (x - sx + 3)) / 4.0
for y in range(H):
    for x in range(W):
        if not inside[y, x]: continue
        ratio = RAT[y, x]
        base = RED * (1 - star[y, x]) + STAR * star[y, x]
        if ratio <= 1: c = base * ratio
        else: c = base + (255 - base) * min(ratio - 1, 1.0) * 0.8
        out[y, x, :3] = np.clip(c, 0, 255)
a[Y0:Y1, X0:X1] = out
Image.fromarray(a.astype(np.uint8), 'RGBA').save(OUT, optimize=False)
im2 = Image.open(OUT)
chk = Image.new('RGBA', (256, 140), (60, 60, 60, 255)); chk.alpha_composite(im2.crop((0, 900, 256, 1024)).convert('RGBA').resize((256, 124)), (0, 8))
chk.resize((768, 420), Image.NEAREST).save(r'E:\002.Github\043.ReverseEngine\artifacts\spelunky\vi\build\flag_preview.png')
print('saved', OUT, __import__('os').path.getsize(OUT))


