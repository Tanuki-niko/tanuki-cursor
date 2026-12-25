// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Esqueleto e poses da Hanako.
#pragma once
#include <math.h>
#include <string.h>

typedef struct { float x, y, z; } V;
static V v(float x, float y, float z) { return (V){x, y, z}; }
static V add(V a, V b) { return v(a.x + b.x, a.y + b.y, a.z + b.z); }
static V sub(V a, V b) { return v(a.x - b.x, a.y - b.y, a.z - b.z); }
static V mul(V a, float s) { return v(a.x * s, a.y * s, a.z * s); }
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float len(V a) { return sqrtf(dot(a, a)); }
static V norm(V a) { return mul(a, 1.f / (len(a) + 1e-9f)); }
static V cross(V a, V b) {
	return v(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static V mixv(V a, V b, float t) { return add(mul(a, 1 - t), mul(b, t)); }
static float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static float sstep(float a, float b, float x) {
	x = clampf((x - a) / (b - a), 0, 1);
	return x * x * (3 - 2 * x);
}

typedef struct { V c[3]; } M; // colunas = eixos locais
static V mv(M m, V p) { return add(add(mul(m.c[0], p.x), mul(m.c[1], p.y)), mul(m.c[2], p.z)); }
static M mm(M a, M b) { return (M){{mv(a, b.c[0]), mv(a, b.c[1]), mv(a, b.c[2])}}; }
static M ry(float a) { float c = cosf(a), s = sinf(a); return (M){{{c, 0, -s}, {0, 1, 0}, {s, 0, c}}}; }
static M rx(float a) { float c = cosf(a), s = sinf(a); return (M){{{1, 0, 0}, {0, c, s}, {0, -s, c}}}; }
static M rz(float a) { float c = cosf(a), s = sinf(a); return (M){{{c, s, 0}, {-s, c, 0}, {0, 0, 1}}}; }

// ---------- pose: tudo em unidades do modelo, z = frente, y = cima ----------
typedef struct {
	V pelvis, chest, head;       // articulações
	float hyaw, hpitch, hroll;   // cabeça
	V foot[4];                   // 0/1 mãos (dir/esq), 2/3 pés
	float tail_up, tail_side, tail_curl;
	float eye;                   // 1 aberto, 0 fechado
	float dizzy, mouth, upright; // olhos em espiral, boca, pontas dos pés para cima
	float leaf;                  // balanço da antena de cabelo
	float roll;                  // rolagem do corpo todo
	float yoff;
	float bend;                  // quanto a traseira atrasa nas curvas
	float zzz, stars;
	float tumble;                // bolinha rolando
	float magic;                 // círculo mágico
	float grip[2];               // mãos: 0 abertas, 1 fechadas
} Pose;
#define NP ((int)(sizeof(Pose) / sizeof(float)))

static Pose lerp(Pose a, Pose b, float t) {
	float *x = (float *)&a, *y = (float *)&b;
	for (int i = 0; i < NP; i++) x[i] += (y[i] - x[i]) * t;
	return a;
}

static const float TAU = 6.2831853f;
static Pose stand(void) {
	Pose p = {0};
	p.pelvis = v(0, 18.5f, 0); p.chest = v(0, 28, 0); p.head = v(0, 42, 1);
	p.foot[0] = v(15.5f, 17, 3); p.foot[1] = v(-15.5f, 17, 3);
	p.foot[2] = v(4, 3.6f, 0); p.foot[3] = v(-4, 3.6f, 0);
	p.tail_up = .75f; p.tail_side = .5f; p.eye = 1; p.grip[0] = p.grip[1] = .5f;
	return p;
}
static Pose sitp(void) { // no chão, pernas para a frente
	Pose p = stand();
	p.pelvis = v(0, 8.5f, -3); p.chest = v(0, 18.5f, -3); p.head = v(0, 32.5f, -1);
	p.foot[0] = v(14.5f, 9.5f, 6); p.foot[1] = v(-14.5f, 9.5f, 6);
	p.foot[2] = v(6, 4, 11); p.foot[3] = v(-6, 4, 11);
	p.upright = 1; p.tail_up = .55f; p.tail_side = .8f;
	return p;
}
static Pose sleepp(void) {
	Pose p = sitp();
	p.chest = v(1, 17.5f, -1.5f); p.head = v(3.5f, 29, 3);
	p.hroll = -.22f; p.hpitch = .3f; p.hyaw = .1f;
	p.foot[0] = v(10, 8, 9); p.foot[1] = v(-10, 8, 9);
	p.tail_up = .02f; p.tail_side = 1.25f; p.tail_curl = .45f; p.eye = 0; p.zzz = 1; p.grip[0] = p.grip[1] = .75f;
	return p;
}
static Pose walk(float t) {
	Pose p = stand();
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
static Pose run(float t) { // braços para trás, como ninja
	Pose p = stand();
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
static Pose idle(float t) {
	Pose p = stand();
	float b = sinf(t * TAU);
	p.chest.y += .3f * b; p.head.y += .6f * b;
	p.foot[0].y += .5f * b; p.foot[1].y += .5f * b;
	p.tail_side += .3f * sinf(2 * t * TAU); p.leaf = .12f * b;
	return p;
}
static Pose sit(float t) {
	Pose p = sitp();
	float b = sinf(t * TAU);
	p.chest.y += .4f * b; p.head.y += .7f * b;
	p.tail_side += .25f * sinf(2 * t * TAU);
	p.foot[2].x += .8f * sinf(2 * t * TAU); p.foot[3].x += .8f * sinf(2 * t * TAU); // balança os pés
	p.hroll = .08f * b; p.leaf = .12f * b;
	p.eye = 1 - sstep(.75f, .775f, t) * (1 - sstep(.79f, .82f, t));
	return p;
}
// muitos cliques seguidos: pula de alegria acenando com as duas mãos
static Pose drum(float t) {
	Pose p = stand();
	float h = fabsf(sinf(t * TAU)), w = cosf(t * TAU);
	p.yoff = 6 * h; p.grip[0] = .5f - .5f * h; p.grip[1] = .5f - .5f * h; // abre no alto
	p.foot[0] = v(20, 40 + 3 * w, 5); p.foot[1] = v(-20, 40 - 3 * w, 5);
	p.foot[2].x += 1.5f * h; p.foot[3].x -= 1.5f * h; p.foot[2].y -= 1.5f * h; p.foot[3].y += 1.5f * h;
	p.hroll = .13f * w; p.mouth = 1; p.leaf = .5f * w; p.tail_side = .8f * w; p.tail_up = .8f;
	return p;
}
static Pose nap(float t) {
	Pose p = sleepp();
	float b = sinf(t * TAU);
	p.chest.y += .6f * b; p.head.y += .8f * b; p.hpitch += .04f * b;
	return p;
}
static Pose ballp(void) { // cambalhota, abraçando os joelhos
	Pose p = stand();
	p.pelvis = v(0, 10, -5); p.chest = v(0, 18, -3); p.head = v(0, 20, 5);
	p.hpitch = .8f; p.eye = 0;
	p.foot[0] = v(9, 9, 6); p.foot[1] = v(-9, 9, 6);
	p.foot[2] = v(5, 5, 7); p.foot[3] = v(-5, 5, 7);
	p.tail_up = .1f; p.tail_side = .9f; p.tail_curl = .75f; p.upright = 0; p.grip[0] = p.grip[1] = 1;
	return p;
}
// À toa, em segundos: espreguiça com os braços para o alto e boceja
#define STRETCHLEN 3.4f
static Pose stretch(float c) {
	Pose a = sitp(), b = sitp();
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
#define WASHLEN 4.2f
static Pose wash(float c, float lado) {
	Pose p = sitp();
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
#define DIZZYLEN 3.9f
static Pose dizzy(float c, float dir) {
	Pose a = stand();
	float w = sinf(c * 8.5f) * dir, w2 = sinf(c * 8.5f + 1.2f) * dir;
	a.roll = .2f * w; a.chest.x = 1.5f * w; a.head.x = 4 * w;
	a.hroll = -.3f * w2; a.hyaw = .25f * w;
	a.foot[0] = v(18, 24 + 4 * w, 2); a.foot[1] = v(-18, 24 - 4 * w, 2);
	a.foot[2].x += 2 * w; a.foot[2].y += 3 * fmaxf(0, w); a.foot[3].x += 2 * w; a.foot[3].y += 3 * fmaxf(0, -w);
	a.tail_side = .7f * w2; a.grip[0] = a.grip[1] = .1f;
	Pose b = sitp();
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

// ---------- geometria ----------
#define NPRIM 18
// a ordem importa: o shader usa o índice para achar o braço, a perna e o rabo
enum { COAT, FLUFF, GLOVE, SKIN, BOOT, TAIL };
typedef struct { V a, b; float ra, rb; int mat; float blend; } Prim; // cone arredondado
typedef struct {
	Prim p[NPRIM]; int n;
	V hc; M hm, lm; V lc;           // cabeça e antena
	V pel, chest; M bm;             // tronco: x = direita, y = da cintura ao pescoço
	V hand[2]; M hf[2];             // mãos: x = polegar, y = dedos, z = costas
	V magic;                        // centro do círculo mágico
	Pose ps;
} Scene;

static void cap(Scene *s, V a, V b, float ra, float rb, int mat, float blend) {
	s->p[s->n++] = (Prim){a, b, ra, rb, mat, blend};
}
static void build(Scene *s, Pose p, float yaw) {
	memset(s, 0, sizeof *s);
	s->ps = p;
	M R = mm(rx(p.tumble), mm(ry(yaw), rz(p.roll)));
	V c = v(0, 15, 0); // centro da cambalhota
	V co = sub(c, mv(rx(p.tumble), c));
	V o = v(0, p.yoff, 0);
#define W(q) add(co, mv(R, add(q, o)))
	V up = norm(sub(p.chest, p.pelvis)), rt = norm(cross(up, v(0, 0, 1)));
	M B = {{rt, up, cross(rt, up)}};
	s->pel = W(p.pelvis); s->chest = W(p.chest); s->bm = mm(R, B);
	for (int i = 0; i < 2; i++) { // 3 peças por braço; a mão é montada no shader
		float sx = i ? -1 : 1;
		V sh = add(p.chest, mv(B, v(sx * 4.6f, -1.2f, 0))), h = p.foot[i], d = norm(sub(h, sh));
		V k = norm(v(sx * .45f, .5f, .8f)); // as costas da mão ficam para fora e para a frente
		// na magia o pulso dobra: dedos para cima, palma para a frente
		float mg = i ? 0 : p.magic;
		V y = norm(mixv(d, v(.25f, 1, 0), mg)), z = mixv(k, v(0, .1f, -1), mg);
		z = norm(sub(z, mul(y, dot(z, y))));
		V x = mul(cross(y, z), -sx); // lado do polegar
		cap(s, W(sh), W(sub(h, mul(d, 6))), 2.7f, 4.6f, COAT, 1.5f);
		cap(s, W(sub(h, mul(d, 5))), W(sub(h, mul(d, 4.4f))), 4.7f, 4.7f, FLUFF, .8f);
		cap(s, W(sub(h, mul(d, 4))), W(sub(h, mul(d, 1))), 3.3f, 3.5f, GLOVE, .5f);
		s->hand[i] = W(h); s->hf[i] = (M){{mv(R, x), mv(R, y), mv(R, z)}};
	}
	for (int i = 0; i < 2; i++) { // 4 peças por perna
		float sx = i ? -1 : 1;
		V j = add(p.pelvis, v(sx * 3.6f, -3, 0)), f = p.foot[2 + i], knee = mixv(j, f, .5f);
		knee.z += 1; knee.y += 1.5f * p.upright;
		V toe = mixv(v(0, -.3f, 3), v(0, 2.8f, .6f), p.upright), sn = norm(sub(f, knee));
		cap(s, W(j), W(knee), 2.7f, 2.6f, SKIN, .5f);
		cap(s, W(add(knee, mul(sn, 3.2f))), W(f), 3.4f, 3.3f, BOOT, .3f);
		cap(s, W(f), W(add(f, toe)), 3.4f, 3.3f, BOOT, 1.5f);
		V pom = add(sub(f, mul(sn, 2.2f)), mul(norm(sub(toe, mul(sn, dot(toe, sn)))), 3.7f));
		cap(s, W(pom), W(add(pom, v(0, .01f, 0))), 1.8f, 1.8f, FLUFF, .2f);
	}
	// rabo grande e felpudo de lobo: preto, com a ponta branca
	V q = add(p.pelvis, v(0, 0, -5));
	static const float tr[5] = {2.6f, 5.2f, 6.6f, 4.6f, .5f};
	float side = p.tail_side, upa = p.tail_up;
	for (int i = 0; i < 4; i++) {
		V d = v(sinf(side) * cosf(upa), sinf(upa), -cosf(side) * cosf(upa));
		V n = add(q, mul(d, 7.5f));
		if (n.y < 5.5f) n.y = 5.5f;
		cap(s, W(q), W(n), tr[i], tr[i + 1], TAIL, 3);
		q = n; side += p.tail_curl + p.tail_side * .12f; upa += .22f;
	}
	// cabeça
	s->hc = W(p.head);
	s->hm = mm(R, mm(ry(p.hyaw), mm(rx(p.hpitch), rz(p.hroll))));
	s->lc = add(s->hc, mv(s->hm, v(0, 13.6f, 1)));
	s->lm = mm(s->hm, mm(rz(p.leaf * .45f), rx(-p.leaf * .4f)));
	s->magic = W(add(p.chest, v(5, 3, 25)));
}
