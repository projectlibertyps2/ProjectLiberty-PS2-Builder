"""Reads the compiled scripts of GTA IV and its episodes (script.img, .sco). Read only; nothing of the game is written to the repository.
File: 'scr' 0x0E, u32 code bytes, u32 locals, u32 globals, u32 flags, u32 signature of the globals; then the code, then the start values of the locals and of the globals (4 bytes each)."""
import os, struct, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'redux', 'read')); import rage
NAMES = 'nop add sub mul div mod not neg eq ne gt ge lt le fadd fsub fmul fdiv fmod fneg feq fne fgt fge flt fle vadd vsub vmul vdiv vneg and or xor jump jumpf jumpt itof ftoi f2v pushs push pushf dup pop native call enter ret load store peekstore explode implode'.split()
NAMES = {**dict(enumerate(NAMES)), **{54 + i: f'frame{i}' for i in range(8)}, 62: 'frame', 63: 'local', 64: 'global', 65: 'array', 66: 'switch', 67: 'string', 68: 'null', 69: 'strcpy', 70: 'int2str', 71: 'strcat', 72: 'strcati', 73: 'catch', 74: 'throw', 75: 'strvarcpy', 76: 'getprotect', 77: 'setprotect', 78: 'refprotect', 79: 'abort'}
IMGS = {'iv': 'common/data/cdimages/script.img', 'tbogt': 'TBoGT/common/data/cdimages/script.img', 'tlad': 'TLAD/common/data/cdimages/script.img'}
KEY = None
def images(game):
    global KEY; KEY = key = rage.chave(os.path.join(game, 'GTAIV.exe')); return {k: rage.Img(os.path.join(game, p), key) for k, p in IMGS.items() if os.path.exists(os.path.join(game, p))}
class Script:
    def __init__(s, data, name=''):
        magic, n, nl, ng, s.flags, s.sig = struct.unpack_from('<6I', data)
        if magic != 0x0E726373: raise ValueError(f'{name}: not a plain sco ({magic:#x})')
        s.name = name; a, b = 24 + n, 24 + n + 4 * nl; part = lambda d: rage.aes(KEY, d) if len(d) > 15 else d  # the three parts are stored like the tables of the IMG
        s.code = part(data[24:a]); s.locals = struct.unpack(f'<{nl}I', part(data[a:b])); s.globals = struct.unpack(f'<{ng}I', part(data[b:b + 4 * ng]))
    def ops(s):
        """(offset, name, arguments) of every instruction, in file order."""
        c, i = s.code, 0
        while i < len(c):
            o, a, j = c[i], (), i + 1
            if o >= 80: yield i, 'push', (o - 96,); i = j; continue
            if o in (34, 35, 36, 46): a = struct.unpack_from('<I', c, j); j += 4
            elif o == 40: a = struct.unpack_from('<h', c, j); j += 2
            elif o == 41: a = struct.unpack_from('<i', c, j); j += 4
            elif o == 42: a = struct.unpack_from('<f', c, j); j += 4
            elif o == 45: a = struct.unpack_from('<BBI', c, j); j += 6
            elif o == 47: a = struct.unpack_from('<BH', c, j); j += 3
            elif o == 48: a = struct.unpack_from('<BB', c, j); j += 2
            elif o == 66: n = c[j]; a = tuple(struct.unpack_from('<iI', c, j + 1 + 8 * k) for k in range(n)); j += 1 + 8 * n
            elif o == 67: n = c[j]; a = (c[j + 1:j + 1 + n].split(b'\0')[0].decode('latin1'),); j += 1 + n
            elif o in (69, 70, 71, 72): a = (c[j],); j += 1
            elif o not in NAMES: raise ValueError(f'{s.name}: opcode {o} at {i:#x}')
            yield i, NAMES[o], a; i = j
