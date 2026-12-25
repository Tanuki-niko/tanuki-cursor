// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Tanuki-niko
// Carregado no KWin pelo tanuki-cursor enquanto ele roda: informa a posição do mouse.
var NAME = "io.github.tanuki_niko.TanukiCursor", PATH = "/io/github/tanuki_niko/TanukiCursor";
var last = 0, timer = new QTimer(), beat = new QTimer();
function send() {
	var p = workspace.cursorPos, s = workspace.virtualScreenSize;
	var w = workspace.activeWindow !== undefined ? workspace.activeWindow : workspace.activeClient;
	last = Date.now();
	callDBus(NAME, PATH, NAME, "Pos", p.x, p.y, 0, w && w.fullScreen ? 1 : 0, s.width, s.height);
}
timer.singleShot = true;
timer.timeout.connect(send);
beat.interval = 400;
beat.timeout.connect(send);
beat.start();
workspace.cursorPosChanged.connect(function () { // mouses rápidos avisam até 1000 vezes por segundo
	var d = Date.now() - last;
	if (d >= 7) send();
	else if (!timer.active) { timer.interval = 7 - d; timer.start(); }
});
send();
