"""Runs a function of a .sco with the calls to the game replaced by a Python function: shows what the script really asks for, with its real values.
Addresses: locals 0x10000000, globals 0x20000000, stack 0x30000000, texts 0x7FC00000, never a valid number of the scripts (all in bytes, words of 4)."""
import struct
L, G, K, T = 0x10000000, 0x20000000, 0x30000000, 0x7FC00000
f2i = lambda f: struct.unpack('<i', struct.pack('<f', f))[0]
i2f = lambda i: struct.unpack('<f', struct.pack('<I', i & 0xffffffff))[0]
s32 = lambda i: ((i + 0x80000000) & 0xffffffff) - 0x80000000
class Stop(Exception): pass
class VM:
    def __init__(s, script, native, glob=None):
        s.sc = script; s.native = native; s.m = {L + 4 * i: s32(v) for i, v in enumerate(script.locals)}; s.m.update(glob or {}); s.text = ['']; s.tx = {'': 0}
        ops = list(script.ops()); s.code = {o: (op, a, (ops[i + 1][0] if i + 1 < len(ops) else -1)) for i, (o, op, a) in enumerate(ops)}; s.st = []; s.steps = 0; s.unset = set()
    def intern(s, t):
        if t not in s.tx: s.tx[t] = len(s.text); s.text.append(t)
        return T + 4 * s.tx[t]
    def txt(s, a):  # text pointer, or a place where strcpy left a text
        if a >= T: return s.text[(a - T) // 4]
        v = s.m.get(a, 0); return s.text[(v - T) // 4] if isinstance(v, int) and v >= T else '' if not v else repr(v)
    def rd(s, a):
        if a not in s.m: s.unset.add(a)
        return s.m.get(a, 0)
    def run(s, pc, args=(), limit=2000000):
        st = s.st; st.extend(args); st.append(-1); sp = [K + 0x10000 * 0]; frames = []; base = K + 4 * 100000 * (len(frames) + 1); F = base; P = st.pop
        while True:
            s.steps += 1
            if s.steps > limit: raise Stop('limit')
            op, a, nx = s.code[pc]; s.pc = pc; pc = nx
            if op == 'push' or op == 'pushs': st.append(a[0])
            elif op == 'pushf': st.append(f2i(a[0]))
            elif op == 'string': st.append(s.intern(a[0]))
            elif op == 'null': st.append(0) if False else st.append(L - 4)
            elif op == 'local': st.append(L + 4 * P())
            elif op == 'global': st.append(G + 4 * P())
            elif op == 'frame': st.append(F + 4 * P())
            elif op.startswith('frame'): st.append(F + 4 * int(op[5:]))
            elif op == 'array': r, z, i = P(), P(), P(); st.append(r + 4 + 4 * i * z)
            elif op == 'load': st.append(s.rd(P()))
            elif op == 'store': r = P(); s.m[r] = P()
            elif op == 'peekstore': v = P(); s.m[st[-1]] = v
            elif op == 'explode': r, n = P(), P(); st.extend(s.rd(r + 4 * i) for i in range(n))
            elif op == 'implode':
                r, n = P(), P()
                for i in reversed(range(n)): s.m[r + 4 * i] = P()
            elif op == 'jump': pc = a[0]
            elif op == 'jumpf': pc = a[0] if not P() else pc
            elif op == 'jumpt': pc = a[0] if P() else pc
            elif op == 'call': st.append(pc); pc = a[0]
            elif op == 'enter':
                back = P(); av = [P() for _ in range(a[0])][::-1]; frames.append((back, F)); F = base + 4 * 2000 * len(frames)
                for i in range(a[0] + a[1] + 2): s.m[F + 4 * i] = 0
                for i, v in enumerate(av): s.m[F + 4 * i] = v
            elif op == 'ret':
                out = [P() for _ in range(a[1])][::-1]; pc, F = frames.pop(); st.extend(out)
                if pc == -1: return out
            elif op == 'native':
                av = [P() for _ in range(a[0])][::-1]; r = s.native(s, a[2], av); r = r if isinstance(r, (list, tuple)) else [r or 0]; st.extend((list(r) + [0] * a[1])[:a[1]])
            elif op == 'switch': v = P(); pc = next((t for k, t in a if k == v), pc)
            elif op == 'strcpy': r = P(); v = P(); s.m[r] = s.intern(s.txt(v))
            elif op == 'int2str': r = P(); v = P(); s.m[r] = s.intern(str(v))
            elif op == 'strcat': r = P(); v = P(); s.m[r] = s.intern(s.txt(r) + s.txt(v))
            elif op == 'strcati': r = P(); v = P(); s.m[r] = s.intern(s.txt(r) + str(v))
            elif op == 'dup': st.append(st[-1])
            elif op == 'pop': P()
            elif op in ('add', 'sub', 'mul', 'div', 'mod', 'and', 'or', 'xor', 'eq', 'ne', 'gt', 'ge', 'lt', 'le'):
                b, x = P(), P(); st.append(s32({'add': lambda: x + b, 'sub': lambda: x - b, 'mul': lambda: x * b, 'div': lambda: int(x / b) if b else 0, 'mod': lambda: x - int(x / b) * b if b else 0, 'and': lambda: x & b, 'or': lambda: x | b, 'xor': lambda: x ^ b, 'eq': lambda: x == b, 'ne': lambda: x != b, 'gt': lambda: x > b, 'ge': lambda: x >= b, 'lt': lambda: x < b, 'le': lambda: x <= b}[op]()))
            elif op in ('fadd', 'fsub', 'fmul', 'fdiv', 'fmod', 'feq', 'fne', 'fgt', 'fge', 'flt', 'fle'):
                b, x = i2f(P()), i2f(P()); v = {'fadd': lambda: x + b, 'fsub': lambda: x - b, 'fmul': lambda: x * b, 'fdiv': lambda: x / b if b else 0., 'fmod': lambda: x % b if b else 0., 'feq': lambda: x == b, 'fne': lambda: x != b, 'fgt': lambda: x > b, 'fge': lambda: x >= b, 'flt': lambda: x < b, 'fle': lambda: x <= b}[op](); st.append(int(v) if isinstance(v, bool) else f2i(v))
            elif op == 'not': st.append(int(not P()))
            elif op == 'neg': st.append(-P())
            elif op == 'fneg': st.append(f2i(-i2f(P())))
            elif op == 'itof': st.append(f2i(float(P())))
            elif op == 'ftoi': st.append(int(i2f(P())))
            elif op == 'f2v': v = P(); st.extend((v, v, v))
            elif op in ('vadd', 'vsub', 'vmul', 'vdiv'):
                b = [i2f(P()) for _ in range(3)][::-1]; x = [i2f(P()) for _ in range(3)][::-1]; st.extend(f2i({'vadd': p + q, 'vsub': p - q, 'vmul': p * q, 'vdiv': p / q if q else 0.}[op]) for p, q in zip(x, b))
            elif op == 'vneg': b = [i2f(P()) for _ in range(3)][::-1]; st.extend(f2i(-q) for q in b)
            elif op == 'nop': pass
            elif op == 'setprotect': P()
            elif op == 'getprotect': st.append(0)
            else: raise Stop(f'{op} at {s.pc:#x}')
