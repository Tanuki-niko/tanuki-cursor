# make install          MangoWM: compila e instala em ~/.local
# make install-desktop  KDE, GNOME, Cinnamon, XFCE, MATE e outros em X11
CFLAGS ?= -O2 -Wall
BIN = $(HOME)/.local/bin
DATA = $(or $(XDG_DATA_HOME),$(HOME)/.local/share)
TEMA = $(DATA)/icons/tanuki-cursor
WP = $(shell pkg-config --variable=pkgdatadir wayland-protocols)
XO = $(WP)/unstable/xdg-output/xdg-output-unstable-v1.xml
# o layer-shell faz referência ao xdg_popup
XS = $(WP)/stable/xdg-shell/xdg-shell.xml
GEN = layer-shell.c layer-shell.h xdg-output.c xdg-output.h xdg-shell.c frag.h \
	image-source.c image-source.h image-copy.c image-copy.h toplevel-list.c
LIBS = -lwayland-client -lwayland-egl -lEGL -lGLESv2 -lm
NOMES = default left_ptr arrow pointer hand1 hand2 pointing_hand text xterm ibeam vertical-text \
	help question_arrow whats_this context-menu cell plus \
	crosshair cross alias link copy dnd-copy dnd-move dnd-none dnd-no-drop dnd-ask no-drop not-allowed \
	crossed_circle forbidden grab grabbing openhand closedhand move fleur all-scroll all-resize size_all \
	col-resize row-resize split_h split_v e-resize w-resize n-resize s-resize ne-resize nw-resize \
	se-resize sw-resize ew-resize ns-resize nesw-resize nwse-resize size_hor size_ver size_bdiag \
	size_fdiag sb_h_double_arrow sb_v_double_arrow h_double_arrow v_double_arrow left_side right_side \
	top_side bottom_side top_left_corner top_right_corner bottom_left_corner bottom_right_corner \
	zoom-in zoom-out center_ptr right_ptr top_left_arrow draft pencil wayland-cursor

DESENHO = pose.h pet.h gpu.h modelo.h modelos/tanuki.glb
all: tanuki-cursor

layer-shell.h: wlr-layer-shell-unstable-v1.xml ; wayland-scanner client-header $< $@
layer-shell.c: wlr-layer-shell-unstable-v1.xml ; wayland-scanner private-code $< $@
xdg-output.h: ; wayland-scanner client-header $(XO) $@
xdg-output.c: ; wayland-scanner private-code $(XO) $@
xdg-shell.c: ; wayland-scanner private-code $(XS) $@
image-source.h: ; wayland-scanner client-header $(WP)/staging/ext-image-capture-source/ext-image-capture-source-v1.xml $@
image-source.c: ; wayland-scanner private-code $(WP)/staging/ext-image-capture-source/ext-image-capture-source-v1.xml $@
image-copy.h: ; wayland-scanner client-header $(WP)/staging/ext-image-copy-capture/ext-image-copy-capture-v1.xml $@
image-copy.c: ; wayland-scanner private-code $(WP)/staging/ext-image-copy-capture/ext-image-copy-capture-v1.xml $@
toplevel-list.c: ; wayland-scanner private-code $(WP)/staging/ext-foreign-toplevel-list/ext-foreign-toplevel-list-v1.xml $@
frag.h: efeitos.frag
	(echo 'static const char FRAG[] ='; sed 's/\\/\\\\/g; s/"/\\"/g; s/.*/"&\\n"/' $<; echo ';') > $@

tanuki-cursor: tanuki.c $(DESENHO) mice.h $(GEN)
	$(CC) $(CFLAGS) tanuki.c layer-shell.c xdg-output.c xdg-shell.c image-source.c image-copy.c toplevel-list.c -o $@ $(LIBS)

# tema de cursor transparente: 8x8 px, um atalho por nome. A altura do ponto
# quente diz ao programa qual é o cursor: 1 = espera, 2 = progresso
XCUR = (printf 'Xcur\020\0\0\0\0\0\1\0\1\0\0\0\2\0\375\377\030\0\0\0\034\0\0\0\044\0\0\0\2\0\375\377\030\0\0\0\1\0\0\0\010\0\0\0\010\0\0\0\0\0\0\0\$(1)\0\0\0\0\0\0\0'; head -c 256 /dev/zero)
tema:
	mkdir -p $(TEMA)/cursors
	printf '[Icon Theme]\nName=tanuki-cursor\nComment=transparente\n' > $(TEMA)/index.theme
	$(call XCUR,0) > $(TEMA)/cursors/vazio
	$(call XCUR,1) > $(TEMA)/cursors/espera
	$(call XCUR,2) > $(TEMA)/cursors/progresso
	for n in $(NOMES); do ln -sf vazio $(TEMA)/cursors/$$n; done
	for n in wait watch; do ln -sf espera $(TEMA)/cursors/$$n; done
	for n in progress left_ptr_watch half-busy; do ln -sf progresso $(TEMA)/cursors/$$n; done

install: all tema
	mkdir -p $(BIN)
	cp tanuki-cursor $(BIN)/tanuki-cursor.new && mv $(BIN)/tanuki-cursor.new $(BIN)/tanuki-cursor

uninstall:
	rm -f $(BIN)/tanuki-cursor
	rm -rf $(TEMA)

# ---------- KDE Plasma, GNOME, Cinnamon, XFCE, MATE e outros em X11 ----------
desktop: desktop/tanuki-cursor
PONTO = $(DATA)/icons/tanuki-ponto
EXT = $(DATA)/gnome-shell/extensions/tanuki-cursor@tanuki-niko.github.io
DLIBS = dbus-1 x11 xext xfixes xi xrandr egl glesv2
desktop/kwin.h: desktop/kwin.js
	(echo 'static const char KWIN_JS[] ='; sed 's/\\/\\\\/g; s/"/\\"/g; s/.*/"&\\n"/' $<; echo ';') > $@
desktop/tanuki-cursor: desktop/tanuki-desktop.c $(DESENHO) mice.h frag.h desktop/kwin.h
	$(CC) $(CFLAGS) $$(pkg-config --cflags $(DLIBS)) $< -o $@ $$(pkg-config --libs $(DLIBS)) -lm

install-desktop: desktop
	mkdir -p $(BIN) $(PONTO)/cursors $(EXT) $(DATA)/applications $(DATA)/icons/hicolor/256x256/apps
	cp desktop/tanuki-cursor $(BIN)/tanuki-cursor.new && mv $(BIN)/tanuki-cursor.new $(BIN)/tanuki-cursor
	printf '[Icon Theme]\nName=Tanuki (ponto)\nComment=Usado pelo tanuki-cursor no KDE\nInherits=breeze_cursors\n' > $(PONTO)/index.theme
	cp desktop/ponto $(PONTO)/cursors/left_ptr
	for n in default arrow top_left_arrow pointer hand1 hand2 pointing_hand; do ln -sf left_ptr $(PONTO)/cursors/$$n; done
	mkdir -p $(HOME)/.icons && ln -sfn $(PONTO) $(HOME)/.icons/tanuki-ponto # o KDE só procura aqui
	cp desktop/gnome/extension.js desktop/gnome/metadata.json desktop/gnome/LICENSE $(EXT)/
	cp desktop/tanuki-cursor.png $(DATA)/icons/hicolor/256x256/apps/
	sed 's|@BIN@|$(BIN)|' desktop/tanuki-cursor.desktop > $(DATA)/applications/tanuki-cursor.desktop

uninstall-desktop:
	rm -f $(BIN)/tanuki-cursor $(DATA)/applications/tanuki-cursor.desktop $(DATA)/icons/hicolor/256x256/apps/tanuki-cursor.png
	rm -f $(HOME)/.icons/tanuki-ponto
	rm -rf $(PONTO) $(EXT)

# versão para Windows, compilada no Linux com o mingw-w64
windows: windows/tanuki-cursor.exe
MINGW = x86_64-w64-mingw32
windows/tanuki-cursor.exe: windows/tanuki-win.c windows/tanuki.rc windows/tanuki.manifest windows/tanuki.ico $(DESENHO) frag.h
	$(MINGW)-windres -Iwindows windows/tanuki.rc windows/recursos.o
	$(MINGW)-gcc -O2 -Wall -s -static -municode -mwindows windows/tanuki-win.c windows/recursos.o -o $@ \
		-lopengl32 -lgdi32 -ldwmapi -lshell32 -ladvapi32 -lcomdlg32

clean:
	rm -f $(GEN) tanuki-cursor windows/recursos.o desktop/tanuki-cursor desktop/kwin.h

.PHONY: all desktop install-desktop uninstall-desktop windows tema install uninstall clean
