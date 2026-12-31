# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# Esqueleto e ferramentas para montar personagens no Blender por script.
import bpy, bmesh, math, os, warnings
import numpy as np
warnings.simplefilter("ignore")
from mathutils import Vector as Vec
from mathutils.bvhtree import BVHTree
AQUI = os.path.dirname(os.path.abspath(__file__))

BICHO = { # nome: (começo, fim), em unidades do programa: x = esquerda do bicho, y = cima, z = frente
	"hips": ((0.0, 18.0, -11.0), (0.0, 18.25, -1.0)),
	"chest": ((0.0, 18.25, -1.0), (0.0, 18.5, 9.0)),
	"belly": ((0, 9, -4), (0, 5, -4)), # estufa quando ele fica em pé
	"front_leg.L": ((7.0, 15.5, 10.0), (7.55, 9.18, 10.1)),
	"front_shin.L": ((7.55, 9.18, 10.1), (8.0, 4.0, 12.0)),
	"front_foot.L": ((8.0, 4.0, 12.0), (8.0, 3.8, 14.6)),
	"front_leg.R": ((-7.0, 15.5, 10.0), (-7.55, 9.18, 10.1)),
	"front_shin.R": ((-7.55, 9.18, 10.1), (-8.0, 4.0, 12.0)),
	"front_foot.R": ((-8.0, 4.0, 12.0), (-8.0, 3.8, 14.6)),
	"back_leg.L": ((7.5, 15.0, -11.0), (7.78, 8.95, -10.05)),
	"back_shin.L": ((7.78, 8.95, -10.05), (8.0, 4.0, -12.0)),
	"back_foot.L": ((8.0, 4.0, -12.0), (8.0, 3.8, -9.4)),
	"back_leg.R": ((-7.5, 15.0, -11.0), (-7.78, 8.95, -10.05)),
	"back_shin.R": ((-7.78, 8.95, -10.05), (-8.0, 4.0, -12.0)),
	"back_foot.R": ((-8.0, 4.0, -12.0), (-8.0, 3.8, -9.4)),
	"tail_1": ((0.0, 20.0, -20.0), (0.0, 21.48, -25.81)),
	"tail_2": ((0.0, 21.48, -25.81), (0.0, 23.65, -31.41)),
	"tail_3": ((0.0, 23.65, -31.41), (0.0, 26.48, -36.7)),
	"tail_4": ((0.0, 26.48, -36.7), (0.0, 29.92, -41.62)),
	"head": ((0, 32, 18), (0, 45, 18)),
	"hat": ((0, 45.2, 19), (0, 51, 19)),
}
GENTE = { # quem anda em pé: braços ao lado do corpo e mãos abertas
	"hips": ((0.00, 18.50, 0.00), (0.00, 28.00, 0.00)),
	"chest": ((0.00, 28.00, 0.00), (0.00, 33.00, 0.00)),
	"head": ((0.00, 42.00, 1.00), (0.00, 55.00, 1.00)),
	"hat": ((0.00, 55.60, 2.00), (0.00, 67.60, 2.00)),
	"tail_1": ((0.00, 18.50, -5.00), (2.63, 23.61, -9.82)),
	"tail_2": ((2.63, 23.61, -9.82), (4.88, 29.80, -13.41)),
	"tail_3": ((4.88, 29.80, -13.41), (6.50, 36.76, -15.68)),
	"tail_4": ((6.50, 36.76, -15.68), (7.26, 44.16, -16.61)),
	"arm.L": ((4.60, 26.80, 0.00), (15.50, 17.00, 3.00)),
	"forearm.L": ((12.59, 19.62, 2.20), (15.50, 17.00, 3.00)),
	"hand.L": ((15.50, 17.00, 3.00), (18.20, 14.58, 3.74)),
	"fingers_1.L": ((18.39, 14.93, 4.19), (21.24, 12.19, 4.84)),
	"fingers_2.L": ((21.24, 12.19, 4.84), (22.95, 9.31, 4.30)),
	"thumb.L": ((17.08, 19.03, -0.10), (21.40, 18.51, -3.29)),
	"leg.L": ((3.60, 15.50, 0.00), (3.80, 9.55, 1.00)),
	"shin.L": ((3.80, 9.55, 1.00), (4.00, 3.60, 0.00)),
	"foot.L": ((4.00, 3.60, 0.00), (4.00, 3.30, 2.99)),
	"arm.R": ((-4.60, 26.80, 0.00), (-15.50, 17.00, 3.00)),
	"forearm.R": ((-12.59, 19.62, 2.20), (-15.50, 17.00, 3.00)),
	"hand.R": ((-15.50, 17.00, 3.00), (-18.20, 14.58, 3.74)),
	"fingers_1.R": ((-18.39, 14.93, 4.19), (-21.24, 12.19, 4.84)),
	"fingers_2.R": ((-21.24, 12.19, 4.84), (-22.95, 9.31, 4.30)),
	"thumb.R": ((-17.08, 19.03, -0.10), (-21.40, 18.51, -3.29)),
	"leg.R": ((-3.60, 15.50, 0.00), (-3.80, 9.55, 1.00)),
	"shin.R": ((-3.80, 9.55, 1.00), (-4.00, 3.60, 0.00)),
	"foot.R": ((-4.00, 3.60, 0.00), (-4.00, 3.30, 2.99)),
}
PERNALTA = { # quatro patas, com pernas compridas e pescoço: lobo-guará, veado, cavalo...
	"hips": ((0.00, 29.00, -11.00), (0.00, 29.25, -1.00)),
	"chest": ((0.00, 29.25, -1.00), (0.00, 29.50, 9.00)),
	"belly": ((0.00, 20.00, -4.00), (0.00, 16.00, -4.00)),
	"head": ((0.00, 46.00, 18.00), (0.00, 59.00, 18.00)),
	"hat": ((0.00, 59.20, 19.00), (0.00, 65.20, 19.00)),
	"front_leg.L": ((5.00, 26.50, 10.00), (5.77, 14.12, 10.10)),
	"front_shin.L": ((5.77, 14.12, 10.10), (6.40, 4.00, 12.00)),
	"front_foot.L": ((6.40, 4.00, 12.00), (6.40, 3.80, 14.60)),
	"front_leg.R": ((-5.00, 26.50, 10.00), (-5.77, 14.12, 10.10)),
	"front_shin.R": ((-5.77, 14.12, 10.10), (-6.40, 4.00, 12.00)),
	"front_foot.R": ((-6.40, 4.00, 12.00), (-6.40, 3.80, 14.60)),
	"back_leg.L": ((5.00, 26.00, -11.00), (5.77, 13.90, -10.05)),
	"back_shin.L": ((5.77, 13.90, -10.05), (6.40, 4.00, -12.00)),
	"back_foot.L": ((6.40, 4.00, -12.00), (6.40, 3.80, -9.40)),
	"back_leg.R": ((-5.00, 26.00, -11.00), (-5.77, 13.90, -10.05)),
	"back_shin.R": ((-5.77, 13.90, -10.05), (-6.40, 4.00, -12.00)),
	"back_foot.R": ((-6.40, 4.00, -12.00), (-6.40, 3.80, -9.40)),
	"tail_1": ((0.00, 31.00, -20.00), (0.00, 32.48, -25.81)),
	"tail_2": ((0.00, 32.48, -25.81), (0.00, 34.65, -31.41)),
	"tail_3": ((0.00, 34.65, -31.41), (0.00, 37.48, -36.70)),
	"tail_4": ((0.00, 37.48, -36.70), (0.00, 40.92, -41.62)),
	"neck": ((0.00, 32.50, 12.00), (0.00, 46.00, 18.00)),
}
PINGUIM = { # em pé, com nadadeiras. A cauda é um osso só
	"hips": ((0.00, 11.00, -1.00), (0.00, 23.00, 0.00)),
	"chest": ((0.00, 23.00, 0.00), (0.00, 28.98, 0.50)),
	"head": ((0.00, 38.00, 1.50), (0.00, 51.00, 1.50)),
	"hat": ((0.00, 51.00, 2.50), (0.00, 57.00, 2.50)),
	"tail_1": ((0.00, 7.68, -9.30), (0.00, 6.17, -15.11)),
	"leg.L": ((5.00, 6.93, -0.34), (5.00, 2.60, 2.00)),
	"foot.L": ((5.00, 2.60, 2.00), (5.00, 2.60, 6.00)),
	"leg.R": ((-5.00, 6.93, -0.34), (-5.00, 2.60, 2.00)),
	"foot.R": ((-5.00, 2.60, 2.00), (-5.00, 2.60, 6.00)),
	"jaw": ((0.00, 35.00, 8.50), (0.00, 34.00, 14.50)),
	"flipper_1.L": ((9.00, 24.00, 0.08), (12.92, 17.62, 0.53)),
	"flipper_2.L": ((12.92, 17.62, 0.53), (16.85, 11.25, 0.98)),
	"flipper_1.R": ((-9.00, 24.00, 0.08), (-12.92, 17.62, 0.53)),
	"flipper_2.R": ((-12.92, 17.62, 0.53), (-16.85, 11.25, 0.98)),
}
AVE = { # quem voa: modele com as asas abertas, que o programa fecha
	"hips": ((0.00, 14.00, -4.00), (0.00, 23.00, 0.00)),
	"chest": ((0.00, 23.00, 0.00), (0.00, 25.74, 1.22)),
	"head": ((0.00, 37.00, 3.00), (0.00, 50.00, 3.00)),
	"hat": ((0.00, 50.00, 4.00), (0.00, 56.00, 4.00)),
	"tail_1": ((0.00, 12.38, -10.19), (0.00, 9.59, -17.16)),
	"tail_2": ((0.00, 9.59, -17.16), (0.00, 7.02, -24.20)),
	"tail_3": ((0.00, 7.02, -24.20), (0.00, 4.66, -31.32)),
	"tail_4": ((0.00, 4.66, -31.32), (0.00, 2.95, -37.07)),
	"leg.L": ((4.50, 9.53, -3.80), (4.50, 3.00, 1.50)),
	"foot.L": ((4.50, 3.00, 1.50), (4.50, 3.00, 5.50)),
	"leg.R": ((-4.50, 9.53, -3.80), (-4.50, 3.00, 1.50)),
	"foot.R": ((-4.50, 3.00, 1.50), (-4.50, 3.00, 5.50)),
	"neck": ((0.00, 25.74, 1.22), (0.00, 37.00, 3.00)),
	"jaw": ((0.00, 34.00, 10.00), (0.00, 33.00, 16.00)),
	"wing_1.L": ((7.50, 24.52, -0.96), (16.44, 25.60, -0.96)),
	"wing_2.L": ((16.44, 25.60, -0.96), (25.37, 25.78, -2.04)),
	"wing_3.L": ((25.37, 25.78, -2.04), (34.09, 25.08, -4.14)),
	"wing_1.R": ((-7.50, 24.52, -0.96), (-16.44, 25.60, -0.96)),
	"wing_2.R": ((-16.44, 25.60, -0.96), (-25.37, 25.78, -2.04)),
	"wing_3.R": ((-25.37, 25.78, -2.04), (-34.09, 25.08, -4.14)),
}
CALOPSITA = {**AVE, # a ave com uma crista que levanta e deita
	"crest_1": ((0.00, 47.00, 6.50), (0.00, 51.95, 3.11)),
	"crest_2": ((0.00, 51.95, 3.11), (0.00, 55.56, -1.68)),
}
OSSOS = {}

def B(x, y, z): # do programa para o Blender, onde z é para cima e a frente é -y
	return Vec((x, -z, y)) / 10
def P(v):
	return v.x * 10, v.z * 10, -v.y * 10

bpy.ops.wm.read_factory_settings(use_empty=True)
cena = bpy.context.scene
ativo = bpy.context.view_layer.objects

# ---------- esqueleto ----------
arm = bpy.data.objects.new("skeleton", bpy.data.armatures.new("skeleton"))
cena.collection.objects.link(arm); ativo.active = arm; arm.select_set(True)
arm.show_in_front = True
H = Vec((0, 0, 0)) # o centro da cabeça
def esqueleto(ossos):
	OSSOS.clear(); OSSOS.update(ossos); H[:] = OSSOS["head"][0]
	ativo.active = arm; bpy.ops.object.mode_set(mode="EDIT")
	for e in arm.data.edit_bones[:]: arm.data.edit_bones.remove(e)
	for n, (a, b) in OSSOS.items():
		e = arm.data.edit_bones.new(n); e.head = B(*a); e.tail = B(*b)
		e.use_deform = n not in ("head", "hat", "belly")
	bpy.ops.object.mode_set(mode="OBJECT")
esqueleto(BICHO)

# ---------- formas ----------
def malha(nome, bolas, voxel, liso, menos=.3, incha=0):
	"""junta bolas (centro, raios, inclinação para o lado) numa malha só e alisa"""
	bpy.ops.object.select_all(action="DESELECT"); obs = []
	for c, r, *lado in bolas:
		bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=3 if voxel else 2, radius=1, location=B(*c))
		o = bpy.context.object; o.scale = Vec((r[0], r[2], r[1])) / 10; o.rotation_euler.y = lado[0] if lado else 0; obs.append(o)
	for o in obs: o.select_set(True)
	bpy.ops.object.join(); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
	o = bpy.context.object; o.name = o.data.name = nome
	if voxel:
		m = o.modifiers.new("r", "REMESH"); m.mode = "VOXEL"; m.voxel_size = voxel; bpy.ops.object.modifier_apply(modifier="r")
		m = o.modifiers.new("s", "SMOOTH"); m.factor = .5; m.iterations = liso; bpy.ops.object.modifier_apply(modifier="s")
		if incha: # alisar emagrece
			m = o.modifiers.new("i", "DISPLACE"); m.strength = incha / 10; m.mid_level = 0; bpy.ops.object.modifier_apply(modifier="i")
		m = o.modifiers.new("d", "DECIMATE"); m.ratio = menos; bpy.ops.object.modifier_apply(modifier="d")
	bpy.ops.object.shade_smooth()
	return o
def assenta(o, dist):
	"""leva cada ponto até onde dist(x, y, z) dá zero, seguindo a inclinação"""
	e = .02
	for vt in o.data.vertices:
		x, y, z = P(vt.co)
		for _ in range(6):
			d = dist(x, y, z)
			if abs(d) < .002: break
			g = Vec((dist(x + e, y, z) - d, dist(x, y + e, z) - d, dist(x, y, z + e) - d)) / e
			k = max(-1, min(1, d)) / max(g.length_squared, .2)
			x -= g.x * k; y -= g.y * k; z -= g.z * k
		vt.co = B(x, y, z)
	o.data.update()
def superficie(nome, dist, a, b, passo):
	"""malha de quadrados onde dist(x, y, z) dá zero, dentro da caixa de a até b.
	dist recebe vetores do numpy: calcula todos os pontos de uma vez"""
	a = np.array(a, float); n = np.ceil((np.array(b) - a) / passo).astype(int) + 1
	g = np.stack(np.meshgrid(*[a[k] + passo * np.arange(n[k]) for k in range(3)], indexing="ij"))
	d = dist(*g); dentro = d < 0; soma = np.zeros((3, *(n - 1))); conta = np.zeros(n - 1)
	cantos = [(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)]
	corte = lambda m, c: m[tuple(slice(c[k], n[k] - 1 + c[k]) for k in range(3))]
	for c in cantos: # um ponto por cubo, na média de onde a superfície cruza as arestas
		for e in range(3):
			if c[e]: continue
			f = list(c); f[e] = 1; da, db = corte(d, c), corte(d, f); cruza = (da < 0) != (db < 0)
			t = np.where(cruza, da / np.where(cruza, da - db, 1), 0)
			for k in range(3): soma[k] += np.where(cruza, c[k] + (t if k == e else 0), 0)
			conta += cruza
	usa = conta > 0; num = np.full(n - 1, -1); num[usa] = np.arange(usa.sum()); onde = np.argwhere(usa)
	p = a + passo * (onde + (soma[:, usa] / conta[usa]).T); f = []
	for e in range(3):
		u, w = (e + 1) % 3, (e + 2) % 3; s = [slice(1, -1)] * 3; s[e] = slice(None, -1)
		fim = [slice(1, -1)] * 3; fim[e] = slice(1, None); x, y = dentro[tuple(s)], dentro[tuple(fim)]
		q = np.argwhere(x != y); vira = x[x != y]; q[:, u] += 1; q[:, w] += 1
		un, wn = np.eye(3, dtype=int)[u], np.eye(3, dtype=int)[w]
		f.append(np.where(vira[:, None], *(np.stack([num[tuple((q - z).T)] for z in o], 1) for o in ((un + wn, wn, 0 * un, un), (un + wn, un, 0 * un, wn)))))
	for _ in range(4): # acerta os pontos na superfície
		d0 = dist(*p.T); e = .02
		gr = np.stack([dist(*(p + e * np.eye(3)[k]).T) - d0 for k in range(3)], 1) / e
		p -= gr * np.clip(d0 / np.maximum((gr ** 2).sum(1), .3), -passo / 3, passo / 3)[:, None]
	return objeto(nome, [B(*map(float, q)) for q in p], np.concatenate(f).tolist())
# formas para superficie(): distância negativa é dentro
def nmin(a, b, k):
	h = np.maximum(k - np.abs(a - b), 0) / k
	return np.minimum(a, b) - h * h * k / 4
def ell(x, y, z, r):
	k0 = np.sqrt((x / r[0]) ** 2 + (y / r[1]) ** 2 + (z / r[2]) ** 2)
	return k0 * (k0 - 1) / (np.sqrt((x / r[0] ** 2) ** 2 + (y / r[1] ** 2) ** 2 + (z / r[2] ** 2) ** 2) + 1e-5)
def capsula(a, b, ra, rb):
	a, b = np.array(a, float), np.array(b, float); ba = b - a; l = ba @ ba + 1e-9
	def d(x, y, z):
		t = np.clip(((x - a[0]) * ba[0] + (y - a[1]) * ba[1] + (z - a[2]) * ba[2]) / l, 0, 1)
		return np.sqrt((x - a[0] - ba[0] * t) ** 2 + (y - a[1] - ba[1] * t) ** 2 + (z - a[2] - ba[2] * t) ** 2) - ra - (rb - ra) * t
	return d
def tira(o, dentro):
	"""apaga as faces escondidas dentro de outra peça"""
	bm = bmesh.new(); bm.from_mesh(o.data)
	bmesh.ops.delete(bm, geom=[f for f in bm.faces if dentro(*P(f.calc_center_median()))], context="FACES")
	bm.to_mesh(o.data); bm.free()
def smin(a, b, k): # junta duas formas com uma curva suave
	h = max(k - abs(a - b), 0) / k
	return min(a, b) - h * h * k / 4
def elipse(x, y, z, a, b, c):
	k0 = math.sqrt((x / a) ** 2 + (y / b) ** 2 + (z / c) ** 2)
	return k0 * (k0 - 1) / (math.sqrt((x / a / a) ** 2 + (y / b / b) ** 2 + (z / c / c) ** 2) + 1e-5)
def cone(a, b, ra, rb, n=8):
	return [(tuple(a[k] + (b[k] - a[k]) * i / n for k in range(3)), (ra + (rb - ra) * i / n,) * 3) for i in range(n + 1)]
def material(nome, cor):
	m = bpy.data.materials.new(nome); m.use_nodes = True
	lin = [c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4 for c in cor]
	m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (*lin, 1)
	m.diffuse_color = (*lin, 1)
	return m
def pinta(o, f):
	at = o.data.color_attributes.new("Col", "FLOAT_COLOR", "POINT")
	for i, vt in enumerate(o.data.vertices):
		c = f(*P(vt.co)); at.data[i].color_srgb = (*c, 1)
	o.data.materials.append(material(o.name, (1, 1, 1)))
def prende(o, osso):
	o.vertex_groups.new(name=osso).add(range(len(o.data.vertices)), 1, "REPLACE")
	o.modifiers.new("a", "ARMATURE").object = arm; o.parent = arm
def mistura(a, b, t):
	t = max(0, min(1, t)); t = t * t * (3 - 2 * t)
	return tuple(x + (y - x) * t for x, y in zip(a, b))
def manchas(o, qual, cores, em_pe=None):
	"""pinta com bordas nítidas: qual(x, y, z) diz a mancha, e a malha é cortada na linha entre duas.
	Onde qual() dá None a malha é apagada.
	em_pe é a segunda pintura, que aparece quando ele se levanta"""
	quais = lambda *p: (qual(*p), (em_pe or qual)(*p))
	bm = bmesh.new(); bm.from_mesh(o.data)
	bmesh.ops.triangulate(bm, faces=bm.faces[:])
	de = {v: quais(*P(v.co)) for v in bm.verts}; novos = set()
	for e in bm.edges[:]:
		a, b = e.verts
		if de[a] == de[b]: continue
		lo, hi = 0, 1
		for _ in range(12):
			t = (lo + hi) / 2
			if quais(*P(a.co.lerp(b.co, t))) == de[a]: lo = t
			else: hi = t
		novos.add(bmesh.utils.edge_split(e, a, min(max(lo, .02), .98))[1])
	for f in bm.faces[:]:
		n = [v for v in f.verts if v in novos]
		if len(n) == 2: bmesh.utils.face_split(f, *n)
	bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
	bmesh.ops.delete(bm, geom=[f for f in bm.faces if quais(*P(f.calc_center_median()))[0] is None], context="FACES")
	bm.verts.index_update()
	for k in range(2 if em_pe else 1):
		cam = bm.loops.layers.float_color.new(("Col", "Standing")[k])
		for f in bm.faces:
			cor = cores[quais(*P(f.calc_center_median()))[k]]
			for l in f.loops: # a cor pode ser uma função do lugar, para degradês
				l[cam] = (*[x / 12.92 if x <= .04045 else ((x + .055) / 1.055) ** 2.4 for x in (cor(*P(l.vert.co)) if callable(cor) else cor)], 1)
	bm.to_mesh(o.data); bm.free()
	at = o.data.color_attributes; at.active_color_index = at.render_color_index = 0
	o.data.materials.append(material(o.name, (1, 1, 1)))
def pesos_automaticos(corpo, barriga=None): # Ctrl+P > With Automatic Weights
	bpy.ops.object.select_all(action="DESELECT"); corpo.select_set(True); arm.select_set(True); ativo.active = arm
	bpy.ops.object.parent_set(type="ARMATURE_AUTO")
	pesos_corpo(corpo, barriga)
def pesos_corpo(corpo, barriga=None):
	# quadril e peito dividem o corpo por igual, para ele esticar sem dobrar;
	# barriga(x, y, z) diz quanto cada ponto estufa, de 0 a 1
	g = corpo.vertex_groups; sozinho = not g
	q, p, b = (g.get(n) or g.new(name=n) for n in ("hips", "chest", "belly"))
	for vt in corpo.data.vertices:
		soma = sum(e.weight for e in vt.groups if e.group in (q.index, p.index)) if not sozinho else 1; x, y, z = P(vt.co)
		t = max(0, min(1, (z + 11) / 20)); w = barriga(x, y, z) if barriga else 0
		q.add([vt.index], soma * (1 - t) * (1 - w), "REPLACE"); p.add([vt.index], soma * t * (1 - w), "REPLACE")
		if w: b.add([vt.index], soma * w, "REPLACE")
	if sozinho: na_armacao(corpo)
def na_armacao(o):
	o.modifiers.new("a", "ARMATURE").object = arm; o.parent = arm
def pesos_perto(o, ossos, inicio=.3):
	"""para uma corrente de ossos: cada ponto passa aos poucos do osso mais perto para o seguinte"""
	g = [o.vertex_groups.new(name=n) for n in ossos]; seg = [tuple(map(Vec, OSSOS[n])) for n in ossos]
	for vt in o.data.vertices:
		p = Vec(P(vt.co)); melhor = None
		for i, (a, b) in enumerate(seg):
			t = max(0, min(1, (p - a).dot(b - a) / (b - a).length_squared)); d = (p - a.lerp(b, t)).length
			if melhor is None or d < melhor[0]: melhor = (d, i, t)
		_, i, t = melhor; t = max(0, (t - inicio) / (1 - inicio)); t = t * t * (3 - 2 * t) if i < len(g) - 1 else 0
		g[i].add([vt.index], 1 - t, "REPLACE")
		if t: g[i + 1].add([vt.index], t, "REPLACE")
	na_armacao(o)

# pesos à mão e cor única
def peso(o, f):
	"""f(x, y, z) devolve {osso: peso}"""
	for vt in o.data.vertices:
		for n, w in f(*P(vt.co)).items():
			if w > .001: (o.vertex_groups.get(n) or o.vertex_groups.new(name=n)).add([vt.index], w, "REPLACE")
	na_armacao(o)
def cor(o, c): pinta(o, lambda *p: c)

# ---------- rosto ----------
def h(x, y, z): return (H.x + x, H.y + y, H.z + z)
cab = None
def rosto_em(o):
	global cab
	cab = o
def frente(x, y): # z da superfície do rosto
	ok, p, _, _ = cab.ray_cast(B(H.x + x, H.y + y, H.z + 40), Vec((0, 1, 0)))
	return P(p)[2] - H.z if ok else 9
def peca(nome, partes):
	"""partes: (bolas em volta da cabeça, cor); vira um objeto com um material por cor"""
	obs = []
	for bolas, cor in partes:
		o = bolas if hasattr(bolas, "data") else malha("x", [(h(*c), r) for c, r in bolas], 0, 0); o.data.materials.append(material(nome, cor)); obs.append(o)
	bpy.ops.object.select_all(action="DESELECT")
	for o in obs: o.select_set(True)
	ativo.active = obs[0]; bpy.ops.object.join()
	o = bpy.context.object; o.name = o.data.name = nome; prende(o, "head")
def traco(pts, r=.55, sobe=.25):
	return [((x, y, frente(x, y) + sobe), (r, r, r)) for x, y in pts]
def adesivo(partes, sobe=.12, N=32, A=10):
	"""discos (x, y, raio x, raio y) colados na superfície do rosto"""
	v, f = [], []
	for cx, cy, rx, ry in partes:
		b = len(v); v.append(B(*h(cx, cy, frente(cx, cy) + sobe)))
		for a in range(1, A + 1):
			for i in range(N):
				t = 2 * math.pi * i / N; x = cx + rx * a / A * math.cos(t); y = cy + ry * a / A * math.sin(t)
				v.append(B(*h(x, y, frente(x, y) + sobe)))
		q = lambda a, i: b + 1 + (a - 1) * N + i % N
		f += [(b, q(1, i), q(1, i + 1)) for i in range(N)]
		f += [(q(a, i), q(a + 1, i), q(a + 1, i + 1), q(a, i + 1)) for a in range(1, A) for i in range(N)]
	return objeto("x", v, f)
def objeto(nome, v, f):
	m = bpy.data.meshes.new(nome); m.from_pydata(v, [], f); o = bpy.data.objects.new(nome, m); cena.collection.objects.link(o)
	bpy.ops.object.select_all(action="DESELECT"); ativo.active = o; o.select_set(True); bpy.ops.object.shade_smooth()
	return o

# ---------- aves ----------
passo = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(max(0, min(1, (x - a) / (b - a))))
def lados(o): # faz a metade direita: copia, espelha e troca .L por .R nos ossos
	d = o.copy(); d.data = o.data.copy(); cena.collection.objects.link(d); d.name = d.data.name = o.name.replace(".L", ".R")
	for vt in d.data.vertices: vt.co.x *= -1
	d.data.flip_normals()
	for g in d.vertex_groups: g.name = g.name.replace(".L", ".R")
class Penas:
	"""junta várias penas numa malha. lugar(s, c, u) leva da pena para o programa: s = ao longo
	da asa ou da cauda, c = para o lado, u = para cima"""
	def __init__(self, lugar): self.lugar, self.v, self.f, self.c = lugar, [], [], []
	def pena(self, de, ate, larga, u=0, tomba=0, grossa=.55, cima=(1, 1, 1), ponta=(1, 1, 1), baixo=(1, 1, 1), onde=.74, raiz=.55, N=9, M=8):
		"""de, ate: (s, c). u: altura; tomba: quanto um lado fica mais alto, para uma pena cobrir a outra"""
		(s0, c0), (s1, c1) = de, ate; L = math.hypot(s1 - s0, c1 - c0); ds, dc = (s1 - s0) / L, (c1 - c0) / L; b = len(self.v)
		ts = sorted([i / N for i in range(N)] + [onde, .93, .97, .99, 1])
		for t in ts:
			w = larga * (raiz + (1 - raiz) * passo(0, .5, t)) * math.sqrt(max(0, 1 - max(0, (t - .62) / .38) ** 2.3)) + .02
			g = grossa * min(1, w / larga * 1.3)
			for k in range(M):
				a = 2 * math.pi * k / M; q, h_ = w * math.cos(a), g * math.sin(a)
				l = L * t - .9 * (q / larga) ** 2 * t # as linhas acompanham a ponta redonda
				self.v.append(self.lugar(s0 + ds * l - dc * q, c0 + dc * l + ds * q, u + h_ + tomba * q))
		for i, t in enumerate(ts[:-1]):
			for k in range(M):
				self.f.append((b + i * M + k, b + i * M + (k + 1) % M, b + i * M + M + (k + 1) % M, b + i * M + M + k))
				self.c.append(baixo if k >= M // 2 else ponta if t >= onde - 1e-6 else cima)
		for i, vira in ((0, 1), (len(ts) - 1, 0)):
			f = [b + i * M + k for k in range(M)]; self.f.append(tuple(f[::-1] if vira else f)); self.c.append(ponta if i else cima)
	def pronta(self, nome):
		o = objeto(nome, [B(*map(float, p)) for p in self.v], self.f); cam = o.data.color_attributes.new("Col", "FLOAT_COLOR", "CORNER")
		for p, c in zip(o.data.polygons, self.c):
			for l in p.loop_indices: cam.data[l].color_srgb = (*c, 1)
		bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:]); bm.to_mesh(o.data); bm.free()
		o.data.materials.append(material(nome, (1, 1, 1))); return o
def tubo(pts, k, chato=1): # cones em sequência; chato estreita para os lados
	ps = [capsula(a[:3], b[:3], a[3], b[3]) for a, b in zip(pts, pts[1:])]
	def d(x, y, z):
		r = ps[0](x * chato, y, z)
		for q in ps[1:]: r = nmin(r, q(x * chato, y, z), k)
		return r / max(1, chato)
	return d
def olhos_de_lado(cab, olho_lado, olho_alto):
	"""ferramentas para olhos dos lados da cabeça. olho_lado e olho_alto: onde ficam, em radianos a partir da frente"""
	arvore = BVHTree.FromObject(cab, bpy.context.evaluated_depsgraph_get())
	def na_pele(lado, x, y, sobe): # ponto (x, y) do olho, colado na cabeça e virado para fora
		a, e = lado * olho_lado, olho_alto; fora = Vec((math.sin(a) * math.cos(e), math.sin(e), math.cos(a) * math.cos(e)))
		dx = Vec((math.cos(a), 0, -math.sin(a))); d = (fora * 12.5 + dx * x + fora.cross(dx) * y).normalized()
		p = Vec(P(arvore.ray_cast(B(*H), B(*d))[0])) + d * sobe
		return B(*p)
	def disco(partes, sobe, N=40, A=6, cheio=.0):
		"""discos (centro x, centro y, raio x, raio y) nos dois olhos, com x para fora; cheio dá volume"""
		v, f = [], []
		for s in (1, -1):
			for cx, cy, rx, ry in partes:
				b = len(v); v.append(na_pele(s, s * cx, cy, sobe + cheio))
				for a in range(1, A + 1):
					for i in range(N):
						t = 2 * math.pi * i / N; r = a / A; v.append(na_pele(s, s * cx + rx * r * math.cos(t), cy + ry * r * math.sin(t), sobe + cheio * math.sqrt(1 - r * r)))
				q = lambda a, i: b + 1 + (a - 1) * N + i % N
				f += [(b, q(1, i), q(1, i + 1)) for i in range(N)] + [(q(a, i), q(a + 1, i), q(a + 1, i + 1), q(a, i + 1)) for a in range(1, A) for i in range(N)]
		return objeto("x", v, f)
	def risco(pts, r, sobe): # linha grossa sobre o olho
		return [(tuple(c - o for c, o in zip(P(na_pele(s, s * x, y, sobe)), H)), (r, r, r)) for s in (1, -1) for x, y in pts]
	def pontos(lista, sobe, N=20): # discos lisos: (olho, x, y, raio)
		v, f = [], []
		for s, x, y, r in lista:
			b = len(v); v.append(na_pele(s, x, y, sobe)); v += [na_pele(s, x + r * math.cos(2 * math.pi * i / N), y + r * math.sin(2 * math.pi * i / N), sobe) for i in range(N)]
			f += [(b, b + 1 + i, b + 1 + (i + 1) % N) for i in range(N)]
		return objeto("x", v, f)
	return na_pele, disco, risco, pontos

# ---------- salva ----------
def salva(nome):
	print("triângulos:", sum(len(p.vertices) - 2 for o in bpy.data.objects if o.type == "MESH" for p in o.data.polygons))
	bpy.ops.wm.save_as_mainfile(filepath=AQUI + "/" + nome + ".blend", compress=True)
	bpy.ops.export_scene.gltf(filepath=AQUI + "/" + nome + ".glb", export_format="GLB", export_animations=False,
		export_vertex_color="ACTIVE", export_all_vertex_colors=True)
