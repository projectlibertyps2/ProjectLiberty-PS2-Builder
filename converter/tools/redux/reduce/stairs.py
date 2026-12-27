"""Acha lances de escada (geometria pura). Derivado de tools/otimizador/stairs.py."""
import math
MIN_STEPS = 4
RISE = (0.07, 0.35)


def treads(fs):
    flat = [f for f in fs if f["n"][2] > 0.97]
    parent = list(range(len(flat)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    seen = {}
    for i, f in enumerate(flat):
        for p in f["p"]:
            k = tuple(round(x * 50) for x in p)
            if k in seen:
                parent[find(i)] = find(seen[k])
            else:
                seen[k] = i
    groups = {}
    for i, f in enumerate(flat):
        groups.setdefault(find(i), []).append(f)
    out = []
    for fl in groups.values():
        pts = [p for f in fl for p in f["p"]]
        lo = [min(c) for c in zip(*pts)]
        hi = [max(c) for c in zip(*pts)]
        if hi[2] - lo[2] < 0.04:
            out.append({"faces": fl, "pts": pts, "lo": lo, "hi": hi, "z": (lo[2] + hi[2]) / 2,
                        "c": [(lo[k] + hi[k]) / 2 for k in range(2)]})
    return out


def near(a, b):
    return all(a["lo"][k] < b["hi"][k] + 0.25 and b["lo"][k] < a["hi"][k] + 0.25 for k in range(2))


def depth(t):
    return min(t["hi"][0] - t["lo"][0], t["hi"][1] - t["lo"][1])


def flights(ts):
    ts = sorted(ts, key=lambda t: t["z"])
    small = [t for t in ts if depth(t) < 0.75]
    used, out = set(), []
    for i, t in enumerate(small):
        if i in used:
            continue
        chain, ids = [t], [i]
        for j in range(i + 1, len(small)):
            s, last = small[j], chain[-1]
            dz = s["z"] - last["z"]
            if j in used or not RISE[0] <= dz <= RISE[1] or not near(s, last):
                continue
            if len(chain) >= 2:
                a, b = chain[-2], chain[-1]
                u, v = [b["c"][k] - a["c"][k] for k in range(2)], [s["c"][k] - b["c"][k] for k in range(2)]
                if u[0] * v[0] + u[1] * v[1] < 0.85 * math.hypot(*u) * math.hypot(*v):
                    continue
            chain.append(s)
            ids.append(j)
        if len(chain) >= MIN_STEPS:
            used.update(ids)
            out.append(chain)
    return out


def measure(chain):
    a, b = chain[0], chain[-1]
    d = [b["c"][k] - a["c"][k] for k in range(2)]
    length = math.hypot(*d)
    if length < 0.3:
        return None
    u = (d[0] / length, d[1] / length)
    v = (-u[1], u[0])
    pts = [p for t in chain for p in t["pts"]]
    us = [p[0] * u[0] + p[1] * u[1] for p in pts]
    vs = [p[0] * v[0] + p[1] * v[1] for p in pts]
    n = len(chain)
    rise = (b["z"] - a["z"]) / (n - 1)
    run = length / (n - 1)
    front = lambda t: min(p[0] * u[0] + p[1] * u[1] for p in t["pts"])
    top = front(b)
    run = (top - front(a)) / (n - 1)
    if run < 0.1:
        return None
    return {"u": u, "v": v, "u0": front(a) - run, "u1": top, "end": max(us), "v0": min(vs), "v1": max(vs),
            "z0": a["z"] - rise, "z1": b["z"], "steps": n, "rise": rise, "run": run,
            "angle": math.degrees(math.atan2(rise, run))}


def inside(f, s):
    for p in f["p"]:
        u = p[0] * s["u"][0] + p[1] * s["u"][1]
        v = p[0] * s["v"][0] + p[1] * s["v"][1]
        t = (u - s["u0"]) / (s["u1"] - s["u0"])
        z = s["z0"] + (s["z1"] - s["z0"]) * min(t, 1)
        if not (-0.03 <= t <= 1 + (s["end"] - s["u1"] + 0.03) / (s["u1"] - s["u0"]) and s["v0"] - 0.05 <= v <= s["v1"] + 0.05 and abs(p[2] - z) <= s["rise"] * 1.4):
            return False
    side = abs(f["n"][0] * s["v"][0] + f["n"][1] * s["v"][1])
    return side < 0.5


def lances(fs, max_angle):
    """fs: [{p: 3 pontos, n: normal, mat, area}] -> lances que podem virar rampa, cada um com 'remove'"""
    out = []
    for chain in flights(treads(fs)):
        s = measure(chain)
        if not s or not 8 <= s["angle"] <= max_angle or s["v1"] - s["v0"] < 0.5:
            continue
        s["remove"] = [f for f in fs if inside(f, s)]
        if len(s["remove"]) >= 2 * s["steps"]:
            out.append(s)
    return out
