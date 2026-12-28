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

## Saved MuhRec configurations

Configuration files saved by earlier MuhRec versions must keep loading, with their module libraries
(`muhrec/configs/`). The configuration format changed with MuhRec 4.2; earlier files are not supported and not
tested. The set holds the default configurations MuhRec shipped for Linux, macOS and Windows, one per release in which
they changed (4.4.1 to 4.5.1 ship the same files):

| file | release | taken from | blob |
|---|---|---|---|
| `v4.2_defaults_linux.xml` | v4.2 | `applications/muhrec/Resources/defaults_linux.xml` | `2602d3ef16cb` |
| `v4.2_defaults_mac.xml` | v4.2 | `applications/muhrec/Resources/defaults_mac.xml` | `1e82410a8bb0` |
| `v4.2_defaults_windows.xml` | v4.2 | `applications/muhrec/Resources/defaults_windows.xml` | `31649489627f` |
| `v4.3-pre_defaults_linux.xml` | v4.3-pre | `applications/muhrec/Resources/defaults_linux.xml` | `4d297f6dcd32` |
| `v4.3-pre_defaults_mac.xml` | v4.3-pre | `applications/muhrec/Resources/defaults_mac.xml` | `551b489358e8` |
| `v4.3-pre_defaults_windows.xml` | v4.3-pre | `applications/muhrec/Resources/defaults_windows.xml` | `d4e1428da1d6` |
| `v4.4_defaults_linux.xml` | v4.4 | `applications/muhrec/Resources/defaults_linux.xml` | `e29643842078` |
| `v4.4_defaults_mac.xml` | v4.4 | `applications/muhrec/Resources/defaults_mac.xml` | `df136eca3050` |
| `v4.4_defaults_windows.xml` | v4.4 | `applications/muhrec/Resources/defaults_windows.xml` | `01e3340ef6c8` |
| `v4.4.1_defaults_linux.xml` | v4.4.1 | `applications/muhrec/Resources/defaults_linux.xml` | `ab33ac6a93ed` |
| `v4.4.1_defaults_mac.xml` | v4.4.1 | `applications/muhrec/Resources/defaults_mac.xml` | `b88ad38792b4` |
| `v4.4.1_defaults_windows.xml` | v4.4.1 | `applications/muhrec/Resources/defaults_windows.xml` | `2101dac3a454` |

`run_saved_configs.sh` (CI step *Saved MuhRec configurations*, after the MuhRec baseline) loads each file unchanged
and sets only the data, geometry and output fields on the command line (`group:var=value`), pointing to
`04_ct5s375_128lines`. Each run reconstructs 4 slices with the file's own processing chain, module libraries and
parameters; a file passes when MuhRec exits with 0 and every slice is finite and not constant. The results are not
compared with a reference: the files use different processing chains. Checked locally: an unknown active module or
a missing module library fails the file; an unknown module that is switched off (`<active>false</active>`) does not,
because MuhRec does not create inactive modules in CLI mode.

Why 4 slices: the back-projector processes slices in groups of 4 (one SSE register) and leaves the slices beyond the
last multiple of 4 empty (zeros). This is a known limitation; the fix is postponed. The reference volume of the MuhRec
baseline above has 7 slices, of which the last 3 are empty, so that baseline checks 4 slices; when the limitation is
fixed, those slices change and the reference must be renewed.

## Installer smoke test

`smoke_test_installer.sh` runs after the installers are created (step *Installer smoke test*, after *Upload
installers*, so a failing installer is still uploaded). It installs MuhRec without a GUI
(`<installer> --root <folder> --accept-licenses --default-answer --confirm-command install`) and runs the MuhRec
baseline above with the installed program: `MuhRecCLI.exe` on Windows, `MuhRec.app/Contents/MacOS/MuhRec` on macOS,
`bin/MuhRec` on Linux. It checks that the installer runs and that the installed application starts, loads the
configuration and its module libraries and reconstructs the same volume.

The build's binaries have absolute rpaths into the Conan cache and the Qt installation, so on the CI runner a
library missing from the installer would still be found there. The CI step therefore renames `CONAN_HOME` and the Qt
folder (`QTPATH`) during the smoke test and puts them back afterwards: the installed program can only load what the
installer ships (roadmap #P1, "installers ship the NICoreLib shared libraries"). The script lists the core libraries
it finds in the installation (kipl, ModuleConfig, ReaderConfig, ImagingAlgorithms, AdvancedFilters,
ImagingQAAlgorithms).

Without the Qt installation, MuhRec needs the `offscreen` platform plugin from the installation (the smoke test sets
`QT_QPA_PLATFORM=offscreen`). The installers ship it on Linux (`conanfile.py`, next to `xcb`) and macOS (copied into
`MuhRec.app/Contents/PlugIns/platforms` after `macdeployqt`, which deploys only `cocoa`); this also makes `MuhRec -f`
work on machines without a display. Found by the first run of this check (pull request #878): before, `offscreen` came
from the Qt installation on the runner.

On macOS the script prints the architectures of the installer program. With Qt Installer Framework 4.7 (until MuhRec 4.6.1)
it was x86_64 and needed Rosetta on Apple Silicon; with 4.11 it is universal (`tools/install_qt_ifw.sh`). CI signs it ad hoc
after `binarycreator`; otherwise the installation stops with exit code 137 (killed, invalid signature).

Without a GUI the installer uses the default choices of its shortcut pages (`QtInstaller/packages/core/meta/installscript.js`):
on Windows a desktop and a Start-menu shortcut, on Linux desktop entries and links in `~/.local/bin`, no links in
`/usr/local/bin`. Before this was handled, a headless install stopped with `Unknown method return type: QWidget*`
(Linux and Windows, first CI run of pull request #869).
In the second run the files unpacked but the shortcut step failed: on Linux `~/.local/share/applications` did not
exist (`CreateDesktopEntry` does not create it), on Windows the Start-menu path was doubled
(`@UserStartMenuProgramsPath@/@StartMenuDir@`, where `@StartMenuDir@` is already the full path). The script now creates
the missing folders and uses `@StartMenuDir@/MuhRec.lnk`.
