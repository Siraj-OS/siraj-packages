%global source_branch main

Name:           siraj-webapps
Version:        1.0
Release:        3%{?dist}
Summary:        Siraj Linux default web applications bundle
License:        GPL-3.0-or-later
URL:            https://github.com/Siraj-OS/siraj-packages
Source0:        %{url}/archive/refs/heads/%{source_branch}.tar.gz
BuildArch:      noarch

Requires:       siraj-webapp-common = %{version}-%{release}
Requires:       siraj-webapp-qaf = %{version}-%{release}
Requires:       siraj-webapp-quran = %{version}-%{release}
Requires:       siraj-webapp-freequraneducation = %{version}-%{release}

%description
Meta-package pulling in Siraj Linux's curated desktop web applications
running in lightweight isolated Waterfox app-mode profiles.

%package -n siraj-webapp-common
Summary:        Shared Waterfox app-mode launcher for Siraj WebApps
Requires:       waterfox

%description -n siraj-webapp-common
Provides /usr/bin/siraj-webapp and isolated app-mode profile templates
for turning web applications into standalone KDE Plasma desktop apps.

%package -n siraj-webapp-qaf
Summary:        Qaf Islamic AI desktop web app
Requires:       siraj-webapp-common = %{version}-%{release}

%description -n siraj-webapp-qaf
Desktop launcher and icon for Qaf Islamic AI (https://qaf.ai/).

%package -n siraj-webapp-quran
Summary:        Quran.com desktop web app
Requires:       siraj-webapp-common = %{version}-%{release}

%description -n siraj-webapp-quran
Desktop launcher and icon for Quran.com (https://quran.com/ar).

%package -n siraj-webapp-freequraneducation
Summary:        Free Quran Education desktop web app
Requires:       siraj-webapp-common = %{version}-%{release}

%description -n siraj-webapp-freequraneducation
Desktop launcher and icon for Free Quran Education videos.

%prep
%autosetup -n siraj-packages-%{source_branch}

%install
install -d %{buildroot}%{_bindir}
install -d %{buildroot}%{_datadir}/siraj-webapp
install -d %{buildroot}%{_datadir}/applications
install -d %{buildroot}%{_datadir}/icons/hicolor/256x256/apps

install -p -m 0755 siraj-webapps/siraj-webapp %{buildroot}%{_bindir}/siraj-webapp
install -p -m 0644 siraj-webapps/chrome/userChrome.css %{buildroot}%{_datadir}/siraj-webapp/userChrome.css
install -p -m 0644 siraj-webapps/user.js %{buildroot}%{_datadir}/siraj-webapp/user.js

for app in qaf quran freequraneducation; do
    install -p -m 0644 siraj-webapps/apps/${app}/siraj-webapp-${app}.desktop \
        %{buildroot}%{_datadir}/applications/siraj-webapp-${app}.desktop
    install -p -m 0644 siraj-webapps/apps/${app}/siraj-webapp-${app}.png \
        %{buildroot}%{_datadir}/icons/hicolor/256x256/apps/siraj-webapp-${app}.png
done

%files
%license LICENSE

%files -n siraj-webapp-common
%license LICENSE
%{_bindir}/siraj-webapp
%dir %{_datadir}/siraj-webapp
%{_datadir}/siraj-webapp/userChrome.css
%{_datadir}/siraj-webapp/user.js

%files -n siraj-webapp-qaf
%{_datadir}/applications/siraj-webapp-qaf.desktop
%{_datadir}/icons/hicolor/256x256/apps/siraj-webapp-qaf.png

%files -n siraj-webapp-quran
%{_datadir}/applications/siraj-webapp-quran.desktop
%{_datadir}/icons/hicolor/256x256/apps/siraj-webapp-quran.png

%files -n siraj-webapp-freequraneducation
%{_datadir}/applications/siraj-webapp-freequraneducation.desktop
%{_datadir}/icons/hicolor/256x256/apps/siraj-webapp-freequraneducation.png

%changelog
* Mon Dec 21 2026 Ayman <doctorit9> - 1.0-3
- Add --install mode to siraj-webapp for creating standalone user desktop web apps

* Fri Dec 11 2026 Ayman <doctorit9> - 1.0-2
- Fix common subpackage name to siraj-webapp-common

* Fri Dec 11 2026 Ayman <doctorit9> - 1.0-1
- Add siraj-webapp-common and desktop web apps for Qaf AI, Quran.com, and Free Quran Education
