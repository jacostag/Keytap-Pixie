# Changelog

## [v1.7.0] - 2026-12-31
- **Complete Panel Widget Packaging**: Fixed the Arch `keytap-bin` package and Linux tarball installer/uninstaller so **Keytap Strikes** and **Keytap Character** are installed and removed cleanly alongside the main panel widget. Added `DESTDIR` support to the tarball scripts.
- **Avoided Background D-Bus Hangs**: Keytap now checks whether notification and power-inhibit services are actually running before contacting them, preventing long stalls in minimal Wayland/headless sessions.
- **Faster Packaging & Builds**: Unified tarball builds into a single compile, enabled parallel builds for the Arch source package, and upgraded CI/release workflows to use pre-built builder images, `ccache`, and a release preflight gate.
- **Expanded Tests & Modular Codebase**: Added live D-Bus IPC and global shortcut tests, QML linting across the app and all panel widgets, sanitizer checks, and split the largest source and QML files into smaller modules.

## [v1.6.0] - 2026-12-28
- **Two New Plasma Panel Widgets**: Added **Keytap Strikes** (keystroke counter only) and **Keytap Character** (animated worker and keyboard only) alongside the existing panel widget.
- **Cleaner Floating Widget & Right-Click Menu**: Centered the quick-action hover icons, removed hard-to-read hover labels on those buttons, replaced interactive prop tooltips with a small yellow star, and restyled the right-click menu with small icons, left-aligned text, and your KDE accent color border above the widget.
- **Feats Rename & Cleaner Companion Layout**: Renamed *Achievements* to *Feats* and hid the leftover top separator on *Feats*, *Statistics*, and *Settings*.
- **Smarter Desk Accessory Placement**: Equipping an overlapping desk prop now replaces the older conflicting one automatically unless the smaller item covers less than half of the larger one.

## [v1.5.0] - 2026-12-27
- **Redesigned Companion Window**: Replaced the crowded 11-tab bar with a clean left sidebar (*Customize*, *Achievements*, *Statistics*, *Settings*), wrap-safe sub-pills, a sticky live preview inside *Customize*, and grouped *Settings* sections.
- **Easier Floating Widget Controls**: Added a right-click menu (*Pomodoro*, *Do Not Disturb*, *Lock Position*, *Hide*, *Open Companion*), hover hints and pointing-hand cursor on clickable desk props, and a small fade-in quick-action pill in the corner.
- **Upgraded Plasma Panel Widget**: Added *DND* and *Pomodoro* buttons, live Pomodoro timer readout, fewer background polls, and a clear *"Keytap not running"* state with a **Launch Keytap** button.
- **Smaller Release Builds & Safer Publishing**: Enabled dead-code stripping on Release builds and tightened GitHub Actions permissions, immutable release tags, and changelog checks.

## [v1.4.3] - 2026-12-23
- **Command-Line & D-Bus Controls**: Added CLI flags (`--show`, `--hide`, `--toggle`, `--dnd on|off|toggle`, `--pomodoro toggle|reset|status`, and `--quit`) and matching D-Bus controls so scripts and keybinds can control Keytap cleanly without a display server.
- **Safer Quit & Fail-Fast Behavior**: `--quit` now closes any open Companion window too, and IPC commands exit immediately with a clear error when Keytap is not running.

## [v1.4.2] - 2026-12-14
- **More Accurate Analog Wall Clocks**: All 6 analog wall clocks now point their hour and minute hands in 8 directions (including diagonals) and update every 7.5 minutes so they closely track the real time.
- **Bigger, Clearer Compact Dials**: Slightly enlarged the dials on the Wooden Cuckoo, Kit-Cat, and Ship's Wheel clocks so their hands are easy to read at a glance.

## [v1.4.1] - 2026-12-14
- **Fixed Missing App & Tray Icons**: Restored the bundled application and system tray icons so they display properly in the Plasma panel and launcher.

## [v1.4.0] - 2026-12-14
- **Simpler & Much Lighter**: Runs as a single app with no separate background service needed, using far less memory while sitting on your desktop.
- **New Mascots & Desktop Cats**: Added 4 new mascots (Fish in Globe, Snake, Rat, and a dangling Web Spider), moved cats onto the top of your desk, and made every mascot react to your typing mood.
- **Animated Printers & Real-Time Clocks**: Added an animated 3D Printer Workbench, a Desk Inkjet Printer, and analog wall clocks that tell the real time.
- **Smarter Clickable Desk & Tray Controls**: Click the architect lamp to toggle its light, windows to switch weather, the monitor to change screens, and left-click the tray icon to show or hide your widget.
- **Global Keyboard Shortcuts**: Set custom KDE shortcuts in Settings to show or hide the widget and start or pause Pomodoro from anywhere.
- **Check for Updates**: Check for new releases directly from Settings with a button to jump straight to the latest download.

## [v1.3.2] - 2026-12-10
- **New Minimalist App Icon (`org.kde.keytap`)**: Added a crisp, flat zero-gradient KDE Breeze app icon (dark sculpted keycap on Breeze Blue with companion smile and gold pulse dot) for the application launcher, window icon, and Plasma plasmoid.

## [v1.3.1] - 2026-12-10
- **Custom System Tray Icons (Light & Dark, Enabled & Disabled)**: Added 4 symbolic pixel-keycap system tray SVGs that automatically adapt to your KDE Plasma Light/Dark panel theme and visually reflect Enabled (active cyan/blue dot) vs Disabled/Paused (muted keycap with diagonal slash) states.

## [v1.3.0] - 2026-12-10
- **Space Station & Retro 80s Synthwave Packs**: Added two full Special Theme Packs — **Space Station** (Astronaut, Orbital Commander Suit, Command Console, Mini Mars Rover, Mars Orbit Porthole, Orbital HUD, Hologram Planet, Mission Clock, Metallic Cabin & Station Grating) and **Retro 80s Synthwave** (Neon Visor Rider, Outrun Bomber, Neon Desk, Synthwave Cat, Cassette Boombox, Outrun Sunset Grid, Sunset Clock & Laser Grid Room).
- **Multi-Monitor Selector & Corner Snap**: Added target monitor selection, one-click corner snap (`TL`, `TR`, `BL`, `BR`), and **Reset Position** in Settings and the System Tray menu.
- **Auto-Hide in Fullscreen / Games**: Automatically hides the floating overlay when fullscreen videos or games inhibit power management on KDE Plasma 6 (`org.freedesktop.PowerManagement.Inhibit`), plus a quick **Pause Overlay (Do Not Disturb)** tray toggle.
- **Live Plasma 6 Panel Plasmoid**: Upgraded `org.kde.keytap.applet` with a compact taskbar pill and live popup connected to `keytap-ui` over session D-Bus (`org.kde.keytap.UI`).
- **Interactive Desk Props**: Click the monitor to cycle screen animations, click the coffee mug for a fresh steam burst, or click the left desk prop/treasure chest for a coin/magic sparkle.
- **First-Run Onboarding Tip**: Added a dismissible one-time welcome card on first launch.
- **Automated Testing & CI**: Added a `Qt6::Test` unit test suite (`ctest`), headless `keytap-ui --smoke-test`, and automated PR/release CI test jobs.
- **Animated README Demo**: Added a 5-second animated GIF loop (`assets/screenshots/demo-loop.gif`) showcasing Overdrive typing, Matrix Digital Rain, and a roaming Pixel Parrot.

## [v1.2.0] - 2026-12-10
- **Mascot Roaming**: Added a Settings toggle allowing your floor mascot to walk smoothly from one side of the widget to the other, flip direction with a brief pause at each edge, and stay clickable to pet.
- **Custom Counter & Status Label Colors**: Added color swatch pickers, custom `#RRGGBB` hex inputs, and Theme Default reset for both the keytap counter and status label in Settings.
- **High Seas Pirate Special Pack**: Added a complete 11-item pixel-art Pirate theme pack (Captain Pixel, Captain's Sea Coat, Ship's Quarterdeck, Brass Nautical Display, animated Treasure Map screen, Pixel Parrot mascot, Ocean Porthole window, Ship's Wheel Clock, Ship Cabin Planks wall, Teak Ship Deck floor, and Treasure Chest prop).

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
