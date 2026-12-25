// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2026 Tanuki-niko
// O jeito de esconder a seta segue o js/ui/magnifier.js do GNOME Shell (GPL-2.0-or-later).
//
// Ajuda o tanuki-cursor no GNOME em Wayland, onde programas comuns não veem o
// mouse: informa a posição e esconde a seta enquanto o tanuki está na tela.
// Se o programa fechar ou travar, a seta volta sozinha.
import Clutter from 'gi://Clutter';
import Gio from 'gi://Gio';
import GLib from 'gi://GLib';
import Meta from 'gi://Meta';
import Shell from 'gi://Shell';
import * as Main from 'resource:///org/gnome/shell/ui/main.js';
import {Extension} from 'resource:///org/gnome/shell/extensions/extension.js';

const NAME = 'io.github.tanuki_niko.TanukiCursor';
const PATH = '/io/github/tanuki_niko/TanukiCursor';
const HIDE = 1, BUSY = 2;

export default class TanukiExtension extends Extension {
    enable() {
        this._tracker = global.backend.get_cursor_tracker?.() ??
            Meta.CursorTracker.get_for_display(global.display);
        this._watch = Gio.bus_watch_name(Gio.BusType.SESSION, NAME, Gio.BusNameWatcherFlags.NONE,
            (bus, _name, owner) => this._start(bus, owner), () => this._stop());
    }

    disable() {
        Gio.bus_unwatch_name(this._watch);
        this._stop();
        this._tracker = null;
    }

    _start(bus, owner) {
        this._stop();
        this._bus = bus;
        this._owner = owner;
        // o programa pede para esconder a seta só quando o tanuki já chegou nela
        this._signal = bus.signal_subscribe(owner, NAME, 'Arrow', PATH, null, Gio.DBusSignalFlags.NONE,
            (_b, _s, _p, _i, _n, args) => {
                this._wantHidden = !args.get_child_value(0).get_boolean();
                this._apply();
            });
        this._starting = new Set();
        this._apps = Shell.AppSystem.get_default();
        this._appsId = this._apps.connect('app-state-changed', (_a, app) => {
            if (app.state === Shell.AppState.STARTING)
                this._starting.add(app);
            else
                this._starting.delete(app);
        });
        this._moved = 0;
        this._tick();
    }

    _stop() {
        if (!this._bus)
            return;
        if (this._timer)
            GLib.source_remove(this._timer);
        this._timer = 0;
        this._bus.signal_unsubscribe(this._signal);
        this._apps.disconnect(this._appsId);
        this._wantHidden = false;
        this._apply();
        this._starting = this._apps = this._bus = this._last = null;
    }

    // Na visão geral, em menus do GNOME e na tela de bloqueio o tanuki ficaria por trás
    _covered() {
        return Main.overview.visible || Main.modalCount > 0 || Main.sessionMode.isLocked;
    }

    _apply() {
        const hide = !!this._wantHidden && !this._covered();
        if (hide === !!this._hidden)
            return;
        this._hidden = hide;
        const seat = Clutter.get_default_backend().get_default_seat();
        if (hide)
            seat.inhibit_unfocus();
        else
            seat.uninhibit_unfocus();
        if (this._tracker.inhibit_cursor_visibility) { // GNOME 49 em diante
            if (hide)
                this._tracker.inhibit_cursor_visibility();
            else
                this._tracker.uninhibit_cursor_visibility();
        } else {
            if (hide) {
                this._visId = this._tracker.connect('visibility-changed', () => {
                    if (this._tracker.get_pointer_visible())
                        this._tracker.set_pointer_visible(false);
                });
            } else {
                this._tracker.disconnect(this._visId);
            }
            this._tracker.set_pointer_visible(!hide);
        }
    }

    _tick() {
        const [x, y, mods] = global.get_pointer();
        const now = GLib.get_monotonic_time() / 1000;
        const buttons = (mods & Clutter.ModifierType.BUTTON1_MASK ? 1 : 0) |
            (mods & Clutter.ModifierType.BUTTON3_MASK ? 2 : 0);
        const flags = (this._covered() || global.display.focus_window?.is_fullscreen() ? HIDE : 0) |
            (this._starting.size > 0 ? BUSY : 0);
        const key = `${x},${y},${buttons},${flags}`;
        if (key !== this._last || now - this._sent > 500) {
            if (key !== this._last)
                this._moved = now;
            this._last = key;
            this._sent = now;
            this._bus.call(this._owner, PATH, NAME, 'Pos',
                new GLib.Variant('(iiuuii)', [x, y, buttons, flags, global.stage.width, global.stage.height]),
                null, Gio.DBusCallFlags.NO_AUTO_START, -1, null, null);
            this._apply();
        }
        // parado, consulta o mouse menos vezes
        this._timer = GLib.timeout_add(GLib.PRIORITY_DEFAULT, now - this._moved < 500 ? 7 : 30, () => {
            this._tick();
            return GLib.SOURCE_REMOVE;
        });
    }
}
