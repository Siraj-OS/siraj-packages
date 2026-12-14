%global source_branch main
%global plasmoid_id com.github.mazen.salatprayertime

Name:           siraj-prayertimeswidget
Version:        1.1
Release:        1%{?dist}
Summary:        Salaat Prayer Times and Quran player widget for KDE Plasma 6
License:        GPL-3.0-or-later
URL:            https://github.com/Siraj-OS/siraj-prayertimeswidget
Source0:        %{url}/archive/refs/heads/%{source_branch}.tar.gz
BuildArch:      noarch

Requires:       plasma-workspace
Requires:       qt6-qtmultimedia

%description
A lightweight KDE Plasma 6 widget displaying daily Islamic prayer times,
Hijri date, Adhan notifications, and a built-in Quran player with full
offline prayer calculation support.

%prep
%autosetup -n siraj-prayertimeswidget-%{source_branch}

%install
install -d %{buildroot}%{_datadir}/plasma/plasmoids/%{plasmoid_id}
install -p -m 0644 metadata.json %{buildroot}%{_datadir}/plasma/plasmoids/%{plasmoid_id}/metadata.json
cp -a contents %{buildroot}%{_datadir}/plasma/plasmoids/%{plasmoid_id}/

%files
%license License
%doc README.md README.en.md
%{_datadir}/plasma/plasmoids/%{plasmoid_id}/

%changelog
* Mon Dec 14 2026 Ayman <doctorit9> - 1.1-1
- Update to 1.1: fix Plasma panel compact width, add sizing/scale/icon options, and polish popup UI/UX

* Thu Dec 10 2026 Ayman <doctorit9> - 1.0-1
- Initial RPM package for Salaat Prayer Times Plasma 6 widget
