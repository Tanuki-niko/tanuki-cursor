// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Comportamento do tanuki, igual em todos os sistemas: recebe o movimento, os
// cliques e a rolagem, e devolve a pose.
#pragma once
#include <stdbool.h>
#include <stdlib.h>
#include "pose.h"
#include "pessoa.h"
#include "pinguim.h"
#include "ave.h"
#include "calopsita.h"

#define PIf 3.14159265f

// ---------- tamanho ----------
static float scale = .8f, PX; // PX = pixels por unidade do modelo
static int FW, FH, OX, OY;    // janela e o ponto do chão dentro dela
static void measure(void) {
	PX = 1.4f * scale;
	FW = (int)(112 * PX); FH = (int)(106 * PX); OX = FW / 2; OY = (int)(80 * PX);
}

// ---------- entrada ----------
static bool down[2];      // esquerdo, direito
static int presses[2];    // cliques ainda não animados
static float wheel;

// ---------- comportamento ----------
enum { S_GO, S_SIT, S_JOY, S_SLEEP, S_DIZZY, S_STRETCH, S_WASH, S_COCA, S_CANTA, NS }; // de S_STRETCH em diante, o que faz à toa
typedef struct {
	float ang, av, want;       // direção (0 = direita, 90° = baixo), giro e alvo
	float sx, sy, speed;       // velocidade suavizada do mouse
	int state; float t;        // estado atual e há quanto tempo
	float w[NS], clk[NS];      // peso de cada pose na mistura, e seus relógios
	float phase, idle, rest, nextact, joylen, spin;
	float turn, spindir;       // para que lado o mouse vem rodando; sentido do giro
	float tail, tailv, leaf, leafv, bend, lean, look, gaitw, runw;
	float hit[2], paw[2];      // tempo desde a patada e peso da pata (esquerda, direita)
	V pawpos[2];
	float grab, held, impact, act; // agarrar, tempo segurando, tranco, última ação
	float ball, balltime, roll, rollto; // bolinha: peso, tempo restante, ângulo
	float load, lspin;         // carregando: peso, giro da folha
	bool busy;
	float clicks;              // esfria com o tempo: mede cliques em sequência
	bool combo; int vez;       // pulando por causa dos cliques; qual foi a última animação à toa
} Pet;

static float wrapf(float a) { return atan2f(sinf(a), cosf(a)); }
static float ease(float a, float b, float k, float dt) { return a + (b - a) * (1 - expf(-k * dt)); }
// o esqueleto do personagem; modelo.h descobre qual é pelos nomes dos ossos
enum { BICHO, GENTE, PERNALTA, PINGUIM, AVE, CALOPSITA };
static int tipo;
#define EM_PE (tipo == GENTE || tipo == PINGUIM || tipo == AVE || tipo == CALOPSITA)
static float dura(int s) { // quanto tempo leva cada coisa que faz à toa
	if (tipo == CALOPSITA) return s == S_CANTA ? CANTALEN : s == S_COCA ? COCALEN : s == S_WASH ? PENTELEN : ESTICALEN;
	return s == S_WASH ? WASHLEN : STRETCHLEN;
}
static float rnd(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }
static float fr(float x) { return x - floorf(x); }
static void go(Pet *p, int s) { if (p->state != s) { p->state = s; p->t = 0; if (s != S_GO) p->clk[s] = 0; } }
static void spring(float *x, float *vel, float to, float w, float damp, float dt) {
	*vel += (w * w * (to - *x) - 2 * damp * w * *vel) * dt; *x += *vel * dt;
}

static void step(Pet *p, float dx, float dy, float dt, bool shake) {
	float s = scale / .8f, old = p->speed;
	// produto vetorial entre a direção de antes e a de agora: positivo = horário
	p->turn = p->turn * expf(-2.5f * dt) + (p->sx * dy - p->sy * dx);
	p->sx = ease(p->sx, dx / dt, 16, dt); p->sy = ease(p->sy, dy / dt, 16, dt);
	p->speed = hypotf(p->sx, p->sy) / s;
	p->t += dt; p->idle += dt;
	for (int i = 0; i < NS; i++) p->clk[i] += dt;

	// cliques
	p->act += dt; p->clicks = fmaxf(0, p->clicks - 1.6f * dt);
	for (int b = 0; b < 2; b++) {
		p->hit[b] += dt;
		if (!presses[b]) continue;
		p->clicks += presses[b]; presses[b] = 0; p->act = 0;
		p->hit[b] = p->paw[b] > .3f ? .035f : 0; // emenda uma patada na outra
		p->leafv += 5;
		if (p->state == S_SLEEP || p->state >= S_STRETCH) { go(p, S_SIT); p->nextact = rnd(9, 18); }
		if (p->state != S_GO) p->rest = fminf(p->rest, 1);
		if (p->state == S_JOY) p->joylen = p->t + .7f;
		else if (p->clicks > 4 && p->state != S_DIZZY && p->speed < 200) {
			go(p, S_JOY); p->joylen = .9f; p->combo = true;
		}
	}
	// rolagem: vira uma bolinha que rola para o lado do scroll
	if (wheel != 0) {
		p->rollto -= clampf(wheel, -4, 4) * 1.15f; p->balltime = .5f; wheel = 0; p->act = 0;
		if (p->state == S_SLEEP) go(p, S_SIT);
		if (p->state != S_GO) p->rest = fminf(p->rest, 1);
	}
	p->balltime -= dt;
	if (p->balltime <= 0) p->rollto = roundf(p->rollto / (2 * PIf)) * 2 * PIf; // termina de pé
	p->roll = ease(p->roll, p->rollto, p->balltime > 0 ? 13 : 9, dt);
	bool balled = p->balltime > 0 || fabsf(p->roll - p->rollto) > .5f;
	p->ball = ease(p->ball, balled, balled ? 24 : 11, dt);
	if (balled) p->act = 0;
	else if (p->ball < .01f) p->roll = p->rollto = 0;
	// carregando: a folha flutua e gira
	p->load = ease(p->load, p->busy, 8, dt);
	p->lspin = fmodf(p->lspin + 9 * dt, 2 * PIf);
	if (p->busy) {
		p->act = 0;
		if (p->state == S_SLEEP || p->state == S_JOY || p->state >= S_STRETCH) go(p, S_SIT);
		if (p->state == S_SIT) { p->rest = fminf(p->rest, 3); p->nextact = p->t + 6; }
	}
	bool hold = down[0] || down[1];
	p->held = hold ? p->held + dt : 0;
	if (hold) p->act = 0;
	p->grab = ease(p->grab, p->held > .2f && p->state != S_JOY, 16, dt);
	float hitmax = 0;
	for (int b = 0; b < 2; b++) { // levanta, bate no ponto do clique, volta
		float t = p->hit[b], sx = b ? 1 : -1, d = sstep(.07f, .125f, t);
		float w = t < .2f ? sstep(0, .04f, t) : 1 - sstep(.2f, .42f, t);
		V to = EM_PE ? mixv(tipo == PINGUIM ? v(sx * 17, 30, 18) : v(sx * 15, 38, 9), v(sx * 1.8f, 8.5f, 14.5f), d)
			: mixv(v(sx * 15, 31, 20), v(sx * 1.5f, 4.2f, 22.5f), d);
		p->paw[b] = ease(p->paw[b], w, 48, dt);
		p->pawpos[b] = mixv(p->pawpos[b], to, 1 - expf(-55 * dt));
		hitmax = fmaxf(hitmax, d * (1 - sstep(.15f, .34f, t)));
	}
	p->impact = ease(p->impact, hitmax, 40, dt);
	if (p->state != S_JOY) p->combo = false;

	if (shake && p->spin <= 0 && p->state != S_DIZZY) { p->spin = .9f; p->spindir = p->turn < 0 ? -1 : 1; }
	if (p->spin > 0) {
		p->spin -= dt; go(p, S_GO); p->rest = 0;
		p->ang += 15 * p->spindir * dt; p->av = 6 * p->spindir; p->want = p->ang;
		if (p->spin <= 0) { go(p, S_DIZZY); p->want = PIf / 2; }
	} else if (p->state == S_DIZZY) {
		if (p->t > 1.4f && p->speed > 500) { go(p, S_GO); p->rest = 0; }
		else if (p->t > DIZZYLEN) { go(p, S_SIT); p->rest = 1; p->nextact = rnd(9, 18); }
	} else if (p->speed > (p->combo ? 260 : 28)) {
		go(p, S_GO); p->rest = 0;
		p->want = atan2f(p->sy / .7f, p->sx); // o chão é visto inclinado
	} else {
		p->rest += dt;
		if (p->state == S_GO && p->rest > .3f) { // vira de frente e senta
			float a = cosf(p->ang) > .38f ? 1 : cosf(p->ang) < -.38f ? 3 : 2;
			p->want = a * PIf / 4;
			if (p->rest > .75f) { go(p, S_SIT); p->nextact = rnd(9, 18); }
		}
		if (p->state == S_SIT && p->rest > 45 && !hold) go(p, S_SLEEP);
		else if (p->state == S_SIT && p->t > p->nextact) {
			static const int CADA[4] = {S_WASH, S_STRETCH, S_WASH, S_STRETCH}, DELA[4] = {S_CANTA, S_WASH, S_COCA, S_STRETCH};
			go(p, (tipo == CALOPSITA ? DELA : CADA)[p->vez++ % 4]);
		} else if (p->state >= S_STRETCH && p->t > dura(p->state)) { go(p, S_SIT); p->nextact = rnd(9, 18); }
		else if (p->state == S_JOY && p->t > p->joylen) { go(p, S_SIT); p->nextact = rnd(9, 18); }
	}
	// giro com mola: acelera e freia em vez de pular de direção
	if (p->spin <= 0) {
		float w = 7 + 9 * fminf(p->speed / 500, 1);
		p->av += (w * w * wrapf(p->want - p->ang) - 1.8f * w * p->av) * dt;
		p->av = clampf(p->av, -16, 16);
		p->ang += p->av * dt;
	}
	float k = p->state == S_GO ? 13 : p->state == S_SLEEP ? 3 : 8;
	for (int i = 0; i < NS; i++) p->w[i] = ease(p->w[i], i == p->state, k, dt);

	p->gaitw = ease(p->gaitw, sstep(12, 70, p->speed), 12, dt);
	p->runw = ease(p->runw, sstep(320, 760, p->speed), 9, dt);
	float f = fminf(p->speed / 62, 2.3f); f += (3.0f - f) * p->runw;
	p->phase = fr(p->phase + f * dt);

	// o que balança por inércia
	float acc = clampf((p->speed - old) / dt, -6000, 6000);
	spring(&p->tail, &p->tailv, clampf(p->av * .13f, -1.1f, 1.1f), 11, .32f, dt);
	spring(&p->leaf, &p->leafv, clampf(-acc * .00016f - p->speed * .0003f, -.9f, .9f), 15, .22f, dt);
	p->bend = ease(p->bend, clampf(p->av * .07f, -.6f, .6f), 14, dt);
	p->lean = ease(p->lean, clampf(p->av * fminf(p->speed / 500, 1) * .03f, -.2f, .2f), 10, dt);
	p->look = ease(p->look, clampf(-wrapf(p->want - p->ang) * .55f, -.7f, .7f), 14, dt);
}

// o fim de blend() para quem anda em pé
static Pose g_blend(const Pet *p, Pose r, float on) {
	float lean = fmaxf(p->impact * on, p->grab); // inclina o corpo para alcançar o ponto
	r.chest.y -= 2 * lean; r.chest.z += 4.5f * lean;
	r.head.y -= 4 * lean; r.head.z += 5 * lean;
	r.tail_side += .5f * p->grab * sinf(p->idle * 9);
	r.hpitch += .16f * p->impact * on + .1f * p->grab;
	for (int b = 0; b < 2; b++) { // espalma na patada, fecha ao segurar
		float *g = &r.grip[b ? 0 : 1];
		*g += (.05f - *g) * p->paw[b] * on; *g += (1 - *g) * p->grab;
	}
	// carregando: estende a mão e abre o círculo mágico; a outra fecha o punho
	float up = p->load * (1 - p->grab);
	r.foot[0] = mixv(r.foot[0], add(r.chest, v(7, 1, 15)), up * (1 - p->paw[1]));
	r.grip[0] += (0 - r.grip[0]) * up; r.grip[1] += (1 - r.grip[1]) * up * (1 - p->paw[0]);
	r.mouth += (.45f - r.mouth) * up;
	r = lerp(r, g_ballp(), p->ball);
	r.yoff += 3 * p->ball * fabsf(sinf(p->roll));
	r.tumble = p->roll * sstep(0, .5f, p->ball);
	r.magic = up * (1 - p->ball);
	return r;
}

// o mesmo para o pinguim
static Pose p_blend(const Pet *p, Pose r, float on) {
	float lean = fmaxf(p->impact * on, p->grab), up = p->load * (1 - p->grab);
	r.chest.y -= 2.5f * lean; r.chest.z += 5 * lean;
	r.head.y -= 6 * lean; r.head.z += 8 * lean; r.hpitch += .22f * lean;
	r.tail_side += .7f * p->grab * sinf(p->idle * 9);
	for (int b = 0; b < 2; b++) // carregando: gira as nadadeiras
		r.foot[b ? 0 : 1] = mixv(r.foot[b ? 0 : 1], v((b ? 1 : -1) * 22, 27 + 8 * sinf(p->lspin), 6 * cosf(p->lspin)), up * (1 - p->paw[b]));
	r = lerp(r, p_ballp(), p->ball);
	r.yoff += 3 * p->ball * fabsf(sinf(p->roll)); r.tumble = p->roll * sstep(0, .5f, p->ball);
	r.lift += 6 * p->load * (1 - p->ball); r.lspin += p->lspin * p->load;
	return r;
}
// e para a ave, que clica e segura com o bico
static Pose a_blend(const Pet *p, Pose r, float on) {
	float lean = fmaxf(p->impact * on, p->grab), up = p->load * (1 - p->grab), arma = fmaxf(p->paw[0], p->paw[1]) * on * (1 - lean);
	float lado = (p->paw[1] - p->paw[0]) * on * (1 - p->grab);
	V alvo = v(lado * 2.5f, 19, 14); // a cabeça recua e depois bica o ponto
	r.head.y += 2 * arma; r.head.z -= 2.5f * arma; r.hpitch -= .2f * arma;
	r.pelvis.y += 2 * lean; r.pelvis.z -= 1.5f * lean; r.chest = mixv(r.chest, v(0, 17.5f, 3.5f), lean);
	r.head = mixv(r.head, alvo, lean); r.hpitch += (.6f - r.hpitch) * lean; r.hyaw *= 1 - lean; r.hroll += .15f * lado;
	r.tail_up += .35f * lean; r.tail_side += .3f * p->grab * sinf(p->idle * 9);
	r.mouth += (.7f - r.mouth) * clampf(arma, 0, 1);
	for (int b = 0; b < 2; b++) r.grip[b] += (.1f - r.grip[b]) * up; // carregando: bate as asas parada
	r.flap += (.3f + .45f * sinf(p->lspin * 2) - r.flap) * up;
	r.tilt += (.8f - r.tilt) * up;
	r = lerp(r, tipo == CALOPSITA ? c_ballp() : a_ballp(), p->ball);
	r.yoff += 3 * p->ball * fabsf(sinf(p->roll)); r.tumble = p->roll * sstep(0, .5f, p->ball);
	r.lift += 6 * p->load * (1 - p->ball); r.lspin += p->lspin * p->load;
	return r;
}
// e o que é só da calopsita
static Pose c_blend(const Pet *p, Pose r, float on) {
	float susto = expf(-1.6f * p->act) * sstep(0, .08f, p->act); // clicou: a crista pula
	r.crest += (1.15f - r.crest) * susto * (1 - p->runw);
	r = a_blend(p, r, on);
	// segurou o botão parado: abaixa a cabeça, fecha os olhos e pede cafuné
	float c = p->grab * sstep(.6f, 1.1f, p->held) * (1 - p->gaitw) * (1 - p->ball), w = sinf(p->idle * 3.2f);
	r.head = mixv(r.head, v(1.2f * w, 24.5f + .5f * w, 11), c); r.hpitch += (.72f - r.hpitch) * c;
	r.hroll += (.22f * w - r.hroll) * c; r.hyaw *= 1 - c; r.tail_up += (-.2f - r.tail_up) * c; r.tail_side *= 1 - .8f * c;
	r.crest += (.55f + .08f * w - r.crest) * c; r.fluff += (1 - r.fluff) * c; r.mouth *= 1 - c;
	r.eye *= 1 - sstep(.3f, .6f, c);
	return r;
}
#define ACAO(f, ...) (tipo == GENTE ? g_##f : tipo == PINGUIM ? p_##f : tipo == AVE ? a_##f : tipo == CALOPSITA ? c_##f : f)(__VA_ARGS__)

static Pose blend(const Pet *p) {
	bool cal = tipo == CALOPSITA; // as dela são em segundos
	Pose g = lerp(ACAO(idle, cal ? p->idle : fr(p->idle / 2.4f)), ACAO(walk, p->phase), p->gaitw);
	g = lerp(g, ACAO(run, p->phase), p->runw);
	float lado = cosf(p->ang) > 0 ? -1 : 1;
	const Pose q[NS] = {g, ACAO(sit, cal ? p->clk[S_SIT] : fr(p->clk[S_SIT] / 3.2f)), ACAO(joy, fr(p->clk[S_JOY] / .62f)),
		cal ? c_dorme(fr(p->clk[S_SLEEP] / 3.6f), lado) : ACAO(nap, fr(p->clk[S_SLEEP] / 3.6f)), ACAO(dizzy, p->clk[S_DIZZY], p->spindir < 0 ? -1 : 1),
		ACAO(stretch, p->clk[S_STRETCH]), ACAO(wash, p->clk[S_WASH], lado),
		cal ? c_coca(p->clk[S_COCA], lado) : g, cal ? c_canta(p->clk[S_CANTA]) : g};
	Pose r = {0}; float *o = (float *)&r, sum = 0;
	for (int i = 0; i < NS; i++) sum += p->w[i];
	for (int i = 0; i < NS; i++) for (int j = 0; j < NP; j++) o[j] += ((const float *)&q[i])[j] * p->w[i] / sum;
	r.tail_side += p->tail; r.leaf = clampf(r.leaf + p->leaf, -1.1f, 1.1f);
	r.bend = p->bend; r.roll += p->lean; r.hyaw += p->look;
	// por cima da pose: patada, agarrar e rolagem
	float on = 1 - p->w[S_JOY] / sum;
	for (int b = 0; b < 2; b++) {
		V *f = &r.foot[b ? 0 : 1]; float sx = b ? 1 : -1;
		*f = mixv(*f, p->pawpos[b], p->paw[b] * on * (1 - p->grab));
		*f = mixv(*f, EM_PE ? v(sx * 5, 8, 15) : v(sx * 3.6f, 4.6f, 21), p->grab);
	}
	if (tipo == GENTE) return g_blend(p, r, on);
	if (tipo == PINGUIM) return p_blend(p, r, on);
	if (tipo == AVE) return a_blend(p, r, on);
	if (cal) return c_blend(p, r, on);
	r.chest.y -= 1.6f * p->impact * on + 3 * p->grab; r.chest.z += 1.5f * p->impact * on;
	r.head.y -= 2.4f * p->impact * on + 4.5f * p->grab; r.head.z += 1.6f * p->impact * on + 1.5f * p->grab;
	r.pelvis.y += 2.5f * p->grab * p->w[S_GO] / sum;
	r.tail_side += .5f * p->grab * sinf(p->idle * 9);
	r.hpitch += .16f * p->impact * on + .1f * p->grab;
	float up = p->load * p->w[S_SIT] / sum * (1 - p->grab); // patas para o alto, girando a folha
	for (int b = 0; b < 2; b++) {
		float a = p->lspin + b * PIf, sx = b ? 1 : -1;
		r.foot[b ? 0 : 1] = mixv(r.foot[b ? 0 : 1], v(sx * 17, 33 + 2.5f * sinf(a), 9 + 2 * cosf(a)), up * (1 - p->paw[b]));
	}
	r.hpitch -= .2f * up;
	r = lerp(r, ballp(), p->ball);
	r.yoff += 3 * p->ball * fabsf(sinf(p->roll));
	r.tumble = p->roll * sstep(0, .5f, p->ball);
	r.lift += 9 * p->load * (1 - p->ball); r.lspin += p->lspin * p->load;
	return r;
}

static void monta(Scene *s, Pose p, float yaw) {
	alto = tipo == PERNALTA;
	(tipo == GENTE ? g_build : tipo == PINGUIM ? p_build : tipo == AVE ? a_build : tipo == CALOPSITA ? c_build : build)(s, p, yaw);
}
// a pose em que o modelo foi feito: com as mãos e as asas abertas
static Pose repouso(void) { Pose p = ACAO(stand); p.grip[0] = p.grip[1] = 0; return p; }

// conta idas e voltas rápidas do mouse
static bool shaken(double x, double t) {
	static double ext, hits[6]; static int dir;
	if (!dir) { dir = 1; ext = x; }
	if ((x - ext) * dir > 0) ext = x;
	else if (fabs(x - ext) > 90) {
		dir = -dir; ext = x;
		memmove(hits, hits + 1, sizeof hits - sizeof hits[0]);
		hits[5] = t;
		if (hits[0] > 0 && t - hits[0] < 1.1) { memset(hits, 0, sizeof hits); return true; }
	}
	return false;
}
