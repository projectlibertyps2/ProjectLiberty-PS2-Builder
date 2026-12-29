"""Interface art of the player's own copy -> UI.DAT and BOWL.DAT. Usage: interface.py <GTA IV folder> <out>
UI.DAT: 64 bytes with the advance of each title letter, then TexD textures: 2 sheets of title letters (condensed face of fonts.wtd, cells of 16x32), 1 sheet with the outlined digits of the money and
the stars (16x32), 1 sheet of icons (network.wtd, 32x32), 1 with the four buttons (browser.wtd, 32x32); the pause menu has its own file, menu_art.py. BOWL.DAT: the screens of the bowling alley, 256x128 each.
WICON.DAT: the icons of the weapons (weapons.img), 128x64 each, 6144 bytes apart, in the order of weapons.c.
RADAR.DAT: the map of the radar (radar.img, 12x12 squares of 500 m): 64 bytes of palette, u16 32x32 with the place of each cell of 192 m (0 = only water), filled to 4096; then the cells, 128x128 of 4 bits (1.5 m a dot)."""
import os, struct, sys, numpy as np
RX = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux'); sys.path += [os.path.join(RX, 'read'), os.path.join(RX, 'reduce')]
import rage, texture as X
g, saida = sys.argv[1], sys.argv[2]
def txd(n): return rage.texturas(rage.Rsc(open(os.path.join(g, 'pc', 'textures', n + '.wtd'), 'rb').read()))
def abre(t, lado=1024):
    a = rage.decodifica(*t[:3], t[4], lado, t[3]); return a if a.shape[2] == 4 else np.dstack([a, np.full(a.shape[:2], 255, 'u1')])
def escala(a, w, h):
    H, W = a.shape[:2]; f = a.astype('f4'); k = f[..., 3:] / 255; f = np.concatenate([f[..., :3] * k, f[..., 3:]], 2); o = np.zeros((h, w, 4), 'f4'); ys = np.linspace(0, H, h + 1); xs = np.linspace(0, W, w + 1)
    for j in range(h):
        for i in range(w): o[j, i] = f[int(ys[j]):max(int(ys[j]) + 1, int(np.ceil(ys[j + 1]))), int(xs[i]):max(int(xs[i]) + 1, int(np.ceil(xs[i + 1])))].mean((0, 1))
    o[..., :3] = np.where(o[..., 3:] > 1, o[..., :3] / np.maximum(o[..., 3:], 1) * 255, 0); return o.clip(0, 255)
def texd(a):
    a = np.round(a).astype('u1'); h, w = a.shape[:2]; c, ix = np.unique(a.reshape(-1, 4), axis=0, return_inverse=True)
    if len(c) > 16: c, ix = np.unique(np.asarray(X.paleta(a, 16)[0]).reshape(-1, 4), axis=0, return_inverse=True)
    pal = np.zeros((16, 4), 'u1'); pal[:len(c)] = c[:16]; pal[:, 3] = (pal[:, 3].astype('u2') + 1) // 2; ix = ix.reshape(h, w).astype('u1')
    return struct.pack('<4H8x', 0, w, h, 0) + pal.tobytes() + (ix[:, ::2] | ix[:, 1::2] << 4).tobytes()
F = txd('fonts'); f1, f3 = abre(F['font1']), abre(F['font3']); CW, CH = 64, 80
# where each letter is: rows of 16 cells; the condensed face starts in the row of the parentheses of font3
COND = dict(zip("!$&'", range(5 * 16 + 12, 5 * 16 + 16))) | dict(zip("().0123456789:?A", range(6 * 16, 7 * 16))) | dict(zip('BCDEFGHIJKLMNOPQ', range(7 * 16, 8 * 16))) | dict(zip('RSTUVWXYZ', range(8 * 16, 8 * 16 + 9)))
TIT = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!$&'().:?-,/%+"; av = bytearray([6] * 64); fol = [np.zeros((128, 128, 4), 'f4') for _ in range(2)]
def cel(f, k): return f[k // 16 * CH:(k // 16 + 1) * CH, k % 16 * CW:(k % 16 + 1) * CW]
for i, ch in enumerate(TIT):
    if ch in COND: c = cel(f3, COND[ch]); kx = 1
    else: c = cel(f1, {'-': 11, ',': 10, '/': 13, '%': 3, '+': 9}[ch]); kx = .62
    v = np.flatnonzero((c[..., 3] > 60).any(0)); c = c[:, v[0]:v[-1] + 1]; w = int(np.clip(round(c.shape[1] * 32 / CH * kx * 1.1), 3, 15)); p = escala(c, w, 32); y, x = i % 32 // 8 * 32, i % 8 * 16
    fol[i // 32][y:y + 32, x:x + w, 3] = np.round(np.clip(p[..., 3] * 1.1, 0, 255) / 17) * 17; av[i] = w + 1
for f in fol: f[..., :3] = 255
din = np.zeros((64, 128, 4), 'f4')
for i, k in enumerate([8 * 16 + 6 + j for j in range(10)] + [9 * 16 + j for j in range(4)] + [9 * 16 + 9, 9 * 16 + 10]):  # $ 0 to 8, 9 : + -, star outline, star
    c = cel(f1, k); v = np.flatnonzero((c[..., 3] > 60).any(0)); l = np.flatnonzero((c[..., 3] > 60).any(1)); c = c[:, v[0]:v[-1] + 1]
    if i >= 14: c = c[l[0]:l[-1] + 1]
    w = min(16, round(c.shape[1] * 32 / CH)) if i < 14 else 16; av[50 + min(i, 13)] = av[50 + min(i, 13)] if i > 13 else w; p = escala(c, w, 32 if i < 14 else 16); din[i // 8 * 32:i // 8 * 32 + p.shape[0], i % 8 * 16:i % 8 * 16 + w] = p
N = txd('network'); ico = np.zeros((128, 128, 4), 'f4')
ICO = ['icon_w_kills', 'icon_w_deaths', 'icon_w_car_stolen', 'icon_w_criminal', 'icon_w_totaltime', 'icon_w_score', 'icon_w_ranking', 'icon_w_positions', 'icon_w_tasks_completed', 'icon_w_player', 'icon_w_holdingstash', 'icon_w_vip', 'icon_w_territory', 'icon_w_bestlap', 'icon_w_team_kill']
for i, n in enumerate(ICO): ico[i // 4 * 32:i // 4 * 32 + 32, i % 4 * 32:i % 4 * 32 + 32] = escala(abre(N[n]), 32, 32)
sp = escala(abre(txd('hud')['cd_spinner']), 32, 32); ico[96:128, 96:128] = sp; ico[..., :3] = np.round(ico[..., :3] / 51) * 51; ico[..., 3] = np.round(ico[..., 3] / 85) * 85
bot = np.zeros((32, 128, 4), 'f4'); W = txd('browser')
for i, n in enumerate(('p_cross', 'p_circle', 'p_square', 'p_triangle')): a = abre(W[n]); v = np.flatnonzero((a[..., 3] > 60).any(0)); l = np.flatnonzero((a[..., 3] > 60).any(1)); bot[1:31, i * 32 + 1:i * 32 + 31] = escala(a[l[0]:l[-1] + 1, v[0]:v[-1] + 1], 30, 30)
out = bytes(av) + b''.join(map(texd, fol)) + texd(din) + texd(ico) + texd(bot)
open(os.path.join(saida, 'UI.DAT'), 'wb').write(out); B = txd('bowling')
BO = ['start2_screen_rs', 'strike_screen_rs', 'spare_screen_rs', 'gutterball_screen_rs', 'split_screen_rs', 'turkey_screen_rs', 'hot_screen_rs', 'kingpin_screen_rs', 'perfect_rs']
bo = b''.join(b + b'\0' * (-len(b) % 2048) for b in ((lambda a: texd(a[:, :128]) + texd(a[:, 128:]))(escala(abre(B[n]), 256, 128)) for n in BO)); open(os.path.join(saida, 'BOWL.DAT'), 'wb').write(bo); print(f'UI.DAT {len(out) // 1024} KB, BOWL.DAT {len(bo) // 1024} KB')
CH = rage.chave(os.path.join(g, 'GTAIV.exe')); img = lambda n: rage.Img(os.path.join(g, 'pc', 'models', 'cdimages', n + '.img'), CH); WI = img('weapons'); w = b''
for n in ('', 'w_glock', 'w_uzi', 'w_shotgun', 'w_ak47', 'w_grenade', 'rpg', 'w_mp5', 'w_m4', 'w_bat', 'w_eagle', 'w_pumpshot', 'w_psg1', 'w_rifle', 'w_knife', 'w_molotov', 'w_cue'):
    if n: t = rage.texturas(rage.Rsc(WI.ler(n + '.wtd'))); t = t.get('icon') or t['w_cueicon']
    else: t = txd('hud')['fist_icon']
    a = escala(abre(t, 128), 128, 64); w += texd(a).ljust(6144, b'\0')
open(os.path.join(saida, 'WICON.DAT'), 'wb').write(w)
def mark(n): a = abre(txd('hud')[n], 128).astype('f4'); a[..., :3] = 255; return a
open(os.path.join(saida, 'SCOPE.DAT'), 'wb').write(texd(mark('scope_bit_1')) + texd(mark('scope_bit_2')))  # r88: the marks of the rifle scope
RI = img('radar'); M = np.zeros((4096, 4096, 3), 'u1'); agua = None  # 1.5 m a dot; 0,0 = the corner of the 32x32 cells
P0, Q0 = -3072, -3072; LX, LZ = (np.arange(4096) + .5) * 1.5 + P0 - 150, 575 - ((np.arange(4096) + .5) * 1.5 + Q0)  # game metres -> original metres
C, L = np.floor((LX + 3000) / 500).astype(int), np.floor((3000 - LZ) / 500).astype(int)
for n in range(144):
    if f'radar{n:02d}.wtd' not in RI.itens: continue
    t = list(rage.texturas(rage.Rsc(RI.ler(f'radar{n:02d}.wtd'))).values())[0]; a = abre(t, 512); f = 500 / a.shape[0]; ix, iz = np.flatnonzero(C == n % 12), np.flatnonzero(L == n // 12); q = np.pad(a[..., :3].astype('f4'), ((1, 1), (1, 1), (0, 0)), 'edge')
    u, v = ((LX[ix] + 3000) % 500) / f, ((3000 - LZ[iz]) % 500) / f; u, v = np.clip(u, 0, a.shape[1] - 1).astype(int) + 1, np.clip(v, 0, a.shape[0] - 1).astype(int) + 1
    if len(ix) and len(iz): M[iz[0]:iz[-1] + 1, ix[0]:ix[-1] + 1] = ((q[v] + q[v - 1])[:, u] + (q[v] + q[v - 1])[:, u - 1]) / 4
am = M[::5, ::5].reshape(-1, 3); am = am[am.max(1) > 8]; c, k = np.unique(am, axis=0, return_counts=True); agua = c[k.argmax()].astype(int); print('water', agua, 'colours', len(c))
M[(np.abs(M.astype('i2') - agua).max(2) < 3) | (M.max(2) < 3)] = agua; c, k = np.unique(M[::3, ::3].reshape(-1, 3) // 6 * 6, axis=0, return_counts=True); cores = [agua]  # 16 colours: water first, then the ones that explain most of the map
while len(cores) < 16: d = np.min([((c - q) ** 2).sum(1) for q in cores], 0) * np.sqrt(k); cores.append(c[d.argmax()].astype(int))
for _ in range(12):
    d = np.stack([((c - q) ** 2).sum(1) for q in cores]).argmin(0)
    for i in range(1, 16):
        if (d == i).any(): cores[i] = (c[d == i] * np.sqrt(k[d == i])[:, None]).sum(0) / np.sqrt(k[d == i]).sum()
co = np.array(cores, 'f4'); ind = np.zeros((32, 32), 'u2'); cel_ = []; todo = np.zeros((4096, 4096), 'u1')
for j in range(32): f = M[j * 128:j * 128 + 128].astype('f4'); todo[j * 128:j * 128 + 128] = ((f[:, :, None] - co) ** 2).sum(3).argmin(2)
for j in range(32):
    for i in range(32):
        q = todo[j * 128:j * 128 + 128, i * 128:i * 128 + 128]
        if q.any(): cel_.append((q[:, ::2] | q[:, 1::2] << 4).tobytes()); ind[j, i] = len(cel_)
pal = np.full((16, 4), 128, 'u1'); pal[:, :3] = co.round(); open(os.path.join(saida, 'RADAR.DAT'), 'wb').write((pal.tobytes() + ind.tobytes()).ljust(4096, b'\0') + b''.join(cel_)); print(f'WICON.DAT {len(w) // 1024} KB, RADAR.DAT {len(cel_) * 8 + 4} KB')
if len(sys.argv) > 3:
    arq = sys.argv[3]; sys.argv[3] = saida; import internet as I; q = np.zeros((784, 1100, 4), 'f4'); q[..., :3] = (70, 70, 120)
    def cola(a, x, y): h, w = a.shape[:2]; k = a[..., 3:] / 255; q[y:y + h, x:x + w, :3] = a[..., :3] * k + q[y:y + h, x:x + w, :3] * (1 - k)
    cola(bot, 560, 0); cola(np.dstack([co[todo[::11, ::11]], np.full((373, 373), 255, 'f4')]), 600, 20); cola(fol[0], 0, 0); cola(fol[1], 130, 0); cola(din, 260, 0); cola(ico, 400, 0); cola(abre(B['scoreboard'])[:, :], 0, 400); cola(abre(B['scoreboard_v1']), 520, 400)
    I.png(arq, np.ascontiguousarray(q[..., :3].clip(0, 255).astype('u1')))
