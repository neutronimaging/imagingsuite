#!/usr/bin/env bash
# Loads MuhRec configuration files saved by earlier MuhRec versions, 4.2 and later (muhrec/configs/), and runs a short
# reconstruction of TestData's 04_ct5s375_128lines with each (roadmap #P0). The data, geometry and output fields
# are set on the command line, so each run uses the file's own processing chain, module libraries and parameters.
# A file passes when MuhRec exits with 0 and writes four finite slices, none of them constant (four, because the
# back-projector leaves the slices beyond a multiple of four empty, a known limitation; see README).
#
# usage: run_saved_configs.sh <MuhRec executable> <TestData folder> <work folder>
set -u
if [ $# -ne 3 ]; then
    echo "usage: $0 <MuhRec executable> <TestData folder> <work folder>" >&2
    exit 2
fi
muhrec=$1
testdata=$2
work=$3
here=$(cd "$(dirname "$0")" && pwd)
data="$testdata/2D/tiff/tomo/04_ct5s375_128lines"

native() {  # Windows programs need Windows paths
    if command -v cygpath > /dev/null 2>&1; then cygpath -m "$1"; else echo "$1"; fi
}

mkdir -p "$work"
work=$(cd "$work" && pwd)
nfail=0
for config in "$here"/muhrec/configs/*.xml; do
    name=$(basename "$config" .xml)
    out="$work/$name"
    rm -rf "$out"
    mkdir -p "$out"
    "$muhrec" -f "$(native "$config")" \
        "system:maxthreads=4" \
        "projections:dims=835 128" "projections:binning=1" "projections:margin=2" \
        "projections:firstindex=1" "projections:lastindex=375" "projections:projectionstep=1" \
        "projections:repeatline=false" "projections:scantype=sequential" "projections:imagetype=projections" \
        "projections:center=399.5" "projections:translation=false" "projections:tiltangle=0" \
        "projections:correcttilt=false" \
        "projections:filemask=ct5s_#####.tif" "projections:path=$(native "$data")/" \
        "projections:referencepath=$(native "$data")/" \
        "projections:obfilemask=ob_#####.tif" "projections:obfirstindex=1" "projections:obcount=10" \
        "projections:dcfilemask=dc_#####.tif" "projections:dcfirstindex=1" "projections:dccount=10" \
        "projections:roi=0 60 834 64" "projections:projroi=0 0 834 127" "projections:doseroi=10 10 50 50" \
        "projections:scanarc=0 360" "projections:rotate=imagerotatenone" "projections:flip=imageflipnone" \
        "matrix:dims=835 835 4" "matrix:rotation=0" "matrix:serialize=false" "matrix:path=$(native "$out")/" \
        "matrix:matrixname=slice_####.tif" "matrix:filetype=TIFFfloat" "matrix:firstindex=0" "matrix:useroi=false" \
        > "$out/muhrec.log" 2>&1
    status=$?
    if [ $status -eq 0 ] && "${PYTHON:-python3}" - "$(native "$out")" <<'PY'
import glob, sys
import numpy as np, tifffile
files = sorted(glob.glob(sys.argv[1] + "/slice_*.tif"))
vol = np.stack([tifffile.imread(f) for f in files]) if files else np.zeros((0,))
stds = [float(s.std()) for s in vol] if files else []
ok = len(files) == 4 and bool(np.isfinite(vol).all()) and min(stds) > 0
print(f"  slices {len(files)}, finite {bool(np.isfinite(vol).all()) if files else False}, std per slice {[round(s, 4) for s in stds]}")
sys.exit(0 if ok else 1)
PY
    then
        echo "PASS $name"
    else
        echo "FAIL $name (MuhRec exit code $status, log $out/muhrec.log)"
        tail -n 15 "$out/muhrec.log"
        nfail=$((nfail + 1))
    fi
done

echo "$nfail of $(ls "$here"/muhrec/configs/*.xml | wc -l | tr -d ' ') configurations failed"
[ $nfail -eq 0 ]
