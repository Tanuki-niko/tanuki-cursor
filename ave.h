// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Esqueleto e poses de quem voa: asas que dobram, pescoço e cauda comprida. Anda
// com passinhos e, com pressa, levanta voo. As mesmas ações de pose.h, com os mesmos
// tempos. Em Pose, grip[] é quanto cada asa está fechada e flap é a batida.
#pragma once
#include "pose.h"

static Pose a_stand(void) {
	Pose p = {0};
	p.pelvis = v(0, 14, -4); p.chest = v(0, 23, 0); p.head = v(0, 37, 3);
	p.foot[2] = v(4.5f, 3, 1.5f); p.foot[3] = v(-4.5f, 3, 1.5f);
	p.tail_up = -.38f; p.eye = 1; p.grip[0] = p.grip[1] = 1;
	return p;
}
static Pose a_sitp(void) { // agachada, com as penas fofas
	Pose p = a_stand();
	p.pelvis = v(0, 11, -4); p.chest = v(0, 19.5f, -1); p.head = v(0, 33, 2);
	p.foot[2].z += 1; p.foot[3].z += 1;
	p.tail_up = -.2f; p.upright = 1;
	return p;
}
static Pose a_sleepp(void) { // a cabeça virada para trás, deitada nas costas
	Pose p = a_sitp();
	p.pelvis.y -= 1; p.chest.y -= 1; p.head = v(3, 28.5f, 0);
	p.hyaw = 1.1f; p.hpitch = .4f; p.hroll = -.1f; p.eye = 0; p.zzz = 1;
	return p;
}
static Pose a_walk(float t) {
	Pose p = a_stand();
	float w = sinf(t * TAU);
	for (int i = 0; i < 2; i++) {
		float a = (t + .5f * i) * TAU;
		p.foot[2 + i].z += 4 * cosf(a); p.foot[2 + i].y += 3.5f * fmaxf(0, -sinf(a));
	}
	p.roll = -.07f * w; p.yoff = .8f * fabsf(w);
	p.head.z += 1.8f * cosf(2 * t * TAU); // a cabeça vai e volta, como nos pássaros de verdade
	p.grip[0] = p.grip[1] = .94f; p.tail_side = .25f * w; p.leaf = .2f * w;
	return p;
}
static Pose a_run(float t) { // voando
	Pose p = a_stand();
	float g = sinf(t * TAU), c = cosf(t * TAU);
	p.pelvis = v(0, 16, -7); p.chest = v(0, 19, 4); p.head = v(0, 26, 15); p.hpitch = .05f;
	p.foot[2] = v(4, 9.5f, -11); p.foot[3] = v(-4, 9.5f, -11);
	p.grip[0] = p.grip[1] = 0; p.flap = .2f + .75f * g;
	p.yoff = 9 - 2.2f * c; p.tail_up = -.05f - .1f * c; p.leaf = -.5f + .2f * g;
	return p;
}
static Pose a_idle(float t) {
	Pose p = a_stand();
	float b = sinf(t * TAU);
	p.chest.y += .3f * b; p.head.y += .7f * b;
	p.tail_side = .2f * sinf(2 * t * TAU); p.leaf = .12f * b;
	return p;
}
static Pose a_sit(float t) {
	Pose p = a_sitp();
	float b = sinf(t * TAU);
	p.chest.y += .4f * b; p.head.y += .8f * b;
	p.tail_side = .15f * sinf(2 * t * TAU);
	p.hroll = .16f * b; p.leaf = .12f * b; // inclina a cabeça, curiosa
	p.eye = 1 - sstep(.75f, .775f, t) * (1 - sstep(.79f, .82f, t));
	return p;
}
// muitos cliques seguidos: dança com as asas abertas, subindo e descendo a cabeça
static Pose a_joy(float t) {
	Pose p = a_stand();
	float h = fabsf(sinf(t * TAU)), w = cosf(t * TAU);
	p.grip[0] = p.grip[1] = .08f; p.flap = .35f + .4f * cosf(2 * t * TAU); p.tilt = 1.1f;
	p.yoff = 3 * h; p.head.y -= 4 * (1 - h); p.head.x = 2 * w; p.hroll = .22f * w;
	p.mouth = 1; p.eye = 0; p.leaf = .4f * w; p.tail_side = .3f * w;
	return p;
}
static Pose a_nap(float t) {
	Pose p = a_sleepp();
	float b = sinf(t * TAU);
	p.chest.y += .5f * b; p.head.y += .7f * b;
	return p;
}
static Pose a_ballp(void) {
	Pose p = a_stand();
	p.pelvis = v(0, 13, -4); p.chest = v(0, 19, 0); p.head = v(0, 21, 7);
	p.hpitch = .8f; p.eye = 0; p.tail_up = .5f;
	p.foot[2] = v(4, 5, 3); p.foot[3] = v(-4, 5, 3);
	return p;
}
// À toa, em segundos: abre uma asa, depois a outra, e boceja com as duas para o alto
static Pose a_stretch(float c) {
	Pose p = a_sitp();
	float on = sstep(.05f, .6f, c) * (1 - sstep(2.65f, 3.2f, c)), y = sstep(.9f, 1.3f, c) * (1 - sstep(2.1f, 2.5f, c));
	p.pelvis.y += 3 * on; p.chest.y += 3.5f * on; p.head.y += 5 * on;
	p.grip[0] = 1 - on; p.grip[1] = 1 - on * sstep(.5f, 1.0f, c);
	p.flap = on * (.2f + .55f * y + .02f * y * sinf(c * 38));
	p.tilt = 1.1f * on; p.hpitch = -.4f * y; p.mouth = 1.4f * y; p.leaf = -.5f * y; p.tail_side = .2f * sinf(c * 5) * on;
	p.eye = 1 - sstep(.7f, .95f, c) * (1 - sstep(2.5f, 2.7f, c));
	return p;
}
// À toa: levanta um pouco a asa e arruma as penas com o bico.
// lado é a asa usada (1 ou -1): a que está virada para quem olha
static Pose a_wash(float c, float lado) {
	Pose p = a_sitp();
	float on = sstep(.1f, .5f, c) * (1 - sstep(3.7f, 4.1f, c)), r = sinf(c * TAU * 1.6f);
	p.grip[lado > 0 ? 0 : 1] = 1 - .3f * on;
	p.head = add(p.head, mul(v(lado * 5, -4.5f + 1.3f * r, 1), on));
	p.hyaw = lado * on * 1.15f; p.hpitch = on * (.5f + .13f * r); p.hroll = -lado * on * .1f;
	p.eye = on > .5f ? 0 : 1; p.mouth = on * (.35f + .35f * r); p.leaf = .15f * on * r;
	return p;
}
// Confusa, em segundos: cambaleia de asas abertas, senta, fica zonza e sacode a cabeça
static Pose a_dizzy(float c, float dir) {
	Pose a = a_stand();
	float w = sinf(c * 8.5f) * dir, w2 = sinf(c * 8.5f + 1.2f) * dir;
	a.roll = .24f * w; a.head.x = 3.5f * w; a.hroll = -.3f * w2; a.hyaw = .25f * w;
	a.grip[0] = a.grip[1] = .25f; a.flap = .15f + .3f * w2; a.tilt = .8f;
	a.foot[2].y += 3 * fmaxf(0, w); a.foot[3].y += 3 * fmaxf(0, -w);
	Pose b = a_sitp();
	float o = c * 4.6f * dir, ox = sinf(o), oz = cosf(o);
	b.grip[0] = b.grip[1] = .55f; b.flap = -.25f;
	b.chest.x = 1.2f * ox; b.head.x = 3.5f * ox; b.head.z += 1.8f * oz; b.head.y -= 1 + .8f * oz;
	b.hroll = -.25f * ox; b.hpitch = .1f + .14f * oz; b.leaf = .5f * oz;
	Pose p = lerp(a, b, sstep(.95f, 1.2f, c));
	float f = c - 1.18f; // o tombo
	if (f > 0 && f < .6f) {
		float k = expf(-6 * f), q = fabsf(sinf(f * 11)) * k;
		p.yoff += 5 * q; p.head.y -= 3 * k; p.flap += .8f * q; p.leaf += 1.2f * k;
	}
	float h = sstep(3.0f, 3.12f, c) * (1 - sstep(3.6f, 3.85f, c)); // sacode para acordar
	p.hyaw = p.hyaw * (1 - h) + .55f * h * sinf((c - 3) * 31);
	p.hroll *= 1 - h; p.hpitch *= 1 - h; p.head.x *= 1 - h;
	float fecha = sstep(3.0f, 3.6f, c); p.grip[0] += (1 - p.grip[0]) * fecha; p.grip[1] = p.grip[0]; p.flap *= 1 - fecha;
	p.dizzy = c < 3.03f ? dir : 0; p.eye = c < 3.6f ? 0 : 1; p.mouth = c < 3.03f ? .5f : 0;
	p.stars = dir * sstep(.1f, .4f, c) * (1 - sstep(3.05f, 3.35f, c));
	return p;
}

// Monta os ossos direto; o programa usa este esqueleto se o modelo tiver "wing_1.L"
#define ASA 9.f // cada um dos três pedaços
#define CRISTA 6.f // cada um dos dois pedaços
static void a_build(Scene *s, Pose p, float yaw) {
	memset(s, 0, sizeof *s);
	s->ps = p;
	M R = mm(rx(p.tumble), mm(ry(yaw), rz(p.roll)));
	V c = v(0, 15, 0), co = sub(c, mv(rx(p.tumble), c)), o = v(0, p.yoff, 0);
	V up = sub(p.chest, p.pelvis);
	M B = eixos(up, v(1, 0, 0));
	s->pel = GW(p.pelvis); s->chest = GW(p.chest);
	s->o[O_HIPS] = GO(B, p.pelvis); s->o[O_CHEST] = GO(B, p.chest);
	// o pescoço estica do peito até a cabeça
	V nb = add(p.chest, mv(B, v(0, 3, 0))), n = sub(p.head, nb);
	M N = eixos(n, v(1, 0, 0)); N.c[1] = n; s->o[O_NECK] = GO(N, nb);
	for (int i = 0; i < 2; i++) {
		float sx = i ? -1 : 1, g = p.grip[i];
		Osso *q = &s->o[O_WING + i * 3];
		V w = add(p.chest, mv(B, v(sx * mixf(7.5f, 9, g), 1, -1.5f)));
		// aberta: para o lado, com a borda da frente para a frente. Fechada: deitada no
		// lado do corpo, com a ponta sobre a cauda e a borda da frente para baixo
		V fs = norm(add(mul(norm(up), -.8f), v(sx * -.05f, 0, -.65f))), fb = norm(add(v(0, 0, .8f), mul(norm(up), -.65f)));
		for (int k = 0; k < 3; k++) {
			static const float coracao[3] = {.75f, -.95f, -2.3f}; // sobe do ombro e desce pela ponta, de frente para quem olha
			float a = p.flap * (1 - .35f * k) + .12f - .1f * k + p.heart * coracao[k]; // a ponta atrasa na batida
			V y = norm(mixv(v(sx * cosf(a), sinf(a), -.12f * k), fs, g)), b = norm(mixv(mixv(v(0, p.tilt, 1), v(-sx * sinf(a), cosf(a), .25f), p.heart), fb, g));
			M A = eixos(y, b); // x = a borda da frente
			float l = 1 - .22f * g; // fechada, as penas se encaixam: a asa encurta e estreita
			A.c[1] = mul(A.c[1], l); A.c[0] = mul(A.c[0], 1 - .35f * g);
			q[k] = GO(A, w); w = add(w, mul(A.c[1], ASA));
		}
		V j = add(p.pelvis, mv(B, v(sx * 4.5f, -4, 2))), f = p.foot[2 + i];
		s->o[O_ARM + i * 9 + 6] = GO(eixos(sub(f, j), v(1, 0, 0)), j);
		float voa = sstep(5, 9, f.y); // no ar, os dedos apontam para trás
		s->o[O_ARM + i * 9 + 8] = GO(eixos(norm(mixv(v(0, 0, 1), v(0, -1, -.35f), voa)), v(1, 0, 0)), f);
	}
	V q = add(p.pelvis, mv(B, v(0, -4, -5)));
	float side = p.tail_side, upa = p.tail_up;
	for (int i = 0; i < 4; i++) {
		V d = v(sinf(side) * cosf(upa), sinf(upa), -cosf(side) * cosf(upa)), n = add(q, mul(d, 7.5f));
		if (n.y + p.yoff < 2.2f) n.y = 2.2f - p.yoff;
		s->o[O_TAIL + i] = GO(eixos(sub(n, q), v(1, 0, 0)), q);
		q = n; side += p.tail_side * .15f; upa += .03f;
	}
	cabeca(s, p, R, GW(p.head));
}
