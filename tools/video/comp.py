# Overfall on the VIBE FM Mk1: the recorded run (screens + LEDs at 30 fps) on the panel, flat and in 3D
import cv2, numpy as np, json, math, sys, subprocess, os
sys.path.insert(0, os.path.dirname(__file__)); import story
FPS = 30; N = int(story.END * FPS); OW, OH = 960, 540
FR = '/tmp/vid/work/fr'
P = cv2.imread('/tmp/vid/panel.png'); G = json.load(open('/tmp/vid/geom.json'))
src = cv2.imread('/mnt/user-data/uploads/08b5a651-image.png')[..., :3]
hsv = cv2.cvtColor(src, cv2.COLOR_BGR2HSV); om = (hsv[..., 0] < 25) & (hsv[..., 1] > 150) & (hsv[..., 2] > 150)
ORANGE = tuple(int(v) for v in src[om].mean(0))
DX0, DY0, DW, DH = 9, 11, 1943, 1045                       # the device in the picture
CR = 34                                                     # its corner radius
# --- the knobs: caps turn with the events, the arcs with them (1-4: from the left end; DATA: its marker)
KN = {int(k): v for k, v in G['KN'].items()}
CAP = {}
for k, (x, y, rc, ra) in KN.items():
    r = int(rc) + 2; xi, yi = int(round(x)), int(round(y))
    m = np.zeros((2 * r + 1, 2 * r + 1), np.float32); cv2.circle(m, (r, r), int(rc), 1.0, -1, cv2.LINE_AA)
    CAP[k] = (P[yi - r:yi + r + 1, xi - r:xi + r + 1].copy(), cv2.GaussianBlur(m, (3, 3), 0.7)[..., None], xi, yi, r)
STEP = {0: 2.5, 1: 2.5, 2: 2.5, 3: 2.5, 6: 12.0}
ENC = {}
for k in KN:
    v = 0.1 if k != 6 else 0.0; lst = []
    for t, kind, i, val in sorted(story.EV):
        if kind != 'e' or i != k: continue
        d = math.copysign(STEP[k], val)
        if k != 6:
            nv = min(max(v + d / 300.0, 0.0), 1.0); d = (nv - v) * 300.0; v = nv
        lst.append((t, d))
    ENC[k] = lst
def kang(k, t):                                             # degrees turned at t (each detent eased in over 80 ms)
    return sum(d * min(max((t - t0) / 0.08, 0.0), 1.0) for t0, d in ENC[k] if t0 <= t)
PRESS = [(t, i) for t, kind, i, v in story.EV if kind == 'b']
def pressed(i, t): return any(0 <= t - t0 < 0.16 for t0, j in PRESS if j == i)
# --- the buttons the LEDs and presses light (rects; round ones as (cx, cy, r))
BR = {}
for i, r in enumerate(G['F']): BR[i] = tuple(r)
for i, r in enumerate(G['K']): BR[10 + i] = tuple(r)
for i, k in zip((7, 8, 21, 22, 23), G['T']): BR[i] = tuple(k)
RND = {int(k): v for k, v in G['RND'].items()}
PADS = G['PADS']
lx, ly, lw, lh = 169, 63, 534, 357                          # the screen
smask = np.zeros((lh, lw), np.float32); cv2.rectangle(smask, (3, 3), (lw - 4, lh - 4), 1.0, -1); smask = cv2.GaussianBlur(smask, (0, 0), 1.2)[..., None]
def col(rgb): return np.array([rgb & 255, (rgb >> 8) & 255, (rgb >> 16) & 255], np.float32)
last_leds = None
def frame(i):
    global last_leds
    t = i / FPS; fr = P.copy()
    s = cv2.imread(f'{FR}/v{i:04d}.png'); s = cv2.resize(s, (lw, lh), interpolation=cv2.INTER_CUBIC)
    roi = fr[ly:ly + lh, lx:lx + lw]; roi[:] = (s * smask + roi * (1 - smask)).astype(np.uint8)
    for k, (patch, m, xi, yi, r) in CAP.items():
        a = kang(k, t); x, y, rc, ra = KN[k]
        if abs(a) > 0.01:
            M = cv2.getRotationMatrix2D((r, r), -a, 1.0)
            rp = cv2.warpAffine(patch, M, patch.shape[1::-1], flags=cv2.INTER_LINEAR, borderMode=cv2.BORDER_REPLICATE)
        else: rp = patch
        if k == 6 and pressed(24, t): rp = (rp * 0.8).astype(np.uint8)
        roi = fr[yi - r:yi + r + 1, xi - r:xi + r + 1]; roi[:] = (rp * m + roi * (1 - m)).astype(np.uint8)
        c = (int(round(x * 8)), int(round(y * 8)))
        if k == 6: a0, a1 = -48 + a, -16 + a; rr = 69
        else: a0, a1 = 120, 120 + 30 + a; rr = 51
        cv2.ellipse(fr, c, (rr * 8, rr * 8), 0, a0, a1, ORANGE, 6, cv2.LINE_AA, 3)
    try: L = json.load(open(f'{FR}/v{i:04d}.leds.json')); last_leds = L
    except FileNotFoundError: L = last_leds
    q = cv2.resize(fr, (DW // 4 + 3, DH // 4 + 3)) * 0 if False else None
    glow = np.zeros((fr.shape[0] // 4, fr.shape[1] // 4, 3), np.float32)
    for k, (x, y, w, h) in enumerate(PADS):
        rgb, lv = L['pad'][k], L['lvl'][k]
        if not rgb or lv <= 0: continue
        cc = col(rgb); a = min(1.0, 0.3 + 0.9 * lv)
        r_ = fr[y + 5:y + h - 5, x + 5:x + w - 5].astype(np.float32); fr[y + 5:y + h - 5, x + 5:x + w - 5] = (r_ * (1 - a * 0.75) + cc * a * 0.75).clip(0, 255).astype(np.uint8)
        cv2.rectangle(glow, (x // 4, y // 4), ((x + w) // 4, (y + h) // 4), (cc * a).tolist(), -1)
    for b, R in list(BR.items()) + list(RND.items()):
        rgb, lv = L['btn'][b], L['blvl'][b]; pr = pressed(b, t)
        if (not rgb or lv <= 0) and not pr: continue
        if len(R) == 4:
            x, y, w, h = R; r_ = fr[y + 3:y + h - 3, x + 3:x + w - 3].astype(np.float32)
            if rgb and lv > 0:
                cc = col(rgb); a = min(1.0, lv); r_ = r_ * (1 - a * 0.5) + cc * a * 0.5
                cv2.rectangle(glow, (x // 4, y // 4), ((x + w) // 4, (y + h) // 4), (cc * a * 0.6).tolist(), -1)
            if pr: r_ *= 0.72
            fr[y + 3:y + h - 3, x + 3:x + w - 3] = r_.clip(0, 255).astype(np.uint8)
        else:
            cx, cy, rr = R; m = np.zeros((2 * rr, 2 * rr), np.float32); cv2.circle(m, (rr, rr), rr - 2, 1.0, -1, cv2.LINE_AA); m = m[..., None]
            r_ = fr[cy - rr:cy + rr, cx - rr:cx + rr].astype(np.float32); o = r_.copy()
            if rgb and lv > 0: cc = col(rgb); a = min(1.0, lv); o = o * (1 - a * 0.5) + cc * a * 0.5
            if pr: o *= 0.72
            fr[cy - rr:cy + rr, cx - rr:cx + rr] = (o * m + r_ * (1 - m)).clip(0, 255).astype(np.uint8)
    glow = cv2.GaussianBlur(glow, (0, 0), 6)
    fr = cv2.add(fr, cv2.resize((glow * 0.55).clip(0, 255).astype(np.uint8), fr.shape[1::-1], interpolation=cv2.INTER_LINEAR))
    return fr[DY0:DY0 + DH, DX0:DX0 + DW]
# --- the scene around it
yy, xx = np.mgrid[0:OH, 0:OW]; rad = np.sqrt(((xx - OW / 2) / OW) ** 2 + ((yy - OH * 0.45) / OH) ** 2)
BG = np.zeros((OH, OW, 3), np.float32)
for c, (a, b) in enumerate([(52, 8), (30, 10), (18, 6)]): BG[..., c] = a * (1 - rad * 1.4).clip(0, 1) + b
BG = BG.clip(0, 255).astype(np.uint8)
TW = 1400; TH_ = int(round(TW * DH / DW))                  # the panel's size for the warp
amask = np.zeros((TH_, TW), np.uint8); cr = int(CR * TW / DW)
cv2.rectangle(amask, (cr, 0), (TW - 1 - cr, TH_ - 1), 255, -1); cv2.rectangle(amask, (0, cr), (TW - 1, TH_ - 1 - cr), 255, -1)
for cx_, cy_ in [(cr, cr), (TW - 1 - cr, cr), (cr, TH_ - 1 - cr), (TW - 1 - cr, TH_ - 1 - cr)]: cv2.circle(amask, (cx_, cy_), cr, 255, -1, cv2.LINE_AA)
def outline(n=36):                                          # the rounded rectangle, in panel pixels (TW scale), clockwise
    pts = []
    for (cx_, cy_, a0) in [(TW - cr, cr, -90), (TW - cr, TH_ - cr, 0), (cr, TH_ - cr, 90), (cr, cr, 180)]:
        for j in range(n + 1):
            a = math.radians(a0 + 90 * j / n); pts.append((cx_ + cr * math.cos(a), cy_ + cr * math.sin(a)))
    return np.array(pts, np.float32)
OL = outline()
def ease(x): x = min(max(x, 0.0), 1.0); return x * x * (3 - 2 * x)
def lerp(a, b, k): return a + (b - a) * k
# camera keys: t, yaw, pitch, dist, look x, look y (on the panel, 0..1)
KEYS = [(0, -34, 58, 3.5, 0.5, 0.52), (6, -8, 40, 2.6, 0.5, 0.5), (11.5, 6, 36, 2.5, 0.5, 0.48),
        (14.5, -4, 30, 1.55, 0.42, 0.28), (24, 5, 28, 1.5, 0.45, 0.27), (31, -3, 30, 1.6, 0.4, 0.28),
        (34, 0, 34, 2.2, 0.45, 0.35), (41.5, 3, 34, 2.25, 0.45, 0.36),
        (44.5, -2, 27, 1.4, 0.36, 0.26), (54.5, 4, 26, 1.35, 0.4, 0.25), (60, 0, 28, 1.45, 0.38, 0.27),
        (64, -10, 38, 2.4, 0.5, 0.45), (70, 8, 42, 2.7, 0.5, 0.48), (74.5, 0, 60, 4.2, 0.5, 0.75)]
def cam(t):
    for a, b in zip(KEYS, KEYS[1:]):
        if t <= b[0]:
            k = ease((t - a[0]) / (b[0] - a[0])); return [lerp(a[j], b[j], k) for j in range(1, 6)]
    return list(KEYS[-1][1:])
DEPTH = 0.032 / 0.40                                        # 3.2 cm on a 40 cm wide panel (in panel widths)
def project(xy, z, yaw, pit, dist, lx_, ly_):
    Wd = 2.76; Hd = Wd * TH_ / TW
    X = (xy[:, 0] / TW - lx_) * Wd; Y = -(xy[:, 1] / TH_ - ly_) * Hd; Z = np.full(len(xy), z * Wd, np.float32)
    cy, sy = math.cos(math.radians(yaw)), math.sin(math.radians(yaw)); cp, sp = math.cos(math.radians(pit)), math.sin(math.radians(pit))
    x = cy * X + sy * Z; zz = -sy * X + cy * Z
    y2 = cp * Y - sp * zz; z2 = sp * Y + cp * zz + dist; f = 1.25 * OW / 2
    return np.stack([OW / 2 + f * x / z2, OH / 2 - f * y2 / z2], 1).astype(np.float32), z2
LOGO = cv2.imread('/tmp/vid/logo.png', cv2.IMREAD_UNCHANGED)
def logo_at(out, w, x, y, a):
    if a <= 0: return out
    lg = cv2.resize(LOGO, (w, int(w * LOGO.shape[0] / LOGO.shape[1])), interpolation=cv2.INTER_AREA)
    al = lg[..., 3:4].astype(np.float32) / 255 * a; h = lg.shape[0]
    roi = out[y:y + h, x:x + w]; roi[:] = (lg[..., :3] * al + roi * (1 - al)).astype(np.uint8); return out
def three_d(dev, t):
    yaw, pit, dist, lx_, ly_ = cam(t)
    top, _ = project(OL, 0.0, yaw, pit, dist, lx_, ly_); bot, zb = project(OL, DEPTH, yaw, pit, dist, lx_, ly_)
    out = BG.copy()
    sh = np.zeros((OH, OW), np.uint8); cv2.fillPoly(sh, [(bot + np.float32([0, 18])).astype(np.int32)], 255); sh = cv2.GaussianBlur(sh, (0, 0), 22)
    out = (out * (1 - 0.7 * sh[..., None] / 255.0)).astype(np.uint8)
    n = len(OL); segs = []
    for j in range(n):
        j2 = (j + 1) % n; d = OL[j2] - OL[j]; nx, ny = d[1], -d[0]          # (outward normal, panel coords: y down)
        ln = math.hypot(nx, ny) or 1; nx, ny = nx / ln, ny / ln
        shade = 0.55 + 0.45 * max(0.0, ny) * 0.9 + 0.12 * nx                # the front catches the light
        segs.append(((zb[j] + zb[j2]) / 2, j, j2, shade))
    for _, j, j2, shade in sorted(segs, reverse=True):
        poly = np.int32(np.round([top[j], top[j2], bot[j2], bot[j]]))
        c = (np.array([40, 37, 35]) * shade).tolist(); cv2.fillConvexPoly(out, poly, c, cv2.LINE_AA)
    Hm = cv2.getPerspectiveTransform(np.float32([[0, 0], [TW, 0], [TW, TH_], [0, TH_]]),
                                     project(np.float32([[0, 0], [TW, 0], [TW, TH_], [0, TH_]]), 0.0, yaw, pit, dist, lx_, ly_)[0])
    w = cv2.warpPerspective(dev, Hm, (OW, OH), flags=cv2.INTER_LINEAR)
    mk = cv2.warpPerspective(amask, Hm, (OW, OH), flags=cv2.INTER_LINEAR)[..., None] / 255.0
    out = (w * mk + out * (1 - mk)).astype(np.uint8)
    cv2.polylines(out, [np.int32(np.round(top[len(OL) // 4:len(OL) * 3 // 4 + 1]))], False, (78, 74, 70), 1, cv2.LINE_AA)   # (the front edge in the light)
    return out
FW = 940; FH = int(round(FW * DH / DW)); FMASK = cv2.resize(amask, (FW, FH), interpolation=cv2.INTER_AREA)[..., None] / 255.0
def flat(dev):
    out = BG.copy(); d = cv2.resize(dev, (FW, FH), interpolation=cv2.INTER_AREA); x0, y0 = (OW - FW) // 2, (OH - FH) // 2
    roi = out[y0:y0 + FH, x0:x0 + FW]; roi[:] = (d * FMASK + roi * (1 - FMASK)).astype(np.uint8); return out
END0 = story.LOGO
def endcard(out, t, big):
    k = ease((t - END0) / 1.5)
    if k <= 0: return out
    out = (out * (1 - 0.88 * k)).astype(np.uint8)
    w = 520 if big else 480; h = int(w * LOGO.shape[0] / LOGO.shape[1])
    out = logo_at(out, w, (OW - w) // 2, (OH - h) // 2 - 30, k)
    txt = 'a live groovebox for the VIBE FM  -  open source  -  by delirioux'
    (tw, th), _ = cv2.getTextSize(txt, cv2.FONT_HERSHEY_DUPLEX, 0.62, 1)
    ov = out.copy(); cv2.putText(ov, txt, ((OW - tw) // 2, (OH + h) // 2 + 10), cv2.FONT_HERSHEY_DUPLEX, 0.62, (235, 242, 234), 1, cv2.LINE_AA)
    return cv2.addWeighted(ov, k, out, 1 - k, 0)
def enc(path):
    return subprocess.Popen(['ffmpeg', '-v', 'error', '-y', '-f', 'rawvideo', '-pix_fmt', 'bgr24', '-s', f'{OW}x{OH}', '-r', str(FPS), '-i', '-',
                             '-c:v', 'libx264', '-preset', 'veryfast', '-crf', '24', '-pix_fmt', 'yuv420p', path], stdin=subprocess.PIPE)
if __name__ == '__main__':
    if sys.argv[1] == 'test':
        for i in map(int, sys.argv[2:]):
            dev = cv2.resize(frame(i), (TW, TH_), interpolation=cv2.INTER_AREA); t = i / FPS
            cv2.imwrite(f'/tmp/vid/work/t3d_{i}.jpg', endcard(three_d(dev, t), t, True)); cv2.imwrite(f'/tmp/vid/work/tfl_{i}.jpg', endcard(flat(dev), t, False))
    else:
        a, b = enc('/tmp/vid/flat_tmp.mp4'), enc('/tmp/vid/d3_tmp.mp4')
        for i in range(N):
            dev = cv2.resize(frame(i), (TW, TH_), interpolation=cv2.INTER_AREA); t = i / FPS
            b.stdin.write(endcard(three_d(dev, t), t, True).tobytes()); a.stdin.write(endcard(flat(dev), t, False).tobytes())
        a.stdin.close(); b.stdin.close()
        if a.wait() == 0 and b.wait() == 0:
            os.replace('/tmp/vid/flat_tmp.mp4', '/tmp/vid/flat.mp4'); os.replace('/tmp/vid/d3_tmp.mp4', '/tmp/vid/d3.mp4'); print('ok')
