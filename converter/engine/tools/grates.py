"""Passarelas, escadas e patamares de grelha de ferro (cais, pontes, obras): pecas planas vazadas dos modelos originais onde o jogo nao tem chao nenhum -> acrescenta ao BUEIROS.DAT. Pode rodar de novo.
Uso: grates.py <run> <builds/redux> [arquivo mats: nao usado]   (le e grava BUEIROS.DAT em run)"""
import os, random, math, sys
aqui = os.path.dirname(os.path.abspath(__file__)); s_ = open(os.path.join(aqui, 'fences.py'), encoding='utf-8').read(); RUN_ = sys.argv[1]; sys.argv = ['x', sys.argv[1], sys.argv[2], 'a', 'b']; exec(s_[:s_.index("if __name__")])
GR = re.compile(r'grill|msh01|meshnet|const_grid|walkway(mesh|canop)|gridswnj|metal_0[16]|roadgrill|treadnj|_mesh|drain|pris_fence|linkfence|guttersl|grate|grid|metal5'); FORA = re.compile(r'bllbrd|billbrd|aircon|air_mast|g_machine|cj_fence|bus_top|helipad|track|trk|lod|firescape|fire_?esc')
B={}; bd=open(R+'/BUEIROS.DAT','rb').read(); nb=struct.unpack_from('<I',bd)[0]
for k in range(nb):
    a,b,i,q=struct.unpack_from('<2h2I',bd,4+12*k); B[a,b]=(i,q)
ci=open(R+'/MUNDO.IDX','rb').read(); nc=struct.unpack_from('<i',ci)[0]; cx=open(R+'/COLIS.IDX','rb').read(); pos={struct.unpack_from('<2h',ci,32+64*i):i for i in range(nc)}; fc=open(R+'/COLIS.DAT','rb')
def tribo(t,x,z,y):
    A,b,c=t[:,0],t[:,1],t[:,2]; v0,v1=b-A,c-A; D=v0[:,0]*v1[:,2]-v1[:,0]*v0[:,2]; D=np.where(abs(D)<1e-9,1e9,D); px,pz=x-A[:,0],z-A[:,2]; u=(px*v1[:,2]-v1[:,0]*pz)/D; w=(v0[:,0]*pz-px*v0[:,2])/D; k=(u>-.03)&(w>-.03)&(u+w<1.03); h=A[:,1]+u*v0[:,1]+w*v1[:,1]; return h[k]
M_={}
def chunk(a,b):
    if (a,b) in M_: return M_[a,b]
    T_=[]; G_=[]
    if (a,b) in pos:
        ini,tam=struct.unpack_from('<2I',cx,8*pos[a,b]); fc.seek(ini); d=fc.read(tam); n_,no=struct.unpack_from('<2H',d); o=4+16*n_
        for k in range(n_):
            x,z,y,nv,nt,cls,_,pxz,py=struct.unpack_from('<2hf4B2H',d,4+16*k); v=np.frombuffer(d,'<u4',nv+1,o); f=np.frombuffer(d,'u1',nt*3,o+4*nv+4).reshape(-1,3); o+=4*nv+4+(3*nt+3&~3); T_.append(np.column_stack([(v&1023)*pxz/4096+x/256+a*32,(v>>10&4095)*py/4096+y,(v>>22)*pxz/4096+z/256-b*32])[f])
    if (a,b) in B:
        i,q=B[a,b]; o0=4+12*nb
        for k in range(i,i+q): v=struct.unpack_from('<6hf4B',bd,o0+20*k); G_.append([[v[2*j]/256+a*32,v[6]+v[7+j]/100,v[2*j+1]/256-b*32] for j in range(3)])
    T_=np.concatenate(T_) if T_ else np.zeros((0,3,3)); N_=np.cross(T_[:,1]-T_[:,0],T_[:,2]-T_[:,0]); T_=T_[np.abs(N_[:,1])>.35*np.linalg.norm(N_,axis=1)]  # parede fina nao e chao
    M_[a,b]=(T_,np.array(G_) if G_ else np.zeros((0,3,3))); return M_[a,b]

NOVO = collections.defaultdict(list); visto = set(); area = 0.; porm = collections.Counter(); C_ = collections.Counter(o['nome'] for o in I)
MD = {}
for o in I:
    n_ = o['nome']
    if FORA.search(n_): continue
    if n_ not in MD:
        L = []; f = os.path.join(X, 'modelos', n_ + '.npz')
        if os.path.exists(f):
            with np.load(f, allow_pickle=True) as z:
                me = json.loads(bytes(z['meta'])); mats = me['mats'] if isinstance(me, dict) else me
                for m in mats:
                    tx = (m.get('nome') or '').lower(); k = f"{m['id']}_pos"
                    if m.get('alfa') and GR.search(tx) and k in z.files: L.append(z[k].astype(float)[z[f"{m['id']}_tri"].astype(int)])
        MD[n_] = np.concatenate(L) if L else None
    v = MD[n_]
    if v is None: continue
    v = v @ rot(o['quat']).T + o['pos']; n = np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]); l = np.linalg.norm(n, axis=1) + 1e-9
    for t, ar in zip(v[(np.abs(n[:, 2]) > .72 * l) & (l > .12)], l[(np.abs(n[:, 2]) > .72 * l) & (l > .12)] / 2):
        c = t.mean(0); k = tuple(np.round(c * 10).astype(int))
        if k in visto or c[2] < .1: continue
        visto.add(k); x, y, z_ = c[0] + 150, c[2], 575 - c[1]; ch_ = (int(x // 32), int(-z_ // 32))
        if ch_ not in pos: continue
        T_, G_ = chunk(*ch_)
        if any(len(q) and (np.abs(tribo(q, x, z_, y) - y) < .3).any() for q in (T_, G_)): continue
        w = np.column_stack([t[:, 0] + 150, t[:, 2], 575 - t[:, 1]])
        partes = [w]
        while any(np.ptp(p[:, 1]) > 2.4 or max(np.ptp(p[:, 0]), np.ptp(p[:, 2])) > 60 for p in partes): # altura cabe em 1 byte de cm
            partes = [q for p in partes for q in (lambda a, b, c, d, e, f: ([a, d, f], [d, b, e], [f, e, c], [d, e, f]))(*p, (p[0] + p[1]) / 2, (p[1] + p[2]) / 2, (p[2] + p[0]) / 2)]; partes = [np.array(q) for q in partes]
        for p in partes:
            m_ = p[:, 1].min()
            for ca in range(int((p[:, 0].min() + .1) // 32), int((p[:, 0].max() - .1) // 32) + 1):  # em todo pedaco que ele toca
              for cb in range(int((-p[:, 2].max() + .1) // 32), int((-p[:, 2].min() - .1) // 32) + 1):
                if (ca, cb) not in pos: continue
                e = p - [ca * 32, 0, -cb * 32]; NOVO[ca, cb].append(struct.pack('<6hf4B', *(int(np.clip(round(v_ * 256), -32767, 32767)) for r in e for v_ in (r[0], r[2])), m_, *(int(min(255, (r[1] - m_) * 100)) for r in p), 0))
        area += ar; porm[n_] += 1
o0 = 4 + 12 * nb; V = {k: bd[o0 + 20 * i:o0 + 20 * (i + q)] for k, (i, q) in B.items()}
for k, L in NOVO.items(): V[k] = V.get(k, b'') + b''.join(L)
cab, ini, corpo = b'', 0, b''
for (a, b), t in V.items(): cab += struct.pack('<2h2I', a, b, ini, len(t) // 20); ini += len(t) // 20; corpo += t
open(R + '/BUEIROS.DAT.n', 'wb').write(struct.pack('<I', len(V)) + cab + corpo); os.replace(R + '/BUEIROS.DAT.n', R + '/BUEIROS.DAT'); print(f'grelhas: {sum(map(len, NOVO.values()))} triangulos novos, {area:.0f} m2; BUEIROS.DAT {(4 + len(cab) + len(corpo)) >> 10} KB'); print(porm.most_common(20))
