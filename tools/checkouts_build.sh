#!/usr/bin/env bash
# Builds imagingsuite with local checkouts of NICoreLib and NIGUILib instead of the released packages (roadmap #D5,
# README.md: Working on NICoreLib or NIGUILib at the same time) and checks that MuhRec got their libraries.
#
# Usage, from the imagingsuite folder:
#   tools/checkouts_build.sh <profile> [<NICoreLib> [<NIGUILib>]]    e.g. profiles/linux_gcc_11_release
#   tools/checkouts_build.sh --check   [<NICoreLib> [<NIGUILib>]]    only the check of the libraries
# The checkouts are ../NICoreLib and ../NIGUILib by default. Needs QTPATH and the remotes of conan-config. Afterwards the
# checkouts are no longer registered, so the next `conan build .` uses the released packages again.
set -euo pipefail

profile=${1:?profile or --check}
nicorelib=${2:-../NICoreLib}
niguilib=${3:-../NIGUILib}
version=4.999.0      # above every release, inside the version ranges of conanfile.py

# check_libraries <project> <its build folder> <library>...: MuhRec's copies are the files built in the checkout.
# (Run before patchelf, windeployqt or macdeployqt, which change the copies.)
check_libraries() {
    local project=$1 build=$2 name from to; shift 2
    for name in "$@"; do
        case "$(uname -s)" in
            Darwin) from=$build/Release/lib/lib$name.dylib
                    to=../build-imagingsuite/Release/MuhRec.app/Contents/Frameworks/lib$name.dylib ;;
            Linux)  from=$build/Release/lib/lib$name.so
                    to=../build-imagingsuite/Release/lib/lib$name.so ;;
            *)      from=$build/bin/Release/$name.dll
                    to=../build-imagingsuite/bin/Release/$name.dll ;;
        esac
        if cmp "$from" "$to"; then
            echo "$name: from the $project checkout"
        else
            echo "$name: NOT the library of the $project checkout"; wrong=1
        fi
    done
}

check() {
    wrong=0
    check_libraries NICoreLib "$nicorelib/../build-NICoreLib" kipl ModuleConfig ReaderConfig ImagingAlgorithms \
                    AdvancedFilters ImagingQAAlgorithms
    check_libraries NIGUILib "$niguilib/../build-NIGUILib" QtAddons QtImaging QtModuleConfigure ReaderGUI
    if [ $wrong != 0 ]; then echo "FAIL: MuhRec does not have all libraries of the checkouts"; return 1; fi
    echo "PASS: MuhRec has the libraries of the checkouts"
}

if [ "$profile" = --check ]; then check; exit; fi

profile=$(cd "$(dirname "$profile")" && pwd)/$(basename "$profile")
if command -v cygpath > /dev/null 2>&1; then profile=$(cygpath -m "$profile"); fi

unregister() {
    conan editable remove "$nicorelib" > /dev/null 2>&1 || true
    conan editable remove "$niguilib" > /dev/null 2>&1 || true
}
trap unregister EXIT
unregister
conan editable add "$nicorelib" --version $version
conan editable add "$niguilib" --version $version

for checkout in "$nicorelib" "$niguilib"; do
    echo "=== $checkout: $(git -C "$checkout" log --oneline -1)"
    (cd "$checkout" && conan build . --version $version --profile:all "$profile" --build=missing)
done
echo "=== imagingsuite: $(git log --oneline -1)"
# --lockfile="": without conan.lock, which has the released versions
conan build . --profile:all "$profile" --build=missing --lockfile=""
check
