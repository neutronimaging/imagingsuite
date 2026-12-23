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






## Core libraries from NICoreLib

`core/` is a frozen copy of [NICoreLib](https://github.com/neutronimaging/NICoreLib) 4.6.1 (CI check
`core-matches-nicorelib`). The build can take the core libraries from the NICoreLib Conan package instead
(roadmap #P1); the default still builds `core/`:

```bash
conan config install conan-config        # adds the Cloudsmith remotes nicorelib-release and nicorelib-devel
conan build . --profile:all profiles/<profile> -o "&:nicorelib=True" --build=missing
```

`-o "&:nicorelib=True"` requires `nicorelib/[>=4.6.1 <5]` and sets the CMake option `IMAGINGSUITE_USE_NICORELIB`.
The range takes NICoreLib releases only (`nicorelib-release`). To build against a NICoreLib development version
(`nicorelib-devel`, built from NICoreLib's master) add `-cc core.version_ranges:resolve_prereleases=True --update`;
to build against a local NICoreLib checkout, register it with a release version above the latest release, e.g.
`conan editable add <NICoreLib> --version 4.6.3` (with its own development version the range does not pick it).
CI builds both variants (`Build-multi-OS.yml`, `core: in-tree` and `core: nicorelib`).

## Qt GUI libraries from NIGUILib

`GUI/qt` is frozen: changes to `QtAddons`, `QtImaging`, `QtModuleConfigure` and `ReaderGUI` go to
[NIGUILib](https://github.com/neutronimaging/NIGUILib). The build can take them from the NIGUILib Conan package
(roadmap #P2), together with the NICoreLib package; the default still builds `GUI/qt`:

```bash
conan config install conan-config
conan build . --profile:all profiles/<profile> -o "&:nicorelib=True" -o "&:niguilib=True" --build=missing
```

`-o "&:niguilib=True"` requires `niguilib/[>=4.6 <5]`, sets the CMake option `IMAGINGSUITE_USE_NIGUILIB` and needs the Qt
version the package was built with (6.10.3); CMake stops with another one. `testQtAddons` and the GUI demo programs are
then not built here: they are in NIGUILib. CI: `core: niguilib`.
