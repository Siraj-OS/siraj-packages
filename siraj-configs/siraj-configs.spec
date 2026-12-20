%global source_branch main

Name:           siraj-configs
Version:        1.0
Release:        5%{?dist}
Summary:        Siraj Linux system-wide KDE, typography, Waterfox, and shell defaults
License:        GPL-3.0-or-later
URL:            https://github.com/Siraj-OS/siraj-packages
Source0:        %{url}/archive/refs/heads/%{source_branch}.tar.gz
BuildArch:      noarch

Requires:       fish
Requires:       fontconfig
Requires:       flatpak
Requires:       python3-libdnf5

%description
System-wide configuration defaults for Siraj Linux, including KDE Plasma
and Darkly defaults (/etc/xdg), Arabic and monospace fontconfig rules,
Qt platform theme environment variables, Waterfox extension policies,
Kwi terminal wrapper, Papirus folder color utility, and /etc/skel defaults.

%prep
%autosetup -n siraj-packages-%{source_branch}

%install
install -d %{buildroot}%{_sysconfdir}/xdg/plasma-workspace/env
install -d %{buildroot}%{_sysconfdir}/environment.d
install -d %{buildroot}%{_sysconfdir}/fonts/conf.d
install -d %{buildroot}%{_sysconfdir}/X11/xorg.conf.d
install -d %{buildroot}%{_sysconfdir}/waterfox/policies
install -d %{buildroot}%{_sysconfdir}/profile.d
install -d %{buildroot}%{_sysconfdir}/fish/conf.d
install -d %{buildroot}%{_sysconfdir}/skel/.config/VSCodium/User
install -d %{buildroot}%{_sysconfdir}/skel/.local/share/konsole
install -d %{buildroot}%{_datadir}/kwin/scripts/siraj-pip/contents/code
install -d %{buildroot}%{_bindir}
install -d %{buildroot}%{_libexecdir}

# System-wide KDE & Qt configuration
install -p -m 0644 siraj-configs/files/etc/xdg/kdeglobals %{buildroot}%{_sysconfdir}/xdg/kdeglobals
install -p -m 0644 siraj-configs/files/etc/xdg/darklyrc %{buildroot}%{_sysconfdir}/xdg/darklyrc
install -p -m 0644 siraj-configs/files/etc/xdg/kwinrc %{buildroot}%{_sysconfdir}/xdg/kwinrc
install -p -m 0644 siraj-configs/files/etc/xdg/kwinrulesrc %{buildroot}%{_sysconfdir}/xdg/kwinrulesrc
install -p -m 0644 siraj-configs/files/etc/xdg/Trolltech.conf %{buildroot}%{_sysconfdir}/xdg/Trolltech.conf
install -p -m 0755 siraj-configs/files/etc/xdg/plasma-workspace/env/siraj-qt.sh %{buildroot}%{_sysconfdir}/xdg/plasma-workspace/env/siraj-qt.sh
install -p -m 0644 siraj-configs/files/etc/environment.d/60-siraj-qt.conf %{buildroot}%{_sysconfdir}/environment.d/60-siraj-qt.conf

# Typography & Keyboard
install -p -m 0644 siraj-configs/files/etc/fonts/conf.d/75-siraj-fonts.conf %{buildroot}%{_sysconfdir}/fonts/conf.d/75-siraj-fonts.conf
install -p -m 0644 siraj-configs/files/etc/X11/xorg.conf.d/00-keyboard.conf %{buildroot}%{_sysconfdir}/X11/xorg.conf.d/00-keyboard.conf

# Waterfox policies
install -p -m 0644 siraj-configs/files/etc/waterfox/policies/policies.json %{buildroot}%{_sysconfdir}/waterfox/policies/policies.json

# Interactive Fish shell switch & Arabic aliases
install -p -m 0644 siraj-configs/files/etc/profile.d/99-siraj-fish.sh %{buildroot}%{_sysconfdir}/profile.d/99-siraj-fish.sh
install -p -m 0644 siraj-configs/files/etc/fish/conf.d/siraj-arabic.fish %{buildroot}%{_sysconfdir}/fish/conf.d/siraj-arabic.fish

# New user skeleton defaults
install -p -m 0644 siraj-configs/files/etc/skel/.config/darklyrc %{buildroot}%{_sysconfdir}/skel/.config/darklyrc
install -p -m 0644 siraj-configs/files/etc/skel/.config/kcminputrc %{buildroot}%{_sysconfdir}/skel/.config/kcminputrc
install -p -m 0644 siraj-configs/files/etc/skel/.config/kdeglobals %{buildroot}%{_sysconfdir}/skel/.config/kdeglobals
install -p -m 0644 siraj-configs/files/etc/skel/.config/konsolerc %{buildroot}%{_sysconfdir}/skel/.config/konsolerc
install -p -m 0644 siraj-configs/files/etc/skel/.config/kwinrc %{buildroot}%{_sysconfdir}/skel/.config/kwinrc
install -p -m 0644 siraj-configs/files/etc/skel/.config/kwinrulesrc %{buildroot}%{_sysconfdir}/skel/.config/kwinrulesrc
install -p -m 0644 siraj-configs/files/etc/skel/.config/kxkbrc %{buildroot}%{_sysconfdir}/skel/.config/kxkbrc
install -p -m 0644 siraj-configs/files/etc/skel/.config/mimeapps.list %{buildroot}%{_sysconfdir}/skel/.config/mimeapps.list
install -p -m 0644 siraj-configs/files/etc/skel/.config/plasma-localerc %{buildroot}%{_sysconfdir}/skel/.config/plasma-localerc
install -p -m 0644 siraj-configs/files/etc/skel/.config/plasmarc %{buildroot}%{_sysconfdir}/skel/.config/plasmarc
install -p -m 0644 siraj-configs/files/etc/skel/.config/VSCodium/User/settings.json %{buildroot}%{_sysconfdir}/skel/.config/VSCodium/User/settings.json
install -p -m 0644 siraj-configs/files/etc/skel/.local/share/konsole/Siraj.profile %{buildroot}%{_sysconfdir}/skel/.local/share/konsole/Siraj.profile

# KWin scripts (Picture-in-Picture placement)
install -p -m 0644 siraj-configs/files/usr/share/kwin/scripts/siraj-pip/metadata.json %{buildroot}%{_datadir}/kwin/scripts/siraj-pip/metadata.json
install -p -m 0644 siraj-configs/files/usr/share/kwin/scripts/siraj-pip/contents/code/main.js %{buildroot}%{_datadir}/kwin/scripts/siraj-pip/contents/code/main.js

# CLI helpers
install -p -m 0755 siraj-configs/files/usr/bin/kwi %{buildroot}%{_bindir}/kwi
install -p -m 0755 siraj-configs/files/usr/bin/papirus-folders %{buildroot}%{_bindir}/papirus-folders
install -p -m 0755 siraj-configs/files/usr/bin/siraj-pkg %{buildroot}%{_bindir}/siraj-pkg
ln -s siraj-pkg %{buildroot}%{_bindir}/حزم

cat << 'EOF' > %{buildroot}%{_libexecdir}/siraj-sync-waterfox-policies
#!/bin/sh
set -eu
if [ ! -f /etc/waterfox/policies/policies.json ]; then
    exit 0
fi
wf_dir=""
if command -v waterfox >/dev/null 2>&1; then
    wf_bin=$(readlink -f "$(command -v waterfox)")
    wf_dir=$(dirname "${wf_bin}")
fi
for target_wf in "${wf_dir}" /opt/waterfox /usr/lib64/waterfox /usr/lib/waterfox; do
    if [ -n "${target_wf}" ] && [ -d "${target_wf}" ]; then
        mkdir -p "${target_wf}/distribution"
        cp -f /etc/waterfox/policies/policies.json "${target_wf}/distribution/policies.json"
    fi
done
EOF
chmod 0755 %{buildroot}%{_libexecdir}/siraj-sync-waterfox-policies

%post
%{_libexecdir}/siraj-sync-waterfox-policies || :
if command -v fc-cache >/dev/null 2>&1; then
    fc-cache -f || :
fi

%triggerin -- waterfox
%{_libexecdir}/siraj-sync-waterfox-policies || :

%files
%license LICENSE
%config %{_sysconfdir}/xdg/kdeglobals
%config %{_sysconfdir}/xdg/darklyrc
%config %{_sysconfdir}/xdg/kwinrc
%config %{_sysconfdir}/xdg/kwinrulesrc
%config %{_sysconfdir}/xdg/Trolltech.conf
%{_sysconfdir}/xdg/plasma-workspace/env/siraj-qt.sh
%{_sysconfdir}/environment.d/60-siraj-qt.conf
%{_sysconfdir}/fonts/conf.d/75-siraj-fonts.conf
%config(noreplace) %{_sysconfdir}/X11/xorg.conf.d/00-keyboard.conf
%dir %{_sysconfdir}/waterfox
%dir %{_sysconfdir}/waterfox/policies
%config %{_sysconfdir}/waterfox/policies/policies.json
%{_sysconfdir}/profile.d/99-siraj-fish.sh
%{_sysconfdir}/fish/conf.d/siraj-arabic.fish
%{_sysconfdir}/skel/.config/darklyrc
%{_sysconfdir}/skel/.config/kcminputrc
%{_sysconfdir}/skel/.config/kdeglobals
%{_sysconfdir}/skel/.config/konsolerc
%{_sysconfdir}/skel/.config/kwinrc
%{_sysconfdir}/skel/.config/kwinrulesrc
%{_sysconfdir}/skel/.config/kxkbrc
%{_sysconfdir}/skel/.config/mimeapps.list
%{_sysconfdir}/skel/.config/plasma-localerc
%{_sysconfdir}/skel/.config/plasmarc
%dir %{_sysconfdir}/skel/.config/VSCodium
%dir %{_sysconfdir}/skel/.config/VSCodium/User
%{_sysconfdir}/skel/.config/VSCodium/User/settings.json
%dir %{_sysconfdir}/skel/.local/share/konsole
%{_sysconfdir}/skel/.local/share/konsole/Siraj.profile
%{_datadir}/kwin/scripts/siraj-pip/
%{_bindir}/kwi
%{_bindir}/papirus-folders
%{_bindir}/siraj-pkg
%{_bindir}/حزم
%{_libexecdir}/siraj-sync-waterfox-policies

%changelog
* Sun Dec 20 2026 Ayman <doctorit9> - 1.0-5
- Use Konsole as the default until the Siraj Terminal RPM is published in COPR.

* Tue Dec 15 2026 Ayman <doctorit9> - 1.0-4
- Set Fish as the default interactive shell, add system-wide Arabic command aliases, and add siraj-pkg (حزم) Arabic DNF5 frontend

* Fri Dec 11 2026 Ayman <doctorit9> - 1.0-3
- Add The Wall Boycott Assistant extension to Waterfox policies

* Fri Dec 11 2026 Ayman <doctorit9> - 1.0-2
- Add KWin 6 Picture-in-Picture window rules and responsive bottom-right placement script

* Thu Dec 10 2026 Ayman <doctorit9> - 1.0-1
- Initial Siraj OS system-wide configuration package
