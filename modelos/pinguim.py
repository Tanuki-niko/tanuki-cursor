# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# Pinguim gordinho feito no Blender. Gera o .blend e o .glb em personagens/pinguim:
#   blender -b -P modelos/pinguim.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import *
esqueleto(PINGUIM)

# ---------- cores e medidas para mexer ----------
MARINHO, BRANCO, OURO = (.185, .225, .390), (.985, .975, .955), (1, .775, .260)
LARANJA, LARANJA_ESCURO, ROSADO = (.980, .560, .190), (.890, .440, .130), (1, .740, .700)
PRETO, REFLEXO, BRILHO = (.055, .055, .110), (.330, .440, .780), (1, 1, 1)
BOCA, LINGUA = (.560, .130, .170), (.960, .500, .500)
BARRIGA = (13.4, 11.8, 11.8)       # raios da barriga: largura, altura, fundura
CABECA = (13.4, 11.8, 12)          # raios da cabeça
OX, OY, OLHO = 5.9, .4, (2.75, 3.5) # olhos: lugar e raios
BICO = -3                          # altura do bico em relação ao centro da cabeça
MALHA = .8                         # tamanho dos quadradinhos: menor = mais liso e mais pesado

passo = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(max(0, min(1, (x - a) / (b - a))))
O = lambda n: np.array(OSSOS[n][0])
na_cabeca = lambda f: lambda x, y, z: f(x - H.x, y - H.y, z - H.z)
caixa = lambda *r: tuple(H[i] + r[i] for i in range(3))
def nomeia(o, nome, osso="head"):
	o.name = o.data.name = nome; prende(o, osso)

# ---------- corpo: uma pera que entra por baixo da cabeça ----------
def dist_corpo(x, y, z):
	return nmin(ell(x, y - 13.6, z + .8, BARRIGA), ell(x, y - 24, z, (10.2, 10, 9.4)), 7)
corpo = superficie("body", dist_corpo, (-15, 0, -14), (15, 36, 13), MALHA)
def avental(x, y, z): # a frente branca, mais larga na barriga
	lado = math.degrees(math.atan2(abs(x), z + .5))
	return "frente" if lado < 47 + 19 * passo(25, 13, y) else "costas"
def frente_corpo(x, y, z): return mistura(BRANCO, OURO, (y - 21) / 7)
manchas(corpo, avental, dict(costas=MARINHO, frente=frente_corpo))
# do quadril ao peito aos poucos, para o corpo dobrar sem vinco
def pesos_tronco(x, y, z):
	t = max(0, min(1, (y - 9) / 16)); return {"hips": 1 - t, "chest": t}
peso(corpo, pesos_tronco)

# ---------- cauda ----------
raiz = O("tail_1")
def dist_cauda(x, y, z):
	y, z = y - raiz[1], z - raiz[2]; y = y - .3 * z
	return ell(x, y, z + 1.5, (4.2 + .22 * z, 1.9, 6.2)) * .8
cauda = superficie("tail", dist_cauda, raiz + (-6, -6, -9), raiz + (6, 6, 6), .5)
cor(cauda, MARINHO); prende(cauda, "tail_1")

# ---------- nadadeiras: a direita é o espelho da esquerda ----------
def nadadeira(k, sx):
	ombro = O("flipper_1" + k); d = Vec(OSSOS["flipper_2" + k][1]) - Vec(ombro); comp = d.length; d.normalize()
	borda = Vec((0, .5, .86)); borda -= d * borda.dot(d); borda.normalize(); fora = borda.cross(d) * sx
	E = np.array([borda, d, fora]) # borda da frente, ponta, lado de fora
	def local(x, y, z): return tuple(E[i, 0] * (x - ombro[0]) + E[i, 1] * (y - ombro[1]) + E[i, 2] * (z - ombro[2]) for i in range(3))
	def dist(x, y, z):
		u, w, f = local(x, y, z); u = u + .012 * (w - 6) ** 2 - .6 # a borda faz uma curva para trás
		return ell(u, w - 6.6, f, (4.3, 10.2, 1.75)) * .8
	meio = ombro + np.array(d) * 6.6
	o = superficie("flipper" + k, dist, meio - (9, 11, 7), meio + (9, 11, 7), .6)
	def lados(x, y, z):
		u, w, f = map(float, local(x, y, z)); u += .012 * (w - 6) ** 2 - .6
		return "dentro" if f < 0 and (u / 3.2) ** 2 + ((w - 6.6) / 8.9) ** 2 < 1 else "fora"
	manchas(o, lados, dict(dentro=BRANCO, fora=MARINHO))
	def pesos(x, y, z):
		t = passo(comp / 2 - 3, comp / 2 + 3, float(local(x, y, z)[1])); return {"flipper_1" + k: 1 - t, "flipper_2" + k: t}
	peso(o, pesos)

# ---------- pernas curtas e pés de três dedos ----------
def pe(k, sx):
	perna, p = O("leg" + k), O("foot" + k)
	def dist(x, y, z):
		x, y, z = (x - p[0]) * sx - .4, y - p[1], z - p[2]
		s = ell(x, y + .7, z - 2.2, (3.7, 1.8, 4.6))
		for a in (-.42, 0, .42): # os dedos em leque
			q = np.array([math.sin(a), 0, math.cos(a)]); t = 8 - 3.5 * abs(a)
			s = nmin(s, capsula((q * 2.5 + (0, -.8, 0)), q * t + (0, -.95, 0), 1.5, 1.65)(x, y, z), .9)
		return s
	o = superficie("foot_mesh" + k, dist, p - (7, 4, 5), p + (7, 3, 12), .52); cor(o, LARANJA); prende(o, "foot" + k)
	o = superficie("leg_mesh" + k, capsula(perna + (0, .5, 0), p + (0, -.3, 0), 2.7, 2.2), p - (4, 4, 6), perna + (4, 5, 5), .55)
	manchas(o, lambda x, y, z: "penas" if y > 4.6 else "pele", dict(penas=MARINHO, pele=LARANJA)) # as penas só aparecem no deslize
	def pesos(x, y, z): # estica quando ele desliza
		t = passo(perna[1] + .5, p[1], y); return {"leg" + k: 1 - t, "foot" + k: t}
	peso(o, pesos)
for k, sx in ((".L", 1), (".R", -1)): nadadeira(k, sx); pe(k, sx)

# ---------- cabeça ----------
def dist_cab(x, y, z):
	return nmin(ell(x, y, z, CABECA), ell(np.abs(x) - 5.5, y + 4.8, z - 2, (7, 6.4, 8)), 5)
cab = superficie("head_mesh", na_cabeca(dist_cab), caixa(-16, -14, -14), caixa(16, 14, 14), MALHA)
def mascara(x, y, z): # u e w dão a volta na cabeça, para o desenho não esticar nos lados
	x, y, z = abs(x - H.x), y - H.y, z - H.z
	u, w = math.atan2(x, z) * 12.5, math.atan2(y, math.hypot(x, z)) * 12
	# coração: dois círculos em cima e a ponta larga embaixo
	if math.hypot((u - 5.5) / 6.4, (w - 1.5) / 7) < 1 or (w < 1.5 and u < 11.9 - .058 * (w - 1.5) ** 2): return "rosto"
	return "ouro" if math.hypot((u - 15.2 - .16 * (w + 6)) / 2.7, (w + 5.5) / 5.4) < 1 else "costas"
manchas(cab, mascara, dict(rosto=BRANCO, ouro=OURO, costas=MARINHO)); prende(cab, "head"); rosto_em(cab)

# ---------- topete: a base fica na cabeça e só as pontas balançam ----------
topo = np.array(H) + (0, 11, 0)
def dist_topete(x, y, z):
	s = 1e9 * np.ones_like(x)
	for a, l, r in ((-.62, 5, 1.25), (.05, 7.4, 1.45), (.68, 4.6, 1.2)):
		q = np.array([math.sin(a), math.cos(a), -.15]); m = topo + q * l * .55 + (0, 0, .5)
		s = nmin(s, nmin(capsula(topo, m, r, r * 1.05)(x, y, z), capsula(m, topo + q * l + (math.sin(a) * .8, 0, -1.2), r * 1.05, .5)(x, y, z), .8), .5)
	return s
topete = superficie("tuft", dist_topete, topo + (-7, -3, -4), topo + (7, 10, 4), .4); cor(topete, MARINHO)
def pesos_topete(x, y, z):
	t = .3 * passo(topo[1] + 1.5, topo[1] + 7, y); return {"head": 1 - t, "hat": t}
peso(topete, pesos_topete)

# ---------- bico: a metade de baixo vai no osso jaw ----------
def cima(x, y, z):
	return np.maximum(ell(x, y - BICO + .25 + .035 * np.maximum(z - 11, 0) ** 2, z - 11.5, (3.3, 2.2, 5)), -(y - BICO + .9 + .035 * np.maximum(z - 11, 0) ** 2)) * .9
def baixo(x, y, z):
	return ell(x, y - BICO + .95, z - 11, (2.75, 1.35, 4.3))
o = superficie("beak", na_cabeca(cima), caixa(-5, -8, 5), caixa(5, 2, 18), .42); cor(o, LARANJA); prende(o, "head")
o = superficie("beak_lower", na_cabeca(baixo), caixa(-5, -8, 5), caixa(5, 2, 18), .45); cor(o, LARANJA_ESCURO); prende(o, "jaw")
# dentro da boca: o fundo no rosto e a língua em cima da metade de baixo
fundo = adesivo([(0, BICO - 2, 3.3, 3)], .15, 32, 7); cor(fundo, BOCA); prende(fundo, "head")
lingua = superficie("x", na_cabeca(lambda x, y, z: ell(x, y - BICO + .1, z - 11.8, (1.7, .75, 2.5))), caixa(-3, -6, 7), caixa(3, 0, 16), .42)
cor(lingua, LINGUA); prende(lingua, "jaw")
bpy.ops.object.select_all(action="DESELECT"); fundo.select_set(True); lingua.select_set(True); ativo.active = fundo
bpy.ops.object.join(); fundo.name = fundo.data.name = "mouth_open"

# ---------- rosto ----------
def olho(x, y, z):
	s = 1 if x > H.x else -1; x, y = x - H.x - s * OX, y - H.y - OY
	if math.hypot(x / OLHO[0], y / OLHO[1]) > 1: return None
	if math.hypot(x - .75, y - 1.35) < 1.1 or math.hypot(x + .95, y + 1.35) < .55: return "brilho"
	return "reflexo" if math.hypot(x / (OLHO[0] - .6), (y + .2) / (OLHO[1] - .6)) < 1 and y < -.5 - .12 * x * x else "preto"
def azul(x, y, z): return mistura(PRETO, REFLEXO, (H.y + OY - y) / 3.2)
o = adesivo([(s * OX, OY, OLHO[0] + .2, OLHO[1] + .2) for s in (1, -1)], .12, 40, 12)
manchas(o, olho, dict(preto=PRETO, reflexo=azul, brilho=BRILHO)); nomeia(o, "eyes_open")
arco = [(s * OX + 2.7 * math.cos(a), OY - 1 + 2.3 * math.sin(a)) for s in (1, -1) for a in [math.pi * i / 24 for i in range(25)]]
peca("eyes_closed", [(traco(arco, .6, .1), PRETO)])
esp = [(s * OX + s * (.3 + .042 * i) * math.cos(i * .2), OY + (.3 + .042 * i) * math.sin(i * .2)) for s in (1, -1) for i in range(76)]
peca("eyes_dizzy", [(traco(esp, .45, .15), PRETO)])
o = adesivo([(s * 8.7, -4.3, 1.7, 1.15) for s in (1, -1)], .1, 28, 6); cor(o, ROSADO); nomeia(o, "blush")

# a cor das estrelas, do clique e da rodinha vem do material "accent"; esta
# bolinha dentro da cabeça só serve para levá-lo no arquivo
o = malha("accent", [(tuple(H), (.5, .5, .5))], 0, 0); o.data.materials.append(material("accent", OURO)); prende(o, "head")

salva("../personagens/pinguim/pinguim")
