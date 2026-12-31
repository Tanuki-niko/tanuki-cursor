// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Os trejeitos da calopsita, por cima do esqueleto e das poses de ave.h. A crista mostra
// o humor: deitada quando ela voa ou dorme, a meio quando está tranquila e toda em pé quando
// se anima ou leva um susto. Em Pose, crest vai de 0 (deitada) a 1 (em pé), heart levanta as
// asas em forma de coração e fluff arrepia as penas do corpo.
#pragma once
#include "ave.h"

static Pose c_stand(void) { Pose p = a_stand(); p.crest = .5f; return p; }

// Passarinho não vira a cabeça devagar: ele pula de uma posição para outra. Cada linha é
// {vira, inclina, crista}; c em segundos, e cada olhada dura seg
static void olhadas(Pose *p, const float (*o)[3], int n, float c, float seg) {
	int k = (int)floorf(c / seg), a = ((k - 1) % n + n) % n, b = (k % n + n) % n;
	float t = c - seg * k, u = sstep(0, .11f, t), w = sstep(0, .3f, t);
	p->hyaw += mixf(o[a][0], o[b][0], u); p->hroll += mixf(o[a][1], o[b][1], u);
	p->crest = mixf(o[a][2], o[b][2], w) + .1f * sinf(t * 14) * expf(-5 * t); // a crista balança depois
}
static float pisca(float c, float t) { return 1 - sstep(t, t + .06f, c) * (1 - sstep(t + .1f, t + .17f, c)); }

static Pose c_walk(float t) { // passinhos ligeiros, com a cabeça indo e voltando
	Pose p = a_walk(t);
	p.head.z += .9f * cosf(2 * t * TAU); p.crest = .62f + .06f * sinf(2 * t * TAU);
	p.tail_side = .32f * sinf(t * TAU);
	return p;
}
static Pose c_run(float t) { // voando: a crista deita com o vento e as asas batem mais rápido
	Pose p = a_run(t);
	p.flap = .25f + .8f * sinf(2 * t * TAU); p.yoff = 10 - 1.6f * cosf(2 * t * TAU);
	p.crest = .04f + .04f * sinf(2 * t * TAU);
	return p;
}
static Pose c_idle(float c) { // em segundos: curiosa, olhando em volta
	static const float O[6][3] = {{0, 0, .5f}, {.5f, 0, .8f}, {.5f, .3f, .95f}, {-.15f, -.1f, .6f}, {-.55f, 0, .75f}, {-.2f, -.34f, .9f}};
	Pose p = c_stand();
	float b = sinf(c * TAU / 2.4f);
	p.chest.y += .3f * b; p.head.y += .6f * b; p.tail_side = .12f * b;
	olhadas(&p, O, 6, c, .8f); p.eye = pisca(fmodf(c, 2.4f), 1.3f);
	return p;
}
// Pousada, em segundos: olha em volta, inclina a cabeça, sacode o rabo e depois relaxa, com
// um pé recolhido nas penas, a crista baixa e o bico rangendo, como faz antes de dormir
#define POUSO 11.2f
static Pose c_sit(float c) {
	static const float O[8][3] = {{0, 0, .45f}, {.5f, 0, .7f}, {.45f, .4f, .95f}, {-.1f, -.05f, .55f}, {-.55f, -.1f, .7f}, {-.1f, .05f, .3f}, {-.1f, .05f, .2f}, {0, -.06f, .2f}};
	Pose p = a_sitp();
	c = fmodf(c, POUSO);
	float b = sinf(c * TAU / 2.8f), relaxa = sstep(6.9f, 7.6f, c) * (1 - sstep(10.7f, 11.15f, c));
	p.chest.y += .4f * b; p.head.y += .8f * b - 1.2f * relaxa;
	olhadas(&p, O, 8, c, POUSO / 8);
	float r = sstep(4.3f, 4.4f, c) * (1 - sstep(4.8f, 5, c)); // a sacudidinha do rabo
	p.tail_side = .1f * b + .5f * r * sinf(c * 40);
	p.fluff = .35f + .5f * relaxa;
	p.foot[2] = mixv(p.foot[2], v(3.2f, 6.5f, 2), relaxa);
	p.roll = -.05f * relaxa;
	p.mouth = relaxa * (.13f + .13f * sinf(c * 17));
	p.eye = fminf(pisca(c, 2.2f), fminf(pisca(c, 3.6f), 1 - sstep(7.8f, 8, c) * (1 - sstep(10.4f, 10.5f, c))));
	return p;
}
// muitos cliques seguidos: pulinhos com as asas em coração, a dança que ela faz para quem gosta
static Pose c_joy(float t) {
	Pose p = c_stand();
	float h = fabsf(sinf(t * TAU)), w = cosf(t * TAU), k = 1 - sstep(0, .4f, h);
	p.grip[0] = p.grip[1] = 0; p.heart = 1; p.tilt = .5f; p.flap = .12f * h;
	p.yoff = 5.5f * h; p.pelvis.y -= 1.2f * k; p.chest.y -= 1.8f * k; p.head.y += 1 * h - 3.2f * k;
	p.foot[2].y -= .5f * h; p.foot[3].y -= .5f * h;
	p.hroll = .2f * w; p.crest = 1 + .12f * w; p.mouth = 1; p.eye = 0; p.tail_side = .4f * w; p.tail_up = -.2f;
	return p;
}
// a cabeça virada para trás, o bico nas penas das costas e um pé recolhido. lado: para onde vira
static Pose c_dorme(float t, float lado) {
	Pose p = a_sitp();
	float b = sinf(t * TAU);
	p.pelvis.y -= .6f; p.chest.y += -.6f + .5f * b; p.head = v(lado * 2, 29.5f + .6f * b, -2.5f);
	p.hyaw = lado * 1.8f; p.hpitch = .34f; p.hroll = -lado * .12f;
	p.eye = 0; p.zzz = 1; p.fluff = 1 + .15f * b; p.crest = .08f; p.foot[2] = v(3.2f, 6.5f, 2);
	return p;
}
static Pose c_nap(float t) { return c_dorme(t, 1); }
static Pose c_ballp(void) { Pose p = a_ballp(); p.crest = .05f; p.fluff = .6f; return p; }
static Pose c_dizzy(float c, float dir) {
	Pose p = a_dizzy(c, dir);
	float acorda = sstep(3.0f, 3.2f, c); // a crista cai para os lados e levanta quando ela acorda
	p.crest = mixf(.4f + .28f * sinf(c * 8.5f), .95f, acorda); p.fluff = .7f * acorda * (1 - sstep(3.5f, 3.9f, c));
	return p;
}

// ---------- à toa: mais do que as outras fazem ----------
// Estica a asa e a perna do mesmo lado, para trás; depois do outro; e levanta as duas asas
#define ESTICALEN 4.8f
static Pose c_stretch(float c) {
	Pose p = c_stand();
	float a = sstep(.1f, .55f, c) * (1 - sstep(1.35f, 1.65f, c)), b = sstep(1.6f, 2.05f, c) * (1 - sstep(2.85f, 3.15f, c));
	float y = sstep(3.2f, 3.6f, c) * (1 - sstep(4.25f, 4.7f, c)), lado = a - b, on = a + b;
	p.grip[0] = 1 - a; p.grip[1] = 1 - b; // cada asa para baixo e para trás, junto da perna
	p.foot[2] = mixv(p.foot[2], v(8, 4.5f, -10), a); p.foot[3] = mixv(p.foot[3], v(-8, 4.5f, -10), b);
	p.flap = -.55f * on; p.tilt = .5f * on;
	p.pelvis.x -= 1.8f * lado; p.chest.x -= 2.6f * lado; p.head.x -= 3 * lado; p.chest.y -= 1.5f * on; p.head.y -= 2 * on; p.head.z += 2 * on;
	p.hroll = .16f * lado; p.tail_side = -.45f * lado; p.tail_up = -.25f;
	p.grip[0] -= y; p.grip[1] -= y; p.heart = .55f * y; p.flap += .5f * y; p.tilt += .8f * y;
	p.chest.y += 2 * y; p.head.y += 3 * y; p.hpitch = -.3f * y; p.mouth = 1.4f * y;
	p.eye = 1 - fmaxf(sstep(.5f, .7f, on), sstep(.4f, .6f, y));
	p.crest = .3f + .3f * (1 - on) + .3f * y;
	return p;
}
// Arruma as penas da asa com o bico e depois se sacode inteira, toda arrepiada
#define PENTELEN 4.6f
static Pose c_wash(float c, float lado) {
	Pose p = a_sitp();
	float on = sstep(.1f, .45f, c) * (1 - sstep(3.0f, 3.3f, c)), r = sinf(c * TAU * 2.2f), desce = .5f + .5f * sinf(c * TAU / 1.5f);
	p.grip[lado > 0 ? 0 : 1] = 1 - .35f * on; p.flap = .1f * on;
	p.head = add(p.head, mul(v(lado * 5.5f, -4 - 3 * desce + .9f * r, -.5f), on));
	p.hyaw = lado * on * 1.35f; p.hpitch = on * (.42f + .2f * desce + .1f * r); p.hroll = -lado * on * .12f;
	p.mouth = on * (.35f + .35f * r); p.eye = on > .5f ? 0 : 1;
	p.crest = .3f; p.fluff = .4f;
	float s = sstep(3.25f, 3.45f, c) * (1 - sstep(4.0f, 4.35f, c)), t = sinf(c * 44); // a sacudida
	p.fluff += 1.1f * s; p.roll = .09f * s * t; p.hyaw += .3f * s * sinf(c * 44 - .8f); p.tail_side = .5f * s * sinf(c * 44 - 1.6f);
	p.grip[0] -= .22f * s; p.grip[1] -= .22f * s; p.flap += .25f * s * t; p.crest += .65f * s; p.yoff = .5f * s * fabsf(t);
	if (s > .3f) p.eye = 0;
	return p;
}
// Coça a cabeça com o pé: ele sobe até a bochecha e ela inclina a cabeça para encontrar
#define COCALEN 3.8f
static Pose c_coca(float c, float lado) {
	Pose p = a_sitp();
	float on = sstep(.1f, .5f, c) * (1 - sstep(3.2f, 3.6f, c)), r = sinf(c * TAU * 6.5f) * sstep(.45f, .6f, c) * (1 - sstep(3.1f, 3.25f, c));
	V *pe = &p.foot[lado > 0 ? 2 : 3], *fica = &p.foot[lado > 0 ? 3 : 2];
	*pe = mixv(*pe, v(lado * 14.5f, 26 + 3 * r, 11 + r), on); fica->x = mixf(fica->x, -lado * 1.2f, on);
	p.pelvis.x = -lado * 1.2f * on; p.chest.x = -lado * 1.5f * on;
	p.head = add(p.head, mul(v(lado * .5f, -2.5f + .4f * r, 0), on));
	p.hroll = lado * on * (-.5f + .06f * r); p.hyaw = lado * on * .2f; p.hpitch = .15f * on;
	p.grip[lado > 0 ? 0 : 1] = 1 - .2f * on;
	p.eye = on > .5f ? 0 : 1; p.crest = .4f + on * (.3f + .13f * r); p.fluff = .4f + .5f * on; p.tail_side = .06f * r - .2f * lado * on;
	p.mouth = .2f * on;
	return p;
}
// Canta: assobia com as asas em coração, batuca com o bico no chão e assobia de novo
#define CANTALEN 5.6f
static Pose c_canta(float c) {
	Pose p = c_stand();
	float on = sstep(.05f, .4f, c) * (1 - sstep(5.1f, 5.5f, c)), toc = sstep(2.2f, 2.45f, c) * (1 - sstep(3.25f, 3.5f, c)), voz = on * (1 - toc);
	float q = fmodf(c, 1.1f), nota = fmaxf(sstep(0, .06f, q) * (1 - sstep(.18f, .26f, q)), // fi, fi, fiuuu
		fmaxf(sstep(.28f, .34f, q) * (1 - sstep(.42f, .5f, q)), sstep(.54f, .6f, q) * (1 - sstep(.92f, 1.05f, q))));
	float ritmo = sinf(c * TAU / .55f);
	p.grip[0] = p.grip[1] = 1 - on; p.heart = .92f * on; p.tilt = .5f * on; p.flap = .05f * ritmo * on;
	p.chest.y += 1.2f * voz; p.head.y += voz * (2 + 1.1f * ritmo); p.head.x = 1.6f * voz * sinf(c * TAU / 1.1f);
	p.hroll = .14f * voz * sinf(c * TAU / 1.1f); p.hpitch = -.14f * voz * nota; p.mouth = .15f * voz + 1.0f * voz * nota;
	float bate = .5f - .5f * cosf((c - 2.45f) * TAU / .27f); // três batidinhas
	p.chest = mixv(p.chest, v(0, 18.5f, 3), toc); p.head = mixv(p.head, v(0, 25 - 4.5f * bate, 13), toc); p.hpitch += toc * (.4f + .2f * bate);
	p.tail_up += .3f * toc; p.tail_side = .15f * ritmo * on;
	p.crest = .5f + .5f * on + .06f * ritmo * on; p.zzz = -voz; // negativo: notas em vez de "zzz"
	p.eye = pisca(c, 1.9f) * pisca(c, 4.3f);
	return p;
}

// Os dois ossos da crista, depois de a_build(). Só a calopsita tem
static void c_build(Scene *s, Pose p, float yaw) {
	a_build(s, p, yaw);
	float a = 1.2f * (1 - p.crest) + .12f * p.leaf, b = a + .1f + .45f * (1 - p.crest) + .3f * p.leaf; // a ponta atrasa
	M A = mm(s->hm, rx(-a)), T = mm(s->hm, rx(-b));
	V r = add(s->hc, mv(s->hm, v(0, 10, 3.5f)));
	s->o[O_CREST] = (Osso){A, r}; s->o[O_CREST + 1] = (Osso){T, add(r, mul(A.c[1], CRISTA))};
	for (int i = O_HIPS; i <= O_CHEST; i++) { // arrepiada: o corpo engorda para os lados, a altura não muda
		float f = 1 + .09f * p.fluff; M *m = &s->o[i].m; m->c[0] = mul(m->c[0], f); m->c[2] = mul(m->c[2], f);
	}
}
