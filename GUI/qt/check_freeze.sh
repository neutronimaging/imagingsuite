#!/usr/bin/env bash
# GUI/qt is frozen: QtAddons, QtImaging, QtModuleConfigure and ReaderGUI are developed in NIGUILib
# (https://github.com/neutronimaging/NIGUILib), which was imported from the commit below. This script fails if the
# library sources differ from that commit. Not compared: the CMakeLists.txt files (the builds differ).
# NIGUILib itself has changed since the import, so the two copies are not compared with each other.
# Needs the git history (CI: fetch-depth 0). Usage: GUI/qt/check_freeze.sh
set -eu
import=1999e63d96c8813e9adcfb721e766b50e18aa54a
cd "$(git rev-parse --show-toplevel)"

paths=(GUI/qt/QtAddons GUI/qt/QtImaging GUI/qt/QtModuleConfigure GUI/qt/ReaderGUI ':(exclude)GUI/qt/*/CMakeLists.txt')
changed=$(git diff --name-status "$import" -- "${paths[@]}")
if [ -n "$changed" ]; then
    echo "$changed"
    echo "GUI/qt is frozen: the files above differ from $import. Make GUI library changes in NIGUILib; imagingsuite"
    echo "gets them through the package (conanfile.py option niguilib). See README.md, Qt GUI libraries from NIGUILib."
    exit 1
fi
echo "GUI/qt matches $import (CMakeLists.txt not compared)"
