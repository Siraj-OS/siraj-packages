%global source_branch main
%global _vpath_srcdir siraj-welcome

Name:           siraj-welcome
Version:        1.0.0
Release:        5%{?dist}
Summary:        Siraj OS native Qt6/Kirigami post-install and Live ISO Welcome Center
License:        GPL-3.0-or-later
URL:            https://github.com/Siraj-OS/siraj-packages
Source0:        %{url}/archive/refs/heads/%{source_branch}.tar.gz

BuildRequires:  cmake >= 3.24
BuildRequires:  ninja-build
BuildRequires:  gcc-c++
BuildRequires:  cmake(Qt6Core)
BuildRequires:  cmake(Qt6Gui)
BuildRequires:  cmake(Qt6Widgets)
BuildRequires:  cmake(Qt6Qml)
BuildRequires:  cmake(Qt6Quick)
BuildRequires:  cmake(Qt6QuickControls2)
BuildRequires:  cmake(Qt6Network)
BuildRequires:  cmake(Qt6DBus)
BuildRequires:  cmake(Qt6Test)
BuildRequires:  cmake(KF6Config)
BuildRequires:  cmake(KF6CoreAddons)
BuildRequires:  kf6-kirigami

Requires:       kf6-kirigami
Requires:       kf6-qqc2-desktop-style
Requires:       qt6-qtsvg
Requires:       ibm-plex-sans-arabic-fonts
Requires:       ibm-plex-sans-fonts
Requires:       jetbrains-mono-fonts
Requires:       siraj-logos
Requires:       siraj-branding

%description
Siraj Welcome Center (مركز ترحيب سراج) is a native Qt6/Kirigami onboarding
application for Siraj OS 1.0 (Noor). It guides users through language and
RTL/LTR selection, timezone and keyboard configuration, offline/online setup
of the Salaat Prayer Times Plasma widget, desktop theme/wallpaper preview,
curated Siraj application discovery, and Calamares launch in Live ISO mode.

%prep
%autosetup -n siraj-packages-%{source_branch}

%build
%cmake -G Ninja \
    -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_INSTALL_SYSCONFDIR=%{_sysconfdir}
%cmake_build

%install
%cmake_install

%check
%ctest --output-on-failure

%files
%license LICENSE
%doc siraj-welcome/README.md
%{_bindir}/siraj-welcome
%{_datadir}/applications/org.sirajos.welcome.desktop
%{_sysconfdir}/xdg/autostart/org.sirajos.welcome.desktop
%{_datadir}/metainfo/org.sirajos.welcome.metainfo.xml

%changelog
* Mon Dec 21 2026 Ayman <doctorit9> - 1.0.0-5
- Simplify Apps page cards to show install button only without command preview

* Mon Dec 21 2026 Ayman <doctorit9> - 1.0.0-4
- Install optional Siraj web apps via command as desktop apps instead of Discover

* Mon Dec 21 2026 Ayman <doctorit9> - 1.0.0-3
- Add Global Theme selector (Siraj Zumurrud and Breeze NG looks) in Appearance step

* Mon Dec 21 2026 Ayman <doctorit9> - 1.0.0-2
- Add optional Desktop NG COPR suite installer card (morzilla/desktop-ng)

* Fri Dec 18 2026 Ayman <doctorit9> - 1.0.0-1
- Initial Siraj Welcome Center (C++/Qt6/Kirigami) replacing plasma-welcome
