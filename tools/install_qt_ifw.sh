#!/usr/bin/env bash
# Downloads the Qt Installer Framework that CI builds the MuhRec installers with (roadmap #D2).
#
# Usage: install_qt_ifw.sh <folder>
#   Unpacks the package for this system; the programs are in <folder>/bin.
#
# install-qt-action (aqtinstall 3.3) finds only version 4.7: Qt has the newer ones in another folder of its server
# (online/qtsdkrepository/<os>/ifw). The macOS package is universal, so the installers run on Apple Silicon without
# Rosetta; those of 4.7 were Intel programs.
#
# New version: package names from <server>/<os>/ifw/tools_ifw_<version>/Updates.xml, checksums from <package>.sha256.
set -euo pipefail

target=${1:?folder}
server=https://download.qt.io/online/qtsdkrepository

case "$(uname -s)" in
    Darwin)
        package=mac_x64/ifw/tools_ifw_411/qt.tools.ifw.411/4.11.1-0-202612161302ifw-mac-universal.7z
        sha256=620966823f0bc4bdb657b906b75d4c6e1991161d17ff57d3e95fe31d2bc18fe0 ;;
    Linux)
        package=linux_x64/ifw/tools_ifw_411/qt.tools.ifw.411/4.11.1-0-202612021339ifw-linux-x64.7z
        sha256=99da2da1ea1ada93e2e7229007b78a5bb4b9015c0a2f17bf6aa72e957114e044 ;;
    MINGW*|MSYS*|CYGWIN*)
        package=windows_x86/ifw/tools_ifw_411/qt.tools.ifw.411/4.11.1-0-202612021339ifw-win-x64.7z
        sha256=f97a2911755d0d7022e12b1e87eafa130e4a22ab3bacbc49d47b314e89983b6f ;;
    *)
        echo "No Qt Installer Framework package for $(uname -s)" >&2; exit 1 ;;
esac

mkdir -p "$target"
cd "$target"
archive=qt-ifw.7z
echo "Downloading $server/$package"
curl --fail --silent --show-error --location --retry 5 --retry-delay 5 --connect-timeout 30 --output "$archive" "$server/$package"

if command -v sha256sum > /dev/null 2>&1; then actual=$(sha256sum "$archive"); else actual=$(shasum -a 256 "$archive"); fi
actual=${actual%% *}
if [ "$actual" != "$sha256" ]; then
    echo "Wrong checksum of $package: $actual, expected $sha256" >&2
    rm -f "$archive"
    exit 1
fi

if command -v 7z > /dev/null 2>&1; then 7z x -y "$archive" > /dev/null; else cmake -E tar xf "$archive"; fi
rm -f "$archive"

program=$(ls bin/binarycreator bin/binarycreator.exe 2> /dev/null | head -n 1 || true)
if [ -z "$program" ]; then
    echo "The package has no bin/binarycreator; unpacked files:" >&2
    ls -R . | head -n 40 >&2
    exit 1
fi
chmod +x bin/*
echo "Qt Installer Framework: $target/$program"
