# Release history
Releases 4.1 to 4.5.1 are described on https://github.com/neutronimaging/imagingsuite/releases.

## Unreleased
**Repeat reconstructions of golden ratio scans made with "Skip projections" or "Drop projections"** (4.4.2 to 4.7.0). Every
second projection was left out, and the numbers in the skip list were not used. Now only the projections in the list are
left out.

1. The program no longer hangs with "All projections" if the skip list still has numbers from earlier.
2. Skip list: if the last projection is in the list, the projection after it is not read any more. This includes golden ratio
   scans with "Drop projections": the last index is the last file, as in sequential scans. Numbers outside a
   sequential scan do not change its angles any more.
3. The margin is read from the configuration file. Before, the value was always 2 after loading; the default settings
   have 5.
4. Numbers in the configuration file are read back exactly (the center 1023.456 became 1023.46). Empty paths stay empty,
   and paths and file names can have characters such as `&` and `<`.
5. MuhRec no longer crashes at the start when the sample, operator or instrument name was empty, or had an `&`, in the last
   reconstruction (NICoreLib 4.8.1). With version 4.7.0 or older, delete the file `.imagingtools/CurrentRecon.xml` in the home
   folder to start MuhRec again.
6. The median filter no longer crashes with images smaller than the filter (#422, NICoreLib 4.8.0).

## Release note MuhRec 4.7.0 - January 2027
This release corrects the back-projectors for parallel beam and the center of rotation. **The results change:** gray values
with parallel beam are higher, and centers from the center dialog are 0.5 pixels lower. Repeat reconstructions made with
- parallel beam and tilt correction,
- `MultiProjBP` (not the default) with a number of slices in a block that is not a multiple of 4, see 9 below,
- ISSfilter with automatic scaling on Linux or Windows, see 5 below.

### Changed gray values
**Reconstructions with parallel beam have higher gray values than before, about 6.7 % with the default settings.** The
back-projectors `MultiProjBPparallel`, `MultiProjBP` and `NNMultiProjBP` did not use the last projection of each full buffer
(#4): with the default `ProjectionBufferSize` of 16 every 16th projection was missing, and the attenuation coefficients were
too low. With a buffer of N projections the values were lower by about 1/N. Now all projections are used, the result does not
depend on the buffer size, and there is slightly less noise. Do not compare gray values of reconstructions made before and
after this change without taking this into account. Cone beam reconstructions (FDK) are not affected.

**Reconstructions with parallel beam and tilt correction were wrong and should be repeated** (seen in the code of 4.4.2
to 4.6.1). The correction was only right in the first few slices of each block. In the other slices the axis was moved
by up to twice the correct distance and jumped at each pixel, which blurs the slices. With `NNMultiProjBP` the
correction was the same for all slices of a block. Now every slice has its own position of the axis, and the result does
not depend on the size of the blocks. Back-projection with tilt correction takes longer than before (measured on a Mac with the
default back-projector: 1.2 to 1.8 times). The angle from the center dialog with the method "Least square" has the right sign
and does not have to be changed (but see 7 below if it was set by hand). Cone beam reconstructions (FDK) have their own
tilt correction, which was not changed.

### Changed center of rotation
**The center dialog gives centers that are 0.5 pixels lower than before with the method "Least square".** The old value was
0.5 pixels too high for all back-projectors, parallel and cone beam. The method "Correlation" gave the mirrored center and an
angle with the wrong sign; both are right now. Stored configurations keep their center: find it again to get the better
value, or subtract 0.5 if it came from "Least square" and was not changed by hand. If you always corrected the center by
hand, do not do it any more. The same applies to `TomoCenter` in Python.

### Fixed issues
1. MuhRec no longer hangs on a projection without signal (open beam correction with logarithm, all pixels invalid). It
   writes a warning to the log.
2. SortSpotClean with several threads sometimes stopped with "solve(): solution not found" on Windows. It is also faster.
3. FullNorm with dark current but without open beam images stopped with an error. It also did not notice open beam images
   of the wrong size if there was no dark current.
4. FullLogNorm with look-up table (`uselut`, off by default) gives the same result as without. Before, pixels without
   signal were not 0, values were rounded to integers and cut at 65535, and without open beam images the gray values were
   relative to the dose of the first projection.
5. ISSfilter with automatic scaling could scale projections back with the values of another projection on Linux and
   Windows: wrong gray values, different in each run.
6. Without circular mask, the last row of the slices was 0 with threads (always on Mac, on Linux and Windows with the
   threading method "STL").
7. The main window drew the tilted axis on the projection leaning to the wrong side. If you set the tilt angle by this line,
   change its sign. Angles from the center dialog are not affected by this.
8. The parallel beam back-projectors gave wrong slices or crashed with a `ProjectionBufferSize` above 1024 in scans with more
   than 1024 projections, and crashed with a `SliceBlock` well above 8192. Any size works now, but a buffer of more than 256
   projections is not useful: it is for better use of the cache.
9. `MultiProjBP` without tilt correction gave wrong values in all slices of a block if its number of slices is not a multiple
   of 4, usually the last block of a scan. Repeat reconstructions made with this back-projector if this is the case. The
   default `MultiProjBPparallel` and `NNMultiProjBP` are not affected.

The first two are fixed in NICoreLib 4.7.0 and the center in 4.7.1, which is now the minimum version. The open beam and black body
correction uses several threads on Mac too, and so do FullLogNorm and FullNorm.

The threading method "OpenMP" is removed from the back-projector and from the settings dialog, all platforms use threads
now. Configurations with the setting `threadmethod` can still be read, it is ignored. The number of threads in the settings
is now always used; "OpenMP" used all cores.

### Installers
1. Built with Qt Installer Framework 4.11. The installer for Mac runs on Apple silicon without Rosetta 2.
2. The licence texts of the third-party software are included (folder `licenses` in the resources of the program), also
   in the Python wheels.

## Release note MuhRec 4.6.1 - December 2026
Bug fix release. It solves the two known problems of 4.6.0; both can change the gray values of reconstructions.

### Fixed issues
1. Issue 822: FullLogNorm without dose correction crashed or gave wrong gray values, depending on the system: the
   projections were corrected for the dose but the open beam images were not (seen with 4.6.0 on Mac). Repeat
   reconstructions made with this setting; those with dose correction are not affected.
2. Issue 819: The weighted average of reference images had NaN pixels for images with many counts and little noise, and
   single spots in dark images got too much weight. Pixels that are inf or NaN are ignored now. Fixed in NICoreLib 4.6.4,
   which is now the minimum version.

### Repository
1. The copies of the core and GUI libraries (`core/`, `GUI/qt`) and the build options for them are removed. The libraries
   come from the Conan packages of NICoreLib and NIGUILib only.

## Release note MuhRec 4.6.0 - December 2026
**Note:** This release is part of the ongoing restructuring of the build system. It will be followed up soon.

The main additions are a new spot cleaning module and a more robust way to combine images. MuhRec now builds on the
separate core and GUI libraries [NICoreLib](https://github.com/neutronimaging/NICoreLib) and
[NIGUILib](https://github.com/neutronimaging/NIGUILib).

### New features
1. New preprocessing module SortSpotClean with configuration dialog. It finds spots from the sorted gray values of small
   image patches, with a threshold relative to the noise or absolute, and can dilate the detected spots.
   Also available in Python (`SortSpotClean`).
2. New image combination method "MAD Weighted average", which uses the median absolute deviation for the weights.
3. The installers can run without a graphical user interface (`install` on the command line), and MuhRec can reconstruct
   on macOS without a display (`QT_QPA_PLATFORM=offscreen`).

### Fixed issues
1. The median filter read outside the image at the right and bottom edges. Results change slightly there: in the last
   two rows and columns for a 5x5 filter.
2. Windows installer: wrong path for the start menu shortcut.
3. Linux installer: failed on accounts without the folder `~/.local/share/applications`.
4. File conversion dialog: every image combination method selected its neighbour in the list, e.g. Average gave Sum. The
   preselected Weighted Average gave Median; choose Median to get the same result as before.

### Changed defaults
1. MorphSpotClean: a newly added module detects dark spots; it was peaks. Saved configurations keep their setting.
2. File conversion dialog: the spot cleaning fills the detected spots from their neighborhood; before, it replaced them
   by the morphologically filtered image.

### Changed requirements
1. Mac: Apple silicon only, Intel Macs are no longer supported (issue 848). MuhRec and the Python wheels need macOS 15.
2. Python wheels: Python 3.10 to 3.13. On Linux they need glibc 2.28 or newer.
3. Built with Qt 6.10.3 and, on Windows, Visual Studio 2026.

### Changes for Python scripts
1. `AverageImage.eAverageMethod` is now `AverageImage.eAverageImageMethod`, and the values lost the prefix `Image`:
   `ImageSum` is now `Sum`, `ImageWeightedAverage` is now `WeightedAverage`, and so on.
2. `import pymuhrec` no longer changes the working directory.
3. The version of the package is now that of the release (it was 0.0.1).

### Repository
1. The core and GUI libraries come from the Conan packages of NICoreLib and NIGUILib. The copies in `core/` and `GUI/qt`
   are a fallback for this release and will be removed afterwards (see README.md).
2. Every change is checked with a reference reconstruction, saved configurations since MuhRec 4.2 and a test
   installation on Windows, Linux and macOS.

### Known problems
1. Issue 822: FullLogNorm crashes without dose correction (reported for 4.5.1).
2. Issue 819: the weighted average is sometimes unreliable.

## Release note MuhRec 4.0.1 - September 2018
Bug fix release.

### Fixed issues
1. Issue 100: MuhRec - configure geometry dialog first and last slices
2. Issue 123: Add BB instruction in the manual wiki
3. Issue 125: Problems with ROI handling in MuhRec bug
4. Issue 144: CBCT crashes when running from CLI bug
5. Issue 150: Add support for multi-frame tiff in the core library
6. Issue 157: MuhRec - improvements on the BB plugin enhancement

## Release note MuhRec 4.0 - June 2018
In this release we have revised the graphical user interface and added a new module for scattering correction.

### New features:
1. Revised GUI, 
	1. Rearranged the views for a more logic workflow. 
	2. Changed color scheme and started to use colors actively to guide the user.
	3. Introduced an new widget to select ROIs.
2. Added a normalization module that provides more accurate attenuation coefficients and reduces cupping radically.
3. Improved CBCT quality and speed.
4. Transferred the user documentation to the github wiki.
5. The piercing point estimation dialog has been added for the CBCT paramterization.
6. Added several automated code tests for quality assessment.
7. The application now suggests reference images when a new projection is chosen.
8. Logging now appears as a modeless dialog on the side of the main window.
9. We have tried to reduce the height of the main window to allow smaller screens.
10. The application is now compiled on windows 10. There may still be some widget scaling issues.
11. A lot of stability fixes.

### Fixed issues:
1. Issue 8: The piercing point dialog crashes and was deactivated in the previous release.
2. Issue 21: It is now possible open a config file.
3. Issue 19: GUI size doesn't allow very small screens.
4. Issue 42: The statistics calculations (in particular std dev didn't deliver correct values)
5. Issue 59: Tool tips are added on all widgets.
6. Issue 88: It is now possible to run muhrec on the command line with windows.
7. Issue 92: The geometry dialog doesn't crash then the OB is missing.

### Repository:
1. Updated some build scripts.

## Release note MuhRec3 3.14 - December 2017
In the current release we focussed on stability and the open source release including making automated build scripts.

### New features:
1. Improved the performance of the CBCT reconstruction. Including tidying the user interface.
2. Added menu items for bug reporting and to sign up for the news letter.
3. Now using Qt 5.9.3 as base API for the development.
4. Added bound checking to avoid out of bound related crashes.
5. NeXuS reading (BOA style nexus) is supported on all platforms. 

### Fixed issues:
1. GUI clean-up
2. All platforms now have a progress dialog while processing.
3. Many issues with crashes as consequence have been fixed. E.g fixed an issue that made the logging display to crash.

### Repository:
1. MuhRec and its dependencies are now uploaded on GitHub under GPL 3.0 License. Location https://github.com/neutronimaging/imagingsuite
2. Build scripts for automated build are implemented.
Unsolved issues are listed on https://github.com/neutronimaging/imagingsuite/issues
