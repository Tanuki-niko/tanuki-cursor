# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# Raposinha feita no Blender: um bicho novo no mesmo esqueleto do tanuki e do gatinho.
# Gera o .blend e o .glb em personagens/raposinha:
#   blender -b -P modelos/raposinha.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import * # já traz o esqueleto BICHO

# ---------- cores ----------
LARANJA, BRANCO, MEIA = (.965, .545, .200), (1, .965, .910), (.270, .165, .150)
CORES = dict(laranja=LARANJA, branco=BRANCO, meia=MEIA, orelha=(.985, .835, .720))
AMBAR, MEL, PRETO, BRILHO = (.850, .460, .100), (.975, .690, .220), (.130, .070, .065), (1, 1, 1)
LINGUA, BLUSH = (.900, .400, .380), (.985, .610, .480)
DESTAQUE = (1, .690, .260) # estrelas e clique

# ---------- medidas ----------
TRONCO = 12.6, 11.8                  # raio no quadril e no peito
PATA = 5.3, 4.3, 4.2                 # raio em cima, no joelho e no pé
MEIA_ALTURA = 9.5                    # até onde vão as meias
CABECA = 15.2, 12.2, 12              # metade da largura, da altura e da profundidade
OLHO, OLHO_RAIO = (6.3, .6), (3.3, 3.9)
RABO = [((0, 19, -17), 4), ((0, 20.8, -24), 7.8), ((0, 23.6, -31), 10.8), ((0, 27, -37.5), 10.6), ((0, 31, -42.5), 7), ((0, 36.5, -46.5), 1)] # (lugar, raio)
PONTA_BRANCA = .60                   # onde começa a ponta, de 0 (raiz) a 1

dente = lambda a: abs(a - math.floor(a) - .5) * 2 # zigue-zague de 0 a 1
def rampa(a, b, x): x = max(0, min(1, (x - a) / (b - a))); return x * x * (3 - 2 * x)

# ---------- tronco ----------
def dist_tronco(x, y, z):
	d = capsula((0, 17.5, -10.5), (0, 18.2, 7.5), *TRONCO)(x, y, z)
	d = nmin(d, capsula((0, 21, 10), (0, 26, 14.5), 9.5, 8)(x, y, z), 5) # pescoço
	ax = np.abs(x) # tufo do peito
	d = nmin(d, capsula((0, 20, 13), (0, 11.5, 19.5), 6.5, 1)(x, y, z), 4)
	return nmin(d, capsula((5, 20, 12), (5.6, 13, 17.6), 5.5, 1)(ax, y, z), 3)
corpo = superficie("body", dist_tronco, (-15, 2, -26), (15, 38, 26), 1.05)
def mancha_corpo(x, y, z):
	ax = abs(x)
	if z > 8 and z > 12 + (y - 22) * .9: return "branco" if ax < 7.6 + 1.6 * dente(y * .19 + .3) - .5 * max(0, y - 22) else "laranja"
	return "branco" if y < 10.2 + 9 * rampa(4, 8, z) * (ax < 8) - 1.2 * dente(z * .17) else "laranja"
def em_pe(z): # posição ao longo do corpo depois que ela levanta e encolhe
	al = z + 11
	return al if al < 0 else al * 11 / 20 if al < 20 else al - 9
def mancha_em_pe(x, y, z): # barriga redonda, que sobe até o tufo do peito
	al = em_pe(z)
	if z > 8: return mancha_corpo(x, y, z)
	return "branco" if y < 15 and math.hypot(x / (9.2 + .8 * dente(al * .3)), (al - 5) / 12.5) < 1 else "laranja"
def barriga(x, y, z): # quanto cada ponto da pança estufa
	return .8 * rampa(16, 9, y) * rampa(1, .3, math.hypot(x / 12, (em_pe(z) - 4) / 13))
manchas(corpo, mancha_corpo, CORES, mancha_em_pe); pesos_corpo(corpo, barriga)
g = corpo.vertex_groups; cabeca_ = g.new(name="head") # o alto do pescoço acompanha a cabeça
for vt in corpo.data.vertices:
	x, y, z = P(vt.co); w = .75 * rampa(23, 32, y + .35 * (z - 14)) * rampa(4, 9, z)
	if w:
		for e in vt.groups: e.weight *= 1 - w
		cabeca_.add([vt.index], w, "REPLACE")

# ---------- patas ----------
def mancha_pata(x, y, z): return "meia" if y < MEIA_ALTURA + 1.5 * dente(math.atan2(z - (10.5 if z > 0 else -10.5), abs(x) - 7.8) * 7 / math.tau) else "laranja"
for k in ("front_{}.L", "front_{}.R", "back_{}.L", "back_{}.R"):
	ossos = [k.format(p) for p in ("leg", "shin", "foot")]; (a, b), (_, c), (_, d) = (OSSOS[n] for n in ossos)
	coxa = PATA[0] + (1 if k[0] == "b" else 0)
	def dist_pata(x, y, z, a=a, b=b, c=c, d=d, coxa=coxa):
		r = nmin(capsula(a, b, coxa, PATA[1])(x, y, z), capsula(b, c, PATA[1], PATA[1] - .2)(x, y, z), 3)
		return nmin(r, capsula(c, d, PATA[2], PATA[2])(x, y, z), 2)
	lo, hi = np.min([a, b, c, d], 0) - 7, np.max([a, b, c, d], 0) + 7
	o = superficie(k.format("paw"), dist_pata, lo, hi, 1)
	manchas(o, mancha_pata, CORES); pesos_perto(o, ossos)

# ---------- rabão ----------
trechos = [(np.array(a, float), np.array(b, float), ra, rb) for (a, ra), (b, rb) in zip(RABO, RABO[1:])]
def dist_rabo(x, y, z):
	d = 1e9 * np.ones_like(x)
	for t in trechos: d = nmin(d, capsula(*t)(x, y, z), 4)
	return d
rabo = superficie("tail", dist_rabo, (-13, 10, -50), (13, 43, -10), 1)
raiz, eixo = np.array(RABO[0][0], float), np.subtract(RABO[-1][0], RABO[0][0]); comprido = np.linalg.norm(eixo); eixo = eixo / comprido
def no_rabo(x, y, z):
	"""quanto do rabo já passou, de 0 a 1, e o ângulo em volta dele"""
	p = np.array((x, y, z)) - raiz; t = p @ eixo; q = p - eixo * t
	return t / comprido, math.atan2(q[0], q @ np.cross(eixo, (1, 0, 0)))
def mancha_rabo(x, y, z):
	t, an = no_rabo(x, y, z)
	return "branco" if t > PONTA_BRANCA + .13 * dente(an * 8 / math.tau) else "laranja"
def pesos_rabo(x, y, z):
	# a ponta segue o terceiro osso, e não o quarto: assim, dormindo, o rabo
	# abraça o corpo em vez de entrar nele
	k = max(0, min(no_rabo(x, y, z)[0] * 2.9, 1.6)); i = min(int(k), 1); t = rampa(0, 1, k - i)
	return {f"tail_{i + 1}": 1 - t, f"tail_{i + 2}": t}
manchas(rabo, mancha_rabo, CORES); peso(rabo, pesos_rabo)

# ---------- cabeça ----------
O_BASE, O_PONTA, O_GIRO = (7.9, 6.5), 15.2, .3 # orelha: onde nasce, altura e inclinação
def na_orelha(ax, y, z):
	u, w = ax - O_BASE[0], y - O_BASE[1]; c, s = math.cos(O_GIRO), math.sin(O_GIRO)
	return c * u - s * w, s * u + c * w, z + 1.5
def dist_orelha(ax, y, z):
	u, w, q = na_orelha(ax, y, z)
	d = capsula((0, 0, 0), (0, O_PONTA - 1.3, 0), 6.6, 1.8)(u, w, q * 1.5) * .75
	oco = capsula((0, 1, 3.4), (0, O_PONTA - 5, 2.6), 5, 1.2)(u, w, q * 1.2)
	return -nmin(-d, oco, 1.2)
def dist_cabeca(x, y, z):
	ax, y, z = np.abs(x - H.x), y - H.y, z - H.z
	d = ell(ax, y, z, CABECA)
	d = nmin(d, capsula((9, -4.4, 1.5), (17.4, -7, -.5), 6.8, 1.2)(ax, y, z), 3.5) # bochecha pontuda
	d = nmin(d, capsula((0, -4.6, 8.5), (0, -4.7, 15), 4.7, 2.5)(ax, y, z), 3)   # focinho
	return nmin(d, dist_orelha(ax, y, z), 2)
cab = superficie("head_mesh", dist_cabeca, h(-22, -15, -15), h(22, 26, 21), .85)
MASCARA = [(0, -5), (1.2, -4.6), (3.3, 1.2), (4.6, -1), (7, -3), (10, -2.4), (13.5, .2), (30, .2)] # até onde o branco sobe, do meio para o lado
def mancha_cabeca(x, y, z):
	x, y, z = abs(x - H.x), y - H.y, z - H.z
	u, w, q = na_orelha(x, y, z)
	if w > 4 and dist_orelha(np.float64(x), y, z) < .5:
		if q > -.4 and abs(u) < 5 * (1 - w / (O_PONTA - .8)) + .3: return "orelha"
		if q < -.6 or w > O_PONTA - 2: return "meia"
		return "laranja"
	topo = np.interp(x, *zip(*MASCARA))
	return "branco" if y < topo and z > -3.5 - 1.5 * dente(y * .22) else "laranja"
manchas(cab, mancha_cabeca, CORES); prende(cab, "head"); rosto_em(cab)

# ---------- rosto ----------
OX, OY = OLHO
def amendoa(escala, sobe, dx=0, dy=0, puxa=1.0):
	"""olho colado no rosto, com o canto de fora puxado para cima"""
	N, A, v, f = 32, 6, [], []
	for s in (1, -1):
		b = len(v)
		for a in range(A + 1):
			for i in range(N):
				t = math.tau * i / N; c, q = math.cos(t), math.sin(t)
				x = OLHO_RAIO[0] * c * escala * a / A; y = OLHO_RAIO[1] * q * escala * a / A
				y += puxa * (.22 * x + .55 * max(0, c) ** 6 * a / A * escala); x += puxa * .8 * max(0, c) ** 6 * a / A * escala
				px, py = s * (OX + x) + dx, OY + y + dy; v.append(B(*h(px, py, frente(px, py) + sobe)))
		for a in range(A):
			for i in range(N):
				q = (b + a * N + i, b + a * N + N + i, b + a * N + N + (i + 1) % N, b + a * N + (i + 1) % N)
				f.append(q if s > 0 else q[::-1])
	return objeto("x", v, f)
peca("nose", [([((0, -3.5, 17), (2.2, 1.6, 1.5))], PRETO)])
peca("cheeks", [(adesivo([(s * 10.6, -4.6, 1.9, 1.2) for s in (1, -1)], .1), BLUSH)])
peca("eyes_open", [
	(amendoa(1.13, .1), PRETO),
	(amendoa(.92, .2, puxa=.6), AMBAR),
	(adesivo([(s * OX, OY - 1.5, 2.1, 1.7) for s in (1, -1)], .28), MEL),
	(adesivo([(s * OX, OY + .3, 1.75, 2.35) for s in (1, -1)], .36), PRETO),
	(adesivo([(s * OX + .9, OY + 1.6, 1.05, 1.1) for s in (1, -1)] + [(s * OX - 1, OY - 1.5, .5, .5) for s in (1, -1)], .48), BRILHO)])
arco = [(s * OX + 2.9 * math.cos(a), OY - 1.3 + 2.5 * math.sin(a)) for s in (1, -1) for a in [math.pi * i / 15 for i in range(16)]]
peca("eyes_closed", [(traco(arco, .6, .1), PRETO)])
esp = [(s * OX + s * (.3 + .054 * i) * math.cos(i * .24), OY + (.3 + .054 * i) * math.sin(i * .24)) for s in (1, -1) for i in range(62)]
onda = [(x / 4, -8.6 + .6 * math.sin(x / 4 * 2.6)) for x in range(-10, 11)]
peca("eyes_dizzy", [(adesivo([(s * OX, OY, 4.2, 4.2) for s in (1, -1)]), BRANCO), (traco(esp, .45, .3) + traco(onda, .4, .1), PRETO)])
sorriso = [(s * (1.3 - 1.3 * math.cos(a)), -6.3 - 1 * math.sin(a)) for s in (1, -1) for a in [math.pi * i / 14 for i in range(0, 14)]]
peca("mouth_closed", [(traco(sorriso, .36, .15), PRETO)])
peca("mouth_open", [(adesivo([(0, -7.6, 2.3, 1.9)], .15), PRETO), (adesivo([(0, -8.1, 1.6, 1.2)], .3), LINGUA)])

# ---------- cor das estrelas: uma bolinha escondida dentro da cabeça ----------
o = malha("accent_color", [(h(0, 0, 0), (.5, .5, .5))], 0, 0); o.data.materials.append(material("accent", DESTAQUE)); prende(o, "head")

salva("../personagens/raposinha/raposinha")
