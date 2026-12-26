// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Esqueleto e poses do pinguim: corpo em pé, nadadeiras no lugar dos braços e
// pernas bem curtas. Anda gingando e, com pressa, desliza de barriga. As mesmas
// ações de pose.h, com os mesmos tempos. Em Pose, foot[0] e foot[1] são para onde
// as nadadeiras apontam.
#pragma once
#include "pose.h"

static Pose p_stand(void) {
	Pose p = {0};
	p.pelvis = v(0, 11, -1); p.chest = v(0, 23, 0); p.head = v(0, 38, 1.5f);
	p.foot[0] = v(17, 11, 1); p.foot[1] = v(-17, 11, 1);
	p.foot[2] = v(5, 2.6f, 2); p.foot[3] = v(-5, 2.6f, 2);
	p.eye = 1;
	return p;
}
static Pose p_sitp(void) { // sentado, com os pés para a frente
	Pose p = p_stand();
	p.pelvis = v(0, 9, -3); p.chest = v(0, 21, -3); p.head = v(0, 35.5f, -1);
	p.foot[0] = v(16, 8, 3); p.foot[1] = v(-16, 8, 3);
	p.foot[2] = v(6.5f, 4, 8); p.foot[3] = v(-6.5f, 4, 8);
	p.upright = 1;
	return p;
}
static Pose p_sleepp(void) {
	Pose p = p_sitp();
	p.chest = v(0, 19.5f, -1.5f); p.head = v(1.5f, 31, 3);
	p.hroll = -.16f; p.hpitch = .35f;
	p.foot[0] = v(13, 7, 5); p.foot[1] = v(-13, 7, 5);
	p.eye = 0; p.zzz = 1;
	return p;
}
static Pose p_walk(float t) { // gingando: o corpo todo tomba para o pé que está no chão
	Pose p = p_stand();
	float w = sinf(t * TAU);
	for (int i = 0; i < 2; i++) {
		float a = (t + .5f * i) * TAU;
		p.foot[2 + i].z += 3.5f * cosf(a); p.foot[2 + i].y += 3 * fmaxf(0, -sinf(a));
		p.foot[i].y += 3; p.foot[i].x += (i ? -1 : 1) * 2;
	}
	p.roll = -.13f * w; p.yoff = .8f * fabsf(w);
	p.hroll = .09f * w; p.hyaw = .08f * w;
	p.foot[0].y += 2.5f * w; p.foot[1].y -= 2.5f * w;
	p.tail_side = .5f * w; p.leaf = .2f * w;
	return p;
}
static Pose p_run(float t) { // desliza de barriga, remando com as nadadeiras
	Pose p = p_stand();
	float g = sinf(t * TAU), c = cosf(t * TAU);
	p.pelvis = v(0, 11, -9); p.chest = v(0, 11.5f, 3); p.head = v(0, 21, 14); p.hpitch = -.1f + .05f * c;
	p.foot[0] = v(21, 13 + 5 * g, -8 - 4 * c); p.foot[1] = v(-21, 13 + 5 * g, -8 - 4 * c);
	p.foot[2] = v(5, 9 + 1.5f * c, -22); p.foot[3] = v(-5, 9 - 1.5f * c, -22);
	p.yoff = .5f + .7f * g; p.hroll = .04f * g; p.mouth = .5f; p.leaf = -.5f + .2f * g;
	p.flap = .25f * g;
	return p;
}
static Pose p_idle(float t) {
	Pose p = p_stand();
	float b = sinf(t * TAU);
	p.chest.y += .4f * b; p.head.y += .7f * b;
	p.foot[0].x += .8f * b; p.foot[1].x -= .8f * b;
	p.tail_side = .5f * sinf(2 * t * TAU); p.leaf = .12f * b;
	return p;
}
static Pose p_sit(float t) {
	Pose p = p_sitp();
	float b = sinf(t * TAU);
	p.chest.y += .4f * b; p.head.y += .7f * b;
	p.foot[2].x += .8f * sinf(2 * t * TAU); p.foot[3].x += .8f * sinf(2 * t * TAU); // balança os pés
	p.hroll = .09f * b; p.leaf = .12f * b;
	p.eye = 1 - sstep(.75f, .775f, t) * (1 - sstep(.79f, .82f, t));
	return p;
}
// muitos cliques seguidos: pula batendo as nadadeiras
static Pose p_drum(float t) {
	Pose p = p_stand();
	float h = fabsf(sinf(t * TAU)), w = cosf(t * TAU);
	p.yoff = 5 * h;
	p.foot[0] = v(23, 24 + 11 * w, 3); p.foot[1] = v(-23, 24 + 11 * w, 3);
	p.foot[2].y -= 1.2f * h; p.foot[3].y -= 1.2f * h;
	p.hroll = .12f * w; p.hpitch = -.12f; p.mouth = 1; p.eye = 0; p.leaf = .4f * w; p.flap = .35f * w;
	return p;
}
static Pose p_nap(float t) {
	Pose p = p_sleepp();
	float b = sinf(t * TAU);
	p.chest.y += .6f * b; p.head.y += .8f * b; p.hpitch += .04f * b;
	return p;
}
static Pose p_ballp(void) {
	Pose p = p_stand();
	p.pelvis = v(0, 11, -3); p.chest = v(0, 18, 0); p.head = v(0, 22, 5);
	p.hpitch = .8f; p.eye = 0;
	p.foot[0] = v(9, 9, 9); p.foot[1] = v(-9, 9, 9);
	p.foot[2] = v(5, 4, 5); p.foot[3] = v(-5, 4, 5);
	return p;
}
// À toa, em segundos: estica as nadadeiras para trás, o bico para o alto, e boceja
static Pose p_stretch(float c) {
	Pose a = p_sitp(), b = p_stand();
	float y = sstep(.7f, 1.15f, c) * (1 - sstep(2.1f, 2.5f, c)); // bocejo
	float tr = .35f * y * sinf(c * 38);                        // tremidinha
	b.chest.y += 2; b.head.y += 3.5f; b.head.z -= 1;
	b.foot[0] = v(21, 33 + 3 * y + tr, -5); b.foot[1] = v(-21, 33 + 3 * y + tr, -5);
	b.hpitch = -.2f - .3f * y; b.leaf = -.5f * y;
	Pose p = lerp(a, b, sstep(.05f, .6f, c) * (1 - sstep(2.65f, 3.2f, c)));
	p.mouth = 1.3f * y; p.eye = 1 - sstep(.5f, .75f, c) * (1 - sstep(2.5f, 2.7f, c));
	return p;
}
// À toa: levanta uma nadadeira e arruma as penas debaixo dela com o bico.
// lado é a nadadeira usada (1 ou -1): a que está virada para quem olha
static Pose p_wash(float c, float lado) {
	Pose p = p_sitp();
	float on = sstep(.1f, .5f, c) * (1 - sstep(3.7f, 4.1f, c)), r = sinf(c * TAU * 1.6f);
	int i = lado > 0 ? 0 : 1;
	p.foot[i] = mixv(p.foot[i], v(lado * 23, 25 + r, 1), on);
	p.head = add(p.head, mul(v(lado * 3.5f, -3 + 1.2f * r, 2), on));
	p.hyaw = lado * on * .75f; p.hpitch = on * (.4f + .12f * r); p.hroll = -lado * on * .12f;
	p.eye = on > .5f ? 0 : 1; p.mouth = on * (.35f + .35f * r); p.leaf = .15f * on * r;
	return p;
}
// Confuso, em segundos: cambaleia, cai sentado, fica zonzo e sacode a cabeça
static Pose p_dizzy(float c, float dir) {
	Pose a = p_stand();
	float w = sinf(c * 8.5f) * dir, w2 = sinf(c * 8.5f + 1.2f) * dir;
	a.roll = .24f * w; a.chest.x = 1.5f * w; a.head.x = 3.5f * w; a.hroll = -.3f * w2; a.hyaw = .25f * w;
	a.foot[0] = v(22, 21 + 6 * w, 1); a.foot[1] = v(-22, 21 - 6 * w, 1);
	a.foot[2].y += 3 * fmaxf(0, w); a.foot[3].y += 3 * fmaxf(0, -w);
	Pose b = p_sitp();
	float o = c * 4.6f * dir, ox = sinf(o), oz = cosf(o);
	b.chest.x = 1.5f * ox; b.chest.z += oz;
	b.head.x = 3.5f * ox; b.head.z += 1.8f * oz; b.head.y -= 1 + .8f * oz;
	b.hroll = -.25f * ox; b.hpitch = .1f + .14f * oz; b.leaf = .5f * oz;
	Pose p = lerp(a, b, sstep(.95f, 1.2f, c));
	float f = c - 1.18f; // o tombo
	if (f > 0 && f < .6f) {
		float k = expf(-6 * f), q = fabsf(sinf(f * 11)) * k;
		p.yoff += 5 * q; p.head.y -= 3 * k; p.leaf += 1.2f * k;
		for (int i = 0; i < 4; i++) p.foot[i].y += 6 * q;
	}
	float h = sstep(3.0f, 3.12f, c) * (1 - sstep(3.6f, 3.85f, c)); // sacode para acordar
	p.hyaw = p.hyaw * (1 - h) + .55f * h * sinf((c - 3) * 31);
	p.hroll *= 1 - h; p.hpitch *= 1 - h; p.head.x *= 1 - h;
	p.dizzy = c < 3.03f ? dir : 0; p.eye = c < 3.6f ? 0 : 1; p.mouth = c < 3.03f ? .5f : 0;
	p.stars = dir * sstep(.1f, .4f, c) * (1 - sstep(3.05f, 3.35f, c));
	return p;
}

// Monta os ossos direto; o programa usa este esqueleto se o modelo tiver "flipper_1.L"
#define NADADEIRA 7.5f // cada metade
static void p_build(Scene *s, Pose p, float yaw) {
	memset(s, 0, sizeof *s);
	s->ps = p;
	M R = mm(rx(p.tumble), mm(ry(yaw), rz(p.roll)));
	V c = v(0, 15, 0), co = sub(c, mv(rx(p.tumble), c)), o = v(0, p.yoff, 0);
	M B = eixos(sub(p.chest, p.pelvis), v(1, 0, 0)); // o corpo: x = esquerda, y = da cauda à cabeça, z = barriga
	s->pel = GW(p.pelvis); s->chest = GW(p.chest);
	s->o[O_HIPS] = GO(B, p.pelvis); s->o[O_CHEST] = GO(B, p.chest);
	for (int i = 0; i < 2; i++) {
		float sx = i ? -1 : 1;
		Osso *q = &s->o[O_FLIPPER + i * 2];
		V sh = add(p.chest, mv(B, v(sx * 9, 1, 0)));
		M A = eixos(sub(p.foot[i], sh), mv(B, v(0, .5f, .86f))); // x = a borda da frente
		q[0] = GO(A, sh); q[1] = GO(mm(A, rx(p.flap)), add(sh, mul(A.c[1], NADADEIRA)));
		// o pé não dobra; deitado, a sola vira para trás junto com o corpo
		V j = add(p.pelvis, mv(B, v(sx * 5, -4, 1))), f = p.foot[2 + i];
		s->o[O_ARM + i * 9 + 6] = GO(eixos(sub(f, j), v(1, 0, 0)), j);
		V d = norm(mixv(v(0, 0, 1), B.c[2], clampf((B.c[1].z - .3f) * 2, 0, 1)));
		s->o[O_ARM + i * 9 + 8] = GO(eixos(add(d, v(0, .55f * p.upright, 0)), v(1, 0, 0)), f);
	}
	// a cauda é um toquinho: um osso só
	V d = v(sinf(p.tail_side * .5f), -.35f, -1);
	s->o[O_TAIL] = GO(eixos(mv(B, d), v(1, 0, 0)), add(p.pelvis, mv(B, v(0, -4, -8))));
	cabeca(s, p, R, GW(p.head));
}
