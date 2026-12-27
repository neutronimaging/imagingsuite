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

The build takes the core libraries from [NICoreLib](https://github.com/neutronimaging/NICoreLib) (`nicorelib/[>=4.6.3 <5]`)
and the Qt GUI libraries from [NIGUILib](https://github.com/neutronimaging/NIGUILib) (`niguilib/[>=4.6 <5]`) as Conan
packages (roadmap #P1, #P2). The packages are on Cloudsmith; add its remotes once:

```bash
conan config install conan-config        # replaces the list of Conan remotes with conan-config/remotes.json
conan build . --profile:all profiles/<profile> --build=missing
```

NIGUILib needs the Qt version it was built with (6.10.3); CMake stops with another one. `testQtAddons` and the GUI demo
programs are in NIGUILib, the unit tests of the core libraries in NICoreLib.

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
(`nicorelib-devel`, `niguilib-devel`) add `-cc core.version_ranges:resolve_prereleases=True --update`; to build against a
local checkout, register it with a release version above the latest release, e.g.
`conan editable add <NICoreLib> --version 4.6.3` (with its own development version the range does not pick it).
