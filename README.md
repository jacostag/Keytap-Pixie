# Keytap — KDE Plasma 6 Typing Companion

Lightweight, privacy-first gamified keystroke companion for **Linux Wayland** and **KDE Plasma 6** built with **Qt6**, **Kirigami 6**, **LayerShellQt**, and **libevdev**.

## Privacy Guarantee
`keytap-daemon` reads kernel `EV_KEY` press events (`value == 1`) and **immediately discards `ev.code`**. No characters, keycodes, or window titles are ever stored, logged, or sent over D-Bus.

## Features
- **Procedural 88×64 Pixel-Art Renderer**: Dynamic `SpriteSheetProvider` with 1× and 2× crisp widget scaling, click-through lock mode, opacity control, and floating frameless mode.
- **Rich Customization**: 16 characters, signature character outfits + seasonal holiday outfits, 12 color swatches, 13 desktop finishes (Short / Normal / Long), 5 monitors (Black, Silver, White, Retro CRT, Curved Ultrawide), 8 live screen animations (including Matrix Digital Rain), 14 floor mascots (clickable to pet!), 5 wall clocks, 10 walls, 10 floors, 14 side backgrounds (including Live Day/Night + Rain/Snow window), and 22 everyday & holiday desk accessories.
- **Special Packs & Saved Presets**: One-click Superheroes, Fantasy Realm, and Halloween Horrors bundles, plus save/load/delete your own custom setups and optional **Randomize Look Each Day**.
- **Inactivity States & Focus**: 2 min Looking Around → 5 min Standing & Stretching → 10 min Snoozing → Back-to-Work transition, plus a built-in 25/5 Pomodoro focus timer.
- **Statistics & Achievements**: Automatic daily counter reset, Hourly / Daily / Weekly / Monthly / Yearly counts & XP scores, 20-week activity heatmap, CSV/JSON export, and 10 unlockable achievements with Plasma desktop notifications.

## Build & Install

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local
cmake --build build -j$(nproc)
sudo cmake --install build
```

## Enable Background Counter on Wayland

```bash
# Grant read-only keyboard pulse access (re-login required once)
sudo usermod -aG input "$USER"

# Enable and start the lightweight systemd user daemon (with 5s boot delay)
systemctl --user daemon-reload
systemctl --user reenable /usr/local/lib/systemd/user/keytap-daemon.service
systemctl --user restart keytap-daemon

# Launch the floating widget + Plasma tray icon
keytap-ui &
```

Double-click the floating widget (or right-click the **Keytap** system tray icon → **Open Companion / Settings**) to customize your desk and view statistics.
