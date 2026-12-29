"""Texts of GTA IV by table (american.gxt), the keys being hashes. Read only; the texts stay on the player's computer."""
import os, struct, sco, rage
GXT = {'iv': 'common/text/american.gxt', 'tbogt': 'TBoGT/common/text/american.gxt', 'tlad': 'TLAD/common/text/american.gxt'}
def tables(game, which):
    p_ = os.path.join(game, GXT[which])
    if not os.path.exists(p_): return {}
    d = open(p_, 'rb').read(); p = 4 if d[4:8] == b'TABL' else 0; T = {}
    for i in range(struct.unpack_from('<I', d, p + 4)[0] // 12):
        nm, o = struct.unpack_from('<8sI', d, p + 8 + 12 * i); nm = nm.split(b'\0')[0].decode('latin1'); q = o if d[o:o + 4] == b'TKEY' else o + 8; m = struct.unpack_from('<I', d, q + 4)[0] // 8; dt = q + 16 + m * 8; L = {}
        for j in range(m):
            oo, kk = struct.unpack_from('<2I', d, q + 8 + 8 * j); e = dt + oo
            while d[e:e + 2] not in (b'\0\0', b''): e += 2
            L[kk] = d[dt + oo:e].decode('utf-16le', 'ignore')
        T[nm] = L
    return T
def h(s): return rage.jenkins(s)
