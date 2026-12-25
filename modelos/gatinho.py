# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Tanuki-niko
# Gatinho siamês feito no Blender. Gera o .blend e o .glb em personagens/gatinho:
#   blender -b -P modelos/gatinho.py
import os, sys; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from comum import *

CREME, CAFE = (.95, .89, .80), (.29, .21, .20)
ROSA, AZUL, PRETO, BRANCO = (.91, .58, .58), (.36, .66, .93), (.07, .05, .06), (1, 1, 1)

# ---------- corpo ----------
bolas = cone((0, 18, -10), (0, 18.5, 8), 10, 9) + cone((0, 20, 9), (0, 27, 14), 7, 6)
for n, (a, b) in OSSOS.items():
	if "leg" in n: bolas += cone(a, b, 5.2 if n[0] == "b" else 4.6, 3.8)
	if "shin" in n: bolas += cone(a, b, 3.8, 3.5)
	if "foot" in n: bolas += cone(a, b, 3.8, 3.9)
	if "tail" in n: bolas += cone(a, b, 2.9, 2.7)
corpo = malha("body", bolas, .07, 14)
def cor_corpo(x, y, z):
	c = mistura(CREME, CAFE, (9.5 - y) / 5)       # meias
	return mistura(c, CAFE, (-z - 21) / 7) if y > 10 else c # rabo
pinta(corpo, cor_corpo)
pesos_automaticos(corpo)

# ---------- cabeça ----------
bolas = [(h(0, 0, 0), (14, 12, 11.5)), (h(6.5, -4, 1), (7, 6, 7)), (h(-6.5, -4, 1), (7, 6, 7)),
	(h(2.3, -4.2, 10), (3.4, 2.9, 2.6)), (h(-2.3, -4.2, 10), (3.4, 2.9, 2.6))]
for s in (1, -1):
	for i in range(13):
		t = i / 12; r = 6 * (1 - t) + 1.3 * t
		bolas.append((h(s * (7.6 + 3.2 * t), 7 + 10.5 * t, -1.5 * t), (r, r, .5 * r + .6)))
cab = malha("head_mesh", bolas, .06, 8)
def cor_cab(x, y, z):
	x, y, z = abs(x - H.x), y - H.y, z - H.z
	if y > 8.5:
		dentro = z > .35 and math.hypot((x - 9.4) / 2.7, (y - 11.8) / 3.7) < 1
		if dentro: return ROSA
	c = mistura(CREME, CAFE, (y - 8.5) / 4) if x > 3 else CREME
	d = math.hypot(x / 6, (y + 4) / 6.2)      # máscara do siamês
	return mistura(c, CAFE, (1.1 - d) / .5) if z > 0 else c
pinta(cab, cor_cab); prende(cab, "head"); rosto_em(cab)

# ---------- rosto ----------
OX, OY = 6, .6
za = frente(OX, OY)
peca("nose", [([((0, -2.1, frente(0, -2.1) + .3), (1.5, 1.05, .9))], ROSA)])
peca("eyes_open", [
	([((s * OX, OY, za - .7), (3.3, 3.7, 1.5)) for s in (1, -1)], AZUL),
	([((s * (OX - .3), OY - .1, za - .1), (2, 2.8, 1.1)) for s in (1, -1)], PRETO),
	([((s * OX + .9, OY + 1.4, za + .7), (.9, .9, .45)) for s in (1, -1)], BRANCO)])
arco = [(s * OX + 2.8 * math.cos(a), OY - 1.2 + 2.1 * math.sin(a)) for s in (1, -1) for a in [math.pi * i / 20 for i in range(21)]]
peca("eyes_closed", [(traco(arco, .6), PRETO)])
esp = [(s * OX + s * (.3 + .045 * i) * math.cos(i * .2), OY + (.3 + .045 * i) * math.sin(i * .2)) for s in (1, -1) for i in range(72)]
peca("eyes_dizzy", [(traco(esp, .42), PRETO)])
peca("mouth_open", [([((0, -6.6, frente(0, -6.6) + .1), (2, 1.9, 1))], (.80, .30, .30))])

salva("../personagens/gatinho/gatinho")
