# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# Calopsita (Nymphicus hollandicus) cinza no Blender. É o exemplo de como dar um osso a mais a
# um esqueleto que já existe: é a ave, com dois ossos na crista. Gera o .blend e o .glb em
# personagens/calopsita:
#   blender -b -P modelos/calopsita.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import *
esqueleto(CALOPSITA)

# ---------- cores ----------
CINZA, CLARO, ASA, ESCURO = (.665, .680, .735), (.790, .800, .840), (.560, .575, .645), (.330, .340, .410) # corpo, barriga, asas, penas compridas
BRANCO, AMARELO, LIMAO = (.985, .980, .955), (1, .870, .330), (1, .925, .560) # mancha das asas, rosto, pontas da crista e queixo
LARANJA = (1, .500, .200)                                                     # bochechas
BICO, PE, UNHA = (.500, .480, .530), (.790, .640, .640), (.400, .360, .400)
OLHO, LINGUA = (.085, .055, .080), (.930, .450, .430)

# ---------- medidas ----------
CABECA = (12, 11.4, 11.6)      # raios
OLHO_LADO, OLHO_ALTO = .70, .08 # onde fica o olho, em radianos a partir da frente
RAIO_OLHO = 3.6

# ---------- corpo e pescoço ----------
def d_corpo(x, y, z):
	d = nmin(ell(x, y - 13.6, z + 2.6, (9.9, 9.4, 9.6)), ell(x, y - 21.5, z + .2, (8.1, 8.2, 7.9)), 6)
	d = nmin(d, ell(x, y - 18, z + 4.8, (6.4, 7.6, 7.4)), 4)                       # costas, entre as asas fechadas
	d = nmin(d, capsula((0, 24, .5), (0, 34, 2.6), 7, 7.6)(x, y, z), 5)
	return nmin(d, capsula((0, 13, -8), (0, 10.8, -16), 5, 2.8)(x, y, z), 5)      # começo da cauda
corpo = superficie("body", d_corpo, (-11, 2, -21), (11, 43, 12), 1)
pinta(corpo, lambda x, y, z: mistura(CINZA, CLARO, (z - 1 - .25 * abs(x)) / 5))    # a barriga é mais clara
def p_corpo(x, y, z):
	al = (y - 14) * .914 + (z + 4) * .406; p, n = passo(0, 9.8, al), passo(11, 21, al) # altura ao longo do corpo
	c = passo(-10, -15, z)
	return {"hips": (1 - p) * (1 - c), "chest": p * (1 - n) * (1 - c), "neck": n * (1 - c), "tail_1": c}
peso(corpo, p_corpo)

# ---------- pernas ----------
pe = np.array(OSSOS["foot.L"][0])
o = superficie("thigh.L", capsula((4.3, 9.8, -3.4), (4.5, 6.4, -.8), 3.9, 2.6), (-1, 1, -9), (10, 16, 5), .8); cor(o, CLARO)
peso(o, lambda x, y, z: {"leg.L": 1}); lados(o)
def d_pe(x, y, z): # dois dedos para a frente e dois para trás
	x = np.abs(x - pe[0]); d = capsula((0, 6.6, -1), (0, 2.2, 1), 1.25, 1.15)(x, y, z)
	return nmin(nmin(d, capsula((.6, 1.6, 1.4), (1.5, 1, 4.9), 1.05, .9)(x, y, z), 1), capsula((.6, 1.6, 1), (1.5, 1, -1.7), 1.05, .85)(x, y, z), 1)
o = superficie("foot_mesh.L", d_pe, (0, -.6, -5), (9, 9, 8), .5)
manchas(o, lambda x, y, z: "unha" if z > 5 or z < -2.1 else "pe", dict(pe=PE, unha=UNHA))
peso(o, lambda x, y, z: (lambda t: {"leg.L": t, "foot.L": 1 - t})(passo(4, 6.4, y))); lados(o)

# ---------- asas ----------
juntas = np.array([OSSOS[f"wing_{i}.L"][0] for i in (1, 2, 3)] + [OSSOS["wing_3.L"][1]]) # ombro, cotovelo, punho e ponta
def na_asa(s, c, u):
	"""s = distância do ombro, c = para a frente. A asa é abaulada: fechada, ela abraça o corpo"""
	k = np.array([np.interp(s, (0, 9, 18, 27), juntas[:, i]) for i in range(3)]); k[0] += min(0, s) + max(0, s - 27)
	return k + (0, u - .05 * min(0, c) ** 2 - .006 * max(0, s - 8) ** 2, c)
asa = Penas(na_asa)
VOO = [ # penas compridas, do corpo para a ponta: onde nasce, onde termina e meia largura
	((-1, 0), (7, -5.4), 2.4), ((2, 0), (11, -7), 2.5), ((5.5, 0), (15.4, -8.4), 2.5), ((9, 0), (20.4, -9.4), 2.5),
	((12.5, 0), (25.6, -9.9), 2.5), ((15.5, 0), (31, -9.2), 2.4), ((18, .4), (35.4, -7.2), 2.3), ((19, .8), (38, -4), 2.1), ((19, 1.4), (38.4, -.4), 1.9)]
for i, (a, b, w) in enumerate(VOO): asa.pena(a, b, w, u=-.1 - .1 * i, tomba=.12, cima=ASA if i < 2 else ESCURO, ponta=ESCURO, baixo=ASA)
# a mancha branca, que só as calopsitas têm: as penas do meio da asa
COBRE = [((-2, 1), (3.6, -3.4), 2.1), ((1.5, 1), (7.4, -4.8), 2.3), ((5, 1), (11.6, -5.8), 2.4), ((8.5, 1), (16, -6.2), 2.4), ((12, 1), (20.4, -6), 2.4), ((15, 1.4), (24.4, -4.4), 2.2), ((16.5, 1.8), (26.5, -.8), 1.9)]
for i, (a, b, w) in enumerate(COBRE):
	c = ASA if i in (0, 6) else BRANCO; asa.pena(a, b, w, u=.75 - .06 * i, tomba=.1, cima=c, ponta=c, baixo=ASA, onde=.82)
# o braço, gordinho, na borda da frente
for a, b, w, g in (((-3, .6), (12, 1.6), 2.5, 1.8), ((7, 1.4), (23, 1.6), 2, 1.5)): asa.pena(a, b, w, u=.5, grossa=g, cima=ASA, ponta=ASA, baixo=ASA, raiz=.8, M=14)
o = asa.pronta("wing.L")
def p_asa(x, y, z):
	s = x - 7.5; a, b = passo(6, 12, s), passo(15, 21, s)
	return {"wing_1.L": 1 - a, "wing_2.L": a * (1 - b), "wing_3.L": b}
peso(o, p_asa); lados(o)

# ---------- cauda, comprida e pontuda ----------
fila = np.array([(0, 13, -8)] + [OSSOS[f"tail_{i}"][0] for i in (1, 2, 3, 4)] + [OSSOS["tail_4"][1]])
longe = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(fila, axis=0), axis=1))])
cauda = Penas(lambda s, c, u: np.array([c, np.interp(s, longe, fila[:, 1]) + u - .05 * c * c, np.interp(s, longe, fila[:, 2]) - max(0, s - longe[-1])])); fim = longe[-1]
for i, (lado, ate, w) in enumerate(((3.9, .42, 2.1), (3.1, .60, 2.2), (2.1, .78, 2.1), (1.0, .96, 1.9))): # as do meio são as mais compridas
	c = (CINZA, ASA, CINZA, ASA)[i]
	for sx in (1, -1): cauda.pena((0, sx * lado * .5), (fim * ate, sx * lado), w, u=-.5 + .3 * i, cima=c, ponta=c, baixo=ESCURO, onde=.8, N=14)
cauda.pena((0, 0), (fim * 1.08, 0), 1.8, u=.75, cima=CINZA, ponta=ESCURO, baixo=ESCURO, onde=.8, N=16)
o = cauda.pronta("tail"); pesos_perto(o, ["tail_1", "tail_2", "tail_3", "tail_4"])

# ---------- cabeça ----------
def d_cabeca(x, y, z):
	x, y, z = x - H.x, y - H.y, z - H.z
	return nmin(ell(x, y, z, CABECA), ell(np.abs(x) - 5.6, y + 4.4, z - 2, (6, 5.6, 6.6)), 5)
cab = superficie("head_mesh", d_cabeca, h(-14, -13, -13), h(14, 13, 13), .8)
BOCHECHA = Vec((math.sin(1.22) * math.cos(-.36), math.sin(-.36), math.cos(1.22) * math.cos(-.36))) # para onde fica a laranja
def plumagem(x, y, z):
	d = Vec((abs(x - H.x), y - H.y, z - H.z)).normalized(); g = d.angle(BOCHECHA)
	if g < .30: return "bochecha"
	return "rosto" if g < .47 or d.z > .12 + .30 * max(0, -d.y) - .25 * max(0, d.y) else "nuca"
manchas(cab, plumagem, dict(bochecha=LARANJA, nuca=CINZA, rosto=lambda x, y, z: mistura(LIMAO, AMARELO, (y - H.y + 9) / 9)))
prende(cab, "head"); rosto_em(cab)

# ---------- crista ----------
a, m, b = (Vec(OSSOS[n][k]) for n, k in (("crest_1", 0), ("crest_1", 1), ("crest_2", 1)))
crista = Penas(None)
def fio(z, x, comp, cai, larga): # z: onde nasce na testa; cai: para trás, em radianos, da raiz até a ponta
	base = Vec(h(x * .5, 9.4 - .03 * (z - 1) ** 2, z))
	pts = [base]
	for i in range(24):
		t = i / 24; g = cai[0] + (cai[1] - cai[0]) * t; pts.append(pts[-1] + Vec((x / comp, math.cos(g), -math.sin(g))) * comp / 24)
	pts = np.array([tuple(p) for p in pts]); ss = np.linspace(0, comp, 25)
	def lugar(s, c, u):
		i = min(23, int(max(0, s) / comp * 24)); d = pts[i + 1] - pts[i]; d /= np.linalg.norm(d); n = np.array((0, -d[2], d[1]))
		return np.array([np.interp(s, ss, pts[:, k]) for k in range(3)]) + (c, 0, 0) - n * u
	crista.lugar = lugar
	crista.pena((0, 0), (comp, 0), larga, grossa=larga * .95, cima=AMARELO, ponta=LIMAO, baixo=AMARELO, onde=.72, raiz=.75, N=12, M=10)
# as da frente são curtas; as de trás, compridas e com a ponta virada para cima
for z, x, comp, cai, larga in ((6.2, 0, 7.5, (.1, .95), 1.35), (5, 1.6, 9.5, (.2, .95), 1.35), (5, -1.6, 9.5, (.2, .95), 1.35), (3.6, 0, 13, (.3, .95), 1.5),
	(2.2, 1.5, 15, (.5, .8), 1.4), (2.2, -1.5, 15, (.5, .8), 1.4), (.6, 0, 18, (.75, .6), 1.4)): fio(z, x, comp, cai, larga)
o = crista.pronta("crest"); pesos_perto(o, ["crest_1", "crest_2"], 0)

# ---------- bico, pequeno e curvo ----------
CIMA = [(*h(0, -1.6, 8.5), 3.6), (*h(0, -1.7, 11.6), 3.3), (*h(0, -3.0, 13.6), 2.5), (*h(0, -5.2, 14.5), 1.6), (*h(0, -7.4, 14.3), .7)]
BAIXO = [(*h(0, -5.6, 7.5), 2.8), (*h(0, -6.2, 10.6), 2.2), (*h(0, -6.2, 12), 1.5)]
o = superficie("beak", tubo(CIMA, 1.6, 1.1), h(-5, -9, 4), h(5, 4, 18), .4); cor(o, BICO); prende(o, "head")
o = superficie("mandible", tubo(BAIXO, 1.6), h(-5, -10, 3), h(5, -1, 16), .5); cor(o, BICO); prende(o, "jaw")

# ---------- rosto ----------
na_pele, disco, risco, pontos = olhos_de_lado(cab, OLHO_LADO, OLHO_ALTO)
R = RAIO_OLHO
brilhos = [b for s in (1, -1) for b in ((s, 1.0, 1.3, 1.15), (s, -1.15, -1.25, .55))] # do mesmo lado nos dois olhos
peca("eyes_open", [(disco([(0, 0, R, R + .35)], .2, cheio=.45), OLHO), (pontos(brilhos, .85), (1, 1, 1))])
arco = [(2.7 * math.cos(a), -1.1 + 2.5 * math.sin(a)) for a in [math.pi * i / 16 for i in range(17)]]
peca("eyes_closed", [(risco(arco, .6, .25), OLHO)])
esp = [((.2 + 3.2 * k) * math.cos(15 * k), (.2 + 3.2 * k) * math.sin(15 * k)) for k in [math.sqrt(i / 60) for i in range(61)]]
peca("eyes_dizzy", [(disco([(0, 0, R + .5, R + .7)], .25), (1, 1, 1)), (risco(esp, .43, .45), OLHO)])
o = malha("mouth_open", [(h(0, -4.6, 10.8), (1.6, .8, 2.4))], 0, 0); o.data.materials.append(material("tongue", LINGUA)); prende(o, "jaw")

# a cor das estrelas e do clique vem do material "accent"; a bolinha fica escondida na cabeça
o = malha("accent", [(tuple(H), (.5, .5, .5))], 0, 0); o.data.materials.append(material("accent", (1, .640, .200))); prende(o, "head")

salva("../personagens/calopsita/calopsita")
