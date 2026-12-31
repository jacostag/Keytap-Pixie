%global debug_package %{nil}

Name:           keytap
Version:        1.7.0
Release:        1%{?dist}
Summary:        Privacy-first gamified keystroke companion for KDE Plasma 6

License:        GPL-3.0-or-later
URL:            https://github.com/jacostag/Keytap-Pixie
Source0:        %{name}-%{version}.tar.gz

BuildRequires:  cmake >= 3.22
BuildRequires:  extra-cmake-modules >= 6.0.0
BuildRequires:  gcc-c++
BuildRequires:  pkgconfig
BuildRequires:  qt6-qtbase-devel >= 6.7
BuildRequires:  qt6-qtdeclarative-devel >= 6.7
BuildRequires:  kf6-kcoreaddons-devel >= 6.6
BuildRequires:  kf6-ki18n-devel >= 6.6
BuildRequires:  kf6-kconfig-devel >= 6.6
BuildRequires:  kf6-kirigami-devel >= 6.6
BuildRequires:  kf6-kstatusnotifieritem-devel >= 6.6
BuildRequires:  kf6-kglobalaccel-devel >= 6.6
BuildRequires:  libplasma-devel
BuildRequires:  layer-shell-qt-devel
BuildRequires:  libevdev-devel

Requires:       qt6-qtdeclarative >= 6.7
Requires:       kf6-kirigami >= 6.6
Requires:       kf6-ki18n >= 6.6
Requires:       kf6-kdeclarative >= 6.6
Requires:       layer-shell-qt
Requires:       libplasma
Requires:       libevdev

%description
Keytap is a lightweight, privacy-first gamified keystroke companion for
Linux Wayland and KDE Plasma 6 built with Qt6, Kirigami 6, LayerShellQt,
and libevdev. It counts kernel EV_KEY press events in-process and
immediately discards keycodes so no characters, keycodes, or window titles
are ever stored, logged, or transmitted.

%prep
%autosetup

%build
%cmake \
    -DCMAKE_BUILD_TYPE=Release \
    -DBUILD_TESTING=OFF \
    -DKEYTAP_BUILD_TESTS=OFF
%cmake_build

%install
%cmake_install
strip --strip-all "%{buildroot}%{_bindir}/keytap-ui"

%post
cat << 'EOF'
====================================================================
Keytap has been installed!

To enable privacy-first keystroke tracking on Wayland:
  1. Add your user to the 'input' group (re-login required once):
       sudo usermod -aG input "$USER"
  2. Launch Keytap from your application menu or terminal:
       keytap-ui &
  (Enable "Start on Plasma Login" in Settings for automatic startup — no systemd service needed!)

If upgrading from v1.3.x or earlier, disable the old user daemon:
  systemctl --user disable --now keytap-daemon.service 2>/dev/null || true
====================================================================
EOF

%files
%license LICENSE
%doc README.md
%{_bindir}/keytap-ui
%{_datadir}/applications/org.kde.keytap.desktop
%{_datadir}/icons/hicolor/scalable/apps/org.kde.keytap.svg
%{_datadir}/icons/hicolor/256x256/apps/org.kde.keytap.png
%{_datadir}/plasma/plasmoids/org.kde.keytap.applet
%{_datadir}/plasma/plasmoids/org.kde.keytap.strikes
%{_datadir}/plasma/plasmoids/org.kde.keytap.character

%changelog
* Thu Dec 31 2026 Keytap Maintainers <maintainers@keytap.local> - 1.7.0-1
- v1.7.0: Packaged all three Plasma panel widgets in keytap-bin and tarball installs, avoided D-Bus stalls when desktop services are absent, expanded automated tests, and modularized the codebase and CI/release pipelines

* Mon Dec 28 2026 Keytap Maintainers <maintainers@keytap.local> - 1.6.0-1
- v1.6.0: Added Keytap Strikes and Keytap Character panel widgets, polished overlay menu & hover icons, renamed Achievements to Feats, and prevented overlapping desk accessories

* Sun Dec 27 2026 Keytap Maintainers <maintainers@keytap.local> - 1.5.0-1
- v1.5.0: Redesigned Companion window, Floating Overlay menu & hover controls, upgraded Plasma widget, and optimized Release builds

* Wed Dec 23 2026 Keytap Maintainers <maintainers@keytap.local> - 1.4.3-1
- v1.4.3: Added D-Bus and CLI IPC controls (--show, --hide, --toggle, --dnd, --pomodoro, and --quit) with clean fail-fast behavior

* Mon Dec 14 2026 Keytap Maintainers <maintainers@keytap.local> - 1.4.2-1
- v1.4.2: Upgraded analog wall clocks to 8-direction hands and enlarged compact dials for clearer time reading

* Mon Dec 14 2026 Keytap Maintainers <maintainers@keytap.local> - 1.4.1-1
- v1.4.1: Restored bundled application and system tray SVG icons in Release builds

* Mon Dec 14 2026 Keytap Maintainers <maintainers@keytap.local> - 1.4.0-1
- v1.4.0: Single-process low-memory redesign (no systemd service), 4 new mascots and desktop cats, animated 3D/inkjet printers, real-time clocks, interactive desk props, tray toggle, global shortcuts, and Check for Updates

* Thu Dec 10 2026 Keytap Maintainers <maintainers@keytap.local> - 1.3.2-1
- v1.3.2: Added new flat minimalist KDE Breeze app icon (org.kde.keytap — dark keycap on Breeze Blue with gold pulse dot)

* Thu Dec 10 2026 Keytap Maintainers <maintainers@keytap.local> - 1.3.1-1
- v1.3.1: Added custom symbolic system tray icons (Enabled & Disabled for both Light and Dark Plasma themes) with automatic theme and overlay-state switching

* Thu Dec 10 2026 Keytap Maintainers <maintainers@keytap.local> - 1.3.0-1
- v1.3.0: Multi-monitor selector & corner snap, fullscreen/game auto-hide, live Plasma 6 panel plasmoid
- v1.3.0: Interactive desk props (monitor, coffee mug, treasure chest), Space Station & Retro 80s Synthwave packs
- v1.3.0: First-run onboarding tip, Qt6::Test unit test suite & CI automated test job with --smoke-test

* Thu Dec 10 2026 Keytap Maintainers <maintainers@keytap.local> - 1.2.0-1
- v1.2.0: Added Mascot Roaming setting (smooth side-to-side floor walking with direction flip)
- v1.2.0: Added Counter & Status label color customization (swatches + custom hex + theme default)
- v1.2.0: Added High Seas Pirate Special Pack (11 new pixel-art items)

* Wed Dec 09 2026 Keytap Maintainers <maintainers@keytap.local> - 1.1.2-1
- v1.1.2: Floating widget can now be dragged and repositioned smoothly anywhere on the screen
- v1.1.2: Added Settings and System Tray toggles to show or hide the keytap counter and status label

* Wed Dec 09 2026 Keytap Maintainers <maintainers@keytap.local> - 1.1.1-1
- v1.1.1: Zero-warning GitHub Actions CI, single versioned Latest release, and README widget screenshots

* Wed Dec 09 2026 Keytap Maintainers <maintainers@keytap.local> - 1.1.0-1
- v1.1.0: Special Pack clock/wall/floor pairing, visible Randomize rooms, and 8 new customization items

* Wed Dec 09 2026 Keytap Maintainers <maintainers@keytap.local> - 1.0.0-1
- Initial Fedora RPM release of Keytap v1.0.0
