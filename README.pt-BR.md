# tanuki-cursor

[English](README.md) · **Português**

Um tanuki 3D no lugar da seta do mouse, para [Linux](#linux-kde-gnome-e-outros) (KDE Plasma, GNOME,
Cinnamon, XFCE, MATE e [MangoWM](#linux-mangowm)) e para [Windows 10 e 11](#windows) (experimental).

![O tanuki andando, clicando, virando bolinha, carregando, ficando tonto e se espreguiçando](docs/tanuki.gif)

A pata da frente fica no ponto do clique e o corpo vem atrás. O modelo é feito no Blender e o
movimento é todo calculado na hora, então dá para [usar um personagem seu](#seu-próprio-personagem) sem
animar nada. Os cliques passam direto para os seus programas.

A primeira versão, desenhada só com fórmulas na placa de vídeo, está na branch
[`glsl-version`](https://github.com/Tanuki-niko/tanuki-cursor/tree/glsl-version).

## Personagens

<table>
<tr>
<td align="center" width="50%"><img src="docs/foto-tanuki.png" width="360" alt="Tanuki"><br><b>Tanuki</b>: já vem no programa</td>
<td align="center" width="50%"><img src="personagens/gatinho/foto.png" width="360" alt="Gatinho siamês"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/gatinho/gatinho.glb"><b>Gatinho siamês</b></a>: dá patadinhas</td>
</tr>
<tr>
<td align="center" width="50%"><img src="personagens/raposinha/foto.png" width="360" alt="Raposinha"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/raposinha/raposinha.glb"><b>Raposinha</b></a>: dorme enrolada no rabão</td>
<td align="center" width="50%"><img src="personagens/lobo-guara/foto.png" width="360" alt="Lobo-guará"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/lobo-guara/lobo-guara.glb"><b>Lobo-guará</b></a>: trota com as pernonas de meia preta</td>
</tr>
<tr>
<td align="center" width="50%"><img src="personagens/pinguim/foto.png" width="360" alt="Pinguim"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/pinguim/pinguim.glb"><b>Pinguim</b></a>: desliza de barriga quando tem pressa</td>
<td align="center" width="50%"><img src="personagens/arara-azul/foto.png" width="360" alt="Arara-azul"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/arara-azul/arara-azul.glb"><b>Arara-azul</b></a>: voa e clica com o bico</td>
</tr>
<tr>
<td align="center" width="50%"><img src="personagens/calopsita/foto.png" width="360" alt="Calopsita"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/calopsita/calopsita.glb"><b>Calopsita</b></a>: assobia, levanta a crista e pede cafuné</td>
<td align="center" width="50%"><img src="personagens/hanako-blender/foto.png" width="360" alt="Hanako"><br><a href="https://github.com/Tanuki-niko/tanuki-cursor/raw/main/personagens/hanako-blender/hanako.glb"><b>Hanako</b></a>: abre um círculo mágico ao carregar</td>
</tr>
</table>

Clique várias vezes seguidas e eles pulam de alegria:

![O tanuki, o gatinho, a raposinha e o lobo-guará pulando de alegria](docs/pulinho.gif)

A calopsita tem trejeitos só dela: canta com as asas em coração, dança, coça a cabeça com o pé, deita a crista para voar,
abaixa a cabeça pedindo cafuné quando você segura o botão parado e dorme com o bico nas penas das costas:

![A calopsita cantando, dançando, coçando a cabeça, voando, pedindo cafuné e dormindo](docs/calopsita.gif)

Clique em um nome para baixar o `.glb` e veja [como usar ou fazer o seu](#seu-próprio-personagem). O lobo-guará, o pinguim e
a arara precisam da versão 1.3 ou mais nova; a calopsita, de uma mais nova que a 1.3.

## O que ele faz

- Anda, corre, dobra o corpo nas curvas, senta e dorme.
- Dá patadas no clique esquerdo e no direito, e agarra enquanto você arrasta.
- Pula de alegria com cliques seguidos.
- Quando está à toa, se espreguiça bocejando ou lambe a patinha e lava o rosto.
- Vira uma bolinha e rola quando você usa o scroll.
- Gira com o mouse se você sacudir ou rodar: cambaleia, cai sentado vendo estrelas e sacode a cabeça.
- Faz a folha girar enquanto o cursor é o de espera ou de progresso.
- Mostra um ponto com sombra na posição exata do mouse.
- Entra e sai correndo por uma das bordas da tela.
- Some em tela cheia e devolve a seta. Ao fechar, a seta também volta.

## Windows

> **Experimental.** A versão para Windows foi testada em um PC com Windows de verdade e no Wine. Se algo der errado
> no seu, [conte como foi](https://github.com/Tanuki-niko/tanuki-cursor/issues).

**[Baixe o tanuki-cursor.exe](https://github.com/Tanuki-niko/tanuki-cursor/raw/main/windows/tanuki-cursor.exe)**
e abra. Não precisa instalar. Ele pede uma placa de vídeo com OpenGL 3.3.

Na primeira vez o Windows pode mostrar "O Windows protegeu o computador", porque o programa não tem
assinatura digital. Se você baixou daqui, clique em **Mais informações** e **Executar assim mesmo**.

- **Ctrl+Alt+T**, ou um clique no ícone perto do relógio, chama o tanuki ou manda embora.
- O **botão direito** no ícone abre o menu: trocar personagem, tamanho, abrir junto com o Windows e sair. Ele fica em
  português ou, se o Windows estiver em outro idioma, em inglês.
- Ele se esconde e devolve a seta em jogos e vídeos em tela cheia, com ou sem bordas, e quando o jogo
  esconde o cursor. Enquanto você digita, ele fica.
- Programas de acesso remoto, como o TeamViewer, mostram o cursor do outro computador, e esse não vira ponto.
- A seta vira um ponto preto, desenhado pelo próprio Windows. Os cursores de texto e de redimensionar
  continuam os seus. Ao sair, tudo volta. Se ele for encerrado à força e o ponto ficar, abra o tanuki
  de novo e escolha **Sair**, ou reinicie o PC.

Para compilar no Linux, com o `mingw-w64`: `make windows`

## Linux: KDE, GNOME e outros

Funciona no **KDE Plasma** e no **GNOME**, em Wayland ou X11, e no **Cinnamon**, **XFCE**, **MATE** e
outros ambientes em X11. Em X11, a composição de janelas precisa estar ligada.

No **Arch, CachyOS e Manjaro** há um pacote, para esses ambientes e para o MangoWM. Ele também já deixa prontas as
[reações a cliques](#reações-a-cliques-opcional):

```sh
git clone https://github.com/Tanuki-niko/tanuki-cursor
cd tanuki-cursor/aur
makepkg -si
```

Se você já usou `make install` ou `make install-desktop`, rode antes o `make uninstall` correspondente. Nos outros
sistemas, ou para compilar à mão, comece pelos pacotes de compilação:

```sh
# Debian, Ubuntu, Mint
sudo apt install gcc make pkg-config libdbus-1-dev libx11-dev libxext-dev libxfixes-dev libxi-dev libxrandr-dev libegl-dev libgles-dev
# Fedora
sudo dnf install gcc make pkgconf dbus-devel libX11-devel libXext-devel libXfixes-devel libXi-devel libXrandr-devel libglvnd-devel
# Arch, CachyOS, Manjaro
sudo pacman -S --needed base-devel dbus libx11 libxext libxfixes libxi libxrandr libglvnd
```

Depois, na pasta do projeto:

```sh
make install-desktop      # instala em ~/.local
~/.local/bin/tanuki-cursor
```

**No GNOME com Wayland**, saia da sessão e entre de novo uma vez. Depois ative a extensão que vem junto:

```sh
gnome-extensions enable tanuki-cursor@tanuki-niko.github.io
```

Ele também aparece no menu de aplicativos como **Tanuki Cursor**. Abra para chamar o tanuki e abra de
novo para mandar embora. Para ter um atalho de teclado, crie um nas configurações do sistema com o comando
`/home/SEU_USUARIO/.local/bin/tanuki-cursor --alternar`. Para abrir junto com o computador:

```sh
mkdir -p ~/.config/autostart
sed 's/ --toggle//' ~/.local/share/applications/tanuki-cursor.desktop > ~/.config/autostart/tanuki-cursor.desktop
```

O que muda entre os ambientes:

| | Cliques | Rolagem | Carregando | Seta |
|---|---|---|---|---|
| X11 (qualquer ambiente) | sim | sim | sim | some |
| GNOME em Wayland | sim | com [a regra abaixo](#reações-a-cliques-opcional) | enquanto um programa abre | some |
| KDE em Wayland | com [a regra abaixo](#reações-a-cliques-opcional) | com a regra | não | vira um ponto preto |

O KDE não deixa programas esconderem a seta. Por isso o tanuki troca o tema de cursor por um ponto e
devolve o seu ao sair. Se ele for encerrado à força e o ponto ficar, abra e mande embora de novo.

Para remover, apague `~/.config/autostart/tanuki-cursor.desktop`, se tiver criado, e rode
`make uninstall-desktop`.

Esta versão é nova. Foi testada em telas virtuais com o GNOME 46, o KWin 5.27 (Wayland) e o gerenciador
de janelas do XFCE (X11). Ainda não rodou em um computador real, nem no Plasma 6, no Cinnamon ou no MATE.

## Linux: MangoWM

Precisa de MangoWM, uma GPU com OpenGL ES 3, `gcc`, `make`, `wayland` e `wayland-protocols`.
Testado com o MangoWM 0.19.15 no CachyOS.

```sh
make install          # instala em ~/.local
setsid -f tanuki-cursor
```

Para abrir junto com o mango e ligar ou desligar com Super+T, ponha na configuração dele
(com o caminho completo, porque `~/.local/bin` pode não estar no `PATH` do mango):

```ini
exec_once = /home/SEU_USUARIO/.local/bin/tanuki-cursor
bind = SUPER, t, spawn, /home/SEU_USUARIO/.local/bin/tanuki-cursor --alternar
bind = SUPER+SHIFT, t, spawn, /home/SEU_USUARIO/.local/bin/tanuki-cursor --trocar
```

Se você mudar o tamanho, use o mesmo em todas as linhas. Super+T chama ou manda embora, e Super+Shift+T troca o personagem.

## Reações a cliques (opcional)

O MangoWM e o KDE em Wayland não informam cliques a outros programas, e nem eles nem o GNOME informam
a rolagem. Então o tanuki lê o mouse em `/dev/input`.
Esta regra dá ao seu usuário acesso **só de leitura e só aos mouses**, não aos teclados:

```sh
echo 'SUBSYSTEM=="input", KERNEL=="event*", ENV{ID_INPUT_MOUSE}=="1", ENV{ID_INPUT_KEYBOARD}!="1", GROUP="'$(id -gn)'", MODE="0640"' | sudo tee /etc/udev/rules.d/70-tanuki-mouse.rules
sudo udevadm control --reload
sudo udevadm trigger --subsystem-match=input --action=change
```

Com ela, qualquer programa do seu usuário pode ver os movimentos e cliques do mouse.
Sem ela, o tanuki funciona igual, só não reage aos cliques.

## Uso

```sh
tanuki-cursor 0.6          # tamanho, de 0.3 a 4 (padrão: 0.8)
tanuki-cursor --alternar   # liga; se já estiver ligado, sai pela borda e fecha
tanuki-cursor --trocar     # próximo personagem
tanuki-cursor --pasta      # abre a pasta de personagens
tanuki-cursor --com-seta   # mantém a seta
tanuki-cursor --fps        # mostra os quadros por segundo
tanuki-cursor --modelo x.glb # este personagem, só desta vez
pkill tanuki-cursor        # fecha e devolve a seta
mmsg dispatch reload_config   # MangoWM: se a seta não voltar
make uninstall             # MangoWM; nos outros: make uninstall-desktop
```

## Como ele sabe que algo está carregando

Em X11, o servidor informa o cursor atual. No GNOME, a extensão avisa quais programas estão abrindo.

O mango não informa o formato do cursor. No tema transparente do tanuki, cada cursor de
carregamento tem um ponto quente diferente, e o protocolo `ext-image-copy-capture` avisa
quando ele muda. Nenhuma imagem da tela é capturada. Só funciona com programas que usam o
cursor do sistema; os que desenham o próprio cursor não são percebidos.

## Seu próprio personagem

Os personagens são arquivos `.glb`. Além do tanuki, tem um gatinho, uma raposinha, um
lobo-guará, um pinguim, uma arara-azul, uma calopsita e uma menina, a Hanako. Todos ficam em [`personagens/`](personagens), com fotos e
links para baixar.

- **Windows:** botão direito no ícone perto do relógio → **Trocar personagem...** e clique em um. Todos já vêm
  no programa. Para usar outro, **Abrir um .glb**; ele é lembrado da próxima vez, então deixe o arquivo no mesmo lugar.
- **Linux:** abra **Tanuki Cursor: trocar personagem** no menu de aplicativos. A cada vez ele passa para o próximo, e a
  escolha fica guardada. Os de `personagens/` já vêm instalados. Para colocar outro, ponha o `.glb` em
  `~/.local/share/tanuki-cursor/characters`: ele aparece na hora, sem reiniciar nada. Se você salvar o arquivo de novo
  pelo Blender, ele recarrega.

Para fazer o seu, abra um destes no Blender e mantenha a armação: o programa move os ossos pelo nome, então não precisa
animar nada.

- **Um bicho, de quatro patas:** `personagens/gatinho/gatinho.blend` ou `personagens/raposinha/raposinha.blend`
- **Um bicho de pernas compridas e pescoço:** `personagens/lobo-guara/lobo-guara.blend`. Serve também para veado ou cavalo.
- **Um pinguim, com nadadeiras:** `personagens/pinguim/pinguim.blend`. Anda gingando e, com pressa, desliza de barriga.
- **Uma ave que voa:** `personagens/arara-azul/arara-azul.blend`. Modele as asas abertas: o programa fecha.
- **Uma ave com crista:** `personagens/calopsita/calopsita.blend`. É a mesma ave com dois ossos a mais, que levantam e deitam a crista.
- **Uma pessoa, em pé:** `personagens/hanako-blender/hanako.blend`. Modele as mãos abertas: o programa fecha.

O programa reconhece o esqueleto por um osso que só ele tem: `hand.L` (gente), `flipper_1.L` (pinguim), `crest_1` (calopsita), `wing_1.L` (ave) ou
`neck` sem asas (pernas compridas). Então mantenha pelo menos esse osso.

1. Modele em cima do esqueleto, na mesma pose, sem mover nem renomear os ossos.
2. Prenda o corpo com **Ctrl+P → Com pesos automáticos**. Prenda as peças da cabeça no osso `head`, um
   chapéu ou folha no `hat` e a metade de baixo do bico no `jaw`.
3. Objetos com estes nomes só aparecem na hora certa: `eyes_open`, `eyes_closed`, `eyes_dizzy`,
   `mouth_open`, `mouth_closed` e, para pessoas, `eyes_magic` (enquanto algo carrega).
4. Para as cores, use a cor base do material ou um atributo de cor. Imagens de textura ainda não são lidas.
   A cor de um material chamado `accent` vale para as estrelas e o efeito do clique.
5. Exporte como **glTF Binary (.glb)**. Se pintou com atributo de cor, deixe as cores de vértice em *Active*.

Os scripts em `modelos/` montam todos os personagens: `blender -b -P modelos/tanuki.py`. Para ver o seu em todas as poses
sem abrir o programa, no Linux: `make fotos && modelos/fotos seu.glb foto.png tudo`. Depois de mudar o tanuki, compile de novo: o modelo vai dentro do programa.

## Arquivos

- `tanuki.c`: versão para o MangoWM
- `desktop/`: versão para KDE, GNOME e ambientes em X11, com a extensão do GNOME
- `personagem.h`: pasta de personagens e troca no Linux
- `aur/`: pacote para Arch Linux
- `mice.h`: leitura dos botões e da rolagem no Linux
- `windows/`: versão Windows
- `pet.h`: comportamento, igual em todas as versões
- `pose.h`: esqueleto e poses
- `pessoa.h`: o mesmo, para quem anda em pé
- `pinguim.h`, `ave.h`: o mesmo, para pinguins e aves
- `calopsita.h`: os trejeitos da calopsita, por cima da ave
- `modelos/`: o tanuki, em arquivo do Blender e `.glb`, e os scripts
- `personagens/`: os outros personagens, e como mandar o seu
- `modelo.h`: lê o `.glb`, liga os ossos à pose e desenha
- `efeitos.frag`: contorno, sombra, ponto, estrelas e carregando
- `gpu.h`: junta tudo na placa de vídeo
- `wlr-layer-shell-unstable-v1.xml`: protocolo do Wayland, de terceiros (licença no próprio arquivo)

Inspirado no [Cat cursor](https://cat-cursor-xi.vercel.app) e no clássico oneko.

## Licença

Copyright (C) 2026 Tanuki-niko. Software livre sob a [GNU GPL, versão 3 ou posterior](LICENSE): use,
modifique e compartilhe. Quem distribuir, com ou sem mudanças, precisa manter os créditos e oferecer o
código-fonte na mesma licença. Não há garantia.

Duas partes têm licença própria: a extensão do GNOME, em `desktop/gnome/`, é
[GPL-2.0-or-later](desktop/gnome/LICENSE), como o próprio GNOME Shell, e o
`wlr-layer-shell-unstable-v1.xml` é um protocolo de terceiros, com a licença no próprio arquivo.
