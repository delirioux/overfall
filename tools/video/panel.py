# the clean Mk1 panel (no lit pads, plain F keys, grey PLAY, no knob arcs) and its geometry
import cv2, numpy as np, json
S = 1957 / 1300
im = cv2.imread('/mnt/user-data/uploads/08b5a651-image.png')[..., :3].copy()
def sc(v): return int(round(v * S))
# pads: the whole pad field again from pad 16 (unlit, no glow near it) on a panel strip from between knob 4 and DATA
from PIL import Image, ImageDraw, ImageFont
P0 = (1802, 395); PITCH = 111.4; PW_ = 99
PADS = [(int(round(P0[0] - (3 - c) * PITCH)), int(round(P0[1] - (3 - r) * PITCH)), PW_, 100) for r in range(4) for c in range(4)]
zx0, zy0, zx1, zy1 = 1425, 28, 1936, 518
strip = im[zy0:zy1, 1912:1930]
bg = np.tile(strip, (1, (zx1 - zx0) // 18 + 1, 1))[:, :zx1 - zx0]
m8 = 10
pad = im[P0[1] - m8:P0[1] + 100 + m8, P0[0] - m8:P0[0] + PW_ + m8].copy()
fm = np.ones((zy1 - zy0, zx1 - zx0), np.float32); fm[:, :18] = np.linspace(0, 1, 18)[None]; fm[:, -6:] = 0; fm[:12, :] *= np.linspace(0, 1, 12)[:, None]; fm[-10:, :] *= np.linspace(1, 0, 10)[:, None]
roi = im[zy0:zy1, zx0:zx1]; roi[:] = (bg * fm[..., None] + roi * (1 - fm[..., None])).astype(np.uint8)
dg = np.zeros(pad.shape[:2], np.uint8); dg[m8 + 9:m8 + 27, m8 + 8:m8 + 34] = 255
pad = cv2.inpaint(pad, dg, 5, cv2.INPAINT_TELEA)
pm = np.zeros(pad.shape[:2], np.float32); cv2.rectangle(pm, (4, 4), (pad.shape[1] - 5, pad.shape[0] - 5), 1.0, -1); pm = cv2.GaussianBlur(pm, (0, 0), 3)[..., None]
for x, y, w, h in PADS:
    r = im[y - m8:y + 100 + m8, x - m8:x + PW_ + m8]; r[:] = (pad * pm + r * (1 - pm)).astype(np.uint8)
FNT = ImageFont.truetype('/usr/share/fonts/opentype/inter/Inter-SemiBold.otf', 15)
pil = Image.fromarray(cv2.cvtColor(im, cv2.COLOR_BGR2RGB)); d = ImageDraw.Draw(pil)
for k, (x, y, w, h) in enumerate(PADS): d.text((x + 11, y + 9), str(k + 1), font=FNT, fill=(150, 152, 158))
im = cv2.cvtColor(np.array(pil), cv2.COLOR_RGB2BGR)
# F keys and knobs
F = [(sc(a), sc(291), sc(b - a), sc(23)) for a, b in [(112, 165), (172, 225), (232, 286), (292, 346), (352, 406), (412, 466)]]
def rowfill(roi, x0, x1, src):                         # each row's face colour over x0..x1 (from the columns in src)
    for r in range(roi.shape[0]):
        roi[r, x0:x1] = np.percentile(roi[r, src], 35, axis=0)
for x, y, w, h in F:                                     # the labels away
    roi = im[y:y + h, x:x + w]
    rowfill(roi[6:h - 6], 6, w - 6, np.r_[6:12, w - 12:w - 6])
K = [(sc(a), sc(279), sc(b - a), sc(36)) for a, b in [(499, 567), (575, 643), (651, 719), (726, 794), (802, 870), (877, 945)]]
T = [(sc(a), sc(514), sc(58), sc(58)) for a in (49, 115, 181, 247, 313)]
# PLAY: grey like STOP, with its triangle
xs, ys, w, h = T[3]; xp = T[4][0]
stop = im[ys - 6:ys + h + 10, xs - 6:xs + w + 6].copy()
cx, cy = w // 2 + 6, h // 2 + 6
rowfill(stop[cy - 24:cy + 24], cx - 22, cx + 22, np.r_[cx - 34:cx - 26, cx + 26:cx + 34])
tri = np.int32([[cx - 9, cy - 12], [cx - 9, cy + 12], [cx + 12, cy]])
cv2.fillConvexPoly(stop, tri, (225, 225, 225), cv2.LINE_AA)
im[ys - 6:ys + h + 10, xp - 6:xp + w + 6] = stop
# knob arcs away (each annulus from its own half turned by 180°)
KN = {0: (801.5, 131.5, 44, 51), 1: (927.5, 131.5, 44, 51), 2: (1054.5, 131.5, 44, 51), 3: (1179.5, 131.5, 44, 51), 6: (1362.5, 156.5, 60, 69)}
hsv = cv2.cvtColor(im, cv2.COLOR_BGR2HSV)
org = ((hsv[..., 0] < 25) & (hsv[..., 1] > 120) & (hsv[..., 2] > 90)).astype(np.uint8)
for k, (x, y, rc, ra) in KN.items():
    R = ra + 12; x0, y0 = int(x) - R, int(y) - R
    roi = im[y0:y0 + 2 * R + 1, x0:x0 + 2 * R + 1]; rot = cv2.rotate(roi, cv2.ROTATE_180)
    m = cv2.dilate(org[y0:y0 + 2 * R + 1, x0:x0 + 2 * R + 1], np.ones((5, 5), np.uint8)).astype(bool)
    roi[m] = rot[m]
cv2.imwrite('/tmp/vid/panel.png', im)
json.dump(dict(PADS=PADS, F=F, K=K, T=T, KN=KN, LCD=(170, 65, 532, 355),
               RND={16: (sc(58), sc(169), sc(21)), 17: (sc(58), sc(232), sc(21)), 6: (sc(58), sc(295), sc(21))}), open('/tmp/vid/geom.json', 'w'))
