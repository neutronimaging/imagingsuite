#!/usr/bin/env bash
# Installer smoke test (roadmap #P0): install MuhRec without a GUI from the installer CI just built, then run the
# MuhRec reconstruction baseline (run_muhrec_baseline.sh) with the installed program. This checks that the installer
# runs, that the installed application starts, loads a configuration and its module libraries, and reconstructs.
#
# Usage: smoke_test_installer.sh <installer> <install folder> <TestData folder> <work folder>
#   <installer>: the binarycreator output (Windows .exe, macOS .app bundle, Linux executable)
# Needs Python with numpy and tifffile (PYTHON, default python3); Linux needs QT_QPA_PLATFORM=offscreen.
set -u

installer=${1:?installer}
target=${2:?install folder}
testdata=${3:?TestData folder}
work=${4:?work folder}

here=$(cd "$(dirname "$0")" && pwd)
native() { if command -v cygpath > /dev/null 2>&1; then cygpath -w "$1"; else echo "$1"; fi; }

# The program inside a macOS .app bundle
if [ -d "$installer" ] && [ -d "$installer/Contents/MacOS" ]; then
    installer=$(ls "$installer"/Contents/MacOS/* | head -n 1)
fi
chmod +x "$installer" 2> /dev/null || true

rm -rf "$target"
mkdir -p "$work"
log="$work/installer.log"

echo "Installing: $installer -> $target"
if [ "$(uname -s)" = Darwin ]; then echo "Architectures of the installer program: $(lipo -archs "$installer")"; fi
"$installer" --root "$(native "$target")" --accept-licenses --default-answer --confirm-command install > "$log" 2>&1
status=$?
echo "Installer exit code: $status (log: $log)"
if [ $status -ne 0 ]; then
    echo "--- error lines ---"
    grep -inE "error|failed|cannot" "$log" | head -n 20
    echo "--- last lines ---"
    tail -n 40 "$log"
    exit 1
fi

case "$(uname -s)" in
    MINGW*|MSYS*|CYGWIN*) program="$target/MuhRecCLI.exe" ;;
    Darwin)               program="$target/MuhRec.app/Contents/MacOS/MuhRec" ;;
    *)                    program="$target/bin/MuhRec" ;;
esac
if [ ! -x "$program" ]; then
    echo "FAIL: the installation has no $program; installed files:"
    find "$target" -maxdepth 3 | head -n 60
    exit 1
fi

# The core and GUI libraries the installation ships (from the NICoreLib and NIGUILib packages; roadmap #P1, #P2)
echo "Core and GUI libraries in the installation:"
for lib in kipl ModuleConfig ReaderConfig ImagingAlgorithms AdvancedFilters ImagingQAAlgorithms \
           QtAddons QtImaging QtModuleConfigure ReaderGUI; do
    found=$(find "$target" \( -name "lib$lib.so*" -o -name "lib$lib.dylib" -o -name "$lib.dll" \) | sed "s#^$target/##" | sort | tr '\n' ' ')
    echo "  $lib: ${found:-not found}"
done

# The licence texts of the third-party software in the installation (licences/README.md)
"${PYTHON:-python3}" "$(native "$here/../../tools/check_licences.py")" "$(native "$target")" || exit 1

# macOS: the oldest macOS the installation runs on (for the release notes)
if [ "$(uname -s)" = Darwin ]; then
    echo "Minimum macOS per number of installed binaries:"
    find "$target" -type f \( -name '*.dylib' -o -perm -u+x \) -exec otool -l {} \; 2> /dev/null | awk '$1 == "minos" {print $2}' | sort -V | uniq -c
fi

bash "$here/run_muhrec_baseline.sh" "$program" "$testdata" "$work"
