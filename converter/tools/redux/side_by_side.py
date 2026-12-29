"""Junta duas imagens lado a lado. blender -b -P side_by_side.py -- a.png b.png saida.png"""
import bpy, os, sys, numpy as np
a, b, o = map(os.path.abspath, sys.argv[sys.argv.index('--') + 1:]); L = []
for f in (a, b):
    i = bpy.data.images.load(f); i.colorspace_settings.name = 'Non-Color'; w, h = i.size; x = np.empty(w * h * 4, 'f4'); i.pixels.foreach_get(x); L += [x.reshape(h, w, 4), np.ones((h, 8, 4), 'f4')]
x = np.concatenate(L[:3], 1); i = bpy.data.images.new('o', x.shape[1], x.shape[0]); i.colorspace_settings.name = 'Non-Color'; i.pixels.foreach_set(x.ravel()); i.filepath_raw = o; i.file_format = 'PNG'; i.save()
