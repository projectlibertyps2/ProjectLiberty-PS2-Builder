"""Indice de efeitos da copia do jogador (sounds.dat15): nome do efeito -> ondas (banco, hash). Uso direto: sound_names.py <pasta do GTA IV> <regex>
O arquivo: u32 versao, u32 tamanho dos registros, registros, tabela de nomes de banco (u32 bytes, u32 n, ...), u32 n, indice {u8 tamanho, nome, u32 posicao, u32 bytes}."""
import os, re, struct, sys
sys.path.append(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'tools', 'redux', 'read'))
import rage
class Indice:
    def __init__(s, g, ondas_por_banco):
        """ondas_por_banco: {banco: lista de hashes}"""
        d = open(os.path.join(g, 'pc', 'audio', 'config', 'sounds.dat15'), 'rb').read(); ds = struct.unpack_from('<I', d, 4)[0]; s.reg = d[8:8 + ds]; o = 8 + ds; o += 4 + struct.unpack_from('<I', d, o)[0]; n = struct.unpack_from('<I', d, o)[0]; o += 4; s.nome, s.pos = {}, {}
        for _ in range(n):
            t = d[o]; k = d[o + 1:o + 1 + t].decode('latin1'); a, b = struct.unpack_from('<2I', d, o + 1 + t); o += 9 + t; s.nome[k] = (a, b); s.pos[a] = (b, k)
        s.onde = {}
        for b, L in ondas_por_banco.items():
            for h in L: s.onde.setdefault(h, []).append(b)
    def ondas(s, nome, fundo=0, vistos=None):
        """Ondas tocadas pelo efeito, seguindo os efeitos que ele contem."""
        vistos = set() if vistos is None else vistos
        a, b = s.nome[nome] if isinstance(nome, str) else (nome, s.pos[nome][0])
        if a in vistos or fundo > 7: return []
        vistos.add(a); r = s.reg[a:a + b]; out = []
        if not hasattr(s, 'hash'): s.hash = {rage.jenkins(k.lower()): k for k in s.nome}
        if len(r) >= 8 and r[0] == 12: v = struct.unpack_from('<I', r, len(r) - 4)[0]; return [(x, v) for x in s.onde.get(v, [])]  # som simples: termina no hash da onda
        for i in range(13, len(r) - 3):
            v = struct.unpack_from('<I', r, i)[0]
            if v in s.hash and v > 0xffff: out += s.ondas(s.hash[v], fundo + 1, vistos)
        return list(dict.fromkeys(out))
if __name__ == '__main__':
    g, exp = sys.argv[1:3]; sys.argv = ['x', g, '.']; f_ = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'sounds.py'); t = open(f_, encoding='utf-8').read(); __file__ = f_; exec(t[:t.index('f, E = rpf(')])
    B = {}; W = {}
    for arq in ('resident.rpf',):
        f, E = rpf(arq)
        for b in ('amb_resident', 'doors', 'engine_resident', 'extras', 'feet_resident', 'frontend_game', 'frontend_menu', 'horns', 'scanner_resident', 'speech_related', 'train', 'wheel_loops', 'water', 'collisions', 'helicopter', 'melee', 'rain', 'weapons', 'explosions'):
            d = banco(f, E, b); tb, hs, nw, dof = struct.unpack_from('<Q I 4x I 4x I', d); B[b] = [struct.unpack_from('<QII', d, tb + 16 * j)[1] for j in range(nw)]; W[b] = ondas(d)
    I = Indice(g, B); print(len(I.nome), 'efeitos'); r = re.compile(exp)
    for k in sorted(I.nome):
        if r.search(k): print(k, [(b, hex(h), round(W[b][B[b].index(h)]['n'] / W[b][B[b].index(h)]['sr'], 2) if len(W[b]) == len(B[b]) else '?') for b, h in I.ondas(k)][:6])
