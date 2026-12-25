#version 300 es
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Acabamento: contorno de adesivo, sombra, ponto do mouse, estrelas, "zzz" e
// carregando. O corpo já vem desenhado por modelo.h, numa textura.
precision highp float;
precision highp int;
#define SS 3
uniform vec3 hc, pel, chest, fwdg; // cabeça, quadril, peito, frente
uniform sampler2D corpo;
uniform vec3 fx;         // zzz, estrelas, tempo
uniform vec2 mira;       // ponto do mouse visível, carregando
uniform vec3 pop;        // risquinhos do clique: ponto e idade (0 a 1)
uniform vec2 origin;     // chão sob o corpo, em px a partir do canto de cima
uniform float PX, H;
out vec4 frag;

const float ce = 0.9131, se = 0.4078; // inclinação da câmera
const vec3 INK = vec3(.180, .133, .125), AMBER = vec3(.949, .714, .192);
const vec3 PAPER = vec3(.973, .957, .918);

vec4 pele; // o corpo neste pixel, já com o contorno
int zero;  // sempre 0, mas o driver não sabe: sem isso ele repete o código de cada volta e gasta mais RAM
float seg(vec2 p, vec2 a, vec2 b) {
	vec2 q = p - a, d = b - a;
	return length(q - d * clamp(dot(q, d) / dot(d, d), 0., 1.));
}
void over(inout vec4 d, vec3 c, float a) { d = vec4(c * a, a) + d * (1. - a); }

vec4 shade(vec2 s) { // s em unidades do modelo, y para cima
	vec4 px = vec4(0.);
	// sombra
	vec3 mid = (pel + chest) * .5;
	vec2 g = vec2(s.x, -s.y / se) - mid.xz - vec2(2., 1.);
	float sl = 16. + .55 * length((chest - pel).xz);
	float r = length(vec2(dot(g, fwdg.xz) / sl, (g.x * fwdg.z - g.y * fwdg.x) / 16.));
	over(px, vec3(0.), .26 * (1. - smoothstep(.55, 1.15, r)));

	bool hit = pele.a > .5;
	px = pele + px * (1. - pele.a);
	if (fx.x > .01) for (int k = 0; k < 2; k++) {
		float ph = fract(fx.z / 3.6 + float(k) * .5), z = 1.8 + 2.2 * ph;
		vec2 q = s - vec2(17. + 9. * ph + 1.5 * sin(ph * 9.), 33. + 20. * ph);
		float d = min(min(seg(q, vec2(-z, z), vec2(z)), seg(q, vec2(z), vec2(-z))), seg(q, vec2(-z), vec2(z, -z)));
		float a = fx.x * smoothstep(0., .15, ph) * (1. - smoothstep(.7, 1., ph));
		if (d < 2.) over(px, PAPER, a);
		if (d < .85) over(px, INK, a);
	}
	float st = abs(fx.y); // o sinal é o sentido da roda
	if (st > .01) for (int k = 0; k < 5; k++) {
		// três estrelas e duas bolinhas numa roda em volta da cabeça
		float a = -fx.z * 4.4 * (fx.y < 0. ? -1. : 1.) + float(k) * 1.2566;
		if (sin(a) > 0. && hit) continue; // passa por trás
		vec2 q = s - vec2(hc.x + 21. * cos(a), hc.y * ce - hc.z * se + 9.5 + 5. * sin(a));
		float z = 1. - .22 * sin(a), tw = fx.z * 3. + float(k);
		q = mat2(cos(tw), sin(tw), -sin(tw), cos(tw)) * q / z;
		float R = length(q), lim = k % 2 == 1 ? 1.3 : 3.3 * (.72 + .28 * cos(5. * atan(q.x, q.y)));
		if (R < lim + 1.2) over(px, PAPER, st);
		if (R < lim) over(px, AMBER, st);
	}
	if (pop.z > 0. && pop.z < 1.) {
		vec2 q = s - pop.xy;
		float a = (floor(atan(q.y, q.x) / 1.0472) + .5) * 1.0472, k = 1. - (1. - pop.z) * (1. - pop.z);
		vec2 u = vec2(cos(a), sin(a));
		float d = seg(q, u * (4. + 6. * k), u * (6.5 + 4.5 * k)), w = 1.15 * (1. - pop.z * .7);
		if (d < w + 1.1) over(px, PAPER, 1. - pop.z * pop.z);
		if (d < w) over(px, AMBER, 1. - pop.z * pop.z);
	}
	// ponto do mouse, em pixels: igual em qualquer tamanho de tanuki
	vec2 q = (s - pop.xy) * PX; float d = length(q);
	if (mira.y > .01) for (int k = 0; k < 8; k++) {
		float a = float(k) * .7854, f = fract(float(k) / 8. + fx.z * 1.1);
		float e = length(q - 10. * vec2(cos(a), sin(a)));
		float r = 1. + 1.1 * f;
		over(px, INK, mira.y * .45 * (1. - smoothstep(r, r + 1.6, e)));
		over(px, mix(PAPER, AMBER, f), mira.y * (.25 + .75 * f) * clamp((r - e) * 3. + .5, 0., 1.));
	}
	if (mira.x > .01) {
		over(px, vec3(0.), mira.x * .55 * (1. - smoothstep(2.5, 7.5, length(q + vec2(-.6, 1.)))));
		over(px, PAPER, mira.x * clamp((3.9 - d) * 3. + .5, 0., 1.));
		over(px, vec3(.02), mira.x * clamp((2.5 - d) * 3. + .5, 0., 1.));
	}
	return px;
}
void main() {
	vec2 c = vec2(gl_FragCoord.x, H - gl_FragCoord.y) - .5;
	vec4 sum = vec4(0.);
	zero = int(min(fx.z, 0.));
	vec2 tam = vec2(textureSize(corpo, 0)) * .5, uv = gl_FragCoord.xy / tam;
	float borda = 0.; // o contorno: há corpo perto daqui?
	for (int k = zero; k < 32; k++) {
		float a = float(k) * .19635;
		vec2 u = vec2(cos(a), sin(a)) * PX / tam;
		borda = max(borda, max(texture(corpo, uv + u * 1.5).a, texture(corpo, uv + u * .75).a));
	}
	pele = texture(corpo, uv);
	pele += vec4(PAPER, 1.) * borda * (1. - pele.a);
	for (int k = zero; k < SS * SS; k++) {
		vec2 q = (c + (vec2(k % SS, k / SS) + .5) / float(SS) - origin) / PX;
		sum += shade(vec2(q.x, -q.y));
	}
	frag = sum / float(SS * SS);
}
