// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// tanuki-cursor: um tanuki 3D no lugar da seta do mouse, para o MangoWM (Wayland).
// As patas da frente ficam no ponto do mouse e o corpo vem atrás. Tudo é
// desenhado na GPU a cada quadro. A janela não tem área de entrada: os cliques
// passam direto. A posição do mouse vem do socket do mango.
// Uso: tanuki-cursor [tamanho] [--com-seta] [--fps] [--alternar] [--trocar]
// --alternar: se já estiver rodando, ele sai correndo pela borda da tela e fecha.
// --trocar: passa para o próximo personagem (veja personagem.h).
#define _GNU_SOURCE
#include <EGL/egl.h>
#include <errno.h>
#include <GLES3/gl3.h>
#include <glob.h>
#include <malloc.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <wayland-egl.h>
#include "layer-shell.h"
#include "xdg-output.h"
#include "image-source.h"
#include "image-copy.h"
#include "pose.h"
#include "frag.h"
#include "pet.h"
#include "mice.h"

#define MAXOUT 8
#define TEMA "tanuki-cursor" // tema de cursor transparente

typedef struct {
	uint32_t name;
	struct wl_output *wl;
	struct zxdg_output_v1 *xdg;
	int x, y, w, h;
	struct wl_surface *parent, *surf;
	struct wl_subsurface *sub;
	struct zwlr_layer_surface_v1 *layer;
	struct wl_egl_window *win;
	EGLSurface egl;
	struct wl_callback *cb; // pedido de quadro pendente
	bool ready, shown;
	double cbt; int miss;   // hora do último quadro; avisos que não chegaram
	struct ext_image_capture_source_v1 *src;
	struct ext_image_copy_capture_cursor_session_v1 *cs;
	bool inside; int hot;   // o cursor está neste monitor; código do formato
} Out;

static struct wl_display *dpy;
static struct wl_compositor *comp;
static struct wl_subcompositor *subcomp;
static struct wl_shm *shm;
static struct zwlr_layer_shell_v1 *shell;
static struct zxdg_output_manager_v1 *xom;
static struct wl_buffer *blank;
static struct wl_seat *seat; static struct wl_pointer *ptr;
static struct ext_output_image_capture_source_manager_v1 *srcm;
static struct ext_image_copy_capture_manager_v1 *capm;
static Out outs[MAXOUT];
static EGLDisplay ed; static EGLContext ec; static EGLConfig ecfg;
static volatile sig_atomic_t quit, toggle;

static double now(void) {
	struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec / 1e9;
}
static bool pt; // idioma das mensagens
#define T(p, e) (pt ? p : e)
static void die(const char *m) { fprintf(stderr, "tanuki-cursor: %s\n", m); exit(1); }
static void on_sig(int s) { (void)s; quit = 1; }
static void on_toggle(int s) { (void)s; toggle = 1; }

// ---------- mango ----------
static bool ask(const char *cmd, char *out, size_t cap) {
	const char *path = getenv("MANGO_INSTANCE_SIGNATURE");
	struct sockaddr_un a = {.sun_family = AF_UNIX};
	if (!path || strlen(path) >= sizeof a.sun_path) return false;
	strcpy(a.sun_path, path);
	int s = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (s < 0) return false;
	struct timeval tv = {.tv_usec = 100000};
	setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
	setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
	size_t n = 0;
	if (connect(s, (struct sockaddr *)&a, sizeof a) == 0 &&
		send(s, cmd, strlen(cmd), MSG_NOSIGNAL) == (ssize_t)strlen(cmd)) {
		ssize_t r;
		while (n < cap - 1 && (r = recv(s, out + n, cap - 1 - n, 0)) > 0) {
			n += r;
			if (memchr(out + n - r, '\n', r)) break;
		}
	}
	out[n] = 0;
	close(s);
	return n > 0;
}
static bool cursor(double *x, double *y) {
	char b[512];
	if (!ask("get cursorpos\n", b, sizeof b)) return false;
	char *p = strstr(b, "\"x\":"), *q = strstr(b, "\"y\":");
	if (!p || !q) return false;
	*x = strtod(p + 4, NULL); *y = strtod(q + 4, NULL);
	return true;
}
static bool fullscreen(void) {
	char b[8192];
	return ask("get focusing-client\n", b, sizeof b) && strstr(b, "\"is_fullscreen\":true");
}

// Launcher, print e outros painéis abrem na mesma camada do tanuki, por cima
// dele. O mango lista cada monitor de cima para baixo: há algo antes do tanuki?
static bool covered(void) {
	static char b[32768];
	if (!ask("get all-layers\n", b, sizeof b)) return false;
	for (char *p = b, *q; (p = strstr(p, "\"layer\":\"overlay\",\"name\":\"")); p = q) {
		q = strchr(p, '}');
		if (!q) return false;
		if (strncmp(p + 25, "\"tanuki-cursor\"", 15)) {
			// só conta se o próprio tanuki estiver no mesmo monitor, mais abaixo
			char *m = p; while (m > b && *m != '{') m--;
			size_t n = p - m; // {"monitor":"NOME",
			for (char *k = q; (k = strstr(k, "\"name\":\"tanuki-cursor\"")); k++) {
				char *w = k; while (w > b && *w != '{') w--;
				if (!strncmp(w, m, n)) return true;
			}
		}
	}
	return false;
}

// ---------- seta do sistema ----------
static char theme[128] = "default"; // o tema do usuário, lido da config do mango
static bool swap_arrow = true, arrow_off, show_fps;
static int nframes;
static struct timespec conf_seen;

// lê o tema e diz se a config mudou (o mango recarrega e a seta voltaria)
static bool read_conf(void) {
	const char *home = getenv("HOME"); char pat[512]; glob_t g;
	struct timespec last = {0}; char found[128] = "";
	snprintf(pat, sizeof pat, "%s/.config/mango/{*.conf,cfg/*.conf}", home ? home : "");
	if (glob(pat, GLOB_BRACE, NULL, &g) == 0) {
		for (size_t i = 0; i < g.gl_pathc; i++) {
			struct stat st;
			if (stat(g.gl_pathv[i], &st) < 0) continue;
			if (st.st_mtim.tv_sec > last.tv_sec || (st.st_mtim.tv_sec == last.tv_sec && st.st_mtim.tv_nsec > last.tv_nsec))
				last = st.st_mtim;
		}
	}
	bool changed = last.tv_sec != conf_seen.tv_sec || last.tv_nsec != conf_seen.tv_nsec;
	if (changed) {
		conf_seen = last;
		for (size_t i = 0; i < g.gl_pathc; i++) {
			FILE *f = fopen(g.gl_pathv[i], "r"); char l[512], v[128];
			if (!f) continue;
			while (fgets(l, sizeof l, f))
				if (sscanf(l, " cursor_theme = %127[^ \t\r\n#,]", v) == 1) strcpy(found, v);
			fclose(f);
		}
		strcpy(theme, *found ? found : "default");
	}
	globfree(&g);
	return changed;
}
static void arrow(bool visible) {
	if (!swap_arrow) return;
	char c[256], b[4096];
	snprintf(c, sizeof c, "dispatch setoption,cursor_theme,%s\n", visible ? theme : TEMA);
	ask(c, b, sizeof b);
	arrow_off = !visible;
}
static void restore(void) { if (arrow_off) arrow(true); }
static void on_crash(int s) { restore(); signal(s, SIG_DFL); raise(s); }

// ---------- wayland ----------
static void nop() {}
static void xo_pos(void *d, struct zxdg_output_v1 *x, int32_t a, int32_t b) { (void)x; Out *o = d; o->x = a; o->y = b; }
static void xo_size(void *d, struct zxdg_output_v1 *x, int32_t a, int32_t b) { (void)x; Out *o = d; o->w = a; o->h = b; }
static const struct zxdg_output_v1_listener xo_l = {
	.logical_position = xo_pos, .logical_size = xo_size, .done = (void *)nop,
	.name = (void *)nop, .description = (void *)nop};

// O compositor avisa quando o cursor troca. No tema transparente, a altura do
// ponto quente diz o formato: 1 = espera, 2 = progresso. Nenhuma imagem é capturada.
static void cs_enter(void *d, struct ext_image_copy_capture_cursor_session_v1 *c) { (void)c; ((Out *)d)->inside = true; }
static void cs_leave(void *d, struct ext_image_copy_capture_cursor_session_v1 *c) { (void)c; ((Out *)d)->inside = false; }
static void cs_hot(void *d, struct ext_image_copy_capture_cursor_session_v1 *c, int32_t x, int32_t y) { (void)c; (void)x; ((Out *)d)->hot = y; }
static const struct ext_image_copy_capture_cursor_session_v1_listener cs_l = {
	.enter = cs_enter, .leave = cs_leave, .position = (void *)nop, .hotspot = cs_hot};

static bool loading(void) {
	if (arrow_off) for (int k = 0; k < MAXOUT; k++)
		if (outs[k].cs && outs[k].inside && (outs[k].hot == 1 || outs[k].hot == 2)) return true;
	return false;
}

static void watch_cursor(Out *o) {
	if (o->cs || !ptr || !srcm || !capm) return;
	o->src = ext_output_image_capture_source_manager_v1_create_source(srcm, o->wl);
	o->cs = ext_image_copy_capture_manager_v1_create_pointer_cursor_session(capm, o->src, ptr);
	ext_image_copy_capture_cursor_session_v1_add_listener(o->cs, &cs_l, o);
}
static void unwatch_cursor(Out *o) {
	if (o->cs) ext_image_copy_capture_cursor_session_v1_destroy(o->cs);
	if (o->src) ext_image_capture_source_v1_destroy(o->src);
	o->cs = NULL; o->src = NULL; o->inside = false; o->hot = 0;
}
// O mouse pode ser ligado depois (ou o PC ainda estar iniciando)
static void seat_caps(void *d, struct wl_seat *s, uint32_t caps) {
	(void)d;
	bool has = caps & WL_SEAT_CAPABILITY_POINTER;
	if (has && !ptr) {
		ptr = wl_seat_get_pointer(s);
		for (int k = 0; k < MAXOUT; k++) if (outs[k].parent) watch_cursor(&outs[k]);
	} else if (!has && ptr) {
		for (int k = 0; k < MAXOUT; k++) unwatch_cursor(&outs[k]);
		wl_pointer_destroy(ptr); ptr = NULL;
	}
}
static const struct wl_seat_listener seat_l = {.capabilities = seat_caps, .name = (void *)nop};

static void teardown(Out *o) {
	unwatch_cursor(o);
	if (o->cb) wl_callback_destroy(o->cb);
	if (o->egl) {
		eglMakeCurrent(ed, EGL_NO_SURFACE, EGL_NO_SURFACE, ec);
		eglDestroySurface(ed, o->egl);
	}
	if (o->win) wl_egl_window_destroy(o->win);
	if (o->sub) wl_subsurface_destroy(o->sub);
	if (o->surf) wl_surface_destroy(o->surf);
	if (o->layer) zwlr_layer_surface_v1_destroy(o->layer);
	if (o->parent) wl_surface_destroy(o->parent);
	o->cb = NULL; o->egl = NULL; o->win = NULL; o->sub = NULL;
	o->surf = NULL; o->layer = NULL; o->parent = NULL;
	o->ready = o->shown = false;
}
static void ls_conf(void *d, struct zwlr_layer_surface_v1 *l, uint32_t serial, uint32_t w, uint32_t h) {
	(void)w; (void)h;
	Out *o = d;
	zwlr_layer_surface_v1_ack_configure(l, serial);
	if (!o->ready) {
		wl_surface_attach(o->parent, blank, 0, 0);
		wl_surface_damage_buffer(o->parent, 0, 0, 1, 1);
		o->ready = true;
	}
	wl_surface_commit(o->parent);
}
static void ls_closed(void *d, struct zwlr_layer_surface_v1 *l) { (void)l; teardown(d); }
static const struct zwlr_layer_surface_v1_listener ls_l = {.configure = ls_conf, .closed = ls_closed};

static void setup(Out *o) {
	// A janela "mãe" tem 1x1 px e fica parada; só a filha se move. Assim o
	// compositor não refaz layout nem dispara animações a cada passo.
	struct wl_region *none = wl_compositor_create_region(comp);
	o->parent = wl_compositor_create_surface(comp);
	o->surf = wl_compositor_create_surface(comp);
	wl_surface_set_input_region(o->parent, none);
	wl_surface_set_input_region(o->surf, none);
	wl_region_destroy(none);
	o->sub = wl_subcompositor_get_subsurface(subcomp, o->surf, o->parent);
	o->layer = zwlr_layer_shell_v1_get_layer_surface(shell, o->parent, o->wl,
		ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY, "tanuki-cursor");
	zwlr_layer_surface_v1_set_size(o->layer, 1, 1);
	zwlr_layer_surface_v1_set_anchor(o->layer,
		ZWLR_LAYER_SURFACE_V1_ANCHOR_TOP | ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT);
	zwlr_layer_surface_v1_set_exclusive_zone(o->layer, -1);
	zwlr_layer_surface_v1_add_listener(o->layer, &ls_l, o);
	wl_surface_commit(o->parent);
	o->win = wl_egl_window_create(o->surf, FW, FH);
	o->egl = eglCreateWindowSurface(ed, ecfg, (EGLNativeWindowType)o->win, NULL);
	if (!o->egl) die("eglCreateWindowSurface falhou");
	watch_cursor(o);
}
// Volta para o topo: trocar de camada e voltar põe a janela acima das outras
static void raise_all(void) {
	if (zwlr_layer_shell_v1_get_version(shell) < 2) return;
	for (int k = 0; k < MAXOUT; k++) if (outs[k].ready) {
		zwlr_layer_surface_v1_set_layer(outs[k].layer, ZWLR_LAYER_SHELL_V1_LAYER_TOP);
		wl_surface_commit(outs[k].parent);
		zwlr_layer_surface_v1_set_layer(outs[k].layer, ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY);
		wl_surface_commit(outs[k].parent);
	}
}
static bool booted;
static void add_xdg(Out *o) {
	o->xdg = zxdg_output_manager_v1_get_xdg_output(xom, o->wl);
	zxdg_output_v1_add_listener(o->xdg, &xo_l, o);
}
static void reg_add(void *d, struct wl_registry *r, uint32_t name, const char *i, uint32_t ver) {
	(void)d;
	if (!strcmp(i, wl_compositor_interface.name)) comp = wl_registry_bind(r, name, &wl_compositor_interface, 4);
	else if (!strcmp(i, wl_subcompositor_interface.name)) subcomp = wl_registry_bind(r, name, &wl_subcompositor_interface, 1);
	else if (!strcmp(i, wl_shm_interface.name)) shm = wl_registry_bind(r, name, &wl_shm_interface, 1);
	else if (!strcmp(i, zwlr_layer_shell_v1_interface.name)) shell = wl_registry_bind(r, name, &zwlr_layer_shell_v1_interface, ver < 2 ? ver : 2);
	else if (!strcmp(i, zxdg_output_manager_v1_interface.name)) xom = wl_registry_bind(r, name, &zxdg_output_manager_v1_interface, ver < 3 ? ver : 3);
	else if (!strcmp(i, wl_seat_interface.name) && !seat) {
		seat = wl_registry_bind(r, name, &wl_seat_interface, 1);
		wl_seat_add_listener(seat, &seat_l, NULL);
	}
	else if (!strcmp(i, ext_output_image_capture_source_manager_v1_interface.name)) srcm = wl_registry_bind(r, name, &ext_output_image_capture_source_manager_v1_interface, 1);
	else if (!strcmp(i, ext_image_copy_capture_manager_v1_interface.name)) capm = wl_registry_bind(r, name, &ext_image_copy_capture_manager_v1_interface, 1);
	else if (!strcmp(i, wl_output_interface.name)) {
		for (int k = 0; k < MAXOUT; k++) if (!outs[k].wl) {
			memset(&outs[k], 0, sizeof(Out));
			outs[k].name = name;
			outs[k].wl = wl_registry_bind(r, name, &wl_output_interface, 1);
			if (booted) { add_xdg(&outs[k]); setup(&outs[k]); }
			break;
		}
	}
}
static void reg_del(void *d, struct wl_registry *r, uint32_t name) {
	(void)d; (void)r;
	for (int k = 0; k < MAXOUT; k++) if (outs[k].wl && outs[k].name == name) {
		teardown(&outs[k]);
		zxdg_output_v1_destroy(outs[k].xdg);
		wl_output_destroy(outs[k].wl);
		memset(&outs[k], 0, sizeof(Out));
	}
}
static const struct wl_registry_listener reg_l = {.global = reg_add, .global_remove = reg_del};

static void frame_done(void *d, struct wl_callback *cb, uint32_t t) {
	(void)t; Out *o = d;
	wl_callback_destroy(cb); o->cb = NULL; o->miss = 0;
}
static const struct wl_callback_listener cb_l = {.done = frame_done};

// ---------- GPU ----------
static void gl_init(void) {
	static const EGLint ca[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
	static const EGLint cx[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE};
	EGLint n;
	ed = eglGetDisplay((EGLNativeDisplayType)dpy);
	if (!eglInitialize(ed, NULL, NULL) || !eglBindAPI(EGL_OPENGL_ES_API) ||
		!eglChooseConfig(ed, ca, &ecfg, 1, &n) || n < 1 ||
		!(ec = eglCreateContext(ed, ecfg, EGL_NO_CONTEXT, cx))) die(T("sem OpenGL ES 3", "no OpenGL ES 3"));
}
#include "gpu.h"
#include "personagem.h"

// desenha com o chão sob o corpo em (x, y), coordenadas globais
static void draw(const Pose *p, float yaw, double x, double y, float t, float pop, float dot, float load, bool hide) {
	Scene s; monta(&s, *p, yaw);
	double fx = floor(x), fy = floor(y);
	for (int i = 0; i < MAXOUT; i++) {
		Out *o = &outs[i];
		if (!o->ready || !o->w) continue;
		int px = (int)fx - o->x - OX, py = (int)fy - o->y - OY;
		bool vis = !hide && px < o->w && py < o->h && px + FW > 0 && py + FH > 0;
		if (!vis) {
			if (o->shown) {
				wl_surface_attach(o->surf, NULL, 0, 0);
				wl_surface_commit(o->surf); wl_surface_commit(o->parent);
				if (o->cb) { wl_callback_destroy(o->cb); o->cb = NULL; }
				o->shown = false;
			}
			continue;
		}
		if (o->cb) { // esse monitor ainda não mostrou o quadro anterior
			// Na beirada da tela o aviso pode nunca chegar: desiste e desenha de novo.
			// Se ele falta sempre (tela apagada), tenta só uma vez por segundo.
			if (now() - o->cbt < (o->miss < 40 ? .05 : 1)) continue;
			wl_callback_destroy(o->cb); o->cb = NULL; o->miss++;
		}
		o->cbt = now();
		eglMakeCurrent(ed, o->egl, o->egl, ec);
		eglSwapInterval(ed, 0);
		static bool ready;
		if (!ready) { gl_program(FRAG); ready = true; }
		glViewport(0, 0, FW, FH);
		// a fração de pixel vai para o desenho: movimento lento não treme
		desenha(&s, yaw, t, pop, dot, load, OX + (float)(x - fx), OY + (float)(y - fy));
		wl_subsurface_set_position(o->sub, px, py);
		o->cb = wl_surface_frame(o->surf);
		wl_callback_add_listener(o->cb, &cb_l, o);
		eglSwapBuffers(ed, o->egl);
		wl_surface_commit(o->parent); // aplica quadro e posição juntos
		o->shown = true; nframes++;
	}
}

static bool woke; // clique ou rolagem: desenha já, mesmo em repouso
static bool pump(int ms) {
	while (wl_display_prepare_read(dpy) != 0) if (wl_display_dispatch_pending(dpy) < 0) return false;
	wl_display_flush(dpy);
	struct pollfd pf[1 + MAXMOUSE] = {{.fd = wl_display_get_fd(dpy), .events = POLLIN}};
	for (int i = 0; i < nmice; i++) pf[1 + i] = (struct pollfd){.fd = mice[i].fd, .events = POLLIN};
	poll(pf, 1 + nmice, ms);
	if (pf[0].revents) { if (wl_display_read_events(dpy) < 0) return false; }
	else wl_display_cancel_read(dpy);
	if (read_mice()) woke = true;
	return wl_display_dispatch_pending(dpy) >= 0;
}

int main(int argc, char **argv) {
	mallopt(M_ARENA_MAX, 2); // o driver cria várias threads, cada uma guardaria memória
	bool alternate = false; const char *modelo = NULL;
	const char *lang = getenv("LC_ALL"); if (!lang || !*lang) lang = getenv("LC_MESSAGES");
	if (!lang || !*lang) lang = getenv("LANG");
	pt = lang && !strncmp(lang, "pt", 2);
	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--com-seta") || !strcmp(argv[i], "--keep-arrow")) swap_arrow = false;
		else if (!strcmp(argv[i], "--fps")) show_fps = true;
		else if (!strcmp(argv[i], "--alternar") || !strcmp(argv[i], "--toggle")) alternate = true;
		else if (!strcmp(argv[i], "--trocar") || !strcmp(argv[i], "--next")) proximo = 1;
		else if (!strcmp(argv[i], "--pasta") || !strcmp(argv[i], "--folder")) return abre_pasta();
		else if ((!strcmp(argv[i], "--modelo") || !strcmp(argv[i], "--model")) && i + 1 < argc) modelo = argv[++i];
		else if (atof(argv[i]) >= .3 && atof(argv[i]) <= 4) scale = atof(argv[i]);
		else die(T("uso: tanuki-cursor [tamanho de 0.3 a 4, padrão 0.8] [--alternar] [--trocar] [--pasta] [--com-seta] [--fps] [--modelo arquivo.glb]",
			"usage: tanuki-cursor [size from 0.3 to 4, default 0.8] [--toggle] [--next] [--folder] [--keep-arrow] [--fps] [--model file.glb]"));
	}
	measure();

	const char *rt = getenv("XDG_RUNTIME_DIR"); // uma cópia só
	char lock[4096]; snprintf(lock, sizeof lock, "%s/tanuki-cursor.lock", rt ? rt : "/tmp");
	int lf = open(lock, O_CREAT | O_RDWR | O_CLOEXEC, 0600);
	if (lf >= 0 && flock(lf, LOCK_EX | LOCK_NB) < 0) {
		char b[32] = ""; // o arquivo travado guarda o pid de quem está rodando
		if ((alternate || proximo) && read(lf, b, sizeof b - 1) > 0 && atoi(b) > 1) return kill(atoi(b), proximo ? SIGUSR2 : SIGUSR1) != 0;
		die(T("já está rodando", "already running"));
	}
	signal(SIGUSR1, on_toggle); signal(SIGUSR2, on_next);
	if (lf >= 0 && ftruncate(lf, 0) == 0) dprintf(lf, "%d\n", (int)getpid());

	double cx, cy;
	for (int i = 0; i < 50 && !cursor(&cx, &cy); i++) usleep(100000); // o mango pode estar iniciando
	if (!cursor(&cx, &cy)) die(T("não achei o mango (MANGO_INSTANCE_SIGNATURE)", "MangoWM not found (MANGO_INSTANCE_SIGNATURE)"));
	if (!(dpy = wl_display_connect(NULL))) die(T("sem Wayland", "no Wayland"));
	struct wl_registry *reg = wl_display_get_registry(dpy);
	wl_registry_add_listener(reg, &reg_l, NULL);
	wl_display_roundtrip(dpy);
	if (!comp || !subcomp || !shm || !shell || !xom) die(T("faltam protocolos do Wayland", "missing Wayland protocols"));
	personagem_inicio(modelo);
	gl_init();
	int bf = memfd_create("blank", MFD_CLOEXEC);
	if (bf < 0 || ftruncate(bf, 4) < 0) die(T("sem memória", "out of memory"));
	struct wl_shm_pool *bp = wl_shm_create_pool(shm, bf, 4);
	blank = wl_shm_pool_create_buffer(bp, 0, 1, 1, 4, WL_SHM_FORMAT_ARGB8888);
	wl_shm_pool_destroy(bp); close(bf);
	for (int k = 0; k < MAXOUT; k++) if (outs[k].wl) { add_xdg(&outs[k]); setup(&outs[k]); }
	booted = true;
	wl_display_roundtrip(dpy); wl_display_roundtrip(dpy);

	signal(SIGINT, on_sig); signal(SIGTERM, on_sig); signal(SIGHUP, on_sig);
	signal(SIGSEGV, on_crash); signal(SIGABRT, on_crash); signal(SIGFPE, on_crash);
	atexit(restore);
	srand((unsigned)time(NULL) ^ getpid());
	Pet p = {.ang = PIf / 4, .want = PIf / 4, .w = {1}, .hit = {9, 9}, .act = 9};
	double t0 = now(), last = t0 - .016, nextslow = t0 + 1;
	bool hide = fullscreen();
	// Entra correndo pela borda mais próxima e sai por ela
	enum { ENTRA, NORMAL, SAI } fase = ENTRA;
	double hx, hy = cy, x0 = 1e9, x1 = -1e9; float dot = 0;
	for (int k = 0; k < MAXOUT; k++) if (outs[k].w) { x0 = fmin(x0, outs[k].x); x1 = fmax(x1, outs[k].x + outs[k].w); }
	hx = x1 < x0 ? cx : cx - x0 < x1 - cx ? x0 - FW : x1 + FW;
	read_conf(); find_mice();
	while (!quit) {
		double t = now(); float dt = clampf(t - last, .001f, .05f);
		last = t;
		double ox = hx, oy = hy;
		cursor(&cx, &cy);
		if (toggle) { toggle = 0; if (fase == SAI) fase = ENTRA; else { fase = SAI; restore(); } }
		if (proximo) personagem_vigia();
		if (hide && fase == SAI) break;
		if (fase == NORMAL || hide) { hx = cx; hy = cy; if (fase == ENTRA) fase = NORMAL; }
		else {
			x0 = 1e9; x1 = -1e9;
			for (int k = 0; k < MAXOUT; k++) if (outs[k].w) { x0 = fmin(x0, outs[k].x); x1 = fmax(x1, outs[k].x + outs[k].w); }
			double tx = fase == ENTRA ? cx : hx - x0 < x1 - hx ? x0 - FW : x1 + FW, ty = fase == ENTRA ? cy : hy;
			double d = hypot(tx - hx, ty - hy), v = fase == ENTRA ? fmin(fmax(d * 5, 420), 1300) : 1300;
			if (d <= v * dt + 2) {
				hx = tx; hy = ty;
				if (fase == SAI) break;
				fase = NORMAL; arrow(false); // só agora a seta some
			} else { hx += (tx - hx) / d * v * dt; hy += (ty - hy) / d * v * dt; }
		}
		dot = ease(dot, fase == NORMAL, 14, dt);
		p.busy = fase == NORMAL && loading();
		// só o movimento contínuo conta como velocidade (o mango pode teleportar o mouse)
		bool jump = hypot(hx - ox, hy - oy) > 900;
		step(&p, jump ? 0 : hx - ox, jump ? 0 : hy - oy, dt, fase == NORMAL && shaken(cx, t));
		Pose q = blend(&p);
		// ancora as patas da frente no ponto do mouse
		float yaw = PIf / 2 - p.ang, reach = 20 * PX;
		draw(&q, yaw, hx - sinf(yaw) * reach, hy - cosf(yaw) * reach * .4078f, t - t0,
			(fminf(p.hit[0], p.hit[1]) - .11f) / .26f, dot, p.load, hide);

		static double nexttop;
		if (!hide && t >= nexttop) { nexttop = t + .1; if (covered()) raise_all(); }
		if (t >= nextslow) {
			nextslow = t + 1; find_mice(); if (!proximo) personagem_vigia();
			static int sec; if (++sec == 3) malloc_trim(0); // devolve o que o driver usou para compilar
			if (show_fps) { fprintf(stderr, "%d fps\n", nframes); nframes = 0; }
			bool h = fullscreen();
			if (h != hide) { hide = h; if (fase == NORMAL) arrow(hide); }
			else if (read_conf() && !hide && fase == NORMAL) arrow(false);
		}
		if (hide) { down[0] = down[1] = false; presses[0] = presses[1] = 0; wheel = 0; }
		woke = false;
		// Espera o monitor pedir o próximo quadro e lê o mouse o mais tarde
		// possível, para o tanuki não ficar para trás.
		bool calm = fase == NORMAL && p.rest > 2.5f && p.act > 1.2f && p.state != S_DRUM && p.state < S_DIZZY;
		double until = now() + (hide ? .25 : calm ? .033 : .05);
		bool waiting = true;
		while (!quit && waiting && now() < until) {
			if (!pump(hide || calm ? (int)((until - now()) * 1000) + 1 : 5)) { quit = 2; break; }
			if (calm && woke) break;
			if (hide || calm) continue;
			waiting = false;
			for (int k = 0; k < MAXOUT; k++) if (outs[k].cb) waiting = true;
		}
		if (!hide && !calm) {
			double e = now() + .006;
			while (now() < e && !quit) if (!pump((int)ceil((e - now()) * 1000))) quit = 2;
		}
	}
	restore();
	if (quit == 1) {
		for (int k = 0; k < MAXOUT; k++) if (outs[k].wl) teardown(&outs[k]);
		wl_display_flush(dpy);
	}
	return 0;
}
