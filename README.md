<p align="center">
  <img src="assets/icons/org.kde.keytap.svg" alt="Keytap App Icon" width="96" height="96" />
</p>

<h1 align="center">Keytap — KDE Plasma 6 Typing Companion</h1>

Lightweight, privacy-first gamified keystroke companion for **Linux Wayland** and **KDE Plasma 6** built with **Qt6**, **Kirigami 6**, **LayerShellQt**, and **libevdev**.

## Live Preview

<p align="center">
  <img src="assets/screenshots/demo-loop.gif" alt="Keytap-Pixie Live Overdrive, Matrix Digital Rain & Roaming Pixel Parrot" width="360" />
</p>

## Screenshots

### Dark Mode (KDE Breeze Dark)

<p align="center">
  <img src="assets/screenshots/showcase.png" alt="Keytap-Pixie Dark Mode Floating Widget Showcase" width="760" />
</p>

| Cozy Workspace | High Seas Pirate | Space Station | Retro 80s Synthwave | Superheroes | Fantasy Realm |
| :---: | :---: | :---: | :---: | :---: | :---: |
| ![Cozy Workspace Dark](assets/screenshots/widget-default.png) | ![High Seas Pirate Pack Dark](assets/screenshots/widget-pirate.png) | ![Space Station Pack](assets/screenshots/widget-space.png) | ![Retro 80s Synthwave Pack](assets/screenshots/widget-synthwave.png) | ![Superheroes Pack Dark](assets/screenshots/widget-superheroes.png) | ![Fantasy Realm Pack Dark](assets/screenshots/widget-fantasy.png) |

| Theme Packs & Presets (Dark) | Statistics & Activity Heatmap (Dark) | Settings & Label Colors (Dark) |
| :---: | :---: | :---: |
| ![Companion Packs Dark](assets/screenshots/companion-packs.png) | ![Companion Statistics Dark](assets/screenshots/companion-stats.png) | ![Companion Settings Dark](assets/screenshots/companion-settings.png) |

### Light Mode (KDE Breeze Light)

<p align="center">
  <img src="assets/screenshots/showcase-light.png" alt="Keytap-Pixie Light Mode Floating Widget Showcase" width="760" />
</p>

| Cozy Workspace | High Seas Pirate Pack | Superheroes Pack | Fantasy Realm Pack | Halloween Horrors Pack |
| :---: | :---: | :---: | :---: | :---: |
| ![Cozy Workspace Light](assets/screenshots/widget-default-light.png) | ![High Seas Pirate Pack Light](assets/screenshots/widget-pirate-light.png) | ![Superheroes Pack Light](assets/screenshots/widget-superheroes-light.png) | ![Fantasy Realm Pack Light](assets/screenshots/widget-fantasy-light.png) | ![Halloween Horrors Pack Light](assets/screenshots/widget-halloween-light.png) |

| Theme Packs & Presets (Light) | Statistics & Activity Heatmap (Light) | Settings & Label Colors (Light) |
| :---: | :---: | :---: |
| ![Companion Packs Light](assets/screenshots/companion-packs-light.png) | ![Companion Statistics Light](assets/screenshots/companion-stats-light.png) | ![Companion Settings Light](assets/screenshots/companion-settings-light.png) |

## Privacy Guarantee
`keytap-ui` reads kernel `EV_KEY` press events (`value == 1`) in-process via `libevdev` and **immediately discards `ev.code`**. No characters, keycodes, or window titles are ever stored, logged, or transmitted.

## Features
- **Procedural 88×64 Pixel-Art Renderer**: Dynamic `SpriteSheetProvider` with 1× and 2× crisp widget scaling, click-through lock mode, opacity control, and floating frameless mode.
- **Rich Customization**: 18 characters, signature character outfits + seasonal holiday outfits (including Lunar New Year Silk Tunic), 12 color swatches, 17 desktop finishes (Short / Normal / Long), 8 monitors (Black, Silver, White, Retro CRT, Curved Ultrawide, Holographic Glass, Brass Nautical, Orbital HUD), 10 live screen animations (including Matrix Digital Rain), 21 state-reactive mascots (desktop cats, desk fishbowl, dangling web spider, snake, rat, and more — clickable to pet!), 8 wall clocks (with approximate real-time analog hands), 14 walls, 14 floors, 18 side backgrounds (including Live Day/Night, Rainy Mountain window, and **3D Printer Workbench**), and 28 everyday & holiday desk accessories (including **Desk Inkjet Printer**).
- **Special Packs & Saved Presets**: One-click Superheroes, Fantasy Realm, Halloween Horrors, High Seas Pirate, **Space Station**, and **Retro 80s Synthwave** bundles (with matching room walls, floors, and wall clocks), plus **Mascot Roaming**, pixel-accurate interactive clickable desk props, customizable counter/status label colors, multi-monitor & corner snap, fullscreen/game auto-hide, configurable KDE global shortcuts (show/hide widget & start/pause Pomodoro), live Plasma 6 Panel Plasmoid, save/load/delete custom presets, and optional **Randomize Look Each Day**.
- **Inactivity States & Focus**: 2 min Looking Around → 5 min Standing & Stretching → 10 min Snoozing → Back-to-Work transition, plus a built-in 25/5 Pomodoro focus timer.
- **Statistics & Achievements**: Automatic daily counter reset, Hourly / Daily / Weekly / Monthly / Yearly counts & XP scores, 20-week activity heatmap, CSV/JSON export, and 10 unlockable achievements with Plasma desktop notifications.

## Installation

### Download Precompiled Releases (No Build Required)

Ready-to-install precompiled Linux packages are published automatically on the **[Keytap-Pixie Latest Release](https://github.com/jacostag/Keytap-Pixie/releases/latest)** page:

- **Precompiled Binary Bundle**: `keytap-1.3.2-linux-x86_64-bin.tar.gz`
- **Universal Tarball**: `keytap-1.3.2-linux-x86_64.tar.gz`
- **Arch Linux (`keytap` & `keytap-bin`)**: `keytap-1.3.2-1-x86_64.pkg.tar.zst` / `keytap-bin-1.3.2-1-x86_64.pkg.tar.zst`
- **Fedora**: `keytap-1.3.2-1.*.x86_64.rpm`
- **Debian Trixie**: `keytap-1.3.2-debian-trixie-amd64.deb`
- **Ubuntu 25.04**: `keytap-1.3.2-ubuntu-25.04-amd64.deb`

Visit the **[Releases](https://github.com/jacostag/Keytap-Pixie/releases/latest)** tab of the `Keytap-Pixie` repository to download the package for your distribution.

### Precompiled Binary Bundle / Universal Tarball (`.tar.gz`)

```bash
tar -xzf keytap-1.3.2-linux-x86_64-bin.tar.gz
cd keytap-1.3.2-linux-x86_64-bin
sudo ./install.sh
```

To install to a custom prefix (default is `/usr/local`), pass `PREFIX`:

```bash
PREFIX="$HOME/.local" ./install.sh
```

To uninstall later, run `sudo ./uninstall.sh` from the extracted directory.

### Arch Linux (`.pkg.tar.zst` / `PKGBUILD` / `keytap-bin`)

Install the prebuilt package from GitHub Releases (no compilation needed):

```bash
sudo pacman -U keytap-bin-1.3.2-1-x86_64.pkg.tar.zst
```

Or package locally without compiling using `packaging/arch-bin/PKGBUILD` (or build from source via `packaging/arch/PKGBUILD`):

```bash
cd packaging/arch-bin
makepkg -si
```

### Fedora (`.rpm`)

Install the prebuilt RPM from GitHub Releases:

```bash
sudo dnf install ./keytap-1.3.2-*.x86_64.rpm
```

### Debian / Ubuntu (`.deb`)

Install the prebuilt `.deb` package for your release from GitHub Releases:

```bash
# Debian Trixie
sudo apt install ./keytap-1.3.2-debian-trixie-amd64.deb

# Ubuntu 25.04
sudo apt install ./keytap-1.3.2-ubuntu-25.04-amd64.deb
```

## Build from Source

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build -j$(nproc)
sudo cmake --install build
```

## Getting Started on Wayland

```bash
# 1. Grant read-only keyboard pulse access (re-login required once)
sudo usermod -aG input "$USER"

# 2. Launch Keytap (single process — no systemd service needed!)
keytap-ui &
```

Enable **Start on Plasma Login** inside **Companion → Settings** to launch Keytap automatically on login (and newly plugged-in USB/Bluetooth keyboards attach automatically via `/dev/input` hot-plug watching).

Double-click the floating widget (or right-click the **Keytap** system tray icon → **Open Companion / Settings**) to customize your desk and view statistics.

## License

Licensed under the **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)**. See [LICENSE](LICENSE) for full details.

## Credits

Built with the help of **AI Google Gemini**.
