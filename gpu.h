// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Envio do modelo para a GPU. Precisa das funções do OpenGL e de die().
#pragma once
#include "pet.h"
#ifndef GLSL
#define GLSL "#version 300 es\n"
#endif

static GLuint prog;
static GLint uhc, upel, uchest, ufwdg, ufx, uorigin, upop, umira, umagic, ugente, ucor, uPX, uH;

static GLuint shader(GLenum k, const char *src) {
	GLuint s = glCreateShader(k); GLint ok; char log[2048];
	const char *part[] = {GLSL, strchr(src, '\n') + 1}; // troca a linha da versão
	glShaderSource(s, 2, part, NULL); glCompileShader(s);
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok) { glGetShaderInfoLog(s, sizeof log, NULL, log); die(log); }
	return s;
}
#include "modelo.h"
static void gl_size(void) { glUniform1f(uPX, PX); glUniform1f(uH, FH); }
static void gl_program(const char *frag) {
	if (!Mod.nv && !ler_glb(tanuki_glb, tanuki_fim - tanuki_glb)) die(erro);
	GLuint p = prog = glCreateProgram(); GLint ok;
	glAttachShader(p, shader(GL_VERTEX_SHADER, "#version 300 es\nvoid main() {"
		"gl_Position = vec4(gl_VertexID == 1 ? 3. : -1., gl_VertexID == 2 ? 3. : -1., 0., 1.); }"));
	glAttachShader(p, shader(GL_FRAGMENT_SHADER, frag));
	glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok);
	if (!ok) die("shader não ligou");
	glUseProgram(p);
#define U(v, n) v = glGetUniformLocation(p, n)
	U(uhc, "hc"); U(upel, "pel"); U(uchest, "chest"); U(ufwdg, "fwdg"); U(ufx, "fx");
	U(uorigin, "origin"); U(upop, "pop"); U(umira, "mira"); U(umagic, "magic"); U(ugente, "gente"); U(ucor, "AMBER"); U(uPX, "PX"); U(uH, "H");
	gl_size();
}
static void u3(GLint l, V a) { glUniform3f(l, a.x, a.y, a.z); }

// desenha tudo; (ox, oy) é o chão sob o corpo, em pixels da janela
static void desenha(const Scene *s, float yaw, float t, float pop, float dot, float load, float ox, float oy) {
	modelo_desenha(s, ox, oy);
	u3(uhc, s->hc); u3(upel, s->pel); u3(uchest, s->chest); u3(ufwdg, v(sinf(yaw), 0, cosf(yaw)));
	glUniform3f(upop, sinf(yaw) * 20, -cosf(yaw) * 20 * .4078f, pop);
	glUniform2f(umira, dot, load);
	glUniform3f(ufx, s->ps.zzz, s->ps.stars, t);
	glUniform2f(uorigin, ox, oy);
	glUniform4f(umagic, s->magic.x, s->magic.y, s->magic.z, s->ps.magic); glUniform1f(ugente, EM_PE);
	glUniform3fv(ucor, 1, Mod.cor);
	glDrawArrays(GL_TRIANGLES, 0, 3);
}
