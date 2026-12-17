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
conan build . --profile:all profiles/<profile> -o "&:nicorelib=True" \
      -cc core.version_ranges:resolve_prereleases=True --build=missing
```

`-o "&:nicorelib=True"` requires `nicorelib/[>=4.6.1 <5]` and sets the CMake option `IMAGINGSUITE_USE_NICORELIB`.
`resolve_prereleases` is needed until a NICoreLib release is on `nicorelib-release`; it then also accepts the
development versions from `nicorelib-devel`. CI builds both variants (`Build-multi-OS.yml`, `core: in-tree` and
`core: nicorelib`).
