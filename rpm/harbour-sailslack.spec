
Name:       harbour-sailslack

# >> macros
# << macros

Summary:    Unofficial Slack client for Sailfish OS
Version:    0.3.1
Release:    1
Group:      Network
License:    GPLv3
URL:        https://github.com/danvratil/harbour-sailslack
Source0:    %{name}-%{version}.tar.bz2
%if 0%{?_chum}
# The Slack client id and secret, see README.md; a file of the OBS package, not in git
Source1:    slack.conf
%endif
Requires:   sailfishsilica-qt5 >= 0.10.9
# The sign-in page
Requires:   sailfish-components-webview-qt5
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
Sailslack is an unofficial Slack client for Sailfish OS. Read and write messages in channels and direct chats,
reply in threads, and upload pictures. It is not made or supported by Slack Technologies.

# Metadata for SailfishOS:Chum, without empty lines, see
# https://github.com/sailfishos-chum/main/blob/main/Metadata.md
%if 0%{?_chum}
Title: Sailslack
Type: desktop-application
DeveloperName: Daniel Vrátil
Categories:
 - Network
 - InstantMessaging
AIRating: C
AINote: The port to shared platform components and later fixes were mostly written with Claude
Custom:
  Repo: https://github.com/danvratil/harbour-sailslack
PackageIcon: https://raw.githubusercontent.com/danvratil/harbour-sailslack/master/icons/svg/harbour-sailslack.svg
Links:
  Homepage: https://github.com/danvratil/harbour-sailslack
  Bugtracker: https://github.com/danvratil/harbour-sailslack/issues
%endif

%prep
%setup -q -n %{name}-%{version}
%if 0%{?_chum}
cp %{SOURCE1} slack.conf
%endif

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
%{_bindir}/%{name}
%{_datadir}/%{name}
%{_datadir}/applications/%{name}.desktop
%{_datadir}/icons/hicolor/*/apps/%{name}.png
# >> files
# << files
