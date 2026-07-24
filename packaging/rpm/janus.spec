Name:           janus
Version:        0.5.9
Release:        1%{?dist}
Summary:        High-Performance Native C++20 / Qt6 Duplicate Photo Finder
License:        MIT
URL:            https://codeberg.org/leocorx/janus
Vendor:         VDP Group

Requires:       qt6-qtbase, qt6-qtbase-gui

%description
Janus is an ultra-fast desktop application designed for scanning,
visually comparing, deduplicating, and hard-linking duplicate photos
across Linux and Windows systems with minimal memory usage and zero user interface lag.

%files
/usr/bin/janus
/usr/share/applications/janus.desktop
/usr/share/pixmaps/janus.png
