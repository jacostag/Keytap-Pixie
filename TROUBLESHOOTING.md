# Troubleshooting

Common issues and quick fixes for **Keytap** on KDE Plasma 6 / Wayland.

## Keystrokes aren't being counted

`keytap-ui` reads press pulses from `/dev/input/event*` via `libevdev`, which requires membership in the `input` group:

```bash
groups "$USER"                  # check if 'input' is listed
sudo usermod -aG input "$USER" # add your user if missing
```

Log out and back in for the group change to take effect. Newly plugged-in USB or Bluetooth keyboards attach automatically once you are in the `input` group.

## The UI looks outdated after building from source

If you have both a distro package (for example `/usr/bin/keytap-ui`) and a local build (`./build/bin/keytap-ui`), launching `keytap-ui` runs the system package first:

```bash
which keytap-ui
./build/bin/keytap-ui --companion
```

Upgrade your installed package or run `sudo cmake --install build` to replace the older binary.

## Floating widget is missing or stuck in click-through mode

1. Try bringing it back via IPC or the tray icon:
   ```bash
   keytap-ui --show
   ```
   Or left-click the Keytap tray icon.
2. Check that the resident instance is registered on session D-Bus:
   ```bash
   qdbus6 org.kde.keytap.UI
   ```
3. If **Lock Position** (click-through) is enabled, Wayland intentionally passes mouse events through the overlay. Disable it from the **system tray menu** or **Companion → Settings**.

## Plasma panel widget doesn't update or fails to load

- Make sure `keytap-ui` is running (`qdbus6 org.kde.keytap.UI`). All 3 panel widgets (**Keytap Desk Worker**, **Keytap Strikes**, **Keytap Character**) poll it over session D-Bus.
- After installing or upgrading Keytap, reload Plasma shell so updated QML widgets are picked up:
  ```bash
  kquitapp6 plasmashell && kstart plasmashell
  ```
  (Or log out and back in.)

## Resetting stats or presets

Stop Keytap first (`keytap-ui --quit`), then back up or remove the JSON file you want to reset:

- Stats & heatmap: `~/.local/share/keytap/stats_history.json`
- Saved presets: `~/.local/share/keytap/saved_presets.json`

Keytap recreates them cleanly on next launch.
