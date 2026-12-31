// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// A caixinha de trocar personagem: um cartão por personagem, com a prévia e o
// nome. As prévias saem dos próprios modelos, com o mesmo desenho do programa.
#pragma once
#include <windowsx.h>
#include <gdiplus.h>

#define NCART (NPERS + 1) // o último abre um arquivo do usuário
enum { COLUNAS = 3, CARTAO = 132, PAINEL = 116, ALTURA = 150, VAO = 12, BORDA = 20 };

static HWND caixa;
static int alvo = -1; // cartão sob o mouse ou escolhido com as setas
static bool escuro, prontas;
static UINT cdpi = 96;
static HFONT fonte, fonte2;
typedef struct { GpBitmap *b[2]; uint32_t *px[2]; int w[2], h[2]; } Previa; // sentado e pulando
static Previa previas[NCART];
static wchar_t previa_arq[1024]; // de qual arquivo é a prévia do último cartão
static const ARGB FUNDOS[NCART] = {0xffcfe3c0, 0xffc9ddea, 0xfff9dcc0, 0xfff3cdc0, 0xffcdeaf0, 0xfff8e6ad, 0xffd3e4d9, 0xffe0d2f2, 0xffe6e0d8};

static int px_(int v) { return MulDiv(v, cdpi, 96); }
static const wchar_t *caminho(void) { return wcschr(atual, L'\\') ? atual : NULL; }
static int cartao_atual(void) {
	for (int i = 0; i < NPERS; i++) if (!wcscmp(PERS[i].id, atual)) return i;
	return NPERS;
}
static RECT cartao(int i) {
	int x = px_(BORDA + i % COLUNAS * (CARTAO + VAO)), y = px_(BORDA + i / COLUNAS * (ALTURA + VAO));
	return (RECT){x, y, x + px_(CARTAO), y + px_(ALTURA)};
}
static SIZE tamanho_caixa(void) {
	int l = (NCART + COLUNAS - 1) / COLUNAS;
	return (SIZE){px_(2 * BORDA + COLUNAS * CARTAO + (COLUNAS - 1) * VAO), px_(2 * BORDA + l * ALTURA + (l - 1) * VAO)};
}

// ---------- prévias ----------
static void solta(Previa *p) {
	for (int k = 0; k < 2; k++) { if (p->b[k]) GdipDisposeImage((GpImage *)p->b[k]); free(p->px[k]); }
	memset(p, 0, sizeof *p);
}
static void fotografa(Previa *p, int k) {
	Pet q = {.hit = {9, 9}, .act = 9, .spindir = 1}; float yaw = k ? 0 : 35 * PIf / 180;
	int s = k ? S_JOY : S_SIT;
	q.ang = q.want = PIf / 2 - yaw; q.w[s] = 1; q.clk[s] = k ? .062f : .32f;
	Pose o = blend(&q); Scene c; monta(&c, o, yaw);
	desenha(&c, yaw, 1, 9, 0, 0, OX, OY);
	uint32_t *t = malloc((size_t)FW * FH * 4); if (!t) return;
	glReadPixels(0, 0, FW, FH, GL_BGRA, GL_UNSIGNED_BYTE, t);
	int x0 = FW, x1 = -1, y0 = FH, y1 = -1; // só a parte desenhada
	for (int y = 0; y < FH; y++) for (int x = 0; x < FW; x++) if (t[y * FW + x] >> 24 > 8) {
		if (x < x0) x0 = x;
		if (x > x1) x1 = x;
		if (y < y0) y0 = y;
		if (y > y1) y1 = y;
	}
	int w = x1 - x0 + 1, h = y1 - y0 + 1;
	if (w > 0 && h > 0 && (p->px[k] = malloc((size_t)w * h * 4))) {
		for (int y = 0; y < h; y++) memcpy(p->px[k] + y * w, t + (y1 - y) * FW + x0, w * 4); // o OpenGL começa por baixo
		p->w[k] = w; p->h[k] = h;
		GdipCreateBitmapFromScan0(w, h, w * 4, PixelFormat32bppPARGB, (BYTE *)p->px[k], &p->b[k]);
	}
	free(t);
}
// O modelo em uso fica guardado enquanto os outros são desenhados
static void faz_previas(void) {
	const wchar_t *arq = caminho();
	bool usuario = arq && wcscmp(arq, previa_arq);
	if (!arq && *previa_arq) { solta(&previas[NPERS]); *previa_arq = 0; }
	if (prontas && !usuario) return;
	static __typeof__(Mod) outro;
	__typeof__(Mod) meu = Mod; int meu_tipo = tipo; float s = scale;
	Mod = outro;
	scale = 1.4f * cdpi / 96; tela();
	for (int i = 0; i < NCART; i++) {
		if (i < NPERS ? prontas : !usuario) continue;
		solta(&previas[i]);
		if (carrega(i < NPERS ? PERS[i].id : arq)) for (int k = 0; k < 2; k++) fotografa(&previas[i], k);
	}
	if (usuario) wcscpy(previa_arq, arq);
	prontas = true;
	outro = Mod; Mod = meu; tipo = meu_tipo;
	scale = s; tela();
}

// ---------- desenho ----------
static void redondo(GpGraphics *g, float x, float y, float w, float h, float r, ARGB cor, float traco) {
	GpPath *p; GdipCreatePath(FillModeAlternate, &p); float d = 2 * r;
	GdipAddPathArc(p, x, y, d, d, 180, 90); GdipAddPathArc(p, x + w - d, y, d, d, 270, 90);
	GdipAddPathArc(p, x + w - d, y + h - d, d, d, 0, 90); GdipAddPathArc(p, x, y + h - d, d, d, 90, 90);
	GdipClosePathFigure(p);
	if (traco > 0) { GpPen *c; GdipCreatePen1(cor, traco, UnitPixel, &c); GdipDrawPath(g, c, p); GdipDeletePen(c); }
	else { GpSolidFill *b; GdipCreateSolidFill(cor, &b); GdipFillPath(g, (GpBrush *)b, p); GdipDeleteBrush((GpBrush *)b); }
	GdipDeletePath(p);
}
static void linha(GpGraphics *g, ARGB cor, float t, float x0, float y0, float x1, float y1) {
	GpPen *c; GdipCreatePen1(cor, t, UnitPixel, &c); GdipSetPenLineCap197819(c, LineCapRound, LineCapRound, DashCapFlat);
	GdipDrawLine(g, c, x0, y0, x1, y1); GdipDeletePen(c);
}
static COLORREF cor(ARGB c) { return RGB(c >> 16 & 255, c >> 8 & 255, c & 255); }
static void pinta(HDC dc) {
	const ARGB fundo = escuro ? 0xff241c18 : 0xfffcf8f2, texto = escuro ? 0xfff6ece1 : 0xff3b2a22,
		fraco = escuro ? 0xffbfae9f : 0xff7a665a, destaque = escuro ? 0xfff0a04b : 0xffc8641a;
	RECT r; GetClientRect(caixa, &r);
	HBRUSH f = CreateSolidBrush(cor(fundo)); FillRect(dc, &r, f); DeleteObject(f);
	GpGraphics *g; if (GdipCreateFromHDC(dc, &g)) return;
	GdipSetSmoothingMode(g, SmoothingModeAntiAlias); GdipSetInterpolationMode(g, InterpolationModeHighQualityBicubic);
	GdipSetPixelOffsetMode(g, PixelOffsetModeHalf);
	float u = cdpi / 96.f; int sel = cartao_atual();
	for (int i = 0; i < NCART; i++) {
		RECT c = cartao(i); float x = c.left, y = c.top, w = c.right - c.left, h = PAINEL * u;
		redondo(g, x, y, w, h, 16 * u, FUNDOS[i], 0);
		Previa *p = &previas[i]; int k = i == alvo && p->b[1];
		if (p->b[k]) { // os pés no mesmo chão; o pulo nunca é maior que o sentado
			float e = 9;
			for (int q = 0; q <= k; q++) if (p->b[q]) e = fminf(e, fminf((w - 12 * u) / p->w[q], (h - 16 * u) / p->h[q]));
			float a = p->w[k] * e, b = p->h[k] * e;
			GdipDrawImageRectRect(g, (GpImage *)p->b[k], x + (w - a) / 2, y + h - 9 * u - b, a, b, 0, 0, p->w[k], p->h[k], UnitPixel, NULL, NULL, NULL);
		} else if (i == NPERS) {
			float mx = x + w / 2, my = y + h / 2, l = 14 * u;
			linha(g, 0xff7a665a, 4 * u, mx - l, my, mx + l, my); linha(g, 0xff7a665a, 4 * u, mx, my - l, mx, my + l);
		}
		if (i == sel) {
			redondo(g, x + 1.5f * u, y + 1.5f * u, w - 3 * u, h - 3 * u, 14.5f * u, destaque, 3 * u);
			float cx = x + w - 18 * u, cy = y + 18 * u; // o certinho
			redondo(g, cx - 10 * u, cy - 10 * u, 20 * u, 20 * u, 10 * u, destaque, 0);
			ARGB v = escuro ? 0xff241c18 : 0xffffffff;
			linha(g, v, 2.2f * u, cx - 4.5f * u, cy, cx - 1.3f * u, cy + 3.4f * u); linha(g, v, 2.2f * u, cx - 1.3f * u, cy + 3.4f * u, cx + 4.7f * u, cy - 3.6f * u);
		} else if (i == alvo) redondo(g, x + u, y + u, w - 2 * u, h - 2 * u, 15 * u, texto, 2 * u);
	}
	GdipDeleteGraphics(g);
	SetBkMode(dc, TRANSPARENT);
	for (int i = 0; i < NCART; i++) {
		RECT c = cartao(i); c.top += px_(PAINEL + 5); const wchar_t *n;
		bool meu = i == NPERS && sel == NPERS;
		if (i < NPERS) n = T(PERS[i].pt, PERS[i].en);
		else if (meu) n = wcsrchr(atual, L'\\') + 1;
		else n = T(L"Abrir um .glb", L"Open a .glb");
		SelectObject(dc, fonte); SetTextColor(dc, cor(texto));
		DrawTextW(dc, n, -1, &c, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
		if (meu) {
			c.top += px_(16); SelectObject(dc, fonte2); SetTextColor(dc, cor(fraco));
			DrawTextW(dc, T(L"abrir outro", L"open another"), -1, &c, DT_CENTER | DT_SINGLELINE | DT_NOPREFIX);
		}
	}
}

// ---------- janela ----------
static void tema(void) {
	DWORD claro = 1, n = sizeof claro;
	RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &claro, &n);
	escuro = !claro;
	BOOL e = escuro; COLORREF f = cor(escuro ? 0xff241c18 : 0xfffcf8f2);
	DwmSetWindowAttribute(caixa, 20, &e, sizeof e); // barra de título escura
	DwmSetWindowAttribute(caixa, 35, &f, sizeof f); // e da cor da janela, no Windows 11
}
static void fontes(void) {
	if (fonte) { DeleteObject(fonte); DeleteObject(fonte2); }
	fonte = CreateFontW(-px_(14), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
	fonte2 = CreateFontW(-px_(12), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
}
static int acerta(int x, int y) {
	POINT p = {x, y};
	for (int i = 0; i < NCART; i++) { RECT c = cartao(i); if (PtInRect(&c, p)) return i; }
	return -1;
}
static void mira(int i) { if (i != alvo) { alvo = i; InvalidateRect(caixa, NULL, FALSE); } }
static void usa(int i) { // a caixinha continua aberta, para experimentar outros
	if (i < 0 || escolhendo) return;
	if (i < NPERS) escolhe(PERS[i].id); else arquivo(caixa);
	if (!caixa) return;
	faz_previas(); InvalidateRect(caixa, NULL, FALSE);
}
static LRESULT CALLBACK caixa_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
	static bool dentro;
	switch (m) {
	case WM_PAINT: {
		PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps); RECT r; GetClientRect(h, &r);
		HDC d = CreateCompatibleDC(dc); HBITMAP b = CreateCompatibleBitmap(dc, r.right, r.bottom); HGDIOBJ a = SelectObject(d, b), t = GetCurrentObject(d, OBJ_FONT);
		pinta(d); BitBlt(dc, 0, 0, r.right, r.bottom, d, 0, 0, SRCCOPY);
		SelectObject(d, t); SelectObject(d, a); DeleteObject(b); DeleteDC(d); EndPaint(h, &ps);
		return 0;
	}
	case WM_ERASEBKGND: return 1;
	case WM_MOUSEMOVE:
		if (!dentro) { TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, h, 0}; dentro = TrackMouseEvent(&t); }
		mira(acerta(GET_X_LPARAM(l), GET_Y_LPARAM(l)));
		return 0;
	case WM_MOUSELEAVE: dentro = false; mira(-1); return 0;
	case WM_LBUTTONUP: usa(acerta(GET_X_LPARAM(l), GET_Y_LPARAM(l))); return 0;
	case WM_KEYDOWN: {
		int a = alvo < 0 ? cartao_atual() : alvo, n = a;
		if (w == VK_ESCAPE) { DestroyWindow(h); return 0; }
		if (w == VK_RETURN || w == VK_SPACE) { if (!(l & 1 << 30)) usa(a); return 0; }
		if (w == VK_RIGHT) n++;
		else if (w == VK_LEFT) n--;
		else if (w == VK_DOWN) n += COLUNAS;
		else if (w == VK_UP) n -= COLUNAS;
		else if (w == VK_TAB) n = (a + (GetKeyState(VK_SHIFT) < 0 ? NCART - 1 : 1)) % NCART;
		else break;
		mira(n >= 0 && n < NCART ? n : a);
		return 0;
	}
	// arrastar pela barra de título prende o laço principal: o bichinho segue pelo relógio
	case WM_ENTERSIZEMOVE: SetTimer(ctl, 1, 16, NULL); break;
	case WM_EXITSIZEMOVE: KillTimer(ctl, 1); break;
	case WM_SETTINGCHANGE: tema(); InvalidateRect(h, NULL, FALSE); break;
	case WM_DPICHANGED: {
		RECT *r = (RECT *)l; cdpi = HIWORD(w); fontes();
		SetWindowPos(h, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
		InvalidateRect(h, NULL, FALSE);
		return 0;
	}
	case WM_DESTROY: caixa = NULL; alvo = -1; dentro = false; KillTimer(ctl, 1); return 0;
	}
	return DefWindowProcW(h, m, w, l);
}
static void abre_caixa(void) {
	if (caixa) { if (IsIconic(caixa)) ShowWindow(caixa, SW_RESTORE); SetForegroundWindow(caixa); return; }
	static ULONG_PTR gdip; HINSTANCE inst = GetModuleHandleW(NULL);
	if (!gdip) {
		GdiplusStartupInput in = {.GdiplusVersion = 1};
		if (GdiplusStartup(&gdip, &in, NULL)) { arquivo(ctl); return; }
		WNDCLASSW wc = {.lpfnWndProc = caixa_proc, .hInstance = inst, .lpszClassName = L"tanuki-caixinha",
			.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)), .hCursor = LoadCursorW(NULL, IDC_ARROW)};
		RegisterClassW(&wc);
	}
	POINT c; GetCursorPos(&c);
	MONITORINFO mi = {.cbSize = sizeof mi}; GetMonitorInfoW(MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST), &mi);
	cdpi = dpi_em(c); fontes(); faz_previas();
	const DWORD est = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU;
	SIZE s = tamanho_caixa(); RECT r = {0, 0, s.cx, s.cy}, a = mi.rcWork;
	BOOL (WINAPI *ajusta)(RECT *, DWORD, BOOL, DWORD, UINT) = (void *)GetProcAddress(GetModuleHandleW(L"user32.dll"), "AdjustWindowRectExForDpi");
	if (!ajusta || !ajusta(&r, est, FALSE, 0, cdpi)) AdjustWindowRectEx(&r, est, FALSE, 0);
	int w = r.right - r.left, h = r.bottom - r.top;
	caixa = CreateWindowExW(0, L"tanuki-caixinha", T(L"Escolha um personagem", L"Choose a character"), est,
		(a.left + a.right - w) / 2, (a.top + a.bottom - h) / 2, w, h, NULL, NULL, inst, NULL);
	if (!caixa) return;
	tema(); ShowWindow(caixa, SW_SHOW); SetForegroundWindow(caixa);
}
