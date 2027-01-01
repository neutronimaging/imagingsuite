[![MuhRec CI](https://github.com/neutronimaging/imagingsuite/actions/workflows/Build-multi-OS.yml/badge.svg)](https://github.com/neutronimaging/imagingsuite/actions/workflows/Build-multi-OS.yml)
[![pymuhrec CI](https://github.com/neutronimaging/imagingsuite/actions/workflows/Build-wheels.yml/badge.svg)](https://github.com/neutronimaging/imagingsuite/actions/workflows/Build-wheels.yml)
[![python](https://img.shields.io/badge/Python-3.9%20%7C%203.10%20%7C%203.11%20%7C%203.12%20%7C%203.13-3776AB.svg?style=flat&logo=python&logoColor=white)](https://www.python.org)
# The imaging suite core
The imaging suite repository contains the core functionality sources for and documentation related to MuhRec, KipTool, and nGITool.
The project has a [public webpage](https://neutronimaging.github.io/) where you get some more information.

## Documentation
- [MuhRec](https://github.com/neutronimaging/imagingsuite/wiki/User-manual-MuhRec)
- [KipTool](https://github.com/neutronimaging/imagingsuite/wiki/User-manual-KipTool)

# Contributing
-[How to contribute](https://github.com/neutronimaging/imagingsuite/blob/master/CONTRIBUTING.md)

# Build instructions
- [Prerequisities](https://github.com/neutronimaging/imagingsuite/wiki/Prerequisites-for-building)
- [How to build](https://github.com/neutronimaging/imagingsuite/wiki/Build-instructions)






## Core and GUI libraries from Conan packages

The build takes the core libraries from [NICoreLib](https://github.com/neutronimaging/NICoreLib) (`nicorelib/[>=4.8.1 <5]`)
and the Qt GUI libraries from [NIGUILib](https://github.com/neutronimaging/NIGUILib) (`niguilib/[>=4.6.2 <5]`) as Conan
packages (roadmap #P1, #P2). The packages are on Cloudsmith; add its remotes once:

```bash
conan config install conan-config        # replaces the list of Conan remotes with conan-config/remotes.json
conan build . --profile:all profiles/<profile> --build=missing
```

NIGUILib needs the Qt version it was built with (6.10.3); CMake stops with another one. `testQtAddons` and the GUI demo
programs are in NIGUILib, the unit tests of the core libraries in NICoreLib. The tests of the tomography framework are here
([UnitTests.md](frameworks/tomography/UnitTests/UnitTests.md)).

The option `-o "&:gui=False"` builds without Qt and NIGUILib, as for the Python wheels.

- **KipTool and nGITool** still take these libraries from a checkout and build folder of imagingsuite, which no longer has
  them. Until they use the packages, build them against imagingsuite `v4.6.0` with its fallback options (see the README of
  that version).
- **Python wheels** (`pyproject.toml`) use the NICoreLib package too and bundle its libraries. On Linux they
  compile it from the recipe, because the binaries on Cloudsmith need a newer glibc than the wheels support. The macOS
  wheels need macOS 15 or newer, as the binaries of NICoreLib and NIGUILib do.
  The C++ sources of the modules `imgalg` and `advfilters` are in `package/bindings/`, those of `muhrectomo` in
  `frameworks/tomography/pyMuhRec`.
- **Changes** to the libraries go to NICoreLib and NIGUILib. The copies `core/` and `GUI/qt` were removed after release 4.6.0.

The version ranges take releases only (`nicorelib-release`, `niguilib-release`). To build against the development versions
(`nicorelib-devel`, `niguilib-devel`) add `--lockfile="" -cc core.version_ranges:resolve_prereleases=True --update`.

### Fixed package versions

`conan.lock` has the exact version of every Conan package, for Linux, macOS and Windows. Conan uses it by itself, so a later
build of a commit or release gets the same packages (roadmap #D3). `conanfile.py` still says which versions are allowed.

Newer packages are a change of this file, which needs bash and a commit:

```bash
bash tools/update_lockfile.sh nicorelib niguilib   # only these packages
bash tools/update_lockfile.sh                      # all packages
```

If Conan stops with `Requirement '...' not in lockfile`, `conanfile.py` was changed without `conan.lock`: run the script for
that package. `--lockfile=""` builds without the file, with the newest versions that `conanfile.py` allows.

### Working on NICoreLib or NIGUILib at the same time

imagingsuite can use local checkouts of the libraries instead of the released packages, so a change can be tried in MuhRec
without a release (roadmap #D5). Register the checkout once, with a version above every release (with its own
development version the range does not pick it):

```bash
conan editable add ../NICoreLib --version 4.999.0
```

After every change build the library, then imagingsuite, without `conan.lock` because it has the released versions. The second build also copies the new libraries to MuhRec; without
it MuhRec runs with the old ones:

```bash
(cd ../NICoreLib && conan build . --version 4.999.0 --profile:all ../imagingsuite/profiles/<profile> --build=missing)
conan build . --profile:all profiles/<profile> --build=missing --lockfile=""
```

`nicorelib/4.999.0 - Editable` in Conan's output shows that the checkout is used. NIGUILib works in the same way
(`conan editable add ../NIGUILib --version 4.999.0`, built after NICoreLib and before imagingsuite). If a public header of
NICoreLib changes, use a NIGUILib checkout too: the released NIGUILib was compiled with the old header.

Back to the released packages:

```bash
conan editable remove ../NICoreLib
conan build . --profile:all profiles/<profile> --build=missing
```

`tools/checkouts_build.sh profiles/<profile>` does all this with checkouts of both libraries next to imagingsuite and
checks that MuhRec got their libraries. The GitHub workflow *Build with library checkouts* runs it on Linux, macOS and
Windows with the branches of your choice, to test a change across the repositories before anything is merged.

This needs NICoreLib 4.7 or newer and NIGUILib 4.6.1 or newer as checkouts (older recipes do not describe their
folders). Tested on all three platforms. Do not release from such a build.

## Licence and third-party software

imagingsuite is free software under the GNU General Public License, version 3 (GPL-3.0-only, `LICENSE`). The installers
and Python wheels contain libraries of others; their licence texts are shipped with them in a folder `licenses`
([licences/README.md](licences/README.md)).

The FDK back-projectors are a modified version of code from Plastimatch: All or portions of this licensed product (such
portions are the "Software") have been obtained under license from MGH and are subject to the
[Plastimatch Software License](frameworks/tomography/Backprojectors/FDKBackProjectors/LICENSE.TXT).
