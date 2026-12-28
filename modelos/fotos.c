// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Fotografa um personagem com o mesmo desenho do programa, sem abrir janela.
//   make fotos
//   modelos/fotos x.glb foto.png              as três poses de personagens/
//   modelos/fotos x.glb folha.png tudo        todas as ações
//   modelos/fotos x.glb folha.png voltas      parado, visto de oito lados
//   modelos/fotos x.glb folha.png correndo 0  uma ação, em oito momentos, de um ângulo em graus
//   modelos/fotos --ossos 3                   as posições dos ossos, para comum.py
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <stdio.h>
#include <stdlib.h>
#include <zlib.h>
static void die(const char *m) { fprintf(stderr, "fotos: %s\n", m); exit(1); }
#include "../gpu.h"
#include "../frag.h"

typedef struct { const char *nome; float yaw, t; } Foto; // ângulo em graus: 0 = de frente, 90 = para a direita
static const char *ACOES[] = {"parado", "andando", "correndo", "sentado", "alegre", "dormindo", "tonto", "espreguica", "limpa",
	"clique", "segura", "carrega", "bolinha", "coca", "canta"}; // as duas últimas, só a calopsita
static Pose acao(const char *n, float t, float ang) {
	Pet p = {.hit = {9, 9}, .act = 9, .ang = ang, .spindir = 1};
	int s = S_GO;
	if (!strcmp(n, "parado")) p.idle = t * (tipo == CALOPSITA ? 4.8f : 2.4f);
	else if (!strcmp(n, "andando")) { p.gaitw = 1; p.phase = t; }
	else if (!strcmp(n, "correndo")) { p.gaitw = p.runw = 1; p.phase = t; }
	else if (!strcmp(n, "sentado")) { s = S_SIT; p.clk[s] = t * (tipo == CALOPSITA ? POUSO : 3.2f); }
	else if (!strcmp(n, "alegre")) { s = S_JOY; p.clk[s] = t * .62f; }
	else if (!strcmp(n, "dormindo")) { s = S_SLEEP; p.clk[s] = t * 3.6f; }
	else if (!strcmp(n, "tonto")) { s = S_DIZZY; p.clk[s] = t * DIZZYLEN; }
	else if (!strcmp(n, "espreguica")) { s = S_STRETCH; p.clk[s] = t * dura(s); }
	else if (!strcmp(n, "limpa")) { s = S_WASH; p.clk[s] = t * dura(s); }
	else if (!strcmp(n, "coca")) { s = S_COCA; p.clk[s] = t * dura(s); }
	else if (!strcmp(n, "canta")) { s = S_CANTA; p.clk[s] = t * dura(s); }
	else if (!strcmp(n, "clique")) { // passa pelos mesmos quadros do programa
		p.w[S_GO] = 1; p.ang = p.want = ang; presses[0] = 1;
		for (float c = 0; c <= t * .42f; c += .008f) step(&p, 0, 0, .008f, false);
	} else if (!strcmp(n, "segura")) { p.grab = 1; p.idle = t; p.held = 2 * t; }
	else if (!strcmp(n, "carrega")) { s = S_SIT; p.load = 1; p.lspin = t * TAU; }
	else if (!strcmp(n, "bolinha")) { p.ball = 1; p.roll = p.rollto = t * TAU; }
	else die("não conheço essa ação");
	p.w[s] = 1;
	return blend(&p);
}
static void png(const char *arq, const uint8_t *rgb, int w, int h) {
	uLongf n = compressBound((uLong)h * (w * 3 + 1)); uint8_t *cru = malloc((size_t)h * (w * 3 + 1)), *z = malloc(n);
	for (int y = 0; y < h; y++) { cru[y * (w * 3 + 1)] = 0; memcpy(cru + y * (w * 3 + 1) + 1, rgb + y * w * 3, w * 3); }
	compress2(z, &n, cru, (uLong)h * (w * 3 + 1), 9);
	FILE *f = fopen(arq, "wb"); if (!f) die("não consegui gravar a foto");
	fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
#define BE(p, x) ((p)[0] = (x) >> 24, (p)[1] = (x) >> 16, (p)[2] = (x) >> 8, (p)[3] = (x))
	uint8_t ih[13] = {0, 0, 0, 0, 0, 0, 0, 0, 8, 2}; BE(ih, w); BE(ih + 4, h);
	const struct { const char *t; const uint8_t *d; uint32_t n; } ck[3] = {{"IHDR", ih, 13}, {"IDAT", z, n}, {"IEND", ih, 0}};
	for (int i = 0; i < 3; i++) {
		uint8_t b[4]; BE(b, ck[i].n); fwrite(b, 1, 4, f); fwrite(ck[i].t, 1, 4, f); fwrite(ck[i].d, 1, ck[i].n, f);
		uLong c = crc32(crc32(0, (const uint8_t *)ck[i].t, 4), ck[i].d, ck[i].n); BE(b, c); fwrite(b, 1, 4, f);
	}
	fclose(f); free(cru); free(z);
}
static void mostra_ossos(int qual) {
	Scene s; Osso o[NOSSO]; tipo = qual; monta(&s, repouso(), 0); ossos(&s, o);
	for (int i = 0; i < NOSSO; i++) {
		if (EM_PE && !dot(s.o[i].m.c[1], s.o[i].m.c[1])) continue;
		if ((i == O_NECK && !dot(s.o[i].m.c[1], s.o[i].m.c[1])) || (!EM_PE && i >= O_ARM && i != O_NECK)) continue;
		float l = i == O_NECK || (i >= O_WING && i < O_WING + 6) ? 1 : 0; // estes já vêm com o comprimento
		if (i >= O_CREST) l = CRISTA; else if (i >= O_WING) l = ASA; else if (i >= O_FLIPPER) l = NADADEIRA; else if (!l) l = 6;
		V a = o[i].o, b = add(a, mul(o[i].m.c[1], l));
		printf("\t\"%s\": ((%.2f, %.2f, %.2f), (%.2f, %.2f, %.2f)),\n", OSSO[i], a.x, a.y, a.z, b.x, b.y, b.z);
	}
}
int main(int argc, char **argv) {
	(void)shaken;
	if (argc == 3 && !strcmp(argv[1], "--ossos")) { mostra_ossos(atoi(argv[2])); return 0; }
	if (argc < 3) die("uso: fotos modelo.glb saida.png [tudo | voltas | ação [ângulo]]");
	if (!ler_modelo(fopen(argv[1], "rb"))) die(erro);
	Foto f[64]; int n = 0, col = 4; const char *m = argc > 3 ? argv[3] : "";
	if (!*m) { f[n++] = (Foto){"andando", 55, .1f}; f[n++] = (Foto){"sentado", 35, .1f}; f[n++] = (Foto){"alegre", 0, .1f}; col = 3; }
	else if (!strcmp(m, "tudo")) {
		for (int i = 0; i < 13; i++) f[n++] = (Foto){ACOES[i], i % 2 ? -40 : 40, i == 6 ? .5f : i == 9 ? .35f : i == 12 ? 0 : .3f};
		if (tipo == CALOPSITA) for (int i = 13; i < 15; i++) f[n++] = (Foto){ACOES[i], 30, .25f};
		f[n++] = (Foto){"correndo", 90, .75f}; f[n++] = (Foto){"tonto", 0, .15f}; f[n++] = (Foto){"dormindo", 0, .5f};
	} else if (!strcmp(m, "voltas")) for (int i = 0; i < 8; i++) f[n++] = (Foto){"parado", i * 45, .1f};
	else for (int i = 0; i < 8; i++) f[n++] = (Foto){m, argc > 4 ? atof(argv[4]) : 40, i / 8.f};

	EGLDisplay d = eglGetPlatformDisplay(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, NULL); EGLConfig c; EGLint k;
	static const EGLint ca[] = {EGL_SURFACE_TYPE, 0, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_NONE}, cx[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE};
	if (!eglInitialize(d, NULL, NULL) || !eglBindAPI(EGL_OPENGL_ES_API) || !eglChooseConfig(d, ca, &c, 1, &k) || !k) die("sem OpenGL ES 3");
	eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, eglCreateContext(d, c, EGL_NO_CONTEXT, cx));
	scale = getenv("TAMANHO") ? atof(getenv("TAMANHO")) : 1.5307f; measure();
	int L = FW, A = FH + (L - FH) * (L > FH), lin = (n + col - 1) / col, W = L * col, H = A * lin;
	GLuint t, fb; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, FW, FH);
	glGenFramebuffers(1, &fb); glBindFramebuffer(GL_FRAMEBUFFER, fb); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0);
	gl_program(FRAG); glViewport(0, 0, FW, FH);
	static const uint8_t FUNDO[3] = {144, 167, 180};
	uint8_t *img = malloc((size_t)W * H * 3), *px = malloc((size_t)FW * FH * 4);
	for (int i = 0; i < W * H; i++) memcpy(img + i * 3, FUNDO, 3);
	for (int i = 0; i < n; i++) {
		float yaw = f[i].yaw * PIf / 180; Pose p = acao(f[i].nome, f[i].t, PIf / 2 - yaw); Scene s; monta(&s, p, yaw);
		desenha(&s, yaw, 1 + f[i].t, 9, 1, !strcmp(f[i].nome, "carrega"), OX, OY); glFinish();
		glReadPixels(0, 0, FW, FH, GL_RGBA, GL_UNSIGNED_BYTE, px);
		for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) {
			uint8_t *q = px + ((FH - 1 - y) * FW + x) * 4, *z = img + ((i / col * A + (A - FH) / 2 + y) * W + i % col * L + x) * 3;
			for (int e = 0; e < 3; e++) z[e] = clampf(q[e] + FUNDO[e] * (1 - q[3] / 255.f), 0, 255);
		}
	}
	png(argv[2], img, W, H);
	return 0;
}
