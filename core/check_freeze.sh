#!/usr/bin/env bash
# core/ is frozen: it mirrors NICoreLib (https://github.com/neutronimaging/NICoreLib) at the commit in
# core/NICORELIB_REF. This script fails if kipl/, algorithms/ or modules/ differ from that NICoreLib checkout.
# Not compared: the UnitTests/ folders (Qt Test here, GoogleTest in NICoreLib), the CMakeLists.txt files (the two
# builds differ), dotfiles, and NICoreLib's algorithms/pyimgalg and algorithms/pyadvancedfilters: the Python modules are
# in package/bindings/ here.
#
# Usage: core/check_freeze.sh <imagingsuite core dir> <NICoreLib checkout>
set -u
core=${1:?core directory}
nicorelib=${2:?NICoreLib checkout}

exclude=(-x UnitTests -x CMakeLists.txt -x '.*' -x pyimgalg -x pyadvancedfilters)

status=0
for top in kipl algorithms modules; do
    if ! diff -rq "${exclude[@]}" "$core/$top" "$nicorelib/$top"; then
        status=1
    fi
done

if [ $status -ne 0 ]; then
    cat <<MSG

core/ differs from NICoreLib $(cat "$core/NICORELIB_REF" 2>/dev/null) (listed above).
core/ is frozen: library changes go to NICoreLib first. To port merged NICoreLib changes, copy the files from
NICoreLib and set core/NICORELIB_REF to the NICoreLib commit they come from. See core/README.md.
MSG
    for top in kipl algorithms modules; do
        diff -ru "${exclude[@]}" "$core/$top" "$nicorelib/$top"
    done | head -n 300
else
    echo "core/ matches NICoreLib $(cat "$core/NICORELIB_REF" 2>/dev/null) (UnitTests/, CMakeLists.txt, dotfiles and the Python modules not compared)"
fi
exit $status
