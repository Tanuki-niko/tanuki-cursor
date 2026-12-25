#version 300 es
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// A Hanako em 3D: campo de distância com sinal, percorrido raio a raio na GPU.
precision highp float;
precision highp int;
#define NPRIM 18
#define SS 3
uniform vec4 A[NPRIM];   // ponta a + raio
uniform vec4 B[NPRIM];   // ponta b + raio
uniform vec2 K[NPRIM];   // material, mistura
uniform mat3 HM, LM, BM; // cabeça, antena, tronco
uniform vec3 hc, lc, pel, chest, fwdg;
uniform mat3 HF[2];      // mãos: x = polegar, y = dedos, z = costas
uniform vec4 HP[2];      // centro da mão e quanto está fechada
uniform vec4 HD[2];      // direção das duas partes dos dedos
uniform vec4 magic;      // círculo mágico: centro e tamanho
uniform vec4 face;       // olho, tontura, boca, em pé
uniform vec3 fx;         // zzz, estrelas, tempo
uniform vec2 mira;       // ponto do mouse visível, carregando
uniform vec3 pop;        // risquinhos do clique: ponto e idade (0 a 1)
uniform vec2 origin;     // chão sob o corpo, em px a partir do canto de cima
uniform float PX, H;
out vec4 frag;

const float ce = 0.9131, se = 0.4078; // inclinação da câmera
const vec3 fwd = vec3(0., -se, -ce), up = vec3(0., ce, -se);
const int COAT = 0, FLUFF = 1, GLOVE = 2, SKIN = 3, BOOT = 4, TAIL = 5, FINGER = 6;
const int FACE = 7, HAIR = 8, EAR = 9, CLOTH = 10, SKIRT = 11, PALM = 12;
const int BODYBIT = 1 << 29, HEADBIT = 1 << 28, HANDBIT = 1 << 26;
const vec3 PINK = vec3(.965, .800, .863), DRESS = vec3(.525, .416, .592), PALE = vec3(1., .902, .867);
const vec3 INK = vec3(.125, .110, .149), AMBER = vec3(.949, .620, .933);
const vec3 PAPER = vec3(.980, .965, .990), BLACK = vec3(.063, .047, .078);
const vec3 VIOLET = vec3(.478, .180, .878), ROSE = vec3(.988, .706, .949), WINE = vec3(.420, .090, .570);

float ell(vec3 p, vec3 r) {
	float k0 = length(p / r), k1 = length(p / (r * r));
	return k0 * (k0 - 1.) / (k1 + 1e-5);
}
float smin(float a, float b, float k) {
	float h = max(k - abs(a - b), 0.) / k;
	return min(a, b) - h * h * k * .25;
}
float cone(vec3 p, float y0, float y1, float r0, float r1) { // tronco de cone em pé
	float h = (y1 - y0) * .5; vec2 q = vec2(length(p.xz), p.y - (y0 + y1) * .5);
	vec2 k1 = vec2(r1, h), k2 = vec2(r1 - r0, 2. * h);
	vec2 ca = vec2(q.x - min(q.x, q.y < 0. ? r0 : r1), abs(q.y) - h);
	vec2 cb = q - k1 + k2 * clamp(dot(k1 - q, k2) / dot(k2, k2), 0., 1.);
	return (cb.x < 0. && ca.y < 0. ? -1. : 1.) * sqrt(min(dot(ca, ca), dot(cb, cb)));
}
vec3 earp(vec3 h) {
	vec3 q = vec3(abs(h.x), h.yz) - vec3(8.2, 14.5, -1.);
	const float c = .9689, s = .2474;
	q = vec3(c * q.x - s * q.y, s * q.x + c * q.y, q.z);
	q.x *= 1. + .055 * (q.y + 7.);
	return q;
}
float fringe(float x) { // até onde a franja desce: uma mecha no meio e duas dos lados
	return 6.9 - 9.6 * max(0., 1. - abs(x + .6) / 3.) - 5. * smoothstep(6.5, 11., abs(x));
}
int zero; // sempre 0, mas o driver não sabe: sem isso ele repete o código de cada volta e gasta mais RAM
vec3 fq; float ft; // dentro do dedo mais próximo: posição de lado e ao longo dele
// duas partes de dedo com raio de ra a rb; u = ao longo (0 a 1), w = para as costas
float digit(vec3 q, vec2 d1, vec2 d2, float l1, float l2) {
	float a = clamp(dot(q.yz, d1), 0., l1); vec3 e1 = vec3(q.x, q.yz - d1 * a);
	vec2 k = q.yz - d1 * l1; float b = clamp(dot(k, d2), 0., l2); vec3 e2 = vec3(q.x, k - d2 * b);
	float r1 = length(e1) - 1.6 - .5 * a / l1, r2 = length(e2) - 2.1 - .1 * b / l2;
	bool f = r1 < r2;
	fq = vec3(q.x, f ? dot(e1.yz, vec2(-d1.y, d1.x)) : dot(e2.yz, vec2(-d2.y, d2.x)), 0.);
	ft = f ? a / (l1 + l2) : (l1 + b) / (l1 + l2);
	return min(r1, r2);
}
float hand(vec3 q, float c, vec4 hd, out bool finger, out vec3 ff) {
	float d = ell(q - vec3(0., .4, 0.), vec3(5.4, 5., 3.9)); finger = false; ff = vec3(0.);
	float fan = .2 * (1. - c);
	for (int i = zero; i < 4; i++) {
		float x = float(i) - 1.5, s = x * fan, k = 1. - .5 * s * s; // ângulo pequeno
		vec3 p = q - vec3(x * 2.8, 3.7 - .4 * x * x, .6);
		p.xy = vec2(k * p.x - s * p.y, s * p.x + k * p.y);
		float e = digit(p, hd.xy, hd.zw, 4., 3.4 - .3 * x * x);
		if (e < d) { finger = true; ff = vec3(fq.xy, ft); }
		d = min(d, e);
	}
	// polegar: para o lado quando aberta, por cima dos dedos quando fechada
	vec3 td = normalize(mix(vec3(.85, .55, -.25), vec3(-.55, .62, -.65), c)), t = q - mix(vec3(3.9, -.8, -.6), vec3(4.4, .4, -2.6), c);
	float b = clamp(dot(t, td), 0., 5.4), e = length(t - td * b) - 1.9 - .06 * b;
	if (e < d) { finger = true; ff = vec3(dot(t, normalize(cross(td, vec3(0., 0., 1.)))), t.z, b / 5.4); }
	return smin(d, e, .35);
}
int near; // partes do corpo que alcançam este pixel, uma por bit
vec3 hq; // coordenadas na mão ou no dedo
int bi; float bt; // peça mais próxima e a posição ao longo dela
float map(vec3 p, out int m) {
	float d = 1e9, best = 1e9; m = COAT;
	for (int i = 0; i < NPRIM; i++) {
		if ((near & (1 << i)) == 0) continue;
		vec3 ba = B[i].xyz - A[i].xyz, pa = p - A[i].xyz;
		float t = clamp(dot(pa, ba) / (dot(ba, ba) + 1e-5), 0., 1.);
		float e = length(pa - ba * t) - mix(A[i].w, B[i].w, t);
		if (e < best) { best = e; m = int(K[i].x); bi = i; bt = t; }
		d = smin(d, e, K[i].y);
	}
	if ((near & BODYBIT) != 0) {
		vec3 q = (p - pel) * BM; float L = length(chest - pel);
		float a = cone(q, -3.6, L + .5, 8.2, 4.6) - .5; // casaco
		if (a < best) { best = a; m = CLOTH; }
		d = smin(d, a, .8);
		a = cone(q, -6., 1., 9.4, 6.) - .4;
		if (a < 2.5) a -= .28 * sin(atan(q.x, q.z) * 18.) * clamp(-q.y * .2, 0., 1.); // pregas
		a *= .85;
		a = max(a, .3 - p.y);
		if (a < best) { best = a; m = SKIRT; }
		d = min(d, a);
		q.y -= L + 1.2; q.z += .8; // gola e capuz de pelo
		a = length(vec2(length(q.xz) - 4.6, q.y)) - 1.9;
		a = smin(a, ell(q - vec3(0., -1.6, -4.4), vec3(5., 3.4, 2.8)), 1.5);
		if (a < best) { best = a; m = FLUFF; }
		d = min(d, a);
	}
	for (int k = zero; k < 2; k++) {
		if ((near & (HANDBIT << k)) == 0) continue;
		vec3 q = (p - HP[k].xyz) * HF[k], ff; float a = length(q - vec3(0., 3., 0.)) - 11.; bool f;
		if (a < 2.) {
			a = hand(q, HP[k].w, HD[k], f, ff) * .9;
			if (a < best) { best = a; m = f ? FINGER : PALM; hq = f ? ff : q; }
		}
		d = min(d, a);
	}
	if ((near & HEADBIT) == 0) return d;
	vec3 h = (p - hc) * HM; // vetor * matriz = transposta
	float hb = length(h - vec3(0., 4., 0.)) - 27.;
	if (hb > 4.) return min(d, hb);
	vec3 ha = vec3(abs(h.x), h.yz);
	float e = ell(h - vec3(0., -.6, .4), vec3(12.8, 11.6, 11.8));
	e = smin(e, ell(ha - vec3(5.5, -5.6, 4.6), vec3(5.4, 4.6, 5.4)), 4.); // bochechas
	if (e < best) { best = e; m = FACE; }
	d = min(d, e);
	// cabelo: um capacete com o rosto recortado e as pontas do chanel
	float r = ell(h - vec3(0., 1.6, -.9), vec3(14.4, 13.4, 13.9));
	r = smin(r, ell(ha - vec3(9.6, -6., -1.5), vec3(4.8, 8., 7.2)), 3.);
	r = smin(r, ell(h - vec3(0., -5., -5.5), vec3(12.4, 8.6, 8.)), 3.);
	float cut = min(min(h.z - 1.5, (fringe(h.x) - h.y) / 3.2), 11.7 - ha.x + .12 * h.y);
	r = max(r, cut);
	if (r < best) { best = r; m = HAIR; }
	d = min(d, r);
	if (h.y < 1.) return d; // orelhas e antena ficam longe
	r = ell(earp(h), vec3(4.7, 8.6, 2.6)) * .8;
	if (r < best) { best = r; m = EAR; }
	d = smin(d, r, 1.);
	// antena: sobe do topo da cabeça e se enrola
	vec3 l = (p - lc) * LM;
	vec2 q = (l.xy - vec2(1.8, 7.8)) / vec2(1.15, 1.2); float a = atan(q.x, q.y) + .05; // 0 = em cima
	float w = clamp(a, -2.2, 1.3);
	r = length(vec3(q - 5. * vec2(sin(w - .05), cos(w - .05)), l.z)) - mix(1.5, .3, pow((w + 2.2) / 3.5, 2.));
	vec3 st = l - vec3(-2.7, 4.3, 0.) * clamp(dot(l, vec3(-2.7, 4.3, 0.)) / 25.8, 0., 1.);
	r = min(r, length(st) - 1.4) * .85;
	if (r < best) { best = r; m = HAIR; }
	return min(d, r);
}
float seg(vec2 p, vec2 a, vec2 b) {
	vec2 q = p - a, d = b - a;
	return length(q - d * clamp(dot(q, d) / dot(d, d), 0., 1.));
}
vec3 paint(vec3 p, int mat, out bool flt) {
	flt = false;
	if (mat == COAT) return PINK;
	if (mat == FLUFF) return PAPER;
	if (mat == SKIN) return PALE;
	if (mat == GLOVE) return INK;
	if (mat == FINGER) { // o risco corre pela lateral; a dobra e os vãos escurecem
		vec3 c = mix(VIOLET, ROSE, smoothstep(.0, .7, hq.z));
		if (hq.y > -.2 && hq.y < 1.35 && hq.x > 1.2 && abs(hq.z - .54) > .1) return INK;
		c = mix(c, VIOLET * .8, .75 * smoothstep(1.2, 2., abs(hq.x)));
		return mix(c, VIOLET, .35 * (1. - smoothstep(.0, .05, abs(hq.z - .54))));
	}
	if (mat == PALM) { // cristal nas costas da mão, entre dois riscos
		float x = abs(hq.x), y = hq.y + .6;
		if (hq.z < 1.) return INK;
		if (x / 1.7 + abs(y) / 2.3 < 1.) { flt = true; return mix(vec3(.85, .30, .80), vec3(1., .80, .98), clamp(.5 + y * .3, 0., 1.)); }
		return abs(x + abs(y) * .55 - 3.2) < .42 ? ROSE : INK;
	}
	if (mat == BOOT) { // sola rosa e um cordão
		int i = 6 + (bi - 6) / 4 * 4 + 1; vec3 dir = normalize(B[i].xyz - A[i].xyz);
		return dot(p - B[i].xyz, dir) > 2.3 ? vec3(.945, .545, .620) : INK;
	}
	if (mat == TAIL) {
		float u = float(bi - 14) + bt, z; // mechas em volta do eixo
		vec3 dir = normalize(B[bi].xyz - A[bi].xyz), q = p - mix(A[bi].xyz, B[bi].xyz, bt), sd = normalize(cross(dir, vec3(.1, 1., .2)));
		float an = atan(dot(q, sd), dot(q, cross(dir, sd))) * 1.75; z = abs(fract(an) - .5);
		if (u < 2. + z * 1.1) return u < .55 + z * .8 ? mix(WINE, VIOLET, .35) : INK;
		float id = floor(an), c = 2.55 + .8 * fract(id * .37 + .2); // riscos soltos de cor
		if (abs(u - c) / .36 + abs(fract(an) - .5) / .3 < 1.) return id - 3. * floor(id / 3.) < 1. ? vec3(.36, .33, .66) : id - 3. * floor(id / 3.) < 2. ? vec3(.80, .52, .86) : vec3(.62, .80, .97);
		return vec3(.945, .925, .975);
	}
	if (mat == SKIRT) return DRESS * .92;
	if (mat == CLOTH) {
		vec3 q = (p - pel) * BM; float L = length(chest - pel), w = 1.5 + .22 * (L - q.y);
		if (q.z < 0. || q.x < -w - .6 || q.x > w + 1.) return PINK;
		if (q.x > w - .5) { // botões
			vec2 b = vec2(q.x - w - .25, mod(q.y + 1., 3.) - 1.5);
			return length(b) < .62 ? BLACK : PINK * .95;
		}
		return abs(q.y - 1.) < .9 ? WINE * .9 : DRESS;
	}
	vec3 h = (p - hc) * HM;
	if (mat == EAR) {
		vec3 q = earp(h);
		if (q.z < 0. || length((q.xy + vec2(0., .6)) / vec2(3., 6.3)) > 1.) return INK;
		return q.y < -1.6 + 3. * abs(fract(q.x * .5) - .5) * 2. ? PAPER : mix(vec3(.25, .25, .42), vec3(.46, .45, .66), clamp(q.y * .14, 0., 1.));
	}
	if (mat == HAIR) {
		if (h.y > 14.5) return INK;
		float z = abs(fract(h.x * .28) - .5);
		if (h.y < -8.6 + 2.4 * z || (h.z > 6. && h.y < fringe(h.x) + 1.1)) return WINE;
		float g = h.y - 8.4 + .03 * h.x * h.x + 1.3 * z; // faixa de brilho
		vec3 c = mix(INK, vec3(.30, .28, .34), smoothstep(6., 13., h.y));
		return mix(c, vec3(.74, .62, .97), .9 * smoothstep(-5., 2., h.z) * exp(-g * g * (g > 0. ? .16 : .5)));
	}
	// rosto
	float ax = abs(h.x), sx = sign(h.x);
	if (h.z <= 0.) return PALE;
	vec2 e = vec2(ax - 5.7, h.y + 2.);
	if (length((e - vec2(-.3, 6.3 )) / vec2(1.6, .75)) < 1.) { flt = true; return BLACK; } // sobrancelha
	if (abs(face.y) > .5) { // olhos em espiral, bochecha rosada e boca ondulada
		vec2 o = vec2(e.x * sx, e.y); float r = length(o);
		if (r < 4.) {
			flt = true;
			float g = fract(r / 2.2 - (atan(o.y, o.x) * sign(face.y) - fx.z * 7.) / 6.2832);
			return r < 3.7 && abs(g - .5) < .24 ? VIOLET * .8 : PAPER;
		}
		if (ax < 3. && abs(h.y + 8. - .6 * sin(h.x * 2.4)) < .5) { flt = true; return INK; }
	} else if (face.x > .22) {
		vec2 o = vec2(e.x, (e.y + (1. - face.x) * 1.5) / max(face.x, .2));
		float r = length(o / vec2(3.7, 4.5));
		if (r < 1.) {
			flt = true;
			vec2 s = vec2(o.x * sx, o.y);
			if (r > .84 && o.y > -.6) return BLACK;                         // cílios
			if (magic.w > .5) { // estrela nos olhos durante a magia
				vec2 k = abs(s - vec2(-.3 * sx, -.1));
				if (sqrt(k.x / 1.9) + sqrt(k.y / 2.7) < 1.) return vec3(1.);
			} else if (length(s - vec2(1.05, 1.35)) < 1.05) return vec3(1.); // brilho
			if (magic.w < .5 && length((s - vec2(-.7, -1.2)) / vec2(.65, 1.)) < 1.) return vec3(.93, .87, 1.);
			if (length((o - vec2(-.3, -.1)) / vec2(2.5, 3.4)) < 1.) return mix(vec3(.76, .10, .96), vec3(.17, .10, .52), smoothstep(-2.4, 2., o.y));
			return mix(vec3(1.), vec3(.80, .77, .95), smoothstep(-.5, 2.5, o.y));
		}
		if (length((e - vec2(4., .6)) / vec2(1.1, .45)) < 1.) { flt = true; return BLACK; }
	} else if (e.y < 1.2 && abs(length(e - vec2(0., 1.2)) - 3.) < .6) { flt = true; return BLACK; } // fechados
	if (h.z > 5. && face.z > .12) { // boca aberta, com dentes pontudos
		vec2 q = vec2(h.x, h.y + 8.) / vec2(2.7, 2.3 * min(face.z, 1.2));
		if (length(q) < 1.) {
			flt = true;
			if (q.y > .3 + .9 * abs(fract(h.x * .75 + .5) - .5)) return PAPER;
			return length(q + vec2(0., .75)) < .7 ? vec3(1., .60, .63) : vec3(.42, .03, .08);
		}
	} else if (h.z > 5. && abs(face.y) < .5) { // sorrisinho com um dente de fora
		vec2 q = vec2(h.x, h.y + 6.6);
		if (q.y < 0. && abs(length(q) - 1.75) < .42) { flt = true; return vec3(.45, .12, .22); }
		if (abs(q.x - 1.1) < .75 && q.y + 1.7 < .1 && q.y + 1.7 > -1.2 + 1.7 * abs(q.x - 1.1)) { flt = true; return vec3(1.); }
	}
	if (length((vec2(ax, h.y) - vec2(8.6, -7.)) / vec2(2.5, 1.3)) < 1.) {
		vec2 k = fract(vec2(ax * .62, h.y * .8)) - .5; // sardas
		return length(k) < .24 ? vec3(.93, .50, .52) : vec3(1., .80, .79);
	}
	return PALE;
}
// círculo mágico: dois anéis com runas, quadrados cruzados, bolinhas e uma flor
vec4 circle(vec2 q) {
	const vec3 GLOW = vec3(.96, .10, .80);
	float R = length(q); if (R > 16.) return vec4(0.);
	float a = atan(q.y, q.x), t = fx.z * .9, w = .34, d;
	d = min(abs(R - 14.), abs(R - 11.6));
	float g = fract((a + t) * 18. / 6.2832), id = floor((a + t) * 18. / 6.2832);
	if (abs(R - 12.8) < .7 && abs(g - .5) < .32) d = min(d, abs(fract(id * .38) - .5) < .25 ? abs(abs(g - .5) - .2) * 4. : abs(R - 12.8 - (g - .5) * 1.6));
	for (int i = 0; i < 2; i++) { // quadrados
		float b = -t + float(i) * .7854; vec2 k = abs(mat2(cos(b), sin(b), -sin(b), cos(b)) * q);
		d = min(d, abs(max(k.x, k.y) - 6.4));
	}
	float s8 = (fract((a - t) * 8. / 6.2832) - .5) * .7854;
	d = min(d, abs(length(R * vec2(cos(s8), sin(s8)) - vec2(10., 0.)) - .95));
	float s6 = (fract((a + 2. * t) * 6. / 6.2832) - .5) * 1.0472;
	d = min(d, abs(length(R * vec2(cos(s6), sin(s6)) - vec2(2., 0.)) - 1.3));
	float l = clamp((w - d) * 3. + .5, 0., 1.), glow = exp(-max(d, 0.) * 1.6);
	vec3 c = mix(GLOW, vec3(1., .86, .98), clamp((w * .4 - d) * 4. + .5, 0., 1.));
	float al = max(l, max(glow * .45, R < 14. ? .16 : 0.));
	return vec4(c, al);
}
void over(inout vec4 d, vec3 c, float a) { d = vec4(c * a, a) + d * (1. - a); }

// Caminho comum às amostras de um pixel (raio r em volta do centro): anda até
// perto do corpo ou do contorno. Passou de 150: o pixel não toca a Hanako.
float approach(vec2 s, float r) {
	// a projeção é paralela: basta comparar em 2D. 5.4 = mistura + contorno
	near = length(s - vec2(hc.x, dot(hc + HM[1] * 4., up))) < 31. + r ? HEADBIT : 0;
	vec3 mid = (pel + chest) * .5;
	if (length(s - vec2(mid.x, dot(mid, up))) < 19. + r) near |= BODYBIT;
	for (int k = 0; k < 2; k++) { vec3 c = HP[k].xyz + HF[k][1] * 3.; if (length(s - vec2(c.x, dot(c, up))) < 15. + r) near |= HANDBIT << k; }
	for (int i = 0; i < NPRIM; i++) {
		vec2 a = vec2(A[i].x, dot(A[i].xyz, up)), b = vec2(B[i].x, dot(B[i].xyz, up));
		if (length(b - a) < .01) b.x += .01;
		if (seg(s, a, b) - max(A[i].w, B[i].w) < 5.4 + r) near |= 1 << i;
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
	float sl = 13. + .55 * length((chest - pel).xz);
	float r = length(vec2(dot(g, fwdg.xz) / sl, (g.x * fwdg.z - g.y * fwdg.x) / 13.));
	over(px, vec3(0.), .26 * (1. - smoothstep(.55, 1.15, r)));

	vec3 o = vec3(s.x, 0., 0.) + up * s.y - fwd * 70.;
	float md = 1e9; int m = 0; bool hit = false;
	for (int i = 0; i < 60 && t < 120.; i++) {
		float d = map(o + fwd * t, m);
		md = min(md, d);
		if (d < .04) { hit = true; break; }
		t += d * .95;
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

	if (magic.w > .02 && abs(fwdg.z) > .15) { // o raio cruza o plano do círculo, à frente dela
		float k = dot(magic.xyz - o, fwdg) / dot(fwd, fwdg);
		vec3 q = o + fwd * k - magic.xyz;
		vec4 c = circle(vec2(dot(q, vec3(fwdg.z, 0., -fwdg.x)), q.y) / magic.w);
		if (!hit || k < t) over(px, c.rgb, c.a * magic.w);
	}
	if (fx.x > .01) for (int k = 0; k < 2; k++) {
		float ph = fract(fx.z / 3.6 + float(k) * .5), z = 1.8 + 2.2 * ph;
		vec2 q = s - vec2(20. + 9. * ph + 1.5 * sin(ph * 9.), 36. + 20. * ph);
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
		vec2 q = s - vec2(hc.x + 21. * cos(a), hc.y * ce - hc.z * se + 11. + 5. * sin(a));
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
	// ponto do mouse, em pixels: igual em qualquer tamanho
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
