Name:           siraj-release
Version:        1.0
Release:        1%{?dist}
Summary:        Siraj Linux release and identity files
License:        GPL-3.0-or-later
BuildArch:      noarch

%description
Core release and identity configuration files for Siraj Linux,
a Fedora-based distribution tailored for Arab and Muslim users.

%install
mkdir -p %{buildroot}%{_sysconfdir}
cat << 'EOF' > %{buildroot}%{_sysconfdir}/siraj-release
Siraj Linux 1.0 (Noor)
EOF

%files
%{_sysconfdir}/siraj-release

%changelog
* Sun Dec 06 2026 Ayman <doctorit9> - 1.0-1
- Initial release package for Siraj Linux
