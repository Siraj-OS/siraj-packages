Name:           siraj-release
Version:        1.0
Release:        6%{?dist}
Summary:        Siraj Linux release, identity, and repository files
License:        GPL-3.0-or-later
URL:            https://github.com/Siraj-OS/siraj-packages
BuildArch:      noarch

Requires:       siraj-logos
Requires:       siraj-branding
Requires:       siraj-configs
Requires:       siraj-prayertimeswidget
Requires:       siraj-webapps

%description
Core release, identity, and YUM/DNF repository configuration files for
Siraj Linux, a Fedora-based distribution tailored for Arab and Muslim users.

%install
install -d %{buildroot}%{_sysconfdir}/yum.repos.d
install -d %{buildroot}%{_datadir}/siraj-release
install -d %{buildroot}%{_libexecdir}

cat << 'EOF' > %{buildroot}%{_sysconfdir}/siraj-release
Siraj Linux 1.0 (Noor)
EOF

cat << 'EOF' > %{buildroot}%{_datadir}/siraj-release/os-release
NAME="Siraj OS"
VERSION="1.0 (Noor)"
ID=siraj
ID_LIKE=fedora
VERSION_ID=45
VERSION_CODENAME="Noor"
PRETTY_NAME="Siraj OS 1.0 (Noor)"
ANSI_COLOR="0;38;2;63;167;214"
LOGO=start-here-kde
CPE_NAME="cpe:/o:siraj-os:siraj:1.0"
DEFAULT_HOSTNAME="siraj"
HOME_URL="https://github.com/Siraj-OS"
DOCUMENTATION_URL="https://github.com/Siraj-OS"
SUPPORT_URL="https://github.com/Siraj-OS"
BUG_REPORT_URL="https://github.com/Siraj-OS"
VARIANT="KDE Plasma Desktop Edition"
VARIANT_ID=kde
EOF

cat << 'EOF' > %{buildroot}%{_datadir}/siraj-release/fedora-release
Siraj OS release 1.0 (Noor)
EOF

cat << 'EOF' > %{buildroot}%{_datadir}/siraj-release/issue
\S
Kernel \r on \m (\l)

EOF

cat << 'EOF' > %{buildroot}%{_libexecdir}/siraj-apply-identity
#!/bin/sh
set -eu
if [ -f /usr/share/siraj-release/os-release ]; then
    install -p -m 0644 /usr/share/siraj-release/os-release /usr/lib/os-release
    ln -sf ../usr/lib/os-release /etc/os-release
fi
if [ -f /usr/share/siraj-release/fedora-release ]; then
    install -p -m 0644 /usr/share/siraj-release/fedora-release /usr/lib/fedora-release
    ln -sf ../usr/lib/fedora-release /etc/fedora-release
    ln -sf fedora-release /etc/system-release
fi
if [ -f /usr/share/siraj-release/issue ]; then
    install -p -m 0644 /usr/share/siraj-release/issue /usr/lib/issue
    install -p -m 0644 /usr/share/siraj-release/issue /usr/lib/issue.net
    ln -sf ../usr/lib/issue /etc/issue
    ln -sf ../usr/lib/issue.net /etc/issue.net
fi
EOF
chmod 0755 %{buildroot}%{_libexecdir}/siraj-apply-identity

cat << 'EOF' > %{buildroot}%{_sysconfdir}/yum.repos.d/siraj-os.repo
[siraj-os]
name=Siraj OS COPR Repository
baseurl=https://download.copr.fedorainfracloud.org/results/doctorit9/siraj-os/fedora-$releasever-$basearch/
type=rpm-md
skip_if_unavailable=True
gpgcheck=1
gpgkey=https://download.copr.fedorainfracloud.org/results/doctorit9/siraj-os/pubkey.gpg
repo_gpgcheck=0
enabled=1
enabled_metadata=1
priority=90
EOF

cat << 'EOF' > %{buildroot}%{_sysconfdir}/yum.repos.d/cachyos-kernel.repo
[cachyos-kernel]
name=Copr repo for kernel-cachyos owned by bieszczaders
baseurl=https://download.copr.fedorainfracloud.org/results/bieszczaders/kernel-cachyos/fedora-$releasever-$basearch/
type=rpm-md
skip_if_unavailable=True
gpgcheck=1
gpgkey=https://download.copr.fedorainfracloud.org/results/bieszczaders/kernel-cachyos/pubkey.gpg
repo_gpgcheck=0
enabled=1
enabled_metadata=1
priority=90
EOF

cat << 'EOF' > %{buildroot}%{_sysconfdir}/yum.repos.d/cachyos-addons.repo
[cachyos-addons]
name=Copr repo for kernel-cachyos-addons owned by bieszczaders
baseurl=https://download.copr.fedorainfracloud.org/results/bieszczaders/kernel-cachyos-addons/fedora-$releasever-$basearch/
type=rpm-md
skip_if_unavailable=True
gpgcheck=1
gpgkey=https://download.copr.fedorainfracloud.org/results/bieszczaders/kernel-cachyos-addons/pubkey.gpg
repo_gpgcheck=0
enabled=1
enabled_metadata=1
priority=90
EOF

cat << 'EOF' > %{buildroot}%{_sysconfdir}/yum.repos.d/waterfox.repo
[waterfox]
name=Copr repo for waterfox owned by deltacopy
baseurl=https://download.copr.fedorainfracloud.org/results/deltacopy/waterfox/fedora-$releasever-$basearch/
type=rpm-md
skip_if_unavailable=True
gpgcheck=1
gpgkey=https://download.copr.fedorainfracloud.org/results/deltacopy/waterfox/pubkey.gpg
repo_gpgcheck=0
enabled=1
enabled_metadata=1
priority=90
EOF

cat << 'EOF' > %{buildroot}%{_sysconfdir}/yum.repos.d/darkly.repo
[darkly]
name=Copr repo for darkly owned by deltacopy
baseurl=https://download.copr.fedorainfracloud.org/results/deltacopy/darkly/fedora-$releasever-$basearch/
type=rpm-md
skip_if_unavailable=True
gpgcheck=1
gpgkey=https://download.copr.fedorainfracloud.org/results/deltacopy/darkly/pubkey.gpg
repo_gpgcheck=0
enabled=1
enabled_metadata=1
priority=90
EOF

cat << 'EOF' > %{buildroot}%{_sysconfdir}/yum.repos.d/zapzap.repo
[zapzap]
name=Copr repo for zapzap owned by rafatosta
baseurl=https://download.copr.fedorainfracloud.org/results/rafatosta/zapzap/fedora-$releasever-$basearch/
type=rpm-md
skip_if_unavailable=True
gpgcheck=1
gpgkey=https://download.copr.fedorainfracloud.org/results/rafatosta/zapzap/pubkey.gpg
repo_gpgcheck=0
enabled=1
enabled_metadata=1
priority=90
EOF

cat << 'EOF' > %{buildroot}%{_sysconfdir}/yum.repos.d/desktop-ng.repo
[desktop-ng]
name=Copr repo for desktop-ng owned by morzilla
baseurl=https://download.copr.fedorainfracloud.org/results/morzilla/desktop-ng/fedora-$releasever-$basearch/
type=rpm-md
skip_if_unavailable=True
gpgcheck=1
gpgkey=https://download.copr.fedorainfracloud.org/results/morzilla/desktop-ng/pubkey.gpg
repo_gpgcheck=0
enabled=1
enabled_metadata=1
priority=90
EOF

%post
%{_libexecdir}/siraj-apply-identity || :

%triggerin -- fedora-release-common
%{_libexecdir}/siraj-apply-identity || :

%files
%{_sysconfdir}/siraj-release
%config(noreplace) %{_sysconfdir}/yum.repos.d/siraj-os.repo
%config(noreplace) %{_sysconfdir}/yum.repos.d/cachyos-kernel.repo
%config(noreplace) %{_sysconfdir}/yum.repos.d/cachyos-addons.repo
%config(noreplace) %{_sysconfdir}/yum.repos.d/waterfox.repo
%config(noreplace) %{_sysconfdir}/yum.repos.d/darkly.repo
%config(noreplace) %{_sysconfdir}/yum.repos.d/zapzap.repo
%config(noreplace) %{_sysconfdir}/yum.repos.d/desktop-ng.repo
%{_datadir}/siraj-release/
%{_libexecdir}/siraj-apply-identity

%changelog
* Mon Dec 21 2026 Ayman <doctorit9> - 1.0-6
- Enable the Desktop NG COPR repository for optional desktop-ng packages.

* Sun Dec 20 2026 Ayman <doctorit9> - 1.0-5
- Keep the Welcome Center optional until its COPR RPM is available.

* Fri Dec 18 2026 Ayman <doctorit9> - 1.0-4
- Require siraj-welcome (Siraj OS native Welcome Center)

* Fri Dec 11 2026 Ayman <doctorit9> - 1.0-3
- Require siraj-webapps (Qaf AI, Quran.com, Free Quran Education)

* Thu Dec 10 2026 Ayman <doctorit9> - 1.0-2
- Ship Siraj OS and third-party COPR .repo files in /etc/yum.repos.d/
- Manage os-release, fedora-release, and issue identity via package triggers
- Require siraj-logos, siraj-branding, siraj-configs, and siraj-prayertimeswidget

* Sun Dec 06 2026 Ayman <doctorit9> - 1.0-1
- Initial release package for Siraj Linux
