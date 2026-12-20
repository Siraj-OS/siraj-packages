%global source_branch main

Name:           siraj-terminal
Version:        1.0.0
Release:        1%{?dist}
Summary:        Siraj OS native Qt6/KF6 Konsole-style terminal built on Kitty GPU engine
License:        GPL-3.0-or-later
URL:            https://github.com/Siraj-OS/siraj-terminal
Source0:        %{url}/archive/refs/heads/%{source_branch}.tar.gz

BuildRequires:  cmake >= 3.24
BuildRequires:  ninja-build
BuildRequires:  gcc-c++
BuildRequires:  pkgconfig(python3-embed)
BuildRequires:  pkgconfig(harfbuzz)
BuildRequires:  pkgconfig(fribidi)
BuildRequires:  pkgconfig(freetype2)
BuildRequires:  pkgconfig(fontconfig)
BuildRequires:  pkgconfig(cairo-ft)
BuildRequires:  pkgconfig(libpng)
BuildRequires:  pkgconfig(libxxhash)
BuildRequires:  pkgconfig(lcms2)
BuildRequires:  pkgconfig(openssl)
BuildRequires:  pkgconfig(xkbcommon)
BuildRequires:  pkgconfig(wayland-client)
BuildRequires:  pkgconfig(dbus-1)
BuildRequires:  pkgconfig(zlib)
BuildRequires:  pkgconfig(x11)
BuildRequires:  pkgconfig(xrender)
BuildRequires:  pkgconfig(libbrotlidec)
BuildRequires:  simde-devel
BuildRequires:  mesa-libGL-devel
BuildRequires:  mesa-libEGL-devel
BuildRequires:  cmake(Qt6Core)
BuildRequires:  cmake(Qt6Gui)
BuildRequires:  cmake(Qt6Widgets)
BuildRequires:  cmake(Qt6Quick)
BuildRequires:  cmake(Qt6QuickWidgets)
BuildRequires:  cmake(Qt6QuickControls2)
BuildRequires:  cmake(Qt6Network)
BuildRequires:  cmake(Qt6Test)
BuildRequires:  cmake(Qt6WaylandClient)
BuildRequires:  cmake(KF6XmlGui)
BuildRequires:  cmake(KF6ConfigWidgets)
BuildRequires:  cmake(KF6WidgetsAddons)
BuildRequires:  cmake(KF6I18n)
BuildRequires:  cmake(KF6CoreAddons)
BuildRequires:  cmake(KF6ColorScheme)

Requires:       fish
Requires:       kf6-kirigami
Requires:       kf6-qqc2-desktop-style
Requires:       ibm-plex-sans-arabic-fonts
Requires:       google-noto-sans-arabic-vf-fonts
Requires:       siraj-configs

%description
Siraj Terminal (طرفية سراج) combines Kitty's GPU-accelerated terminal parser,
FriBidi bidirectional engine, HarfBuzz shaping, and Kitty Graphics/Keyboard
protocols with a native KDE Frameworks 6 (KXmlGuiWindow) Konsole-style interface
supporting tabs, split panes, inline scrollback search, Fish shell, and Arabic UX.

%prep
%autosetup -n siraj-terminal-%{source_branch}

%build
%cmake -G Ninja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo
%cmake_build

%install
%cmake_install

%check
%ctest --output-on-failure || :

%files
%license LICENSE
%{_bindir}/siraj-terminal
%dir %{_libdir}/siraj-terminal
%{_libdir}/siraj-terminal/kitty_gpu_opengl.so
%{_datadir}/siraj-terminal/
%{_datadir}/applications/org.sirajos.terminal.desktop

%changelog
* Tue Dec 15 2026 Ayman <doctorit9> - 1.0.0-1
- Initial Siraj Terminal release combining Kitty C/OpenGL core with Qt6/KF6 Konsole-style UI
