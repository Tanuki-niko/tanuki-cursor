// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Leitura dos botões e da rolagem no Linux, comum às versões mango e desktop.
#pragma once
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <linux/input.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include "pet.h"

// Lidos direto do dispositivo, só para reagir: o clique segue normal para os
// programas. Sem permissão de leitura, o tanuki só não reage.
#define MAXMOUSE 8
static struct { int fd; char path[64]; } mice[MAXMOUSE];
static int nmice;
static void find_mice(void) {
	glob_t g;
	if (glob("/dev/input/event*", 0, NULL, &g) != 0) return;
	for (size_t i = 0; i < g.gl_pathc && nmice < MAXMOUSE; i++) {
		bool have = false;
		for (int k = 0; k < nmice; k++) have |= !strcmp(mice[k].path, g.gl_pathv[i]);
		if (have || strlen(g.gl_pathv[i]) >= sizeof mice[0].path) continue;
		int fd = open(g.gl_pathv[i], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
		if (fd < 0) continue;
		unsigned char keys[KEY_MAX / 8 + 1] = {0};
		if (ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys) < 0 || !(keys[BTN_LEFT / 8] >> (BTN_LEFT % 8) & 1)) {
			close(fd); continue;
		}
		mice[nmice].fd = fd; strcpy(mice[nmice++].path, g.gl_pathv[i]);
	}
	globfree(&g);
}
static bool read_mice(void) {
	bool any = false;
	for (int i = 0; i < nmice; i++) {
		struct input_event e[32]; ssize_t n;
		while ((n = read(mice[i].fd, e, sizeof e)) > 0)
			for (size_t k = 0; k < n / sizeof *e; k++) {
				int b = e[k].code == BTN_LEFT ? 0 : e[k].code == BTN_RIGHT ? 1 : -1;
				if (e[k].type == EV_KEY && b >= 0) {
					down[b] = e[k].value; presses[b] += e[k].value == 1; any = true;
				} else if (e[k].type == EV_REL && e[k].code == REL_WHEEL) { wheel += e[k].value; any = true; }
			}
		if (n == 0 || (n < 0 && errno != EAGAIN && errno != EINTR)) { // desconectado
			close(mice[i].fd); mice[i--] = mice[--nmice]; down[0] = down[1] = false;
		}
	}
	return any;
}
