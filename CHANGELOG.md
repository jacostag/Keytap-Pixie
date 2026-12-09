# Changelog

## [v1.1.2] - 2026-12-09
- **Free Screen Repositioning**: The floating widget can now be dragged and repositioned smoothly anywhere on the screen on KDE Plasma 6 Wayland (`LayerShellQt`), with full screen-edge clamping and persistent drop position.
- **Hideable Keytaps & Status**: Added toggles in **Companion → Settings** and the **System Tray menu** to show or hide the keytap counter and status label independently (both ON by default).

## [v1.1.1] - 2026-12-09
- Upgraded GitHub Actions workflow to Node 24-native actions and native `gh release` CLI (zero warnings/errors).
- Replaced rolling `latest` tag with a single clean versioned `Latest` release.
- Added real Qt6 pixel-art widget screenshots to `assets/screenshots/` and `README.md`.

## [v1.1.0] - 2026-12-09
- Paired wall clocks, room walls, and floors in Special Theme Packs (Superheroes, Fantasy Realm, Halloween Horrors).
- Updated Randomize to always pick visible unlocked walls and floors.
- Added 8 new pixel-art customization items and precompiled `-bin` packages (`keytap-bin` & binary `.tar.gz`).

## [v1.0.0] - 2026-12-09
- Initial native KDE Plasma 6 / Qt6 / Wayland release with multi-distro packaging (Arch, Fedora, Debian Trixie, Ubuntu 25.04, universal `.tar.gz`).
