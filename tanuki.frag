#version 300 es
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// O tanuki em 3D: campo de distância com sinal, percorrido raio a raio na GPU.
precision highp float;
precision highp int;
#define NPRIM 18
#define SS 3
uniform vec4 A[NPRIM];   // ponta a + raio
uniform vec4 B[NPRIM];   // ponta b + raio
uniform vec2 K[NPRIM];   // material, mistura
uniform mat3 HM, LM;     // cabeça, folha
uniform vec3 hc, lc, pel, chest, rgt, upv, tip, troot, fwdg;
uniform vec4 face;       // olho, tontura, boca, em pé
uniform vec3 fx;         // zzz, estrelas, tempo
uniform vec2 mira;       // ponto do mouse visível, carregando
uniform vec3 pop;        // risquinhos do clique: ponto e idade (0 a 1)
uniform vec2 origin;     // chão sob o corpo, em px a partir do canto de cima
uniform float PX, H;
out vec4 frag;

const float ce = 0.9131, se = 0.4078; // inclinação da câmera
const vec3 fwd = vec3(0., -se, -ce), up = vec3(0., ce, -se);
const int FUR = 0, DARK = 1, TAIL = 2, HEAD = 3, EAR = 4, NOSE = 5, LEAF = 6;
const vec3 BROWN = vec3(.604, .451, .314), CREAM = vec3(.941, .875, .753);
const vec3 INK = vec3(.180, .133, .125), AMBER = vec3(.949, .714, .192);
const vec3 PAPER = vec3(.973, .957, .918), BLACK = vec3(.071, .047, .047);

float ell(vec3 p, vec3 r) {
	float k0 = length(p / r), k1 = length(p / (r * r));
	return k0 * (k0 - 1.) / (k1 + 1e-5);
}
float smin(float a, float b, float k) {
	float h = max(k - abs(a - b), 0.) / k;
	return min(a, b) - h * h * k * .25;
}
vec3 earp(vec3 h) {
	vec3 q = vec3(abs(h.x), h.yz) - vec3(10.4, 11.2, -1.);
	const float c = .9004, s = .4350;
	return vec3(c * q.x - s * q.y, s * q.x + c * q.y, q.z);
}
int zero; // sempre 0, mas o driver não sabe: sem isso ele repete o código de cada volta e gasta mais RAM
int near; // partes do corpo que alcançam este pixel, uma por bit; NPRIM = cabeça
float map(vec3 p, out int m) {
	float d = 1e9, best = 1e9; m = FUR;
	for (int i = 0; i < NPRIM; i++) {
		if ((near & (1 << i)) == 0) continue;
		vec3 ba = B[i].xyz - A[i].xyz, pa = p - A[i].xyz;
		float t = clamp(dot(pa, ba) / (dot(ba, ba) + 1e-5), 0., 1.);
		float e = length(pa - ba * t) - mix(A[i].w, B[i].w, t);
		if (e < best) { best = e; m = int(K[i].x); }
		d = smin(d, e, K[i].y);
	}
	if ((near & (1 << NPRIM)) == 0) return d;
	vec3 h = (p - hc) * HM; // vetor * matriz = transposta
	float hb = length(h) - 27.;
	if (hb > 4.) return min(d, hb);
	vec3 ha = vec3(abs(h.x), h.yz);
	float e = ell(h, vec3(15.2, 12.4, 12.));
	e = smin(e, ell(ha - vec3(11., -4.5, 0.), vec3(7., 5.6, 6.)), 5.);
	e = smin(e, ell(h - vec3(0., -4.2, 10.5), vec3(6.2, 4.4, 6.)), 4.);
	float ear = ell(earp(h), vec3(5.2, 6., 3.));
	if (e < best) { best = e; m = HEAD; }
	if (ear < best) { best = ear; m = EAR; }
	d = smin(d, smin(e, ear, 2.), 2.5);
	float no = ell(h - vec3(0., -1.9, 16.2), vec3(2.7, 2., 1.8));
	if (no < best) { best = no; m = NOSE; }
	d = min(d, no);
	vec3 l = (p - lc) * LM;
	l.y -= .035 * l.z * l.z - 1.;
	float w = 5.6 * sqrt(clamp(1. - l.z * l.z / 90., .02, 1.)) * (l.z > 0. ? 1. - l.z / 16. : 1.);
	vec3 q = abs(l) - vec3(w, .7, 9.2) + .6;
	float lf = (length(max(q, 0.)) + min(max(q.x, max(q.y, q.z)), 0.) - .6) * .8;
	lf = min(lf, length(l - vec3(0., 0., clamp(l.z, -13., -8.))) - .8);
	if (lf < best) { best = lf; m = LEAF; }
	return min(d, lf);
}
float seg(vec2 p, vec2 a, vec2 b) {
	vec2 q = p - a, d = b - a;
	return length(q - d * clamp(dot(q, d) / dot(d, d), 0., 1.));
}
vec3 paint(vec3 p, int mat, out bool flt) {
	flt = false;
	if (mat == DARK) return INK;
	if (mat == NOSE) { flt = true; return BLACK; }
	if (mat == LEAF) return abs(((p - lc) * LM).x) < .55 ? vec3(.706, .847, .416) : vec3(.384, .659, .235);
	if (mat == TAIL) return length(p - tip) < 8.5 && length(p - troot) > 9. ? INK : BROWN;
	vec3 h = (p - hc) * HM;
	if (mat == EAR) {
		vec3 q = earp(h);
		return length((q.xy - vec2(0., .1)) / vec2(3.1, 3.8)) < 1. && q.z > 0. ? vec3(.788, .604, .447) : INK;
	}
	if (mat == HEAD) {
		float ax = abs(h.x);
		vec3 c = h.z < -2.5 + .09 * (h.y + 5.) * (h.y + 5.) ? BROWN : CREAM;
		if (h.z <= 0.) return c;
		if (length(vec2((ax - 6.2) / 5.2, (h.y - 5.6) / 2.6)) < 1.) c = CREAM;
		vec2 k = vec2(ax - 7.6, h.y + .9);
		if (length(vec2(k.x * .84 - k.y * .54, k.x * .54 + k.y * .84) / vec2(6.6, 4.3)) < 1.) c = INK;
		vec2 e = vec2(ax - 6.1, h.y - .5);
		float dz = abs(face.y);
		if (dz > .5) { // olhos em espiral, bochecha rosada e boca ondulada
			vec2 o = vec2(e.x * sign(h.x), e.y - .2); float r = length(o);
			if (r < 4.3) {
				flt = true;
				float a = atan(o.y, o.x) * sign(face.y) - fx.z * 7.;
				float g = fract(r / 2.3 - a / 6.2832);
				return r < 3.9 && abs(g - .5) < .24 ? BLACK : PAPER;
			}
			if (length((vec2(ax, h.y) - vec2(11.4, -5.2)) / vec2(2.7, 1.7)) < 1.) { flt = true; return vec3(.929, .549, .482); }
			if (ax < 3.4 && h.z > 8. && abs(h.y + 6.9 - .75 * sin(h.x * 2.3)) < .55) { flt = true; return INK; }
		} else if (face.x > .22) { // a pálpebra fecha aos poucos
			vec2 o = vec2(e.x, (e.y + (1. - face.x) * 1.) / max(face.x, .2));
			float r = length(o);
			if (r < 3.3) {
				flt = true;
				if (length(vec2(e.x * sign(h.x) - .8, o.y - 1.)) < .85) return vec3(1.);
				return r < 2. ? BLACK : AMBER;
			}
		} else if (e.y > -1.4 && abs(length(e + vec2(0., 1.4)) - 2.4) < .62) { flt = true; return AMBER; }
		if (face.z > .1 && h.z > 8. && length(vec2(h.x / 2.4, (h.y + 7.2) / (1.9 * face.z))) < 1.) { flt = true; return vec3(.761, .282, .235); }
		if (h.z > 12. && ax < .45 && h.y < -3. && h.y > -5.6) return INK;
		return c;
	}
	vec3 ax = chest - pel; float L = length(ax); ax /= L;
	vec3 q = p - pel;
	float al = dot(q, ax), sd = dot(q, rgt), be = -dot(q, upv);
	vec3 four = be > 7.5 && abs(sd) < 7. ? CREAM : al / L > .72 + .012 * abs(sd) ? INK : BROWN;
	vec3 two = be > 4. && length(vec2(sd / 10.5, (al - 4.5) / 11.5)) < 1. ? CREAM : BROWN;
	return mix(four, two, smoothstep(.3, .7, face.w));
}
void over(inout vec4 d, vec3 c, float a) { d = vec4(c * a, a) + d * (1. - a); }

// Caminho comum às amostras de um pixel (raio r em volta do centro): anda até
// perto do corpo ou do contorno. Passou de 150: o pixel não toca o tanuki.
float approach(vec2 s, float r) {
	// a projeção é paralela: basta comparar em 2D. 8.4 = mistura + contorno
	near = length(s - vec2(hc.x, dot(hc, up))) < 36. + r ? 1 << NPRIM : 0;
	for (int i = 0; i < NPRIM; i++) {
		vec2 a = vec2(A[i].x, dot(A[i].xyz, up)), b = vec2(B[i].x, dot(B[i].xyz, up));
		if (length(b - a) < .01) b.x += .01;
		if (seg(s, a, b) - max(A[i].w, B[i].w) < 8.4 + r) near |= 1 << i;
	}
	if (near == 0) return 1e9;
	vec3 o = vec3(s.x, 0., 0.) + up * s.y - fwd * 70.;
	float t = 0.; int m;
	for (int i = 0; i < 80 && t < 150.; i++) {
		float d = map(o + fwd * t, m) - r;
		if (d < 3.5) return t;
		t += d * .7;
	}
	return t < 150. ? t : 1e9;
}
vec4 shade(vec2 s, float t) { // s em unidades do modelo, y para cima; t = início do raio
	vec4 px = vec4(0.);
	// sombra
	vec3 mid = (pel + chest) * .5;
	vec2 g = vec2(s.x, -s.y / se) - mid.xz - vec2(2., 1.);
	float sl = 16. + .55 * length((chest - pel).xz);
	float r = length(vec2(dot(g, fwdg.xz) / sl, (g.x * fwdg.z - g.y * fwdg.x) / 16.));
	over(px, vec3(0.), .26 * (1. - smoothstep(.55, 1.15, r)));

	vec3 o = vec3(s.x, 0., 0.) + up * s.y - fwd * 70.;
	float md = 1e9; int m = 0; bool hit = false;
	for (int i = 0; i < 80 && t < 150.; i++) {
		float d = map(o + fwd * t, m);
		md = min(md, d);
		if (d < .04) { hit = true; break; }
		t += d * .85;
	}
	if (hit) {
		vec3 p = o + fwd * t, n = vec3(0.); int q;
		for (int i = zero; i < 4; i++) {
			vec3 e = vec3(i % 3 == 0, i > 1, i % 2 == 1) * 2. - 1.;
			n += e * map(p + e * .12, q);
		}
		n = normalize(n);
		bool flt; vec3 c = paint(p, m, flt);
		if (!flt) {
			float l = dot(n, normalize(vec3(-.45, .8, .55)));
			c = mix(vec3(.106, .063, .141), c, .74 + .17 * smoothstep(-.12, .02, l) + .11 * smoothstep(.62, .74, l));
			c = mix(c, vec3(1., .914, .769), .16 * smoothstep(.68, .8, 1. - abs(dot(n, fwd))) * smoothstep(.1, .4, l));
		}
		over(px, c, 1.);
	} else over(px, PAPER, clamp((1.5 - md) * PX * float(SS) + .5, 0., 1.)); // contorno de adesivo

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
	vec2 mid = (c + .5 - origin) / PX;
	float t = approach(vec2(mid.x, -mid.y), .5 / PX);
	for (int k = zero; k < SS * SS; k++) {
		vec2 q = (c + (vec2(k % SS, k / SS) + .5) / float(SS) - origin) / PX;
		sum += shade(vec2(q.x, -q.y), t);
	}
	frag = sum / float(SS * SS);
}
