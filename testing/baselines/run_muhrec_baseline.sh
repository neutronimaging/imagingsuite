#!/usr/bin/env bash
# MuhRec regression baseline (roadmap #P0): reconstruct TestData's 04_ct5s375_128lines with the configuration in
# muhrec/muhrec_04_ct5s375.xml and compare the slices with the reference volume in TestData.
#
# Usage: run_muhrec_baseline.sh <MuhRec executable> <TestData folder> <work folder>
#   macOS, Linux: the MuhRec application in CLI mode (MuhRec -f <config>); Linux needs QT_QPA_PLATFORM=offscreen
#   Windows:      MuhRecCLI.exe (applications/CLI/muhrecCLI)
# Needs Python with numpy and tifffile (PYTHON, default python3).
#
# The reference was reconstructed on macOS arm64 (see TestData/baselines/muhrec/04_ct5s375_128lines/README.md).
# Tolerances: on macOS the result is bitwise identical between runs and for 1, 4 and 8 threads. The smallest real
# changes measured there give max |difference| 0.05 (filter cutoff 0.5 -> 0.49) and rms / std(reference) 0.1
# (centre 399.5 -> 399.6); the tolerances below are 10 and 100 times smaller.
set -u

muhrec=${1:?MuhRec executable}
testdata=${2:?TestData folder}
work=${3:?work folder}

MAX_ABS=0.005
RMS_REL=0.001
# The reference covers slices 60-66, cropped to rows and columns 200-639 (the sample).
CROP="200 640 200 640"

here=$(cd "$(dirname "$0")" && pwd)
data="$testdata/2D/tiff/tomo/04_ct5s375_128lines"
reference="$testdata/baselines/muhrec/04_ct5s375_128lines/reference.tif"
config="$here/muhrec/muhrec_04_ct5s375.xml"
out="$work/muhrec_04_ct5s375"

rm -rf "$out"
mkdir -p "$out"

# MuhRec reads native paths; convert Git Bash paths (/d/a/...) on Windows.
native() { if command -v cygpath > /dev/null 2>&1; then cygpath -m "$1"; else echo "$1"; fi; }

echo "Running: $muhrec -f $config"
"$muhrec" -f "$(native "$config")" \
    "projections:path=$(native "$data")/" \
    "projections:referencepath=$(native "$data")/" \
    "matrix:path=$(native "$out")/" > "$work/muhrec_04_ct5s375.log" 2>&1
status=$?
echo "MuhRec exit code: $status (log: $work/muhrec_04_ct5s375.log)"
if [ $status -ne 0 ]; then
    tail -n 40 "$work/muhrec_04_ct5s375.log"
    exit 1
fi

# shellcheck disable=SC2086
"${PYTHON:-python3}" "$here/compare_volume.py" "$out" "$reference" --crop $CROP --max-abs "$MAX_ABS" --rms-rel "$RMS_REL"
