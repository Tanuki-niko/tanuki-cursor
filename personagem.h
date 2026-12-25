// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Troca de personagem no Linux. Um .glb colocado em
// ~/.local/share/tanuki-cursor/characters abre na hora e a escolha fica guardada.
// Os que vêm junto com o programa ficam em tanuki-cursor/extras.
#pragma once
#include <dirent.h>
#include <signal.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define NPERS 256
static char pasta[1024], escolha[1100]; // onde o usuário põe os modelos; arquivo com o nome do atual
static char atual[256];                 // "" = o tanuki, que vem dentro do programa
static int olheiro = -1;
static volatile sig_atomic_t proximo;
static void on_next(int s) { (void)s; proximo = 1; }

static bool eh_glb(const char *n) { size_t k = strlen(n); return *n != '.' && k > 4 && k < sizeof atual && !strcasecmp(n + k - 4, ".glb"); }
// chama f para cada pasta de personagens, primeiro as do usuário; para quando f devolver true
static bool pastas(bool (*f)(const char *dir, void *arg), void *arg) {
	char base[1024], d[1100]; const char *h = getenv("XDG_DATA_HOME"), *s = getenv("XDG_DATA_DIRS");
	if (h && *h == '/') snprintf(base, sizeof base, "%s:", h);
	else snprintf(base, sizeof base, "%s/.local/share:", getenv("HOME") ? getenv("HOME") : "");
	size_t n = strlen(base); snprintf(base + n, sizeof base - n, "%s", s && *s ? s : "/usr/local/share:/usr/share");
	for (char *p = base, *q; p; p = q) {
		if ((q = strchr(p, ':'))) *q++ = 0;
		if (*p != '/') continue;
		for (int k = 0; k < 2; k++) {
			snprintf(d, sizeof d, "%s/tanuki-cursor/%s", p, k ? "extras" : "characters");
			if (f(d, arg)) return true;
		}
	}
	return false;
}
static bool acha(const char *dir, void *arg) { // arg: nome na entrada, caminho na saída
	char *a = arg, c[1400]; snprintf(c, sizeof c, "%s/%s", dir, a);
	if (access(c, R_OK)) return false;
	strcpy(a, c); return true;
}
static bool guarda_pasta(const char *dir, void *arg) { (void)arg; snprintf(pasta, sizeof pasta, "%s", dir); return true; }
typedef struct { char *n[NPERS]; int c; } Lista;
static bool lista(const char *dir, void *arg) {
	Lista *l = arg; DIR *d = opendir(dir); if (!d) return false;
	for (struct dirent *e; (e = readdir(d)) && l->c < NPERS;) {
		bool tem = !eh_glb(e->d_name);
		for (int i = 0; i < l->c && !tem; i++) tem = !strcmp(l->n[i], e->d_name);
		if (!tem && (l->n[l->c] = strdup(e->d_name))) l->c++;
	}
	closedir(d); return false;
}
static int ordem(const void *a, const void *b) { return strcasecmp(*(char *const *)a, *(char *const *)b); }

static void avisa(const char *titulo, const char *texto) { // quem abriu pelo menu não vê o terminal
	fprintf(stderr, "tanuki-cursor: %s: %s\n", titulo, texto);
	pid_t p = fork();
	if (!p) {
		if (!fork()) execlp("notify-send", "notify-send", "-a", "Tanuki Cursor", "-i", "tanuki-cursor", "--", titulo, texto, (char *)NULL);
		_exit(0);
	}
	if (p > 0) waitpid(p, NULL, 0);
}
static bool abre(const char *nome, bool lembra) {
	char c[1400]; snprintf(c, sizeof c, "%s", nome);
	bool ok = !*nome ? ler_glb(tanuki_glb, tanuki_fim - tanuki_glb) : ler_modelo(pastas(acha, c) ? fopen(c, "rb") : NULL);
	if (!ok) { avisa(nome, erro); return false; }
	snprintf(atual, sizeof atual, "%s", nome);
	if (lembra) {
		FILE *f = fopen(escolha, "w");
		if (f) { fprintf(f, "%s\n", nome); fclose(f); }
	}
	return true;
}
static void troca(void) { // o seguinte em ordem alfabética; depois do último, volta o tanuki
	Lista l = {0}; pastas(lista, &l); qsort(l.n, l.c, sizeof *l.n, ordem);
	int i = 0; if (*atual) while (i < l.c && strcasecmp(l.n[i], atual) <= 0) i++;
	while (i < l.c && !abre(l.n[i], true)) i++; // pula os que não abrirem
	if (i == l.c) {
		abre("", true);
		if (!l.c) avisa(T("nenhum outro personagem", "no other characters"), pasta);
	}
	for (i = 0; i < l.c; i++) free(l.n[i]);
}
static void prepara_pasta(void) {
	pastas(guarda_pasta, NULL);
	snprintf(escolha, sizeof escolha, "%.*s/character", (int)(strrchr(pasta, '/') - pasta), pasta);
	for (char *p = pasta + 1; (p = strchr(p, '/')); p++) { *p = 0; mkdir(pasta, 0755); *p = '/'; }
	mkdir(pasta, 0755);
}
// na abertura: o último escolhido, ou o arquivo pedido em --model
static void personagem_inicio(const char *modelo) {
	prepara_pasta();
	if ((olheiro = inotify_init1(IN_NONBLOCK | IN_CLOEXEC)) >= 0)
		inotify_add_watch(olheiro, pasta, IN_CLOSE_WRITE | IN_MOVED_TO | IN_DELETE | IN_MOVED_FROM);
	char n[sizeof atual] = ""; FILE *f = fopen(escolha, "r");
	if (f) { if (!fgets(n, sizeof n, f)) *n = 0; fclose(f); }
	n[strcspn(n, "\n")] = 0;
	if (modelo) { if (!ler_modelo(fopen(modelo, "rb"))) die(erro); return; }
	if (strchr(n, '/') || !eh_glb(n) || !abre(n, false)) abre("", false);
	if (proximo) { proximo = 0; troca(); }
}
// no laço principal: --next pede o seguinte; arquivo novo na pasta abre na hora
static void personagem_vigia(void) {
	if (proximo) { proximo = 0; troca(); }
	char b[4096] __attribute__((aligned(8))), novo[sizeof atual] = ""; bool sumiu = false; ssize_t n;
	while (olheiro >= 0 && (n = read(olheiro, b, sizeof b)) > 0)
		for (char *p = b; p < b + n;) {
			struct inotify_event *e = (void *)p; p += sizeof *e + e->len;
			if (!e->len || !eh_glb(e->name)) continue;
			if (e->mask & (IN_CLOSE_WRITE | IN_MOVED_TO)) strcpy(novo, e->name);
			else { if (!strcmp(e->name, atual)) sumiu = true; if (!strcmp(e->name, novo)) *novo = 0; }
		}
	if (*novo) abre(novo, true);
	else if (sumiu && *atual) abre("", true);
}
static int abre_pasta(void) { // --folder
	prepara_pasta(); execlp("xdg-open", "xdg-open", pasta, (char *)NULL);
	puts(pasta); return 0;
}
