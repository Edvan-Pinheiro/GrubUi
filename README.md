<p align="center">
  <img src="./docs/assets/banner_hero_1600x900.png" alt="GrubUi Banner Oficial" width="100%" />
</p>

<p align="center">
  <img src="./docs/assets/icone_512.png" alt="Icone GrubUi" width="96" />
</p>

# GrubUi (Boots Multiboot Edition)

<p align="left">
  <img src="https://img.shields.io/badge/Linguagem-C%20%7C%20Python%20%7C%20PowerShell-00B4D8?style=flat-square" alt="Linguagem C, Python e PowerShell" />
  <img src="https://img.shields.io/badge/Licenca-GPL--3.0-0D1117?style=flat-square" alt="Licenca GPL-3.0" />
  <img src="https://img.shields.io/badge/Boot-UEFI%20e%20Legacy-00B4D8?style=flat-square" alt="Boot UEFI e Legacy" />
  <a href="https://edvan.org/projetos/grubui/" target="_blank" rel="noopener noreferrer"><img src="https://img.shields.io/badge/Projeto-edvan.org-0D1117?style=flat-square" alt="Pagina no edvan.org" /></a>
</p>

Motor grafico de bootloader open-source escrito em **C puro** sobre **GRUB 2.04** e **Ventoy 1.1.19**, entregue com o tema **GrubUi Boots** em interface UEFI fullscreen (`1920x1080`) dark obsidian (`#050A14`) e azul ciano (`#38BDF8`) para pendrives multiboot e sistemas multiplos.

Em vez de apagar a tela e piscar preto a cada tecla pressionada, o motor mantem o papel de parede em cache estatico na RAM, atualiza somente as regioes alteradas (`dirty-rect`), renderiza um personagem **StickMan** procedural a 60 FPS no topo (com cachecol e sabre ciano) e combina um cartao HUD nativo de `248x216` (icone de `128x128`) com um painel direito cortado em diagonal exibindo o papel de parede especifico do sistema selecionado.

---

## Como Funciona por Dentro

- **Renderizacao Zero-Flicker (`src/view.c`):** decodifica `background.png` uma unica vez em `s_cached_bg_bitmap`, suprime `grub_cls()` na navegacao de menus e redesenha apenas os retangulos sujos.
- **Cartao HUD e Painel Diagonal ja no Frame Inicial:** `grubui_resolve_component_bounds()` calcula a geometria percentual antes do primeiro `canvas_paint`, exibindo imediatamente o cartao `248x216` (`128x128` via Porter-Duff `src-over`) e o corte diagonal com borda ciano anti-aliased de 3 px desde a abertura do menu.
- **Cache LRU de 32 Slots e Debounce de 100 ms (`src/grubui_config.h`, `src/view.c`):** armazena ate 32 papeis de parede diagonais em RAM, aplica debounce `s_bg_pending` durante rolagem rapida e utiliza caminho direto de copia quando linha e vinheta estao zeradas.
- **Animacao Procedural em Ponto Fixo (`src/grubui_stickman.h`):** renderiza o StickMan (`256x96`, RGBA8888, 96 KiB em RAM) em aritmetica Q16.16 a 60 FPS com ciclo continuo de 12 segundos (caminhada, golpes de sabre, carga e disparo de feixe ciano), sem quadros PNG externos.
- **Configuracao em Tempo de Execucao (`theme/grubui_boots/grubui.conf`):** ajusta titulo, cor do cartao de preview, cor da linha diagonal, velocidade e paleta do StickMan sem recompilar o binario EFI (as texturas 9-slice dos menus e rodape seguem `theme.txt` e o pacote do instalador).
- **Acervo Completo Validado (`theme/` e `src/ventoy_cmd.c`):** 273 icones em `icons/`, 273 icones HD em `icons_big/`, 109 papeis de parede e 95 classes no `ventoy.json`, com classes de modo de boot (`vtoy_normal`, `vtoy_wimboot`, `vtoy_grub2`, `vtoy_memdisk`, `checksum_sha256`, `vtoyret`) alinhadas e suporte plug-and-drop para arquivos `.iso`, `.wim`, `.img` e `.vhd`.

---

## Capturas Reais (QEMU UEFI 1920x1080)

| Menu Principal e Windows 11 Diagonal | Submenu de Categorias (`OS Images`) |
| :---: | :---: |
| ![GrubUi QEMU UEFI Menu Principal](./docs/assets/prints/01_menu_principal.png) | ![GrubUi QEMU UEFI Submenu de Categorias](./docs/assets/prints/02_submenu_categorias.png) |

| Modos de Boot Secundarios e Icones Individuais | Ferramentas e Configuracoes Ventoy (`F5: Tools`) |
| :---: | :---: |
| ![GrubUi QEMU UEFI Modos de Boot](./docs/assets/prints/03_modo_boot_icones.png) | ![GrubUi QEMU UEFI F5 Tools](./docs/assets/prints/04_tools_configuracoes.png) |

---

## Stack Tecnica

| Camada | Tecnologias e Arquivos |
| :--- | :--- |
| **Motor de Bootloader** | C puro, GRUB 2.04 `gfxmenu`, Ventoy 1.1.19 (`src/`, `patches/grubui-boots-ventoy-1.1.19.patch` cobrindo 13 arquivos) |
| **Instalador Linux** | Python 3, GTK3 (`installers/linux/installer_gui.py` com leitura JSON via `lsblk -J` e fallback de tema do repositorio), Bash CLI e GUI |
| **Instalador Windows** | PowerShell, WPF e Batch (`installers/windows/Install-GrubUi-Boots-GUI.ps1`, `Install-GrubUi-Boots.bat`) |
| **Pipeline de Assets e Build** | Python Pillow (`scripts/build-hd-icons.py`, `scripts/generate-wallpaper.py`), `scripts/build-grub-efi.sh`, `scripts/test-qemu-uefi.sh` |

---

## Como Instalar ou Compilar

### 1. Instalacao Portatil em Pendrive

Clone o repositorio ou utilize um pacote de release contendo os binarios Ventoy e a imagem EFI compilada:

```bash
git clone https://github.com/Edvan-Pinheiro/GrubUi.git
cd GrubUi
```

- **Linux (GTK3 GUI ou CLI):**

```bash
./installers/linux/Install-GrubUi-Boots-GUI.sh
# ou modo terminal:
sudo ./installers/linux/instalar_grubui_boots_cli_linux.sh
```

- **Windows 10 / 11 (WPF GUI ou CLI):** execute `installers/windows/Install-GrubUi-Boots.bat` (com elevacao UAC automatica).

### 2. Compilacao do Binario `grubx64_real.efi` a partir do Codigo-Fonte

```bash
./scripts/build-grub-efi.sh /caminho/para/ventoy_src/GRUB2
```

Para testar uma imagem ou pendrive em QEMU UEFI em modo somente leitura:

```bash
./scripts/test-qemu-uefi.sh /dev/sdX
```

Consulte [docs/INSTALL_GUIDE.md](./docs/INSTALL_GUIDE.md), [docs/ARCHITECTURE.md](./docs/ARCHITECTURE.md) e [docs/CUSTOMIZATION.md](./docs/CUSTOMIZATION.md) para detalhes de build, Secure Boot (MOK) e personalizacao.

---

## Links Oficiais

- **Pagina do Projeto:** [https://edvan.org/projetos/grubui/](https://edvan.org/projetos/grubui/)
- **Portfolio Oficial:** [https://edvan.org](https://edvan.org)
- **GitLab Oficial:** [https://gitlab.com/edvan.org](https://gitlab.com/edvan.org)
- **GitHub:** [https://github.com/Edvan-Pinheiro/GrubUi](https://github.com/Edvan-Pinheiro/GrubUi)

---

## Licenca

Baseado no [GNU GRUB 2.04](https://www.gnu.org/software/grub/) e [Ventoy 1.1.19](https://www.ventoy.net/), distribuido sob a licenca **GNU General Public License v3.0** ([LICENSE](./LICENSE)).

Desenvolvido por **[Edvan Pinheiro](https://edvan.org)** | [oi.edvan.org](https://oi.edvan.org) | [contato@edvan.org](mailto:contato@edvan.org)
