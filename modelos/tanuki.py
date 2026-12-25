# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# O tanuki em triângulos, com as medidas de pose.h e as cores de tanuki.frag.
# Gera tanuki.blend e tanuki.glb:  blender -b -P modelos/tanuki.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import *

CORES = dict(marrom=(.604, .451, .314), creme=(.941, .875, .753), escuro=(.180, .133, .125), orelha=(.788, .604, .447))
AMBAR, PAPEL, PRETO, BRANCO = (.949, .714, .192), (.973, .957, .918), (.071, .047, .047), (1, 1, 1)

# ---------- corpo ----------
RAIO = {"hips": (13.2, 12.4), "chest": (12.4, 11.6), "front_leg": (5.4, 4.7), "back_leg": (6.4, 4.7), "shin": (4.6, 4.2), "foot": (4.3, 3.9),
	"tail_1": (5, 7.2), "tail_2": (7.2, 8), "tail_3": (8, 6.8), "tail_4": (6.8, 3.6)}
partes = []
for n, (a, b) in OSSOS.items():
	r = next((r for k, r in RAIO.items() if k in n), None)
	if r: partes.append((n, "cauda" if "tail" in n else "corpo" if n in ("hips", "chest") else "pata", Vec(a), Vec(b), *r))
partes.append(("belly", "corpo", Vec((0, 22, -11)), Vec((0, 24, -11)), 7, 6))
quadril, peito = Vec(OSSOS["hips"][0]), Vec(OSSOS["chest"][1]); eixo = (peito - quadril).normalized()
raiz, ponta = Vec(OSSOS["tail_1"][0]), Vec(OSSOS["tail_4"][1])
def perto(p): # de que parte do corpo é este ponto
	melhor = None
	for _, tipo, a, b, ra, rb in partes:
		t = max(0, min(1, (p - a).dot(b - a) / (b - a).length_squared))
		d = (p - a.lerp(b, t)).length - ra - (rb - ra) * t
		if melhor is None or d < melhor[0]: melhor = (d, tipo)
	return melhor[1]
def mancha_corpo(x, y, z):
	p = Vec((x, y, z)); tipo = perto(p)
	if tipo == "pata": return "escuro"
	if tipo == "cauda": return "escuro" if (p - ponta).length < 8.5 and (p - raiz).length > 9 else "marrom"
	q = p - quadril; frente_ = q.dot(eixo) / (peito - quadril).length
	if -q.y > 7.5 and abs(x) < 7: return "creme"
	return "escuro" if frente_ > .72 + .012 * abs(x) else "marrom"
def em_pe(x, y, z): # posição ao longo do corpo depois que ele levanta e encolhe
	al = z + 11
	return al if al < 0 else al * 11 / 20 if al < 20 else al - 9
def mancha_em_pe(x, y, z): # barriga redonda, como em drum() e dizzy()
	return "creme" if 18 - y > 4 and math.hypot(x / 10.5, (em_pe(x, y, z) - 4.5) / 11.5) < 1 else "marrom"
def barriga(x, y, z): # quanto a esfera da pança passa do corpo
	al = em_pe(x, y, z); fora = 13.5 ** 2 - x * x - (al - 5) ** 2
	if y > 16 or fora <= 0: return 0
	corpo_ = 13.2 ** 2 - x * x - min(al, 0) ** 2 - max(al - 11, 0) ** 2
	return max(0, min(1, (4 + math.sqrt(fora) - math.sqrt(max(0, corpo_))) / 4.3)) * min(1, (16 - y) / 6)
def forma(filtro, k): # distância até as partes escolhidas, unidas como em tanuki.frag
	ps = [q[2:] for q in partes if filtro(*q[:2])]
	def dist(x, y, z):
		p = Vec((x, y, z)); d = 1e9
		for a, b, ra, rb in ps:
			t = max(0, min(1, (p - a).dot(b - a) / (b - a).length_squared))
			d = smin(d, (p - a.lerp(b, t)).length - ra - (rb - ra) * t, k)
		return d
	return dist
def junta(filtro): return sum((cone(a, b, ra, rb, 10) for n, tipo, a, b, ra, rb in partes if filtro(n, tipo)), [])
# Tronco, patas e rabo são malhas separadas que se encaixam: assim a pata
# levantada não puxa a pele da barriga
tronco = lambda n, tipo: tipo == "corpo"
corpo = malha("body", junta(tronco), .07, 4); assenta(corpo, forma(tronco, 6))
manchas(corpo, mancha_corpo, CORES, mancha_em_pe)
pesos_corpo(corpo, barriga)
for k in ("front_{}.L", "front_{}.R", "back_{}.L", "back_{}.R"):
	ossos = [k.format(p) for p in ("leg", "shin", "foot")]
	pata = lambda n, tipo: n in ossos
	o = malha(k.format("paw"), junta(pata), .05, 3); assenta(o, forma(pata, 3.5))
	pinta(o, lambda x, y, z: CORES["escuro"]); pesos_perto(o, ossos)
cauda = lambda n, tipo: tipo == "cauda"
rabo = malha("tail", junta(cauda), .06, 3); assenta(rabo, forma(cauda, 4))
manchas(rabo, mancha_corpo, CORES); pesos_perto(rabo, ["tail_1", "tail_2", "tail_3", "tail_4"])

# ---------- cabeça ----------
INC = math.asin(.4350)
bolas = [(h(0, 0, 0), (15.2, 12.4, 12)), (h(11, -4.5, 0), (7, 5.6, 6)), (h(-11, -4.5, 0), (7, 5.6, 6)), (h(0, -4.2, 10.5), (6.2, 4.4, 6))]
bolas += [(h(s * 10.4, 11.2, -1), (5.2, 6, 3), s * INC) for s in (1, -1)]
def dist_cab(x, y, z):
	x = abs(x - H.x); y -= H.y; z -= H.z
	e = smin(elipse(x, y, z, 15.2, 12.4, 12), elipse(x - 11, y + 4.5, z, 7, 5.6, 6), 5)
	e = smin(e, elipse(x, y + 4.2, z - 10.5, 6.2, 4.4, 6), 4)
	u, w = x - 10.4, y - 11.2
	return smin(e, elipse(.9004 * u - .4350 * w, .4350 * u + .9004 * w, z + 1, 5.2, 6, 3), 2)
cab = malha("head_mesh", bolas, .055, 3, .4)
assenta(cab, dist_cab)
def elip(v, r): return math.sqrt(sum((a / b) ** 2 for a, b in zip(v, r)))
def mancha_cab(x, y, z):
	x -= H.x; y -= H.y; z -= H.z; ax = abs(x)
	qx, qy, qz = ax - 10.4, y - 11.2, z + 1
	qx, qy = .9004 * qx - .4350 * qy, .4350 * qx + .9004 * qy
	if elip((qx, qy, qz), (5.2, 6, 3)) < elip((x, y, z), (15.2, 12.4, 12)):
		return "orelha" if elip((qx, qy - .1), (3.1, 3.8)) < 1 and qz > 0 else "escuro"
	fundo = "marrom" if z < -2.5 + .09 * (y + 5) ** 2 else "creme"
	if z <= 0: return fundo
	if z > 12 and ax < .45 and -5.6 < y < -3: return "escuro"
	kx, ky = ax - 7.6, y + .9
	if elip((kx * .84 - ky * .54, kx * .54 + ky * .84), (6.6, 4.3)) < 1: return "escuro"
	return "creme" if elip((ax - 6.2, y - 5.6), (5.2, 2.6)) < 1 else fundo
manchas(cab, mancha_cab, CORES); prende(cab, "head"); rosto_em(cab)

# ---------- rosto ----------
X, Y = 6.1, .5
peca("nose", [([((0, -1.9, 16.2), (2.7, 2, 1.8))], PRETO)])
peca("eyes_open", [
	(adesivo([(s * X, Y, 3.3, 3.3) for s in (1, -1)]), AMBAR),
	(adesivo([(s * X, Y, 2, 2) for s in (1, -1)], .24), PRETO),
	(adesivo([(s * X + .8, Y + 1, .85, .85) for s in (1, -1)], .36), BRANCO)])
arco = [(s * X + 2.4 * math.cos(a), Y - 1.4 + 2.4 * math.sin(a)) for s in (1, -1) for a in [math.pi * i / 24 for i in range(25)]]
peca("eyes_closed", [(traco(arco, .6, .1), AMBAR)])
esp = [(s * X + s * (.3 + .042 * i) * math.cos(i * .2), Y + .2 + (.3 + .042 * i) * math.sin(i * .2)) for s in (1, -1) for i in range(76)]
onda = [(x / 8, -6.9 + .75 * math.sin(x / 8 * 2.3)) for x in range(-27, 28)]
peca("eyes_dizzy", [
	(adesivo([(s * X, Y + .2, 4.3, 4.3) for s in (1, -1)]), PAPEL),
	(traco(esp, .45, .3) + traco(onda, .5, .1), PRETO),
	(adesivo([(s * 11.4, -5.2, 2.7, 1.7) for s in (1, -1)]), (.929, .549, .482))])
peca("mouth_open", [(adesivo([(0, -7.2, 2.4, 1.9)], .15), (.761, .282, .235))])

# ---------- folha ----------
c, s = math.cos(.5), math.sin(.5); c2, s2 = math.cos(.25), math.sin(.25)
def na_cabeca(x, y, z): # inclinada como em build()
	x, y = c2 * x - s2 * y, s2 * x + c2 * y
	return B(c * x + s * z, 45.9 + y, 19 - s * x + c * z)
def folha(x0, x1, sobe): # x em fração da largura, com a nervura no meio
	v, f = [], []; N, K = 28, 6
	for lado in (1, -1):
		for i in range(N + 1):
			z = -9.2 + 18.4 * i / N
			w = 5.6 * math.sqrt(max(1 - z * z / 90, .02)) * (1 - z / 16 if z > 0 else 1)
			for k in range(K + 1):
				x = w * (x0 + (x1 - x0) * k / K) if x1 - x0 > .5 else min(w, .55) * (-1 + 2 * k / K)
				v.append(na_cabeca(x, .035 * z * z - 1 + lado * (.7 * math.sqrt(max(0, 1 - (x / (w + .01)) ** 4)) * min(1, (9.4 - abs(z)) / 1.5) + sobe), z))
	T = (N + 1) * (K + 1); q = lambda l, i, k: l * T + i * (K + 1) + k
	for i in range(N):
		for k in range(K):
			f += [(q(0, i, k), q(0, i + 1, k), q(0, i + 1, k + 1), q(0, i, k + 1)), (q(1, i, k), q(1, i, k + 1), q(1, i + 1, k + 1), q(1, i + 1, k))]
		f += [(q(0, i, 0), q(1, i, 0), q(1, i + 1, 0), q(0, i + 1, 0)), (q(0, i, K), q(0, i + 1, K), q(1, i + 1, K), q(1, i, K))]
	f += [tuple(q(0, i, k) for k in range(K + 1)) + tuple(q(1, i, k) for k in range(K, -1, -1)) for i in (0, N)]
	return objeto("x", v, f)
cabo = objeto("x", [na_cabeca(.8 * math.cos(a * math.pi / 5), .035 * z * z - 1 + .8 * math.sin(a * math.pi / 5), z)
	for z in (-13.6, -12, -10, -8) for a in range(10)],
	[(i * 10 + a, i * 10 + (a + 1) % 10, i * 10 + 10 + (a + 1) % 10, i * 10 + 10 + a) for i in range(3) for a in range(10)] + [tuple(range(10))])
VERDE, CLARO = (.384, .659, .235), (.706, .847, .416)
obs = [(folha(-1, 1, 0), VERDE), (folha(-.1, .1, .06), CLARO), (cabo, CLARO)]
for o, cor in obs: o.data.materials.append(material("leaf", cor))
bpy.ops.object.select_all(action="DESELECT")
for o, _ in obs: o.select_set(True)
ativo.active = obs[0][0]; bpy.ops.object.join(); o = bpy.context.object; o.name = o.data.name = "leaf"
prende(o, "hat")

salva("tanuki")
