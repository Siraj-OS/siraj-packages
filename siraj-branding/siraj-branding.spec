%global source_branch main

Name:           siraj-branding
Version:        1.0
Release:        2%{?dist}
Summary:        Siraj Linux Plasma Look and Feel theme, color scheme, and wallpapers
License:        GPL-3.0-or-later
URL:            https://github.com/Siraj-OS/distro-branding
Source0:        %{url}/archive/refs/heads/%{source_branch}.tar.gz
BuildArch:      noarch

Requires:       siraj-logos
Requires:       papirus-icon-theme
Requires:       darkly

%description
Siraj Linux KDE Plasma 6 Zumurrud Look and Feel theme, SirajZumurrud color
scheme, official wallpapers, and Papirus icon branding integration.

%prep
%autosetup -n distro-branding-%{source_branch}

%install
# 1. Color scheme
install -d %{buildroot}%{_datadir}/color-schemes
install -p -m 0644 themes/Zumurrud/SirajZumurrud.colors %{buildroot}%{_datadir}/color-schemes/SirajZumurrud.colors

# 2. Zumurrud Plasma Look and Feel theme
install -d %{buildroot}%{_datadir}/plasma/look-and-feel/Zumurrud
cp -a themes/Zumurrud/contents themes/Zumurrud/metadata.json %{buildroot}%{_datadir}/plasma/look-and-feel/Zumurrud/

# 3. Wallpapers
install -d %{buildroot}%{_datadir}/wallpapers/Siraj/contents/images
install -p -m 0644 wallpapers/*.png %{buildroot}%{_datadir}/wallpapers/Siraj/contents/images/
if [ -f wallpapers/metadata.json ]; then
    install -p -m 0644 wallpapers/metadata.json %{buildroot}%{_datadir}/wallpapers/Siraj/metadata.json
else
    cat << 'EOF' > %{buildroot}%{_datadir}/wallpapers/Siraj/metadata.json
{
    "KPlugin": {
        "Authors": [
            {
                "Email": "https://github.com/Siraj-OS",
                "Name": "Siraj OS Project"
            }
        ],
        "Id": "Siraj",
        "License": "GPL-3.0-or-later",
        "Name": "Siraj Green Moon"
    }
}
EOF
fi

# 4. Icon branding helper (Papirus green folders + start-here overrides)
install -d %{buildroot}%{_libexecdir}
cat << 'EOF' > %{buildroot}%{_libexecdir}/siraj-apply-icon-branding
#!/bin/sh
set -eu
if command -v papirus-folders >/dev/null 2>&1; then
    for ptheme in Papirus Papirus-Dark Papirus-Light; do
        if [ -d "/usr/share/icons/${ptheme}" ]; then
            papirus-folders -C green --theme "${ptheme}" || true
        fi
    done
fi

if [ -f /usr/share/icons/hicolor/scalable/apps/siraj-logo-icon.svg ]; then
    for ptheme in Papirus Papirus-Dark Papirus-Light; do
        if [ -d "/usr/share/icons/${ptheme}" ]; then
            for sz in 16x16 22x22 24x24 32x32 48x48 64x64; do
                if [ -d "/usr/share/icons/${ptheme}/${sz}/apps" ]; then
                    for name in start-here start-here-kde start-here-kde-plasma start-here-fedora siraj-logo-icon; do
                        cp -f --remove-destination /usr/share/icons/hicolor/scalable/apps/siraj-logo-icon.svg "/usr/share/icons/${ptheme}/${sz}/apps/${name}.svg" || true
                    done
                fi
            done
            if command -v gtk-update-icon-cache >/dev/null 2>&1; then
                gtk-update-icon-cache -f -t "/usr/share/icons/${ptheme}" || true
            fi
        fi
    done
fi
EOF
chmod 0755 %{buildroot}%{_libexecdir}/siraj-apply-icon-branding

%post
%{_libexecdir}/siraj-apply-icon-branding || :

%triggerin -- papirus-icon-theme, papirus-icon-theme-dark, papirus-icon-theme-light
%{_libexecdir}/siraj-apply-icon-branding || :

%files
%license LICENSE
%{_datadir}/color-schemes/SirajZumurrud.colors
%{_datadir}/plasma/look-and-feel/Zumurrud/
%{_datadir}/wallpapers/Siraj/
%{_libexecdir}/siraj-apply-icon-branding

%changelog
* Sun Dec 20 2026 Ayman <doctorit9> - 1.0-2
- Set Konsole as the default terminal until Siraj Terminal is published in COPR.

* Thu Dec 10 2026 Ayman <doctorit9> - 1.0-1
- Initial Siraj OS branding package (Zumurrud Look and Feel, color scheme, wallpapers, Papirus branding)
