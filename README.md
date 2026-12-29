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

Motor grafico de bootloader open-source escrito em **C puro** sobre **GRUB 2.04** e **Ventoy 1.1.19**, entregue com a edicao pronta **GrubUi Boots** para pendrives multiboot e computadores com multiplos sistemas operacionais.

Em vez de limpar a tela e piscar preto a cada tecla pressionada, o motor mantem o papel de parede em cache estatico na RAM, atualiza apenas as regioes alteradas (`dirty-rect`) e desenha em C um cartao HUD translucido com icone de 128x128 e painel diagonal dinamico para identificar cada sistema instantaneamente.

---

## Como Funciona por Dentro

- **Renderizacao Zero-Flicker (`src/view.c`):** decodifica `background.png` uma unica vez em `s_cached_bg_bitmap`, suprime `grub_cls()` (`black_frames = 0`) e redesenha somente retangulos sujos.
- **Cartao HUD Nativo em C (`248x216`):** desenha bordas arredondadas, transparencia configuravel e icone centralizado de `128x128` via composicao Porter-Duff `src-over`.
- **Papeis de Parede Diagonais Dinamicos:** recorte inteiro puro em `view.c` com linha diagonal anti-aliased de 3 px e cache LRU em RAM para `wallpapers/<class>.jpg` (`864x1080` JPEG baseline).
- **Configuracao em Tempo de Execucao (`src/grubui_config.h`):** leitura direta de `grubui.conf` no boot para ajustar cores, transparencia, raio de borda e velocidade da animacao sem recompilar o binario EFI.
- **Animacao Procedural em Ponto Fixo (`src/grubui_stickman.h`):** motor em aritmetica Q16.16 sem ponto flutuante e sem quadros PNG externos, ocupando 96 KiB de RAM a 60 FPS.
- **Suporte Plug-and-Drop:** aceita arquivos `.iso`, `.wim`, `.img` e `.vhd` na raiz ou em subpastas do pendrive Ventoy, com mais de 35 perfis visuais prontos para Linux, Windows e ferramentas de diagnostico.

---

## Capturas Reais (QEMU UEFI 1920x1080)

| Tema Padrao Ciano Firmware (Ubuntu 26.04) | Tema Customizado Carmesim (Linux Mint 27) |
| :---: | :---: |
| ![GrubUi QEMU UEFI Tema Padrao](./docs/assets/prints/desktop_1.png) | ![GrubUi QEMU UEFI Tema Customizado](./docs/assets/prints/desktop_2.png) |

| Navegacao por Pastas e Cartao HUD (`OS Images`) |
| :---: |
| ![GrubUi QEMU UEFI Navegacao de Pastas](./docs/assets/prints/desktop_3.png) |

---

## Stack Tecnica

| Camada | Tecnologias e Arquivos |
| :--- | :--- |
| **Motor de Bootloader** | C puro, GRUB 2.04 `gfxmenu`, Ventoy 1.1.19 (`src/`, `patches/grubui-boots-ventoy-1.1.19.patch`) |
| **Instalador Linux** | Python 3, GTK3 (`installers/linux/installer_gui.py`), scripts Bash CLI e GUI |
| **Instalador Windows** | PowerShell, WPF e Batch (`installers/windows/Install-GrubUi-Boots-GUI.ps1`) |
| **Pipeline de Assets e Build** | Python Pillow (`scripts/build-hd-icons.py`, `scripts/generate-wallpaper.py`), `scripts/build-grub-efi.sh`, `scripts/test-qemu-uefi.sh` |

---

## Como Instalar ou Compilar

### 1. Instalacao Portatil em Pendrive

Clone o repositorio ou baixe o pacote da Release `v1.0.0`:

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

Consulte [docs/INSTALL_GUIDE.md](./docs/INSTALL_GUIDE.md), [docs/ARCHITECTURE.md](./docs/ARCHITECTURE.md) e [docs/CUSTOMIZATION.md](./docs/CUSTOMIZATION.md) para detalhes completos de build, Secure Boot (MOK) e personalizacao.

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
