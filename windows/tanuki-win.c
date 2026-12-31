// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// tanuki-cursor para Windows 10 e 11.
// O modelo e o comportamento são os mesmos do Linux (pet.h, pose.h, gpu.h).
// Aqui ficam só a janela transparente, a leitura do mouse e a troca da seta.
//
// A seta vira um ponto preto, desenhado pelo próprio Windows: ele aparece por
// cima de tudo e continua lá mesmo que o tanuki trave.
#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0A00
#define OEMRESOURCE
#include <stdbool.h>
#include <stdint.h>
#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <commdlg.h>
#include <stdio.h>
#include <time.h>
#include <GL/gl.h>
#include <GL/glext.h>

#define NOME L"tanuki-cursor"
#define WM_BANDEJA (WM_APP + 1)
#define WM_ALTERNAR (WM_APP + 2)
enum { M_ALTERNAR = 1, M_INICIAR, M_SAIR, M_TROCAR, M_TAM = 100 };

// Os textos seguem o idioma do Windows: português se for o caso, inglês nos demais
static bool pt;
#define T(p, e) (pt ? p : e)

static HWND win;  // onde o tanuki é desenhado
static HWND ctl;  // escondida: dona do ícone, do menu e do atalho (a outra não aceita foco)
static bool cursors_on;    // os cursores do sistema estão trocados
static void restore(void);

static void die(const char *m) {
	restore();
	wchar_t w[2300]; MultiByteToWideChar(CP_UTF8, 0, m, -1, w, 2300);
	MessageBoxW(NULL, w, L"Tanuki", MB_ICONERROR);
	ExitProcess(1);
}

// ---------- OpenGL ----------
#define GLFN \
	F(PFNGLCREATESHADERPROC, glCreateShader) F(PFNGLSHADERSOURCEPROC, glShaderSource) \
	F(PFNGLCOMPILESHADERPROC, glCompileShader) F(PFNGLGETSHADERIVPROC, glGetShaderiv) \
	F(PFNGLGETSHADERINFOLOGPROC, glGetShaderInfoLog) F(PFNGLCREATEPROGRAMPROC, glCreateProgram) \
	F(PFNGLATTACHSHADERPROC, glAttachShader) F(PFNGLLINKPROGRAMPROC, glLinkProgram) \
	F(PFNGLGETPROGRAMIVPROC, glGetProgramiv) F(PFNGLUSEPROGRAMPROC, glUseProgram) \
	F(PFNGLGETUNIFORMLOCATIONPROC, glGetUniformLocation) F(PFNGLUNIFORM1FPROC, glUniform1f) \
	F(PFNGLUNIFORM2FPROC, glUniform2f) F(PFNGLUNIFORM3FPROC, glUniform3f) F(PFNGLUNIFORM4FPROC, glUniform4f) \
	F(PFNGLUNIFORM4FVPROC, glUniform4fv) F(PFNGLUNIFORM3FVPROC, glUniform3fv) F(PFNGLGENFRAMEBUFFERSPROC, glGenFramebuffers) \
	F(PFNGLBINDFRAMEBUFFERPROC, glBindFramebuffer) F(PFNGLGENRENDERBUFFERSPROC, glGenRenderbuffers) \
	F(PFNGLBINDRENDERBUFFERPROC, glBindRenderbuffer) F(PFNGLRENDERBUFFERSTORAGEPROC, glRenderbufferStorage) \
	F(PFNGLFRAMEBUFFERRENDERBUFFERPROC, glFramebufferRenderbuffer) \
	F(PFNGLCHECKFRAMEBUFFERSTATUSPROC, glCheckFramebufferStatus) \
	F(PFNGLGENVERTEXARRAYSPROC, glGenVertexArrays) F(PFNGLBINDVERTEXARRAYPROC, glBindVertexArray) \
	F(PFNGLGENBUFFERSPROC, glGenBuffers) F(PFNGLBINDBUFFERPROC, glBindBuffer) F(PFNGLBUFFERDATAPROC, glBufferData) \
	F(PFNGLENABLEVERTEXATTRIBARRAYPROC, glEnableVertexAttribArray) F(PFNGLVERTEXATTRIBPOINTERPROC, glVertexAttribPointer) \
	F(PFNGLFRAMEBUFFERTEXTURE2DPROC, glFramebufferTexture2D) F(PFNGLBLITFRAMEBUFFERPROC, glBlitFramebuffer) \
	F(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC, glRenderbufferStorageMultisample) \
	F(PFNGLDELETERENDERBUFFERSPROC, glDeleteRenderbuffers) F(PFNGLDELETEFRAMEBUFFERSPROC, glDeleteFramebuffers)
#define F(t, n) static t n;
GLFN
#undef F

#define GLSL "#version 330 core\n"
#include "../frag.h"
#include "../gpu.h"

#define SEM_GL T("O tanuki precisa de uma placa de vídeo com OpenGL 3.3.\n\n" \
	"Tente atualizar o driver de vídeo pelo site da NVIDIA, AMD ou Intel.", \
	"The tanuki needs a graphics card with OpenGL 3.3.\n\n" \
	"Try updating your graphics driver from the NVIDIA, AMD or Intel website.")

static void gl_init(void) {
	// Uma janela escondida só para o OpenGL; o desenho vai para a memória
	HWND w = CreateWindowExW(0, L"STATIC", L"", WS_POPUP, 0, 0, 8, 8, NULL, NULL, NULL, NULL);
	HDC dc = GetDC(w);
	PIXELFORMATDESCRIPTOR pf = {.nSize = sizeof pf, .nVersion = 1,
		.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, .cColorBits = 32, .cAlphaBits = 8};
	int f = ChoosePixelFormat(dc, &pf);
	if (!f || !SetPixelFormat(dc, f, &pf)) die(SEM_GL);
	HGLRC old = wglCreateContext(dc);
	if (!old || !wglMakeCurrent(dc, old)) die(SEM_GL);
	typedef HGLRC (WINAPI *Create)(HDC, HGLRC, const int *);
	Create create = (Create)(void *)wglGetProcAddress("wglCreateContextAttribsARB");
	const int at[] = {0x2091, 3, 0x2092, 3, 0x9126, 1, 0}; // versão 3.3, perfil core
	HGLRC rc = create ? create(dc, NULL, at) : NULL;
	if (!rc || !wglMakeCurrent(dc, rc)) die(SEM_GL);
	wglDeleteContext(old);
#define F(t, n) if (!(n = (t)(void *)wglGetProcAddress(#n))) die(SEM_GL);
	GLFN
#undef F
	GLuint a[2]; glGenVertexArrays(1, a); glBindVertexArray(a[0]);
	glGenFramebuffers(1, a); glBindFramebuffer(GL_FRAMEBUFFER, a[0]);
	glGenRenderbuffers(1, a); glBindRenderbuffer(GL_RENDERBUFFER, a[0]);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, 8, 8);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, a[0]);
	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) die(SEM_GL);
	measure();
	gl_program(FRAG);
}

// ---------- tamanho e imagem ----------
static int size_pct = 80;  // escolhido no menu
static UINT dpi;
static HDC mem; static HBITMAP bmp; static void *bits;

static void tela(void) { // o tamanho do desenho, depois de mudar scale
	measure(); gl_size();
	glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, FW, FH);
	glViewport(0, 0, FW, FH);
}
static UINT dpi_em(POINT p) {
	static HRESULT (WINAPI *get)(HMONITOR, int, UINT *, UINT *); static bool tried;
	if (!tried) {
		tried = true; HMODULE sc = LoadLibraryW(L"shcore.dll");
		if (sc) get = (void *)GetProcAddress(sc, "GetDpiForMonitor");
	}
	UINT x = 96, y;
	return get && SUCCEEDED(get(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), 0, &x, &y)) && x ? x : 96;
}
static void resize(UINT d) {
	dpi = d; scale = size_pct / 100.f * d / 96;
	tela();
	BITMAPINFO bi = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER), .biWidth = FW, .biHeight = FH,
		.biPlanes = 1, .biBitCount = 32, .biCompression = BI_RGB}};
	HBITMAP b = CreateDIBSection(NULL, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
	if (!b) die(T("Sem memória.", "Out of memory."));
	if (!mem) mem = CreateCompatibleDC(NULL);
	SelectObject(mem, b);
	if (bmp) DeleteObject(bmp);
	bmp = b;
}

// desenha com o chão sob o corpo em (x, y), em pixels da tela
static void draw(const Pose *p, float yaw, double x, double y, float t, float pop, float load) {
	Scene s; monta(&s, *p, yaw);
	double fx = floor(x), fy = floor(y);
	// a fração de pixel vai para o desenho: movimento lento não treme
	desenha(&s, yaw, t, pop, 0 /* o ponto do mouse é o próprio cursor */, load, OX + (float)(x - fx), OY + (float)(y - fy));
	glReadPixels(0, 0, FW, FH, GL_BGRA, GL_UNSIGNED_BYTE, bits); // já vem de baixo para cima, como o bitmap
	POINT at = {(int)fx - OX, (int)fy - OY}, zero = {0, 0}; SIZE sz = {FW, FH};
	BLENDFUNCTION bf = {AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
	UpdateLayeredWindow(win, NULL, &at, &sz, mem, &zero, 0, &bf, ULW_ALPHA);
}

// ---------- cursor do sistema ----------
// Só a seta, a mão e os de espera viram o ponto. Os de texto e de
// redimensionar continuam, porque dizem algo útil.
static HCURSOR dot_cursor(int code) {
	int n = GetSystemMetrics(SM_CXCURSOR); if (n < 32) n = 32;
	float k = n / 32.f;
	// A posição do ponto na imagem diz qual é o cursor (1 = espera, 2 = progresso)
	int hx = (int)(22 * k) - code, hy = (int)(9 * k);
	BITMAPV5HEADER h = {.bV5Size = sizeof h, .bV5Width = n, .bV5Height = -n, .bV5Planes = 1, .bV5BitCount = 32,
		.bV5Compression = BI_BITFIELDS, .bV5RedMask = 0xff0000, .bV5GreenMask = 0xff00, .bV5BlueMask = 0xff,
		.bV5AlphaMask = 0xff000000};
	uint32_t *px; HDC dc = GetDC(NULL);
	HBITMAP color = CreateDIBSection(dc, (BITMAPINFO *)&h, DIB_RGB_COLORS, (void **)&px, NULL, 0);
	ReleaseDC(NULL, dc);
	if (!color) return NULL;
	for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
		float dx = (x - hx) / k, dy = (y - hy) / k, r = sqrtf(dx * dx + dy * dy);
		float sh = .5f * (1 - sstep(2.5f, 7.5f, hypotf(dx - .5f, dy - 1)));
		float ring = clampf((3.9f - r) * k + .5f, 0, 1), core = clampf((2.5f - r) * k + .5f, 0, 1);
		float a = ring + sh * (1 - ring), c = a > 0 ? 247 * ring * (1 - core) / a : 0;
		uint32_t g = (uint32_t)(c + .5f);
		px[y * n + x] = (uint32_t)(a * 255 + .5f) << 24 | g << 16 | g << 8 | g;
	}
	size_t row = ((size_t)n + 15) / 16 * 2; void *z = malloc(row * n); memset(z, 0xff, row * n);
	HBITMAP mask = CreateBitmap(n, n, 1, 1, z); free(z);
	ICONINFO ii = {.fIcon = FALSE, .xHotspot = hx, .yHotspot = hy, .hbmMask = mask, .hbmColor = color};
	HCURSOR c = CreateIconIndirect(&ii);
	DeleteObject(mask); DeleteObject(color);
	return c;
}
static void swap_cursors(void) {
	static const struct { int id, code; } L[] = {
		{32512 /* seta */, 0}, {32649 /* mão */, 0}, {32514 /* espera */, 1}, {32650 /* progresso */, 2}};
	for (size_t i = 0; i < sizeof L / sizeof *L; i++) {
		HCURSOR c = dot_cursor(L[i].code);
		if (c && !SetSystemCursor(c, L[i].id)) DestroyCursor(c); // se der certo, o Windows fica com ele
	}
	cursors_on = true;
}
static void restore(void) {
	if (!cursors_on) return;
	cursors_on = false;
	SystemParametersInfoW(SPI_SETCURSORS, 0, NULL, 0); // recarrega os cursores do usuário
}
static LONG WINAPI on_crash(EXCEPTION_POINTERS *e) { (void)e; restore(); return EXCEPTION_CONTINUE_SEARCH; }

static bool loading(HCURSOR c) {
	static HCURSOR last; static bool res;
	if (!cursors_on || !c) return false;
	if (c == last) return res;
	last = c; res = c == LoadCursorW(NULL, IDC_WAIT) || c == LoadCursorW(NULL, IDC_APPSTARTING);
	ICONINFO ii;
	if (!res && GetIconInfo(c, &ii)) {
		int n = GetSystemMetrics(SM_CXCURSOR); if (n < 32) n = 32;
		int code = (int)(22 * (n / 32.f)) - (int)ii.xHotspot;
		res = (int)ii.yHotspot == (int)(9 * (n / 32.f)) && (code == 1 || code == 2);
		DeleteObject(ii.hbmMask); if (ii.hbmColor) DeleteObject(ii.hbmColor);
	}
	return res;
}

// ---------- mouse ----------
static double now(void) {
	static LARGE_INTEGER f; LARGE_INTEGER t;
	if (!f.QuadPart) QueryPerformanceFrequency(&f);
	QueryPerformanceCounter(&t);
	return (double)t.QuadPart / f.QuadPart;
}
static void listen(bool on) { // rolagem, mesmo com outro programa em uso
	static bool was;
	if (on == was) return;
	was = on;
	RAWINPUTDEVICE d = {1, 2, on ? RIDEV_INPUTSINK : RIDEV_REMOVE, on ? win : NULL};
	RegisterRawInputDevices(&d, 1, sizeof d);
}
static void read_buttons(bool ignore) {
	int sw = GetSystemMetrics(SM_SWAPBUTTON) != 0;
	for (int b = 0; b < 2; b++) {
		SHORT s = GetAsyncKeyState((b ^ sw) ? VK_RBUTTON : VK_LBUTTON);
		bool d = s & 0x8000;
		if (!ignore && ((d && !down[b]) || (!d && !down[b] && (s & 1)))) presses[b]++;
		down[b] = d && !ignore;
	}
}

// Jogos e vídeos: a janela em uso cobre o monitor inteiro, com ou sem bordas
static bool fullscreen(void) {
	QUERY_USER_NOTIFICATION_STATE q;
	if (SUCCEEDED(SHQueryUserNotificationState(&q)) && q == QUNS_RUNNING_D3D_FULL_SCREEN) return true;
	HWND f = GetForegroundWindow();
	if (!f || f == win || f == ctl || f == GetShellWindow() || f == GetDesktopWindow()) return false;
	static const wchar_t *const shell[] = {L"Progman", L"WorkerW", L"XamlExplorerHostIslandWindow",
		L"MultitaskingViewFrame", L"ForegroundStaging"};
	wchar_t c[64] = L""; GetClassNameW(f, c, 64);
	for (size_t i = 0; i < sizeof shell / sizeof *shell; i++) if (!wcscmp(c, shell[i])) return false;
	MONITORINFO mi = {.cbSize = sizeof mi}; RECT r;
	if (!GetWindowRect(f, &r) || !GetMonitorInfoW(MonitorFromWindow(f, MONITOR_DEFAULTTONEAREST), &mi)) return false;
	// camadas transparentes que cobrem a tela não são jogo nem vídeo
	if (GetWindowLongW(f, GWL_EXSTYLE) & (WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE)) return false;
	RECT m = mi.rcMonitor;
	if (r.left > m.left || r.top > m.top || r.right < m.right || r.bottom < m.bottom) return false;
	// maximizada com a barra de tarefas escondida, ou num monitor sem barra, também
	// cobre tudo. Programas que desenham o próprio título só têm a borda
	return !(IsZoomed(f) && (GetWindowLongW(f, GWL_STYLE) & (WS_CAPTION | WS_THICKFRAME)));
}

// Outra janela "sempre por cima" pode passar na frente: volta para o topo na hora
static void sobe(void) {
	RECT a, b, c; HWND w = win; GetWindowRect(win, &a);
	for (int i = 0; i < 64 && (w = GetWindow(w, GW_HWNDPREV)); i++)
		// menos o nosso menu: o bichinho taparia os itens
		if (IsWindowVisible(w) && GetWindowThreadProcessId(w, NULL) != GetCurrentThreadId() &&
			GetWindowRect(w, &b) && IntersectRect(&c, &a, &b)) {
			// só HWND_TOPMOST pode não bastar para quem já é "sempre por cima"
			SetWindowPos(win, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
			SetWindowPos(win, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
			return;
		}
}

// O cursor some em jogos e vídeos, e aí o bichinho some junto. Mas some também
// enquanto se digita, e aí não. Na digitação a última entrada é o teclado, e
// mexer o mouse traz o cursor de volta; num jogo ele continua escondido
static double mexeu, mexe0; static int andou; // o último movimento do mouse, sem parar por mais de meio segundo
static bool escondido(bool some, double t) {
	static bool antes, digita; static double inicio;
	if (some && !antes) {
		LASTINPUTINFO li = {.cbSize = sizeof li};
		digita = GetLastInputInfo(&li) && GetTickCount() - li.dwTime < 1000;
		inicio = t; andou = 0; mexe0 = mexeu = 0;
	}
	antes = some;
	if (some && andou > 40 && mexeu - mexe0 > .3) digita = false;
	return some && !digita && t - inicio > .5; // some e volta rápido: não pisca
}

// ---------- quadro ----------
static Pet pet = {.ang = PIf / 4, .want = PIf / 4, .w = {1}, .hit = {9, 9}, .act = 9};
static enum { ENTRA, NORMAL, SAI, FORA } fase = ENTRA;
static bool leaving, full, hidden = true, calm;
static double hx, hy, last, t0, nextslow;

static void show(bool on) {
	if (on == !hidden) return;
	hidden = !on;
	ShowWindow(win, on ? SW_SHOWNOACTIVATE : SW_HIDE);
}
static void edges(double *a, double *b) {
	*a = GetSystemMetrics(SM_XVIRTUALSCREEN); *b = *a + GetSystemMetrics(SM_CXVIRTUALSCREEN);
}
static void enter(void) { // aparece do lado de fora da borda mais próxima
	POINT c; double a, b; GetCursorPos(&c); edges(&a, &b);
	hx = c.x - a < b - c.x ? a - FW : b + FW; hy = c.y;
	fase = ENTRA; last = now() - .016;
}
static void leave(void) { if (fase == ENTRA || fase == NORMAL) { fase = SAI; restore(); } }
static void toggle(void) { if (fase == SAI) fase = ENTRA; else if (fase == FORA) enter(); else leave(); }

static void frame(void) {
	if (fase == FORA) return;
	double t = now(); float dt = clampf(t - last, .001f, .05f);
	last = t;
	CURSORINFO ci = {.cbSize = sizeof ci};
	if (!GetCursorInfo(&ci)) return; // tela de bloqueio
	double cx = ci.ptScreenPos.x, cy = ci.ptScreenPos.y, ox = hx, oy = hy;
	if (t >= nextslow) {
		nextslow = t + .25;
		static bool antes; bool f = fullscreen(); full = f && antes; antes = f; // duas vezes seguidas, para não piscar
		UINT dx = dpi_em(ci.ptScreenPos);
		if (dx != dpi) resize(dx);
	}
	// jogo que prende o mouse também esconde o cursor, mesmo em janela
	bool hide = escondido(!(ci.flags & CURSOR_SHOWING), t) || full;
	listen(!hide);
	read_buttons(hide);
	if (hide) {
		show(false); calm = false;
		if (fase == SAI) { fase = FORA; return; }
		if (full) restore();
		fase = NORMAL; hx = cx; hy = cy; presses[0] = presses[1] = 0; wheel = 0;
		return;
	}
	if (fase == NORMAL) { hx = cx; hy = cy; if (!cursors_on) swap_cursors(); }
	else {
		double a, b; edges(&a, &b);
		double k = dpi / 96., tx = fase == ENTRA ? cx : hx - a < b - hx ? a - FW : b + FW, ty = fase == ENTRA ? cy : hy;
		double d = hypot(tx - hx, ty - hy), v = k * (fase == ENTRA ? fmin(fmax(d * 5 / k, 420), 1300) : 1300);
		if (d <= v * dt + 2) {
			hx = tx; hy = ty;
			if (fase == SAI) { fase = FORA; show(false); listen(false); return; }
			fase = NORMAL; swap_cursors();
		} else { hx += (tx - hx) / d * v * dt; hy += (ty - hy) / d * v * dt; }
	}
	pet.busy = fase == NORMAL && loading(ci.hCursor);
	bool jump = hypot(hx - ox, hy - oy) > 900 * (dpi / 96.);
	step(&pet, jump ? 0 : hx - ox, jump ? 0 : hy - oy, dt, fase == NORMAL && shaken(cx, t));
	Pose q = blend(&pet);
	float yaw = PIf / 2 - pet.ang, reach = 20 * PX;
	draw(&q, yaw, hx - sinf(yaw) * reach, hy - cosf(yaw) * reach * .4078f, (float)(t - t0),
		(fminf(pet.hit[0], pet.hit[1]) - .11f) / .26f, pet.load);
	show(true); sobe();
	calm = fase == NORMAL && pet.rest > 2.5f && pet.act > 1.2f && pet.state != S_JOY && pet.state < S_DIZZY;
}

// ---------- menu da bandeja ----------
#define RUN L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#define CONF L"Software\\tanuki-cursor"

static bool autostart(void) {
	return RegGetValueW(HKEY_CURRENT_USER, RUN, NOME, RRF_RT_REG_SZ, NULL, NULL, NULL) == ERROR_SUCCESS;
}
static void set_autostart(bool on) {
	if (!on) { RegDeleteKeyValueW(HKEY_CURRENT_USER, RUN, NOME); return; }
	wchar_t p[MAX_PATH + 3] = L"\""; DWORD n = GetModuleFileNameW(NULL, p + 1, MAX_PATH);
	if (!n || n >= MAX_PATH) return;
	wcscat(p, L"\"");
	RegSetKeyValueW(HKEY_CURRENT_USER, RUN, NOME, REG_SZ, p, (DWORD)((wcslen(p) + 1) * sizeof *p));
}
static const struct { int pct; const wchar_t *pt, *en; } SIZES[] = {
	{60, L"Pequeno", L"Small"}, {80, L"Normal", L"Normal"}, {110, L"Grande", L"Large"}, {150, L"Enorme", L"Huge"}};

static void tray(DWORD op) {
	NOTIFYICONDATAW n = {.cbSize = sizeof n, .hWnd = ctl, .uID = 1, .uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP,
		.uCallbackMessage = WM_BANDEJA};
	n.hIcon = LoadImageW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1), IMAGE_ICON,
		GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
	wcscpy(n.szTip, L"Tanuki (Ctrl+Alt+T)");
	Shell_NotifyIconW(op, &n);
}
// ---------- personagem ----------
#define MODELO L"personagem" // no registro: o nome de um da lista ou o caminho de um .glb
// Os que vêm dentro do programa (tanuki.rc). O tanuki é o primeiro
static const struct { const wchar_t *id, *pt, *en; } PERS[] = {
	{L"", L"Tanuki", L"Tanuki"}, {L"gatinho", L"Gatinho", L"Kitten"}, {L"raposinha", L"Raposinha", L"Little fox"},
	{L"lobo_guara", L"Lobo-guará", L"Maned wolf"}, {L"pinguim", L"Pinguim", L"Penguin"},
	{L"arara_azul", L"Arara-azul", L"Hyacinth macaw"}, {L"calopsita", L"Calopsita", L"Cockatiel"},
	{L"hanako", L"Hanako", L"Hanako"}};
#define NPERS (int)(sizeof PERS / sizeof *PERS)
static bool escolhendo;      // a janela de escolha está aberta
static wchar_t atual[1024];  // "" = o tanuki

static bool carrega(const wchar_t *nome) { // se não der, continua o que estava
	if (!*nome) return ler_glb(tanuki_glb, tanuki_fim - tanuki_glb);
	if (wcschr(nome, L'\\')) return ler_modelo(_wfopen(nome, L"rb"));
	HRSRC r = FindResourceW(NULL, nome, RT_RCDATA);
	return r && ler_glb(LockResource(LoadResource(NULL, r)), SizeofResource(NULL, r));
}
static bool abre(const wchar_t *nome) {
	bool ok = carrega(nome);
	if (ok && nome != atual) wcscpy(atual, nome);
	return ok;
}
static void escolhe(const wchar_t *nome) {
	if (abre(nome)) {
		if (*nome) RegSetKeyValueW(HKEY_CURRENT_USER, CONF, MODELO, REG_SZ, nome, (DWORD)((wcslen(nome) + 1) * sizeof *nome));
		else RegDeleteKeyValueW(HKEY_CURRENT_USER, CONF, MODELO);
		return;
	}
	wchar_t w[512]; MultiByteToWideChar(CP_UTF8, 0, erro ? erro : "", -1, w, 512);
	MessageBoxW(NULL, w, T(L"Não deu para trocar", L"Could not change it"), MB_ICONWARNING | MB_SETFOREGROUND);
}
static void arquivo(HWND dono) {
	static wchar_t arq[1024]; arq[0] = 0;
	OPENFILENAMEW o = {.lStructSize = sizeof o, .hwndOwner = dono, .lpstrFile = arq, .nMaxFile = 1024,
		.lpstrFilter = T(L"Personagem (*.glb)\0*.glb\0", L"Character (*.glb)\0*.glb\0"),
		.lpstrTitle = T(L"Escolha um personagem", L"Choose a character"),
		.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_EXPLORER};
	escolhendo = true; SetTimer(ctl, 1, 16, NULL);
	if (GetOpenFileNameW(&o)) escolhe(arq);
	KillTimer(ctl, 1); escolhendo = false;
}
#include "caixinha.h"

static void menu(void) {
	if (escolhendo) return;
	HMENU m = CreatePopupMenu(), z = CreatePopupMenu(); POINT c; GetCursorPos(&c);
	for (int i = 0; i < 4; i++)
		AppendMenuW(z, MF_STRING | (SIZES[i].pct == size_pct ? MF_CHECKED : 0), M_TAM + i, T(SIZES[i].pt, SIZES[i].en));
	AppendMenuW(m, MF_STRING, M_ALTERNAR, fase == FORA || fase == SAI
		? T(L"Chamar\tCtrl+Alt+T", L"Call it\tCtrl+Alt+T")
		: T(L"Mandar embora\tCtrl+Alt+T", L"Send it away\tCtrl+Alt+T"));
	AppendMenuW(m, MF_POPUP, (UINT_PTR)z, T(L"Tamanho", L"Size"));
	AppendMenuW(m, MF_STRING, M_TROCAR, T(L"Trocar personagem...", L"Change character..."));
	AppendMenuW(m, MF_STRING | (autostart() ? MF_CHECKED : 0), M_INICIAR,
		T(L"Abrir junto com o Windows", L"Start with Windows"));
	AppendMenuW(m, MF_SEPARATOR, 0, NULL);
	AppendMenuW(m, MF_STRING, M_SAIR, T(L"Sair", L"Quit"));
	SetForegroundWindow(ctl);      // sem isso o menu não fecha ao clicar fora
	SetTimer(ctl, 1, 16, NULL);    // o tanuki continua se mexendo com o menu aberto
	int r = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, c.x, c.y, 0, ctl, NULL);
	KillTimer(ctl, 1); DestroyMenu(m);
	PostMessageW(ctl, WM_NULL, 0, 0);
	if (r == M_ALTERNAR) toggle();
	else if (r == M_TROCAR) abre_caixa();
	else if (r == M_INICIAR) set_autostart(!autostart());
	else if (r == M_SAIR) { leaving = true; leave(); }
	else if (r >= M_TAM && r < M_TAM + 4) {
		size_pct = SIZES[r - M_TAM].pct; DWORD v = size_pct;
		RegSetKeyValueW(HKEY_CURRENT_USER, CONF, L"tamanho", REG_DWORD, &v, sizeof v);
		resize(dpi);
	}
}

static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
	static UINT recreated;
	if (!recreated) recreated = RegisterWindowMessageW(L"TaskbarCreated");
	switch (m) {
	case WM_INPUT: {
		RAWINPUT r; UINT n = sizeof r;
		if (GetRawInputData((HRAWINPUT)l, RID_INPUT, &r, &n, sizeof(RAWINPUTHEADER)) != (UINT)-1 &&
			r.header.dwType == RIM_TYPEMOUSE) {
			if (r.data.mouse.usButtonFlags & RI_MOUSE_WHEEL) wheel += (SHORT)r.data.mouse.usButtonData / (float)WHEEL_DELTA;
			int d = abs((int)r.data.mouse.lLastX) + abs((int)r.data.mouse.lLastY);
			if (d) {
				double t = now(); if (t - mexeu > .5) { mexe0 = t; andou = 0; }
				mexeu = t; andou += r.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE ? 1 : d;
			}
		}
		break; // o Windows ainda precisa limpar a mensagem
	}
	case WM_HOTKEY: case WM_ALTERNAR: toggle(); return 0;
	case WM_BANDEJA:
		if (l == WM_RBUTTONUP) menu();
		else if (l == WM_LBUTTONUP) toggle();
		return 0;
	case WM_TIMER: frame(); return 0;
	case WM_SETTINGCHANGE: // o usuário trocou os cursores nas configurações
		if (h == ctl && w == SPI_SETCURSORS && cursors_on) swap_cursors();
		return 0;
	case WM_ENDSESSION: if (w) restore(); return 0;
	case WM_CLOSE: DestroyWindow(ctl); return 0;
	case WM_DESTROY: if (h == ctl) { restore(); tray(NIM_DELETE); PostQuitMessage(0); } return 0;
	}
	if (m == recreated && h == ctl) { tray(NIM_ADD); return 0; }
	return DefWindowProcW(h, m, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE prev, LPWSTR args, int cmd) {
	(void)prev; (void)args; (void)cmd;
	pt = PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_PORTUGUESE;
	CreateMutexW(NULL, FALSE, L"Local\\tanuki-cursor");
	if (GetLastError() == ERROR_ALREADY_EXISTS) { // abrir de novo liga e desliga
		HWND o = FindWindowW(NOME, L"controle");
		if (o) PostMessageW(o, WM_ALTERNAR, 0, 0);
		return 0;
	}
	SetUnhandledExceptionFilter(on_crash);
	DWORD v, n = sizeof v;
	if (RegGetValueW(HKEY_CURRENT_USER, CONF, L"tamanho", RRF_RT_REG_DWORD, NULL, &v, &n) == ERROR_SUCCESS && v >= 30 && v <= 400)
		size_pct = v;
	WNDCLASSW wc = {.lpfnWndProc = proc, .hInstance = inst, .lpszClassName = NOME, .hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1))};
	RegisterClassW(&wc);
	// transparente, sempre por cima, fora da barra de tarefas; os cliques passam direto
	win = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
		NOME, L"Tanuki", WS_POPUP, 0, 0, 1, 1, NULL, NULL, inst, NULL);
	ctl = CreateWindowExW(WS_EX_TOOLWINDOW, NOME, L"controle", WS_POPUP, 0, 0, 1, 1, NULL, NULL, inst, NULL);
	if (!win || !ctl) die(T("Não consegui criar a janela.", "Could not create the window."));
	wchar_t arq[1024]; DWORD na = sizeof arq; // sem o arquivo, abre o tanuki
	if (RegGetValueW(HKEY_CURRENT_USER, CONF, MODELO, RRF_RT_REG_SZ, NULL, arq, &na) == ERROR_SUCCESS) abre(arq);
	gl_init(); resize(96);
	srand((unsigned)time(NULL) ^ GetCurrentProcessId());
	tray(NIM_ADD);
	RegisterHotKey(ctl, 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'T');
	t0 = now(); enter();
	MSG msg;
	for (;;) {
		while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
			if (msg.message == WM_QUIT) {
				restore(); DestroyWindow(win);
				HGLRC rc = wglGetCurrentContext(); wglMakeCurrent(NULL, NULL); wglDeleteContext(rc);
				return 0;
			}
			TranslateMessage(&msg); DispatchMessageW(&msg);
		}
		if (fase == FORA) {
			if (leaving) { DestroyWindow(ctl); continue; }
			listen(false);
			WaitMessage(); // mandado embora: não gasta nada até ser chamado
			continue;
		}
		double a = now();
		frame();
		if (hidden) MsgWaitForMultipleObjects(0, NULL, FALSE, full ? 250 : 50, QS_HOTKEY | QS_POSTMESSAGE | QS_SENDMESSAGE);
		else if (calm) { // parado: 30 quadros por segundo, mas acorda na hora se o mouse mexer
			double left = .033 - (now() - a);
			if (left > 0) MsgWaitForMultipleObjects(0, NULL, FALSE, (DWORD)(left * 1000), QS_ALLINPUT);
		} else {
			if (FAILED(DwmFlush()) || now() - a < .003) Sleep(8); // no ritmo do monitor
		}
	}
}
