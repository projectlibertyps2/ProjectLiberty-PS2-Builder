"""Painel de progresso: escreve builds/redux/progresso.{html,js}. O HTML rele o .js a cada segundo (funciona em file://)."""
import json, os, time
RAIZ = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
SAIDA = os.path.join(RAIZ, 'builds', 'redux')
FASES = [('ler', 'Fase 1: provar a leitura', 10), ('inventario', 'Fase 2: mapa inteiro', 30), ('reduzir', 'Fase 3: Redux de um quarteirao', 15),
         ('chunks', 'Fase 4: chunks no PS2', 15), ('tudo', 'Fase 5: mapa inteiro no PS2', 30)]
HTML = '''<!doctype html><html lang="pt-BR"><meta charset="utf-8"><title>Redux: progresso</title>
<style>body{font:17px system-ui;background:#14171c;color:#e8eaed;max-width:760px;margin:6vh auto;padding:0 20px}
.b{background:#2a2f38;border-radius:8px;height:26px;overflow:hidden;margin:8px 0 22px}.b i{display:block;height:100%;background:#e0a030;transition:width .5s}
#g{font-size:56px;font-weight:700}td{padding:5px 18px 5px 0;color:#9aa3af}td+td{color:#e8eaed}pre{white-space:pre-wrap;color:#f08a7a;font-size:13px}li.ok{color:#7fc98a}</style>
<div id="g"></div><div class="b"><i id="bg"></i></div><div id="f"></div><div class="b"><i id="bf"></i></div>
<table><tr><td>Agora<td id="item"><tr><td>Tempo nesta etapa<td id="t"><tr><td>Falta (etapa)<td id="e"><tr><td>Atualizado<td id="u"><tr><td>Erros<td id="n"></table><ul id="l"></ul><pre id="er"></pre>
<script>const $=i=>document.getElementById(i),h=s=>s==null?'calculando':[s/3600,s/60%60,s%60].map(x=>String(Math.floor(x)).padStart(2,'0')).join(':');
function P(d){$('g').textContent=d.geral.toFixed(1)+'%';$('bg').style.width=d.geral+'%';$('f').textContent=d.fase+' ('+d.pct.toFixed(1)+'%)';$('bf').style.width=d.pct+'%';
$('item').textContent=d.item;$('e').textContent=d.estado=='rodando'?h(d.falta):d.estado;const a=Date.now()/1000-d.agora;$('t').textContent=h(d.tempo+(d.estado=='rodando'?a:0));
$('u').textContent='ha '+Math.max(0,Math.round(a))+' s'+(d.estado=='rodando'&&a>600?' (PARADO?)':'');$('n').textContent=d.nerros;$('er').textContent=d.erros.join('\\n');
$('l').innerHTML='';d.fases.forEach(x=>{const l=document.createElement('li');l.textContent=x[0]+': '+x[1].toFixed(0)+'%';if(x[1]>=100)l.className='ok';$('l').append(l)})}
function R(){const s=document.createElement('script');s.src='progresso.js?'+Date.now();s.onload=s.onerror=()=>s.remove();document.body.append(s)}R();setInterval(R,1000)</script>'''
def grava(caminho, texto):
    tmp = f'{caminho}.{os.getpid()}.tmp'
    with open(tmp, 'w', encoding='utf-8') as f: f.write(texto)
    for _ in range(20):
        try: return os.replace(tmp, caminho)
        except OSError: time.sleep(.05)
class Progresso:
    """with/uso: p = Progresso('ler'); p.etapa('modelos', total, ini%, fim%); p.passo(); p.erro(txt); p.fim(pct)"""
    def __init__(s, fase):
        os.makedirs(SAIDA, exist_ok=True); s.fase = fase; s.est = os.path.join(SAIDA, 'progresso.json')
        try: s.fases = json.load(open(s.est))
        except Exception: s.fases = {}
        s.erros = []; s.t0 = time.time(); s.ult = 0; s.estado = 'rodando'; s.nome = 'iniciando'; s.n = 0; s.total = 1; s.a = s.b = s.fases.get(fase, 0)
        grava(os.path.join(SAIDA, 'progresso.html'), HTML); s.escreve()
    def etapa(s, nome, total, a=0, b=100): s.nome, s.total, s.a, s.b, s.n, s.t0 = nome, max(total, 1), a, b, 0, time.time(); s.escreve()
    def passo(s, k=1):
        s.n += k
        if time.time() - s.ult > .5: s.escreve()
    def erro(s, t): s.erros.append(str(t)[:300]); s.escreve()
    def escreve(s):
        s.ult = time.time(); pct = s.a + (s.b - s.a) * min(s.n / s.total, 1); s.fases[s.fase] = pct; dt = s.ult - s.t0
        d = dict(geral=sum(s.fases.get(k, 0) * w for k, _, w in FASES) / 100, fase=dict((k, n) for k, n, _ in FASES)[s.fase], pct=pct, item=f'{s.nome} {s.n}/{s.total}', tempo=dt,
                 falta=dt / s.n * (s.total - s.n) if s.n else None, agora=s.ult, estado=s.estado, nerros=len(s.erros), erros=s.erros[-12:], fases=[[n, s.fases.get(k, 0)] for k, n, _ in FASES])
        grava(os.path.join(SAIDA, 'progresso.js'), 'P(' + json.dumps(d) + ')'); grava(s.est, json.dumps(s.fases))
    def fim(s, pct=None, estado='parado, etapa concluida'):
        s.n = s.total; s.b = s.b if pct is None else pct; s.estado = estado; s.escreve()
