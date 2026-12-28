# tanuki-cursor

**English** · [Português](README.pt-BR.md)

A tiny 3D tanuki that replaces your mouse pointer, for
[Linux](#linux-kde-gnome-and-others) (KDE Plasma, GNOME, Cinnamon, XFCE, MATE and
[MangoWM](#linux-mangowm)) and for [Windows 10 and 11](#windows) (experimental).

![The tanuki walking, clicking, rolling into a ball, loading, getting dizzy and stretching](docs/tanuki.gif)

Its front paws sit right where you click and the body follows behind. The model is made in Blender
and all the movement is computed as you go, so you can [use a character of your own](#your-own-character)
without animating anything. Clicks go straight through to your programs.

The first version, drawn only with formulas on the GPU, lives in the
[`glsl-version`](https://github.com/Tanuki-niko/tanuki-cursor/tree/glsl-version) branch.

## Characters

<table>
<tr>
<td align="center" width="50%"><img src="docs/foto-tanuki.png" width="360" alt="Tanuki"><br><b>Tanuki</b>: already inside the program</td>
<td align="center" width="50%"><img src="personagens/gatinho/foto.png" width="360" alt="Siamese kitten"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/gatinho/gatinho.glb"><b>Siamese kitten</b></a>: swats with its paws</td>
</tr>
<tr>
<td align="center" width="50%"><img src="personagens/raposinha/foto.png" width="360" alt="Little fox"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/raposinha/raposinha.glb"><b>Little fox</b></a>: sleeps wrapped in its tail</td>
<td align="center" width="50%"><img src="personagens/lobo-guara/foto.png" width="360" alt="Maned wolf"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/lobo-guara/lobo-guara.glb"><b>Maned wolf</b></a>: trots on long black-socked legs</td>
</tr>
<tr>
<td align="center" width="50%"><img src="personagens/pinguim/foto.png" width="360" alt="Penguin"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/pinguim/pinguim.glb"><b>Penguin</b></a>: slides on its belly when in a hurry</td>
<td align="center" width="50%"><img src="personagens/arara-azul/foto.png" width="360" alt="Hyacinth macaw"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/arara-azul/arara-azul.glb"><b>Hyacinth macaw</b></a>: flies, and clicks with its beak</td>
</tr>
<tr>
<td align="center" width="50%"><img src="personagens/calopsita/foto.png" width="360" alt="Cockatiel"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/calopsita/calopsita.glb"><b>Cockatiel</b></a>: whistles, raises its crest and asks for head scratches</td>
<td align="center" width="50%"><img src="personagens/hanako-blender/foto.png" width="360" alt="Hanako"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/hanako-blender/hanako.glb"><b>Hanako</b></a>: opens a magic circle while loading</td>
</tr>
</table>

Click many times in a row and they jump for joy:

![The tanuki, the kitten, the fox and the maned wolf jumping for joy](docs/pulinho.gif)

The cockatiel has mannerisms of its own: it sings with heart-shaped wings, dances, scratches its head with a foot, flattens
its crest to fly, bows for head scratches when you hold the button still, and sleeps with its beak tucked in its back:

![The cockatiel singing, dancing, scratching its head, flying, asking for head scratches and sleeping](docs/calopsita.gif)

Click a name to download its `.glb`, and see [how to use it or make your own](#your-own-character). The maned wolf, the
penguin and the macaw need version 1.3 or newer; the cockatiel needs one newer than 1.3.

## What it does

- Walks, runs, bends into turns, sits and falls asleep.
- Swats with one paw on left click and the other on right click, and holds on while you drag.
- Curls into a ball and rolls when you scroll.
- Spins its leaf in the air while the cursor is the busy or progress one.
- Spins with you if you shake or circle the mouse, then falls on its bottom seeing stars.
- Jumps for joy when you click many times in a row.
- Stretches with a yawn, or licks its paw and washes its face, when idle.
- Shows a small dot at the exact pointer position.
- Runs in and out from the edge of the screen, and hides during fullscreen games and videos.

## Windows

> **Experimental.** The Windows version has been tried on one real Windows PC and with Wine. If something looks
> wrong on yours, please [open an issue](https://github.com/Tanuki-niko/tanuki-cursor/issues).

**[Download tanuki-cursor.exe](https://github.com/Tanuki-niko/tanuki-cursor/raw/main/windows/tanuki-cursor.exe)**
and open it. There is nothing to install. It needs a graphics card with OpenGL 3.3.

The first time, Windows may say "Windows protected your PC", because the program is not digitally
signed. If you downloaded it from here, click **More info** and then **Run anyway**.

- **Ctrl+Alt+T**, or a click on the tray icon, calls the tanuki or sends it away.
- **Right-click** the tray icon to change character, for size, start with Windows and quit. The menu follows your Windows
  language: Portuguese if that is what you use, English otherwise.
- It hides and gives your pointer back in fullscreen games and videos, borderless or not, and
  whenever a game hides the cursor. It stays while you type.
- Remote access programs, such as TeamViewer, show the other computer's cursor, and that one does not become a dot.
- The arrow becomes a black dot drawn by Windows itself. Text and resize cursors stay as they are.
  Everything goes back to normal when you quit. If the program is killed and the dot stays, open it
  again and quit from the menu, or restart the PC.

To build it on Linux with `mingw-w64`: `make windows`


## Linux: KDE, GNOME and others

Works on **KDE Plasma** and **GNOME**, on Wayland or X11, and on **Cinnamon**, **XFCE**, **MATE** and
other desktops on X11. On X11, window compositing must be on.

On **Arch, CachyOS and Manjaro** there is a package, for these desktops and for MangoWM. It also sets up the
[click reactions](#click-reactions-optional):

```sh
git clone https://github.com/Tanuki-niko/tanuki-cursor
cd tanuki-cursor/aur
makepkg -si
```

If you already used `make install` or `make install-desktop`, run the matching `make uninstall` first. On other
systems, or to build it by hand, start with the build packages:

```sh
# Debian, Ubuntu, Mint
sudo apt install gcc make pkg-config libdbus-1-dev libx11-dev libxext-dev libxfixes-dev libxi-dev libxrandr-dev libegl-dev libgles-dev
# Fedora
sudo dnf install gcc make pkgconf dbus-devel libX11-devel libXext-devel libXfixes-devel libXi-devel libXrandr-devel libglvnd-devel
# Arch, CachyOS, Manjaro
sudo pacman -S --needed base-devel dbus libx11 libxext libxfixes libxi libxrandr libglvnd
```

Then, in the project folder:

```sh
make install-desktop      # installs to ~/.local
~/.local/bin/tanuki-cursor
```

**On GNOME with Wayland**, log out and back in once, then enable the extension that comes with it:

```sh
gnome-extensions enable tanuki-cursor@tanuki-niko.github.io
```

It also shows up in your applications menu as **Tanuki Cursor**. Open it to call the tanuki, open it again
to send it away. For a keyboard shortcut, add one in your system settings that runs
`/home/YOUR_USER/.local/bin/tanuki-cursor --toggle`. To start it at login:

```sh
mkdir -p ~/.config/autostart
sed 's/ --toggle//' ~/.local/share/applications/tanuki-cursor.desktop > ~/.config/autostart/tanuki-cursor.desktop
```

What changes between desktops:

| | Clicks | Scrolling | Loading | Pointer |
|---|---|---|---|---|
| X11 (any desktop) | yes | yes | yes | hidden |
| GNOME on Wayland | yes | with [the rule below](#click-reactions-optional) | while apps open | hidden |
| KDE on Wayland | with [the rule below](#click-reactions-optional) | with the rule | no | becomes a black dot |

KDE doesn't let programs hide the pointer, so the tanuki switches your cursor theme to a dot and puts
yours back when it leaves. If it is killed and the dot stays, open it and send it away again.

To remove it, delete `~/.config/autostart/tanuki-cursor.desktop` if you made one and run
`make uninstall-desktop`.

This version is new. It was tested on virtual screens with GNOME 46, KWin 5.27 (Wayland) and XFCE's
window manager (X11), not yet on a real desktop, and not on Plasma 6, Cinnamon or MATE.

## Linux: MangoWM

You need MangoWM, a GPU with OpenGL ES 3, `gcc`, `make`, `wayland` and `wayland-protocols`.
Tested with MangoWM 0.19.15 on CachyOS.

```sh
make install          # installs to ~/.local
setsid -f tanuki-cursor
```

To start it with Mango, toggle it with Super+T and change characters with Super+Shift+T, add this to your
Mango config. Use the full path, since `~/.local/bin` may not be in Mango's `PATH`:

```ini
exec_once = /home/YOUR_USER/.local/bin/tanuki-cursor
bind = SUPER, t, spawn, /home/YOUR_USER/.local/bin/tanuki-cursor --toggle
bind = SUPER+SHIFT, t, spawn, /home/YOUR_USER/.local/bin/tanuki-cursor --next
```

If you change the size, use the same one on every line.

### Click reactions (optional)

MangoWM and KDE on Wayland don't tell other programs about clicks, and neither they nor GNOME report
scrolling, so the tanuki reads the mouse from `/dev/input`.
This rule gives your user **read-only access, to mice only**, not keyboards:

```sh
echo 'SUBSYSTEM=="input", KERNEL=="event*", ENV{ID_INPUT_MOUSE}=="1", ENV{ID_INPUT_KEYBOARD}!="1", GROUP="'$(id -gn)'", MODE="0640"' | sudo tee /etc/udev/rules.d/70-tanuki-mouse.rules
sudo udevadm control --reload
sudo udevadm trigger --subsystem-match=input --action=change
```

With it, any program running as your user can see mouse movement and clicks. Without it, the tanuki
works the same but doesn't react to clicks or scrolling.

### Usage

```sh
tanuki-cursor 0.6          # size, from 0.3 to 4 (default: 0.8)
tanuki-cursor --toggle     # toggle: starts it, or sends it off the screen
tanuki-cursor --next       # next character
tanuki-cursor --folder     # open the characters folder
tanuki-cursor --keep-arrow # keep the arrow visible
tanuki-cursor --fps        # print frames per second
tanuki-cursor --model x.glb # this character, just this once
pkill tanuki-cursor        # quit and restore the arrow
mmsg dispatch reload_config   # MangoWM: if the arrow doesn't come back
make uninstall             # MangoWM; elsewhere: make uninstall-desktop
```

### How it knows something is loading

On X11, the server reports the current cursor. On GNOME, the extension reports apps that are opening.

Mango doesn't share the cursor shape. In the tanuki's transparent cursor theme, each loading cursor has
a different hotspot, and the `ext-image-copy-capture` protocol reports when it changes. No screen
contents are captured. Programs that draw their own cursor go unnoticed.

## Your own character

Characters are `.glb` files. Besides the tanuki there are a kitten, a little fox, a maned
wolf, a penguin, a hyacinth macaw, a cockatiel and a girl, Hanako. All of them are in [`personagens/`](personagens), with pictures and
download links.

- **Windows:** right-click the icon near the clock → **Change character...** and click one. They all come
  with the program. For another one, use **Open a .glb**; it is remembered the next time, so keep the file where it is.
- **Linux:** open **Tanuki Cursor: change character** in the applications menu. Each time, it goes to the next one,
  and the choice is remembered. The ones in `personagens/` are already installed. To add another, put its `.glb` in
  `~/.local/share/tanuki-cursor/characters`: it shows up right away, with no restart. If you save the file again from
  Blender, it is reloaded.

To make yours, open one of these in Blender and keep the armature: the program moves the bones by name, so there is
nothing to animate.

- **An animal, on four legs:** `personagens/gatinho/gatinho.blend` or `personagens/raposinha/raposinha.blend`
- **An animal with long legs and a neck:** `personagens/lobo-guara/lobo-guara.blend`. Good for a deer or a horse too.
- **A penguin, with flippers:** `personagens/pinguim/pinguim.blend`. It waddles, and slides on its belly when in a hurry.
- **A bird that flies:** `personagens/arara-azul/arara-azul.blend`. Model the wings open: the program folds them.
- **A bird with a crest:** `personagens/calopsita/calopsita.blend`. The same bird with two more bones, which raise and flatten the crest.
- **A person, on two legs:** `personagens/hanako-blender/hanako.blend`. Model the hands open: the program closes them.

The program tells the skeletons apart by a bone only that one has: `hand.L` (person), `flipper_1.L` (penguin), `crest_1`
(cockatiel), `wing_1.L` (bird) or `neck` without wings (long legs). So keep at least that bone.

1. Model over the skeleton, in the same pose, without moving or renaming the bones.
2. Attach the body with **Ctrl+P → With Automatic Weights**. Attach the head pieces to the `head` bone,
   a hat or leaf to `hat`, and the lower half of a beak to `jaw`.
3. Objects with these names only show up at the right time: `eyes_open`, `eyes_closed`, `eyes_dizzy`,
   `mouth_open`, `mouth_closed` and, for people, `eyes_magic` (while something loads).
4. For colours, use the material's base colour or a colour attribute. Image textures are not read yet.
   The colour of a material named `accent` is used for the stars and the click effect.
5. Export as **glTF Binary (.glb)**. If you painted with a colour attribute, set vertex colours to *Active*.

The scripts in `modelos/` build all the characters: `blender -b -P modelos/tanuki.py`. To see yours in every pose without
opening the program, on Linux: `make fotos && modelos/fotos your.glb photo.png tudo`. After changing the tanuki, build the program again: the model goes inside it.

## Files

- `pose.h`: skeleton and poses
- `pessoa.h`: the same, for characters on two legs
- `pinguim.h`, `ave.h`: the same, for penguins and birds
- `calopsita.h`: the cockatiel's mannerisms, on top of the bird
- `pet.h`: behaviour, shared by all versions
- `modelos/`: the tanuki, as a Blender file and `.glb`, and the scripts
- `personagens/`: the other characters, and how to send yours
- `modelo.h`: reads the `.glb`, ties its bones to the pose and draws it
- `efeitos.frag`: outline, shadow, dot, stars and loading
- `gpu.h`: puts it all together on the GPU
- `tanuki.c`: MangoWM version
- `desktop/`: version for KDE, GNOME and X11 desktops, with the GNOME extension
- `personagem.h`: characters folder and switching on Linux
- `aur/`: package for Arch Linux
- `mice.h`: reads mouse buttons and scrolling on Linux
- `windows/`: Windows version

The code comments are in Portuguese.

## Credits and license

Inspired by [Cat cursor](https://cat-cursor-xi.vercel.app) and the classic oneko. No code or art was
taken from them.

Copyright (C) 2026 Tanuki-niko. Free software under the [GNU GPL, version 3 or later](LICENSE): use it,
change it and share it. If you distribute it, changed or not, keep the credits and offer the source code
under the same license. It comes with no warranty.

Two parts have their own license: the GNOME extension in `desktop/gnome/` is
[GPL-2.0-or-later](desktop/gnome/LICENSE), like GNOME Shell itself, and
`wlr-layer-shell-unstable-v1.xml` is a third-party protocol, with its license inside the file.
