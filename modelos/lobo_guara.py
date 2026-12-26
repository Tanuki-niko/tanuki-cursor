# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# Lobo-guará feito no Blender. É o exemplo de bicho pernalta, com pescoço.
# Gera o .blend e o .glb em personagens/lobo-guara:
#   blender -b -P modelos/lobo_guara.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import *
esqueleto(PERNALTA)

# ---------- cores ----------
PELO, PELO_ESCURO = (.84, .41, .20), (.62, .27, .14)   # laranja queimado e as costas das orelhas
CREME, BRANCO = (.985, .935, .865), (1, 1, 1)             # garganta, orelhas por dentro, ponta do rabo
CARVAO, PRETO = (.165, .120, .125), (.063, .040, .045)    # meias, crina e focinho; olhos e nariz
MEL, LINGUA = (.93, .60, .16), (.86, .36, .36)
CORES = dict(pelo=PELO, costas=PELO_ESCURO, claro=CREME, carvao=CARVAO)

# ---------- medidas ----------
MEIA_FRENTE, MEIA_TRAS = 17, 16     # até que altura sobem as meias
ORELHA = (8.6, 10, 3.2)            # metade da largura, da altura e da grossura
ORELHA_EM = (11.5, 9.3, -1.5)       # o meio da orelha, a partir do centro da cabeça
INC, GIRO = .56, .4                 # quanto as orelhas abrem e viram para os lados
OX, OY = 6.4, .3                    # olhos

O = lambda n, k=0: np.array(OSSOS[n][k])
def passo(a, b, x):
	t = max(0, min(1, (x - a) / (b - a))); return t * t * (3 - 2 * t)
def junto(ds, k): # une várias formas com uma curva suave
	def d(x, y, z):
		r = ds[0](x, y, z)
		for f in ds[1:]: r = nmin(r, f(x, y, z), k)
		return r
	return d
def bola(c, r): return lambda x, y, z: ell(x - c[0], y - c[1], z - c[2], r)

# ---------- tronco: peito fundo e cintura fina ----------
tronco = junto([bola((0, 30, 6), (7.9, 8.2, 9)), bola((0, 30, -11), (7.7, 7.6, 8.6)),
	capsula((0, 30.4, -10), (0, 30.2, 6), 6.4, 6.9)], 5)
corpo = superficie("body", tronco, (-11, 16, -23), (11, 41, 19), 1)
def mancha_corpo(x, y, z):
	return "claro" if z > 9 and abs(x) < 5.4 - .02 * max(0, 31 - y) ** 2 else "pelo"
def mancha_em_pe(x, y, z): # a barriga clara, que só aparece quando ele levanta
	return "claro" if y < 27 and math.hypot(x / 6.6, (z + 1) / 13) < 1 else mancha_corpo(x, y, z)
manchas(corpo, mancha_corpo, CORES, mancha_em_pe); pesos_corpo(corpo)

# ---------- pescoço: a base segue o peito e o resto segue a cabeça ----------
base, nuca = O("neck"), O("neck", 1); eixo = (nuca - base) / np.linalg.norm(nuca - base)
def no_pescoco(x, y, z): return float((np.array([x, y, z]) - base) @ eixo) # 0 no peito, 14.8 na cabeça
def peso_pescoco(x, y, z):
	n = passo(-2, 4, no_pescoco(x, y, z) - .6 * max(0, 8 - z)) # a crina das costas fica no peito
	t = max(0, min(1, (z + 11) / 20)) # o mesmo t de pesos_corpo()
	return {"neck": n, "chest": (1 - n) * t, "hips": (1 - n) * (1 - t)}
pescoco = superficie("neck_mesh", junto([capsula(base - eixo * 1.5, nuca - eixo * 2, 7, 6), bola((0, 32, 6), (6.6, 6.6, 7))], 2), (-9, 21, -3), (9, 52, 26), 1)
def mancha_pescoco(x, y, z):
	frente_ = (z - base[2]) * eixo[1] - (y - base[1]) * eixo[2] # quanto está para a frente do eixo
	return "claro" if frente_ > 1.5 and z > 12 and abs(x) < 5.4 else "pelo"
manchas(pescoco, mancha_pescoco, CORES); peso(pescoco, peso_pescoco)

# ---------- crina: tufos da nuca até o começo das costas ----------
TUFOS = [ # (y, z) da raiz e da ponta, raio na raiz
	((44, 11), (47, 2), 4.4), ((40, 8), (42.6, -3), 4.8), ((36.6, 3), (39.2, -9), 4.4)]
def largo(d): return lambda x, y, z: d(x * .8, y, z) # mais larga que alta
crina = superficie("mane", largo(junto([capsula((0, *a), (0, *b), r, .8) for a, b, r in TUFOS], 3)), (-8, 28, -12), (8, 53, 17), .8)
cor(crina, CARVAO); peso(crina, peso_pescoco)

# ---------- pernas: compridas e finas, de meias pretas ----------
for k in (".L", ".R"):
	for lado, meia, coxa in (("front", MEIA_FRENTE, 3.9), ("back", MEIA_TRAS, 4.9)):
		ossos = [f"{lado}_{n}{k}" for n in ("leg", "shin", "foot")]; (a, b, c), d = map(O, ossos), O(ossos[2], 1)
		perna = junto([capsula(a, b, coxa, 2.4), capsula(b, c, 2.4, 2.3), capsula(c, d + (0, 0, .2), 3.4, 3.4)], 2)
		o = superficie(f"{lado}_paw{k}", perna, np.minimum(np.minimum(a, c), d) - 6.5, np.maximum(np.maximum(a, c), d) + 6.5, .75)
		manchas(o, lambda x, y, z: "carvao" if y < meia else "pelo", CORES); pesos_perto(o, ossos)

# ---------- rabo: acaba no terceiro osso, com a ponta branca ----------
RABO = ["tail_1", "tail_2", "tail_3"]; raio = [3.4, 4.6, 5, 2.6]
rabo = superficie("tail", junto([capsula(O(n), O(n, 1), raio[i], raio[i + 1]) for i, n in enumerate(RABO)], 3), (-7, 24, -42), (7, 45, -14), .8)
manchas(rabo, lambda x, y, z: "claro" if z < -32.5 + .8 * math.cos(3 * math.atan2(x, y - 35)) else "pelo", CORES); pesos_perto(rabo, RABO)

# ---------- cabeça ----------
def na_orelha(x, y, z): # lugar dentro da orelha, já desinclinada; vale para as duas
	x, y, z = abs(x) - ORELHA_EM[0], y - ORELHA_EM[1], z - ORELHA_EM[2]; c, s = math.cos(INC), math.sin(INC)
	x, y = c * x - s * y, s * x + c * y
	c, s = math.cos(GIRO), math.sin(GIRO); x, z = c * x - s * z, s * x + c * z
	return x * (1 + .036 * (y + 3)), y, z # mais fina em cima
def dist_orelha(x, y, z):
	x, y, z = na_orelha(x, y, z); fora = ell(x, y, z, ORELHA) * .8
	return np.maximum(fora, -ell(x, y - .4, z - 3.4, (ORELHA[0] - 1.6, ORELHA[1] - 1.8, 3)) * .8) # escavada na frente
CRANIO = (13.2, 11.2, 11)
def dist_cab(x, y, z):
	ax = np.abs(x)
	d = nmin(ell(x, y, z, CRANIO), ell(ax - 8.6, y + 4.2, z - 1, (6.4, 5.4, 6.4)), 4)   # bochechas
	d = nmin(d, ell(x, y + 4.3, z - 10, (4.6, 3.9, 7.6)), 4)                             # focinho
	return nmin(d, dist_orelha(x, y, z), 1.6)
cab = superficie("head_mesh", lambda x, y, z: dist_cab(x - H.x, y - H.y, z - H.z), h(-24, -13, -13), h(24, 28, 20), .85)
def mancha_cab(x, y, z):
	x -= H.x; y -= H.y; z -= H.z; ax = abs(x); u, w, q = na_orelha(x, y, z)
	if y > 6 and ell(u, w, q, ORELHA) < ell(x, y, z, CRANIO):
		if q > 0 and math.hypot(u / (ORELHA[0] - 1.5), (w - .4) / (ORELHA[1] - 1.7)) < 1: return "claro"
		return "costas" if w > 5.5 or q < -.8 else "pelo"
	if z > 12 + .10 * ax * ax and y > -6.4 + .02 * ax * ax: return "carvao" # ponta do focinho
	if y < -5 + .2 * max(0, ax - 4) - .06 * max(0, 7 - z) ** 2: return "claro"             # queixo e bochechas
	return "pelo"
manchas(cab, mancha_cab, CORES); prende(cab, "head"); rosto_em(cab)
# o topete é o começo da crina: gira com a cabeça
lados = [capsula(h(0, 7.6, -2.6), h(s * 5, 12.8 - .5 * s, -5), 2.8, .8) for s in (1, -1)] # duas mechas abertas no alto
topete = superficie("forelock", largo(junto(lados + [capsula(h(0, *a), h(0, *b), r, .8) for a, b, r in
(((7.6, -3.6), (12.6, -9), 3.4), ((4.2, -6), (9.8, -14.5), 4.2), ((.5, -7), (4, -17), 4.5), ((-3.5, -7), (-1.5, -16), 4.2))], 3)), h(-8, -8, -19), h(8, 18, 3), .8)
cor(topete, CARVAO); prende(topete, "head")

# ---------- rosto ----------
peca("nose", [([((0, -2.6, frente(0, -2.6) - .3), (2.3, 1.7, 1.5))], PRETO)])
peca("eyes_open", [
	(adesivo([(s * OX, OY, 3.8, 4.4) for s in (1, -1)], .12, 28, 7), PRETO),
	(adesivo([(s * OX, OY - .6, 3, 3.3) for s in (1, -1)], .22, 28, 7), MEL),
	(adesivo([(s * OX, OY - .1, 2.2, 2.9) for s in (1, -1)], .32, 24, 6), PRETO),
	(adesivo([(s * OX + 1, OY + 1.7, 1.3, 1.3) for s in (1, -1)] + [(s * OX - 1, OY - 1.6, .55, .55) for s in (1, -1)], .42, 20, 3), BRANCO)])
arco = [(s * OX + 2.8 * math.cos(a), OY - 1.3 + 2.5 * math.sin(a)) for s in (1, -1) for a in [math.pi * i / 20 for i in range(21)]]
peca("eyes_closed", [(traco(arco, .62, .1), PRETO)])
esp = [(s * OX + s * (.3 + .042 * i) * math.cos(i * .2), OY + (.3 + .042 * i) * math.sin(i * .2)) for s in (1, -1) for i in (75 * math.sqrt(k / 46) for k in range(47))]
peca("eyes_dizzy", [(adesivo([(s * OX, OY, 4.2, 4.2) for s in (1, -1)]), CREME), (traco(esp, .5, .3), PRETO)])
peca("mouth_open", [(adesivo([(0, -7.1, 2.7, 1.8)], .15, 24, 6), LINGUA)])

# a cor das estrelas e do clique; a bolinha fica escondida dentro da cabeça
o = malha("accent", [(tuple(H), (.5, .5, .5))], 0, 0); o.data.materials.append(material("accent", (.98, .72, .25))); prende(o, "head")

salva("../personagens/lobo-guara/lobo-guara")
