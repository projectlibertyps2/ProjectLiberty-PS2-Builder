"""r85: repairs the breakable objects of COLIS.DAT and adds the ones that were left out.
Usage: extra_objects.py <folder with MUNDO.IDX, COLIS.*> <builds/redux> <output folder>
1. Old files have the box of every rotated object mirrored around its foot (the arm of a traffic light on the wrong side): each record is replaced in place.
2. Long traffic lights, pedestrian signals and small site lights are appended at the end of their chunk.
Existing blocks and objects keep their numbers. Last byte = 1: faces of this object may still be in the blocks, and the game ignores them once it is down."""
import json, os, re, struct, sys, numpy as np
from collision import R, X, TIPOS, rot, le_idx
out = sys.argv[3]; NEW = re.compile(r'^(bm_nytraflite|bm_nypedcross|cj_ind_light_[34]$)'); T, C = le_idx(); CH = {(c[0], c[1]): i for i, c in enumerate(C)}; PT, add, fix, many = {}, {}, {}, 0
u8 = lambda v: int(np.clip(round(v), 0, 255)); s8 = lambda v: int(np.clip(round(v), -127, 127))
def box(P, c, s): w = P @ rot(c['quat'], s).T + c['pos']; w = np.column_stack([w[:, 0] + 150, w[:, 2], 575 - w[:, 1]]); return w, w.min(0), w.max(0)
def record(w, a, b, tp, cell=None, last=0):
    s = b - a; foot = w[w[:, 1] < a[1] + max(.5, min(1.2, s[1] * .4))]; pc = (foot.min(0) + foot.max(0)) / 2; r = min(max(np.ptp(foot[:, 0]), np.ptp(foot[:, 2])) / 2, 1.2); cell = cell or (int(np.floor(pc[0] / T)), int(np.floor(-pc[2] / T)))
    mx, mz = (a[0] + b[0]) / 2, (a[2] + b[2]) / 2; q = [int(v) for v in ((mx - cell[0] * T) * 256, (mz + cell[1] * T) * 256)]
    return cell, None if max(map(abs, q)) > 32767 else struct.pack('<2hf5B2bB', *q, a[1], u8(s[1] * 20), u8(s[0] * 25), u8(s[2] * 25), u8(r * 100), tp, s8((pc[0] - mx) * 25), s8((pc[2] - mz) * 25), last)
I = json.load(open(os.path.join(X, 'redux', 'instancias.json'))); I = I if isinstance(I, list) else next(v for v in I.values() if isinstance(v, list))
for c in I:
    name = c['nome'] or ''
    if not c.get('folha', 1) or c.get('motivo'): continue
    tp = next((t for t, r in TIPOS if re.match(r, name)), None)
    if tp is None and not NEW.match(name): continue
    if name not in PT:
        f = os.path.join(X, 'redux', 'modelos', name + '.npz'); PT[name] = None
        if os.path.exists(f):
            with np.load(f, allow_pickle=True) as z: P = [z[k] for k in z.files if k.endswith('_pos')]
            if P: PT[name] = np.concatenate(P).astype(float)
    P = PT[name]
    if P is None: continue
    w, a, b = box(P, c, 1)
    if tp is not None:
        w0, a0, b0 = box(P, c, -1); s = b0 - a0
        if s[1] >= .25 and max(s[0], s[2]) <= 9 and s[1] <= 12.5:  # listed by the first pass
            cell, old = record(w0, a0, b0, tp)
            if old: fix[cell, old[:15]] = record(w, a, b, tp, cell, int(max(abs(a - a0).max(), abs(b - b0).max()) > .3))[1]
            continue
    s = b - a
    if not NEW.match(name) or s[1] < .25 or max(s[0], s[2]) > 10.6 or s[1] > 12.7: continue
    cell, r = record(w, a, b, 0, None, 1)
    if cell in CH and r: add.setdefault(CH[cell], []).append(r); many += 1
idx = np.frombuffer(open(os.path.join(R, 'COLIS.IDX'), 'rb').read(), '<u4').reshape(-1, 2); new = []; pos = used = seen = fixed = lost = 0; os.makedirs(out, exist_ok=True); tmp = os.path.join(out, 'COLIS.tmp')
with open(os.path.join(R, 'COLIS.DAT'), 'rb') as f, open(tmp, 'wb') as g:
    for i, (o, t) in enumerate(idx.tolist()):
        f.seek(o); b = f.read(t); nb, no = struct.unpack_from('<2H', b); O = [b[t - 16 * (no - k):t - 16 * (no - k) + 16] for k in range(no)]; cell = (C[i][0], C[i][1])
        for k, r in enumerate(O):
            if r[15]: sys.exit('COLIS.DAT was already repaired')
            n = fix.get((cell, r[:15])); seen += 1
            if n is None: lost += 1
            elif n != r: O[k] = n; fixed += 1
        e = add.get(i, [])[:max(0, 250 - no)]; used += len(e); b = struct.pack('<2H', nb, no + len(e)) + b[4:t - 16 * no] + b''.join(O + e); g.write(b); new.append((pos, len(b))); pos += len(b)
for name, data in (('COLIS.DAT', None), ('COLIS.IDX', np.array(new, '<u4').tobytes())):
    p = os.path.join(out, name)
    if os.path.exists(p): os.remove(p)  # may be a hard link: never written in place
    if data is None: os.rename(tmp, p)
    else: open(p, 'wb').write(data)
print(f'{seen} objects read, {fixed} repaired, {lost} without a match; {used} of {many} new ones added; {pos} bytes')
