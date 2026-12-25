# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# A Hanako no Blender, com as medidas e as cores da versão em GLSL. É o exemplo de
# personagem que anda em pé. Gera o .blend e o .glb em personagens/hanako-blender:
#   blender -b -P modelos/hanako.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import *
esqueleto(GENTE)

ROSA, VESTIDO, PELE, TINTA = (.965, .800, .863), (.525, .416, .592), (1, .902, .867), (.125, .110, .149)
PAPEL, PRETO, VIOLETA, ROSINHA, VINHO = (.980, .965, .990), (.063, .047, .078), (.478, .180, .878), (.988, .706, .949), (.420, .090, .570)
BRANCO = (1, 1, 1)
O = lambda n: np.array(OSSOS[n][0])
escala = lambda c, k: tuple(x * k for x in c)
passo = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(max(0, min(1, (x - a) / (b - a))))
fr = lambda x: x - math.floor(x)

# ---------- formas, para o numpy ----------
fina = superficie
superficie = lambda nome, dist, a, b, passo: fina(nome, dist, a, b, passo * 1.35)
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
def tronco(x, y, z, y0, y1, r0, r1): # cone cortado, em pé
	h = (y1 - y0) / 2; qx, qy = np.hypot(x, z), y - (y0 + y1) / 2
	cx, cy = qx - np.minimum(qx, np.where(qy < 0, r0, r1)), np.abs(qy) - h
	t = np.clip(((r1 - qx) * (r1 - r0) + (h - qy) * 2 * h) / ((r1 - r0) ** 2 + 4 * h * h), 0, 1)
	dx, dy = qx - r1 + (r1 - r0) * t, qy - h + 2 * h * t
	return np.where((dx < 0) & (cy < 0), -1, 1) * np.sqrt(np.minimum(cx * cx + cy * cy, dx * dx + dy * dy))
def peso(o, f):
	"""f(x, y, z) devolve {osso: peso}"""
	for vt in o.data.vertices:
		for n, w in f(*P(vt.co)).items():
			if w > .001: (o.vertex_groups.get(n) or o.vertex_groups.new(name=n)).add([vt.index], w, "REPLACE")
	na_armacao(o)
def cor(o, c): pinta(o, lambda *p: c)
def espelha(nome): return nome.replace(".L", ".R")

# ---------- casaco, vestido e saia ----------
quadril, peito = O("hips"), O("chest"); L = peito[1] - quadril[1]
estica = lambda x, y, z: (lambda t: {"hips": 1 - t, "chest": t})(max(0, min(1, (y - quadril[1]) / L)))
casaco = superficie("coat", lambda x, y, z: tronco(x, y - quadril[1], z, -3.6, L + .5, 8.2, 4.6) - .5, (-10, 13, -10), (10, 31, 10), .62)
def pano(x, y, z):
	y -= quadril[1]; w = 1.5 + .22 * (L - y)
	if z < 0 or x < -w - .6 or x > w + 1: return "casaco"
	if x > w - .5: return "barra"
	return "cinto" if abs(y - 1) < .9 else "vestido"
manchas(casaco, pano, dict(casaco=ROSA, barra=escala(ROSA, .95), cinto=escala(VINHO, .9), vestido=VESTIDO)); peso(casaco, estica)
def botao(y):
	x = 1.75 + .22 * (L - y); r = 8.7 - 3.6 * (y + 3.6) / (L + 4.1); return (x, y + quadril[1], math.sqrt(r * r - x * x)), (.62, .62, .4)
o = malha("buttons", [botao(y) for y in (-2.5, .5, 3.5, 6.5)], 0, 0); cor(o, PRETO); peso(o, estica)
def dist_saia(x, y, z):
	y = y - quadril[1]; a = tronco(x, y, z, -6, 1, 9.4, 6) - .4
	return (a - .28 * np.sin(np.arctan2(x, z) * 18) * np.clip(-y * .2, 0, 1)) * .85 # pregas
saia = superficie("skirt", dist_saia, (-11, 10.5, -11), (11, 21, 11), .55); cor(saia, escala(VESTIDO, .92)); prende(saia, "hips")
def dist_gola(x, y, z):
	y = y - peito[1] - 1.2; z = z + .8
	return nmin(np.hypot(np.hypot(x, z) - 4.6, y) - 1.9, ell(x, y + 1.6, z + 4.4, (5, 3.4, 2.8)), 1.5)
gola = superficie("hood", dist_gola, (-8, 22, -10), (8, 33, 8), .6); cor(gola, PAPEL); prende(gola, "chest")

# ---------- braços e mãos: a direita é o espelho da esquerda ----------
def bracos(k, sx):
	ombro, mao = O("arm" + k), O("hand" + k); d = mao - ombro; d /= np.linalg.norm(d)
	c = np.array([sx * .45, .5, .8]); c /= np.linalg.norm(c); c -= d * (d @ c); c /= np.linalg.norm(c)
	lado = np.cross(d, c) * -sx; F = np.stack([lado, d, c]) # polegar, dedos, costas
	na_mao = lambda x, y, z: tuple(F[i, 0] * (x - mao[0]) + F[i, 1] * (y - mao[1]) + F[i, 2] * (z - mao[2]) for i in range(3))
	fora = lambda *q: mao + F.T @ np.array(q, float)
	def faz(nome, dist, centro, r, res, *resto):
		return superficie(nome + k, dist, centro - r, centro + r, res)
	manga = capsula(ombro, mao - d * 6, 2.7, 4.6); meio = (ombro + mao - d * 6) / 2
	o = faz("sleeve", manga, meio, 10.5, .62); cor(o, ROSA)
	comp = np.linalg.norm(mao - ombro)
	def pm(x, y, z):
		t = passo(.05, .65, float((np.array([x, y, z]) - ombro) @ d) / comp); return {"arm" + k: 1 - t, "forearm" + k: t}
	peso(o, pm)
	o = faz("cuff", capsula(mao - d * 5, mao - d * 4.4, 4.7, 4.7), mao - d * 4.7, 5.8, .62); cor(o, PAPEL); prende(o, "forearm" + k)
	o = faz("wrist", capsula(mao - d * 4, mao - d, 3.3, 3.5), mao - d * 2.5, 6, .7); cor(o, TINTA)
	peso(o, lambda x, y, z: (lambda t: {"forearm" + k: 1 - t, "hand" + k: t})(passo(-3.5, 1, na_mao(x, y, z)[1])))
	# palma, com um cristal nas costas entre dois riscos
	def dp(x, y, z):
		x, y, z = na_mao(x, y, z); return ell(x, y - .4, z, (5.4, 5, 3.9))
	o = faz("palm", dp, mao, 6.2, .5)
	def palma(x, y, z):
		x, y, z = na_mao(x, y, z); ax, y = abs(x), y + .6
		if z < 1: return "luva"
		if ax / 1.7 + abs(y) / 2.3 < 1: return "cristal"
		return "risco" if abs(ax + abs(y) * .55 - 3.2) < .42 else "luva"
	manchas(o, palma, dict(luva=TINTA, risco=ROSINHA, cristal=lambda x, y, z: mistura((.85, .30, .80), (1, .80, .98), .5 + (na_mao(x, y, z)[1] + .6) * .3)))
	prende(o, "hand" + k)
	# dedos abertos em leque
	a1 = -.05; a2 = a1 - .42; d1, d2 = (math.cos(a1), math.sin(a1)), (math.cos(a2), math.sin(a2))
	for i in range(4):
		u = i - 1.5; s = u * .16; c1, l2 = math.cos(s), 3.4 - .3 * u * u
		def no_dedo(x, y, z, u=u, s=s, c1=c1):
			x, y, z = na_mao(x, y, z); x, y = x - u * 2.8, y - 3.7 + .4 * u * u
			return c1 * x - s * y, s * x + c1 * y, z - .6
		def partes(x, y, z, u=u, l2=l2, no_dedo=no_dedo):
			x, y, z = no_dedo(x, y, z)
			a = np.clip(y * d1[0] + z * d1[1], 0, 4); ky, kz = y - 4 * d1[0], z - 4 * d1[1]; b = np.clip(ky * d2[0] + kz * d2[1], 0, l2)
			r1 = np.sqrt(x * x + (y - d1[0] * a) ** 2 + (z - d1[1] * a) ** 2) - 1.6 - .125 * a
			r2 = np.sqrt(x * x + (ky - d2[0] * b) ** 2 + (kz - d2[1] * b) ** 2) - 2.1 - .1 * b / l2
			return r1, r2, a, b, x, np.where(r1 < r2, z * d1[0] - y * d1[1], kz * d2[0] - ky * d2[1])
		o = faz(f"finger{i + 1}", lambda x, y, z: np.minimum(*partes(x, y, z)[:2]), fora(u * 3.4, 7.5, 0), 7.5, .6)
		def onde(x, y, z, partes=partes, l2=l2):
			r1, r2, a, b, x, w = map(float, partes(x, y, z)); return x, w, (a if r1 < r2 else 4 + b) / (4 + l2)
		def risco(x, y, z, onde=onde):
			x, w, t = onde(x, y, z); return "risco" if -.2 < w < 1.35 and x > 1.2 and abs(t - .54) > .1 else "dedo"
		def degrade(x, y, z, onde=onde):
			x, w, t = onde(x, y, z); c = mistura(VIOLETA, ROSINHA, t / .7)
			c = tuple(p + (q * .8 - p) * .75 * passo(1.2, 2, abs(x)) for p, q in zip(c, VIOLETA))
			return tuple(p + (q - p) * .35 * (1 - passo(0, .05, abs(t - .54))) for p, q in zip(c, VIOLETA))
		manchas(o, risco, dict(risco=TINTA, dedo=degrade))
		def pd(x, y, z, no_dedo=no_dedo):
			_, y, _ = no_dedo(x, y, z); t = passo(2.8, 5.2, float(y)); return {"fingers_1" + k: 1 - t, "fingers_2" + k: t}
		peso(o, pd)
	td = np.array([.85, .55, -.25]); td /= np.linalg.norm(td); tb = np.array([3.9, -.8, -.6]); pa, pb = fora(*tb), fora(*(tb + td * 5.4))
	o = faz("thumb_mesh", capsula(pa, pb, 1.9, 2.22), (pa + pb) / 2, 5.6, .6)
	def dg(x, y, z):
		t = max(0, min(1, float((np.array([x, y, z]) - pa) @ (pb - pa)) / 5.4 ** 2)); return mistura(VIOLETA, ROSINHA, t / .7)
	pinta(o, dg); prende(o, "thumb" + k)

# ---------- pernas ----------
def pernas(k, sx):
	coxa, joelho, pe = O("leg" + k), O("shin" + k), O("foot" + k); sn = (pe - joelho) / np.linalg.norm(pe - joelho); ponta = pe + np.array([0, -.3, 3])
	o = superficie("thigh" + k, capsula(coxa, joelho, 2.7, 2.6), joelho - 4, np.maximum(coxa, joelho) + 4, .7); cor(o, PELE)
	peso(o, lambda x, y, z: (lambda t: {"leg" + k: 1 - t, "shin" + k: t})(passo(coxa[1] - 1, joelho[1], y)))
	bota = lambda x, y, z: nmin(capsula(joelho + sn * 3.2, pe, 3.4, 3.3)(x, y, z), capsula(pe, ponta, 3.4, 3.3)(x, y, z), 1.5)
	o = superficie("boot" + k, bota, pe - 4.5, pe + np.array([4.5, 8, 8]), .55)
	def pinta_bota(x, y, z): # a sola aparece quando ela senta
		return "sola" if (np.array([x, y, z]) - pe - np.array([0, 0, min(3, max(0, z - pe[2]))])) @ np.array([0, -1, -.1]) > 2.3 else "bota"
	manchas(o, pinta_bota, dict(sola=(.945, .545, .620), bota=TINTA))
	peso(o, lambda x, y, z: (lambda t: {"shin" + k: 1 - t, "foot" + k: t})(passo(pe[1] + 3.5, pe[1] + .5, y) if y < pe[1] + 3.5 else 0))
	toe = np.array([0, -.3, 3]); w = toe - sn * (toe @ sn); pom = pe - sn * 2.2 + w / np.linalg.norm(w) * 3.7
	o = superficie("pompom" + k, capsula(pom, pom + .01, 1.8, 1.8), pom - 2.6, pom + 2.6, .5); cor(o, PAPEL); prende(o, "foot" + k)
for k, sx in ((".L", 1), (".R", -1)): bracos(k, sx); pernas(k, sx)

# ---------- rabo de lobo, preto com a ponta branca ----------
raio = [2.6, 5.2, 6.6, 4.6, .5]; seg = [tuple(map(np.array, OSSOS[f"tail_{i}"])) for i in range(1, 5)]
def dist_rabo(x, y, z):
	d = 1e9 * np.ones_like(x)
	for i, (a, b) in enumerate(seg): d = nmin(d, capsula(a, b, raio[i], raio[i + 1])(x, y, z), 3)
	return d
rabo = superficie("tail", dist_rabo, (-9, 13, -26), (16, 47, 0), .62)
def mecha(x, y, z):
	p = np.array([x, y, z]); m = None
	for i, (a, b) in enumerate(seg):
		t = max(0, min(1, (p - a) @ (b - a) / ((b - a) @ (b - a)))); e = np.linalg.norm(p - a - (b - a) * t) - raio[i] - (raio[i + 1] - raio[i]) * t
		if m is None or e < m[0]: m = (e, i, t, a, b)
	_, i, t, a, b = m; u = i + t; eixo = (b - a) / np.linalg.norm(b - a); q = p - a - (b - a) * t
	sd = np.cross(eixo, (.1, 1, .2)); sd /= np.linalg.norm(sd); an = math.atan2(q @ sd, q @ np.cross(eixo, sd)) * 1.75; z = abs(fr(an) - .5)
	if u < 2 + z * 1.1: return "raiz" if u < .55 + z * .8 else "preto"
	n = math.floor(an)
	if abs(u - 2.55 - .8 * fr(n * .37 + .2)) / .36 + z / .3 < 1: return f"risco{n % 3}"
	return "branco"
manchas(rabo, mecha, dict(raiz=mistura(VINHO, VIOLETA, .28), preto=TINTA, branco=(.945, .925, .975), risco0=(.36, .33, .66), risco1=(.80, .52, .86), risco2=(.62, .80, .97)))
pesos_perto(rabo, ["tail_1", "tail_2", "tail_3", "tail_4"])

# ---------- cabeça ----------
def na_cabeca(f): return lambda x, y, z: f(x - H.x, y - H.y, z - H.z)
def d_rosto(x, y, z): return nmin(ell(x, y + .6, z - .4, (12.8, 11.6, 11.8)), ell(np.abs(x) - 5.5, y + 5.6, z - 4.6, (5.4, 4.6, 5.4)), 4)
def franja(x): return 6.9 - 9.6 * max(0, 1 - abs(x + .6) / 3) - 5 * passo(6.5, 11, abs(x)) # uma mecha no meio e duas dos lados
def d_cabelo(x, y, z):
	ax = np.abs(x); r = ell(x, y - 1.6, z + .9, (14.4, 13.4, 13.9))
	r = nmin(r, ell(ax - 9.6, y + 6, z + 1.5, (4.8, 8, 7.2)), 3); r = nmin(r, ell(x, y + 5, z + 5.5, (12.4, 8.6, 8)), 3)
	t = np.clip((ax - 6.5) / 4.5, 0, 1); f = 6.9 - 9.6 * np.maximum(0, 1 - np.abs(x + .6) / 3) - 5 * t * t * (3 - 2 * t)
	return np.maximum(r, np.minimum(np.minimum(z - 1.5, (f - y) / 3.2), 11.7 - ax + .12 * y))
caixa = lambda *r: tuple(H[i] + r[i] for i in range(3))
cab = superficie("face", na_cabeca(d_rosto), caixa(-14, -13.5, -13), caixa(14, 12.5, 13.5), .62); cor(cab, PELE); prende(cab, "head"); rosto_em(cab)
cabelo = superficie("hair", na_cabeca(d_cabelo), caixa(-16, -16, -16), caixa(16, 16.5, 14.5), .5)
tira(cabelo, na_cabeca(lambda x, y, z: d_rosto(x, y, z) < -.8))
def fio(x, y, z):
	x, y, z = x - H.x, y - H.y, z - H.z
	return "ponta" if y < -8.6 + 2.4 * abs(fr(x * .28) - .5) or (z > 6 and y < franja(x) + 1.1) else "cabelo"
def brilho(x, y, z):
	x, y, z = x - H.x, y - H.y, z - H.z; g = y - 8.4 + .03 * x * x + 1.3 * abs(fr(x * .28) - .5)
	c = mistura(TINTA, (.30, .28, .34), (y - 6) / 7); k = .9 * passo(-5, 2, z) * math.exp(-g * g * (.16 if g > 0 else .5))
	return tuple(p + (q - p) * k for p, q in zip(c, (.74, .62, .97)))
manchas(cabelo, fio, dict(ponta=VINHO, cabelo=brilho)); prende(cabelo, "head")
def orelha(sx):
	def q(x, y, z):
		x, y, z = sx * x - 8.2, y - 14.5, z + 1; x, y = .9689 * x - .2474 * y, .2474 * x + .9689 * y
		return x * (1 + .055 * (y + 7)), y, z
	o = superficie("ear.L" if sx > 0 else "ear.R", na_cabeca(lambda *p: ell(*q(*p), (4.7, 8.6, 2.6)) * .8), caixa(*((2, 5, -4.5) if sx > 0 else (-17, 5, -4.5))), caixa(*((17, 25, 2.5) if sx > 0 else (-2, 25, 2.5))), .5)
	tira(o, na_cabeca(lambda *p: d_cabelo(*p) < -.7))
	def dentro(x, y, z):
		x, y, z = q(x - H.x, y - H.y, z - H.z)
		if z < 0 or math.hypot(x / 3, (y + .6) / 6.3) > 1: return "fora"
		return "pelo" if y < -1.6 + 6 * abs(fr(x * .5) - .5) else "dentro"
	manchas(o, dentro, dict(fora=TINTA, pelo=PAPEL, dentro=lambda x, y, z: mistura((.25, .25, .42), (.46, .45, .66), q(x - H.x, y - H.y, z - H.z)[1] * .14)))
	prende(o, "head")
orelha(1); orelha(-1)
topo = O("hat")
def antena(x, y, z): # sobe do topo da cabeça e se enrola
	x, y, z = x - topo[0], y - topo[1], z - topo[2]; qx, qy = (x - 1.8) / 1.15, (y - 7.8) / 1.2
	w = np.clip(np.arctan2(qx, qy) + .05, -2.2, 1.3)
	r = np.sqrt((qx - 5 * np.sin(w - .05)) ** 2 + (qy - 5 * np.cos(w - .05)) ** 2 + z * z) - 1.5 + 1.2 * ((w + 2.2) / 3.5) ** 2
	t = np.clip((x * -2.7 + y * 4.3) / 25.8, 0, 1)
	return np.minimum(r, np.sqrt((x + 2.7 * t) ** 2 + (y - 4.3 * t) ** 2 + z * z) - 1.4) * .85
o = superficie("antenna", antena, topo + (-7, -2, -2.5), topo + (9.5, 16, 2.5), .4); cor(o, TINTA); prende(o, "hat")

# ---------- rosto ----------
X, Y = 5.7, -2
def olhos(nome, magia):
	def qual(x, y, z):
		s = 1 if x > H.x else -1; sx, y = (x - H.x) - s * X, y - H.y - Y; ox, r = s * sx, math.hypot(sx / 3.7, y / 4.5)
		if r > 1: return "cilio" if math.hypot((ox - 4) / 1.1, (y - .6) / .45) < 1 else None
		if r > .84 and y > -.6: return "cilio"
		if magia:
			if math.sqrt(abs(sx + .3 * s) / 1.9) + math.sqrt(abs(y + .1) / 2.7) < 1: return "brilho"
		elif math.hypot(sx - 1.05, y - 1.35) < 1.05: return "brilho"
		elif math.hypot((sx + .7) / .65, y + 1.2) < 1: return "reflexo"
		return "iris" if math.hypot((ox + .3) / 2.5, (y + .1) / 3.4) < 1 else "branco"
	o = adesivo([(s * (X + .7), Y, 4.8, 4.8) for s in (1, -1)], .12, 36, 16)
	alt = lambda y: y - H.y - Y
	manchas(o, qual, dict(cilio=PRETO, brilho=BRANCO, reflexo=(.93, .87, 1), iris=lambda x, y, z: mistura((.76, .10, .96), (.17, .10, .52), (alt(y) + 2.4) / 4.4),
		branco=lambda x, y, z: mistura(BRANCO, (.80, .77, .95), (alt(y) + .5) / 3)))
	o.name = o.data.name = nome; prende(o, "head")
olhos("eyes_open", False); olhos("eyes_magic", True)
arco = [(s * X + 3 * math.cos(a), Y + 1.2 + 3 * math.sin(a)) for s in (1, -1) for a in [-math.pi * i / 16 for i in range(17)]]
peca("eyes_closed", [(traco(arco, .6, .1), PRETO)])
esp = [(s * X + s * .055 * i * math.cos(i * .16), Y + .055 * i * math.sin(i * .16)) for s in (1, -1) for i in range(4, 62)]
onda = [(x / 4, -8 + .6 * math.sin(x / 4 * 2.4)) for x in range(-12, 13)]
peca("eyes_dizzy", [(adesivo([(s * X, Y, 4, 4) for s in (1, -1)]), PAPEL), (traco(esp, .5, .3), escala(VIOLETA, .8)), (traco(onda, .45, .1), TINTA)])
def boca(x, y, z):
	x, y = x - H.x, y - H.y + 8
	if math.hypot(x / 2.7, y / 2.3) > 1: return None
	y /= 2.3
	if y > .3 + .9 * abs(fr(x * .75 + .5) - .5): return "dente"
	return "lingua" if math.hypot(x / 2.7, y + .75) < .7 else "fundo"
o = adesivo([(0, -8, 3, 2.6)], .3, 36, 10); manchas(o, boca, dict(dente=PAPEL, lingua=(1, .60, .63), fundo=(.42, .03, .08))); o.name = o.data.name = "mouth_open"; prende(o, "head")
def sorriso(x, y, z): # com um dente de fora
	x, y = x - H.x, y - H.y + 6.6; dente = y + 1.7
	if abs(x - 1.1) < .75 and -1.2 + 1.7 * abs(x - 1.1) < dente < .1: return "dente"
	return "risco" if y < 0 and abs(math.hypot(x, y) - 1.75) < .42 else None
o = adesivo([(0, -7.7, 2.6, 2.4)], .15, 48, 20); manchas(o, sorriso, dict(dente=BRANCO, risco=(.45, .12, .22))); o.name = o.data.name = "mouth_closed"; prende(o, "head")
peca("brows", [(adesivo([(s * 5.4, 4.3, 1.6, .75) for s in (1, -1)], .12, 24, 4), PRETO)])
def bochecha(x, y, z):
	ax, y = abs(x - H.x), y - H.y
	return "sarda" if math.hypot(fr(ax * .62) - .5, fr(y * .8) - .5) < .24 else "rosado"
o = adesivo([(s * 8.6, -7, 2.5, 1.3) for s in (1, -1)], .1, 32, 8); manchas(o, bochecha, dict(sarda=(.93, .50, .52), rosado=(1, .80, .79))); o.name = o.data.name = "blush"; prende(o, "head")

# a cor das estrelas, do clique e da rodinha vem do material "accent"; esta
# bolinha dentro da cabeça só serve para levá-lo no arquivo
o = malha("accent", [(tuple(H), (.5, .5, .5))], 0, 0); o.data.materials.append(material("accent", (.949, .620, .933))); prende(o, "head")

salva("../personagens/hanako-blender/hanako")
