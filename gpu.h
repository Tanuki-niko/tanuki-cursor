// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Envio do modelo para a GPU. Precisa das funções do OpenGL e de die().
#pragma once
#include "pet.h"
#ifndef GLSL
#define GLSL "#version 300 es\n"
#endif

static GLint uA, uB, uK, uHM, uLM, uhc, ulc, upel, uchest, uBM, uHF, uHP, uHD, ugem, ufwdg, uface, ufx, uorigin, upop, umira, uPX, uH;

static GLuint shader(GLenum k, const char *src) {
	GLuint s = glCreateShader(k); GLint ok; char log[2048];
	const char *part[] = {GLSL, strchr(src, '\n') + 1}; // troca a linha da versão
	glShaderSource(s, 2, part, NULL); glCompileShader(s);
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok) { glGetShaderInfoLog(s, sizeof log, NULL, log); die(log); }
	return s;
}
static void gl_size(void) { glUniform1f(uPX, PX); glUniform1f(uH, FH); }
static void gl_program(const char *frag) {
	GLuint p = glCreateProgram(); GLint ok;
	glAttachShader(p, shader(GL_VERTEX_SHADER, "#version 300 es\nvoid main() {"
		"gl_Position = vec4(gl_VertexID == 1 ? 3. : -1., gl_VertexID == 2 ? 3. : -1., 0., 1.); }"));
	glAttachShader(p, shader(GL_FRAGMENT_SHADER, frag));
	glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok) die("shader não ligou");
	glUseProgram(p);
#define U(v, n) v = glGetUniformLocation(p, n)
	U(uA, "A"); U(uB, "B"); U(uK, "K"); U(uHM, "HM"); U(uLM, "LM"); U(uhc, "hc"); U(ulc, "lc");
	U(upel, "pel"); U(uchest, "chest"); U(uBM, "BM"); U(uHF, "HF"); U(uHP, "HP"); U(uHD, "HD"); U(ugem, "magic");
	U(ufwdg, "fwdg"); U(uface, "face"); U(ufx, "fx"); U(uorigin, "origin"); U(upop, "pop"); U(umira, "mira");
	U(uPX, "PX"); U(uH, "H");
	gl_size();
}
static void u3(GLint l, V a) { glUniform3f(l, a.x, a.y, a.z); }

static void upload(const Scene *s, float yaw, float t, float pop, float dot, float load) {
	float a[NPRIM][4], b[NPRIM][4], k[NPRIM][2];
	for (int i = 0; i < NPRIM; i++) {
		const Prim *q = &s->p[i];
		a[i][0] = q->a.x; a[i][1] = q->a.y; a[i][2] = q->a.z; a[i][3] = q->ra;
		b[i][0] = q->b.x; b[i][1] = q->b.y; b[i][2] = q->b.z; b[i][3] = q->rb;
		k[i][0] = q->mat; k[i][1] = q->blend;
	}
	glUniform4fv(uA, NPRIM, a[0]); glUniform4fv(uB, NPRIM, b[0]); glUniform2fv(uK, NPRIM, k[0]);
	glUniformMatrix3fv(uHM, 1, GL_FALSE, &s->hm.c[0].x); glUniformMatrix3fv(uLM, 1, GL_FALSE, &s->lm.c[0].x);
	u3(uhc, s->hc); u3(ulc, s->lc); u3(upel, s->pel); u3(uchest, s->chest); glUniformMatrix3fv(uBM, 1, GL_FALSE, &s->bm.c[0].x);
	glUniformMatrix3fv(uHF, 2, GL_FALSE, &s->hf[0].c[0].x);
	const V *h = s->hand;
	glUniform4fv(uHP, 2, (float[]){h[0].x, h[0].y, h[0].z, s->ps.grip[0], h[1].x, h[1].y, h[1].z, s->ps.grip[1]});
	float dir[2][4]; // direção das duas partes dos dedos; nem aberta a mão fica reta
	for (int i = 0; i < 2; i++) {
		float c = s->ps.grip[i], a = -.05f - 1.3f * c, b = a - .42f - 1.4f * c;
		dir[i][0] = cosf(a); dir[i][1] = sinf(a); dir[i][2] = cosf(b); dir[i][3] = sinf(b);
	}
	glUniform4fv(uHD, 2, dir[0]);
	glUniform4f(ugem, s->magic.x, s->magic.y, s->magic.z, s->ps.magic); u3(ufwdg, v(sinf(yaw), 0, cosf(yaw)));
	glUniform4f(uface, s->ps.eye, s->ps.dizzy, s->ps.mouth, s->ps.upright);
	glUniform3f(upop, sinf(yaw) * 20, -cosf(yaw) * 20 * .4078f, pop);
	glUniform2f(umira, dot, load);
	glUniform3f(ufx, s->ps.zzz, s->ps.stars, t);
}
