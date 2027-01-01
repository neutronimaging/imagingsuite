#!/usr/bin/env bash
# Writes conan.lock: the exact version and recipe revision of every Conan package of MuhRec and the Python wheels, for
# Linux, macOS and Windows (roadmap #D3, README.md: Fixed package versions). Conan uses the file by itself.
#
# Usage, from the imagingsuite folder:
#   bash tools/update_lockfile.sh                        newest versions that conanfile.py allows, for all packages
#   bash tools/update_lockfile.sh nicorelib niguilib     only for these packages, the others stay as they are
# Nothing is built. The script uses an empty Conan home, so packages and editables of yours do not change the result.
# Commit the changed conan.lock.
set -euo pipefail

profiles="linux_gcc_11_release macos_arm_clang_17_release windows_msvc_17_release windows_msvc_18_release"
new=conan.lock.new
CONAN_HOME=$(mktemp -d)
if command -v cygpath > /dev/null 2>&1; then CONAN_HOME=$(cygpath -m "$CONAN_HOME"); fi
export CONAN_HOME
trap 'rm -rf "$CONAN_HOME" "$new"' EXIT
rm -f "$new"
conan config install conan-config

if [ $# -gt 0 ]; then
    cp conan.lock "$new"
    for package in "$@"; do
        conan lock remove --lockfile="$new" --lockfile-out="$new" --requires="$package/*" --build-requires="$package/*"
    done
fi

# One after the other: each profile adds what it needs to the file
# (--build="*" builds nothing here, but Conan does not search the remotes for binaries, which takes many minutes)
for profile in $profiles; do
    for gui in True False; do       # MuhRec, Python wheels
        lockfile=
        if [ -f "$new" ]; then lockfile=$new; fi
        conan lock create . --profile:all "profiles/$profile" -o "&:gui=$gui" --build="*" \
              --lockfile="$lockfile" --lockfile-partial --lockfile-out="$new"
    done
done

mv "$new" conan.lock
git --no-pager diff --stat -- conan.lock
