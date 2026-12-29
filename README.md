<p align="center">
  <img src="assets/icons/org.kde.keytap.svg" alt="Keytap App Icon" width="128" height="128" />
</p>

<h1 align="center">Keytap — KDE Plasma 6 Typing Companion</h1>

<p align="center">
  Lightweight, privacy-first gamified keystroke companion for <strong>Linux Wayland</strong> and <strong>KDE Plasma 6</strong> built with <strong>Qt6</strong>, <strong>Kirigami 6</strong>, <strong>LayerShellQt</strong>, and <strong>libevdev</strong>.
</p>

<p align="center">
  <a href="https://github.com/jacostag/Keytap-Pixie/actions/workflows/ci.yml"><img src="https://github.com/jacostag/Keytap-Pixie/actions/workflows/ci.yml/badge.svg" alt="CI Automated Tests" /></a>
  <a href="https://github.com/jacostag/Keytap-Pixie/releases/latest"><img src="https://img.shields.io/github/v/release/jacostag/Keytap-Pixie" alt="Latest Release" /></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/jacostag/Keytap-Pixie" alt="License" /></a>
</p>

## Live Preview

<p align="center">
  <img src="assets/screenshots/demo-loop.gif" alt="Keytap Live Overdrive, Matrix Digital Rain & Roaming Pixel Parrot" width="360" />
</p>

## Screenshots

> Screenshots automatically match your GitHub **Dark** or **Light** theme.

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/showcase.png" />
    <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/showcase-light.png" />
    <img alt="Keytap Floating Widget Showcase" src="assets/screenshots/showcase.png" width="760" />
  </picture>
</p>

<table>
  <tr>
    <th align="center">Cozy Workspace</th>
    <th align="center">High Seas Pirate</th>
    <th align="center">Space Station</th>
    <th align="center">Retro 80s Synthwave</th>
  </tr>
  <tr>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/widget-default.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/widget-default-light.png" />
        <img alt="Cozy Workspace" src="assets/screenshots/widget-default.png" />
      </picture>
    </td>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/widget-pirate.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/widget-pirate-light.png" />
        <img alt="High Seas Pirate Pack" src="assets/screenshots/widget-pirate.png" />
      </picture>
    </td>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/widget-space.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/widget-space-light.png" />
        <img alt="Space Station Pack" src="assets/screenshots/widget-space.png" />
      </picture>
    </td>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/widget-synthwave.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/widget-synthwave-light.png" />
        <img alt="Retro 80s Synthwave Pack" src="assets/screenshots/widget-synthwave.png" />
      </picture>
    </td>
  </tr>
</table>

<table align="center">
  <tr>
    <th align="center">Superheroes</th>
    <th align="center">Fantasy Realm</th>
    <th align="center">Halloween Horrors</th>
  </tr>
  <tr>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/widget-superheroes.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/widget-superheroes-light.png" />
        <img alt="Superheroes Pack" src="assets/screenshots/widget-superheroes.png" />
      </picture>
    </td>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/widget-fantasy.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/widget-fantasy-light.png" />
        <img alt="Fantasy Realm Pack" src="assets/screenshots/widget-fantasy.png" />
      </picture>
    </td>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/widget-halloween.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/widget-halloween-light.png" />
        <img alt="Halloween Horrors Pack" src="assets/screenshots/widget-halloween.png" />
      </picture>
    </td>
  </tr>
</table>

<table>
  <tr>
    <th align="center">Theme Packs &amp; Presets</th>
    <th align="center">Statistics &amp; Activity Heatmap</th>
    <th align="center">Settings &amp; Updates</th>
  </tr>
  <tr>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/companion-packs.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/companion-packs-light.png" />
        <img alt="Companion Theme Packs & Presets" src="assets/screenshots/companion-packs.png" />
      </picture>
    </td>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/companion-stats.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/companion-stats-light.png" />
        <img alt="Companion Statistics & Activity Heatmap" src="assets/screenshots/companion-stats.png" />
      </picture>
    </td>
    <td align="center">
      <picture>
        <source media="(prefers-color-scheme: dark)" srcset="assets/screenshots/companion-settings.png" />
        <source media="(prefers-color-scheme: light)" srcset="assets/screenshots/companion-settings-light.png" />
        <img alt="Companion Settings & Updates" src="assets/screenshots/companion-settings.png" />
      </picture>
    </td>
  </tr>
</table>

## Architecture

- **Single-Process Resident Overlay (No Systemd Daemon)**: `keytap-ui` reads kernel `EV_KEY` press pulses directly in-process via `libevdev`, automatically attaches newly connected USB/Bluetooth keyboards with `/dev/input` hot-plug watching, and guards against duplicate launches via session D-Bus (`org.kde.keytap.UI`).
- **Low-Memory Renderer Split**: The resident floating widget uses Qt Quick's Software renderer (`QSGRendererInterface::Software`) with zero Mesa/GPU driver overhead and renders on-demand single-row (`1056×192`) procedural sprite strips (`image://keytap/row/<0..7>`).
- **On-Demand Companion Subprocess**: Opening **Companion / Settings** spawns `keytap-ui --companion` as a separate GPU-accelerated Kirigami 6 process with a left sidebar (*Customize*, *Feats*, *Statistics*, *Settings*) and live session D-Bus sync to the overlay; closing the window immediately returns 100% of its memory to the OS.
- **Native KDE Plasma 6 Integration**: `LayerShellQt` floating surface with multi-monitor & click-through support, `KStatusNotifierItem` tray icon with live Light/Dark and enabled/disabled states, `KGlobalAccel` shortcuts, fullscreen/game auto-hide via `org.freedesktop.PowerManagement.Inhibit`, CLI/D-Bus controls (`--show`, `--hide`, `--toggle`, `--dnd`, `--pomodoro`, `--quit`), and 3 optional Plasma 6 panel widgets (**Keytap Desk Worker**, **Keytap Strikes**, and **Keytap Character**) speaking over `org.kde.keytap.UI`.

## Privacy Guarantee

`keytap-ui` reads kernel `EV_KEY` press events (`value == 1`) in-process via `libevdev` and **immediately discards `ev.code`**. No characters, keycodes, or window titles are ever stored, logged, or transmitted. There is zero background network traffic — **Check for Updates** in Settings runs strictly on demand when you click **Check Now**.

## Features

- **Procedural 88×64 Pixel-Art Renderer**: Dynamic `SpriteSheetProvider` with 1× and 2× crisp widget scaling, click-through lock mode, opacity control, and floating frameless mode.
- **Rich Customization**: 18 characters, signature & seasonal holiday outfits (including Lunar New Year Silk Tunic), 12 color swatches, 17 desktop finishes (Short / Normal / Long), 8 monitors (Black, Silver, White, Retro CRT, Curved Ultrawide, Holographic Glass, Brass Nautical, Orbital HUD), 10 live screen animations (including Matrix Digital Rain), 21 state-reactive mascots (desktop cats, desk fish in globe, dangling web spider, snake, rat, and more — clickable to pet!), 8 wall clocks (with real-time analog hands), 14 walls, 14 floors, 18 side backgrounds (including Live Day/Night, Rainy Mountain window, and **3D Printer Workbench**), and 28 everyday & holiday desk accessories (including **Desk Inkjet Printer**).
- **Theme Packs, Interactive Props & Desktop Controls**: One-click Superheroes, Fantasy Realm, Halloween Horrors, High Seas Pirate, **Space Station**, and **Retro 80s Synthwave** bundles, **Mascot Roaming**, smart accessory placement (auto-replaces overlapping desk props unless a smaller item fits cleanly), pixel-accurate interactive desk props with a subtle yellow star hover indicator (coffee steam burst, architect lamp beam toggle, window weather cycling, and random monitor screen switching), a centered fade-in hover pill (*Pomodoro*, *DND*, *Settings*), a Kirigami-aligned right-click menu with KDE accent color border positioned above the widget, tray left-click show/hide toggle with live enabled/disabled icon state, customizable counter/status label colors, multi-monitor & corner snap, fullscreen/game auto-hide, configurable KDE global shortcuts, 3 live Plasma 6 panel widgets (**Keytap Desk Worker**, **Keytap Strikes**, **Keytap Character**), custom saved presets, and optional **Randomize Look Each Day**.
- **Inactivity States & Focus**: 2 min Looking Around → 5 min Standing & Stretching → 10 min Snoozing → Back-to-Work transition, plus a built-in 25/5 Pomodoro focus timer.
- **Statistics, Feats & Updates**: Automatic daily counter reset, Hourly / Daily / Weekly / Monthly / Yearly counts & XP scores, 20-week activity heatmap, CSV/JSON export, 10 unlockable feats with Plasma desktop notifications, grouped *Settings* sections, and on-demand **Check for Updates**.

## Installation

### Download Precompiled Releases (No Build Required)

Ready-to-install precompiled Linux packages are published automatically on the **[Keytap-Pixie Latest Release](https://github.com/jacostag/Keytap-Pixie/releases/latest)** page:

- **Precompiled Binary Bundle**: `keytap-1.6.0-linux-x86_64-bin.tar.gz`
- **Universal Tarball**: `keytap-1.6.0-linux-x86_64.tar.gz`
- **Arch Linux (`keytap` & `keytap-bin`)**: `keytap-1.6.0-1-x86_64.pkg.tar.zst` / `keytap-bin-1.6.0-1-x86_64.pkg.tar.zst`
- **Fedora**: `keytap-1.6.0-1.*.x86_64.rpm`
- **Debian Trixie**: `keytap-1.6.0-debian-trixie-amd64.deb`
- **Ubuntu 25.04**: `keytap-1.6.0-ubuntu-25.04-amd64.deb`

Visit the **[Releases](https://github.com/jacostag/Keytap-Pixie/releases/latest)** tab of the `Keytap-Pixie` repository to download the package for your distribution. Verify any downloaded file with:

```bash
sha256sum -c SHA256SUMS.txt --ignore-missing
```

### KDE Plasma 6 Panel Widgets

| Widget | ID | Shows |
|---|---|---|
| **Keytap Desk Worker** | `org.kde.keytap.applet` | Animated worker + keystroke count + popup controls |
| **Keytap Strikes** | `org.kde.keytap.strikes` | Today's keystroke count only |
| **Keytap Character** | `org.kde.keytap.character` | Animated worker & keyboard sprite only |

### Precompiled Binary Bundle / Universal Tarball (`.tar.gz`)

```bash
tar -xzf keytap-1.6.0-linux-x86_64-bin.tar.gz
cd keytap-1.6.0-linux-x86_64-bin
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
sudo pacman -U keytap-bin-1.6.0-1-x86_64.pkg.tar.zst
```

Or package locally without compiling using `packaging/arch-bin/PKGBUILD` (or build from source via `packaging/arch/PKGBUILD`):

```bash
cd packaging/arch-bin
makepkg -si
```

### Fedora (`.rpm`)

Install the prebuilt RPM from GitHub Releases:

```bash
sudo dnf install ./keytap-1.6.0-*.x86_64.rpm
```

### Debian / Ubuntu (`.deb`)

Install the prebuilt `.deb` package for your release from GitHub Releases:

```bash
# Debian Trixie
sudo apt install ./keytap-1.6.0-debian-trixie-amd64.deb

# Ubuntu 25.04
sudo apt install ./keytap-1.6.0-ubuntu-25.04-amd64.deb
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

Enable **Start on Plasma Login** inside **Companion → Settings** to launch Keytap automatically on login (newly plugged-in USB/Bluetooth keyboards attach automatically via `/dev/input` hot-plug watching).

Left-click the **Keytap** system tray icon to show or hide the floating widget; double-click the widget (or right-click the tray icon → **Open Companion / Settings**) to customize your desk and view statistics.

## License

Licensed under the **GNU General Public License v3.0 or later (`GPL-3.0-or-later`)**. See [LICENSE](LICENSE) for full details.

## Credits

Built with the help of **AI Google Gemini**.
