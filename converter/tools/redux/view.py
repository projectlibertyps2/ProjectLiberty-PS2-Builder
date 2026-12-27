"""Render de uma area do formato neutro. blender -b -P view.py -- <pasta> <saida.png> cx,cy raio camx,camy,camz alvox,alvoy,alvoz [lente]"""
import json, math, os, sys
import bpy, numpy as np
from mathutils import Matrix, Quaternion, Vector
src, out, c, raio, cam, alvo, *resto = sys.argv[sys.argv.index('--') + 1:]
src = os.path.abspath(src); V = lambda s: [float(x) for x in s.split(',')]; cx, cy = V(c); raio = float(raio); lente = float(resto[0]) if resto else 28
bpy.ops.wm.read_factory_settings(use_empty=True); sc = bpy.context.scene; mats, malhas = {}, {}
def material(m):
    k = (m['tex'], m['alfa'] )
    if k in mats: return mats[k]
    b = mats[k] = bpy.data.materials.new(m['nome'] or 'sem'); b.use_nodes = True; n, l = b.node_tree.nodes, b.node_tree.links; p = next(x for x in n if x.type == 'BSDF_PRINCIPLED'); p.inputs['Roughness'].default_value = 1; p.inputs['Specular IOR Level'].default_value = 0
    if m['tex']:
        t = n.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(src, 'texturas', m['tex'] + '.png')); l.new(t.outputs[0], p.inputs['Base Color'])
        if m['alfa']:
            t.interpolation = 'Closest'  # sem media de longe, que fecharia os furos
            g = n.new('ShaderNodeMath'); g.operation = 'GREATER_THAN'; g.inputs[1].default_value = .4; l.new(t.outputs[1], g.inputs[0]); l.new(g.outputs[0], p.inputs['Alpha'])
    else: p.inputs['Base Color'].default_value = (1, 0, 1, 1) if m['nome'] else (.4, .4, .4, 1)  # magenta = textura nao achada
    return b
def malha(nome):
    if nome in malhas: return malhas[nome]
    z = np.load(os.path.join(src, 'modelos', nome + '.npz')); meta = json.loads(z['meta'].tobytes()); L = next((x for x in meta['lods'] if x), []); pos, uv, tri, mi, b = [], [], [], [], 0
    me = malhas[nome] = bpy.data.meshes.new(nome)
    for g in L:
        t = z[f"{g['g']}_tri"].astype('i4'); pos.append(z[f"{g['g']}_pos"]); uv.append(z[f"{g['g']}_uv"]); tri.append(t + b); b += len(pos[-1]); mi.append(np.full(len(t), g['mat']))
    if not b: return me
    pos, uv, tri, mi = map(np.concatenate, (pos, uv, tri, mi)); n = len(tri)
    me.vertices.add(len(pos)); me.vertices.foreach_set('co', pos.ravel()); me.loops.add(3 * n); me.loops.foreach_set('vertex_index', tri.ravel()); me.polygons.add(n); me.polygons.foreach_set('loop_start', np.arange(0, 3 * n, 3))
    for m in meta['mats']: me.materials.append(material(m))
    me.polygons.foreach_set('material_index', mi); u = uv[tri.ravel()].copy(); u[:, 1] = 1 - u[:, 1]; me.uv_layers.new().data.foreach_set('uv', u.ravel()); me.update(); return me
n = t = 0
for r in json.load(open(os.path.join(src, 'instancias.json'))):
    if r['motivo'] or not r['folha'] or math.dist(r['pos'][:2], (cx, cy)) > raio or not os.path.exists(os.path.join(src, 'modelos', r['nome'] + '.npz')): continue
    me = malha(r['nome']); o = bpy.data.objects.new(r['nome'], me); x, y, z, w = r['quat']; o.matrix_world = Matrix.Translation(r['pos']) @ Quaternion((w, x, y, z)).to_matrix().to_4x4(); sc.collection.objects.link(o); n += 1; t += len(me.polygons)
w = sc.world = bpy.data.worlds.new('c'); w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.55, .68, .85, 1)
s = bpy.data.objects.new('sol', bpy.data.lights.new('sol', 'SUN')); s.data.energy = 3; s.rotation_euler = (.7, .3, .6); sc.collection.objects.link(s)
k = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); k.data.lens = lente; k.data.clip_end = 5000; k.location = V(cam); k.rotation_euler = (Vector(V(alvo)) - k.location).to_track_quat('-Z', 'Y').to_euler(); sc.collection.objects.link(k); sc.camera = k
sc.render.engine = 'BLENDER_EEVEE'; sc.eevee.taa_render_samples = 16; sc.view_settings.view_transform = 'Standard'; sc.render.resolution_x, sc.render.resolution_y = 1280, 720; sc.render.filepath = os.path.abspath(out); bpy.ops.render.render(write_still=True)
print('RESUMO', n, 'instancias', t, 'triangulos', len(mats), 'materiais')
