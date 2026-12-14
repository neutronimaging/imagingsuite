#!/usr/bin/env python3
"""Compare a reconstructed slice stack with a reference volume (regression baseline, roadmap #P0).

The slices (slice_*.tif, float) are read in name order, cropped and compared with the reference (a multi-page float
TIFF). The test fails if the shapes differ or a difference exceeds a tolerance:

* max |difference|                          <= --max-abs
* rms(difference) / std(reference)          <= --rms-rel

Measured values are printed as "[measured]" lines. Needs numpy and tifffile.
"""
import argparse
import glob
import os
import sys

import numpy as np
import tifffile


def main() -> int:
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("slices", help="folder with the reconstructed slice_*.tif files")
    p.add_argument("reference", help="reference volume, multi-page float TIFF")
    p.add_argument("--crop", type=int, nargs=4, metavar=("Y0", "Y1", "X0", "X1"), default=None,
                   help="crop the slices to [Y0:Y1, X0:X1] (Python slicing, end excluded) before comparing")
    p.add_argument("--max-abs", type=float, required=True, help="tolerance for max |difference|")
    p.add_argument("--rms-rel", type=float, required=True, help="tolerance for rms(difference) / std(reference)")
    a = p.parse_args()

    files = sorted(glob.glob(os.path.join(a.slices, "slice_*.tif")))
    if not files:
        print(f"FAIL: no slice_*.tif in {a.slices}")
        return 1
    vol = np.stack([tifffile.imread(f) for f in files]).astype(np.float64)
    if a.crop:
        y0, y1, x0, x1 = a.crop
        vol = vol[:, y0:y1, x0:x1]
    ref = tifffile.imread(a.reference).astype(np.float64)

    print(f"slices:    {len(files)} files ({os.path.basename(files[0])} ... {os.path.basename(files[-1])}), "
          f"compared shape {vol.shape}")
    print(f"reference: {a.reference}, shape {ref.shape}, min {ref.min():.6g}, max {ref.max():.6g}, "
          f"std {ref.std():.6g}")
    if vol.shape != ref.shape:
        print(f"FAIL: shape {vol.shape} differs from the reference {ref.shape}")
        return 1
    if not np.all(np.isfinite(vol)):
        print("FAIL: the reconstruction contains NaN or Inf")
        return 1

    d = vol - ref
    max_abs = float(np.abs(d).max())
    rms_rel = float(np.sqrt(np.mean(d * d)) / ref.std())
    identical = bool(np.array_equal(vol.astype(np.float32), ref.astype(np.float32)))
    print(f"[measured] bitwise identical: {identical}")
    print(f"[measured] max |difference| = {max_abs:.6g} (tolerance {a.max_abs:g})")
    print(f"[measured] rms(difference) / std(reference) = {rms_rel:.6g} (tolerance {a.rms_rel:g})")

    ok = max_abs <= a.max_abs and rms_rel <= a.rms_rel
    print("PASS" if ok else "FAIL: difference above tolerance")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
