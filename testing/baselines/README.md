# Regression baselines

End-to-end checks that compare what the applications produce with saved reference results (roadmap #P0). They run in
the CI workflow *Build MuhRec on multiple platforms* after the unit tests; the reference data are in
[TestData](https://github.com/neutronimaging/TestData) under `baselines/`.

CI checks out TestData at the commit in `testing/TESTDATA_REF` (both workflows, *Build MuhRec on multiple platforms*
and *Build pymuhrec wheels*), so a change in TestData reaches CI only through a pull request here. To move the pin:
merge the change in TestData, put the new commit of TestData's `master` into `testing/TESTDATA_REF` and open a pull
request; its CI runs the unit tests and baselines against the new data. Locally, check out the same commit in
`../TestData` (`git -C ../TestData checkout $(cat testing/TESTDATA_REF)`).

KipTool and nGITool have no baselines: both are outdated and not tested.

## MuhRec reconstruction

`run_muhrec_baseline.sh` reconstructs `TestData/2D/tiff/tomo/04_ct5s375_128lines` (375 projections over 360°,
835×128 pixels, 10 open beam and 10 dark current images) with `muhrec/muhrec_04_ct5s375.xml`:

- preprocessing modules `FullLogNorm`, `MorphSpotClean`, `WaveletRingClean` (`StdPreprocModules`), back-projector
  `MultiProjBPparallel` (`StdBackProjectors`): the module libraries are loaded at run time, as in the installed
  application;
- centre 399.5, slices 60–66 (7 slices of 834×834), float TIFF output;
- the slices are cropped to rows and columns 200–639 (the sample) and compared with
  `TestData/baselines/muhrec/04_ct5s375_128lines/reference.tif` by `compare_volume.py`.

The program is `MuhRec -f <config>` on macOS and Linux and `MuhRecCLI.exe -f <config>` on Windows. Paths are set on the
command line (`projections:path=…`, `matrix:path=…`), so the configuration contains none.

Tolerances (in `run_muhrec_baseline.sh`): max |difference| ≤ 0.005 and rms(difference) / std(reference) ≤ 0.001. On
macOS the result is bitwise identical between runs and for 1, 4 and 8 threads; the smallest real changes measured
there (filter cutoff 0.5 → 0.49, centre 399.5 → 399.6) give 0.05 and 0.1, ten and a hundred times the tolerances.

Run it locally (Python with numpy and tifffile):

```bash
bash testing/baselines/run_muhrec_baseline.sh \
    ../build-imagingsuite/Release/MuhRec.app/Contents/MacOS/MuhRec ../TestData /tmp/baseline
```

To renew the reference after an intended change, reconstruct with the same command, crop the slices to `[200:640,
200:640]`, save them as one multi-page float32 TIFF and replace the file in TestData (with a note in its README).

## Installer smoke test

`smoke_test_installer.sh` runs after the installers are created (step *Installer smoke test*, after *Upload
installers*, so a failing installer is still uploaded). It installs MuhRec without a GUI
(`<installer> --root <folder> --accept-licenses --default-answer --confirm-command install`) and runs the MuhRec
baseline above with the installed program: `MuhRecCLI.exe` on Windows, `MuhRec.app/Contents/MacOS/MuhRec` on macOS,
`bin/MuhRec` on Linux. It checks that the installer runs and that the installed application starts, loads the
configuration and its module libraries and reconstructs the same volume.

The macOS ARM64 installer program is x86_64 (seen in the installer of master run 49373966650; the cause, probably the
Qt Installer Framework 4.7 build, is to be confirmed): on Apple Silicon it needs Rosetta.

Without a GUI the installer uses the default choices of its shortcut pages (`QtInstaller/packages/core/meta/installscript.js`):
on Windows a desktop and a Start-menu shortcut, on Linux desktop entries and links in `~/.local/bin`, no links in
`/usr/local/bin`. Before this was handled, a headless install stopped with `Unknown method return type: QWidget*`
(Linux and Windows, first CI run of pull request #869).
In the second run the files unpacked but the shortcut step failed: on Linux `~/.local/share/applications` did not
exist (`CreateDesktopEntry` does not create it), on Windows the Start-menu path was doubled
(`@UserStartMenuProgramsPath@/@StartMenuDir@`, where `@StartMenuDir@` is already the full path). The script now creates
the missing folders and uses `@StartMenuDir@/MuhRec.lnk`.
