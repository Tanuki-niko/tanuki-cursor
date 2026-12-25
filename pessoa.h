// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Esqueleto e poses de quem anda em pé (gente). As mesmas ações de pose.h, com
// os mesmos tempos. Em Pose, foot[0] e foot[1] são as mãos.
#pragma once
#include "pose.h"

static Pose g_stand(void) {
	Pose p = {0};
	p.pelvis = v(0, 18.5f, 0); p.chest = v(0, 28, 0); p.head = v(0, 42, 1);
	p.foot[0] = v(15.5f, 17, 3); p.foot[1] = v(-15.5f, 17, 3);
	p.foot[2] = v(4, 3.6f, 0); p.foot[3] = v(-4, 3.6f, 0);
	p.tail_up = .75f; p.tail_side = .5f; p.eye = 1; p.grip[0] = p.grip[1] = .5f;
	return p;
}
static Pose g_sitp(void) { // no chão, pernas para a frente
	Pose p = g_stand();
	p.pelvis = v(0, 8.5f, -3); p.chest = v(0, 18.5f, -3); p.head = v(0, 32.5f, -1);
	p.foot[0] = v(14.5f, 9.5f, 6); p.foot[1] = v(-14.5f, 9.5f, 6);
	p.foot[2] = v(6, 4, 11); p.foot[3] = v(-6, 4, 11);
	p.upright = 1; p.tail_up = .55f; p.tail_side = .8f;
	return p;
}
static Pose g_sleepp(void) {
	Pose p = g_sitp();
	p.chest = v(1, 17.5f, -1.5f); p.head = v(3.5f, 29, 3);
	p.hroll = -.22f; p.hpitch = .3f; p.hyaw = .1f;
	p.foot[0] = v(10, 8, 9); p.foot[1] = v(-10, 8, 9);
	p.tail_up = .02f; p.tail_side = 1.25f; p.tail_curl = .45f; p.eye = 0; p.zzz = 1; p.grip[0] = p.grip[1] = .75f;
	return p;
}
static Pose g_walk(float t) {
	Pose p = g_stand();
	for (int i = 0; i < 2; i++) {
		float a = (t + .5f * i) * TAU;
		p.foot[2 + i].z += 5.5f * cosf(a); p.foot[2 + i].y += 3.5f * fmaxf(0, -sinf(a));
		p.foot[i].z -= 5.5f * cosf(a); p.foot[i].y += .8f * fabsf(cosf(a));
	}
	p.yoff = -.7f * cosf(2 * t * TAU);
	p.chest.z += 1; p.head.z += 1.5f;
	p.head.x = .8f * sinf(t * TAU); p.hroll = .05f * sinf(t * TAU);
	p.tail_side = .35f * sinf(t * TAU); p.leaf = .2f * sinf(2 * t * TAU);
	return p;
}
static Pose g_run(float t) { // braços para trás, como ninja
	Pose p = g_stand();
	float g = sinf(2 * t * TAU);
	p.chest = v(0, 26, 5); p.head = v(0, 39, 9); p.hpitch = -.05f;
	for (int i = 0; i < 2; i++) {
		float a = (t + .5f * i) * TAU, sx = i ? -1 : 1;
		p.foot[2 + i].z += 9.5f * cosf(a) - 1; p.foot[2 + i].y += 6.5f * fmaxf(0, -sinf(a));
		p.foot[i] = v(sx * 15, 27 + 1.5f * g, -11);
	}
	p.yoff = 1.5f + 1.5f * g;
	p.grip[0] = p.grip[1] = .3f;
	p.mouth = .8f; p.tail_up = .3f + .15f * g; p.tail_side = .2f * sinf(t * TAU); p.leaf = -.5f + .2f * g;
	return p;
}
static Pose g_idle(float t) {
	Pose p = g_stand();
	float b = sinf(t * TAU);
	p.chest.y += .3f * b; p.head.y += .6f * b;
	p.foot[0].y += .5f * b; p.foot[1].y += .5f * b;
	p.tail_side += .3f * sinf(2 * t * TAU); p.leaf = .12f * b;
	return p;
}
static Pose g_sit(float t) {
	Pose p = g_sitp();
	float b = sinf(t * TAU);
	p.chest.y += .4f * b; p.head.y += .7f * b;
	p.tail_side += .25f * sinf(2 * t * TAU);
	p.foot[2].x += .8f * sinf(2 * t * TAU); p.foot[3].x += .8f * sinf(2 * t * TAU); // balança os pés
	p.hroll = .08f * b; p.leaf = .12f * b;
	p.eye = 1 - sstep(.75f, .775f, t) * (1 - sstep(.79f, .82f, t));
	return p;
}
// muitos cliques seguidos: pula de alegria acenando com as duas mãos
static Pose g_drum(float t) {
	Pose p = g_stand();
	float h = fabsf(sinf(t * TAU)), w = cosf(t * TAU);
	p.yoff = 6 * h; p.grip[0] = .5f - .5f * h; p.grip[1] = .5f - .5f * h; // abre no alto
	p.foot[0] = v(20, 40 + 3 * w, 5); p.foot[1] = v(-20, 40 - 3 * w, 5);
	p.foot[2].x += 1.5f * h; p.foot[3].x -= 1.5f * h; p.foot[2].y -= 1.5f * h; p.foot[3].y += 1.5f * h;
	p.hroll = .13f * w; p.mouth = 1; p.leaf = .5f * w; p.tail_side = .8f * w; p.tail_up = .8f;
	return p;
}
static Pose g_nap(float t) {
	Pose p = g_sleepp();
	float b = sinf(t * TAU);
	p.chest.y += .6f * b; p.head.y += .8f * b; p.hpitch += .04f * b;
	return p;
}
static Pose g_ballp(void) { // cambalhota, abraçando os joelhos
	Pose p = g_stand();
	p.pelvis = v(0, 10, -5); p.chest = v(0, 18, -3); p.head = v(0, 20, 5);
	p.hpitch = .8f; p.eye = 0;
	p.foot[0] = v(9, 9, 6); p.foot[1] = v(-9, 9, 6);
	p.foot[2] = v(5, 5, 7); p.foot[3] = v(-5, 5, 7);
	p.tail_up = .1f; p.tail_side = .9f; p.tail_curl = .75f; p.upright = 0; p.grip[0] = p.grip[1] = 1;
	return p;
}
// À toa, em segundos: espreguiça com os braços para o alto e boceja
static Pose g_stretch(float c) {
	Pose a = g_sitp(), b = g_sitp();
	float y = sstep(.7f, 1.15f, c) * (1 - sstep(2.1f, 2.5f, c)); // bocejo
	float tr = .35f * y * sinf(c * 38);                        // tremidinha
	b.chest.y += 1.5f; b.head = v(0, 34.5f, -2);
	b.foot[0] = v(15 + tr, 43 + 2 * y, 0); b.foot[1] = v(-15 + tr, 43 + 2 * y, 0);
	b.foot[2].z += 2; b.foot[3].z += 2;
	b.hpitch = -.1f - .15f * y; b.hroll = .1f * y; b.leaf = -.5f * y; b.tail_up = .9f; b.grip[0] = b.grip[1] = 1 - y;
	Pose p = lerp(a, b, sstep(.05f, .6f, c) * (1 - sstep(2.65f, 3.2f, c)));
	p.mouth = 1.3f * y; p.eye = 1 - sstep(.5f, .75f, c) * (1 - sstep(2.5f, 2.7f, c));
	return p;
}
// À toa: coça a orelha e penteia o cabelo com a mãozona, de cima para baixo.
// lado é a mão usada (1 ou -1): a que está virada para quem olha
static Pose g_wash(float c, float lado) {
	Pose p = g_sitp();
	V *hand = &p.foot[lado > 0 ? 0 : 1];
	float on = sstep(.1f, .5f, c) * (1 - sstep(3.7f, 4.1f, c));
	float r = .5f + .5f * cosf((c - .6f) * TAU / .8f); // 1 na orelha, 0 na bochecha
	*hand = mixv(*hand, v(lado * (20 + 1.5f * r), 28 + 9 * r, 7), on);
	p.hroll = -lado * on * (.1f + .12f * (1 - r)); p.hyaw = lado * on * .2f;
	p.head.x = lado * on * 1.2f; p.grip[lado > 0 ? 0 : 1] = .5f - .25f * on;
	p.eye = on > .5f ? 0 : 1; p.leaf = .2f * on * r; p.tail_side += .2f * sinf(c * 3);
	return p;
}
// Confusa, em segundos: cambaleia, cai sentada, fica zonza e sacode a cabeça.
// dir é o sentido em que ela girou (1 ou -1).
static Pose g_dizzy(float c, float dir) {
	Pose a = g_stand();
	float w = sinf(c * 8.5f) * dir, w2 = sinf(c * 8.5f + 1.2f) * dir;
	a.roll = .2f * w; a.chest.x = 1.5f * w; a.head.x = 4 * w;
	a.hroll = -.3f * w2; a.hyaw = .25f * w;
	a.foot[0] = v(18, 24 + 4 * w, 2); a.foot[1] = v(-18, 24 - 4 * w, 2);
	a.foot[2].x += 2 * w; a.foot[2].y += 3 * fmaxf(0, w); a.foot[3].x += 2 * w; a.foot[3].y += 3 * fmaxf(0, -w);
	a.tail_side = .7f * w2; a.grip[0] = a.grip[1] = .1f;
	Pose b = g_sitp();
	float o = c * 4.6f * dir, ox = sinf(o), oz = cosf(o);
	b.chest.x = 1.5f * ox; b.chest.z += oz;
	b.head.x = 4 * ox; b.head.z += 2 * oz; b.head.y -= 1 + .8f * oz;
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
	p.leaf += .8f * h * cosf((c - 3) * 31);
	p.dizzy = c < 3.03f ? dir : 0; p.eye = c < 3.6f ? 0 : 1;
	p.stars = dir * sstep(.1f, .4f, c) * (1 - sstep(3.05f, 3.35f, c));
	return p;
}


// Monta os ossos direto; o programa usa este esqueleto se o modelo tiver "hand.L"
static void g_build(Scene *s, Pose p, float yaw) {
	memset(s, 0, sizeof *s);
	s->ps = p;
	M R = mm(rx(p.tumble), mm(ry(yaw), rz(p.roll)));
	V c = v(0, 15, 0); // centro da cambalhota
	V co = sub(c, mv(rx(p.tumble), c)), o = v(0, p.yoff, 0);
#define GW(q) add(co, mv(R, add(q, o)))
#define GO(m_, q) (Osso){mm(R, m_), GW(q)}
	V up = norm(sub(p.chest, p.pelvis)), rt = norm(cross(up, v(0, 0, 1)));
	M B = {{rt, up, cross(rt, up)}};
	s->pel = GW(p.pelvis); s->chest = GW(p.chest);
	s->o[O_HIPS] = GO(B, p.pelvis); s->o[O_CHEST] = GO(B, p.chest);
	for (int i = 0; i < 2; i++) {
		float sx = i ? -1 : 1, g = p.grip[i];
		Osso *q = &s->o[O_ARM + i * 9];
		V sh = add(p.chest, mv(B, v(sx * 4.6f, -1.2f, 0))), h = p.foot[i], d = norm(sub(h, sh));
		V k = norm(v(sx * .45f, .5f, .8f)); // as costas da mão ficam para fora e para a frente
		V kb = norm(sub(k, mul(d, dot(k, d))));
		M A = {{mul(cross(d, kb), -sx), d, kb}}; // x é sempre o lado do polegar
		q[0] = GO(A, sh); q[1] = GO(A, h);
		// na magia o pulso dobra: dedos para cima, palma para a frente
		float mg = i ? 0 : p.magic;
		V y = norm(mixv(d, v(.25f, 1, 0), mg)), z = mixv(k, v(0, .1f, -1), mg);
		z = norm(sub(z, mul(y, dot(z, y))));
		M H = {{mul(cross(y, z), -sx), y, z}};
		q[2] = GO(H, h);
		// duas partes dos dedos; nem aberta a mão fica reta
		float a = -.05f - 1.3f * g, b = a - .42f - 1.4f * g;
		V f1 = v(0, 3.7f, .6f), f2 = add(f1, v(0, 4 * cosf(a), 4 * sinf(a)));
		q[3] = GO(mm(H, rx(a)), add(h, mv(H, f1))); q[4] = GO(mm(H, rx(b)), add(h, mv(H, f2)));
		// polegar: para o lado quando aberta, por cima dos dedos quando fechada
		V t = norm(mixv(v(.85f, .55f, -.25f), v(-.55f, .62f, -.65f), g)), tz = norm(sub(v(0, 0, 1), mul(t, t.z)));
		q[5] = GO(mm(H, ((M){{cross(t, tz), t, tz}})), add(h, mv(H, mixv(v(3.9f, -.8f, -.6f), v(4.4f, .4f, -2.6f), g))));
		// perna
		V j = add(p.pelvis, v(sx * 3.6f, -3, 0)), f = p.foot[2 + i], n = mixv(j, f, .5f);
		n.z += 1; n.y += 1.5f * p.upright;
		V toe = mixv(v(0, -.3f, 3), v(0, 2.8f, .6f), p.upright), pt[4] = {j, n, f, add(f, toe)};
		for (int l = 0; l < 3; l++) {
			V e = norm(sub(pt[l + 1], pt[l])), x = norm(sub(v(1, 0, 0), mul(e, e.x)));
			q[6 + l] = GO(((M){{x, e, cross(x, e)}}), pt[l]);
		}
	}
	// rabo, para quem tiver
	V q = add(p.pelvis, v(0, 0, -5));
	float side = p.tail_side, upa = p.tail_up;
	for (int i = 0; i < 4; i++) {
		V d = v(sinf(side) * cosf(upa), sinf(upa), -cosf(side) * cosf(upa)), n = add(q, mul(d, 7.5f));
		if (n.y < 5.5f) n.y = 5.5f;
		V e = norm(sub(n, q)), x = norm(sub(v(1, 0, 0), mul(e, e.x)));
		s->o[O_TAIL + i] = GO(((M){{x, e, cross(x, e)}}), q);
		q = n; side += p.tail_curl + p.tail_side * .12f; upa += .22f;
	}
	// cabeça e o que balança em cima dela
	s->hc = GW(p.head);
	s->hm = mm(R, mm(ry(p.hyaw), mm(rx(p.hpitch), rz(p.hroll))));
	s->lc = add(s->hc, mv(s->hm, v(0, 13.6f, 1)));
	s->lm = mm(s->hm, mm(rz(p.leaf * .45f), rx(-p.leaf * .4f)));
	s->o[O_HEAD] = (Osso){s->hm, s->hc}; s->o[O_HAT] = (Osso){s->lm, s->lc};
	s->magic = GW(add(p.chest, v(5, 3, 25)));
}
