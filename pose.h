// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Esqueleto e poses do tanuki.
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
static float mixf(float a, float b, float t) { return a + (b - a) * t; }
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
	V foot[4];                   // 0/1 dianteiras (dir/esq), 2/3 traseiras
	float tail_up, tail_side, tail_curl;
	float eye;                   // 1 aberto, 0 fechado
	float dizzy, mouth, upright; // olhos em x, boca, quanto está em pé
	float leaf;                  // balanço da folha
	float roll;                  // rolagem do corpo todo
	float yoff;
	float bend;                  // quanto a traseira atrasa nas curvas
	float zzz, stars;            // zzz negativo: notas de música
	float tumble;                // bolinha rolando
	float lift, lspin;           // folha flutuando e girando
	float magic, grip[2];        // só gente: círculo mágico; mãos (nas aves, asas), 0 abertas e 1 fechadas
	float flap, tilt;            // só aves: ângulo das asas; quanto elas se viram para a frente
	float crest, heart, fluff;   // só a calopsita: crista, asas em coração, penas arrepiadas
} Pose;
#define NP ((int)(sizeof(Pose) / sizeof(float)))

static Pose lerp(Pose a, Pose b, float t) {
	float *x = (float *)&a, *y = (float *)&b;
	for (int i = 0; i < NP; i++) x[i] += (y[i] - x[i]) * t;
	return a;
}

static Pose stand(void) {
	Pose p = {0};
	p.pelvis = v(0, 18, -11); p.chest = v(0, 18.5, 9); p.head = v(0, 32, 18);
	p.foot[0] = v(8, 4, 12); p.foot[1] = v(-8, 4, 12);
	p.foot[2] = v(8, 4, -12); p.foot[3] = v(-8, 4, -12);
	p.tail_up = .25f; p.eye = 1;
	return p;
}
static Pose sitp(void) {
	Pose p = stand();
	p.pelvis = v(0, 14, -7); p.chest = v(0, 23, 3); p.head = v(0, 38, 9);
	p.foot[0] = v(5.5f, 4, 11); p.foot[1] = v(-5.5f, 4, 11);
	p.foot[2] = v(12, 4, 5); p.foot[3] = v(-12, 4, 5);
	p.tail_up = -.15f; p.tail_side = .7f;
	return p;
}
static Pose upright(void) {
	Pose p = sitp();
	p.pelvis = v(0, 14, -3); p.chest = v(0, 25, -3); p.head = v(0, 41, 1);
	p.foot[0] = v(15, 22, 9); p.foot[1] = v(-15, 22, 9);
	p.foot[2] = v(11, 4.5f, 12); p.foot[3] = v(-11, 4.5f, 12);
	p.upright = 1; p.tail_up = -.1f; p.tail_side = 1;
	return p;
}
static Pose sleepp(void) {
	Pose p = stand();
	p.pelvis = v(0, 11.5f, -10); p.chest = v(0, 11.5f, 5); p.head = v(3, 13, 16);
	p.hroll = .16f; p.hyaw = .3f; p.hpitch = .12f;
	p.foot[0] = v(9, 3.8f, 15); p.foot[1] = v(-9, 3.8f, 14);
	p.foot[2] = v(12, 3.8f, -5); p.foot[3] = v(-12, 3.8f, -5);
	p.tail_up = -.12f; p.tail_side = 1.5f; p.tail_curl = .75f; p.eye = 0; p.zzz = 1;
	return p;
}
static const float TAU = 6.2831853f;

static Pose walk(float t) {
	Pose p = stand();
	static const float ph[4] = {0, .5f, .55f, .05f};
	for (int i = 0; i < 4; i++) {
		float a = (t + ph[i]) * TAU;
		p.foot[i].z += 6.5f * cosf(a);
		p.foot[i].y += 4.5f * fmaxf(0, -sinf(a));
	}
	p.yoff = .9f * cosf(2 * t * TAU);
	p.head.x = 1.0f * sinf(t * TAU); p.hroll = .06f * sinf(t * TAU);
	p.head.y += .7f * sinf(2 * t * TAU);
	p.pelvis.x = 1.2f * sinf(t * TAU);
	p.tail_side = .35f * sinf(t * TAU); p.leaf = .2f * sinf(2 * t * TAU);
	return p;
}
static Pose run(float t) {
	Pose p = stand();
	float g = sinf(t * TAU), c = cosf(t * TAU);
	p.foot[0].z += 1 + 11 * c;  p.foot[0].y += 7 * fmaxf(0, -g);
	p.foot[1].z += 1 + 11 * cosf(t * TAU - .6f); p.foot[1].y += 7 * fmaxf(0, -sinf(t * TAU - .6f));
	p.foot[2].z += -1 - 11 * c; p.foot[2].y += 7 * fmaxf(0, g);
	p.foot[3].z += -1 - 11 * cosf(t * TAU - .6f); p.foot[3].y += 7 * fmaxf(0, sinf(t * TAU - .6f));
	p.yoff = 2 + 2.5f * g;
	p.pelvis.y += 2 * c; p.chest.y -= 2 * c;
	p.head = v(0, 29 - 1.5f * c, 21); p.hpitch = -.08f + .08f * c;
	p.tail_up = .3f + .25f * sinf(t * TAU + .8f); p.leaf = -.5f + .25f * g;
	return p;
}
static Pose idle(float t) {
	Pose p = stand();
	float b = sinf(t * TAU);
	p.chest.y += .4f * b; p.head.y += .7f * b;
	p.tail_side = .45f * sinf(2 * t * TAU); p.leaf = .12f * b;
	return p;
}
static Pose sit(float t) {
	Pose p = sitp();
	float b = sinf(t * TAU);
	p.chest.y += .5f * b; p.head.y += .8f * b;
	p.tail_side += .3f * sinf(2 * t * TAU);
	p.hroll = .10f * sinf(t * TAU); p.leaf = .12f * b;
	p.eye = 1 - sstep(.75f, .775f, t) * (1 - sstep(.79f, .82f, t));
	return p;
}
// muitos cliques seguidos: pula de alegria no lugar, abanando o rabo e balançando a cabeça
static Pose joy(float t) {
	Pose p = stand();
	float h = fabsf(sinf(t * TAU)), w = cosf(t * TAU), k = 1 - sstep(0, .45f, h); // altura, lado, amassado no chão
	p.yoff = 6.5f * h;
	p.pelvis.y -= 2.5f * k; p.chest.y += 3 * h - 3 * k; p.head.y += 4 * h - 4 * k; p.head.x = 1.5f * w;
	for (int i = 0; i < 4; i++) { // no ar, as patas se abrem
		float sx = i % 2 ? -1 : 1, sz = i < 2 ? 1 : -1;
		p.foot[i].x += sx * 1.5f * h; p.foot[i].z += sz * 2.5f * h; p.foot[i].y += (i < 2 ? 3 : -.5f) * h;
	}
	p.hroll = .2f * w; p.hpitch = -.12f * h; p.bend = .12f * w;
	p.tail_up = .7f; p.tail_side = .8f * w;
	p.mouth = 1; p.eye = 0; p.leaf = .5f * h - .2f;
	return p;
}
static Pose nap(float t) {
	Pose p = sleepp();
	float b = sinf(t * TAU);
	p.pelvis.y += .7f * b; p.chest.y += .7f * b; p.head.y += .35f * b;
	return p;
}
static Pose ballp(void) { // enrolado
	Pose p = stand();
	p.pelvis = v(0, 14, -5); p.chest = v(0, 17, 1); p.head = v(0, 14, 5);
	p.hpitch = .75f; p.eye = 0;
	p.foot[0] = v(6, 7, 9); p.foot[1] = v(-6, 7, 9);
	p.foot[2] = v(7, 5, 3); p.foot[3] = v(-7, 5, 3);
	p.tail_up = -.35f; p.tail_side = 1.1f; p.tail_curl = .8f;
	return p;
}
// À toa, em segundos: espreguiça com um bocejo
#define STRETCHLEN 3.4f
static Pose stretch(float c) {
	Pose a = sitp(), b = stand();
	b.pelvis = v(0, 23, -9); b.chest = v(0, 12.5f, 4); b.head = v(0, 23, 14);
	b.foot[0] = v(7, 4, 19); b.foot[1] = v(-7, 4, 19);
	b.foot[2] = v(7.5f, 4, -10); b.foot[3] = v(-7.5f, 4, -10);
	b.tail_up = .9f; b.tail_side = .35f * sinf(c * 5);
	float y = sstep(.7f, 1.15f, c) * (1 - sstep(2.1f, 2.5f, c)); // bocejo
	b.hpitch = .1f - .45f * y; b.hroll = .12f * y; b.head.y += 2 * y;
	b.eye = 1 - sstep(.5f, .75f, c) * (1 - sstep(2.5f, 2.7f, c)); b.mouth = 1.5f * y;
	b.leaf = -.5f * y;
	b.pelvis.x = .35f * y * sinf(c * 38); // tremidinha
	Pose p = lerp(a, b, sstep(.05f, .6f, c) * (1 - sstep(2.65f, 3.2f, c)));
	p.mouth = b.mouth; p.eye = b.eye;
	return p;
}
// À toa: lambe a patinha e esfrega o rosto, da orelha para baixo.
// lado é a pata usada (1 ou -1): a que está virada para quem olha
#define WASHLEN 4.2f
static Pose wash(float c, float lado) {
	Pose p = sitp();
	V *foot = &p.foot[lado > 0 ? 0 : 1], rest = *foot, lick = v(4.5f * lado, 29, 23);
	float on = sstep(.1f, .45f, c) * (1 - sstep(3.75f, 4.1f, c));
	float rub = sstep(1.3f, 1.55f, c) * (1 - sstep(3.4f, 3.65f, c));
	float r = .5f + .5f * cosf((c - 1.55f) * TAU / .62f); // 1 na orelha, 0 na bochecha
	V face = v(lado * (9 + 6 * r), 33 + 15 * r, 21 - 7 * r - 3 * (2 * r - 1) * (2 * r - 1) + 3);
	lick.y += 1.6f * sinf(c * TAU * 3);
	*foot = mixv(rest, mixv(lick, face, rub), on);
	p.hpitch = on * (.22f * (1 - rub) + .1f * rub + .07f * (1 - rub) * sinf(c * TAU * 3));
	p.hroll = -lado * on * rub * (.1f + .2f * (1 - r)); p.hyaw = lado * on * (.3f - .1f * rub);
	p.head.x = lado * on * rub * 1.5f; p.head.y -= on * 1.5f;
	p.eye = on > .5f ? 0 : 1; p.mouth = .5f * on * (1 - rub);
	p.leaf = .15f * rub * r; p.tail_side += .15f * sinf(c * 3);
	return p;
}
// Confuso, em segundos: cambaleia, cai sentado, fica zonzo e sacode a cabeça.
// dir é o sentido em que ele girou (1 ou -1).
#define DIZZYLEN 3.9f
static Pose dizzy(float c, float dir) {
	// cambaleando nas quatro patas, cruzando os passos
	Pose a = stand();
	float w = sinf(c * 8.5f) * dir, w2 = sinf(c * 8.5f + 1.2f) * dir;
	a.roll = .2f * w; a.bend = .25f * w2;
	a.chest.x = 3.5f * w; a.head.x = 6 * w; a.head.y -= 2;
	a.hroll = -.38f * w2; a.hyaw = .25f * w;
	for (int i = 0; i < 4; i++) {
		float s = sinf(c * 8.5f + (i == 0 || i == 3 ? 0 : (TAU / 2)));
		a.foot[i].x += 3.5f * w; a.foot[i].y += 3.5f * fmaxf(0, s);
	}
	a.tail_side = .7f * w2;
	// sentado, pernas esticadas, patinhas moles e a cabeça fazendo círculos
	Pose b = upright();
	float o = c * 4.6f * dir, ox = sinf(o), oz = cosf(o);
	b.foot[0] = v(10 + ox, 13, 9); b.foot[1] = v(-10 + ox, 13, 9);
	b.foot[2] = v(12, 4.5f, 15); b.foot[3] = v(-12, 4.5f, 15);
	b.chest.x = 2.2f * ox; b.chest.z += 1.2f * oz;
	b.head.x = 5 * ox; b.head.z += 2.5f * oz; b.head.y -= 1.5f + .8f * oz;
	b.hroll = -.3f * ox; b.hpitch = .16f + .16f * oz;
	b.leaf = .5f * oz; b.tail_side = 1 + .15f * ox;
	Pose p = lerp(a, b, sstep(.95f, 1.2f, c));
	// o tombo: quica, a folha pula e volta girando
	float f = c - 1.18f;
	if (f > 0 && f < .6f) {
		float k = expf(-6 * f), q = fabsf(sinf(f * 11)) * k;
		p.yoff += 5 * q; p.chest.y -= 3 * k; p.head.y -= 5 * k;
		p.lift = 13 * sinf(f / .6f * (TAU / 2)); p.lspin = f / .6f * TAU * dir;
		p.foot[2].y += 6 * q; p.foot[3].y += 6 * q;
	}
	// sacode para acordar
	float h = sstep(3.0f, 3.12f, c) * (1 - sstep(3.6f, 3.85f, c));
	p.hyaw = p.hyaw * (1 - h) + .62f * h * sinf((c - 3) * 31);
	p.hroll *= 1 - h; p.hpitch *= 1 - h; p.head.x *= 1 - h; p.head.y -= 1.5f * h;
	p.leaf += .8f * h * cosf((c - 3) * 31);
	p.dizzy = c < 3.03f ? dir : 0;
	p.eye = c < 3.6f ? 0 : 1;
	p.stars = dir * sstep(.1f, .4f, c) * (1 - sstep(3.05f, 3.35f, c));
	return p;
}

// ---------- geometria ----------
#define NPRIM 18
enum { FUR, DARK, TAIL };
// os ossos de cada personagem; os nomes estão em modelo.h
enum { O_HIPS, O_CHEST, O_BELLY, O_HEAD, O_HAT, O_LEG, O_TAIL = O_LEG + 12, O_ARM = O_TAIL + 4, O_NECK = O_ARM + 18, O_JAW,
	O_FLIPPER, O_WING = O_FLIPPER + 4, O_CREST = O_WING + 6, NOSSO = O_CREST + 2 };
typedef struct { M m; V o; } Osso; // ponto = o + m * p
typedef struct { V a, b; float ra, rb; int mat; float blend; } Prim; // cone arredondado
typedef struct {
	Prim p[NPRIM]; int n;
	V hc; M hm, lm; V lc;           // cabeça e folha
	V pel, chest, right, up;        // para pintar a barriga
	V tip, tailroot;
	Osso o[NOSSO];                  // ossos já prontos; build() só preenche o pescoço
	V magic;                        // só gente: o centro do círculo mágico
	Pose ps;
} Scene;

static void cap(Scene *s, V a, V b, float ra, float rb, int mat, float blend) {
	s->p[s->n++] = (Prim){a, b, ra, rb, mat, blend};
}

// a traseira segue a dianteira com atraso, dobrando o corpo na curva
static V bent(V q, float bend) {
	float a = bend * sstep(6, -16, q.z);
	return mv(ry(a), q);
}
// eixos de um osso que aponta para y, com x o mais perto possível de lado
static M eixos(V y, V lado) {
	y = norm(y); V x = norm(sub(lado, mul(y, dot(lado, y))));
	return (M){{x, y, cross(x, y)}};
}
// do lugar no corpo para o lugar no mundo, dentro das funções que montam o esqueleto
#define GW(q) add(co, mv(R, add(q, o)))
#define GO(m_, q) (Osso){mm(R, m_), GW(q)}
// a cabeça, o bico e o que balança em cima dela, iguais no pinguim e na ave
static void cabeca(Scene *s, Pose p, M R, V hc) {
	s->hc = hc; s->hm = mm(R, mm(ry(p.hyaw), mm(rx(p.hpitch), rz(p.hroll))));
	s->lc = add(hc, mv(s->hm, v(0, 13 + p.lift, 1)));
	s->lm = mm(s->hm, mm(ry(p.lspin), mm(rz(p.leaf * .45f), rx(-p.leaf * .4f))));
	s->o[O_HEAD] = (Osso){s->hm, hc}; s->o[O_HAT] = (Osso){s->lm, s->lc};
	s->o[O_JAW] = (Osso){mm(s->hm, rx(.42f * clampf(p.mouth, 0, 1.4f))), add(hc, mv(s->hm, v(0, -3, 7)))};
}
// Pernalta: o mesmo bicho com pernas compridas e pescoço. Usa as poses do tanuki e
// só levanta o que está longe do chão, assim deitado ele continua deitado
static bool alto;
#define PERNA 11.f
static Pose alonga(Pose p) {
	V *q[3] = {&p.pelvis, &p.chest, &p.head};
	for (int i = 0; i < 3; i++) q[i]->y += PERNA * sstep(11.5f, 18, q[i]->y);
	p.head.y += 3 * sstep(16, 30, p.head.y);
	for (int i = 0; i < 4; i++) {
		V *f = &p.foot[i]; float r = stand().foot[i].z;
		f->y += PERNA * .8f * sstep(9, 24, f->y);  // patas no ar acompanham o corpo
		if (f->y < 9) f->z = r + (f->z - r) * 1.2f; // passos maiores
		float ar = sstep(38, 48, f->y); // a pata que lava o rosto passa por fora dele
		f->x *= mixf(.8f, 1.25f, ar); f->z += 5 * ar;
	}
	return p;
}
static void build(Scene *s, Pose p, float yaw) {
	memset(s, 0, sizeof *s);
	if (alto) p = alonga(p);
	s->ps = p;
	M R = mm(rx(p.tumble), mm(ry(yaw), rz(p.roll)));
	V c = v(0, 15, 0); // centro da bolinha
	V co = sub(c, mv(rx(p.tumble), c));
	V o = v(0, p.yoff, 0);
#define W(q) add(co, mv(R, add(bent(q, p.bend), o)))
	V pel = W(p.pelvis), ch = W(p.chest);
	s->pel = pel; s->chest = ch; s->right = R.c[0];
	V ax = norm(sub(ch, pel));
	s->up = norm(cross(ax, s->right));
	cap(s, pel, ch, 13.2f - .6f * p.upright, 11.6f, FUR, 6);
	float pr = 7 + 6.5f * p.upright; // pança
	cap(s, W(add(p.pelvis, v(0, 4, 4 * p.upright))), W(add(p.pelvis, v(0, 6, 4 * p.upright))),
		pr, pr - 1, FUR, 6);
	for (int i = 0; i < 4; i++) {
		int front = i < 2; float sx = i % 2 ? -1 : 1;
		V j = add(front ? p.chest : p.pelvis, v(sx * (alto ? 5 : front ? 7 : 7.5f), -3 + 3 * p.upright * front, front ? 1 : 0));
		V f = p.foot[i], knee = mixv(j, f, .55f);
		knee.z += front ? -1 : 1.5f;
		cap(s, W(j), W(knee), front ? 5.4f : 6.4f, 4.7f, DARK, 4);
		cap(s, W(knee), W(f), 4.6f, 4.2f, DARK, 3);
		cap(s, W(f), W(add(f, v(0, -.2f, 2.6f))), 4.3f, 3.9f, DARK, 3);
	}
	// rabo curto e felpudo, com a ponta escura (tanuki não tem anéis como o guaxinim)
	V root = add(p.pelvis, v(0, 2, -9)), q = root;
	s->tailroot = W(root);
	static const float tr[5] = {5, 7.2f, 8, 6.8f, 3.6f};
	float side = p.tail_side, upa = p.tail_up;
	for (int i = 0; i < 4; i++) {
		V d = v(sinf(side) * cosf(upa), sinf(upa), -cosf(side) * cosf(upa));
		V n = add(q, mul(d, 6));
		if (n.y < 6.5f) n.y = 6.5f;
		cap(s, W(q), W(n), tr[i], tr[i + 1], TAIL, 4);
		q = n; side += p.tail_curl + p.tail_side * .12f; upa += .12f;
	}
	s->tip = W(q);
	// cabeça
	s->hc = W(p.head);
	if (alto) { // o pescoço estica do peito até a cabeça
		V nb = W(add(p.chest, v(0, 3, 3 - 3 * p.upright))), n = sub(s->hc, nb); M N = eixos(n, R.c[0]);
		N.c[1] = n; s->o[O_NECK] = (Osso){N, nb};
	}
	s->hm = mm(R, mm(ry(p.hyaw), mm(rx(p.hpitch), rz(p.hroll))));
	s->lc = add(s->hc, mv(s->hm, v(0, 13.2f + p.lift, 1)));
	s->lm = mm(s->hm, mm(ry(.5f + p.lspin), mm(rz(.25f + p.leaf * .5f), rx(p.leaf * .6f))));
}

