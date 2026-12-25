// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// tanuki-cursor para os ambientes comuns do Linux: KDE Plasma, GNOME, Cinnamon,
// XFCE, MATE e outros em X11.
// O modelo e o comportamento são os mesmos das outras versões (pet.h, gpu.h).
//
// O tanuki é uma janela X11 pequena, transparente e sem área de clique. Em X11
// tudo vem do próprio servidor. Em Wayland ela passa pelo XWayland, e a posição
// do mouse chega por D-Bus: no GNOME pela extensão, no KDE por um script que
// este programa carrega no KWin e retira ao sair.
#define _GNU_SOURCE
#include <dbus/dbus.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <malloc.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <time.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/shape.h>
#include <X11/extensions/Xfixes.h>
#include <X11/extensions/XInput2.h>
#include <X11/extensions/Xrandr.h>
#include "../frag.h"
#include "../pet.h"
#include "../mice.h"
#include "kwin.h"

#define NAME "io.github.tanuki_niko.TanukiCursor"
#define OBJ "/io/github/tanuki_niko/TanukiCursor"
#define TEMA "tanuki-ponto" // tema de cursor em forma de ponto, usado no KDE

static enum { X11, GNOME, KDE } mode;
static bool pt;             // idioma das mensagens
#define T(p, e) (pt ? p : e)
static volatile sig_atomic_t quit, toggle;
static bool swap_arrow = true, arrow_off;

static Display *X; static Window root, win;
static EGLDisplay ed; static EGLContext ec; static EGLSurface es;

static void restore(void);
static double now(void) {
	struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
	return t.tv_sec + t.tv_nsec / 1e9;
}
static void die(const char *m) { fprintf(stderr, "tanuki-cursor: %s\n", m); exit(1); }
#include "../gpu.h"
#include "../personagem.h"

static void on_sig(int s) { (void)s; quit = 1; }
static void on_toggle(int s) { (void)s; toggle = 1; }

// ---------- D-Bus (só em Wayland) ----------
static DBusConnection *bus;
static struct { double x, y, w, h, at; unsigned buttons, flags; } told; // o que o ambiente informou

static bool number(DBusMessageIter *i, double *out) { // o KWin manda int ou double
	switch (dbus_message_iter_get_arg_type(i)) {
	case DBUS_TYPE_INT32: { dbus_int32_t v; dbus_message_iter_get_basic(i, &v); *out = v; break; }
	case DBUS_TYPE_UINT32: { dbus_uint32_t v; dbus_message_iter_get_basic(i, &v); *out = v; break; }
	case DBUS_TYPE_DOUBLE: dbus_message_iter_get_basic(i, out); break;
	default: return false;
	}
	dbus_message_iter_next(i);
	return true;
}
static void bus_read(void) {
	if (!bus) return;
	dbus_connection_read_write(bus, 0);
	DBusMessage *m;
	while ((m = dbus_connection_pop_message(bus))) {
		if (dbus_message_is_method_call(m, NAME, "Pos")) {
			DBusMessageIter i; double v[6]; int n = 0;
			if (dbus_message_iter_init(m, &i)) while (n < 6 && number(&i, &v[n])) n++;
			if (n == 6) {
				told.x = v[0]; told.y = v[1]; told.buttons = v[2]; told.flags = v[3];
				told.w = v[4]; told.h = v[5]; told.at = now();
			}
			if (!dbus_message_get_no_reply(m)) {
				DBusMessage *r = dbus_message_new_method_return(m);
				dbus_connection_send(bus, r, NULL); dbus_message_unref(r);
			}
		} else if (dbus_message_is_signal(m, DBUS_INTERFACE_LOCAL, "Disconnected")) quit = 1;
		dbus_message_unref(m);
	}
}
static bool owned(const char *n) { return bus && dbus_bus_name_has_owner(bus, n, NULL); }
static void bus_init(void) {
	bus = dbus_bus_get(DBUS_BUS_SESSION, NULL);
	if (!bus) die(T("sem D-Bus", "no D-Bus session"));
	dbus_connection_set_exit_on_disconnect(bus, FALSE);
	if (dbus_bus_request_name(bus, NAME, DBUS_NAME_FLAG_DO_NOT_QUEUE, NULL) != DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER)
		die(T("já está rodando", "already running"));
}

// ---------- KDE em Wayland ----------
static DBusMessage *kwin(const char *method, const char *a, const char *b) {
	DBusMessage *m = dbus_message_new_method_call("org.kde.KWin", "/Scripting", "org.kde.kwin.Scripting", method), *r;
	if (b) dbus_message_append_args(m, DBUS_TYPE_STRING, &a, DBUS_TYPE_STRING, &b, DBUS_TYPE_INVALID);
	else if (a) dbus_message_append_args(m, DBUS_TYPE_STRING, &a, DBUS_TYPE_INVALID);
	r = dbus_connection_send_with_reply_and_block(bus, m, 3000, NULL);
	dbus_message_unref(m);
	return r;
}
static void kwin_unload(void) { DBusMessage *r = kwin("unloadScript", NAME, NULL); if (r) dbus_message_unref(r); }
static void kwin_load(void) {
	const char *rt = getenv("XDG_RUNTIME_DIR"); char p[4096];
	snprintf(p, sizeof p, "%s/tanuki-cursor.js", rt ? rt : "/tmp");
	FILE *f = fopen(p, "w");
	if (!f || fputs(KWIN_JS, f) < 0 || fclose(f)) die(T("não consegui gravar o script do KWin", "could not write the KWin script"));
	kwin_unload(); // sobra de uma vez anterior
	DBusMessage *r = kwin("loadScript", p, NAME), *s = kwin("start", NULL, NULL);
	if (!r || !s) die(T("o KWin não aceitou o script", "KWin did not accept the script"));
	dbus_message_unref(r); dbus_message_unref(s);
}

// O KDE não deixa esconder a seta, então ela vira um ponto por um tema de cursor.
// O tema do usuário fica anotado, para voltar mesmo depois de uma queda.
static char theme[256];
static void conf_path(char *p, size_t n, const char *f) {
	const char *c = getenv("XDG_CONFIG_HOME"), *h = getenv("HOME");
	if (c && *c) snprintf(p, n, "%s/%s", c, f); else snprintf(p, n, "%s/.config/%s", h ? h : "", f);
}
static bool safe(const char *s) { // vai para uma linha de configuração e um argumento
	if (!*s || *s == '-') return false;
	for (; *s; s++) if ((unsigned char)*s < 32 || *s == '/') return false;
	return true;
}
static void read_theme(void) {
	char p[4096], l[512], v[256]; FILE *f;
	strcpy(theme, "breeze_cursors");
	static const char *const files[] = {"kdedefaults/kcminputrc", "kcminputrc"}; // o do tema global, o do usuário
	for (int i = 0; i < 2; i++) {
		conf_path(p, sizeof p, files[i]);
		if (!(f = fopen(p, "r"))) continue;
		for (bool in = false; fgets(l, sizeof l, f);) {
			if (*l == '[') in = !strncmp(l, "[Mouse]", 7);
			else if (in && sscanf(l, "cursorTheme=%255[^\r\n]", v) == 1 && safe(v)) strcpy(theme, v);
		}
		fclose(f);
	}
	conf_path(p, sizeof p, "tanuki-cursor-tema");
	if (!strcmp(theme, TEMA)) { // ficou assim numa queda
		strcpy(theme, "breeze_cursors");
		if ((f = fopen(p, "r"))) { if (fscanf(f, "%255[^\r\n]", v) == 1 && safe(v) && strcmp(v, TEMA)) strcpy(theme, v); fclose(f); }
	}
	if ((f = fopen(p, "w"))) { fprintf(f, "%s\n", theme); fclose(f); }
}
static void set_theme(const char *t) {
	pid_t c = fork();
	if (!c) {
		int n = open("/dev/null", O_RDWR); dup2(n, 1); dup2(n, 2);
		execlp("plasma-apply-cursortheme", "plasma-apply-cursortheme", t, NULL);
		_exit(127);
	}
	// espera, para duas trocas seguidas não se atropelarem
	if (c > 0) waitpid(c, NULL, 0);
}

// ---------- seta ----------
static void arrow(bool visible) {
	if (!swap_arrow || arrow_off == !visible) return;
	arrow_off = !visible;
	if (mode == X11) { // vale só enquanto o programa vive: numa queda a seta volta sozinha
		if (visible) XFixesShowCursor(X, root); else XFixesHideCursor(X, root);
		XFlush(X);
	} else if (mode == GNOME) {
		DBusMessage *s = dbus_message_new_signal(OBJ, NAME, "Arrow"); dbus_bool_t v = visible;
		dbus_message_append_args(s, DBUS_TYPE_BOOLEAN, &v, DBUS_TYPE_INVALID);
		dbus_connection_send(bus, s, NULL); dbus_connection_flush(bus); dbus_message_unref(s);
	} else set_theme(visible ? theme : TEMA);
}
static void restore(void) { arrow(true); }

// ---------- X11 ----------
static int xi_op, fix_ev, W, H;
static bool busy_cursor;
static Atom A_active, A_state, A_full, A_cm;

static int x_error(Display *d, XErrorEvent *e) { (void)d; (void)e; return 0; } // janelas somem a qualquer hora

// Um cursor parado tem nome. Os quadros de um animado chegam sem nome, um após o
// outro, e na prática só os de espera são animados.
static int frames; static double frame_at;
static void cursor_shape(void) {
	XFixesCursorImage *c = XFixesGetCursorImage(X);
	if (!c) return;
	static const char *const names[] = {"wait", "watch", "progress", "left_ptr_watch", "half-busy"};
	static int w, h;
	double t = now();
	busy_cursor = false;
	for (size_t i = 0; c->name && i < sizeof names / sizeof *names; i++) busy_cursor |= !strcmp(c->name, names[i]);
	if (c->name && *c->name) frames = 0;
	else frames = t - frame_at < .25 && c->width == w && c->height == h ? frames + 1 : 1;
	frame_at = t; w = c->width; h = c->height;
	XFree(c);
}
static bool x_busy(void) { return busy_cursor || (frames >= 4 && now() - frame_at < .4); }
static int x_gone(Display *d) { // o servidor caiu ou a sessão acabou: nada mais de X
	(void)d;
	if (mode != X11) restore();
	_exit(1);
}
static void x_read(void) {
	while (XPending(X)) {
		XEvent e; XNextEvent(X, &e);
		if (e.type == ConfigureNotify && e.xconfigure.window == root) { W = e.xconfigure.width; H = e.xconfigure.height; }
		else if (e.type == fix_ev + XFixesCursorNotify) cursor_shape();
		else if (e.type == GenericEvent && e.xcookie.extension == xi_op && XGetEventData(X, &e.xcookie)) {
			XIRawEvent *r = e.xcookie.data; int b = r->detail == 1 ? 0 : r->detail == 3 ? 1 : -1;
			bool press = e.xcookie.evtype == XI_RawButtonPress;
			if (b >= 0) { down[b] = press; presses[b] += press; }
			else if (press && (r->detail == 4 || r->detail == 5)) wheel += r->detail == 4 ? 1 : -1;
			XFreeEventData(X, &e.xcookie);
		}
	}
}
static void *prop(Window w, Atom a, Atom type, unsigned long *n) {
	Atom t; int f; unsigned long left; unsigned char *d = NULL; *n = 0;
	if (XGetWindowProperty(X, w, a, 0, 64, False, type, &t, &f, n, &left, &d) || t != type || !*n) { if (d) XFree(d); *n = 0; return NULL; }
	return d;
}
static bool x_fullscreen(void) {
	unsigned long n; Window *a = prop(root, A_active, XA_WINDOW, &n), w = 0; bool full = false;
	if (a) { w = *a; XFree(a); }
	if (!w) return false;
	Atom *s = prop(w, A_state, XA_ATOM, &n);
	for (unsigned long i = 0; i < n; i++) full |= s[i] == A_full;
	if (s) XFree(s);
	return full;
}
static double refresh(void) {
	XRRScreenResources *r = XRRGetScreenResourcesCurrent(X, root); double hz = 0;
	for (int i = 0; r && i < r->ncrtc; i++) {
		XRRCrtcInfo *c = XRRGetCrtcInfo(X, r, r->crtcs[i]);
		for (int k = 0; c && k < r->nmode; k++)
			if (r->modes[k].id == c->mode && r->modes[k].hTotal && r->modes[k].vTotal)
				hz = fmax(hz, (double)r->modes[k].dotClock / ((double)r->modes[k].hTotal * r->modes[k].vTotal));
		if (c) XRRFreeCrtcInfo(c);
	}
	if (r) XRRFreeScreenResources(r);
	return hz < 30 ? 60 : fmin(hz, 165);
}

static void x_init(void) {
	XSetErrorHandler(x_error); XSetIOErrorHandler(x_gone);
	root = DefaultRootWindow(X); W = DisplayWidth(X, DefaultScreen(X)); H = DisplayHeight(X, DefaultScreen(X));
	int a, b, er;
	if (!XFixesQueryExtension(X, &fix_ev, &er)) die(T("falta o XFixes", "XFixes is missing"));
	if (XFixesQueryVersion(X, &a, &b), a < 4) die(T("XFixes antigo demais", "XFixes is too old"));
	A_active = XInternAtom(X, "_NET_ACTIVE_WINDOW", False); A_state = XInternAtom(X, "_NET_WM_STATE", False);
	A_full = XInternAtom(X, "_NET_WM_STATE_FULLSCREEN", False);
	char cm[32]; snprintf(cm, sizeof cm, "_NET_WM_CM_S%d", DefaultScreen(X)); A_cm = XInternAtom(X, cm, False);
	XSelectInput(X, root, StructureNotifyMask);
	if (mode == X11) {
		for (int i = 0; i < 100 && !XGetSelectionOwner(X, A_cm); i++) usleep(100000); // o ambiente pode estar abrindo
		if (!XGetSelectionOwner(X, A_cm))
			die(T("a transparência está desligada. Ative a composição de janelas (no XFCE: Ajustes do gerenciador de janelas > Compositor)",
				"transparency is off. Turn on window compositing (on XFCE: Window Manager Tweaks > Compositor)"));
		XFixesSelectCursorInput(X, root, XFixesDisplayCursorNotifyMask); cursor_shape();
		if (XQueryExtension(X, "XInputExtension", &xi_op, &a, &b)) {
			unsigned char m[XIMaskLen(XI_LASTEVENT)] = {0}; XIEventMask em = {XIAllMasterDevices, sizeof m, m};
			int maj = 2, min = 1; XIQueryVersion(X, &maj, &min);
			XISetMask(m, XI_RawButtonPress); XISetMask(m, XI_RawButtonRelease);
			XISelectEvents(X, root, &em, 1);
		}
	}
	// janela com transparência
	static const EGLint ca[] = {EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
		EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8, EGL_NONE};
	static const EGLint cx[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE};
	const char *nogl = T("sem OpenGL ES 3", "OpenGL ES 3 is not available");
	EGLConfig cf[64], use = NULL; EGLint n = 0; XVisualInfo *vi = NULL;
	ed = eglGetDisplay((EGLNativeDisplayType)X);
	if (!eglInitialize(ed, NULL, NULL) || !eglBindAPI(EGL_OPENGL_ES_API) || !eglChooseConfig(ed, ca, cf, 64, &n)) die(nogl);
	for (int i = 0; i < n && !use; i++) {
		EGLint id; int k; XVisualInfo q;
		eglGetConfigAttrib(ed, cf[i], EGL_NATIVE_VISUAL_ID, &id); q.visualid = id;
		if (vi) XFree(vi);
		vi = XGetVisualInfo(X, VisualIDMask, &q, &k);
		if (vi && vi->depth == 32) use = cf[i];
	}
	if (!use) die(nogl);
	XSetWindowAttributes at = {.override_redirect = True, .border_pixel = 0, .background_pixmap = None,
		.colormap = XCreateColormap(X, root, vi->visual, AllocNone)};
	win = XCreateWindow(X, root, -FW, -FH, FW, FH, 0, 32, InputOutput, vi->visual,
		CWOverrideRedirect | CWBorderPixel | CWBackPixmap | CWColormap, &at);
	XFree(vi);
	XStoreName(X, win, "Tanuki");
	XClassHint ch = {(char *)"tanuki-cursor", (char *)"tanuki-cursor"}; XSetClassHint(X, win, &ch);
	Atom kind = XInternAtom(X, "_NET_WM_WINDOW_TYPE_DND", False); // sem sombra nem animação de abrir
	XChangeProperty(X, win, XInternAtom(X, "_NET_WM_WINDOW_TYPE", False), XA_ATOM, 32, PropModeReplace, (unsigned char *)&kind, 1);
	XserverRegion none = XFixesCreateRegion(X, NULL, 0); // os cliques passam direto
	XFixesSetWindowShapeRegion(X, win, ShapeInput, 0, 0, none); XFixesDestroyRegion(X, none);
	if (!(ec = eglCreateContext(ed, use, EGL_NO_CONTEXT, cx)) ||
		!(es = eglCreateWindowSurface(ed, use, (EGLNativeWindowType)win, NULL)) || !eglMakeCurrent(ed, es, es, ec)) die(nogl);
	eglSwapInterval(ed, 0);
	glViewport(0, 0, FW, FH);
	gl_program(FRAG);
}

static bool shown;
static void show(bool on) {
	if (on == shown) return;
	shown = on;
	if (on) XMapRaised(X, win); else XUnmapWindow(X, win);
	XFlush(X);
}
static int nframes;
// desenha com o chão sob o corpo em (x, y), em pixels do X
static void draw(const Pose *p, float yaw, double x, double y, float t, float pop, float dot, float load) {
	Scene s; monta(&s, *p, yaw);
	double fx = floor(x), fy = floor(y);
	// a fração de pixel vai para o desenho: movimento lento não treme
	desenha(&s, yaw, t, pop, dot, load, OX + (float)(x - fx), OY + (float)(y - fy));
	eglSwapBuffers(ed, es);
	XMoveWindow(X, win, (int)fx - OX, (int)fy - OY);
	XFlush(X);
	nframes++;
}

// posição do mouse em pixels do X; o XWayland pode usar outra escala
static void where(double *x, double *y) {
	if (mode == X11) {
		Window a, b; int rx, ry, wx, wy; unsigned m;
		if (XQueryPointer(X, root, &a, &b, &rx, &ry, &wx, &wy, &m)) { *x = rx; *y = ry; }
	} else if (told.w > 0 && told.h > 0) { *x = told.x * W / told.w; *y = told.y * H / told.h; }
}

// espera até `until`, tratando o que chegar; volta antes se algo aconteceu e `wake`
static void wait_until(double until, bool wake) {
	for (;;) {
		x_read(); bus_read();
		bool any = read_mice();
		double left = until - now();
		if (left <= 0 || quit || toggle || (wake && (any || presses[0] || presses[1] || wheel != 0))) return;
		struct pollfd pf[2 + MAXMOUSE] = {{.fd = ConnectionNumber(X), .events = POLLIN}}; int n = 1, fd;
		if (bus && dbus_connection_get_unix_fd(bus, &fd)) pf[n++] = (struct pollfd){.fd = fd, .events = POLLIN};
		for (int i = 0; i < nmice; i++) pf[n++] = (struct pollfd){.fd = mice[i].fd, .events = POLLIN};
		struct timespec ts = {(time_t)left, (long)((left - floor(left)) * 1e9)};
		int r = ppoll(pf, n, &ts, NULL);
		if (r > 0 && (pf[0].revents & (POLLHUP | POLLERR))) { quit = 1; return; }
		if (r > 0 && wake && mode != X11) { bus_read(); return; } // o mouse mexeu
	}
}

static bool has(const char *list, const char *w) { return list && strcasestr(list, w); }

int main(int argc, char **argv) {
	mallopt(M_ARENA_MAX, 2);
	bool alternate = false, fps = false; const char *modelo = NULL;
	const char *lang = getenv("LC_ALL"); if (!lang || !*lang) lang = getenv("LC_MESSAGES");
	if (!lang || !*lang) lang = getenv("LANG");
	pt = lang && !strncmp(lang, "pt", 2);
	for (int i = 1; i < argc; i++) {
		if (!strcmp(argv[i], "--com-seta") || !strcmp(argv[i], "--keep-arrow")) swap_arrow = false;
		else if (!strcmp(argv[i], "--fps")) fps = true;
		else if (!strcmp(argv[i], "--alternar") || !strcmp(argv[i], "--toggle")) alternate = true;
		else if (!strcmp(argv[i], "--trocar") || !strcmp(argv[i], "--next")) proximo = 1;
		else if (!strcmp(argv[i], "--pasta") || !strcmp(argv[i], "--folder")) return abre_pasta();
		else if ((!strcmp(argv[i], "--modelo") || !strcmp(argv[i], "--model")) && i + 1 < argc) modelo = argv[++i];
		else if (atof(argv[i]) >= .3 && atof(argv[i]) <= 4) scale = atof(argv[i]);
		else die(T("uso: tanuki-cursor [tamanho de 0.3 a 4, padrão 0.8] [--alternar] [--trocar] [--pasta] [--com-seta] [--fps] [--modelo arquivo.glb]",
			"usage: tanuki-cursor [size from 0.3 to 4, default 0.8] [--toggle] [--next] [--folder] [--keep-arrow] [--fps] [--model file.glb]"));
	}
	const char *rt = getenv("XDG_RUNTIME_DIR"); // uma cópia só
	char lock[4096]; snprintf(lock, sizeof lock, "%s/tanuki-cursor.lock", rt ? rt : "/tmp");
	int lf = open(lock, O_CREAT | O_RDWR | O_CLOEXEC, 0600);
	if (lf >= 0 && flock(lf, LOCK_EX | LOCK_NB) < 0) {
		char b[32] = "";
		if ((alternate || proximo) && read(lf, b, sizeof b - 1) > 0 && atoi(b) > 1) return kill(atoi(b), proximo ? SIGUSR2 : SIGUSR1) != 0;
		die(T("já está rodando", "already running"));
	}
	signal(SIGUSR1, on_toggle); signal(SIGUSR2, on_next);
	if (lf >= 0 && ftruncate(lf, 0) == 0) dprintf(lf, "%d\n", (int)getpid());

	const char *wl = getenv("WAYLAND_DISPLAY"), *type = getenv("XDG_SESSION_TYPE"), *de = getenv("XDG_CURRENT_DESKTOP");
	if ((wl && *wl) || (type && !strcmp(type, "wayland"))) {
		bus_init();
		for (int i = 0; i < 50 && !owned("org.gnome.Shell") && !owned("org.kde.KWin"); i++) usleep(100000);
		if (owned("org.gnome.Shell") || has(de, "gnome")) mode = GNOME;
		else if (owned("org.kde.KWin")) mode = KDE;
		else die(T("este ambiente Wayland não é suportado. Funciona no GNOME, no KDE Plasma, no MangoWM e em sessões X11",
			"this Wayland desktop is not supported. It works on GNOME, KDE Plasma, MangoWM and X11 sessions"));
	}
	if (!(X = XOpenDisplay(NULL))) die(mode == X11 ? T("sem servidor X", "no X server") : T("falta o XWayland", "XWayland is missing"));
	measure();
	personagem_inicio(modelo);
	x_init();
	if (mode == KDE) { read_theme(); kwin_load(); }
	atexit(restore);
	signal(SIGINT, on_sig); signal(SIGTERM, on_sig); signal(SIGHUP, on_sig);
	if (mode != X11) { // em X11 os cliques já vêm do servidor
		find_mice();
		double lim = now() + 10;
		while (!told.at && now() < lim && !quit) wait_until(now() + .1, false);
		if (quit) return 0;
		if (!told.at) {
			if (mode == KDE) kwin_unload();
			die(mode == KDE ? T("o KDE não informou a posição do mouse", "KDE did not report the pointer position")
				: T("a extensão do GNOME não respondeu. Saia da sessão, entre de novo e ative \"Tanuki Cursor\" em Extensões",
					"the GNOME extension did not answer. Log out, log back in and enable \"Tanuki Cursor\" in Extensions"));
		}
	}

	srand((unsigned)time(NULL) ^ getpid());
	Pet p = {.ang = PIf / 4, .want = PIf / 4, .w = {1}, .hit = {9, 9}, .act = 9};
	double cx = 0, cy = 0; where(&cx, &cy);
	enum { ENTRA, NORMAL, SAI } fase = ENTRA;
	double hx = cx < W - cx ? -FW : W + FW, hy = cy, t0 = now(), last = t0 - .016, nextslow = 0, period = 1 / refresh(), next = t0;
	float dot = 0; bool full = false; int slow = 0;
	while (!quit) {
		double t = now(); float dt = clampf(t - last, .001f, .05f);
		last = t;
		double ox = hx, oy = hy;
		where(&cx, &cy);
		if (t >= nextslow) {
			nextslow = t + .25; slow++;
			if (mode == X11) full = x_fullscreen(); else if (slow % 8 == 0) find_mice();
			if (shown) XRaiseWindow(X, win);
			if (slow == 12) malloc_trim(0); // devolve o que o driver usou para compilar
			if (fps && slow % 4 == 0) { fprintf(stderr, "%d fps\n", nframes); nframes = 0; }
			if (slow % 4 == 0) personagem_vigia();
			if (slow % 40 == 0) period = 1 / refresh();
		}
		if (mode != X11) full = told.flags & 1;
		if (mode == GNOME && !nmice) for (int b = 0; b < 2; b++) { // sem a regra do udev, os botões vêm da extensão
			bool d = told.buttons >> b & 1;
			presses[b] += d && !down[b]; down[b] = d;
		}
		if (toggle) { toggle = 0; if (fase == SAI) fase = ENTRA; else { fase = SAI; arrow(true); } }
		if (proximo) personagem_vigia();
		if (full) {
			if (fase == SAI) break;
			show(false); arrow(true);
			fase = NORMAL; hx = cx; hy = cy; down[0] = down[1] = false; presses[0] = presses[1] = 0; wheel = 0;
			wait_until(now() + (mode == X11 ? .25 : .1), false);
			next = now();
			continue;
		}
		if (fase == NORMAL) { hx = cx; hy = cy; arrow(false); }
		else {
			double tx = fase == ENTRA ? cx : hx < W - hx ? -FW : W + FW, ty = fase == ENTRA ? cy : hy;
			double d = hypot(tx - hx, ty - hy), v = fase == ENTRA ? fmin(fmax(d * 5, 420), 1300) : 1300;
			if (d <= v * dt + 2) {
				hx = tx; hy = ty;
				if (fase == SAI) break;
				fase = NORMAL; arrow(false);
			} else { hx += (tx - hx) / d * v * dt; hy += (ty - hy) / d * v * dt; }
		}
		dot = ease(dot, fase == NORMAL && mode != KDE, 14, dt); // no KDE o ponto é o próprio cursor
		p.busy = fase == NORMAL && (mode == X11 ? x_busy() : (told.flags & 2) != 0);
		bool jump = hypot(hx - ox, hy - oy) > 900;
		step(&p, jump ? 0 : hx - ox, jump ? 0 : hy - oy, dt, fase == NORMAL && shaken(cx, t));
		Pose q = blend(&p);
		float yaw = PIf / 2 - p.ang, reach = 20 * PX;
		draw(&q, yaw, hx - sinf(yaw) * reach, hy - cosf(yaw) * reach * .4078f, t - t0,
			(fminf(p.hit[0], p.hit[1]) - .11f) / .26f, dot, p.load);
		show(true);
		bool calm = fase == NORMAL && p.rest > 2.5f && p.act > 1.2f && p.state != S_DRUM && p.state < S_DIZZY;
		next = fmax(next + (calm ? .033 : period), now() + .001);
		if (next > now() + .05) next = now() + period;
		wait_until(next, calm);
	}
	show(false);
	restore();
	if (mode == KDE) kwin_unload();
	return 0;
}
