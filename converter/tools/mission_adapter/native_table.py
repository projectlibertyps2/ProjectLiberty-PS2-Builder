"""Writes engine/src/gameplay/script_table.h: the natives the engine has (N(NAME) in the C files) and the ones it accepts without doing anything (the lists NOTHING: ... in comments, each with its reason), sorted by hash. Use: native_table.py"""
import json, os, re, sys
A = os.path.dirname(os.path.abspath(__file__)); D = json.load(open(os.path.join(A, 'native_names.json'))); H = {v: k for k, v in D.items()}; G = os.path.join(A, '..', '..', 'engine', 'src', 'gameplay'); have, none = {}, set()
FILES = ('script_natives.c', 'script_people.c', 'script_scene.c', 'script_objects.c', 'script_more.c')
for f in FILES:
    p = os.path.join(G, f)
    if not os.path.exists(p): continue
    t = open(p, encoding='utf-8').read(); have.update({n: f for n in re.findall(r'\bN\((\w+)\)', t) if n != 'x'})
    for b in re.findall(r'NOTHING:(.*?)\*/', t, re.S): none |= {w for w in re.findall(r'\b(?:[A-Z][A-Z0-9_]{3,}|[0-9a-f]{8})\b', b)}
bad = [n for n in [*have, *none] if n not in H and n not in D]
if bad: sys.exit('unknown natives: ' + ' '.join(bad))
def main():
    L = sorted([(H.get(n, n), 'n_' + n) for n in have] + [(H.get(n, n), 'n_nothing') for n in none - set(have)]); s = '/* written by tools/mission_adapter/native_table.py */\n' + ''.join(f'int {f}(Thread *t, Val *a);\n' for f in sorted({f for _, f in L}))
    s += 'const NativeDef nativeTable[] = {\n' + ''.join(f'{{0x{h}, {f}}},\n' for h, f in L) + '};\nconst int nativeCount = sizeof nativeTable / sizeof *nativeTable;\n'; o = os.path.join(G, 'script_table.h')
    if not os.path.exists(o) or open(o).read() != s: open(o, 'w', newline='\n').write(s)
    print(len(have), 'natives,', len(none - set(have)), 'without effect')
if __name__ == '__main__': main()
