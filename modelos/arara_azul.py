# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# Arara-azul-grande (Anodorhynchus hyacinthinus) no Blender. É o exemplo de quem voa.
# Gera o .blend e o .glb em personagens/arara-azul:
#   blender -b -P modelos/arara_azul.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import *
esqueleto(AVE)

# ---------- cores ----------
AZUL, CLARO, MEIO, ESCURO = (.125, .285, .860), (.200, .410, .960), (.110, .240, .770), (.070, .150, .560) # corpo, ombro das asas, pontas das penas curtas e das compridas
CINZA = (.190, .215, .345)                     # embaixo das asas e da cauda: cinza-escuro, puxando para o azul
AMARELO = (1, .800, .090)                      # em volta dos olhos e na base do bico
BICO, PE, UNHA = (.205, .200, .250), (.330, .335, .390), (.170, .165, .205)
OLHO, BRANCO = (.075, .050, .085), (1, 1, 1)
LINGUA = (.930, .450, .430)

# ---------- medidas ----------
CABECA = (13, 12, 12.4)     # raios
OLHO_LADO, OLHO_ALTO = .75, .10 # onde fica o olho, em radianos a partir da frente
RAIO_OLHO, RAIO_ANEL = 3.5, 5.0

# ---------- corpo e pescoço ----------
def d_corpo(x, y, z):
	d = nmin(ell(x, y - 13.6, z + 2.2, (11.2, 9.8, 10.6)), ell(x, y - 22, z + .2, (8.8, 8.2, 8.6)), 6)
	d = nmin(d, ell(x, y - 18, z + 5.2, (7, 7.6, 8)), 4)                            # costas, entre as asas fechadas
	d = nmin(d, capsula((0, 24, .5), (0, 34, 2.6), 7.6, 8)(x, y, z), 5)
	return nmin(d, capsula((0, 13.5, -8), (0, 11, -16), 6, 3.4)(x, y, z), 5)       # começo da cauda
corpo = superficie("body", d_corpo, (-12, 2, -22), (12, 44, 13), 1); cor(corpo, AZUL)
def p_corpo(x, y, z):
	al = (y - 14) * .914 + (z + 4) * .406; p, n = passo(0, 9.8, al), passo(11, 21, al) # altura ao longo do corpo
	c = passo(-10, -15, z)
	return {"hips": (1 - p) * (1 - c), "chest": p * (1 - n) * (1 - c), "neck": n * (1 - c), "tail_1": c}
peso(corpo, p_corpo)

# ---------- pernas ----------
coxa, pe = (np.array(OSSOS[n][0]) for n in ("leg.L", "foot.L"))
o = superficie("thigh.L", capsula((4.5, 9.8, -3.4), (4.5, 6.4, -.8), 4.3, 3), (-1, 1, -9), (10, 16, 5), .8); cor(o, AZUL)
peso(o, lambda x, y, z: {"leg.L": 1}); lados(o)
def d_pe(x, y, z): # dois dedos para a frente e dois para trás
	x = np.abs(x - pe[0]); d = capsula((0, 6.6, -1), (0, 2.4, 1), 1.5, 1.4)(x, y, z)
	return nmin(nmin(d, capsula((.7, 1.8, 1.4), (1.5, 1.1, 4.7), 1.2, 1.05)(x, y, z), 1), capsula((.7, 1.8, 1), (1.5, 1.1, -1.7), 1.2, 1)(x, y, z), 1)
o = superficie("foot_mesh.L", d_pe, (0, -.6, -5), (9, 9, 8), .5)
manchas(o, lambda x, y, z: "unha" if z > 4.9 or z < -2 else "pe", dict(pe=PE, unha=UNHA))
peso(o, lambda x, y, z: (lambda t: {"leg.L": t, "foot.L": 1 - t})(passo(4, 6.4, y))); lados(o)

# ---------- asas ----------
pena = lambda onde_, *p, **k: onde_.pena(*p, **{**dict(cima=AZUL, ponta=ESCURO, baixo=CINZA), **k})
juntas = np.array([OSSOS[f"wing_{i}.L"][0] for i in (1, 2, 3)] + [OSSOS["wing_3.L"][1]]) # ombro, cotovelo, punho e ponta
def na_asa(s, c, u):
	"""s = distância do ombro, c = para a frente. A asa é abaulada: fechada, ela abraça o corpo"""
	k = np.array([np.interp(s, (0, 9, 18, 27), juntas[:, i]) for i in range(3)]); k[0] += min(0, s) + max(0, s - 27)
	return k + (0, u - .05 * min(0, c) ** 2 - .006 * max(0, s - 8) ** 2, c)
asa = Penas(na_asa)
VOO = [ # penas compridas, do corpo para a ponta: onde nasce, onde termina e meia largura
	((-1, 0), (7, -5.6), 2.5), ((2, 0), (11, -7.4), 2.6), ((5.5, 0), (15.4, -9), 2.7), ((9, 0), (20.4, -10.3), 2.7),
	((12.5, 0), (25.6, -11), 2.7), ((15.5, 0), (31, -10.4), 2.6), ((18, .4), (35.4, -8.2), 2.5), ((19, .8), (38.2, -4.6), 2.4), ((19, 1.4), (38.6, -.4), 2.2)]
for i, (a, b, w) in enumerate(VOO): pena(asa, a, b, w, u=-.1 - .1 * i, tomba=.12, baixo=ESCURO if i < 4 else CINZA) # por baixo, as de perto do corpo são azuis
COBRE = [((-2, 1), (3.6, -3.6), 2.2), ((1.5, 1), (7.4, -4.6), 2.3), ((5, 1), (11.6, -5.2), 2.3), ((8.5, 1), (16, -5.4), 2.3), ((12, 1), (20.4, -5.2), 2.3), ((15, 1.4), (24.4, -4), 2.2), ((16.5, 1.8), (26.5, -.8), 1.9)]
for i, (a, b, w) in enumerate(COBRE): pena(asa, a, b, w, u=.75 - .06 * i, tomba=.1, cima=CLARO, ponta=MEIO, baixo=AZUL, onde=.82)
# o braço, gordinho, na borda da frente
for a, b, w, g in (((-3, .6), (12, 1.6), 2.9, 1.9), ((7, 1.4), (23, 1.6), 2.4, 1.6)): pena(asa, a, b, w, u=.5, grossa=g, cima=CLARO, ponta=CLARO, baixo=AZUL, raiz=.8, M=14)
o = asa.pronta("wing.L")
def p_asa(x, y, z):
	s = x - 7.5; a, b = passo(6, 12, s), passo(15, 21, s)
	return {"wing_1.L": 1 - a, "wing_2.L": a * (1 - b), "wing_3.L": b}
peso(o, p_asa); lados(o)

# ---------- cauda ----------
fila = np.array([(0, 13, -8)] + [OSSOS[f"tail_{i}"][0] for i in (1, 2, 3, 4)] + [OSSOS["tail_4"][1]])
longe = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(fila, axis=0), axis=1))])
def na_cauda(s, c, u):
	return np.array([c, np.interp(s, longe, fila[:, 1]) + u - .05 * c * c, np.interp(s, longe, fila[:, 2])])
cauda = Penas(na_cauda); fim = longe[-1]
for i, (lado, ate, w) in enumerate(((5.2, .46, 2.5), (4.2, .62, 2.6), (2.9, .78, 2.6), (1.5, .92, 2.5))): # as do meio são as mais compridas
	for sx in (1, -1): pena(cauda, (0, sx * lado * .5), (fim * ate, sx * lado), w, u=-.5 + .3 * i, onde=.8, N=14)
pena(cauda, (0, 0), (fim, 0), 2.6, u=.75, onde=.84, N=16)
o = cauda.pronta("tail"); pesos_perto(o, ["tail_1", "tail_2", "tail_3", "tail_4"])

# ---------- cabeça ----------
def d_cabeca(x, y, z):
	x, y, z = x - H.x, y - H.y, z - H.z
	return nmin(ell(x, y, z, CABECA), ell(np.abs(x) - 6.6, y + 4.8, z - 1.5, (6, 5.8, 7)), 5)
cab = superficie("head_mesh", d_cabeca, h(-15, -14, -14), h(15, 14, 14), .95); cor(cab, AZUL); prende(cab, "head"); rosto_em(cab)
# topete: três peninhas que balançam
topete = Penas(lambda s, c, u: np.array(h(c, 10.4 + s * .9 - .035 * s * s, -1.5 - .5 * s - .05 * s * s + u)))
for c, l in ((-2.2, 5.2), (2.2, 5.2), (0, 7)): pena(topete, (0, c * .3), (l, c), 1.5, u=.3 if c else 0, grossa=.9, ponta=AZUL, baixo=AZUL)
o = topete.pronta("crest"); peso(o, lambda x, y, z: (lambda t: {"head": 1 - t, "hat": t})(.35 * passo(H.y + 11, H.y + 16, y)))

# ---------- bico ----------
CIMA = [(*h(0, -.8, 8), 5.2), (*h(0, .1, 12.6), 4.9), (*h(0, -1.3, 16.2), 4), (*h(0, -4.8, 18.5), 2.7), (*h(0, -8.8, 18.7), 1.4), (*h(0, -11.2, 17.7), .6)]
BAIXO = [(*h(0, -6.4, 7), 4), (*h(0, -7.4, 11.6), 3.2), (*h(0, -7.2, 14.2), 2)]
o = superficie("beak", tubo(CIMA, 2, 1.12), h(-7, -13, 4), h(7, 8, 24), .55); cor(o, BICO); prende(o, "head")
o = superficie("mandible", tubo(BAIXO, 2), h(-6, -13, 2), h(6, 0, 20), .6); cor(o, BICO); prende(o, "jaw")

# ---------- rosto ----------
na_pele, disco, risco, pontos = olhos_de_lado(cab, OLHO_LADO, OLHO_ALTO)
peca("eye_ring", [(disco([(0, 0, RAIO_ANEL, RAIO_ANEL + .2)], .1, cheio=.5, A=8), AMARELO)])
R = RAIO_OLHO
brilhos = [b for s in (1, -1) for b in ((s, 1.05, 1.35, 1.15), (s, -1.2, -1.3, .6))] # do mesmo lado nos dois olhos
peca("eyes_open", [(disco([(-.1, 0, R, R + .3)], .75), OLHO), (pontos(brilhos, .95), BRANCO)])
arco = [(2.7 * math.cos(a), -1.1 + 2.6 * math.sin(a)) for a in [math.pi * i / 16 for i in range(17)]]
peca("eyes_closed", [(risco(arco, .62, .7), OLHO)])
esp = [((.2 + 3.4 * k) * math.cos(15 * k), (.2 + 3.4 * k) * math.sin(15 * k)) for k in [math.sqrt(i / 60) for i in range(61)]]
peca("eyes_dizzy", [(disco([(0, 0, R + .5, R + .7)], .7), BRANCO), (risco(esp, .45, .9), OLHO)])
# meia-lua amarela ao lado da mandíbula
def d_lua(x, y, z):
	x, y, z = np.abs(x - H.x), y - H.y, z - H.z
	ang = np.clip(np.arctan2(x, -(y + 4.6)), 0, 2); g = 1.75 * np.sqrt(np.clip(1.02 - (ang / 2) ** 3, 0, 1)) + .3
	return np.sqrt((x - 5.3 * np.sin(ang)) ** 2 + (y + 4.6 + 6 * np.cos(ang)) ** 2 + ((z - 11.4 + .1 * x) / 1.1) ** 2) - g
o = superficie("beak_skin", d_lua, h(-9, -14, 7), h(9, 0, 15), .5); cor(o, AMARELO); prende(o, "jaw")
o = malha("mouth_open", [(h(0, -4.6, 13.6), (2.1, .9, 3.2))], 0, 0); o.data.materials.append(material("tongue", LINGUA)); prende(o, "jaw")

# a cor das estrelas e do clique vem do material "accent"; a bolinha fica escondida na cabeça
o = malha("accent", [(tuple(H), (.5, .5, .5))], 0, 0); o.data.materials.append(material("accent", AMARELO)); prende(o, "head")

salva("../personagens/arara-azul/arara-azul")
