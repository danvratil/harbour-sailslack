
Name:       harbour-sailslack

# >> macros
# << macros

Summary:    Unoffical Slack client for Sailfish
Version:    0.3.1
Release:    1
Group:      Network
License:    GPLv3
URL:        https://github.com/danvratil/harbour-sailslack
Source0:    %{name}-%{version}.tar.bz2
Requires:   sailfishsilica-qt5 >= 0.10.9
BuildRequires:  cmake
BuildRequires:  pkgconfig(sailfishapp) >= 1.0.2
BuildRequires:  pkgconfig(Qt5Core)
BuildRequires:  pkgconfig(Qt5Qml)
BuildRequires:  pkgconfig(Qt5Quick)
BuildRequires:  pkgconfig(Qt5WebSockets)
BuildRequires:  pkgconfig(Qt5Concurrent)
BuildRequires:  pkgconfig(connman-qt5)
BuildRequires:  qt5-qttools-linguist
BuildRequires:  pkgconfig(qt5embedwidget)
BuildRequires:  pkgconfig(Qt5DBus)
BuildRequires:  pkgconfig(nemonotifications-qt5) >= 1.0.4
BuildRequires:  desktop-file-utils

%description
Sailslack is an unoffical Slack client for Sailfish


%prep
%setup -q -n %{name}-%{version}

# >> setup
# << setup

%build
# >> build pre
# << build pre

cmake \
    -DCMAKE_INSTALL_PREFIX:PATH='/usr' \
    -DFLAVOR=silica \
    .

cmake --build "." %{?_smp_mflags} --verbose

# >> build post
# << build post

%install
rm -rf %{buildroot}
# >> install pre
# << install pre
DESTDIR=%{buildroot} cmake --install .

# >> install post
# << install post

desktop-file-install --delete-original       \
  --dir %{buildroot}%{_datadir}/applications             \
   %{buildroot}%{_datadir}/applications/*.desktop

%files
%defattr(-,root,root,-)
%{_bindir}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
# >> files
# << files
