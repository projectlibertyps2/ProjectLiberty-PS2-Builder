"""Textura: reduz sem mudar a proporcao e aplica paleta."""
import numpy as np
def tamanho(w, h, px, minimo):
    f = 1
    while max(w, h) // f > px and min(w, h) // (f * 2) >= min(minimo, w, h): f *= 2
    return w // f, h // f
def encolhe(a, w, h):
    H, W, c = a.shape; b = a[:H // h * h, :W // w * w].astype('f4')
    if c == 4: p = b[..., 3:] / 255 + 1e-3; b[..., :3] *= p
    b = b.reshape(h, H // h, w, W // w, c).mean((1, 3))
    if c == 4: b[..., :3] /= b[..., 3:] / 255 + 1e-3
    return np.clip(b, 0, 255)
def recorte(a, px, minimo, teto):
    """Reduz textura com transparencia mantendo a area coberta. Se os furos somem (malha fina), usa ate 'teto' px."""
    cob = float((a[..., 3] > 102).mean()); melhor = None
    while True:
        w, h = tamanho(a.shape[1], a.shape[0], px, minimo); b = encolhe(a, w, h)
        for lim in (102, 140, 70, 180, 40):
            d = abs(float((b[..., 3] > lim).mean()) - cob)
            if melhor is None or d < melhor[0] - .02: melhor = d, b, lim
        if melhor[0] < .08 or px >= teto: break
        px *= 2
    _, b, lim = melhor; b = b.copy(); b[..., 3] = np.where(b[..., 3] > lim, 255, 0); return b
def paleta(a, n, voltas=8):
    """k-medias a partir de corte por mediana. -> (imagem com n cores, erro medio quadratico)"""
    x = a.reshape(-1, a.shape[2]).astype('f4'); cx = [x]
    while len(cx) < n:
        i = max(range(len(cx)), key=lambda k: np.ptp(cx[k], 0).max() * (len(cx[k]) > 1) * len(cx[k]) ** .3); c = cx[i]; e = np.ptp(c, 0).argmax()
        if len(c) < 2 or np.ptp(c[:, e]) == 0: break
        o = c[np.argsort(c[:, e])]; cx[i] = o[:len(o) // 2]; cx.append(o[len(o) // 2:])
    C = np.array([c.mean(0) for c in cx])
    for _ in range(voltas):
        k = ((x[:, None] - C) ** 2).sum(2).argmin(1); q = np.bincount(k, minlength=len(C)); C = np.where(q[:, None] > 0, np.stack([np.bincount(k, x[:, j], len(C)) for j in range(x.shape[1])], 1) / np.maximum(q, 1)[:, None], C)
    k = ((x[:, None] - C) ** 2).sum(2).argmin(1); C = np.round(C); return C[k].reshape(a.shape).astype('u1'), float(np.sqrt(((x - C[k]) ** 2).mean()))
