// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Personagens feitos no Blender: lê um .glb, prende os ossos dele à pose e
// desenha os triângulos. Precisa das funções do OpenGL e de die().
//
// O tanuki vai dentro do programa; --modelo abre outro. Para criar um, veja
// modelos/. O modelo só precisa de uma armação com os nomes de OSSO[] na posição de
// stand(). Nada de animação: o movimento vem de pet.h, igual ao do tanuki.
#pragma once
#ifndef T
#define T(p, e) p
#endif
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <setjmp.h>
#include "pose.h"

// 1 metro no Blender = 10 unidades daqui
#define ESCALA 10.f
static const char *OSSO[NOSSO] = {"hips", "chest", "belly", "head", "hat",
	"front_leg.L", "front_shin.L", "front_foot.L", "front_leg.R", "front_shin.R", "front_foot.R",
	"back_leg.L", "back_shin.L", "back_foot.L", "back_leg.R", "back_shin.R", "back_foot.R",
	"tail_1", "tail_2", "tail_3", "tail_4",
	// só gente
	"arm.L", "forearm.L", "hand.L", "fingers_1.L", "fingers_2.L", "thumb.L", "leg.L", "shin.L", "foot.L",
	"arm.R", "forearm.R", "hand.R", "fingers_1.R", "fingers_2.R", "thumb.R", "leg.R", "shin.R", "foot.R",
	// pernaltas e aves; bico; pinguim; aves
	"neck", "jaw", "flipper_1.L", "flipper_2.L", "flipper_1.R", "flipper_2.R",
	"wing_1.L", "wing_2.L", "wing_3.L", "wing_1.R", "wing_2.R", "wing_3.R",
	// calopsita
	"crest_1", "crest_2"};
// Objetos com estes nomes só aparecem na hora certa
enum { P_SEMPRE, P_OPEN, P_CLOSED, P_DIZZY, P_MOUTH, P_SHUT, P_MAGIC, NPARTE };
static const char *PARTE[NPARTE] = {"", "eyes_open", "eyes_closed", "eyes_dizzy", "mouth_open", "mouth_closed", "eyes_magic"};

typedef struct { float p[3], n[3]; uint8_t cor[2][4], j[4]; float w[4]; } Vert;
typedef struct { int first, count, part; } Peca;
static struct {
	GLuint prog, vao, vbo, ibo, fbo, msfbo, tex, mscor, msprof;
	GLint ubo, uo, umodo; int w, h;
	Vert *v; uint32_t *i; int nv, ni, npeca; Peca peca[64];
	bool magia; // tem olhos para quando carrega
	float cor[3]; // a das estrelas e do clique
} Mod;
// o que está sendo lido: só vai para Mod se o arquivo inteiro prestar
static struct { Vert *v; uint32_t *i; int nv, ni, npeca; Peca peca[64]; bool tem[NOSSO], magia; float cor[3]; } Ler;
static jmp_buf volta; static const char *erro;
static void falha(const char *m) { erro = m; longjmp(volta, 1); }

// ---------- JSON, só o necessário para o glTF ----------
typedef struct J { char t; const char *s; int n; struct J *key, *kid, *next; double num; } J;
static J *jbloco; static int jusado = 512; // blocos de 512; o primeiro item aponta para o bloco anterior
static const char *jp, *jfim; static int jfundo;
static void ruim(void) { falha(T("o arquivo .glb está incompleto ou não é aceito", "the .glb file is damaged or not supported")); }
static void jws(void) { while (jp < jfim && (*jp == ' ' || *jp == '\n' || *jp == '\r' || *jp == '\t')) jp++; }
static J *jval(void) {
	jws(); if (jp >= jfim || jfundo > 60) ruim();
	if (jusado == 512) {
		J *b = calloc(512, sizeof(J)); if (!b) ruim();
		b->next = jbloco; jbloco = b; jusado = 1;
	}
	J *j = &jbloco[jusado++];
	j->t = *jp;
	if (*jp == '{' || *jp == '[') {
		char fim = *jp == '{' ? '}' : ']'; J **p = &j->kid; jp++; jfundo++;
		for (;;) {
			jws(); if (jp >= jfim) ruim();
			if (*jp == fim) { jp++; break; }
			J *k = NULL;
			if (fim == '}') { k = jval(); if (k->t != '"') ruim(); jws(); if (jp >= jfim || *jp++ != ':') ruim(); }
			*p = jval(); (*p)->key = k; p = &(*p)->next; j->n++;
			jws(); if (jp < jfim && *jp == ',') jp++; else if (jp >= jfim || *jp != fim) ruim();
		}
		jfundo--;
	} else if (*jp == '"') {
		j->s = ++jp;
		while (jp < jfim && *jp != '"') jp += *jp == '\\' ? 2 : 1;
		if (jp >= jfim) ruim();
		j->n = jp++ - j->s;
	} else {
		char b[40]; int n = 0;
		while (jp < jfim && n < 39 && !strchr(",]} \n\r\t", *jp)) b[n++] = *jp++;
		if (!n) ruim();
		b[n] = 0; j->num = strtod(b, NULL); j->t = b[0] == 't' ? 't' : b[0] == 'f' ? 'f' : b[0] == 'n' && b[1] == 'u' ? 'n' : '0';
	}
	return j;
}
static bool jeq(const J *j, const char *s) { return j && j->t == '"' && j->n == (int)strlen(s) && !memcmp(j->s, s, j->n); }
static J *jget(J *o, const char *k) {
	if (o && o->t == '{') for (J *c = o->kid; c; c = c->next) if (jeq(c->key, k)) return c;
	return NULL;
}
static J *jat(J *a, int i) {
	if (!a || a->t != '[' || i < 0 || i >= a->n) return NULL;
	J *c = a->kid; while (i--) c = c->next;
	return c;
}
static int jint(J *o, const char *k, int def) { J *j = jget(o, k); return j ? (int)j->num : def; }

// ---------- glb ----------
typedef struct { const uint8_t *p; int n, stride, ct, comp; bool norm; } Acc;
static Acc acc(J *g, const uint8_t *bin, size_t nbin, J *idx) {
	Acc a = {0}; if (!idx) return a;
	J *A = jat(jget(g, "accessors"), (int)idx->num), *ty = jget(A, "type"), *no = jget(A, "normalized");
	J *V = jat(jget(g, "bufferViews"), jint(A, "bufferView", -1));
	if (!A || !V || jget(A, "sparse") || jint(V, "buffer", 0)) ruim();
	a.ct = jint(A, "componentType", 0); a.n = jint(A, "count", 0); a.norm = no && no->t == 't';
	a.comp = jeq(ty, "SCALAR") ? 1 : jeq(ty, "VEC2") ? 2 : jeq(ty, "VEC3") ? 3 : jeq(ty, "VEC4") ? 4 : 0;
	int sz = a.ct == 5126 || a.ct == 5125 ? 4 : a.ct == 5123 || a.ct == 5122 ? 2 : a.ct == 5121 || a.ct == 5120 ? 1 : 0;
	a.stride = jint(V, "byteStride", 0); if (!a.stride) a.stride = sz * a.comp;
	long long off = (long long)jint(V, "byteOffset", 0) + jint(A, "byteOffset", 0);
	if (!sz || !a.comp || a.n < 1 || a.stride < 1 || off < 0 ||
		off + (long long)(a.n - 1) * a.stride + sz * a.comp > (long long)nbin) ruim();
	a.p = bin + off;
	return a;
}
static float num(Acc a, int i, int c) {
	const uint8_t *p = a.p + (size_t)i * a.stride; float f; uint32_t u; uint16_t s;
	switch (a.ct) {
	case 5126: memcpy(&f, p + 4 * c, 4); return f;
	case 5125: memcpy(&u, p + 4 * c, 4); return u;
	case 5123: memcpy(&s, p + 2 * c, 2); return a.norm ? s / 65535.f : s;
	case 5121: return a.norm ? p[c] / 255.f : p[c];
	}
	return 0;
}
static uint8_t srgb(float c) { // o glTF guarda cor linear; o resto do desenho usa sRGB
	c = clampf(c, 0, 1); c = c <= .0031308f ? 12.92f * c : 1.055f * powf(c, 1 / 2.4f) - .055f;
	return (uint8_t)(c * 255 + .5f);
}
static int nome(const J *j, const char **lista, int n) {
	for (int i = 0; i < n; i++) if (jeq(j, lista[i])) return i;
	return -1;
}
static void ler(const uint8_t *b, long n) {
	if (n < 28) ruim();
	uint32_t h[5], c[2]; memcpy(h, b, 20);
	if (h[0] != 0x46546C67 || h[1] != 2 || h[4] != 0x4E4F534A || h[3] > n - 28) falha(T("o modelo precisa ser um .glb (glTF 2.0)", "the model must be a .glb file (glTF 2.0)"));
	memcpy(c, b + 20 + h[3], 8);
	if (c[1] != 0x004E4942 || c[0] > n - 28 - h[3]) ruim();
	const uint8_t *bin = b + 28 + h[3];
	jfundo = 0; jp = (char *)b + 20; jfim = jp + h[3]; J *g = jval();
	for (int passo = 0; passo < 2; passo++) { // primeiro conta, depois copia
		int nv = 0, ni = 0, nosso = 0; Ler.npeca = 0;
		if (jget(g, "nodes")) for (J *no = jget(g, "nodes")->kid; no; no = no->next) {
			J *me = jat(jget(g, "meshes"), jint(no, "mesh", -1)), *sk = jat(jget(g, "skins"), jint(no, "skin", -1)), *jn = jget(sk, "joints");
			if (!me) continue;
			if (!jn) falha(T("há um objeto sem armação no modelo: prenda todos com Ctrl+P", "an object in the model has no armature: parent them all with Ctrl+P"));
			uint8_t mapa[256] = {0}; int k = 0;
			for (J *o = jn->kid; o && k < 256; o = o->next, k++) {
				int id = nome(jget(jat(jget(g, "nodes"), (int)o->num), "name"), OSSO, NOSSO);
				mapa[k] = id < 0 ? O_HIPS : id; nosso += id >= 0;
				if (id >= 0) Ler.tem[id] = true;
			}
			int part = nome(jget(no, "name"), PARTE, NPARTE); if (part < 0) part = P_SEMPRE;
			if (part == P_MAGIC) Ler.magia = true;
			if (jget(me, "primitives")) for (J *pr = jget(me, "primitives")->kid; pr; pr = pr->next) {
				if (jint(pr, "mode", 4) != 4) continue;
				J *at = jget(pr, "attributes");
				Acc P = acc(g, bin, c[0], jget(at, "POSITION")), N = acc(g, bin, c[0], jget(at, "NORMAL"));
				Acc C = acc(g, bin, c[0], jget(at, "COLOR_0")), D = acc(g, bin, c[0], jget(at, "COLOR_1")), Jo = acc(g, bin, c[0], jget(at, "JOINTS_0"));
				Acc W = acc(g, bin, c[0], jget(at, "WEIGHTS_0")), I = acc(g, bin, c[0], jget(pr, "indices"));
				if (!P.p || !N.p || !Jo.p || !W.p || !I.p || P.comp != 3 || N.comp != 3 || Jo.comp != 4 || W.comp != 4 ||
					(C.p && (C.comp < 3 || C.n < P.n)) || (D.p && (D.comp < 3 || D.n < P.n)) || N.n < P.n || Jo.n < P.n || W.n < P.n || Ler.npeca == 64) ruim();
				if (passo) {
					J *mt = jat(jget(g, "materials"), jint(pr, "material", -1)), *cor = jget(jget(mt, "pbrMetallicRoughness"), "baseColorFactor");
					if (cor && jeq(jget(mt, "name"), "accent")) for (int x = 0; x < 3; x++) { J *q = jat(cor, x); if (q) Ler.cor[x] = srgb(q->num) / 255.f; }
					for (int i = 0; i < P.n; i++) {
						Vert *o = &Ler.v[nv + i]; float s = 0;
						for (int x = 0; x < 3; x++) {
							J *q = jat(cor, x);
							o->p[x] = num(P, i, x) * ESCALA; o->n[x] = num(N, i, x);
							float k1 = C.p ? num(C, i, x) : 1, k2 = D.p ? num(D, i, x) : k1, k0 = q ? q->num : 1;
							o->cor[0][x] = srgb(k0 * k1); o->cor[1][x] = srgb(k0 * k2); // a segunda pintura é a da pose em pé
						}
						for (int x = 0; x < 4; x++) {
							int q = num(Jo, i, x);
							o->j[x] = q >= 0 && q < k ? mapa[q] : 0; s += o->w[x] = num(W, i, x);
						}
						if (s > 1e-6f) for (int x = 0; x < 4; x++) o->w[x] /= s; else o->w[0] = 1;
					}
					for (int i = 0; i < I.n; i++) {
						uint32_t q = num(I, i, 0); if (q >= (uint32_t)P.n) ruim();
						Ler.i[ni + i] = q + nv;
					}
				}
				Ler.peca[Ler.npeca++] = (Peca){ni, I.n - I.n % 3, part};
				if ((nv += P.n) > 400000 || (ni += I.n) > 2400000) falha(T("modelo grande demais: diminua o número de triângulos", "the model is too big: use fewer triangles"));
			}
		}
		if (!nv) falha(T("não achei nenhuma malha no modelo", "no mesh found in the model"));
		if (!nosso) falha(T("os ossos do modelo têm outros nomes: use o esqueleto do exemplo", "the bones have other names: use the skeleton from the example"));
		if (!passo && (!(Ler.v = calloc(nv, sizeof(Vert))) || !(Ler.i = malloc(ni * 4)))) ruim();
		Ler.nv = nv; Ler.ni = ni;
	}
}
// Troca o personagem. Se o arquivo não prestar, fica o que estava e erro diz por quê
static bool ler_glb(const uint8_t *b, long n) {
	memset(&Ler, 0, sizeof Ler); erro = NULL;
	Ler.cor[0] = .949f; Ler.cor[1] = .714f; Ler.cor[2] = .192f;
	if (!setjmp(volta)) ler(b, n);
	while (jbloco) { J *a = jbloco->next; free(jbloco); jbloco = a; }
	jusado = 512;
	if (erro) { free(Ler.v); free(Ler.i); return false; }
	free(Mod.v); free(Mod.i);
	Mod.v = Ler.v; Mod.i = Ler.i; Mod.nv = Ler.nv; Mod.ni = Ler.ni; Mod.npeca = Ler.npeca;
	memcpy(Mod.peca, Ler.peca, sizeof Mod.peca); Mod.magia = Ler.magia; memcpy(Mod.cor, Ler.cor, sizeof Mod.cor);
	// cada esqueleto tem um osso que só ele usa
	tipo = Ler.tem[O_ARM + 2] ? GENTE : Ler.tem[O_FLIPPER] ? PINGUIM : Ler.tem[O_CREST] ? CALOPSITA : Ler.tem[O_WING] ? AVE : Ler.tem[O_NECK] ? PERNALTA : BICHO;
	return true;
}
static bool ler_modelo(FILE *f) {
	erro = T("não consegui abrir o modelo", "could not open the model");
	if (!f) return false;
	fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
	uint8_t *b = n > 0 && n <= 64 << 20 ? malloc(n) : NULL;
	bool ok = b && fread(b, 1, n, f) == (size_t)n;
	fclose(f);
	ok = ok && ler_glb(b, n);
	free(b);
	return ok;
}
// o tanuki, copiado para dentro do programa ao compilar
#ifdef _WIN32
__asm__(".section .rdata,\"dr\"\n");
#else // globais, senão a compilação com LTO dos pacotes não acha
__asm__(".section .rodata\n.globl tanuki_glb, tanuki_fim\n.hidden tanuki_glb, tanuki_fim\n");
#endif
__asm__(".balign 8\ntanuki_glb: .incbin \"modelos/tanuki.glb\"\ntanuki_fim: .byte 0\n.text\n");
extern const uint8_t tanuki_glb[], tanuki_fim[];

// ---------- ossos ----------
#define PANCA 4.3f
static Osso cone(V a, V b, V lado) { // y vai de a até b, com o comprimento de verdade
	V y = sub(b, a); float l = len(y) + 1e-4f; V d = mul(y, 1 / l);
	V x = norm(sub(lado, mul(d, dot(lado, d))));
	return (Osso){{{x, y, cross(x, d)}}, a};
}
static void ossos(const Scene *s, Osso *o) {
	for (int i = 0; i < NOSSO; i++) o[i] = (Osso){{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}}, {0, 0, 0}};
	if (EM_PE) { for (int i = 0; i < NOSSO; i++) if (dot(s->o[i].m.c[1], s->o[i].m.c[1]) > 0) o[i] = s->o[i]; return; }
	// o corpo estica entre o quadril e o peito, sem achatar as pontas
	Osso c = cone(s->p[0].a, s->p[0].b, s->right); o[O_BELLY] = c;
	c.m.c[1] = norm(c.m.c[1]); o[O_HIPS] = c; c.o = s->p[0].b; o[O_CHEST] = c;
	o[O_BELLY].o = add(c.o = o[O_BELLY].o, mul(s->up, -PANCA * s->ps.upright)); // a pança estufa em pé
	o[O_HEAD] = (Osso){s->hm, s->hc}; o[O_HAT] = (Osso){s->lm, s->lc};
	if (alto) o[O_NECK] = s->o[O_NECK];
	// patas e rabo não esticam: a distância até o osso seguinte se ajeita na mistura dos pesos
	for (int i = 0; i < 16; i++) { Osso *q = &o[O_LEG + i]; *q = cone(s->p[2 + i].a, s->p[2 + i].b, s->right); q->m.c[1] = norm(q->m.c[1]); }
}
_Static_assert(NOSSO * 3 == 159, "mude também o tamanho de BO no shader");
static Osso inverso(Osso o) { // os eixos são perpendiculares: a inversa é a transposta sobre o quadrado
	V a = mul(o.m.c[0], 1 / dot(o.m.c[0], o.m.c[0])), b = mul(o.m.c[1], 1 / dot(o.m.c[1], o.m.c[1])), c = mul(o.m.c[2], 1 / dot(o.m.c[2], o.m.c[2]));
	Osso r = {{{{a.x, b.x, c.x}, {a.y, b.y, c.y}, {a.z, b.z, c.z}}}, {0, 0, 0}};
	r.o = mul(mv(r.m, o.o), -1);
	return r;
}

// ---------- GPU ----------
static void modelo_gl(void) {
	static const char VS[] = "#version\nprecision highp float;\n"
		"layout(location=0) in vec3 p; layout(location=1) in vec3 n; layout(location=2) in vec4 c;\n"
		"layout(location=3) in vec4 j; layout(location=4) in vec4 w; layout(location=5) in vec4 c2;\n"
		"uniform vec4 BO[159]; uniform vec4 cam; uniform vec2 modo;\n" // cam: escala x, y e deslocamento
		"out vec3 no, co;\n"
		"void main() { vec4 a = vec4(0.), b = a, d = a;\n"
		"for (int i = 0; i < 4; i++) { int k = int(j[i]) * 3; a += w[i] * BO[k]; b += w[i] * BO[k+1]; d += w[i] * BO[k+2]; }\n"
		"vec4 q = vec4(p, 1.); vec3 r = vec3(dot(a, q), dot(b, q), dot(d, q));\n"
		"no = vec3(dot(a.xyz, n), dot(b.xyz, n), dot(d.xyz, n)); co = mix(c.rgb, c2.rgb, modo.x);\n"
		"gl_Position = vec4(r.x * cam.x + cam.z, (r.y * .9131 - r.z * .4078) * cam.y + cam.w, -(r.y * .4078 + r.z * .9131) / 120., 1.); }\n";
	static const char FS[] = "#version\nprecision highp float;\nin vec3 no, co; out vec4 f; uniform vec2 modo;\n"
		"void main() { vec3 n = normalize(no); if (!gl_FrontFacing) n = -n;\n"
		"float l = dot(n, normalize(vec3(-.45, .8, .55)));\n" // a mesma luz do tanuki
		"vec3 c = mix(vec3(.106, .063, .141), co, .74 + .17 * smoothstep(-.12, .02, l) + .11 * smoothstep(.62, .74, l));\n"
		"c = mix(c, vec3(1., .914, .769), .16 * smoothstep(.68, .8, 1. - abs(dot(n, vec3(0., .4078, .9131)))) * smoothstep(.1, .4, l));\n"
		"f = vec4(mix(c, co, modo.y), 1.); }\n";
	GLint ok; GLuint p = Mod.prog = glCreateProgram();
	glAttachShader(p, shader(GL_VERTEX_SHADER, VS)); glAttachShader(p, shader(GL_FRAGMENT_SHADER, FS));
	glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) die("shader do modelo não ligou");
	Mod.ubo = glGetUniformLocation(p, "BO"); Mod.uo = glGetUniformLocation(p, "cam"); Mod.umodo = glGetUniformLocation(p, "modo");
	glGenVertexArrays(1, &Mod.vao); glBindVertexArray(Mod.vao);
	glGenBuffers(1, &Mod.vbo); glBindBuffer(GL_ARRAY_BUFFER, Mod.vbo);
	glGenBuffers(1, &Mod.ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Mod.ibo);
#define AT(i, n, t, no, c) glEnableVertexAttribArray(i); glVertexAttribPointer(i, n, t, no, sizeof(Vert), (void *)offsetof(Vert, c))
	AT(0, 3, GL_FLOAT, 0, p); AT(1, 3, GL_FLOAT, 0, n); AT(2, 4, GL_UNSIGNED_BYTE, 1, cor[0]); AT(5, 4, GL_UNSIGNED_BYTE, 1, cor[1]); AT(3, 4, GL_UNSIGNED_BYTE, 0, j); AT(4, 4, GL_FLOAT, 0, w);
}
// desenha o corpo numa textura com o dobro do tamanho; o shader principal põe
// o contorno, a sombra e os efeitos
static void modelo_desenha(const Scene *s, float ox, float oy) {
	GLint antes, rb, va; glGetIntegerv(GL_FRAMEBUFFER_BINDING, &antes);
	glGetIntegerv(GL_RENDERBUFFER_BINDING, &rb); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &va);
	if (!Mod.prog) modelo_gl();
	if (Mod.v) { // personagem novo
		glBindVertexArray(Mod.vao); glBindBuffer(GL_ARRAY_BUFFER, Mod.vbo);
		glBufferData(GL_ARRAY_BUFFER, Mod.nv * sizeof(Vert), Mod.v, GL_STATIC_DRAW);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, Mod.ni * 4, Mod.i, GL_STATIC_DRAW);
		free(Mod.v); free(Mod.i); Mod.v = NULL; Mod.i = NULL;
	}
	int w = FW * 2, h = FH * 2;
	if (Mod.w != w || Mod.h != h) {
		if (Mod.w) { glDeleteTextures(1, &Mod.tex); glDeleteRenderbuffers(1, &Mod.mscor); glDeleteRenderbuffers(1, &Mod.msprof); glDeleteFramebuffers(1, &Mod.fbo); glDeleteFramebuffers(1, &Mod.msfbo); }
		Mod.w = w; Mod.h = h;
		glGenTextures(1, &Mod.tex); glBindTexture(GL_TEXTURE_2D, Mod.tex);
		glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glGenFramebuffers(1, &Mod.fbo); glBindFramebuffer(GL_FRAMEBUFFER, Mod.fbo);
		glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, Mod.tex, 0);
		glGenFramebuffers(1, &Mod.msfbo); glBindFramebuffer(GL_FRAMEBUFFER, Mod.msfbo);
		glGenRenderbuffers(1, &Mod.mscor); glBindRenderbuffer(GL_RENDERBUFFER, Mod.mscor);
		glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_RGBA8, w, h);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, Mod.mscor);
		glGenRenderbuffers(1, &Mod.msprof); glBindRenderbuffer(GL_RENDERBUFFER, Mod.msprof);
		glRenderbufferStorageMultisample(GL_RENDERBUFFER, 4, GL_DEPTH_COMPONENT24, w, h);
		glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, Mod.msprof);
		if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) die("a placa não aceitou o desenho do modelo");
	}
	static Osso rest[NOSSO]; static int pronto = -1; Osso o[NOSSO]; float B[NOSSO * 3][4];
	if (pronto != tipo) {
		Scene r; monta(&r, repouso(), 0); ossos(&r, rest);
		for (int i = 0; i < NOSSO; i++) rest[i] = inverso(rest[i]);
		pronto = tipo;
	}
	ossos(s, o);
	for (int i = 0; i < NOSSO; i++) {
		M m = mm(o[i].m, rest[i].m); V t = add(o[i].o, mv(o[i].m, rest[i].o));
		float *q = B[i * 3];
		q[0] = m.c[0].x; q[1] = m.c[1].x; q[2] = m.c[2].x; q[3] = t.x;
		q[4] = m.c[0].y; q[5] = m.c[1].y; q[6] = m.c[2].y; q[7] = t.y;
		q[8] = m.c[0].z; q[9] = m.c[1].z; q[10] = m.c[2].z; q[11] = t.z;
	}
	glBindFramebuffer(GL_FRAMEBUFFER, Mod.msfbo); glViewport(0, 0, w, h);
	glClearColor(0, 0, 0, 0); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glUseProgram(Mod.prog); glEnable(GL_DEPTH_TEST);
	glUniform4fv(Mod.ubo, NOSSO * 3, B[0]);
	glUniform4f(Mod.uo, 2 * PX / FW, 2 * PX / FH, 2 * ox / FW - 1, 1 - 2 * oy / FH);
	glBindVertexArray(Mod.vao);
	const Pose *p = &s->ps; int olho = fabsf(p->dizzy) > .5f ? P_DIZZY : p->eye <= .4f ? P_CLOSED : p->magic > .5f && Mod.magia ? P_MAGIC : P_OPEN;
	int boca = olho == P_DIZZY ? 0 : p->mouth > .3f ? P_MOUTH : P_SHUT;
	for (int i = 0; i < Mod.npeca; i++) {
		Peca *q = &Mod.peca[i];
		if (q->part == P_SEMPRE || q->part == olho || q->part == boca || (tipo != GENTE && q->part == P_MOUTH && p->mouth > .3f)) {
			glUniform2f(Mod.umodo, EM_PE ? 0 : sstep(.3f, .7f, p->upright), q->part != P_SEMPRE); // olhos e boca não têm sombra
			glDrawElements(GL_TRIANGLES, q->count, GL_UNSIGNED_INT, (void *)(q->first * sizeof(uint32_t)));
		}
	}
	glBindVertexArray(va); glDisable(GL_DEPTH_TEST);
	glBindFramebuffer(GL_READ_FRAMEBUFFER, Mod.msfbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, Mod.fbo);
	glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
	glBindRenderbuffer(GL_RENDERBUFFER, rb); glBindFramebuffer(GL_FRAMEBUFFER, antes); glViewport(0, 0, FW, FH);
	glUseProgram(prog); glBindTexture(GL_TEXTURE_2D, Mod.tex);
}
